"""CC-ROB-01: pruebas focalizadas de robustez de API, servicios y persistencia lógica.

Cubren los defectos demostrados durante el programa (entradas no finitas,
magnitudes decimales no representables, dominios físicos imposibles, estructuras
malformadas y errores de expresión del runtime SFC) sin modificar contratos
aprobados ni tolerancias.
"""

from __future__ import annotations

import base64
import copy
import io
import json
import zipfile
from decimal import Decimal

import pytest
from fastapi.testclient import TestClient

import test_engineering_applications as app_fixtures
import test_engineering_commissioning as comm_fixtures
import test_engineering_sequences as seq_fixtures
import test_engineering_sizing as sizing_fixtures
import test_engineering_tuning as tuning_fixtures
from application_engine import evaluate as application_evaluate
from application_engine import simulate as application_simulate
from engineering_contract import EngineeringError
from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from sizing_engine import sensitivity as sizing_sensitivity
from spatial_store import InMemorySpatialStore
from test_engineering_projects import headers, login, project_document, references


@pytest.fixture()
def app():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    service.engineering.runtime = None
    service.spatial_store = InMemorySpatialStore()
    service.spatial_available = True
    return create_app(service)


@pytest.fixture()
def client(app):
    with TestClient(app, raise_server_exceptions=False) as test_client:
        yield test_client


def seed_project(client) -> dict[str, str]:
    technician = login(client, "technician")
    auth = headers(technician)
    created = client.post(
        "/api/v1/engineering/projects",
        json={"document": project_document(), "references": references()},
        headers=auth,
    )
    assert created.status_code == 201, created.text
    return auth


def spatial_fixture() -> tuple[dict, dict]:
    document = {
        "contract": "controlcore.spatial/1",
        "schema_version": 1,
        "spatial_id": "sp-rob",
        "revision": 0,
        "units": {"length": "mm", "angle": "deg"},
        "coordinate_system": {"x": "right", "y": "up", "rotation": "counterclockwise"},
        "frames": [{"frame_id": "site", "kind": "site", "origin_mm": {"x": 0, "y": 0}, "rotation_deg": 0, "parent_id": None}],
        "placements": [],
        "routes": [],
        "layers": [
            {"layer_id": "l1", "kind": "structure", "order": 0},
            {"layer_id": "l2", "kind": "equipment", "order": 1},
        ],
        "annotations": [],
        "groups": [],
        "bindings": {},
    }
    catalog = {
        "contract": "controlcore.symbols/1",
        "schema_version": 1,
        "fallback_id": "fb",
        "symbols": {"fb": {"id": "fb", "ports": [], "moving_parts": []}},
    }
    return document, catalog


