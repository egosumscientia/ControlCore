"""Focused V-A PostgreSQL tests: migrations, atomicity, auth, audit, numeric, FK."""

from __future__ import annotations

import os
from uuid import uuid4

import pytest

psycopg = pytest.importorskip("psycopg")
from psycopg.conninfo import conninfo_to_dict, make_conninfo

from auth_store import PostgresAuthStore
from engineering_contract import canonical_json, sha256_hex
from history_contract import HistoryValidationError
from history_store import PostgresHistoryStore
from migrations import apply_migrations
from security import _hash_password
from service import RuntimeService
from test_b47_contract import base_document, catalog as spatial_catalog

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(not PG_URI, reason="CONTROLCORE_PG_URI is required")


@pytest.fixture()
def fresh_uri(monkeypatch):
    params = conninfo_to_dict(PG_URI)
    admin = make_conninfo(**{**params, "dbname": "postgres"})
    name = f"cc_va_{uuid4().hex[:10]}"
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


def test_migrations_are_idempotent_and_checksum_verified(fresh_uri):
    service = _service(fresh_uri)
    assert service.db_available
    assert apply_migrations(fresh_uri) is True
    with psycopg.connect(fresh_uri) as connection:
        rows = connection.execute(
            "SELECT version, checksum FROM schema_migration WHERE version >= 4 ORDER BY version"
        ).fetchall()
        assert [row[0] for row in rows] == [4, 5, 6, 7, 8, 9, 10]
        assert all(row[1] for row in rows)
        assert connection.execute(
            "SELECT column_name FROM information_schema.columns "
            "WHERE table_name='history_sample' AND column_name='value_numeric'"
        ).fetchone()
        assert connection.execute(
            "SELECT 1 FROM pg_constraint WHERE conname='history_sample_session_fk'"
        ).fetchone()
        connection.execute("UPDATE schema_migration SET checksum='drift' WHERE version=4")
        connection.commit()
    with pytest.raises(RuntimeError, match="checksum mismatch"):
        apply_migrations(fresh_uri)


def test_failed_migration_rolls_back_and_preserves_data(fresh_uri):
    service = _service(fresh_uri)
    assert service.db_available
    with psycopg.connect(fresh_uri) as connection:
        connection.execute("DELETE FROM schema_migration WHERE version=4")
        connection.execute(
            "ALTER TABLE history_sample DROP CONSTRAINT history_sample_value_numeric_check"
        )
        connection.execute(
            "INSERT INTO history_session "
            "(session_id, installation_id, clock_domain, time_scale, origin, started_ns, started_at) "
            "VALUES ('legacy','i','real','1','simulado',0,now())"
        )
        connection.execute(
            "INSERT INTO history_sample "
            "(sample_id, session_id, installation_id, asset_id, magnitude, unit, "
            "time_ns, wall_time, sequence, value, sample_status, quality, data_mode, "
            "source_kind, source_ref) "
            "VALUES ('legacy-1','legacy','i','a','speed_rpm','rpm',1,now(),1,'bad',"
            "'valid','valida','simulado','test','x')"
        )
        connection.commit()
    with pytest.raises(RuntimeError, match="migration 4"):
        apply_migrations(fresh_uri)
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute(
            "SELECT count(*) FROM schema_migration WHERE version=4"
        ).fetchone()[0] == 0
        assert connection.execute(
            "SELECT value FROM history_sample WHERE sample_id='legacy-1'"
        ).fetchone()[0] == "bad"


def test_project_create_and_portfolio_install_roll_back(fresh_uri):
    service = _service(fresh_uri)
    original = service.engineering.store.add_document

    def fail_document(*args, **kwargs):
        raise RuntimeError("injected document failure")

    service.engineering.store.add_document = fail_document
    spatial = base_document()
    spatial["spatial_id"] = "sp:line-1"
    service.spatial_store.create(spatial, spatial_catalog(), "admin")
    from test_engineering_projects import project_document, references
    with pytest.raises(RuntimeError, match="injected"):
        service.engineering.create_project(
            project_document(), actor="technician", role="technician",
            references=references(),
        )
    assert service.engineering.store.get("project", "prj-line-1") is None
    service.engineering.store.add_document = original

    def fail_application(*args, **kwargs):
        raise RuntimeError("injected application failure")

    service.engineering.create_application = fail_application
    with pytest.raises(RuntimeError, match="injected"):
        service.portfolio.install(
            [{"code": "CC-P01", "document": base_document(), "catalog": spatial_catalog()}],
            actor="admin", role="admin",
        )
    assert service.engineering.store.get("project", "prj-CC-P01") is None
    assert service.spatial_store.get(base_document()["spatial_id"]) is None


