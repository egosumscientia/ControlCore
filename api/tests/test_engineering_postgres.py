from __future__ import annotations

import base64
import hashlib
import os

import pytest

psycopg = pytest.importorskip("psycopg")

from fastapi.testclient import TestClient

from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references
from test_engineering_sizing import inputs as sizing_inputs, study as sizing_study
from test_engineering_applications import payload as application_payload
from test_engineering_tuning import algorithm, experiment, plant, study as tuning_study
from test_engineering_sequences import payload as sequence_payload
from test_engineering_commissioning import case, protocol
from test_engineering_multiaxis import multi_payload
from test_engineering_reports import REPORT_TYPES

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(not PG_URI, reason="CONTROLCORE_PG_URI is required for PostgreSQL tests")


def test_engineering_real_postgres_b41_to_b46_and_b17_apply():
    user_directory.reset(); session_store.clear(); access_log.clear()
    service = RuntimeService(autostep=False)
    assert service.db_available
    assert service.engineering.persistent
    app = create_app(service)
    with TestClient(app) as client:
        technician = login(client, "technician")
        admin = login(client, "admin")
        project = client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=headers(technician))
        assert project.status_code == 201, project.text
        updated = project_document()
        updated["project"]["name"] = "Persistido"
        saved = client.put("/api/v1/engineering/projects/prj-line-1", json={"document": updated, "expected_revision": 1, "references": references()}, headers=headers(technician))
        assert saved.status_code == 200, saved.text
        conflict = client.put("/api/v1/engineering/projects/prj-line-1", json={"document": updated, "expected_revision": 1, "references": references()}, headers=headers(technician))
        assert conflict.status_code == 409

        with psycopg.connect(PG_URI) as connection:
            with connection.cursor() as cursor:
                cursor.execute("SELECT count(*) FROM engineering_project")
                assert cursor.fetchone()[0] == 1
                cursor.execute("SELECT count(*) FROM engineering_revision WHERE record_type='project'")
                assert cursor.fetchone()[0] == 2
                cursor.execute("SELECT count(*) FROM engineering_audit")
                assert cursor.fetchone()[0] >= 2
        verified = client.get("/api/v1/engineering/audit/verify", headers=headers(admin))
        assert verified.status_code == 200
        assert verified.json()["valid"] is True

        content = b"memoria tecnica persistida"
        digest = "sha256:" + hashlib.sha256(content).hexdigest()
        document = {
            "document_id": "doc-pg", "name": "Memoria", "sha256": digest,
            "bytes": len(content), "revision": 1, "media_type": "text/plain",
            "content_base64": base64.b64encode(content).decode("ascii"),
        }
        added = client.post("/api/v1/engineering/projects/prj-line-1/documents", json={"document": document}, headers=headers(technician))
        assert added.status_code == 200, added.text

        second = project_document()
        second["project"]["project_id"] = "prj-line-2"
        second["record_id"] = "prj-line-2"
        second["project"]["code"] = "LINEA-02"
        second["project"]["name"] = "Segundo proyecto"
        second_project = client.post("/api/v1/engineering/projects", json={"document": second, "references": references()}, headers=headers(technician))
        assert second_project.status_code == 201, second_project.text
        second_study = sizing_study()
        second_study["study_id"] = "siz-002"
        second_study["project_id"] = "prj-line-2"
        second_sizing = client.post("/api/v1/engineering/sizing", json={"study": second_study, "inputs": sizing_inputs()}, headers=headers(technician))
        assert second_sizing.status_code == 201, second_sizing.text

        sizing = client.post("/api/v1/engineering/sizing", json={"study": sizing_study(), "inputs": sizing_inputs()}, headers=headers(technician))
        assert sizing.status_code == 201, sizing.text
        application = client.post("/api/v1/engineering/applications", json=application_payload("conveyor"), headers=headers(technician))
        assert application.status_code == 201, application.text
        multi = multi_payload()
        multi["application"]["application_id"] = "app-multi-pg"
        assert client.post("/api/v1/engineering/applications", json=multi, headers=headers(technician)).status_code == 201
        multi_run = client.post(
            "/api/v1/engineering/applications/app-multi-pg/simulate-multiaxis",
            json={"master_rpm": "100", "duration_ms": 500, "coupling": True, "seed": 3},
            headers=headers(technician),
        )
        assert multi_run.status_code == 200, multi_run.text
        assert multi_run.json()["validity"] == "nominal"
        multi_record = client.get("/api/v1/engineering/applications/app-multi-pg", headers=headers(technician)).json()
        multi_document = multi_record["document"]
        multi_document["multiaxis_result"] = multi_run.json()
        assert client.put(
            "/api/v1/engineering/applications/app-multi-pg",
            json={"document": multi_document, "expected_revision": multi_record["revision"]},
            headers=headers(technician),
        ).status_code == 200
        tuning = client.post("/api/v1/engineering/tuning", json={"study": tuning_study(), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}, headers=headers(technician))
        assert tuning.status_code == 201, tuning.text
        sequence = client.post("/api/v1/engineering/sequences", json=sequence_payload(), headers=headers(technician))
        assert sequence.status_code == 201, sequence.text
        client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "en_revision"}, headers=headers(technician))
        client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "aprobado"}, headers=headers(admin))
        assert client.post("/api/v1/engineering/sequences/seq-001/compile", headers=headers(technician)).status_code == 200
        l2_started = client.post("/api/v1/engineering/sequences/seq-001/runtime/l2/start", headers=headers(technician))
        assert l2_started.status_code == 200, l2_started.text
        l2_run_id = l2_started.json()["run_id"]
        for value in (False, True, False):
            advanced = client.post(
                f"/api/v1/engineering/sequences/runtime/l2/{l2_run_id}/advance",
                json={"milliseconds": 1, "inputs": {"start": {"value": value, "valid": True}}},
                headers=headers(technician),
            )
            assert advanced.status_code == 200, advanced.text
        l2_stopped = client.post(f"/api/v1/engineering/sequences/runtime/l2/{l2_run_id}/stop", headers=headers(technician))
        assert l2_stopped.status_code == 200, l2_stopped.text
        assert l2_stopped.json()["snapshot"]["scan_count"] == 3
        run = client.post("/api/v1/engineering/sequences/seq-001/runtime/start", headers=headers(admin))
        assert run.status_code == 200, run.text
        scan = client.post(f"/api/v1/engineering/sequences/runtime/{run.json()['run_id']}/scan", json={"inputs": {"start": {"value": True, "valid": True}}, "now_ms": 0}, headers=headers(admin))
        assert scan.status_code == 200
        assert scan.json()["active_steps"] == ["s1"]

        client.post("/api/v1/engineering/tuning/tun-001/status", json={"status": "en_revision"}, headers=headers(technician))
        client.post("/api/v1/engineering/tuning/tun-001/status", json={"status": "aprobado"}, headers=headers(admin))
        applied = client.post("/api/v1/engineering/tuning/tun-001/apply", json={"authorization_id": "AUTH-B44-PG"}, headers=headers(admin))
        assert applied.status_code == 200, applied.text
        assert applied.json()["accepted"] is True
        rolled = client.post("/api/v1/engineering/tuning/tun-001/rollback", json={"previous": applied.json()["previous"], "authorization_id": "AUTH-B44-PG-RB"}, headers=headers(admin))
        assert rolled.status_code == 200, rolled.text
        assert rolled.json()["rolled_back"] is True

        commissioning = protocol()
        commissioning["protocol_id"] = "prt-pg"
        payload = {"protocol": commissioning, "preconditions": [{"kind": "record_approved", "record_type": "sequence", "record_id": "seq-001"}], "cases": [case()]}
        created = client.post("/api/v1/engineering/commissioning", json=payload, headers=headers(technician))
        assert created.status_code == 201, created.text
        client.post("/api/v1/engineering/commissioning/prt-pg/status", json={"status": "en_revision"}, headers=headers(technician))
        client.post("/api/v1/engineering/commissioning/prt-pg/status", json={"status": "aprobado"}, headers=headers(admin))
        executed = client.post("/api/v1/engineering/commissioning/prt-pg/run", json={"seed": 9}, headers=headers(technician))
        assert executed.status_code == 200, executed.text
        assert executed.json()["verdict"]["status"] == "pass"
        report = client.post(f"/api/v1/engineering/commissioning/runs/{executed.json()['run_id']}/report", headers=headers(technician))
        assert report.status_code == 200, report.text
        generated = []
        for report_type in REPORT_TYPES:
            response = client.post(
                "/api/v1/engineering/projects/prj-line-1/reports",
                json={"report_type": report_type}, headers=headers(technician),
            )
            assert response.status_code == 201, (report_type, response.text)
            generated.append(response.json()["report"])
        stored_reports = client.get("/api/v1/engineering/projects/prj-line-1/reports", headers=headers(technician))
        assert stored_reports.status_code == 200
        assert {item["report_type"] for item in stored_reports.json()} == set(REPORT_TYPES)
        first_trace = client.get("/api/v1/engineering/projects/prj-line-1/traceability", headers=headers(technician)).json()
        second_trace = client.get("/api/v1/engineering/projects/prj-line-2/traceability", headers=headers(technician)).json()
        assert len(first_trace["artifacts"]) == 6
        assert len(second_trace["artifacts"]) == 1
        assert {item["id"] for item in first_trace["artifacts"]}.isdisjoint({item["id"] for item in second_trace["artifacts"]})

        with psycopg.connect(PG_URI) as connection:
            with connection.cursor() as cursor:
                for record_type in ("sizing", "application", "tuning", "sequence", "commissioning"):
                    cursor.execute("SELECT count(*) FROM engineering_revision WHERE record_type=%s", (record_type,))
                    assert cursor.fetchone()[0] >= 1, record_type
                cursor.execute("SELECT count(*) FROM engineering_revision WHERE record_type='sequence_compiled'")
                assert cursor.fetchone()[0] >= 1
                cursor.execute("SELECT count(*) FROM engineering_revision WHERE record_type='commissioning_run'")
                assert cursor.fetchone()[0] >= 1
                cursor.execute("SELECT count(*) FROM engineering_project")
                assert cursor.fetchone()[0] == 2
                cursor.execute("SELECT count(*) FROM report_document")
                assert cursor.fetchone()[0] >= len(REPORT_TYPES)

    restarted = RuntimeService(autostep=False)
    assert restarted.db_available and restarted.engineering.persistent
    app2 = create_app(restarted)
    with TestClient(app2) as client2:
        token = login(client2, "admin")
        recovered = client2.get("/api/v1/engineering/projects/prj-line-1", headers=headers(token))
        assert recovered.status_code == 200, recovered.text
        assert recovered.json()["document"]["project"]["name"] == "Persistido"
        document = client2.get("/api/v1/engineering/projects/prj-line-1/documents/doc-pg", headers=headers(token))
        assert document.status_code == 200, document.text
        assert base64.b64decode(document.json()["content_base64"]) == content
        projects = client2.get("/api/v1/engineering/projects", headers=headers(token))
        assert len(projects.json()) == 2
        recovered_multi = client2.get("/api/v1/engineering/applications/app-multi-pg", headers=headers(token))
        assert recovered_multi.status_code == 200
        assert recovered_multi.json()["document"]["multiaxis_result"]["trace_sha256"] == multi_run.json()["trace_sha256"]
        recovered_reports = client2.get("/api/v1/engineering/projects/prj-line-1/reports", headers=headers(token))
        assert {item["report_type"] for item in recovered_reports.json()} == set(REPORT_TYPES)
        first = generated[0]
        recovered_report = client2.get(
            f"/api/v1/engineering/projects/prj-line-1/reports/{first['report_id']}?revision=1",
            headers=headers(token),
        )
        assert recovered_report.status_code == 200, recovered_report.text
        assert recovered_report.json()["document"]["content_hash"] == first["content_hash"]
        executions = client2.get(
            "/api/v1/engineering/sequences/executions?sequence_id=seq-001",
            headers=headers(token),
        )
        assert executions.status_code == 200, executions.text
        l2_record = next(item for item in executions.json() if item["run_id"] == l2_run_id)
        assert l2_record["engine"] == "l2"
        assert l2_record["status"] == "detenido"
        assert l2_record["scans"] == 3
        history = client2.get(
            f"/api/v1/engineering/sequences/runtime/l2/{l2_run_id}/history",
            headers=headers(token),
        )
        assert history.status_code == 200, history.text
        assert history.json()["history"]