def test_sizing_rejects_unrepresentable_and_nonphysical_inputs(client):
    auth = seed_project(client)
    baseline = client.post(
        "/api/v1/engineering/sizing/preview",
        json={"study": sizing_fixtures.study(), "inputs": sizing_fixtures.inputs()},
        headers=auth,
    )
    assert baseline.status_code == 200, baseline.text
    assert baseline.json()["document"]["validity"]["domain"] == "nominal"

    mutations = [
        ("huge", lambda p: p["load"]["static_torque_nm"].update(value="1e30"), "SIZING_VALUE_INVALID"),
        ("negative_inertia", lambda p: p["load"]["inertia_kg_m2"].update(value="-0.001"), "SIZING_VALUE_INVALID"),
        ("negative_motor_inertia", lambda p: p["load"]["motor_inertia_kg_m2"].update(value="-0.01"), "SIZING_VALUE_INVALID"),
        ("thermal_not_object", lambda p: p.update(thermal="bad"), "SIZING_SCHEMA_INVALID"),
        ("cycle_segment_not_object", lambda p: p["cycle"].update(segments=[1]), "SIZING_SCHEMA_INVALID"),
        ("missing_required", lambda p: p["load"].pop("static_torque_nm"), "SIZING_INPUT_MISSING"),
        (
            "negative_thermal_resistance",
            lambda p: p["thermal"].update(resistance_k_per_w={"value": "-2", "unit": "K/W", "data_class": "declarado", "source_ref": "test"}),
            "SIZING_VALUE_INVALID",
        ),
    ]
    for label, mutate, code in mutations:
        payload = sizing_fixtures.inputs()
        mutate(payload)
        response = client.post(
            "/api/v1/engineering/sizing/preview",
            json={"study": sizing_fixtures.study(), "inputs": payload},
            headers=auth,
        )
        assert response.status_code == 422, (label, response.text)
        assert response.json()["error"]["code"] == code, (label, response.text)

    bad_candidates = sizing_fixtures.inputs()
    bad_candidates["catalog_candidates"] = 5
    response = client.post(
        "/api/v1/engineering/sizing/preview",
        json={"study": sizing_fixtures.study(), "inputs": bad_candidates},
        headers=auth,
    )
    assert response.status_code == 422, response.text
    bad_correlations = sizing_fixtures.inputs()
    bad_correlations["correlations"] = [{"first": "load.static_torque_nm", "second": "load.friction_torque_nm", "coefficient": "2"}]
    response = client.post(
        "/api/v1/engineering/sizing",
        json={"study": sizing_fixtures.study(), "inputs": bad_correlations},
        headers=auth,
    )
    assert response.status_code == 422, response.text
    assert response.json()["error"]["code"] == "SIZING_UNCERTAINTY_INVALID"
    bad_uncertainty = sizing_fixtures.inputs()
    bad_uncertainty["load"]["static_torque_nm"]["uncertainty"] = {"status": "cuantificada", "value": "x", "unit": "N*m"}
    response = client.post(
        "/api/v1/engineering/sizing/preview",
        json={"study": sizing_fixtures.study(), "inputs": bad_uncertainty},
        headers=auth,
    )
    assert response.status_code == 422, response.text

    # Valores negativos legítimos (inversión de giro) siguen siendo admitidos.
    reversed_motion = sizing_fixtures.inputs()
    reversed_motion["motion"]["final_speed_rad_s"]["value"] = "-100"
    reversed_motion["cycle"]["segments"][0]["speed_rad_s"]["value"] = "-50"
    response = client.post(
        "/api/v1/engineering/sizing/preview",
        json={"study": sizing_fixtures.study(), "inputs": reversed_motion},
        headers=auth,
    )
    assert response.status_code == 200, response.text


