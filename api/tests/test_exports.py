from __future__ import annotations

import hashlib

from fastapi.testclient import TestClient

from main import create_app
from report_export import export_bytes, report_csv, samples_csv
from security import access_log, session_store, user_directory
from service import RuntimeService

from tests.test_reports import headers, login, request_body, seed_history


def test_report_csv_bom_formula_escape_and_manifest():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    document = service.report_preview(request_body(start, end, "R-OPE-01"), "tester")
    document["sections"][0]["tables"][0]["rows"][0]["asset_id"] = "=SUM(A1)"
    data = report_csv(document)
    assert data.startswith(b"\xef\xbb\xbf")
    assert b"\r\n" in data
    assert b"'=SUM(A1)" in data
    assert b"-" in data
    csv_bytes, csv_media, csv_name, csv_manifest = export_bytes(document, "csv")
    assert csv_media.startswith("text/csv")
    assert csv_name.endswith(".csv")
    assert csv_manifest["files"][0]["sha256"] == "sha256:" + hashlib.sha256(csv_bytes).hexdigest()
    assert csv_manifest["schema_version"] == "controlcore.report.export/1"


def test_pdf_is_professional_and_deterministic():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    document = service.report_preview(request_body(start, end, "R-OPE-01"), "tester")
    first, media, name, manifest = export_bytes(document, "pdf")
    second, _, _, _ = export_bytes(document, "pdf")
    assert media == "application/pdf"
    assert name.endswith(".pdf")
    assert first.startswith(b"%PDF")
    assert len(first) > 2000
    assert first == second
    assert manifest["files"][0]["sha256"] == "sha256:" + hashlib.sha256(first).hexdigest()


def test_export_endpoints_and_raw_samples_csv():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        body = request_body(start, end, "R-OPE-01")
        body["format"] = "csv"
        csv_response = client.post("/api/v1/reports/export", json=body, headers=headers(operator))
        assert csv_response.status_code == 200, csv_response.text
        assert csv_response.headers["content-type"].startswith("text/csv")
        assert csv_response.content.startswith(b"\xef\xbb\xbf")
        assert "X-Export-Id" in csv_response.headers
        body["format"] = "pdf"
        pdf_response = client.post("/api/v1/reports/export", json=body, headers=headers(operator))
        assert pdf_response.status_code == 200, pdf_response.text
        assert pdf_response.headers["content-type"] == "application/pdf"
        assert pdf_response.content.startswith(b"%PDF")
        raw = client.get(
            "/api/v1/history/export.csv",
            params={"start": start.isoformat(), "end": end.isoformat(), "timezone": "UTC"},
            headers=headers(operator),
        )
        assert raw.status_code == 200, raw.text
        assert raw.content.startswith(b"\xef\xbb\xbf")
        assert b"current_a" in raw.content
        assert samples_csv([]).startswith(b"\xef\xbb\xbf")
