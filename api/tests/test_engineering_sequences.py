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


def test_sequence_conflict_and_compile_budget():
    import time
    from engineering_contract import seal_document
    from sequence_engine import compile_sequence

    steps = []
    transitions = []
    count = 500
    for index in range(count):
        steps.append({
            "step_id": f"s{index}", "name": f"Etapa {index}", "initial": index == 0,
            "actions": [{"qualifier": "N", "action_ref": "cmd-run", "duration_ms": None}],
            "position": {"x": index, "y": 0},
        })
        transitions.append({
            "transition_id": f"t{index}", "source_step_ids": [f"s{index}"],
            "target_step_ids": [f"s{(index + 1) % count}"],
            "condition": {"expression_ref": f"e{index}", "expression": {"op": "eq", "left": {"const": 1}, "right": {"const": 1}}},
        })
    for index in range(count):
        transitions.append({
            "transition_id": f"u{index}", "source_step_ids": [f"s{index}", f"s{(index + 1) % count}"],
            "target_step_ids": [f"s{(index + 2) % count}"],
            "condition": {"expression_ref": f"f{index}", "expression": {"op": "eq", "left": {"const": 0}, "right": {"const": 1}}},
        })
    document = seal_document({
        "schema_version": "controlcore.sequence/1", "record_id": "seq-big", "revision": 1,
        "content_hash": "", "previous_revision": None, "status": "borrador",
        "created_at": "2026-12-06T08:00:00-05:00", "created_by": "test",
        "approved_by": None, "approved_at": None,
        "sequence": {"sequence_id": "seq-big", "project_id": "prj-line-1", "installation_id": "inst-01",
                     "language": "sfc", "profile": "controlcore.sfc/1", "status": "borrador"},
        "interface": {"inputs": [], "outputs": [{"name": "run", "command_ref": "cmd-run", "type": "bool"}],
                      "internal_vars": [], "io_mapping": [], "axis_refs": []},
        "steps": steps, "transitions": transitions, "branches": [],
        "timing": {"scan_period_ms": 1, "time_base_ms": 1, "watchdog_ms": 10},
        "semantics": {"firing_policy": "deterministic_single_scan", "max_transitions_per_scan": 1},
        "compiled": {}, "supervision": {}, "provenance": {},
        "integrity": {"algorithm": "SHA-256", "digest": ""},
    })
    start = time.perf_counter()
    compiled, artifact = compile_sequence(document)
    elapsed = time.perf_counter() - start
    assert elapsed < 2.0, elapsed
    assert compiled["validated"] is True
    assert artifact["sha256"] == compiled["sha256"]


def test_sequence_runtime_transitions_watchdog_protection_and_execution(client):
    import time
    technician = seed_project(client)
    admin = login(client, "admin")
    created = client.post("/api/v1/engineering/sequences", json=payload(), headers=headers(technician))
    assert created.status_code == 201, created.text
    early = client.post("/api/v1/engineering/sequences/seq-001/runtime/start", headers=headers(admin))
    assert early.status_code == 409
    client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "en_revision"}, headers=headers(technician))
    approved = client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "aprobado"}, headers=headers(admin))
    assert approved.status_code == 200, approved.text

    started = client.post("/api/v1/engineering/sequences/seq-001/runtime/start", headers=headers(admin))
    assert started.status_code == 200, started.text
    run_id = started.json()["run_id"]
    first = client.post(
        f"/api/v1/engineering/sequences/runtime/{run_id}/scan",
        json={"inputs": {"start": {"value": True, "valid": True}}, "now_ms": 0},
        headers=headers(admin),
    )
    assert first.status_code == 200, first.text
    assert first.json()["active_steps"] == ["s1"]
    assert first.json()["outputs"]["cmd-run"] is True
    second = client.post(
        f"/api/v1/engineering/sequences/runtime/{run_id}/scan",
        json={"inputs": {"start": {"value": False, "valid": True}}, "now_ms": 1},
        headers=headers(admin),
    )
    assert second.status_code == 200
    assert second.json()["active_steps"] == ["s0"]
    safe = client.post(
        f"/api/v1/engineering/sequences/runtime/{run_id}/scan",
        json={"inputs": {}, "now_ms": 2, "protection_trip": True},
        headers=headers(admin),
    )
    assert safe.json()["status"] == "seguro"
    assert safe.json()["outputs"]["cmd-run"] is False

    restarted = client.post("/api/v1/engineering/sequences/seq-001/runtime/start", headers=headers(admin)).json()
    client.post(f"/api/v1/engineering/sequences/runtime/{restarted['run_id']}/scan", json={"inputs": {}, "now_ms": 0}, headers=headers(admin))
    expired = client.post(f"/api/v1/engineering/sequences/runtime/{restarted['run_id']}/scan", json={"inputs": {}, "now_ms": 20}, headers=headers(admin))
    assert expired.json()["status"] == "seguro"
    assert expired.json()["reason"] == "watchdog"

    third = client.post("/api/v1/engineering/sequences/seq-001/runtime/start", headers=headers(admin)).json()
    stopped = client.post(f"/api/v1/engineering/sequences/runtime/{third['run_id']}/stop", headers=headers(admin))
    assert stopped.status_code == 200, stopped.text
    executions = client.get("/api/v1/engineering/sequences/executions", headers=headers(admin))
    assert executions.status_code == 200
    assert any(item["run_id"] == third["run_id"] for item in executions.json())

    from sequence_engine import SequenceRuntime
    compiled = client.post("/api/v1/engineering/sequences/seq-001/compile", headers=headers(admin)).json()
    runtime = SequenceRuntime(compiled["artifact"], run_id="bench")
    start = time.perf_counter()
    for index in range(1000):
        runtime.scan({}, index)
    elapsed = time.perf_counter() - start
    assert elapsed / 1000 < 0.001