def test_application_rejects_invalid_domain_and_unrepresentable_values(client):
    auth = seed_project(client)
    baseline = client.post("/api/v1/engineering/applications/preview", json=app_fixtures.payload(), headers=auth)
    assert baseline.status_code == 200, baseline.text

    domain_mutations = [
        ("negative_mass", lambda p: p["parameters"]["mass_kg"].update(value="-100")),
        ("zero_radius", lambda p: p["parameters"]["pulley_radius_m"].update(value="0")),
        ("negative_envelope", lambda p: p["operating_envelope"]["max_speed_rad_s"].update(value="-1")),
        (
            "inverted_temperature_range",
            lambda p: p["operating_envelope"].update(
                temperature_range_c={
                    "min": app_fixtures.val("50", "C"),
                    "max": app_fixtures.val("10", "C"),
                }
            ),
        ),
        ("huge_mass", lambda p: p["parameters"]["mass_kg"].update(value="1e30")),
    ]
    for label, mutate in domain_mutations:
        payload = app_fixtures.payload()
        mutate(payload)
        response = client.post("/api/v1/engineering/applications/preview", json=payload, headers=auth)
        assert response.status_code == 422, (label, response.text)

    created = client.post("/api/v1/engineering/applications", json=app_fixtures.payload(), headers=auth)
    assert created.status_code == 201, created.text
    for label, body in [
        ("eval_abc", {"speed_rad_s": "abc"}),
        ("eval_nan", {"speed_rad_s": "NaN"}),
        ("eval_inf", {"speed_rad_s": "Infinity"}),
        ("eval_huge", {"speed_rad_s": "1e30"}),
    ]:
        response = client.post("/api/v1/engineering/applications/app-conveyor/evaluate", json=body, headers=auth)
        assert response.status_code == 422, (label, response.text)
        assert response.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"
    for label, body in [
        ("dt_abc", {"dt_s": "abc"}),
        ("dt_nan", {"dt_s": "NaN"}),
        ("dt_inf", {"dt_s": "Infinity"}),
        ("dt_huge", {"dt_s": "1e30"}),
        ("speed_nan", {"speed_rad_s": "NaN"}),
        ("speed_huge", {"speed_rad_s": "1e30"}),
        ("torque_abc", {"motor_torque_nm": "abc"}),
    ]:
        response = client.post("/api/v1/engineering/applications/app-conveyor/simulate", json=body, headers=auth)
        assert response.status_code == 422, (label, response.text)
    ok = client.post("/api/v1/engineering/applications/app-conveyor/simulate", json={"steps": 10, "dt_s": "0.001"}, headers=auth)
    assert ok.status_code == 200, ok.text

    document = created.json()["document"]
    with pytest.raises(EngineeringError):
        application_evaluate(document, Decimal("NaN"))
    with pytest.raises(EngineeringError):
        application_simulate(document, dt_s="NaN")

    multi = app_fixtures.payload("multi_axis")
    created_multi = client.post("/api/v1/engineering/applications", json=multi, headers=auth)
    assert created_multi.status_code == 201, created_multi.text
    for label, body in [
        ("master_abc", {"master_rpm": "abc"}),
        ("master_nan", {"master_rpm": "NaN"}),
        ("master_huge", {"master_rpm": "1e30"}),
        ("position_abc", {"master_position_rad": "abc"}),
        ("disturbance_abc", {"disturbance_torque_nm": "abc"}),
        ("disturbance_without_axis", {"disturbance_torque_nm": "0.1"}),
        ("fault_unknown", {"fault_axis": 0, "fault": "bogus"}),
        ("fault_axis_out_of_range", {"fault_axis": 5, "fault": "bus_undervoltage"}),
        ("negative_axis_inertia", None),
    ]:
        if body is None:
            continue
        response = client.post(
            "/api/v1/engineering/applications/app-multi_axis/simulate-multiaxis",
            json=body,
            headers=auth,
        )
        assert response.status_code == 422, (label, response.text)
    valid_multi = client.post(
        "/api/v1/engineering/applications/app-multi_axis/simulate-multiaxis",
        json={"master_rpm": "100", "duration_ms": 50, "seed": 3},
        headers=auth,
    )
    assert valid_multi.status_code == 200, valid_multi.text

    negative_axes = app_fixtures.payload("multi_axis")
    negative_axes["application"]["axes"][0]["inertia_kg_m2"]["value"] = "-0.01"
    response = client.post("/api/v1/engineering/applications/preview", json=negative_axes, headers=auth)
    assert response.status_code == 422, response.text

    bad_time_scale = app_fixtures.payload()
    bad_time_scale["simulation_binding"]["time_scale"] = 123
    response = client.post("/api/v1/engineering/applications/preview", json=bad_time_scale, headers=auth)
    assert response.status_code == 422, response.text
    bad_damping = app_fixtures.payload("multi_axis")
    bad_damping["application"]["application_id"] = "app-multi-damping"
    bad_damping["constraints"] = {"interlocks": [], "coupling_damping_nms_rad": "abc"}
    response = client.post("/api/v1/engineering/applications", json=bad_damping, headers=auth)
    assert response.status_code == 422, response.text
    non_negative_damping = app_fixtures.payload("multi_axis")
    non_negative_damping["application"]["application_id"] = "app-multi-damping-neg"
    non_negative_damping["constraints"] = {"interlocks": [], "coupling_damping_nms_rad": "-1"}
    response = client.post("/api/v1/engineering/applications", json=non_negative_damping, headers=auth)
    assert response.status_code == 422, response.text
    bad_parameter_damping = app_fixtures.payload("multi_axis")
    bad_parameter_damping["application"]["application_id"] = "app-multi-damping-param"
    bad_parameter_damping["parameters"]["coupling_damping_nms_rad"] = "abc"
    response = client.post("/api/v1/engineering/applications", json=bad_parameter_damping, headers=auth)
    assert response.status_code == 422, response.text