def test_save_and_clone_roll_back(fresh_uri):
    service = _service(fresh_uri)
    spatial = base_document()
    spatial["spatial_id"] = "sp:line-1"
    service.spatial_store.create(spatial, spatial_catalog(), "admin")
    from test_engineering_projects import project_document, references
    created = service.engineering.create_project(
        project_document(), actor="technician", role="technician",
        references=references(),
    )
    original = service.engineering.store.add_document

    def injected(*args, **kwargs):
        raise RuntimeError("injected")

    service.engineering.store.add_document = injected
    modified = dict(created["document"])
    modified["project"] = {**modified["project"], "name": "no debe persistir"}
    with pytest.raises(RuntimeError, match="injected"):
        service.engineering.save_project(
            "prj-line-1", modified, expected_revision=created["revision"],
            actor="technician", role="technician", references=references(),
        )
    assert service.engineering.store.get("project", "prj-line-1")["revision"] == created["revision"]
    service.engineering.store.add_document = original
    service.engineering.store.add_document = injected
    with pytest.raises(RuntimeError, match="injected"):
        service.engineering.clone_project(
            "prj-line-1", project_id_new="prj-copy", code="COPY", name="Copia",
            actor="technician", role="technician",
        )
    assert service.engineering.store.get("project", "prj-copy") is None
    service.engineering.store.add_document = original


def test_sync_rolls_back_whole_batch(fresh_uri):
    service = _service(fresh_uri)
    data = {
        "configurations": [{
            "version": 9001, "schema_version": 2, "created_ns": 1,
            "sha256": "a" * 64, "payload": "frame",
        }],
        "audit": [],
        "events": [{
            "id": 1, "timestamp_ns": "not-an-integer", "type": 1,
            "severity": 1, "source": 1, "state": 1, "code": "x",
            "cause": "", "context": "", "correlation": "",
            "previous_hash": "", "entry_hash": "",
        }],
        "alarms": [],
    }
    assert service.store.sync(data) is False
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute(
            "SELECT count(*) FROM config_version WHERE version=9001"
        ).fetchone()[0] == 0


def test_permission_replacement_and_session_revocation(fresh_uri):
    service = _service(fresh_uri)
    store = service.engineering.store
    with psycopg.connect(fresh_uri) as connection:
        connection.execute(
            "INSERT INTO engineering_project "
            "(project_id, code, name, timezone, status, created_by) "
            "VALUES ('prj-p','P','P','UTC','borrador','admin')"
        )
        connection.commit()
    store.set_permissions("prj-p", [
        {"subject": "alice", "capabilities": ["project.read"]},
        {"subject": "bob", "capabilities": ["project.read"]},
    ], "admin")
    store.set_permissions("prj-p", [
        {"subject": "alice", "capabilities": ["project.read"]},
    ], "admin")
    with psycopg.connect(fresh_uri) as connection:
        rows = connection.execute(
            "SELECT subject FROM engineering_permission WHERE project_id='prj-p'"
        ).fetchall()
        assert rows == [("alice",)]

    auth = PostgresAuthStore(fresh_uri)
    assert auth.initialize()
    assert auth.create_user("vuser", 1, b"salt", _hash_password("password1", b"salt"))
    assert auth.save_session("token-v", "vuser", 1, 9999999999)
    assert auth.lookup_session("token-v")["username"] == "vuser"
    with psycopg.connect(fresh_uri) as connection:
        connection.execute("UPDATE api_user SET role=2 WHERE username='vuser'")
        connection.commit()
    assert auth.lookup_session("token-v")["role"] == 2
    assert auth.deactivate_user("vuser")
    assert auth.lookup_session("token-v") is None


def test_deactivate_rolls_back_if_session_delete_fails(fresh_uri):
    auth = PostgresAuthStore(fresh_uri)
    assert auth.initialize()
    assert auth.create_user("rfail", 1, b"salt", _hash_password("password1", b"salt"))
    assert auth.save_session("token-r", "rfail", 1, 9999999999)
    with psycopg.connect(fresh_uri) as connection:
        connection.execute(
            """
            CREATE OR REPLACE FUNCTION block_rfail_session() RETURNS trigger AS $$
            BEGIN
                IF OLD.username = 'rfail' THEN RAISE EXCEPTION 'blocked'; END IF;
                RETURN OLD;
            END; $$ LANGUAGE plpgsql
            """
        )
        connection.execute(
            "CREATE TRIGGER block_rfail BEFORE DELETE ON api_session "
            "FOR EACH ROW EXECUTE FUNCTION block_rfail_session()"
        )
        connection.commit()
    assert auth.deactivate_user("rfail") is False
    with psycopg.connect(fresh_uri) as connection:
        assert connection.execute(
            "SELECT active FROM api_user WHERE username='rfail'"
        ).fetchone()[0] is True
        assert connection.execute(
            "SELECT count(*) FROM api_session WHERE username='rfail'"
        ).fetchone()[0] == 1


