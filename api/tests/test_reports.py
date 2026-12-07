from __future__ import annotations

from datetime import datetime, timedelta, timezone

from fastapi.testclient import TestClient

from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService

MAGNITUDES = [
    ("current_a", "A", "12.5"),
    ("bus_voltage_v", "V", "48.0"),
    ("speed_rpm", "rpm", "1500.0"),
    ("position_rad", "rad", "3.14"),
    ("torque_reference_nm", "N·m", "2.5"),
    ("motor_temperature_c", "°C", "42.0"),
    ("power_temperature_c", "°C", "38.0"),
]


def login(client: TestClient, username: str) -> str:
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": f"{username}-local"},
    )
    assert response.status_code == 200, response.text
    return response.json()["token"]


def headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def seed_history(service: RuntimeService) -> tuple[datetime, datetime]:
    end = datetime.now(timezone.utc).replace(microsecond=0)
    start = end - timedelta(hours=1)
    session = {
        "session_id": "ses-report-01",
        "installation_id": "lab",
        "clock_domain": "real",
        "time_scale": "1",
        "seed": None,
        "origin": "simulado",
        "family": "bldc",
        "variant": "bldc-48v",
        "configuration_version": 3,
        "configuration_hash": "sha256:abc",
        "scenario_ref": "scene-01",
        "started_ns": 0,
        "started_at": start.isoformat(),
        "ended_ns": 3_600_000_000_000,
        "ended_at": end.isoformat(),
    }
    service.history_store.create_session(session)
    samples = []
    for index in range(61):
        wall = (start + timedelta(minutes=index)).isoformat()
        time_ns = index * 60_000_000_000
        for magnitude, unit, value in MAGNITUDES:
            samples.append(
                {
                    "sample_id": f"sample-report-{index}-{magnitude}",
                    "session_id": session["session_id"],
                    "installation_id": "lab",
                    "asset_id": "core-01",
                    "axis_id": "axis-1",
                    "magnitude": magnitude,
                    "unit": unit,
                    "time_ns": time_ns,
                    "wall_time": wall,
                    "sequence": index,
                    "value": value,
                    "sample_status": "valid",
                    "quality": "valida",
                    "data_mode": "simulado",
                    "source_kind": "test",
                    "source_ref": "seed",
                }
            )
    service.history_store.append_samples(samples)
    intervals = [
        ("READY", 0, 10, 0),
        ("RUNNING", 10, 40, 1),
        ("STOPPING", 40, 45, 2),
        ("DISABLED", 45, 60, 3),
    ]
    service.history_store.append_state_intervals(
        [
            {
                "interval_id": f"state-report-{index}",
                "session_id": session["session_id"],
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "axis-1",
                "state": state,
                "state_code": code,
                "start_ns": begin * 60_000_000_000,
                "end_ns": finish * 60_000_000_000,
                "start_at": (start + timedelta(minutes=begin)).isoformat(),
                "end_at": (start + timedelta(minutes=finish)).isoformat(),
                "quality": "valida",
                "data_mode": "simulado",
                "source_kind": "test",
                "source_ref": "seed",
            }
            for index, (state, begin, finish, code) in enumerate(intervals)
        ]
    )
    service.history_store.append_events(
        [
            {
                "source_event_id": "evt-report-1",
                "session_id": session["session_id"],
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "",
                "event_type": "alarm_activation",
                "severity": "warning",
                "state": "active",
                "code": "OVERLOAD",
                "cause": "",
                "context": "",
                "correlation": "",
                "time_ns": 20 * 60_000_000_000,
                "wall_time": (start + timedelta(minutes=20)).isoformat(),
                "source_kind": "event_log",
                "source_ref": "evt-report-1",
            },
            {
                "source_event_id": "evt-report-2",
                "session_id": session["session_id"],
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "",
                "event_type": "fault",
                "severity": "trip",
                "state": "recorded",
                "code": "OVERCURRENT",
                "cause": "",
                "context": "",
                "correlation": "",
                "time_ns": 30 * 60_000_000_000,
                "wall_time": (start + timedelta(minutes=30)).isoformat(),
                "source_kind": "event_log",
                "source_ref": "evt-report-2",
            },
        ]
    )
    return start, end