def test_tuning_rejects_nonfinite_huge_and_unbounded_experiments(client):
    auth = seed_project(client)
    response = client.post(
        "/api/v1/engineering/tuning/identify",
        json={"samples": tuning_fixtures.synthetic_samples(), "sample_period_s": "1e30"},
        headers=auth,
    )
    assert response.status_code == 422, response.text
    assert response.json()["error"]["code"] == "TUNING_VALUE_INVALID"

    def preview_mutation(mutate) -> dict:
        plant_model = tuning_fixtures.plant()
        experiment = tuning_fixtures.experiment()
        algorithm = tuning_fixtures.algorithm()
        mutate(plant_model, experiment, algorithm)
        response = client.post(
            "/api/v1/engineering/tuning/preview",
            json={
                "study": tuning_fixtures.study(),
                "plant_model": plant_model,
                "experiment": experiment,
                "algorithm": algorithm,
            },
            headers=auth,
        )
        assert response.status_code == 422, response.text
        return response.json()["error"]

    assert preview_mutation(lambda p, e, a: p["parameters"]["gain"].update(value="1e30"))["code"] == "TUNING_VALUE_INVALID"
    assert preview_mutation(lambda p, e, a: e.update(amplitude=tuning_fixtures.val("NaN", "1")))["code"] == "TUNING_VALUE_INVALID"
    assert preview_mutation(lambda p, e, a: e.update(amplitude=tuning_fixtures.val("0", "1")))["code"] == "TUNING_VALUE_INVALID"
    assert preview_mutation(lambda p, e, a: e.update(duration_s="1000000000"))["code"] == "TUNING_VALUE_INVALID"


def test_commissioning_rejects_malformed_and_unbounded_cases(client):
    auth = seed_project(client)
    valid = {
        "protocol": comm_fixtures.protocol(),
        "preconditions": [],
        "cases": [comm_fixtures.case()],
    }
    response = client.post("/api/v1/engineering/commissioning/preview", json=valid, headers=auth)
    assert response.status_code == 200, response.text

    def preview_case(case_mutate) -> dict:
        case = comm_fixtures.case()
        case_mutate(case)
        response = client.post(
            "/api/v1/engineering/commissioning/preview",
            json={"protocol": comm_fixtures.protocol(), "preconditions": [], "cases": [case]},
            headers=auth,
        )
        assert response.status_code == 422, response.text
        return response.json()["error"]

    assert preview_case(lambda c: c["simulation"].update(duration_ms="abc"))["code"] == "COMMISSIONING_CASE_INVALID"
    assert preview_case(lambda c: c["simulation"].update(duration_ms=None))["code"] == "COMMISSIONING_CASE_INVALID"
    assert preview_case(lambda c: c["simulation"].update(faults=[1]))["code"] == "COMMISSIONING_CASE_INVALID"
    assert preview_case(lambda c: c["expected"].update(value="abc"))["code"] == "COMMISSIONING_CASE_INVALID"
    assert preview_case(lambda c: c["simulation"].update(duration_ms=1_000_000, sample_period_ms=1))["code"] == "COMMISSIONING_CASE_INVALID"
    response = client.post(
        "/api/v1/engineering/commissioning/preview",
        json={
            "protocol": comm_fixtures.protocol(),
            "preconditions": [],
            "cases": [dict(comm_fixtures.case(), simulation={
                **comm_fixtures.case()["simulation"],
                "faults": [{"at_ms": 0, "fault": "sensor_loss", "active": "false"}],
            })],
        },
        headers=auth,
    )
    assert response.status_code == 422, response.text

    core = comm_fixtures.core_case()
    core["simulation"]["duration_ms"] = 0
    response = client.post(
        "/api/v1/engineering/commissioning/preview",
        json={"protocol": comm_fixtures.protocol(), "preconditions": [], "cases": [core]},
        headers=auth,
    )
    assert response.status_code == 422, response.text

    core = comm_fixtures.core_case()
    core["simulation"]["commands"] = [1]
    response = client.post(
        "/api/v1/engineering/commissioning/preview",
        json={"protocol": comm_fixtures.protocol(), "preconditions": [], "cases": [core]},
        headers=auth,
    )
    assert response.status_code == 422, response.text
    core = comm_fixtures.core_case()
    core["simulation"]["faults"] = [{"at_ms": 0, "fault": "bus_undervoltage", "active": "false"}]
    response = client.post(
        "/api/v1/engineering/commissioning/preview",
        json={"protocol": comm_fixtures.protocol(), "preconditions": [], "cases": [core]},
        headers=auth,
    )
    assert response.status_code == 422, response.text


