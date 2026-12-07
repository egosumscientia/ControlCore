from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references


def protocol() -> dict:
    return {
        "protocol_id": "prt-001", "project_id": "prj-line-1", "installation_id": "inst-01",
        "objective": "aceptacion_virtual_linea_1",
        "scope": {"asset_ids": ["asset-0000"], "axis_ids": ["axis-0000"]},
        "mode": "virtual", "safety": "sin_energizacion", "roles": ["tecnico", "administrador"],
        "status": "borrador",
    }


def case() -> dict:
    return {
        "case_id": "c1", "scenario_ref": {"kind": "scenario", "id": "scn-001", "revision": "2"},
        "setup": {"initial_output": "0"}, "steps": [{"at_ms": 0, "input": "1"}],
        "expected": {"metric": "final_output", "value": "1.0", "unit": "1", "tolerance": "0.01"},
        "abort_conditions": [{"op": "gt", "value": "10"}],
        "evidence_required": ["trace"],
        "simulation": {
            "model": "first_order", "gain": "1", "tau_s": "0.5", "initial_output": "0",
            "sample_period_ms": 10, "duration_ms": 4000,
            "inputs": [{"at_ms": 0, "value": "1"}], "faults": [], "noise_sigma": "0",
        },
    }


@pytest.fixture()
def app():
    user_directory.reset(); session_store.clear(); access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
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