def test_sequence_timers_parallel_synchronization_and_axis_refs(client):
    technician = seed_project(client)
    admin = login(client, "admin")
    timed = payload()
    timed["sequence"]["sequence_id"] = "seq-timed"
    timed["timing"]["watchdog_ms"] = 1000
    timed["transitions"][0]["condition"]["expression"] = {"op": "timer", "step_id": "s0", "ms": 100}
    created = client.post("/api/v1/engineering/sequences", json=timed, headers=headers(technician))
    assert created.status_code == 201, created.text
    client.post("/api/v1/engineering/sequences/seq-timed/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/sequences/seq-timed/status", json={"status": "aprobado"}, headers=headers(admin))
    run = client.post("/api/v1/engineering/sequences/seq-timed/runtime/start", headers=headers(admin)).json()
    first = client.post(f"/api/v1/engineering/sequences/runtime/{run['run_id']}/scan", json={"inputs": {}, "now_ms": 0}, headers=headers(admin))
    assert first.json()["active_steps"] == ["s0"]
    before = client.post(f"/api/v1/engineering/sequences/runtime/{run['run_id']}/scan", json={"inputs": {}, "now_ms": 50}, headers=headers(admin))
    assert before.json()["active_steps"] == ["s0"]
    after = client.post(f"/api/v1/engineering/sequences/runtime/{run['run_id']}/scan", json={"inputs": {}, "now_ms": 100}, headers=headers(admin))
    assert after.json()["active_steps"] == ["s1"]

    parallel = payload()
    parallel["sequence"]["sequence_id"] = "seq-par"
    parallel["interface"]["axis_refs"] = [{"axis_id": "axis-x", "source_ref": "B37:axis-x"}, {"axis_id": "axis-y", "source_ref": "B37:axis-y"}]
    parallel["steps"] = [
        {"step_id": "s0", "name": "Inicio", "initial": True, "actions": [{"qualifier": "N", "action_ref": "cmd-run"}], "position": {"x": 0, "y": 0}},
        {"step_id": "s1", "name": "Rama X", "initial": False, "actions": [{"qualifier": "N", "action_ref": "cmd-run"}], "position": {"x": 100, "y": 0}},
        {"step_id": "s2", "name": "Rama Y", "initial": False, "actions": [{"qualifier": "N", "action_ref": "cmd-run"}], "position": {"x": 100, "y": 100}},
        {"step_id": "s3", "name": "Sincronización", "initial": False, "actions": [{"qualifier": "N", "action_ref": "cmd-run"}], "position": {"x": 200, "y": 50}},
    ]
    expression = {"op": "eq", "left": {"const": 1}, "right": {"const": 1}}
    parallel["transitions"] = [
        {"transition_id": "t0", "source_step_ids": ["s0"], "target_step_ids": ["s1", "s2"], "condition": {"expression_ref": "e0", "expression": expression}},
        {"transition_id": "t1", "source_step_ids": ["s1", "s2"], "target_step_ids": ["s3"], "condition": {"expression_ref": "e1", "expression": expression}},
        {"transition_id": "t2", "source_step_ids": ["s3"], "target_step_ids": ["s0"], "condition": {"expression_ref": "e2", "expression": expression}},
    ]
    created = client.post("/api/v1/engineering/sequences", json=parallel, headers=headers(technician))
    assert created.status_code == 201, created.text
    client.post("/api/v1/engineering/sequences/seq-par/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/sequences/seq-par/status", json={"status": "aprobado"}, headers=headers(admin))
    run = client.post("/api/v1/engineering/sequences/seq-par/runtime/start", headers=headers(admin)).json()
    one = client.post(f"/api/v1/engineering/sequences/runtime/{run['run_id']}/scan", json={"inputs": {}, "now_ms": 0}, headers=headers(admin))
    assert one.json()["active_steps"] == ["s1", "s2"]
    two = client.post(f"/api/v1/engineering/sequences/runtime/{run['run_id']}/scan", json={"inputs": {}, "now_ms": 1}, headers=headers(admin))
    assert two.json()["active_steps"] == ["s3"]