def test_sequence_validation_and_safe_runtime_on_expression_error(client):
    auth = seed_project(client)
    admin = headers(login(client, "admin"))

    for label, mutate in [
        ("interface_item", lambda p: p["interface"].update(inputs=[1])),
        ("action_item", lambda p: p["steps"][0].update(actions=[1])),
        ("condition_type", lambda p: p["transitions"][0].update(condition=[])),
        ("source_item", lambda p: p["transitions"][0].update(source_step_ids=[{"x": 1}])),
        ("timer_nan", lambda p: p["transitions"][0]["condition"].update(expression={"op": "timer", "step_id": "s0", "ms": "nan"})),
        ("timer_inf", lambda p: p["transitions"][0]["condition"].update(expression={"op": "timer", "step_id": "s0", "ms": "inf"})),
        ("timer_negative", lambda p: p["transitions"][0]["condition"].update(expression={"op": "timer", "step_id": "s0", "ms": -1})),
        ("timer_missing_step", lambda p: p["transitions"][0]["condition"].update(expression={"op": "timer", "step_id": "nope", "ms": 1})),
    ]:
        payload = seq_fixtures.payload()
        mutate(payload)
        response = client.post("/api/v1/engineering/sequences/preview", json=payload, headers=auth)
        assert response.status_code == 422, (label, response.text)

    nan_payload = seq_fixtures.payload()
    nan_payload["transitions"][0]["condition"]["expression"] = {
        "op": "eq", "left": {"var": "start"}, "right": {"const": "__NAN__"},
    }
    nan_body = json.dumps(nan_payload).replace('"__NAN__"', "NaN")
    response = client.post(
        "/api/v1/engineering/sequences/preview",
        content=nan_body,
        headers={**auth, "Content-Type": "application/json"},
    )
    assert response.status_code == 422, response.text

    # Expresión más profunda que el límite nativo L2 (32 niveles).
    deep = seq_fixtures.payload()
    expression: dict = {"op": "eq", "left": {"const": 1}, "right": {"const": 1}}
    for _ in range(40):
        expression = {"op": "not", "arg": expression}
    deep["transitions"][0]["condition"]["expression"] = expression
    response = client.post("/api/v1/engineering/sequences/preview", json=deep, headers=auth)
    assert response.status_code == 422, response.text

    runtime_payload = seq_fixtures.payload()
    runtime_payload["interface"]["inputs"].append({"name": "x", "type": "real", "unit": "1", "source_ref": "B19:x"})
    runtime_payload["transitions"][0]["condition"]["expression"] = {"op": "div", "left": {"var": "x"}, "right": {"const": 0}}
    runtime_payload["transitions"][1]["condition"]["expression"] = {"op": "eq", "left": {"var": "start"}, "right": {"const": True}}
    created = client.post("/api/v1/engineering/sequences", json=runtime_payload, headers=auth)
    assert created.status_code == 201, created.text
    assert client.post("/api/v1/engineering/sequences/seq-001/compile", headers=auth).status_code == 200
    assert client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "en_revision"}, headers=auth).status_code == 200
    assert client.post("/api/v1/engineering/sequences/seq-001/status", json={"status": "aprobado"}, headers=admin).status_code == 200
    started = client.post("/api/v1/engineering/sequences/seq-001/runtime/start", headers=admin)
    assert started.status_code == 200, started.text
    run_id = started.json()["run_id"]
    scan = client.post(
        f"/api/v1/engineering/sequences/runtime/{run_id}/scan",
        json={"inputs": {"x": "1", "start": True}, "now_ms": 0},
        headers=admin,
    )
    assert scan.status_code == 200, scan.text
    result = scan.json()
    assert result["status"] == "seguro"
    assert result["reason"] == "expression_error"
    assert result["active_steps"] == []
    assert result["transitions"] == []
    assert all(value is False for value in result["outputs"].values())
    after = client.post(
        f"/api/v1/engineering/sequences/runtime/{run_id}/scan",
        json={"inputs": {"x": "1", "start": False}, "now_ms": 1},
        headers=admin,
    )
    assert after.status_code == 200
    assert after.json()["status"] == "seguro"