def test_commissioning_protocol_structure_and_physical_rejection(client):
    technician = seed_project(client)
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": [case()]}
    preview = client.post("/api/v1/engineering/commissioning/preview", json=payload, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    assert preview.json()["document"]["protocol"]["mode"] == "virtual"

    physical = protocol()
    physical["mode"] = "fisico"
    rejected = client.post("/api/v1/engineering/commissioning/preview", json={"protocol": physical, "preconditions": [], "cases": [case()]}, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "COMMISSIONING_PHYSICAL_UNAUTHORIZED"

    invalid = case()
    del invalid["expected"]["tolerance"]
    rejected = client.post("/api/v1/engineering/commissioning/preview", json={"protocol": protocol(), "preconditions": [], "cases": [invalid]}, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "COMMISSIONING_CASE_INVALID"

    no_evidence = case()
    no_evidence["evidence_required"] = []
    rejected = client.post("/api/v1/engineering/commissioning/preview", json={"protocol": protocol(), "preconditions": [], "cases": [no_evidence]}, headers=headers(technician))
    assert rejected.status_code == 422


def test_commissioning_execution_evidence_and_reproducibility(client):
    technician = seed_project(client)
    admin = login(client, "admin")
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": [case()]}
    created = client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    assert created.status_code == 201, created.text
    early = client.post("/api/v1/engineering/commissioning/prt-001/run", json={"seed": 7}, headers=headers(technician))
    assert early.status_code == 409
    client.post("/api/v1/engineering/commissioning/prt-001/status", json={"status": "en_revision"}, headers=headers(technician))
    approved = client.post("/api/v1/engineering/commissioning/prt-001/status", json={"status": "aprobado"}, headers=headers(admin))
    assert approved.status_code == 200, approved.text
    first = client.post("/api/v1/engineering/commissioning/prt-001/run", json={"seed": 7}, headers=headers(technician))
    second = client.post("/api/v1/engineering/commissioning/prt-001/run", json={"seed": 7}, headers=headers(technician))
    assert first.status_code == 200, first.text
    assert first.json()["verdict"]["status"] == "pass"
    result = first.json()["results"][0]
    assert result["status"] == "pass"
    assert result["evidence"]["sha256"].startswith("sha256:")
    assert result["evidence"]["bytes"] > 0
    assert result["trace_samples"] > 0
    assert first.json()["results"][0]["evidence"]["sha256"] == second.json()["results"][0]["evidence"]["sha256"]
    runs = client.get("/api/v1/engineering/commissioning/runs", headers=headers(technician))
    assert runs.status_code == 200
    assert len(runs.json()) == 2
    run_id = first.json()["run_id"]
    fetched = client.get(f"/api/v1/engineering/commissioning/runs/{run_id}", headers=headers(technician))
    assert fetched.status_code == 200
    assert fetched.json()["verdict"]["status"] == "pass"


def test_commissioning_precondition_failure_is_not_run(client):
    technician = seed_project(client)
    admin = login(client, "admin")
    payload = {
        "protocol": protocol(),
        "preconditions": [{"kind": "record_approved", "record_type": "sequence", "record_id": "seq-missing"}],
        "cases": [case()],
    }
    payload["protocol"]["protocol_id"] = "prt-002"
    created = client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    assert created.status_code == 201, created.text
    client.post("/api/v1/engineering/commissioning/prt-002/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-002/status", json={"status": "aprobado"}, headers=headers(admin))
    run = client.post("/api/v1/engineering/commissioning/prt-002/run", json={"seed": 7}, headers=headers(technician))
    assert run.status_code == 200, run.text
    assert run.json()["verdict"]["status"] == "inconclusive"
    assert run.json()["results"][0]["status"] == "not_run"
    assert run.json()["coverage"]["run"] == 0


def test_commissioning_fault_injection_tolerance_and_verdict(client):
    technician = seed_project(client)
    admin = login(client, "admin")
    faulty = case()
    faulty["simulation"]["faults"] = [{"at_ms": 1000, "fault": "sensor_loss", "active": True}]
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": [faulty]}
    payload["protocol"]["protocol_id"] = "prt-fault"
    created = client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    assert created.status_code == 201, created.text
    client.post("/api/v1/engineering/commissioning/prt-fault/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-fault/status", json={"status": "aprobado"}, headers=headers(admin))
    run = client.post("/api/v1/engineering/commissioning/prt-fault/run", json={"seed": 5}, headers=headers(technician))
    assert run.status_code == 200, run.text
    assert run.json()["verdict"]["status"] == "fail"
    assert run.json()["results"][0]["status"] == "fail"
    assert float(run.json()["results"][0]["deviation"]) < -0.9
    assert run.json()["coverage"] == {"total": 1, "run": 1, "pass": 0, "fail": 1}

    aborting = case()
    aborting["case_id"] = "c-abort"
    aborting["simulation"]["faults"] = [{"at_ms": 1000, "fault": "output_bias", "active": True, "bias": "20"}]
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": [aborting]}
    payload["protocol"]["protocol_id"] = "prt-abort"
    client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-abort/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-abort/status", json={"status": "aprobado"}, headers=headers(admin))
    aborted = client.post("/api/v1/engineering/commissioning/prt-abort/run", json={"seed": 5}, headers=headers(technician))
    assert aborted.status_code == 200, aborted.text
    assert aborted.json()["results"][0]["status"] == "inconclusive"
    assert aborted.json()["verdict"]["status"] == "inconclusive"
    assert aborted.json()["results"][0]["abort"]


def test_commissioning_hundred_cases_budget(client):
    import time
    technician = seed_project(client)
    admin = login(client, "admin")
    cases = []
    for index in range(100):
        item = case()
        item["case_id"] = f"c{index:03d}"
        cases.append(item)
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": cases}
    payload["protocol"]["protocol_id"] = "prt-100"
    created = client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    assert created.status_code == 201, created.text
    client.post("/api/v1/engineering/commissioning/prt-100/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-100/status", json={"status": "aprobado"}, headers=headers(admin))
    start = time.perf_counter()
    run = client.post("/api/v1/engineering/commissioning/prt-100/run", json={"seed": 11}, headers=headers(technician))
    elapsed = time.perf_counter() - start
    assert run.status_code == 200, run.text
    assert run.json()["coverage"]["total"] == 100
    assert elapsed < 600


def test_commissioning_report_is_b40_valid_and_fast(client):
    import time
    from report_contract import validate_report
    technician = seed_project(client)
    admin = login(client, "admin")
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": [case()]}
    payload["protocol"]["protocol_id"] = "prt-report"
    client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-report/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-report/status", json={"status": "aprobado"}, headers=headers(admin))
    run = client.post("/api/v1/engineering/commissioning/prt-report/run", json={"seed": 3}, headers=headers(technician)).json()
    start = time.perf_counter()
    report = client.post(f"/api/v1/engineering/commissioning/runs/{run['run_id']}/report", headers=headers(technician))
    elapsed = time.perf_counter() - start
    assert report.status_code == 200, report.text
    document = report.json()["report"]
    validate_report(document)
    assert document["families"] == ["R-SIM-01"]
    assert document["scope"]["installation_id"] == "virtual"
    assert report.json()["saved"]["content_hash"] == document["content_hash"]
    assert elapsed < 30


def core_case():
    item = case()
    item["case_id"] = "c-core"
    item["expected"] = {"metric": "final_speed_rpm", "value": "200", "unit": "rpm", "tolerance": "5"}
    item["abort_conditions"] = [{"quantity": "speed_rpm", "op": "gt", "value": "1000"}]
    item["simulation"] = {
        "model": "core_family", "family": "dc", "variant": "pmdc",
        "duration_ms": 2000, "sample_period_ms": 10,
        "commands": [
            {"at_ms": 0, "type": "enable", "reference_rpm": 0},
            {"at_ms": 10, "type": "start", "reference_rpm": 200},
        ],
        "faults": [], "seed": 1,
    }
    return item


def test_commissioning_runs_on_core_b7_b9_simulator(client):
    technician = seed_project(client)
    admin = login(client, "admin")
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": [core_case()]}
    payload["protocol"]["protocol_id"] = "prt-core"
    created = client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    assert created.status_code == 201, created.text
    client.post("/api/v1/engineering/commissioning/prt-core/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-core/status", json={"status": "aprobado"}, headers=headers(admin))
    run = client.post("/api/v1/engineering/commissioning/prt-core/run", json={"seed": 1}, headers=headers(technician))
    assert run.status_code == 200, run.text
    result = run.json()["results"][0]
    assert result["simulation_model"] == "core_family"
    assert result["evidence"]["source"] == "ControlCore B7/B9 core simulator"
    assert result["status"] in {"pass", "fail"}
    assert result["trace_samples"] > 0
    assert abs(float(result["observed"]["value"]) - 200) <= 5


def test_commissioning_core_fault_injection_is_effective(client):
    technician = seed_project(client)
    admin = login(client, "admin")
    item = core_case()
    item["case_id"] = "c-core-fault"
    item["expected"] = {"metric": "final_speed_rpm", "value": "0", "unit": "rpm", "tolerance": "5"}
    item["simulation"]["faults"] = [{"at_ms": 500, "fault": "bus_undervoltage", "active": True}]
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": [item]}
    payload["protocol"]["protocol_id"] = "prt-core-fault"
    client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-core-fault/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-core-fault/status", json={"status": "aprobado"}, headers=headers(admin))
    run = client.post("/api/v1/engineering/commissioning/prt-core-fault/run", json={"seed": 1}, headers=headers(technician))
    assert run.status_code == 200, run.text
    assert run.json()["results"][0]["simulation_model"] == "core_family"
    assert float(run.json()["results"][0]["observed"]["value"]) <= 5


def test_commissioning_abort_is_immediate_and_sealed():
    from commissioning_engine import _run_case

    synthetic = case()
    synthetic["simulation"]["duration_ms"] = 1000
    synthetic["abort_conditions"] = [{"op": "gt", "value": "-1"}]
    result = _run_case(synthetic, 3)
    assert result["abort"]
    assert result["trace_complete"] is False
    assert result["last_sample_ms"] == 0
    assert result["abort_detail"]["t_ms"] == 0
    assert result["trace_samples"] == 1

    core = core_case()
    core["abort_conditions"] = [{"quantity": "speed_rpm", "op": "gt", "value": "-1"}]
    core_result = _run_case(core, 1)
    assert core_result["abort"]
    assert core_result["trace_complete"] is False
    assert core_result["last_sample_ms"] == 0
    assert core_result["abort_detail"]["t_ms"] == 0
    assert core_result["trace_samples"] == 1


def test_commissioning_initial_sample_horizon_and_analytic_response():
    from commissioning_engine import _run_case

    item = case()
    item["simulation"]["duration_ms"] = 105
    item["simulation"]["sample_period_ms"] = 10
    result = _run_case(item, 1)
    assert result["trace_complete"] is True
    assert result["last_sample_ms"] == 105
    assert result["trace_samples"] == 12  # 0,10,...,100,105
    # Exact ZOH response of dv/dt=(K u-v)/tau at 105 ms.
    expected = 1 - pow(2.718281828459045, -0.105 / 0.5)
    assert abs(float(result["decision"] and result["observed"]["value"]) - expected) < 1e-5
    assert result["decision"]["rule"] == "|observado - esperado| <= tolerancia"
    assert result["decision"]["tolerance_unit"] == "1"


def test_commissioning_rejects_incompatible_expected_unit(client):
    technician = seed_project(client)
    incompatible = core_case()
    incompatible["expected"]["unit"] = "rad/s"
    payload = {"protocol": protocol(), "preconditions": [{"kind": "project", "record_id": "prj-line-1"}], "cases": [incompatible]}
    rejected = client.post("/api/v1/engineering/commissioning/preview", json=payload, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "COMMISSIONING_UNIT_INVALID"
