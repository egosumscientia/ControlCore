"""C01/C02 portfolio HTTP surface."""

from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from spatial_store import InMemorySpatialStore

from test_b47_contract import base_document, catalog as spatial_catalog


@pytest.fixture()
def client():
    user_directory.reset(); session_store.clear(); access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    service.spatial_store = InMemorySpatialStore()
    service.spatial_available = True
    service.portfolio.engineering = service.engineering
    service.portfolio.spatial_store = service.spatial_store
    app = create_app(service)
    with TestClient(app) as test_client:
        yield test_client


def login(client, username):
    response = client.post("/api/v1/auth/login", json={"username": username, "password": f"{username}-local"})
    assert response.status_code == 200, response.text
    return response.json()["token"]


def headers(token):
    return {"Authorization": f"Bearer {token}"}


def test_portfolio_install_simulate_and_restore(client):
    operator = login(client, "operator")
    technician = login(client, "technician")
    listing = client.get("/api/v1/portfolio", headers=headers(operator))
    assert listing.status_code == 200
    assert len(listing.json()) == 8
    assert all(not item["installed"] for item in listing.json())
    denied = client.post("/api/v1/portfolio/install", json={"projects": [{"code": "CC-P01", "document": base_document(), "catalog": spatial_catalog()}]}, headers=headers(operator))
    assert denied.status_code == 403
    installed = client.post("/api/v1/portfolio/install", json={"projects": [{"code": "CC-P01", "document": base_document(), "catalog": spatial_catalog()}]}, headers=headers(technician))
    assert installed.status_code == 200, installed.text
    assert installed.json()["projects"][0]["status"] == "installed"
    listed = client.get("/api/v1/portfolio", headers=headers(operator)).json()
    assert listed[0]["installed"] is True
    assert listed[0]["application_id"] == "app-CC-P01"
    assert listed[0]["sequence_id"] == "seq-CC-P01"
    again = client.post("/api/v1/portfolio/install", json={"projects": [{"code": "CC-P01", "document": base_document(), "catalog": spatial_catalog()}]}, headers=headers(technician))
    assert again.json()["projects"][0]["status"] == "existing"
    simulated = client.post("/api/v1/portfolio/CC-P01/simulate", json={"seed": 11}, headers=headers(operator))
    assert simulated.status_code == 200, simulated.text
    assert simulated.json()["trace"]
    run_id = simulated.json()["run_id"]
    latest = client.get("/api/v1/portfolio/CC-P01/latest" if False else "/api/v1/portfolio/CC-P01/simulation/latest", headers=headers(operator))
    assert latest.status_code == 200
    assert latest.json()["record_id"] == run_id
    restored = client.post("/api/v1/portfolio/CC-P01/restore", headers=headers(technician))
    assert restored.status_code == 200, restored.text
    cloned = client.post("/api/v1/portfolio/CC-P01/clone", json={"code": "CC-P01-CLONE", "name": "Bombeo clonado"}, headers=headers(technician))
    assert cloned.status_code == 200, cloned.text
    assert cloned.json()["spatial_id"] == "spatial:CC-P01-CLONE"