def test_family_reference_inputs_reject_non_finite(app, client):
    operator = headers(login(client, "operator"))
    for path, field in [
        ("/api/v1/lab/family/speed", "rpm"),
        ("/api/v1/lab/family/position", "position_rad"),
        ("/api/v1/lab/family/torque", "torque_nm"),
    ]:
        for literal in ("NaN", "Infinity", "-Infinity"):
            body = '{"%s":%s}' % (field, literal)
            response = client.post(path, content=body, headers={**operator, "Content-Type": "application/json"})
            assert response.status_code == 422, (path, literal, response.text)
    state = client.get("/api/v1/lab/family", headers=operator)
    assert state.status_code == 200
    assert state.json().get("mode") != "position"
    service = app.state.service
    with pytest.raises(ValueError):
        service.family_set_speed(float("nan"))
    with pytest.raises(ValueError):
        service.family_set_position(float("inf"))
    with pytest.raises(ValueError):
        service.family_set_torque(float("nan"))
    ok = client.post("/api/v1/lab/family/position", json={"position_rad": 1.0}, headers=operator)
    assert ok.status_code == 200, ok.text


def test_config_unknown_parameter_returns_422(client):
    technician = headers(login(client, "technician"))
    validated = client.post("/api/v1/config/validate", json={"updates": {"nope": 1}}, headers=technician)
    assert validated.status_code == 422, validated.text
    assert validated.json()["error"]["code"] == "CONFIG_PARAMETER_UNKNOWN"
    changed = client.put(
        "/api/v1/config",
        json={"updates": {"nope": 1}, "reason": "test", "authorization_id": "AUTH-1"},
        headers=technician,
    )
    assert changed.status_code == 422, changed.text
    assert changed.json()["error"]["code"] == "CONFIG_PARAMETER_UNKNOWN"
    valid = client.post("/api/v1/config/validate", json={"updates": {"speed_kp": 0.02}}, headers=technician)
    assert valid.status_code == 200 and valid.json()["valid"] is True


