from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references


def payload() -> dict:
    return {
        "sequence": {
            "sequence_id": "seq-001", "project_id": "prj-line-1", "installation_id": "inst-01",
            "language": "sfc", "profile": "controlcore.sfc/1", "standard_ref": "IEC 61131-3 SFC; IEC 60848 GRAFCET",
            "status": "borrador",
        },
        "interface": {
            "inputs": [{"name": "start", "type": "bool", "unit": "1", "source_ref": "B16:start"}],
            "outputs": [{"name": "run", "command_ref": "cmd-run", "type": "bool"}],
            "internal_vars": [], "io_mapping": [], "axis_refs": [],
        },
        "steps": [
            {"step_id": "s0", "name": "Inicio", "initial": True, "actions": [{"qualifier": "N", "action_ref": "cmd-run", "duration_ms": None}], "position": {"x": 40, "y": 40}},
            {"step_id": "s1", "name": "Marcha", "initial": False, "actions": [{"qualifier": "S", "action_ref": "cmd-run", "duration_ms": None}], "position": {"x": 220, "y": 40}},
        ],
        "transitions": [
            {"transition_id": "t0", "source_step_ids": ["s0"], "target_step_ids": ["s1"], "condition": {"expression_ref": "e0", "expression": {"op": "eq", "left": {"var": "start"}, "right": {"const": True}}}},
            {"transition_id": "t1", "source_step_ids": ["s1"], "target_step_ids": ["s0"], "condition": {"expression_ref": "e1", "expression": {"op": "not", "arg": {"op": "eq", "left": {"var": "start"}, "right": {"const": True}}}}},
        ],
        "branches": [],
        "timing": {"scan_period_ms": 1, "time_base_ms": 1, "watchdog_ms": 10},
        "semantics": {"firing_policy": "deterministic_single_scan", "max_transitions_per_scan": 1},
    }


@pytest.fixture()
def app():
    user_directory.reset(); session_store.clear(); access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    service.engineering.runtime = None
    return create_app(service)


@pytest.fixture()
def client(app):
    with TestClient(app) as test_client:
        yield test_client


def seed_project(client):
    technician = login(client, "technician")
    response = client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=headers(technician))
    assert response.status_code == 201, response.text
    return technician


def test_sequence_structural_validation_and_bypass_rejection(client):
    technician = seed_project(client)
    preview = client.post("/api/v1/engineering/sequences/preview", json=payload(), headers=headers(technician))
    assert preview.status_code == 200, preview.text
    assert preview.json()["document"]["sequence"]["profile"] == "controlcore.sfc/1"

    two_initial = payload()
    two_initial["steps"][1]["initial"] = True
    rejected = client.post("/api/v1/engineering/sequences/preview", json=two_initial, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "SEQUENCE_INVALID"

    unreachable = payload()
    unreachable["steps"].append({"step_id": "s2", "name": "Aislada", "initial": False, "actions": []})
    rejected = client.post("/api/v1/engineering/sequences/preview", json=unreachable, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "SEQUENCE_INVALID"

    bypass = payload()
    bypass["interface"]["outputs"][0]["direct_write"] = True
    rejected = client.post("/api/v1/engineering/sequences/preview", json=bypass, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "SEQUENCE_PROTECTION_BYPASS"

    bad_expr = payload()
    bad_expr["transitions"][0]["condition"]["expression"] = {"op": "eval", "arg": {"const": "1"}}
    rejected = client.post("/api/v1/engineering/sequences/preview", json=bad_expr, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "SEQUENCE_EXPRESSION_UNSUPPORTED"


def test_sequence_compile_is_deterministic_and_hashed(client):
    technician = seed_project(client)
    created = client.post("/api/v1/engineering/sequences", json=payload(), headers=headers(technician))
    assert created.status_code == 201, created.text
    first = client.post("/api/v1/engineering/sequences/seq-001/compile", headers=headers(technician))
    second = client.post("/api/v1/engineering/sequences/seq-001/compile", headers=headers(technician))
    assert first.status_code == 200, first.text
    assert first.json()["compiled"]["sha256"] == second.json()["compiled"]["sha256"]
    assert first.json()["compiled"]["validated"] is True
    assert first.json()["compiled"]["source_hash"].startswith("sha256:")
