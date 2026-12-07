"""Focused V-B PostgreSQL tests: audit, spatial immutability, retention, pool, docs, N+1."""

from __future__ import annotations

import os
import time
from datetime import datetime, timezone
from uuid import uuid4

import pytest

psycopg = pytest.importorskip("psycopg")
from psycopg.conninfo import conninfo_to_dict, make_conninfo

from engineering_contract import EngineeringConflict
from service import RuntimeService
from test_b47_contract import base_document, catalog as spatial_catalog

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(not PG_URI, reason="CONTROLCORE_PG_URI is required")


@pytest.fixture()
def fresh_uri(monkeypatch):
    params = conninfo_to_dict(PG_URI)
    admin = make_conninfo(**{**params, "dbname": "postgres"})
    name = f"cc_vb_{uuid4().hex[:10]}"
    with psycopg.connect(admin, autocommit=True) as connection:
        connection.execute(f'CREATE DATABASE "{name}"')
    target = make_conninfo(**{**params, "dbname": name})
    monkeypatch.setenv("CONTROLCORE_PG_URI", target)
    try:
        yield target
    finally:
        with psycopg.connect(admin, autocommit=True) as connection:
            connection.execute(f'DROP DATABASE IF EXISTS "{name}" WITH (FORCE)')


def _service(uri: str) -> RuntimeService:
    return RuntimeService(autostep=False)


def test_audit_chain_survives_20_concurrent_writers(fresh_uri):
    import threading
    service = _service(fresh_uri)
    store = service.engineering.store
    errors = []
    def worker(w):
        try:
            for i in range(10):
                store.create("bench", {"record_id": f"w{w}-{i}", "status": "borrador"}, "bench")
        except Exception as error:  # pragma: no cover
            errors.append(error)
    threads = [threading.Thread(target=worker, args=(w,)) for w in range(20)]
    [thread.start() for thread in threads]
    [thread.join() for thread in threads]
    assert not errors
    assert store.audit_count() == 200
    assert store.verify_audit() is True


def test_spatial_audit_is_append_only_and_detects_tamper(fresh_uri):
    service = _service(fresh_uri)
    spatial = service.spatial_store
    document = base_document()
    spatial.create(document, spatial_catalog(), "admin")
    assert spatial.verify_audit() is True
    with psycopg.connect(fresh_uri) as connection:
        with pytest.raises(psycopg.errors.RaiseException):
            connection.execute("UPDATE spatial_audit SET actor='x'")
        connection.rollback()
        with pytest.raises(psycopg.errors.RaiseException):
            connection.execute("DELETE FROM spatial_audit")
        connection.rollback()
        connection.execute(
            "INSERT INTO spatial_audit "
            "(spatial_id, revision, actor, operation, result, digest, detail, "
            "previous_entry_hash, entry_hash, chain_version) "
            "VALUES (%s,1,'x','bad','accepted','d','{}'::jsonb,'','bad',2)",
            (document["spatial_id"],),
        )
        connection.commit()
    assert spatial.verify_audit() is False


