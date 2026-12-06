from __future__ import annotations

import base64
import json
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
        "scenarios": [{"kind": "scenario", "id": "scn-001", "revision": "2", "content_hash": "sha256:" + "c" * 64}],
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


def _create(client, technician, document=None):
    response = client.post(
        "/api/v1/engineering/projects",
        json={"document": document or project_document(), "references": references()},
        headers=headers(technician),
    )
    assert response.status_code == 201, response.text
    return response.json()


def test_revisions_are_optimistic_and_frozen_in_review(client):
    technician = login(client, "technician")
    admin = login(client, "admin")
    created = _create(client, technician)
    updated = project_document()
    updated["project"]["name"] = "Línea revisada"
    saved = client.put(
        "/api/v1/engineering/projects/prj-line-1",
        json={"document": updated, "expected_revision": 1, "references": references()},
        headers=headers(technician),
    )
    assert saved.status_code == 200, saved.text
    assert saved.json()["revision"] == 2
    conflict = client.put(
        "/api/v1/engineering/projects/prj-line-1",
        json={"document": updated, "expected_revision": 1, "references": references()},
        headers=headers(technician),
    )
    assert conflict.status_code == 409
    assert conflict.json()["error"]["code"] == "PROJECT_REVISION_CONFLICT"

    submitted = client.post(
        "/api/v1/engineering/projects/prj-line-1/status",
        json={"status": "en_revision"}, headers=headers(technician),
    )
    assert submitted.status_code == 200, submitted.text
    frozen = client.put(
        "/api/v1/engineering/projects/prj-line-1",
        json={"document": updated, "expected_revision": 3, "references": references()},
        headers=headers(technician),
    )
    assert frozen.status_code == 409
    assert frozen.json()["error"]["code"] == "PROJECT_IMMUTABLE"

    approved = client.post(
        "/api/v1/engineering/projects/prj-line-1/status",
        json={"status": "aprobado"}, headers=headers(admin),
    )
    assert approved.status_code == 200, approved.text
    assert approved.json()["status"] == "aprobado"
    assert approved.json()["document"]["approved_by"] == "admin"


def test_branch_compare_and_rollback_preserve_lineage(client):
    technician = login(client, "technician")
    admin = login(client, "admin")
    _create(client, technician)
    first = project_document()
    first["project"]["name"] = "Revisión A"
    client.put(
        "/api/v1/engineering/projects/prj-line-1",
        json={"document": first, "expected_revision": 1, "references": references()},
        headers=headers(technician),
    )
    second = project_document()
    second["project"]["name"] = "Revisión B"
    client.put(
        "/api/v1/engineering/projects/prj-line-1",
        json={"document": second, "expected_revision": 2, "references": references()},
        headers=headers(technician),
    )
    comparison = client.get(
        "/api/v1/engineering/projects/prj-line-1/compare?from_revision=2&to_revision=3",
        headers=headers(technician),
    )
    assert comparison.status_code == 200
    assert any(change["field"] == "project" for change in comparison.json()["changes"])
    rolled = client.post(
        "/api/v1/engineering/projects/prj-line-1/rollback",
        json={"target_revision": 2}, headers=headers(technician),
    )
    assert rolled.status_code == 200, rolled.text
    assert rolled.json()["revision"] == 4
    assert rolled.json()["document"]["previous_revision"] == 3

    client.post("/api/v1/engineering/projects/prj-line-1/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/projects/prj-line-1/status", json={"status": "aprobado"}, headers=headers(admin))
    branch = client.post("/api/v1/engineering/projects/prj-line-1/branch", headers=headers(technician))
    assert branch.status_code == 200, branch.text
    assert branch.json()["status"] == "borrador"
    assert branch.json()["document"]["previous_revision"] == 6


def test_simulated_scenario_requires_seed(client):
    technician = login(client, "technician")
    document = project_document()
    document["scenarios"][0]["data_mode"] = "simulado"
    rejected = client.post(
        "/api/v1/engineering/projects",
        json={"document": document, "references": references()},
        headers=headers(technician),
    )
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "PROJECT_SCHEMA_INVALID"


