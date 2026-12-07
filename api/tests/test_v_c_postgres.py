"""Focused V-C tests: identifiers, gap spool, domain constraints, report restore."""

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
from service import RuntimeService

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(not PG_URI, reason="CONTROLCORE_PG_URI is required")


@pytest.fixture()
def fresh_uri(monkeypatch):
    params = conninfo_to_dict(PG_URI)
    admin = make_conninfo(**{**params, "dbname": "postgres"})
    name = f"cc_vc_{uuid4().hex[:10]}"
    with psycopg.connect(admin, autocommit=True) as connection:
        connection.execute(f'CREATE DATABASE "{name}"')
    target = make_conninfo(**{**params, "dbname": name})
    monkeypatch.setenv("CONTROLCORE_PG_URI", target)
    try:
        yield target
    finally:
        with psycopg.connect(admin, autocommit=True) as connection:
            connection.execute(f'DROP DATABASE IF EXISTS "{name}" WITH (FORCE)')


def test_dynamic_sql_identifiers_are_rejected(fresh_uri):
    store = PostgresHistoryStore(fresh_uri)
    assert store.initialize()
    with pytest.raises(ValueError):
        store._select("evil", [], [], order="time_ns, id", limit=1)
    with pytest.raises(ValueError):
        store._select("history_sample", [], [], order="id; DROP TABLE x", limit=1)
    with pytest.raises(ValueError):
        store._archive_table(category="x", table="evil", time_sql="id < %s",
                             before_ns=0, archive_dir="/tmp", actor="a", reason="r")


def test_gap_spool_is_durable_idempotent_and_restart_safe(fresh_uri, tmp_path, monkeypatch):
    spool = tmp_path / "gaps.jsonl"
    monkeypatch.setenv("CONTROLCORE_HISTORY_GAP_SPOOL", str(spool))
    service = RuntimeService(autostep=False)
    acq = service.history
    acq._ensure_session()
    original = service.history_store.record_gap
    service.history_store.record_gap = lambda gap: (_ for _ in ()).throw(RuntimeError("db down"))
    acq._record_gap("database_unavailable", 2)
    assert acq.spool_pending == 1 and spool.exists()
    service.history_store.record_gap = original
    restarted = HistoryAcquisition(service, service.history_store)
    assert restarted.spool_pending == 1
    restarted._flush_spool()
    assert restarted.spool_pending == 0
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM history_gap").fetchone()[0] == 1
        gap_id = connection.execute("SELECT gap_id FROM history_gap").fetchone()[0]
    assert original({"gap_id": gap_id, "session_id": acq.session["session_id"],
                     "installation_id": acq.installation_id, "asset_id": acq.asset_id,
                     "start_ns": 0, "end_ns": 1, "cause": "dup",
                     "quality": "no_valida", "dropped": 1}) is False

    sample = {
        "sample_id": "dup-1", "session_id": acq.session["session_id"],
        "installation_id": acq.installation_id, "asset_id": "a", "axis_id": "x",
        "magnitude": "speed_rpm", "unit": "rpm", "time_ns": 1,
        "wall_time": "2026-01-01T00:00:00+00:00", "sequence": 1,
        "value": "1", "sample_status": "valid", "quality": "valida",
        "data_mode": "simulado", "source_kind": "test", "source_ref": "x",
    }
    acq._write_batch([{"kind": "sample", "payload": sample},
                      {"kind": "sample", "payload": sample}])
    assert acq.duplicates == 1
    assert acq.written >= 1


def test_domain_constraints_reject_invalid_values(fresh_uri):
    service = RuntimeService(autostep=False)
    with psycopg.connect(fresh_uri) as connection:
        with pytest.raises(psycopg.errors.CheckViolation):
            connection.execute(
                "INSERT INTO engineering_project "
                "(project_id, code, name, timezone, status, created_by) "
                "VALUES ('p','P','P','UTC','invalido','a')"
            )
        connection.rollback()
        with pytest.raises(psycopg.errors.CheckViolation):
            connection.execute(
                "INSERT INTO api_user (username, role, salt, password_hash) "
                "VALUES ('u',9,'\\x00','h')"
            )
        connection.rollback()
        with pytest.raises(psycopg.errors.CheckViolation):
            connection.execute(
                "INSERT INTO history_session "
                "(session_id, installation_id, clock_domain, time_scale, origin, started_ns, started_at) "
                "VALUES ('s','i','invalido','1','simulado',0,now())"
            )


def test_report_restore_respects_dependencies_and_rejects_corruption(fresh_uri, tmp_path):
    service = RuntimeService(autostep=False)
    store = service.history_store
    with psycopg.connect(fresh_uri) as connection:
        connection.execute("UPDATE history_retention_policy SET days=0 WHERE category='reports'")
        connection.execute(
            "INSERT INTO report_document "
            "(report_id, revision, content_hash, installation_id, period_start, period_end, "
            "actor, payload) "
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
    assert store.restore_archive(doc[0]) == 1
    assert store.restore_archive(export[0]) == 1
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM report_document").fetchone()[0] == 1
        assert connection.execute("SELECT count(*) FROM report_export").fetchone()[0] == 1
    # Repeated restore is idempotent in data, not in returned row count.
    assert store.restore_archive(export[0]) == 1
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM report_export").fetchone()[0] == 1
    path = doc[2]
    with open(path, "ab") as output:
        output.write(b"corrupt")
    with pytest.raises(ValueError, match="checksum"):
        store.restore_archive(doc[0])

    # A tampered archive with an unknown column identifier must be rejected
    # before any SQL is built, even when its checksum is updated.
    with psycopg.connect(fresh_uri) as connection:
        connection.execute("TRUNCATE report_export, report_document CASCADE")
        connection.commit()
    original = open(path, "rb").read()
    record = json.loads(original.decode("utf-8").splitlines()[0])
    record["evil); DROP TABLE report_document; --"] = 1
    altered = (json.dumps(record, ensure_ascii=False, sort_keys=True) + "\n").encode()
    with open(path, "wb") as output:
        output.write(altered)
    with psycopg.connect(fresh_uri) as connection:
        connection.execute(
            "UPDATE history_archive SET sha256=%s WHERE archive_id=%s",
            (hashlib.sha256(altered).hexdigest(), doc[0]),
        )
        connection.commit()
    with pytest.raises(ValueError, match="not allowed"):
        store.restore_archive(doc[0])
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM report_document").fetchone()[0] == 0
