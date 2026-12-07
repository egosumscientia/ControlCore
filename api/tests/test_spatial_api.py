from __future__ import annotations

import base64
import io
import json
import zipfile

import pytest
from fastapi.testclient import TestClient

from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from spatial_contract import canonical_json, document_digest, export_bundle, import_bundle, seal_document, validate_document
from spatial_store import InMemorySpatialStore


def catalog():
    port = lambda pid, domain, types: {
        "port_id": pid, "label": pid, "domain": domain,
        "connection_types": types, "position_mm": {"x": 0, "y": 0},
        "direction": "left", "max_connections": 4,
    }
    return {
        "contract": "controlcore.symbols/1", "schema_version": 1,
        "id": "controlcore.test", "version": "1.0.0", "fallback_id": "cc.fallback",
        "symbols": {
            "cc.fallback": {"id": "cc.fallback", "ports": []},
            "cc.motor.dc.pm": {
                "id": "cc.motor.dc.pm",
                "ports": [port("power", "electrical", ["power_dc"]), port("shaft", "mechanical", ["coupling"])],
            },
        },
        "entries": [],
    }


def document():
    return {
        "contract": "controlcore.spatial/1", "schema_version": 1,
        "spatial_id": "sp:test", "revision": 1, "title": "Prueba",
        "units": {"length": "mm", "angle": "deg"},
        "coordinate_system": {"x": "right", "y": "up", "rotation": "counterclockwise"},
        "frames": [
            {"frame_id": "site:1", "kind": "site", "parent_id": None, "origin_mm": {"x": 0, "y": 0}, "rotation_deg": 0},
            {"frame_id": "level:1", "kind": "level", "parent_id": "site:1", "origin_mm": {"x": 0, "y": 0}, "rotation_deg": 0,
             "extent_mm": {"x": 0, "y": 0, "width": 10000, "height": 10000}},
        ],
        "placements": [
            {"placement_id": "m1", "frame_id": "level:1", "equipment_ref": "func:m1", "symbol_id": "cc.motor.dc.pm",
             "anchor_mm": {"x": 1000, "y": 1000}, "rotation_deg": 0,
             "footprint_mm": {"x": -100, "y": -100, "width": 200, "height": 200}, "layer_id": "equipment", "z_index": 1},
            {"placement_id": "m2", "frame_id": "level:1", "equipment_ref": "func:m2", "symbol_id": "cc.motor.dc.pm",
             "anchor_mm": {"x": 3000, "y": 1000}, "rotation_deg": 0,
             "footprint_mm": {"x": -100, "y": -100, "width": 200, "height": 200}, "layer_id": "equipment", "z_index": 1},
        ],
        "routes": [
            {"route_id": "r1", "domain": "electrical", "connection_type": "power_dc", "layer_id": "connection",
             "from": {"kind": "port", "placement_id": "m1", "port_id": "power"},
             "to": {"kind": "port", "placement_id": "m2", "port_id": "power"},
             "waypoints_mm": [{"x": 1000, "y": 1000}, {"x": 3000, "y": 1000}]},
        ],
        "layers": [
            {"layer_id": "structure", "name": "Estructura", "kind": "structure", "order": 10, "visible": True, "locked": False},
            {"layer_id": "equipment", "name": "Equipos", "kind": "equipment", "order": 20, "visible": True, "locked": False},
            {"layer_id": "connection", "name": "Conexiones", "kind": "connection", "order": 30, "visible": True, "locked": False},
        ],
        "annotations": [], "groups": [],
        "bindings": {"equipment": [{"spatial_id": "m1", "functional_id": "func:m1", "role": "motor"},
                                   {"spatial_id": "m2", "functional_id": "func:m2", "role": "motor"}],
                     "telemetry": [], "alarms": [], "controls": []},
        "metadata": {}, "integrity": {"algorithm": "SHA-256", "digest": ""},
    }


@pytest.fixture()
def app():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    service.spatial_store = InMemorySpatialStore()
    service.spatial_available = True
    return create_app(service)


@pytest.fixture()
def client(app):
    with TestClient(app) as test_client:
        yield test_client


def login(client, username):
    response = client.post("/api/v1/auth/login", json={"username": username, "password": f"{username}-local"})
    assert response.status_code == 200, response.text
    return response.json()["token"]


def headers(token):
    return {"Authorization": f"Bearer {token}"}


