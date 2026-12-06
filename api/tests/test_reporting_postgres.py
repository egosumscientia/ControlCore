from __future__ import annotations

import os

import pytest
from fastapi.testclient import TestClient

psycopg = pytest.importorskip("psycopg")

from history_store import PostgresHistoryStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(not PG_URI, reason="CONTROLCORE_PG_URI is required")


def headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def login(client: TestClient, username: str) -> str:
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": f"{username}-local"},
    )
    assert response.status_code == 200, response.text
    return response.json()["token"]


def test_postgres_history_persists_across_service_restart():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    assert service.db_available
    assert service.history_persistent
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        client.post("/api/v1/commands", json={"type": "enable", "reference_rpm": 0}, headers=headers(operator))
        service.history_capture()
        service.advance(300)
        service.history_capture()
        session_id = service.history.session["session_id"]
        samples = service.history_store.query_samples(
            installation_id="lab", session_id=session_id, start_ns=0, end_ns=10**18
        )
        assert samples["records"]
        states = service.history_store.query_states(
            installation_id="lab", session_id=session_id, start_ns=0, end_ns=10**18
        )
        assert states["records"]

    fresh = PostgresHistoryStore(PG_URI)
    assert fresh.initialize()
    persisted = fresh.query_samples(
        installation_id="lab", session_id=session_id, start_ns=0, end_ns=10**18
    )
    assert persisted["records"]
    assert persisted["records"][0]["sample_id"].startswith("sample-")
    session = fresh.get_session(session_id)
    assert session is not None
    assert session["installation_id"] == "lab"
    status = fresh.retention_status()
    assert status["samples"] >= 1


def test_postgres_report_statistics_series_power_and_archive():
    from datetime import datetime, timedelta, timezone

    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    assert service.history_persistent
    app = create_app(service)
    now = datetime.now(timezone.utc).replace(microsecond=0)
    with TestClient(app) as client:
        operator = login(client, "operator")
        client.post("/api/v1/commands", json={"type": "enable", "reference_rpm": 0}, headers=headers(operator))
        client.post("/api/v1/commands", json={"type": "start", "reference_rpm": 300}, headers=headers(operator))
        service.advance(400)
        service.history_capture()
        service.advance(400)
        service.history_capture()
        body = {
            "families": ["R-MAG-01", "R-MAG-04", "R-OPE-02"],
            "scope": {"installation_id": "lab", "asset_ids": ["core-01"]},
            "period": {
                "start": (now - timedelta(hours=1)).isoformat(),
                "end": (now + timedelta(hours=1)).isoformat(),
                "timezone": "UTC",
                "granularity": "hour",
            },
            "options": {"include_simulated": True},
            "template": "mantenimiento-mensual",
        }
        preview = client.post("/api/v1/reports/preview", json=body, headers=headers(operator))
        assert preview.status_code == 200, preview.text
        document = preview.json()
        assert document["sections"]
        assert any(section["family"] == "R-MAG-01" for section in document["sections"])
        admin = login(client, "admin")
        archived = client.post(
            "/api/v1/reports/archive",
            json={"document": document, "reason": "postgres"},
            headers=headers(admin),
        )
        assert archived.status_code == 200, archived.text
        technician = login(client, "technician")
        listed = client.get("/api/v1/reports/archive?installation_id=lab", headers=headers(technician))
        assert listed.status_code == 200
        assert listed.json()