def test_retention_archives_all_categories_and_restores_samples(fresh_uri, tmp_path):
    service = _service(fresh_uri)
    store = service.history_store
    old = time.time_ns() - 10 * 86400 * 1_000_000_000
    with psycopg.connect(fresh_uri) as connection:
        connection.execute(
            "UPDATE history_retention_policy SET days=0"
        )
        connection.execute(
            "INSERT INTO history_session "
            "(session_id, installation_id, clock_domain, time_scale, origin, started_ns, started_at) "
            "VALUES ('s','i','real','1','simulado',0,now())"
        )
        connection.execute(
            "INSERT INTO history_sample "
            "(sample_id, session_id, installation_id, asset_id, magnitude, unit, "
            "time_ns, wall_time, sequence, value, value_numeric, sample_status, "
            "quality, data_mode, source_kind, source_ref) "
            "VALUES ('s1','s','i','a','speed_rpm','rpm',%s,now(),1,'1',1,"
            "'valid','valida','simulado','test','x')", (old,)
        )
        connection.execute(
            "INSERT INTO history_state_interval "
            "(interval_id, session_id, installation_id, asset_id, state, state_code, "
            "start_ns, end_ns, start_at, end_at, quality, data_mode, source_kind, source_ref) "
            "VALUES ('i1','s','i','a','run',1,%s,%s,now(),now(),'valida','simulado','test','x')",
            (old, old + 1),
        )
        connection.execute(
            "INSERT INTO history_event_projection "
            "(source_event_id, session_id, installation_id, asset_id, event_type, "
            "severity, state, time_ns, wall_time, source_ref) "
            "VALUES ('e1','s','i','a','fault','alta','activa',%s,now(),'x')", (old,)
        )
        connection.execute(
            "INSERT INTO report_document "
            "(report_id, revision, content_hash, installation_id, period_start, period_end, "
            "actor, payload) "
            "VALUES ('r1',1,'h','i',to_timestamp(0),to_timestamp(1),'admin','{}'::jsonb)"
        )
        connection.execute(
            "INSERT INTO report_export "
            "(export_id, report_id, revision, format, sha256, bytes, actor, manifest) "
            "VALUES ('x1','r1',1,'csv','h',1,'admin','{}'::jsonb)"
        )
        connection.commit()
    result = store.apply_retention(
        archive_dir=str(tmp_path), actor="admin", reason="test", now_ns=time.time_ns(),
        installation_id="i",
    )
    assert result["samples"]["archived"] == 1
    assert result["aggregates"]["archived"] == 1
    assert result["events"]["archived"] == 1
    assert result["reports"]["archived"] == 2
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM history_sample").fetchone()[0] == 0
        assert connection.execute("SELECT count(*) FROM history_state_interval").fetchone()[0] == 0
        assert connection.execute("SELECT count(*) FROM history_event_projection").fetchone()[0] == 0
        assert connection.execute("SELECT count(*) FROM report_document").fetchone()[0] == 0
        assert connection.execute("SELECT count(*) FROM report_export").fetchone()[0] == 0
        archive = connection.execute(
            "SELECT archive_id FROM history_archive WHERE table_name='history_sample'"
        ).fetchone()[0]
    assert store.restore_archive(archive) >= 1
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute("SELECT count(*) FROM history_sample").fetchone()[0] == 1


def test_pool_is_bounded_and_reuses_connections(fresh_uri):
    from pg_pool import get_pool
    service = _service(fresh_uri)
    store = service.engineering.store
    pool = get_pool(fresh_uri)
    for i in range(30):
        store.create("bench", {"record_id": f"p{i}", "status": "borrador"}, "bench")
    stats = pool.stats()
    assert stats["created"] <= stats["max_size"]
    assert stats["available"] >= 1
    assert store.audit_count() == 30


def test_document_hash_is_enforced_and_not_substituted(fresh_uri):
    import copy, hashlib
    service = _service(fresh_uri)
    spatial = base_document(); spatial["spatial_id"] = "sp:line-1"
    service.spatial_store.create(spatial, spatial_catalog(), "admin")
    from test_engineering_projects import project_document, references
    created = service.engineering.create_project(
        project_document(), actor="technician", role="technician",
        references=references(),
    )
    content = b"documento"
    digest = "sha256:" + hashlib.sha256(content).hexdigest()
    document = {"document_id": "doc-vb", "name": "D", "sha256": digest,
                "bytes": len(content), "revision": 1, "media_type": "text/plain",
                "content_base64": __import__("base64").b64encode(content).decode()}
    service.engineering.add_document("prj-line-1", document, actor="technician", role="technician")
    altered = copy.deepcopy(document)
    altered["content_base64"] = __import__("base64").b64encode(b"otro").decode()
    altered["sha256"] = "sha256:" + hashlib.sha256(b"otro").hexdigest()
    altered["bytes"] = 4
    with pytest.raises(EngineeringConflict):
        service.engineering.add_document("prj-line-1", altered, actor="technician", role="technician")


def test_portfolio_list_uses_constant_queries(fresh_uri):
    service = _service(fresh_uri)
    service.portfolio_install(
        [{"code": "CC-P01", "document": base_document(), "catalog": spatial_catalog()}],
        "admin", "admin",
    )
    store = service.engineering.store
    spatial = service.spatial_store
    original_records = store.portfolio_records
    original_many = spatial.get_many
    calls = {"records": 0, "spatial": 0}
    def records():
        calls["records"] += 1
        return original_records()
    def many(ids):
        calls["spatial"] += 1
        return original_many(ids)
    store.portfolio_records = records
    spatial.get_many = many
    listing = service.portfolio_list()
    assert listing[0]["installed"] is True
    assert calls == {"records": 1, "spatial": 1}
