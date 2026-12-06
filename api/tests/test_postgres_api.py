from __future__ import annotations

import os

import pytest
from fastapi.testclient import TestClient

psycopg = pytest.importorskip("psycopg")

from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(
    not PG_URI, reason="CONTROLCORE_PG_URI is required for PostgreSQL tests"
)


def headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def login(client: TestClient, username: str) -> str:
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": f"{username}-local"},
    )
    assert response.status_code == 200, response.text
    return response.json()["token"]


def test_postgres_health_config_audit_events_alarms_and_append_only():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    assert service.db_available
    app = create_app(service)
    with TestClient(app) as client:
        health = client.get("/api/v1/health").json()
        assert health["status"] == "ok"
        assert health["postgres"] == "online"
        assert health["degraded"] is False

        technician = login(client, "technician")
        changed = client.put(
            "/api/v1/config",
            headers=headers(technician),
            json={
                "updates": {"speed_kp": 0.017},
                "reason": "postgres integration",
                "authorization_id": "AUTH-PG-1",
            },
        )
        assert changed.status_code == 200, changed.text
        assert changed.json()["accepted"] is True
        assert changed.json()["version"] == 2

        client.post(
            "/api/v1/commands",
            headers=headers(technician),
            json={"type": "enable", "reference_rpm": 0},
        )
        service.advance(30)
        client.get("/api/v1/health")

        admin = login(client, "admin")
        client.post(
            "/api/v1/lab/communication",
            headers=headers(admin),
            json={"available": True},
        )
        client.post(
            "/api/v1/lab/communication",
            headers=headers(admin),
            json={"available": False},
        )
        client.get("/api/v1/health")

        assert client.get("/api/v1/events", headers=headers(technician)).json()
        audit = client.get("/api/v1/audit", headers=headers(technician)).json()
        assert any(item["parameter"] == "speed_kp" for item in audit)
        versions = client.get(
            "/api/v1/config/versions", headers=headers(technician)
        ).json()
        assert versions and versions[0]["version"] == 2

        created = client.post(
            "/api/v1/users",
            headers=headers(admin),
            json={
                "username": "pg-operator",
                "role": "operator",
                "password": "pg-operator-local",
            },
        )
        assert created.status_code == 200, created.text
        pg_login = client.post(
            "/api/v1/auth/login",
            json={"username": "pg-operator", "password": "pg-operator-local"},
        )
        assert pg_login.status_code == 200
        pg_token = pg_login.json()["token"]
        session_store.clear()
        recovered = client.get(
            "/api/v1/state", headers=headers(pg_token)
        )
        assert recovered.status_code == 200
        assert (
            client.delete(
                "/api/v1/users/pg-operator", headers=headers(admin)
            ).status_code
            == 200
        )
        assert (
            client.post(
                "/api/v1/auth/login",
                json={"username": "pg-operator", "password": "pg-operator-local"},
            ).status_code
            == 401
        )

    with psycopg.connect(PG_URI, autocommit=True) as connection:
        with connection.cursor() as cursor:
            cursor.execute("SELECT version, sha256 FROM config_version ORDER BY version")
            versions = cursor.fetchall()
            assert (2, versions[-1][1]) == versions[-1]
            cursor.execute(
                "SELECT actor, parameter, has_values FROM config_audit WHERE parameter='speed_kp'"
            )
            audit_rows = cursor.fetchall()
            assert audit_rows
            actor, parameter, has_values = audit_rows[-1]
            if isinstance(actor, bytes):
                actor = actor.decode()
            if isinstance(parameter, bytes):
                parameter = parameter.decode()
            assert (actor, parameter, has_values) == (
                "technician",
                "speed_kp",
                True,
            )
            cursor.execute("SELECT count(*) FROM event_log")
            assert cursor.fetchone()[0] > 0
            cursor.execute("SELECT count(*) FROM api_user WHERE username='pg-operator'")
            assert cursor.fetchone()[0] == 1
            cursor.execute("SELECT active FROM api_user WHERE username='pg-operator'")
            assert cursor.fetchone()[0] is False
            cursor.execute(
                "SELECT count(*) FROM api_session WHERE username='pg-operator'"
            )
            assert cursor.fetchone()[0] == 0
            cursor.execute("SELECT count(*) FROM api_session")
            assert cursor.fetchone()[0] >= 1
            cursor.execute("SELECT max(version) FROM schema_migration")
            assert cursor.fetchone()[0] >= 3
            cursor.execute("SELECT code, state FROM alarm_state")
            alarms = cursor.fetchall()
            assert any(
                (code.decode() if isinstance(code, bytes) else code)
                == "communication_loss"
                for code, _ in alarms
            )
            with pytest.raises(Exception):
                cursor.execute("UPDATE event_log SET code='tampered'")


