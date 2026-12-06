from __future__ import annotations

import os
import uuid

import pytest
from fastapi.testclient import TestClient

psycopg = pytest.importorskip("psycopg")

from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(not PG_URI, reason="CONTROLCORE_PG_URI is required")

from tests.test_spatial_api import catalog, document  # noqa: E402


def headers(token):
    return {"Authorization": f"Bearer {token}"}


def login(client, username):
    response = client.post("/api/v1/auth/login", json={"username": username, "password": f"{username}-local"})
    assert response.status_code == 200, response.text
    return response.json()["token"]


def test_postgres_spatial_revisions_conflict_and_bundle():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    assert service.db_available
    assert service.spatial_available
    app = create_app(service)
    spatial_id = f"sp:pg:{uuid.uuid4().hex[:10]}"
    value = document()
    value["spatial_id"] = spatial_id
    with TestClient(app) as client:
        technician = login(client, "technician")
        operator = login(client, "operator")
        created = client.post("/api/v1/spatial", json={"document": value, "catalog": catalog()}, headers=headers(technician))
        assert created.status_code == 201, created.text
        value["placements"][0]["anchor_mm"] = {"x": 1200, "y": 1300}
        saved = client.put(f"/api/v1/spatial/{spatial_id}", json={"document": value, "catalog": catalog(), "expected_revision": 1}, headers=headers(technician))
        assert saved.status_code == 200, saved.text
        conflict = client.put(f"/api/v1/spatial/{spatial_id}", json={"document": value, "catalog": catalog(), "expected_revision": 1}, headers=headers(technician))
        assert conflict.status_code == 409
        history = client.get(f"/api/v1/spatial/{spatial_id}/revisions", headers=headers(operator)).json()
        assert [entry["revision"] for entry in history] == [2, 1]
        exported = client.get(f"/api/v1/spatial/{spatial_id}/export", headers=headers(operator))
        assert exported.status_code == 200
        assert len(exported.json()["sha256"]) == 64
        audit = client.get(f"/api/v1/spatial/{spatial_id}/audit", headers=headers(technician)).json()
        assert audit[0]["operation"] == "save"
        assert audit[-1]["operation"] == "create"