def request_body(start: datetime, end: datetime, family: str = "R-OPE-01") -> dict:
    return {
        "families": [family],
        "scope": {"installation_id": "lab", "asset_ids": ["core-01"], "scenario_ref": "scene-01"},
        "period": {
            "start": start.isoformat(),
            "end": end.isoformat(),
            "timezone": "UTC",
            "granularity": "hour",
        },
        "options": {"include_simulated": True, "detail": True},
        "template": "operativo-turno",
    }


def test_invalid_persisted_interval_is_declared_in_report():
    from report_engine import build_report

    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    epoch = datetime(1970, 1, 1, tzinfo=timezone.utc)
    start_ns = int((start - epoch).total_seconds() * 1_000_000_000)
    service.history_store.intervals.append(
        {
            "interval_id": "state-invalid-time",
            "session_id": "ses-report-01",
            "installation_id": "lab",
            "asset_id": "core-01",
            "axis_id": "axis-1",
            "state": "RUNNING",
            "state_code": 1,
            "start_ns": start_ns + 1,
            "end_ns": start_ns + 2,
            "start_at": "not-a-timestamp",
            "end_at": "not-a-timestamp",
            "quality": "no_valida",
            "data_mode": "simulado",
            "source_kind": "test",
            "source_ref": "invalid",
        }
    )
    document = build_report(service.history_store, request_body(start, end, "R-OPE-01"))
    assert document["data_quality"]["excluded_invalid_time"] >= 1
    assert document["data_quality"]["exclusion_reasons"]["state_interval"] >= 1
    assert "datos_con_tiempo_invalido_omitidos" in document["limitations"]


def test_catalog_has_engineering_and_spatial_families():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        catalog = client.get("/api/v1/reports/catalog", headers=headers(operator)).json()
        assert len(catalog) == 18
        assert {item["family"] for item in catalog} >= {"R-OPE-01", "R-SIM-02", "R-ESP-01"}
        templates = client.get("/api/v1/reports/templates", headers=headers(operator)).json()
        assert len(templates) == 8


def test_all_sixteen_reports_build_with_contract_and_determinism():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        families = [
            "R-OPE-01", "R-OPE-02", "R-OPE-03", "R-OPE-04",
            "R-MAG-01", "R-MAG-02", "R-MAG-03", "R-MAG-04",
            "R-ALR-01", "R-ALR-02", "R-MNT-01",
            "R-ACT-01", "R-ACT-02", "R-ACT-03",
            "R-SIM-01", "R-SIM-02",
        ]
        documents = {}
        for family in families:
            response = client.post(
                "/api/v1/reports/preview",
                json=request_body(start, end, family),
                headers=headers(operator),
            )
            assert response.status_code == 200, (family, response.text)
            document = response.json()
            assert document["schema_version"] == "controlcore.report/1"
            assert document["families"] == [family]
            assert document["sections"]
            assert document["content_hash"].startswith("sha256:")
            assert document["report_id"].startswith("sha256:")
            documents[family] = document
        repeated = client.post(
            "/api/v1/reports/preview",
            json=request_body(start, end, "R-OPE-01"),
            headers=headers(operator),
        ).json()
        assert repeated["content_hash"] == documents["R-OPE-01"]["content_hash"]
        assert repeated["report_id"] == documents["R-OPE-01"]["report_id"]
        assert documents["R-OPE-04"]["sections"][0]["status"] == "no_disponible"
        assert any(metric["metric_id"] == "availability" for metric in documents["R-OPE-02"]["sections"][0]["metrics"])


