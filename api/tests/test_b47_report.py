"""B47.7 spatial evidence report over the B40 engine."""

from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from main import create_app
from report_contract import catalog as report_catalog, validate_report
from report_engine import build_spatial_report
from report_export import pdf_bytes, report_csv
from security import access_log, session_store, user_directory
from service import RuntimeService
from spatial_contract import require_valid
from spatial_store import InMemorySpatialStore

from test_b47_contract import base_document, catalog as spatial_catalog

FIXED_PERIOD = {"start": "2026-12-06T00:00:00Z", "end": "2026-12-06T01:00:00Z", "timezone": "UTC", "granularity": "none"}


def build_document():
    return require_valid(base_document(), spatial_catalog())


def test_spatial_report_envelope_sections_and_figure():
    report = build_spatial_report(
        build_document(), spatial_catalog(),
        options={
            "period": FIXED_PERIOD,
            "motion_series": [{"metric_id": "shaft_angle_deg", "unit": "deg", "points": [
                {"start": "2026-12-06T00:00:00Z", "value": "0"},
                {"start": "2026-12-06T00:00:01Z", "value": "180"},
            ]}],
            "states": [{"asset_id": "pump-1", "state": "RUNNING", "time": "2026-12-06T00:00:00Z", "quality": "valida"}],
            "events": [{"id": "ev-1", "kind": "Falla simulada", "description": "Pérdida de señal", "time": "2026-12-06T00:00:02Z", "severity": "warning", "state": "activa"}],
        },
    )
    validate_report(report)
    assert report["families"] == ["R-ESP-01"]
    assert len(report["sections"]) == 6
    plan = report["sections"][0]
    assert plan["figures"][0]["figure_id"] == "spatial-plan"
    assert plan["figures"][0]["svg"].startswith("<svg")
    assert report["sections"][3]["status"] == "completo"
    assert report["sections"][4]["findings"][0]["title"] == "Falla simulada"
    assert any(row["key"] == "digest" for row in report["sections"][5]["tables"][0]["rows"])
    again = build_spatial_report(build_document(), spatial_catalog(), options={"period": FIXED_PERIOD, "motion_series": report["sections"][3]["series"], "states": report["sections"][4]["tables"][0]["rows"], "events": [{"id": "ev-1", "kind": "Falla simulada", "description": "Pérdida de señal", "time": "2026-12-06T00:00:02Z", "severity": "warning", "state": "activa"}]})
    assert again["content_hash"] == report["content_hash"]


def test_spatial_report_csv_and_pdf_are_coherent():
    report = build_spatial_report(build_document(), spatial_catalog(), options={"period": FIXED_PERIOD})
    csv_data = report_csv(report)
    pdf_data = pdf_bytes(report)
    text = csv_data.decode("utf-8-sig")
    assert csv_data.startswith(b"\xef\xbb\xbf")
    assert "Plano 2D y estructura" in text
    assert "pump-1" in text
    assert "vb-pump" in text
    assert "rel-1" in text
    assert "<svg" not in text
    assert pdf_data.startswith(b"%PDF")
    assert len(pdf_data) > 4000
    plan = report["sections"][0]["figures"][0]
    assert len(plan["plan"]["shapes"]) > len(plan["plan"]["placements"])
    assert any(shape["type"] in ("polygon", "polyline", "circle") for shape in plan["plan"]["shapes"])


def test_report_catalog_preserves_existing_types_and_adds_spatial():
    families = {entry["family"] for entry in report_catalog()}
    assert "R-ESP-01" in families
    for family in ("R-OPE-01", "R-MAG-04", "R-ALR-02", "R-ACT-03", "R-SIM-02", "R-ING-01"):
        assert family in families
    assert len(families) == 18
    report = build_spatial_report(build_document(), spatial_catalog(), options={"period": FIXED_PERIOD})
    assert report["families"] == ["R-ESP-01"]


@pytest.fixture()
def client():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    service.spatial_store = InMemorySpatialStore()
    service.spatial_available = True
    app = create_app(service)
    with TestClient(app) as test_client:
        yield test_client


def login(client, username):
    response = client.post("/api/v1/auth/login", json={"username": username, "password": f"{username}-local"})
    assert response.status_code == 200, response.text
    return response.json()["token"]


def headers(token):
    return {"Authorization": f"Bearer {token}"}


def test_spatial_report_endpoint_and_exports(client):
    technician = login(client, "technician")
    created = client.post("/api/v1/spatial", json={"document": base_document(), "catalog": spatial_catalog()}, headers=headers(technician))
    assert created.status_code == 201, created.text
    preview = client.post("/api/v1/spatial/industrial:test/report", json={"options": {"period": FIXED_PERIOD}}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    assert preview.json()["families"] == ["R-ESP-01"]
    csv_response = client.post("/api/v1/spatial/industrial:test/report/export", json={"format": "csv", "options": {"period": FIXED_PERIOD}}, headers=headers(technician))
    assert csv_response.status_code == 200, csv_response.text
    assert csv_response.content.startswith(b"\xef\xbb\xbf")
    pdf_response = client.post("/api/v1/spatial/industrial:test/report/export", json={"format": "pdf", "options": {"period": FIXED_PERIOD}}, headers=headers(technician))
    assert pdf_response.status_code == 200, pdf_response.text
    assert pdf_response.content.startswith(b"%PDF")
    assert client.post("/api/v1/spatial/missing/report", json={"options": {}}, headers=headers(technician)).status_code == 404