def test_spatial_malformed_structures_and_bundles_return_422(client):
    technician = headers(login(client, "technician"))
    document, catalog = spatial_fixture()
    valid = client.post("/api/v1/spatial", json={"document": document, "catalog": catalog}, headers=technician)
    assert valid.status_code == 201, valid.text

    mutations = [
        ("frames_item", lambda d, c: d.update(frames=[1])),
        ("layers_item", lambda d, c: d.update(layers=[1])),
        ("placements_item", lambda d, c: d.update(placements=[1])),
        ("routes_item", lambda d, c: d.update(routes=[1])),
        ("annotations_item", lambda d, c: d.update(annotations=[1])),
        ("groups_item", lambda d, c: d.update(groups=[1])),
        ("bindings_list", lambda d, c: d.update(bindings=[1])),
        ("frames_dict", lambda d, c: d.update(frames={"a": 1})),
        ("catalog_symbol_item", lambda d, c: c.update(symbols={"fb": 1})),
        ("rotation_text", lambda d, c: d["frames"][0].update(rotation_deg="abc")),
        ("origin_text", lambda d, c: d["frames"][0].update(origin_mm={"x": "abc", "y": 0})),
    ]
    for label, mutate in mutations:
        doc = copy.deepcopy(document)
        cat = copy.deepcopy(catalog)
        doc["spatial_id"] = "sp-rob-invalid"
        mutate(doc, cat)
        response = client.post("/api/v1/spatial", json={"document": doc, "catalog": cat}, headers=technician)
        assert response.status_code == 422, (label, response.text)

    def bundle_b64(content: bytes | None) -> str:
        buffer = io.BytesIO()
        with zipfile.ZipFile(buffer, "w") as archive:
            if content is not None:
                archive.writestr("manifest.json", content)
        return base64.b64encode(buffer.getvalue()).decode("ascii")

    for content in (b"not json", b"[]", b'{"contract":"x"}'):
        response = client.post(
            "/api/v1/spatial/import",
            json={"bundle_base64": bundle_b64(content)},
            headers=technician,
        )
        assert response.status_code == 422, (content, response.text)


def test_reports_history_and_service_bounds_validation(client):
    admin = headers(login(client, "admin"))
    operator = headers(login(client, "operator"))

    scope_response = client.post(
        "/api/v1/reports/preview",
        json={
            "scope": {"installation_ids": 5, "authorization_ref": "x"},
            "period": {
                "start": "2026-01-01T00:00:00+00:00",
                "end": "2026-01-02T00:00:00+00:00",
                "timezone": "UTC",
            },
        },
        headers=operator,
    )
    assert scope_response.status_code == 422, scope_response.text

    base_report = {
        "schema_version": "controlcore.report/1",
        "report_id": "x",
        "revision": 1,
        "content_hash": "x",
        "generated_at": "x",
        "generator": {},
        "template": {"template_id": "operativo-turno", "version": "1"},
        "families": ["R-OPE-01"],
        "scope": {"installation_id": "i"},
        "period": {
            "start": "2026-01-01T00:00:00+00:00",
            "end": "2026-01-02T00:00:00+00:00",
            "timezone": "UTC",
        },
        "options": {},
        "summary": {},
        "sections": [{}],
        "data_quality": {},
        "provenance": {},
        "limitations": [],
    }
    for label, mutate in [
        ("sections_int", lambda d: d.update(sections=[1])),
        ("period_list", lambda d: d.update(period=[])),
        ("period_start_int", lambda d: d.update(period={"start": 1, "end": 2})),
        (
            "metric_not_dict",
            lambda d: d.update(
                sections=[{
                    "section_id": "s",
                    "family": "R-OPE-01",
                    "title": "t",
                    "status": "vacio",
                    "metrics": [1],
                    "quality": "valida",
                    "provenance": {},
                }]
            ),
        ),
    ]:
        document = copy.deepcopy(base_report)
        mutate(document)
        response = client.post("/api/v1/reports/archive", json={"document": document}, headers=admin)
        assert response.status_code == 422, (label, response.text)

    for label, url, code in [
        ("bad_start", "/api/v1/history/export.csv?start=bad", "HISTORY_INSTANT_INVALID"),
        ("inverted", "/api/v1/history/export.csv?start=2026-01-02T00:00:00%2B00:00&end=2026-01-01T00:00:00%2B00:00", "HISTORY_RANGE_INVALID"),
        ("bad_tz", "/api/v1/history/export.csv?timezone=Bad%2FZone", "HISTORY_TIMEZONE_INVALID"),
        ("bad_limit", "/api/v1/history/export.csv?limit=0", None),
        ("inverted_ns", "/api/v1/history/samples?start_ns=10&end_ns=5", "HISTORY_RANGE_INVALID"),
    ]:
        response = client.get(url, headers=operator)
        assert response.status_code == 422, (label, response.text)
        if code is not None:
            assert response.json()["error"]["code"] == code, (label, response.text)
    valid_export = client.get(
        "/api/v1/history/export.csv?start=2026-01-01T00:00:00%2B00:00&end=2026-01-02T00:00:00%2B00:00",
        headers=operator,
    )
    assert valid_export.status_code == 200, valid_export.text
    valid_samples = client.get(
        "/api/v1/history/samples?start=2026-01-01T00:00:00%2B00:00&end=2026-01-02T00:00:00%2B00:00",
        headers=operator,
    )
    assert valid_samples.status_code == 200, valid_samples.text