def test_spatial_scope_and_scenario_comparison():
    from tests.test_spatial_api import catalog as spatial_catalog, document as spatial_document

    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    second_session = {
        "session_id": "ses-report-02",
        "installation_id": "lab",
        "clock_domain": "simulated",
        "time_scale": "10",
        "seed": "42",
        "origin": "simulado",
        "scenario_ref": "scene-02",
        "started_ns": 0,
        "started_at": start.isoformat(),
        "ended_ns": 3_600_000_000_000,
        "ended_at": end.isoformat(),
    }
    service.history_store.create_session(second_session)
    service.history_store.append_samples(
        [
            {
                "sample_id": "sample-scene-02-current",
                "session_id": "ses-report-02",
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "axis-1",
                "magnitude": "current_a",
                "unit": "A",
                "time_ns": 1_000_000,
                "wall_time": (start + timedelta(minutes=5)).isoformat(),
                "sequence": 1,
                "value": "10.0",
                "sample_status": "valid",
                "quality": "valida",
                "data_mode": "simulado",
                "source_kind": "test",
                "source_ref": "seed",
            }
        ]
    )
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        from spatial_contract import require_valid

        sealed = require_valid(spatial_document(), spatial_catalog())
        service.spatial_store.create(sealed, spatial_catalog(), "technician")
        spatial_body = request_body(start, end, "R-ACT-01")
        spatial_body["scope"] = {"installation_id": "lab", "spatial_id": "sp:test"}
        spatial_report = client.post(
            "/api/v1/reports/preview", json=spatial_body, headers=headers(operator)
        )
        assert spatial_report.status_code == 200, spatial_report.text
        assert spatial_report.json()["scope"]["spatial_id"] == "sp:test"
        assert spatial_report.json()["sections"][0]["metrics"]

        comparison = request_body(start, end, "R-SIM-02")
        comparison["scope"] = {"installation_id": "lab", "asset_ids": ["core-01"]}
        comparison["options"] = {
            "include_simulated": True,
            "reference_scenario_ref": "scene-01",
            "evaluation_scenario_ref": "scene-02",
        }
        compared = client.post(
            "/api/v1/reports/preview", json=comparison, headers=headers(operator)
        )
        assert compared.status_code == 200, compared.text
        document = compared.json()
        assert document["sections"][0]["status"] == "completo"
        values = {metric["metric_id"]: metric["value"] for metric in document["sections"][0]["metrics"]}
        assert values["reference_samples"] == "60"
        assert values["evaluation_samples"] == "1"


def test_temporal_comparison_uses_previous_period():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    previous_start = start - timedelta(hours=1)
    service.history_store.append_state_intervals(
        [
            {
                "interval_id": "state-previous-running",
                "session_id": "ses-report-01",
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "axis-1",
                "state": "RUNNING",
                "state_code": 1,
                "start_ns": 0,
                "end_ns": 1_800_000_000_000,
                "start_at": previous_start.isoformat(),
                "end_at": (previous_start + timedelta(minutes=30)).isoformat(),
                "quality": "valida",
                "data_mode": "simulado",
                "source_kind": "test",
                "source_ref": "seed",
            },
            {
                "interval_id": "state-previous-stopping",
                "session_id": "ses-report-01",
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "axis-1",
                "state": "STOPPING",
                "state_code": 2,
                "start_ns": 1_800_000_000_000,
                "end_ns": 3_600_000_000_000,
                "start_at": (previous_start + timedelta(minutes=30)).isoformat(),
                "end_at": start.isoformat(),
                "quality": "valida",
                "data_mode": "simulado",
                "source_kind": "test",
                "source_ref": "seed",
            },
        ]
    )
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        document = client.post(
            "/api/v1/reports/preview",
            json=request_body(start, end, "R-OPE-02"),
            headers=headers(operator),
        ).json()
        values = {metric["metric_id"]: metric["value"] for metric in document["sections"][0]["metrics"]}
        assert values["previous_availability"] is not None
        assert float(values["previous_availability"]) == 50.0
        assert values["availability_difference"] is not None


def test_report_permissions_and_invalid_period():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        bad = request_body(start, start)
        response = client.post("/api/v1/reports/preview", json=bad, headers=headers(operator))
        assert response.status_code == 422
        assert response.json()["error"]["code"] == "HISTORY_PERIOD_INVALID"
        assert client.get("/api/v1/reports/archive", headers=headers(operator)).status_code == 403
        document = client.post(
            "/api/v1/reports/preview",
            json=request_body(start, end),
            headers=headers(operator),
        ).json()
        tampered = dict(document)
        tampered["content_hash"] = "sha256:" + "0" * 64
        admin = login(client, "admin")
        technician = login(client, "technician")
        archived = client.post(
            "/api/v1/reports/archive",
            json={"document": tampered, "reason": "prueba"},
            headers=headers(admin),
        )
        assert archived.status_code == 422
        saved = client.post(
            "/api/v1/reports/archive",
            json={"document": document, "reason": "prueba"},
            headers=headers(admin),
        )
        assert saved.status_code == 200, saved.text
        listed = client.get("/api/v1/reports/archive", headers=headers(technician))
        assert listed.status_code == 200
        assert listed.json()
        fetched = client.get(
            f"/api/v1/reports/archive/{document['report_id']}?revision=1",
            headers=headers(technician),
        )
        assert fetched.status_code == 200
        assert fetched.json()["document"]["content_hash"] == document["content_hash"]


