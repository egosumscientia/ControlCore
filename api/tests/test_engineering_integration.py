from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references
from test_engineering_sizing import inputs as sizing_inputs, study as sizing_study
from test_engineering_applications import payload as application_payload
from test_engineering_tuning import algorithm, experiment, plant, study as tuning_study
from test_engineering_sequences import payload as sequence_payload
from test_engineering_commissioning import case, protocol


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


def test_phase_ix_end_to_end_project_to_commissioning_report(client, app):
    technician = login(client, "technician")
    admin = login(client, "admin")
    project = client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=headers(technician))
    assert project.status_code == 201, project.text

    sizing = client.post("/api/v1/engineering/sizing", json={"study": sizing_study(), "inputs": sizing_inputs()}, headers=headers(technician))
    assert sizing.status_code == 201, sizing.text
    application = client.post("/api/v1/engineering/applications", json=application_payload("conveyor"), headers=headers(technician))
    assert application.status_code == 201, application.text
    tuning = client.post("/api/v1/engineering/tuning", json={"study": tuning_study(), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}, headers=headers(technician))
    assert tuning.status_code == 201, tuning.text
    sequence = client.post("/api/v1/engineering/sequences", json=sequence_payload(), headers=headers(technician))
    assert sequence.status_code == 201, sequence.text
    client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "en_revision"}, headers=headers(technician))
    approved_sequence = client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "aprobado"}, headers=headers(admin))
    assert approved_sequence.status_code == 200, approved_sequence.text

    commissioning = protocol()
    commissioning["protocol_id"] = "prt-integration"
    payload = {
        "protocol": commissioning,
        "preconditions": [{"kind": "record_approved", "record_type": "sequence", "record_id": "seq-001"}],
        "cases": [case()],
    }
    created = client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
    assert created.status_code == 201, created.text
    client.post("/api/v1/engineering/commissioning/prt-integration/status", json={"status": "en_revision"}, headers=headers(technician))
    client.post("/api/v1/engineering/commissioning/prt-integration/status", json={"status": "aprobado"}, headers=headers(admin))
    run = client.post("/api/v1/engineering/commissioning/prt-integration/run", json={"seed": 21}, headers=headers(technician))
    assert run.status_code == 200, run.text
    assert run.json()["verdict"]["status"] == "pass"
    report = client.post(f"/api/v1/engineering/commissioning/runs/{run.json()['run_id']}/report", headers=headers(technician))
    assert report.status_code == 200, report.text

    trace = client.get("/api/v1/engineering/projects/prj-line-1/traceability", headers=headers(technician))
    assert trace.status_code == 200
    assert len(trace.json()["artifacts"]) == 5
    assert trace.json()["coverage"]["requirements"] == 1
    engineering_report = client.post("/api/v1/engineering/projects/prj-line-1/report", headers=headers(technician))
    assert engineering_report.status_code == 200, engineering_report.text
    from report_contract import validate_report
    validate_report(engineering_report.json()["report"])
    assert engineering_report.json()["report"]["provenance"]["artifacts"] == 5
    assert engineering_report.json()["report"]["families"] == ["R-ING-01"]
    csv = client.get("/api/v1/engineering/projects/prj-line-1/report/export?format=csv", headers=headers(technician))
    assert csv.status_code == 200, csv.text
    assert "text/csv" in csv.headers["content-type"]
    pdf = client.get("/api/v1/engineering/projects/prj-line-1/report/export?format=pdf", headers=headers(technician))
    assert pdf.status_code == 200, pdf.text
    assert pdf.headers["content-type"] == "application/pdf"
    assert pdf.content.startswith(b"%PDF")

    bundle = client.get("/api/v1/engineering/projects/prj-line-1/export", headers=headers(technician))
    assert bundle.status_code == 200
    app.state.service.engineering.store = InMemoryEngineeringStore()
    imported = client.post("/api/v1/engineering/projects/import", json={"bundle_base64": bundle.json()["bundle_base64"]}, headers=headers(technician))
    assert imported.status_code == 201, imported.text
    imported_trace = client.get("/api/v1/engineering/projects/prj-line-1/traceability", headers=headers(technician))
    assert len(imported_trace.json()["artifacts"]) == 5
