from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from sequence_engine import SequenceRuntime
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references


def l2_payload() -> dict:
    return {
        "sequence": {
            "sequence_id": "seq-l2", "project_id": "prj-line-1", "installation_id": "inst-01",
            "language": "sfc", "profile": "controlcore.sfc/1",
            "standard_ref": "IEC 61131-3 SFC; IEC 60848 GRAFCET", "status": "borrador",
        },
        "interface": {
            "inputs": [{"name": "x", "type": "number", "unit": "1", "source_ref": "B16:x"}],
            "outputs": [
                {"name": "start", "command_ref": "cmd-start", "type": "bool"},
                {"name": "run", "command_ref": "cmd-run", "type": "bool"},
            ],
            "internal_vars": [], "io_mapping": [], "axis_refs": [],
        },
        "steps": [
            {"step_id": "s0", "name": "Inicio", "initial": True,
             "actions": [{"qualifier": "N", "action_ref": "cmd-start", "duration_ms": None}],
             "position": {"x": 0, "y": 0}},
            {"step_id": "s1", "name": "Espera", "initial": False,
             "actions": [{"qualifier": "N", "action_ref": "cmd-run", "duration_ms": None}],
             "position": {"x": 1, "y": 0}},
            {"step_id": "s2", "name": "Reparto", "initial": False, "actions": [],
             "position": {"x": 2, "y": 0}},
            {"step_id": "s3", "name": "Rama A", "initial": False, "actions": [],
             "position": {"x": 3, "y": 0}},
            {"step_id": "s4", "name": "Rama B", "initial": False, "actions": [],
             "position": {"x": 4, "y": 0}},
            {"step_id": "s5", "name": "Fin", "initial": False, "actions": [], "terminal": True,
             "position": {"x": 5, "y": 0}},
        ],
        "transitions": [
            {"transition_id": "t0", "source_step_ids": ["s0"], "target_step_ids": ["s1"],
             "condition": {"expression_ref": "e0", "expression": {"op": "timer", "step_id": "s0", "ms": 2}}},
            {"transition_id": "t1", "source_step_ids": ["s1"], "target_step_ids": ["s2"],
             "condition": {"expression_ref": "e1", "expression": {"op": "ge", "left": {"var": "x"}, "right": {"const": 5}}}},
            {"transition_id": "t2", "source_step_ids": ["s2"], "target_step_ids": ["s3", "s4"],
             "condition": {"expression_ref": "e2", "expression": {"op": "eq", "left": {"const": 1}, "right": {"const": 1}}}},
            {"transition_id": "t3", "source_step_ids": ["s3"], "target_step_ids": ["s5"],
             "condition": {"expression_ref": "e3", "expression": {"op": "timer", "step_id": "s3", "ms": 2}}},
            {"transition_id": "t4", "source_step_ids": ["s4"], "target_step_ids": ["s5"],
             "condition": {"expression_ref": "e4", "expression": {"op": "timer", "step_id": "s4", "ms": 3}}},
        ],
        "branches": [],
        "timing": {"scan_period_ms": 1, "time_base_ms": 1, "watchdog_ms": 1000},
        "semantics": {"firing_policy": "deterministic_single_scan", "max_transitions_per_scan": 2},
    }


@pytest.fixture()
def client():
    user_directory.reset(); session_store.clear(); access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    app = create_app(service)
    with TestClient(app) as test_client:
        
        yield test_client


def seed(client) -> tuple[str, dict]:
    technician = login(client, "technician")
    admin = login(client, "admin")
    h = headers(technician)
    assert client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=h).status_code == 201
    assert client.post("/api/v1/engineering/sequences", json=l2_payload(), headers=h).status_code == 201
    client.post("/api/v1/engineering/sequences/seq-l2/status", json={"status": "en_revision"}, headers=h)
    client.post("/api/v1/engineering/sequences/seq-l2/status", json={"status": "aprobado"}, headers=headers(admin))
    compiled = client.post("/api/v1/engineering/sequences/seq-l2/compile", headers=h)
    assert compiled.status_code == 200, compiled.text
    return technician, compiled.json()["artifact"]