def test_sequence_cannot_ignore_real_b15_protection(client, app):
    technician = seed_project(client)
    admin = login(client, "admin")
    created = client.post("/api/v1/engineering/sequences", json=payload(), headers=headers(technician))
    assert created.status_code == 201
    client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "aprobado"}, headers=headers(admin))
    started = client.post("/api/v1/engineering/sequences/seq-001/runtime/start", headers=headers(admin))
    assert started.status_code == 200, started.text
    run_id = started.json()["run_id"]
    fault = client.post("/api/v1/lab/fault", json={"fault": "overcurrent", "active": True}, headers=headers(admin))
    assert fault.status_code == 200, fault.text
    app.state.service.advance(500)
    state = client.get("/api/v1/state", headers=headers(admin)).json()
    assert state["protections_clear"] is False, state
    app.state.service.engineering.runtime = app.state.service
    safe = client.post(f"/api/v1/engineering/sequences/runtime/{run_id}/scan", json={"inputs": {}, "now_ms": 0}, headers=headers(admin))
    assert safe.status_code == 200, safe.text
    assert safe.json()["status"] == "seguro"
    assert safe.json()["protection_source"] == "B15"


def test_sequence_events_and_alarms_are_transferred_to_b18():
    user_directory.reset(); session_store.clear(); access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    app = create_app(service)
    with TestClient(app) as client:
        technician = login(client, "technician")
        admin = login(client, "admin")
        h = headers(technician)
        assert client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=h).status_code == 201
        assert client.post("/api/v1/engineering/sequences", json=payload(), headers=h).status_code == 201
        client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "en_revision"}, headers=h)
        client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "aprobado"}, headers=headers(admin))
        started = client.post("/api/v1/engineering/sequences/seq-001/runtime/start", headers=h)
        assert started.status_code == 200, started.text
        run_id = started.json()["run_id"]

        transition = client.post(
            f"/api/v1/engineering/sequences/runtime/{run_id}/scan",
            json={"inputs": {"start": {"value": True, "valid": True}}, "now_ms": 0}, headers=h,
        )
        assert transition.status_code == 200, transition.text
        assert transition.json()["transitions"] == ["t0"]
        assert transition.json()["b18"]["status"] == "registrado"
        assert transition.json()["b18"]["events"]

        watchdog = client.post(
            f"/api/v1/engineering/sequences/runtime/{run_id}/scan",
            json={"inputs": {}, "now_ms": 100}, headers=h,
        )
        assert watchdog.status_code == 200, watchdog.text
        assert watchdog.json()["alarms"] == ["watchdog"]
        alarm_ids = watchdog.json()["b18"]["alarms"]
        assert alarm_ids

        alarms = client.get("/api/v1/alarms", headers=h).json()
        transferred = [item for item in alarms if item["code"] == "B45_WATCHDOG"]
        assert transferred and transferred[0]["state"] == "active"
        assert transferred[0]["source"] == "diagnostics"
        assert transferred[0]["correlation"] == f"b45:{run_id}"

        events = client.get("/api/v1/events", headers=h).json()
        assert any(item["code"] == "B45_WATCHDOG" for item in events)
        assert any(item["code"] == "B45_TRANSITION" for item in events)

        stopped = client.post(f"/api/v1/engineering/sequences/runtime/{run_id}/stop", headers=h)
        assert stopped.status_code == 200, stopped.text
        assert stopped.json()["b18"]["resolved"] == alarm_ids
        after = client.get("/api/v1/alarms", headers=h).json()
        assert all(item["state"] == "resolved" for item in after if item["id"] in alarm_ids)