def test_historical_energy_integrates_each_identity_series():
    from history_store import InMemoryHistoryStore
    from report_engine import build_report

    store = InMemoryHistoryStore()
    start = datetime.now(timezone.utc).replace(microsecond=0) - timedelta(hours=1)
    end = start + timedelta(hours=2)
    samples = []
    for session, current in (("ses-energy-a", "2"), ("ses-energy-b", "3")):
        for offset, value in ((0, current), (1, current)):
            for magnitude, unit, item in (
                ("current_a", "A", value), ("bus_voltage_v", "V", "10"),
            ):
                samples.append({
                    "sample_id": f"{session}-{offset}-{magnitude}",
                    "session_id": session, "installation_id": "lab-energy",
                    "asset_id": "asset-1", "axis_id": "axis-1",
                    "magnitude": magnitude, "unit": unit,
                    "time_ns": offset * 1_000_000_000,
                    "wall_time": (start + timedelta(seconds=offset)).isoformat(),
                    "sequence": offset, "value": item, "sample_status": "valid",
                    "quality": "valida", "data_mode": "simulado",
                    "source_kind": "test", "source_ref": "iv-c",
                })
    store.append_samples(samples)
    body = request_body(start, end, "R-MAG-04")
    body["scope"] = {"installation_id": "lab-energy", "asset_ids": ["asset-1"]}
    document = build_report(store, body)
    section = document["sections"][0]
    values = {metric["metric_id"]: metric["value"] for metric in section["metrics"]}
    assert abs(float(values["energy"]) - 50 / 3600) < 1e-9
    series = next(table for table in section["tables"] if table["table_id"] == "power_series")
    assert len(series["rows"]) == 2
    assert {row["session_id"] for row in series["rows"]} == {"ses-energy-a", "ses-energy-b"}


def test_coverage_exposure_and_chronological_union_are_distinct():
    from history_store import InMemoryHistoryStore
    from report_engine import build_report

    store = InMemoryHistoryStore()
    start = datetime.now(timezone.utc).replace(microsecond=0) - timedelta(hours=1)
    end = start + timedelta(hours=1)
    half = start + timedelta(minutes=30)
    store.append_state_intervals([
        {
            "interval_id": f"state-{asset}", "session_id": "ses-cover",
            "installation_id": "lab-cover", "asset_id": asset, "axis_id": "axis-1",
            "state": "RUNNING", "state_code": 1, "start_ns": 0,
            "end_ns": 1_800_000_000_000, "start_at": start.isoformat(),
            "end_at": half.isoformat(), "quality": "valida", "data_mode": "simulado",
            "source_kind": "test", "source_ref": "iv-c",
        }
        for asset in ("asset-a", "asset-b")
    ])
    body = request_body(start, end, "R-OPE-02")
    body["scope"] = {"installation_id": "lab-cover", "asset_ids": ["asset-a", "asset-b"]}
    document = build_report(store, body)
    values = {metric["metric_id"]: metric["value"] for metric in document["sections"][0]["metrics"]}
    assert abs(float(values["exposure_coverage"]) - 50.0) < 1e-9
    assert abs(float(values["chronological_coverage"]) - 50.0) < 1e-9
    assert float(values["unclassified_time"]) == 3600.0
    assert abs(float(values["availability"]) - 100.0) < 1e-9
    operations = build_report(store, request_body(start, end, "R-OPE-01") | {"scope": body["scope"]})
    operation_values = {metric["metric_id"]: metric["value"] for metric in operations["sections"][0]["metrics"]}
    assert float(operation_values["observed_time"]) == 3600.0
    assert abs(float(operation_values["exposure_coverage"]) - 50.0) < 1e-9