def test_spatial_requires_roles_and_persists_revisions(client):
    operator = login(client, "operator")
    technician = login(client, "technician")
    assert client.post("/api/v1/spatial", json={"document": document(), "catalog": catalog()}, headers=headers(operator)).status_code == 403
    created = client.post("/api/v1/spatial", json={"document": document(), "catalog": catalog()}, headers=headers(technician))
    assert created.status_code == 201, created.text
    assert created.json()["revision"] == 1
    stored = client.get("/api/v1/spatial/sp:test", headers=headers(operator))
    assert stored.status_code == 200
    assert stored.json()["document"]["placements"][0]["anchor_mm"] == {"x": 1000, "y": 1000}

    updated = document()
    updated["placements"][0]["anchor_mm"] = {"x": 1500, "y": 1200}
    saved = client.put("/api/v1/spatial/sp:test", json={"document": updated, "catalog": catalog(), "expected_revision": 1}, headers=headers(technician))
    assert saved.status_code == 200, saved.text
    assert saved.json()["revision"] == 2
    conflict = client.put("/api/v1/spatial/sp:test", json={"document": updated, "catalog": catalog(), "expected_revision": 1}, headers=headers(technician))
    assert conflict.status_code == 409
    revisions = client.get("/api/v1/spatial/sp:test/revisions", headers=headers(operator))
    assert [entry["revision"] for entry in revisions.json()] == [2, 1]
    revision_one = client.get("/api/v1/spatial/sp:test/revisions/1", headers=headers(operator))
    assert revision_one.json()["document"]["placements"][0]["anchor_mm"] == {"x": 1000, "y": 1000}
    assert client.get("/api/v1/spatial/sp:test/audit", headers=headers(technician)).json()[0]["operation"] == "save"


def test_spatial_rejects_invalid_document_and_integrity(client):
    technician = login(client, "technician")
    missing_port = document()
    missing_port["routes"][0]["from"]["port_id"] = "nope"
    response = client.post("/api/v1/spatial", json={"document": missing_port, "catalog": catalog()}, headers=headers(technician))
    assert response.status_code == 422
    codes = {issue["code"] for issue in response.json()["error"]["details"]["issues"]}
    assert "SPATIAL_PORT_MISSING" in codes

    data = export_bundle(seal_document(document()), catalog(), "bnd-bad", "test")
    source = zipfile.ZipFile(io.BytesIO(data))
    tampered = io.BytesIO()
    with zipfile.ZipFile(tampered, "w") as archive:
        for info in source.infolist():
            payload = source.read(info.filename)
            if info.filename == "spatial/scene.json":
                value = json.loads(payload)
                value["title"] = "manipulado"
                payload = json.dumps(value).encode()
            archive.writestr(info, payload)
    response = client.post("/api/v1/spatial/import", json={"bundle_base64": base64.b64encode(tampered.getvalue()).decode()}, headers=headers(technician))
    assert response.status_code == 422


def test_bundle_export_is_deterministic_and_import_is_atomic(client):
    technician = login(client, "technician")
    operator = login(client, "operator")
    created = client.post("/api/v1/spatial", json={"document": document(), "catalog": catalog()}, headers=headers(technician))
    assert created.status_code == 201
    first = client.get("/api/v1/spatial/sp:test/export", headers=headers(operator)).json()
    second = client.get("/api/v1/spatial/sp:test/export", headers=headers(operator)).json()
    assert first["sha256"] == second["sha256"]
    data = base64.b64decode(first["bundle_base64"])
    parsed_document, parsed_catalog, manifest = import_bundle(data)
    assert parsed_document["spatial_id"] == "sp:test"
    assert manifest["contract"] == "controlcore.spatial.bundle/1"
    imported = client.post("/api/v1/spatial/import", json={"bundle_base64": first["bundle_base64"]}, headers=headers(technician))
    assert imported.status_code == 200, imported.text
    assert imported.json()["revision"] == 2

    broken = io.BytesIO()
    with zipfile.ZipFile(broken, "w") as archive:
        archive.writestr("manifest.json", json.dumps({"contract": "controlcore.spatial.bundle/1", "schema_version": 1, "entries": []}))
        archive.writestr("../escape.json", "{}")
    response = client.post("/api/v1/spatial/import", json={"bundle_base64": base64.b64encode(broken.getvalue()).decode()}, headers=headers(technician))
    assert response.status_code == 422


def test_canonical_digest_is_stable():
    first = seal_document(document())
    second = seal_document(json.loads(canonical_json(first)))
    assert first["integrity"]["digest"] == second["integrity"]["digest"] == document_digest(second)
    assert validate_document(first, catalog()) == []


def test_angle_rounding_never_returns_360():
    from spatial_contract import _angle

    assert _angle(-0.0004) == 0.0
    assert _angle(359.9999) == 0.0
    assert _angle(360.0004) == 0.0
