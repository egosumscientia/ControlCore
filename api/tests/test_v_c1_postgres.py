"""V-C.1 focused robustness tests: pool, restore atomicity, spool limits."""

from __future__ import annotations

import hashlib
import json
import os
from uuid import uuid4

import pytest

psycopg = pytest.importorskip("psycopg")
from psycopg.conninfo import conninfo_to_dict, make_conninfo

from history_acquisition import HistoryAcquisition
from history_store import PostgresHistoryStore
from pg_pool import _Pool
from service import RuntimeService

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(not PG_URI, reason="CONTROLCORE_PG_URI is required")


@pytest.fixture()
def fresh_uri(monkeypatch):
    params = conninfo_to_dict(PG_URI)
    admin = make_conninfo(**{**params, "dbname": "postgres"})
    name = f"cc_vc1_{uuid4().hex[:10]}"
    with psycopg.connect(admin, autocommit=True) as connection:
        connection.execute(f'CREATE DATABASE "{name}"')
    target = make_conninfo(**{**params, "dbname": name})
    monkeypatch.setenv("CONTROLCORE_PG_URI", target)
    try:
        yield target
    finally:
        with psycopg.connect(admin, autocommit=True) as connection:
            connection.execute(f'DROP DATABASE IF EXISTS "{name}" WITH (FORCE)')


def test_pool_limits_timeout_termination_and_rollback(fresh_uri, monkeypatch):
    monkeypatch.setenv("CONTROLCORE_PG_POOL_MAX", "2")
    monkeypatch.setenv("CONTROLCORE_PG_POOL_TIMEOUT", "0.2")
    pool = _Pool(fresh_uri, False)
    first = pool.connection(); c1 = first.__enter__()
    second = pool.connection(); c2 = second.__enter__()
    with pytest.raises(TimeoutError):
        with pool.connection():
            pass
    with psycopg.connect(fresh_uri, autocommit=True) as admin:
        pid = c2.info.backend_pid
        admin.execute("SELECT pg_terminate_backend(%s)", (pid,))
    try:
        second.__exit__(None, None, None)
    except Exception:
        pass
    try:
        first.__exit__(None, None, None)
    except Exception:
        pass
    with pool.connection() as connection:
        assert connection.execute("SELECT 1").fetchone()[0] == 1
    with pool.connection() as connection:
        connection.execute("CREATE TABLE IF NOT EXISTS vc1_t (x int)")
    # A failed transaction must not leak uncommitted state.
    with pytest.raises(RuntimeError):
        with pool.connection() as connection:
            connection.execute("CREATE TABLE IF NOT EXISTS vc1_t (x int)")
            connection.execute("INSERT INTO vc1_t VALUES (1)")
            raise RuntimeError("rollback")
    with pool.connection() as connection:
        assert connection.execute("SELECT count(*) FROM vc1_t").fetchone()[0] == 0
    pool.close()


def test_restore_archives_is_atomic_between_documents_and_exports(fresh_uri, tmp_path):
    service = RuntimeService(autostep=False)
    store = service.history_store
    with psycopg.connect(fresh_uri) as connection:
        connection.execute("UPDATE history_retention_policy SET days=0 WHERE category='reports'")
        connection.execute(
            "INSERT INTO report_document "
            "(report_id, revision, content_hash, installation_id, period_start, period_end, actor, payload) "
            "VALUES ('r1',1,'h','i',to_timestamp(0),to_timestamp(1),'a','{}'::jsonb)"
        )
        connection.execute(
            "INSERT INTO report_export "
            "(export_id, report_id, revision, format, sha256, bytes, actor, manifest) "
            "VALUES ('x1','r1',1,'csv','h',1,'a','{}'::jsonb)"
        )
        connection.commit()
    result = store.apply_retention(
        archive_dir=str(tmp_path), actor="admin", reason="test",
        now_ns=2_000_000_000_000_000_000, installation_id="i",
    )
    assert result["reports"]["archived"] == 2
    with psycopg.connect(fresh_uri) as connection:
        rows = connection.execute(
            "SELECT archive_id, table_name, path FROM history_archive "
            "WHERE table_name IN ('report_document','report_export')"
        ).fetchall()
    doc = next(row for row in rows if row[1] == "report_document")
    export = next(row for row in rows if row[1] == "report_export")
    assert store.restore_archives([doc[0], export[0]]) == 2
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM report_document").fetchone()[0] == 1
        assert connection.execute("SELECT count(*) FROM report_export").fetchone()[0] == 1
    # Idempotent repeat.
    assert store.restore_archives([doc[0], export[0]]) == 2
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM report_export").fetchone()[0] == 1

    # Partial insertion failure between document and export must roll back both.
    with psycopg.connect(fresh_uri) as connection:
        connection.execute("TRUNCATE report_export, report_document CASCADE")
        connection.commit()
    original = open(export[2], "rb").read()
    record = json.loads(original.decode("utf-8").splitlines()[0])
    record["report_id"] = "missing"
    altered = (json.dumps(record, ensure_ascii=False, sort_keys=True) + "\n").encode()
    with open(export[2], "wb") as output:
        output.write(altered)
    with psycopg.connect(fresh_uri) as connection:
        connection.execute(
            "UPDATE history_archive SET sha256=%s WHERE archive_id=%s",
            (hashlib.sha256(altered).hexdigest(), export[0]),
        )
        connection.commit()
    with pytest.raises(psycopg.errors.ForeignKeyViolation):
        store.restore_archives([doc[0], export[0]])
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM report_document").fetchone()[0] == 0
        assert connection.execute("SELECT count(*) FROM report_export").fetchone()[0] == 0

    # Corrupt the export archive: verification must fail before any insert.
    with open(export[2], "wb") as output:
        output.write(original)
    with psycopg.connect(fresh_uri) as connection:
        connection.execute(
            "UPDATE history_archive SET sha256=%s WHERE archive_id=%s",
            (hashlib.sha256(original).hexdigest(), export[0]),
        )
        connection.commit()
    with open(export[2], "ab") as output:
        output.write(b"corrupt")
    with pytest.raises(ValueError, match="checksum"):
        store.restore_archives([doc[0], export[0]])
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM report_document").fetchone()[0] == 0


def test_spool_saturation_and_write_failure_are_counted(fresh_uri, tmp_path, monkeypatch):
    monkeypatch.setenv("CONTROLCORE_HISTORY_GAP_SPOOL", str(tmp_path / "gaps.jsonl"))
    monkeypatch.setenv("CONTROLCORE_HISTORY_GAP_SPOOL_MAX", "3")
    service = RuntimeService(autostep=False)
    acq = service.history
    acq._ensure_session()

    def down(_):
        raise RuntimeError("db down")

    monkeypatch.setattr(service.history_store, "record_gap", down)
    for _ in range(5):
        acq._record_gap("database_unavailable", 1)
    assert acq.spool_pending == 3
    assert acq.spool_lost == 2

    def disk_full():
        raise OSError("disk full")

    monkeypatch.setattr(acq, "_write_spool", disk_full)
    acq._record_gap("database_unavailable", 4)
    assert acq.spool_lost >= 2
    assert acq.last_error