def test_postgres_family_configuration_audit_recovery_and_phase_loss():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    assert service.db_available
    app = create_app(service)
    with TestClient(app) as client:
        technician = login(client, "technician")
        admin = login(client, "admin")
        selected = client.post(
            "/api/v1/lab/family/select",
            headers=headers(technician),
            json={
                "family": "pmsm",
                "variant": "spm",
                "reason": "PG family selection",
                "authorization_id": "AUTH-PG-FAMILY",
            },
        )
        assert selected.status_code == 200, selected.text
        assert selected.json()["family"] == "pmsm"
        assert selected.json()["accepted"] is True
        client.post(
            "/api/v1/lab/family/command",
            headers=headers(technician),
            json={"type": "enable", "reference_rpm": 0},
        )
        client.post(
            "/api/v1/lab/family/command",
            headers=headers(technician),
            json={"type": "start", "reference_rpm": 500},
        )
        family = client.post(
            "/api/v1/lab/family/advance",
            headers=headers(technician),
            json={"milliseconds": 1200},
        ).json()
        assert family["state"] == "RUNNING"
        assert abs(family["speed_rpm"] - 500.0) < 25.0

        induction = client.post(
            "/api/v1/lab/family/select",
            headers=headers(technician),
            json={
                "family": "induction",
                "variant": "squirrel_cage",
                "reason": "PG family selection",
                "authorization_id": "AUTH-PG-FAMILY",
            },
        )
        assert induction.status_code == 200, induction.text
        client.post(
            "/api/v1/lab/family/command",
            headers=headers(technician),
            json={"type": "enable", "reference_rpm": 0},
        )
        client.post(
            "/api/v1/lab/family/command",
            headers=headers(technician),
            json={"type": "start", "reference_rpm": 500},
        )
        client.post(
            "/api/v1/lab/family/advance",
            headers=headers(technician),
            json={"milliseconds": 1000},
        )
        client.post(
            "/api/v1/lab/family/fault",
            headers=headers(admin),
            json={"fault": "phase_loss", "active": True},
        )
        final = client.post(
            "/api/v1/lab/family/advance",
            headers=headers(technician),
            json={"milliseconds": 400},
        ).json()
        assert final["state"] == "FAULT"
        assert final["family_fault"] == "PhaseLoss"
        assert final["family_latched"] is True

        audit = client.get("/api/v1/audit", headers=headers(technician)).json()
        assert any(item["parameter"] == "family_motor" for item in audit)
        events = client.get("/api/v1/events", headers=headers(technician)).json()
        assert any(str(item["correlation"]).startswith("family:") for item in events)
        alarms = client.get("/api/v1/alarms", headers=headers(technician)).json()
        family_alarms = [item for item in alarms if item["id"].startswith("family-")]
        assert family_alarms
        acknowledged = client.post(
            f"/api/v1/alarms/{family_alarms[0]['id']}/ack",
            headers=headers(admin),
        )
        assert acknowledged.status_code == 200, acknowledged.text

    # A new API process must recover the persisted family configuration.
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    recovered_service = RuntimeService(autostep=False)
    recovered = recovered_service.family_state()
    assert recovered["family"] == "induction"
    assert recovered["variant"] == "squirrel_cage"

    with psycopg.connect(PG_URI, autocommit=True) as connection:
        with connection.cursor() as cursor:
            cursor.execute(
                "SELECT parameter FROM config_audit WHERE parameter IN "
                "('family_motor','family_variant')"
            )
            rows = cursor.fetchall()
            assert len(rows) >= 2
            cursor.execute(
                "SELECT count(*) FROM event_log WHERE correlation LIKE 'family:%'"
            )
            assert cursor.fetchone()[0] > 0
            cursor.execute(
                "SELECT count(*) FROM alarm_state WHERE id LIKE 'family-%'"
            )
            assert cursor.fetchone()[0] > 0