def test_service_numeric_guards_reject_non_finite_decimal_helpers():
    with pytest.raises(EngineeringError):
        sizing_sensitivity(sizing_fixtures.inputs(), relative_step="abc")


def test_report_archive_accepts_canonical_invalid_document_as_validation_error(client):
    # Un documento de informe con hash incorrecto debe responder 422, no 500.
    admin = headers(login(client, "admin"))
    document = {
        "schema_version": "controlcore.report/1",
        "report_id": "x",
        "revision": 1,
        "content_hash": "x",
        "generated_at": "x",
        "generator": {},
        "template": {"template_id": "operativo-turno", "version": "1"},
        "families": ["R-OPE-01"],
        "scope": {"installation_id": "i"},
        "period": {
            "start": "2026-01-01T00:00:00+00:00",
            "end": "2026-01-02T00:00:00+00:00",
            "timezone": "UTC",
        },
        "options": {},
        "summary": {},
        "sections": [],
        "data_quality": {},
        "provenance": {},
        "limitations": [],
    }
    response = client.post("/api/v1/reports/archive", json={"document": document}, headers=admin)
    assert response.status_code == 422, response.text


def test_rejected_updates_do_not_modify_persisted_state(client):
    auth = seed_project(client)
    created = client.post("/api/v1/engineering/applications", json=app_fixtures.payload(), headers=auth)
    assert created.status_code == 201, created.text
    record = created.json()
    before = client.get("/api/v1/engineering/applications/app-conveyor", headers=auth).json()
    invalid = copy.deepcopy(record["document"])
    invalid["parameters"]["mass_kg"]["value"] = "-5"
    rejected = client.put(
        "/api/v1/engineering/applications/app-conveyor",
        json={"document": invalid, "expected_revision": record["revision"]},
        headers=auth,
    )
    assert rejected.status_code == 422, rejected.text
    after = client.get("/api/v1/engineering/applications/app-conveyor", headers=auth).json()
    assert after["revision"] == before["revision"]
    assert after["document"]["parameters"]["mass_kg"]["value"] == "100"

    document, catalog = spatial_fixture()
    document["spatial_id"] = "sp-atomic"
    spatial = client.post("/api/v1/spatial", json={"document": document, "catalog": catalog}, headers=auth)
    assert spatial.status_code == 201, spatial.text
    saved_before = client.get("/api/v1/spatial/sp-atomic", headers=auth).json()
    tampered = copy.deepcopy(spatial.json()["document"])
    tampered["frames"][0]["rotation_deg"] = "abc"
    rejected_spatial = client.put(
        "/api/v1/spatial/sp-atomic",
        json={"document": tampered, "catalog": catalog, "expected_revision": 1},
        headers=auth,
    )
    assert rejected_spatial.status_code == 422, rejected_spatial.text
    saved_after = client.get("/api/v1/spatial/sp-atomic", headers=auth).json()
    assert saved_after["revision"] == saved_before["revision"] == 1
    assert saved_after["document"]["frames"][0]["rotation_deg"] == saved_before["document"]["frames"][0]["rotation_deg"]