def test_l2_matches_l3_semantics_on_same_artifact(client):
    technician, artifact = seed(client)
    h = headers(technician)
    l3 = SequenceRuntime(artifact, run_id="l3-reference")
    started = client.post("/api/v1/engineering/sequences/seq-l2/runtime/l2/start", headers=h)
    assert started.status_code == 200, started.text
    run_id = started.json()["run_id"]
    assert started.json()["snapshot"]["status_text"] == "ejecutando"

    for scan in range(1, 16):
        x = 5 if scan >= 3 else 0
        expected = l3.scan({"x": {"value": x, "valid": True}}, scan)
        advanced = client.post(
            f"/api/v1/engineering/sequences/runtime/l2/{run_id}/advance",
            json={"milliseconds": 1, "inputs": {"x": {"value": x, "valid": True}}},
            headers=h,
        )
        assert advanced.status_code == 200, advanced.text
        snapshot = advanced.json()["snapshot"]
        assert sorted(expected["active_steps"]) == sorted(snapshot["active_step_ids"])
        assert {key: bool(value) for key, value in expected["outputs"].items()} == dict(
            zip(snapshot["output_refs"], snapshot["outputs"])
        )
        assert expected["transitions"] == snapshot["last_transition_ids"]
    assert snapshot["transitions_total"] == 5
    stopped = client.post(f"/api/v1/engineering/sequences/runtime/l2/{run_id}/stop", headers=h)
    assert stopped.status_code == 200
    executions = client.get("/api/v1/engineering/sequences/executions", headers=h).json()
    record = next(item for item in executions if item["run_id"] == run_id)
    assert record["status"] == "detenido" and record["scans"] == 15


def test_l2_and_l3_are_mutually_exclusive(client):
    technician, _artifact = seed(client)
    h = headers(technician)
    l3_run = client.post("/api/v1/engineering/sequences/seq-l2/runtime/start", headers=h)
    assert l3_run.status_code == 200, l3_run.text
    blocked = client.post("/api/v1/engineering/sequences/seq-l2/runtime/l2/start", headers=h)
    assert blocked.status_code == 409
    assert blocked.json()["error"]["code"] == "SEQUENCE_L3_ACTIVE"
    client.post(f"/api/v1/engineering/sequences/runtime/{l3_run.json()['run_id']}/stop", headers=h)

    l2_run = client.post("/api/v1/engineering/sequences/seq-l2/runtime/l2/start", headers=h)
    assert l2_run.status_code == 200, l2_run.text
    blocked_l3 = client.post("/api/v1/engineering/sequences/seq-l2/runtime/start", headers=h)
    assert blocked_l3.status_code == 409
    assert blocked_l3.json()["error"]["code"] == "SEQUENCE_L2_ACTIVE"
    client.post(f"/api/v1/engineering/sequences/runtime/l2/{l2_run.json()['run_id']}/stop", headers=h)
    repeated = client.post("/api/v1/engineering/sequences/seq-l2/runtime/l2/start", headers=h)
    assert repeated.status_code == 200, repeated.text
    assert repeated.json()["run_id"] != l2_run.json()["run_id"]
    client.post(f"/api/v1/engineering/sequences/runtime/l2/{repeated.json()['run_id']}/stop", headers=h)


def test_l2_transition_is_registered_in_b18_in_the_same_scan(client):
    technician, _artifact = seed(client)
    h = headers(technician)
    started = client.post("/api/v1/engineering/sequences/seq-l2/runtime/l2/start", headers=h)
    assert started.status_code == 200
    run_id = started.json()["run_id"]
    advanced = client.post(
        f"/api/v1/engineering/sequences/runtime/l2/{run_id}/advance",
        json={"milliseconds": 2, "inputs": {}}, headers=h,
    )
    assert advanced.status_code == 200, advanced.text
    assert advanced.json()["snapshot"]["last_transition_ids"] == ["t0"]
    events = client.get("/api/v1/events", headers=h).json()
    matching = [item for item in events if item["code"] == "B45_L2_TRANSITION"]
    assert matching
    assert matching[-1]["correlation"] == f"b45-l2:{run_id}"
    assert matching[-1]["source"] == "diagnostics"
    client.post(f"/api/v1/engineering/sequences/runtime/l2/{run_id}/stop", headers=h)


def test_l2_safe_state_on_b15_protection_and_b18_alarm(client):
    technician, _artifact = seed(client)
    h = headers(technician)
    started = client.post("/api/v1/engineering/sequences/seq-l2/runtime/l2/start", headers=h)
    assert started.status_code == 200
    run_id = started.json()["run_id"]
    client.app.state.service.runtime.inject_fault("overcurrent", True)
    advanced = client.post(
        f"/api/v1/engineering/sequences/runtime/l2/{run_id}/advance",
        json={"milliseconds": 5, "inputs": {}}, headers=h,
    )
    assert advanced.status_code == 200, advanced.text
    snapshot = advanced.json()["snapshot"]
    assert snapshot["status_text"] == "seguro"
    assert snapshot["safe_reason"] == "protection"
    alarms = client.get("/api/v1/alarms", headers=h).json()
    assert any(item["code"] == "B45_L2_PROTECTION" for item in alarms)
    client.app.state.service.runtime.inject_fault("overcurrent", False)
    
    stopped = client.post(f"/api/v1/engineering/sequences/runtime/l2/{run_id}/stop", headers=h)
    assert stopped.status_code == 200
