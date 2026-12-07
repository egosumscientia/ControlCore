from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from report_contract import FAMILIES, validate_report
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references
from test_engineering_sizing import inputs as sizing_inputs, study as sizing_study
from test_engineering_applications import payload as application_payload
from test_engineering_tuning import algorithm, experiment, plant, study as tuning_study
from test_engineering_sequences import payload as sequence_payload
from test_engineering_commissioning import case, protocol

REPORT_TYPES = (
    "project_dossier", "electromechanical", "component_selection",
    "application_characterization", "dynamic_models", "controller_tuning",
    "sequence_validation", "commissioning", "consolidated",
)


@pytest.fixture()
def client():
    user_directory.reset(); session_store.clear(); access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    app = create_app(service)
    with TestClient(app) as test_client:
        yield test_client


def seed(client):
    technician = login(client, "technician")
    admin = login(client, "admin")
    h = headers(technician)
    assert client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=h).status_code == 201
    assert client.post("/api/v1/engineering/sizing", json={"study": sizing_study(), "inputs": sizing_inputs()}, headers=h).status_code == 201
    assert client.post("/api/v1/engineering/applications", json=application_payload("conveyor"), headers=h).status_code == 201
    assert client.post("/api/v1/engineering/tuning", json={"study": tuning_study(), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}, headers=h).status_code == 201
    assert client.post("/api/v1/engineering/sequences", json=sequence_payload(), headers=h).status_code == 201
    commissioning = protocol()
    commissioning["protocol_id"] = "prt-report"
    assert client.post("/api/v1/engineering/commissioning", json={
        "protocol": commissioning,
        "preconditions": [{"kind": "project", "record_id": "prj-line-1"}],
        "cases": [case()],
    }, headers=h).status_code == 201
    return technician, admin


def test_nine_individual_reports_are_generated_stored_and_exported(client):
    technician, _admin = seed(client)
    h = headers(technician)
    catalog = client.get("/api/v1/engineering/report-types", headers=h)
    assert catalog.status_code == 200
    assert tuple(item["report_type"] for item in catalog.json()) == REPORT_TYPES
    assert {item["family"] for item in catalog.json()} == {"R-ING-01"}
    # 16 canonical B40 families, R-ESP-01 (spatial evidence, B47.7/C04)
    # and R-ING-01 are available. The previous 17 count predates R-ESP-01.
    assert len(FAMILIES) == 18 and "R-ING-01" in FAMILIES and "R-ESP-01" in FAMILIES
    assert len(set(FAMILIES) - {"R-ING-01"}) == 17

    stored = []
    for report_type in REPORT_TYPES:
        preview = client.post(
            "/api/v1/engineering/projects/prj-line-1/reports/preview",
            json={"report_type": report_type}, headers=h,
        )
        assert preview.status_code == 200, (report_type, preview.text)
        document = preview.json()["report"]
        validate_report(document)
        assert document["options"]["engineering_report_type"] == report_type
        assert document["families"] == ["R-ING-01"]
        assert document["sections"]
        assert all(section["family"] == "R-ING-01" for section in document["sections"])

        generated = client.post(
            "/api/v1/engineering/projects/prj-line-1/reports",
            json={"report_type": report_type}, headers=h,
        )
        assert generated.status_code == 201, (report_type, generated.text)
        assert generated.json()["saved"] is not None
        stored.append(generated.json()["report"])

    assert len({item["report_id"] for item in stored}) == len(REPORT_TYPES)
    assert len({section["title"] for document in stored for section in document["sections"]}) >= 9

    listing = client.get("/api/v1/engineering/projects/prj-line-1/reports", headers=h)
    assert listing.status_code == 200
    records = listing.json()
    assert {item["report_type"] for item in records} == set(REPORT_TYPES)

    first = stored[0]
    fetched = client.get(
        f"/api/v1/engineering/projects/prj-line-1/reports/{first['report_id']}?revision=1", headers=h
    )
    assert fetched.status_code == 200
    assert fetched.json()["document"]["report_id"] == first["report_id"]

    for fmt, prefix, media in (("csv", b"", "text/csv"), ("pdf", b"%PDF", "application/pdf")):
        exported = client.get(
            f"/api/v1/engineering/projects/prj-line-1/reports/{first['report_id']}/export?format={fmt}&revision=1",
            headers=h,
        )
        assert exported.status_code == 200, exported.text
        assert media in exported.headers["content-type"]
        assert exported.content.startswith(prefix) if prefix else bool(exported.content)


def test_engineering_report_scope_rejects_unknown_asset(client):
    technician, _admin = seed(client)
    rejected = client.post(
        "/api/v1/engineering/projects/prj-line-1/reports/preview",
        json={"report_type": "project_dossier", "asset_id": "asset-does-not-exist"},
        headers=headers(technician),
    )
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "REPORT_SCOPE_INVALID"