def test_permissions_audit_documents_and_traceability(client):
    technician = login(client, "technician")
    operator = login(client, "operator")
    admin = login(client, "admin")
    _create(client, technician)

    denied = client.put(
        "/api/v1/engineering/projects/prj-line-1/permissions",
        json={"permissions": [{"subject": "operator", "capabilities": ["project.write"]}]},
        headers=headers(technician),
    )
    assert denied.status_code == 403
    granted = client.put(
        "/api/v1/engineering/projects/prj-line-1/permissions",
        json={"permissions": [{"subject": "operator", "capabilities": ["project.write"]}]},
        headers=headers(admin),
    )
    assert granted.status_code == 200, granted.text
    document = project_document()
    document["documents"] = []
    written = client.put(
        "/api/v1/engineering/projects/prj-line-1",
        json={"document": document, "expected_revision": granted.json()["revision"], "references": references()},
        headers=headers(operator),
    )
    assert written.status_code == 200, written.text

    added = client.post(
        "/api/v1/engineering/projects/prj-line-1/documents",
        json={"document": {
            "document_id": "doc-002", "name": "Esquema", "sha256": "b" * 64,
            "bytes": 2048, "revision": 1, "media_type": "application/pdf",
        }},
        headers=headers(technician),
    )
    assert added.status_code == 200, added.text
    assert any(item["document_id"] == "doc-002" for item in added.json()["document"]["documents"])

    audit = client.get("/api/v1/engineering/projects/prj-line-1/audit", headers=headers(admin))
    assert audit.status_code == 200
    assert len(audit.json()) >= 4
    verified = client.get("/api/v1/engineering/audit/verify", headers=headers(admin))
    assert verified.status_code == 200
    assert verified.json()["valid"] is True

    trace = client.get("/api/v1/engineering/projects/prj-line-1/traceability", headers=headers(technician))
    assert trace.status_code == 200
    assert trace.json()["coverage"]["requirements"] == 1
    assert trace.json()["coverage"]["covered"] == 1


def test_bundle_clone_archive_and_import_are_deterministic(client, app):
    technician = login(client, "technician")
    admin = login(client, "admin")
    _create(client, technician)
    first = client.get("/api/v1/engineering/projects/prj-line-1/export", headers=headers(technician))
    second = client.get("/api/v1/engineering/projects/prj-line-1/export", headers=headers(technician))
    assert first.status_code == 200, first.text
    assert first.json()["sha256"] == second.json()["sha256"]
    assert first.json()["bytes"] > 0

    cloned = client.post(
        "/api/v1/engineering/projects/prj-line-1/clone",
        json={"project_id": "prj-line-2", "code": "LINEA-02", "name": "Copia"},
        headers=headers(technician),
    )
    assert cloned.status_code == 201, cloned.text
    assert cloned.json()["revision"] == 1
    assert cloned.json()["document"]["project"]["name"] == "Copia"

    archived = client.post("/api/v1/engineering/projects/prj-line-2/archive", headers=headers(admin))
    assert archived.status_code == 200, archived.text
    assert archived.json()["status"] == "archivado"
    frozen = client.put(
        "/api/v1/engineering/projects/prj-line-2",
        json={"document": cloned.json()["document"], "expected_revision": 2},
        headers=headers(technician),
    )
    assert frozen.status_code == 409

    payload = first.json()
    app.state.service.engineering.store = InMemoryEngineeringStore()
    imported = client.post(
        "/api/v1/engineering/projects/import",
        json={"bundle_base64": payload["bundle_base64"]},
        headers=headers(technician),
    )
    assert imported.status_code == 201, imported.text
    assert imported.json()["project_id"] == "prj-line-1"
    assert imported.json()["status"] == "borrador"

    tampered = json.loads(base64.b64decode(payload["bundle_base64"]))
    tampered["project"]["project"]["name"] = "Alterado"
    rejected = client.post(
        "/api/v1/engineering/projects/import",
        json={"bundle_base64": base64.b64encode(json.dumps(tampered).encode()).decode()},
        headers=headers(technician),
    )
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "PROJECT_BUNDLE_INTEGRITY"


def test_document_content_is_persisted_and_hash_verified(client):
    import hashlib
    technician = login(client, "technician")
    _create(client, technician)
    content = b"memoria tecnica de auditoria"
    digest = "sha256:" + hashlib.sha256(content).hexdigest()
    document = {
        "document_id": "doc-content", "name": "Memoria", "sha256": digest,
        "bytes": len(content), "revision": 1, "media_type": "text/plain",
        "content_base64": base64.b64encode(content).decode("ascii"),
    }
    added = client.post("/api/v1/engineering/projects/prj-line-1/documents", json={"document": document}, headers=headers(technician))
    assert added.status_code == 200, added.text
    fetched = client.get("/api/v1/engineering/projects/prj-line-1/documents/doc-content", headers=headers(technician))
    assert fetched.status_code == 200, fetched.text
    assert base64.b64decode(fetched.json()["content_base64"]) == content
    assert fetched.json()["content_available"] is True

    tampered = {**document, "document_id": "doc-bad", "content_base64": base64.b64encode(b"otro").decode("ascii")}
    rejected = client.post("/api/v1/engineering/projects/prj-line-1/documents", json={"document": tampered}, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "PROJECT_DOCUMENT_INTEGRITY"
