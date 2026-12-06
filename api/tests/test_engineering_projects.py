from __future__ import annotations

import time

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService


def project_document(*, assets: int = 1, spatial_id: str = "sp:line-1") -> dict:
    asset_list = []
    for index in range(assets):
        asset_list.append({
            "asset_id": f"asset-{index:04d}",
            "name": f"Motor {index}",
            "asset_kind": "motor",
            "family": "dc",
            "variant": "pm",
            "catalog_ref": {"kind": "catalog_component", "id": "b22-motor-dc-gr63x55", "revision": "3"},
            "axis_ids": [f"axis-{index:04d}"],
            "parent_asset_id": None,
            "status": "activo",
        })
    return {
        "schema_version": "controlcore.project/1",
        "record_id": "prj-line-1",
        "revision": 1,
        "content_hash": "",
        "previous_revision": None,
        "status": "borrador",
        "created_at": "2026-12-06T08:00:00-05:00",
        "created_by": "technician",
        "approved_by": None,
        "approved_at": None,
        "project": {
            "project_id": "prj-line-1",
            "code": "LINEA-01",
            "name": "Línea de transporte",
            "customer_ref": None,
            "timezone": "America/Bogota",
            "description": "Proyecto de prueba",
        },
        "scope": {
            "installation_ids": ["inst-01"],
            "asset_ids": [item["asset_id"] for item in asset_list],
            "axis_ids": [item["axis_ids"][0] for item in asset_list],
        },
        "installations": [{
            "installation_id": "inst-01",
            "name": "Instalación 1",
            "site": "Planta",
            "spatial_id": spatial_id,
            "timezone": "America/Bogota",
            "asset_ids": [item["asset_id"] for item in asset_list],
            "status": "activa",
        }],
        "assets": asset_list,
        "configurations": [{"kind": "b17_configuration", "id": "cfg-001", "revision": "12"}],
        "scenarios": [{"kind": "scenario", "id": "scn-001", "revision": "2"}],
        "documents": [{
            "document_id": "doc-001", "name": "Memoria", "sha256": "a" * 64,
            "bytes": 1024, "revision": 1, "media_type": "application/pdf",
        }],
        "permissions": [],
        "traceability": [{
            "requirement_id": "REQ-B41-001",
            "artifact_ref": {"kind": "project", "id": "prj-line-1", "revision": "1"},
            "status": "cubierto",
        }],
        "provenance": {"origin": "humano", "tool": None, "source_refs": []},
        "integrity": {"algorithm": "SHA-256", "digest": ""},
    }


@pytest.fixture()
def app():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    service.engineering.runtime = None
    return create_app(service)


@pytest.fixture()
def client(app):
    with TestClient(app) as test_client:
        yield test_client


def login(client, username: str) -> str:
    response = client.post("/api/v1/auth/login", json={"username": username, "password": f"{username}-local"})
    assert response.status_code == 200, response.text
    return response.json()["token"]


def headers(token: str) -> dict:
    return {"Authorization": f"Bearer {token}"}


def references() -> dict:
    return {
        "spatial_ids": ["sp:line-1"],
        "configuration_ids": ["cfg-001"],
        "scenario_ids": ["scn-001"],
    }


def test_project_create_requires_roles_and_validates_identity(client):
    operator = login(client, "operator")
    technician = login(client, "technician")
    denied = client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=headers(operator))
    assert denied.status_code == 403
    created = client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=headers(technician))
    assert created.status_code == 201, created.text
    body = created.json()
    assert body["revision"] == 1
    assert body["status"] == "borrador"
    assert body["document"]["content_hash"].startswith("sha256:")
    assert body["document"]["project"]["project_id"] == "prj-line-1"

    duplicate = client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=headers(technician))
    assert duplicate.status_code == 409
    assert duplicate.json()["error"]["code"] == "PROJECT_REFERENCE_DUPLICATE"


def test_project_rejects_missing_references_and_parent_cycles(client):
    technician = login(client, "technician")
    missing = project_document(spatial_id="sp:missing")
    rejected = client.post("/api/v1/engineering/projects", json={"document": missing, "references": references()}, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "PROJECT_REFERENCE_MISSING"

    cyclic = project_document()
    cyclic["assets"].append({
        "asset_id": "asset-child", "name": "Hijo", "asset_kind": "load",
        "parent_asset_id": "asset-0000", "status": "activo",
    })
    cyclic["assets"][0]["parent_asset_id"] = "asset-child"
    cyclic["installations"][0]["asset_ids"].append("asset-child")
    cyclic["scope"]["asset_ids"].append("asset-child")
    rejected = client.post("/api/v1/engineering/projects", json={"document": cyclic, "references": references()}, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "PROJECT_REFERENCE_CYCLE"


def test_project_list_get_and_thousand_asset_budget(client):
    technician = login(client, "technician")
    document = project_document(assets=1000)
    document["installations"][0]["asset_ids"] = [item["asset_id"] for item in document["assets"]]
    start = time.perf_counter()
    created = client.post("/api/v1/engineering/projects", json={"document": document, "references": references()}, headers=headers(technician))
    elapsed = time.perf_counter() - start
    assert created.status_code == 201, created.text[:500]
    assert elapsed < 0.5, elapsed
    listed = client.get("/api/v1/engineering/projects", headers=headers(technician))
    assert listed.status_code == 200
    assert listed.json()[0]["project_id"] == "prj-line-1"
    fetched = client.get("/api/v1/engineering/projects/prj-line-1", headers=headers(technician))
    assert fetched.status_code == 200
    assert len(fetched.json()["document"]["assets"]) == 1000