def test_audit_verification_reads_more_than_1000_and_detects_old_tamper(fresh_uri):
    service = _service(fresh_uri)
    store = service.engineering.store
    previous = ""
    with psycopg.connect(fresh_uri) as connection:
        for index in range(1, 1006):
            body = {
                "record_type": "test", "record_id": "r", "revision": index,
                "actor": "a", "operation": "o", "result": "accepted",
                "digest": "d", "detail": {}, "previous_entry_hash": previous,
            }
            entry = sha256_hex(canonical_json(body))
            connection.execute(
                "INSERT INTO engineering_audit "
                "(record_type, record_id, revision, actor, operation, result, "
                "digest, previous_entry_hash, entry_hash, detail) "
                "VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,'{}'::jsonb)",
                ("test", "r", index, "a", "o", "accepted", "d", previous, entry),
            )
            previous = entry
        connection.commit()
    assert store.audit_count() == 1005
    assert store.verify_audit() is True
    with psycopg.connect(fresh_uri) as connection:
        connection.execute(
            "UPDATE engineering_audit SET entry_hash='tampered' WHERE id=1"
        )
        connection.commit()
    assert store.verify_audit() is False


def test_history_numeric_domain_and_rejection(fresh_uri):
    service = _service(fresh_uri)
    store = service.history_store
    with psycopg.connect(fresh_uri) as connection:
        connection.execute(
            "INSERT INTO history_session "
            "(session_id, installation_id, clock_domain, time_scale, origin, started_ns, started_at) "
            "VALUES ('s','i','real','1','simulado',0,now())"
        )
        connection.commit()
    sample = {
        "sample_id": "s1", "session_id": "s", "installation_id": "i",
        "asset_id": "a", "axis_id": "x", "magnitude": "speed_rpm",
        "unit": "rpm", "time_ns": 1, "wall_time": "2026-01-01T00:00:00+00:00",
        "sequence": 1, "value": "1.25", "sample_status": "valid",
        "quality": "valida", "data_mode": "simulado", "source_kind": "test",
        "source_ref": "x",
    }
    assert store.append_samples([sample]) == 1
    with psycopg.connect(fresh_uri) as connection:
        assert str(connection.execute(
            "SELECT value_numeric FROM history_sample WHERE sample_id='s1'"
        ).fetchone()[0]) == "1.25"
    invalid = {**sample, "sample_id": "s2", "value": "1,25"}
    with pytest.raises(HistoryValidationError):
        store.append_samples([invalid])
    with psycopg.connect(fresh_uri) as connection:
        with pytest.raises(psycopg.errors.CheckViolation):
            connection.execute(
                "INSERT INTO history_sample "
                "(sample_id, session_id, installation_id, asset_id, magnitude, unit, "
                "time_ns, wall_time, sequence, value, sample_status, quality, data_mode, "
                "source_kind, source_ref) "
                "VALUES ('s3','s','i','a','speed_rpm','rpm',2,now(),2,'bad','valid','valida',"
                "'simulado','test','x')"
            )


def test_foreign_keys_reject_orphans(fresh_uri):
    service = _service(fresh_uri)
    assert service.engineering.store is not None
    with psycopg.connect(fresh_uri) as connection:
        with pytest.raises(psycopg.errors.ForeignKeyViolation):
            connection.execute(
                "INSERT INTO engineering_document "
                "(project_id, document_id, revision, sha256, bytes) "
                "VALUES ('missing','d',1,'aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa',1)"
            )
        connection.rollback()
        with pytest.raises(psycopg.errors.ForeignKeyViolation):
            connection.execute(
                "INSERT INTO history_sample "
                "(sample_id, session_id, installation_id, asset_id, magnitude, unit, "
                "time_ns, wall_time, sequence, value, value_numeric, sample_status, "
                "quality, data_mode, source_kind, source_ref) "
                "VALUES ('s','missing','i','a','speed_rpm','rpm',1,now(),1,'1',1,"
                "'valid','valida','simulado','test','x')"
            )
