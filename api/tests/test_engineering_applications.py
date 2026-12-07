from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references


def val(value: str, unit: str, source: str = "test:declared") -> dict:
    return {"value": value, "unit": unit, "data_class": "declarado", "source_ref": source, "validity": "nominal"}


def payload(kind: str = "conveyor") -> dict:
    parameters = {
        "conveyor": {
            "mass_kg": val("100", "kg"), "belt_speed_m_s": val("1", "m/s"),
            "friction_coefficient": val("0.05", "1"), "incline_deg": val("0", "deg"),
            "pulley_radius_m": val("0.1", "m"), "gear_ratio": val("2", "1"),
            "gear_efficiency": val("0.9", "1"),
        },
        "pump": {
            "flow_m3_s": val("0.01", "m3/s"), "head_m": val("10", "m"),
            "density_kg_m3": val("1000", "kg/m3"), "efficiency": val("0.7", "1"),
            "static_head_m": val("4", "m"), "rated_speed_rad_s": val("100", "rad/s"),
        },
        "fan": {
            "flow_m3_s": val("1", "m3/s"), "pressure_pa": val("500", "Pa"),
            "density_kg_m3": val("1.2", "kg/m3"), "efficiency": val("0.6", "1"),
            "rated_speed_rad_s": val("100", "rad/s"),
        },
        "compressor": {
            "flow_m3_s": val("0.01", "m3/s"), "suction_pressure_pa": val("100000", "Pa"),
            "discharge_pressure_pa": val("300000", "Pa"), "efficiency": val("0.7", "1"),
            "rated_speed_rad_s": val("100", "rad/s"),
        },
        "hoist": {
            "mass_kg": val("50", "kg"), "gravity_m_s2": val("9.80665", "m/s2"),
            "radius_m": val("0.1", "m"), "counterweight_kg": val("10", "kg"),
            "brake_torque_nm": val("20", "N*m"), "speed_m_s": val("0.5", "m/s"),
        },
        "positioning": {
            "mass_kg": val("10", "kg"), "inertia_kg_m2": val("0.01", "kg*m2"),
            "stroke_m": val("0.5", "m"), "acceleration_m_s2": val("2", "m/s2"),
            "drive_radius_m": val("0.05", "m"),
            "deceleration_m_s2": val("2", "m/s2"), "dwell_s": val("0.2", "s"),
            "precision_m": val("0.0001", "m"), "friction_nm": val("0.2", "N*m"),
        },
        "winding": {
            "tension_n": val("10", "N"), "radius_min_m": val("0.05", "m"),
            "radius_max_m": val("0.2", "m"), "width_m": val("0.3", "m"),
            "line_speed_m_s": val("2", "m/s"), "inertia_kg_m2": val("0.005", "kg*m2"),
            "taper": val("0.1", "1"),
        },
        "multi_axis": {
            "sync_tolerance_rad": val("0.001", "rad"), "coupling_stiffness_nm_rad": val("100", "N*m/rad"),
            "max_speed_rad_s": val("10", "rad/s"),
        },
    }[kind]
    application = {
        "application_id": f"app-{kind}", "kind": kind, "project_id": "prj-line-1",
        "installation_id": "inst-01", "asset_id": "asset-0000", "axis_id": "axis-0000",
        "status": "borrador",
    }
    if kind == "compressor":
        application["compressor_type"] = "reciprocating"
    if kind == "multi_axis":
        application["axes"] = [
            {"axis_id": "axis-x", "inertia_kg_m2": val("0.01", "kg*m2"), "max_speed_rad_s": val("10", "rad/s"), "max_torque_nm": val("1", "N*m")},
            {"axis_id": "axis-y", "inertia_kg_m2": val("0.01", "kg*m2"), "max_speed_rad_s": val("10", "rad/s"), "max_torque_nm": val("1", "N*m")},
        ]
    return {
        "application": application,
        "parameters": parameters,
        "operating_envelope": {
            "max_speed_rad_s": val("200", "rad/s"),
            "max_torque_nm": val({"pump": "20", "compressor": "50", "hoist": "50"}.get(kind, "10"), "N*m"),
            "max_power_w": val({"pump": "3000", "fan": "1000", "compressor": "10000"}.get(kind, "2000"), "W"),
            "max_acceleration_rad_s2": val("100", "rad/s2"),
            "temperature_range_c": {"min": val("0", "C"), "max": val("40", "C")},
            "duty_cycle": "S1", "interlocks": [],
        },
        "simulation_binding": {
            "model_ref": {"kind": "b7_model", "id": "bldc-48v", "revision": "1"},
            "family": "dc", "variant": "pmdc",
            "scenario_ref": {"kind": "scenario", "id": "scn-001", "revision": "2"},
            "seed": 12345, "clock_domain": "simulated", "time_scale": "1", "data_mode": "simulado",
        },
        "constraints": {"interlocks": []},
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


def test_application_contract_and_catalog(client):
    technician = seed_project(client)
    preview = client.post("/api/v1/engineering/applications/preview", json=payload(), headers=headers(technician))
    assert preview.status_code == 200, preview.text
    document = preview.json()["document"]
    assert document["application"]["model_version"] == "controlcore.application.conveyor/1"
    assert document["load_model"]["law"] == "constant_plus_gravity"
    assert document["load_model"]["speed_range_rad_s"]["max"] == "200"
    assert document["load_model"]["operating_point"]["load_torque_nm"]["data_class"] == "calculado"
    created = client.post("/api/v1/engineering/applications", json=payload(), headers=headers(technician))
    assert created.status_code == 201, created.text
    assert created.json()["record_id"] == "app-conveyor"


def test_application_rejects_unknown_kind_missing_parameter_and_seed(client):
    technician = seed_project(client)
    unknown = payload()
    unknown["application"]["kind"] = "turbine"
    response = client.post("/api/v1/engineering/applications/preview", json=unknown, headers=headers(technician))
    assert response.status_code == 422
    assert response.json()["error"]["code"] == "APPLICATION_KIND_UNSUPPORTED"

    missing = payload()
    del missing["parameters"]["mass_kg"]
    response = client.post("/api/v1/engineering/applications/preview", json=missing, headers=headers(technician))
    assert response.status_code == 422
    assert response.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"

    no_seed = payload()
    del no_seed["simulation_binding"]["seed"]
    response = client.post("/api/v1/engineering/applications/preview", json=no_seed, headers=headers(technician))
    assert response.status_code == 422
    assert response.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"


def test_conveyor_pump_and_fan_laws_and_affinity(client):
    import time
    technician = seed_project(client)
    start = time.perf_counter()
    conveyor = client.post("/api/v1/engineering/applications", json=payload("conveyor"), headers=headers(technician))
    validation_ms = (time.perf_counter() - start) * 1000
    assert conveyor.status_code == 201, conveyor.text
    assert validation_ms < 100
    point = conveyor.json()["document"]["load_model"]["operating_point"]
    assert abs(float(point["load_torque_nm"]["value"]) - 2.724069) < 1e-4
    assert abs(float(point["load_power_w"]["value"]) - 54.481389) < 1e-3

    pump = client.post("/api/v1/engineering/applications", json=payload("pump"), headers=headers(technician))
    assert pump.status_code == 201, pump.text
    base = client.post("/api/v1/engineering/applications/app-pump/evaluate", json={"speed_rad_s": "100"}, headers=headers(technician))
    half = client.post("/api/v1/engineering/applications/app-pump/evaluate", json={"speed_rad_s": "50"}, headers=headers(technician))
    assert base.status_code == 200 and half.status_code == 200
    assert abs(float(base.json()["load_power_w"]["value"]) - 1400.95) < 0.1
    assert abs(float(half.json()["load_power_w"]["value"]) - 175.11875) < 0.1
    assert abs(float(half.json()["load_torque_nm"]["value"]) - 3.502375) < 0.001

    fan = client.post("/api/v1/engineering/applications", json=payload("fan"), headers=headers(technician))
    assert fan.status_code == 201, fan.text
    assert fan.json()["document"]["load_model"]["law"] == "affinity_law"
    assert fan.json()["document"]["load_model"]["operating_point"]["validity"]["domain"] == "nominal"


def test_application_simulation_budget_and_determinism(client):
    import time
    technician = seed_project(client)
    created = client.post("/api/v1/engineering/applications", json=payload("conveyor"), headers=headers(technician))
    assert created.status_code == 201
    start = time.perf_counter()
    first = client.post(
        "/api/v1/engineering/applications/app-conveyor/simulate",
        json={"steps": 10000, "dt_s": "0.0001", "motor_torque_nm": "3"}, headers=headers(technician),
    )
    elapsed = time.perf_counter() - start
    assert first.status_code == 200, first.text
    assert elapsed < 1.0
    assert elapsed / 10000 < 0.0001
    second = client.post(
        "/api/v1/engineering/applications/app-conveyor/simulate",
        json={"steps": 10000, "dt_s": "0.0001", "motor_torque_nm": "3"}, headers=headers(technician),
    )
    assert first.json()["trace_sha256"] == second.json()["trace_sha256"]


def test_compressor_hoist_and_positioning_models(client):
    technician = seed_project(client)
    compressor = client.post("/api/v1/engineering/applications", json=payload("compressor"), headers=headers(technician))
    assert compressor.status_code == 201, compressor.text
    point = compressor.json()["document"]["load_model"]["operating_point"]
    assert abs(float(point["load_power_w"]["value"]) - 2857.142857) < 0.01
    assert abs(float(point["load_torque_nm"]["value"]) - 28.571429) < 1e-5
    assert compressor.json()["document"]["load_model"]["law"] == "declared_pressure_flow"

    hoist = client.post("/api/v1/engineering/applications", json=payload("hoist"), headers=headers(technician))
    assert hoist.status_code == 201, hoist.text
    point = hoist.json()["document"]["load_model"]["operating_point"]
    assert abs(float(point["load_torque_nm"]["value"]) - 39.2266) < 1e-4
    assert abs(float(point["load_power_w"]["value"]) - 196.133) < 1e-3

    positioning = client.post("/api/v1/engineering/applications", json=payload("positioning"), headers=headers(technician))
    assert positioning.status_code == 201, positioning.text
    evaluated = client.post("/api/v1/engineering/applications/app-positioning/evaluate", json={"speed_rad_s": "5"}, headers=headers(technician))
    assert evaluated.status_code == 200
    # F01: alpha = a / r = 2 / 0.05 = 40 rad/s^2; T = J*alpha + friction.
    assert abs(float(evaluated.json()["load_torque_nm"]["value"]) - 0.6) < 1e-9
    assert abs(float(evaluated.json()["load_power_w"]["value"]) - 3.0) < 1e-9

    invalid = payload("compressor")
    invalid["parameters"]["discharge_pressure_pa"]["value"] = "50000"
    rejected = client.post("/api/v1/engineering/applications/preview", json=invalid, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"


def test_winding_multi_axis_and_simulation_integration(client):
    technician = seed_project(client)
    winding = client.post("/api/v1/engineering/applications", json=payload("winding"), headers=headers(technician))
    assert winding.status_code == 201, winding.text
    assert winding.json()["document"]["load_model"]["law"] == "variable_radius_tension"
    slow = client.post("/api/v1/engineering/applications/app-winding/evaluate", json={"speed_rad_s": "20"}, headers=headers(technician))
    fast = client.post("/api/v1/engineering/applications/app-winding/evaluate", json={"speed_rad_s": "100"}, headers=headers(technician))
    assert slow.status_code == fast.status_code == 200
    assert abs(float(slow.json()["load_torque_nm"]["value"]) - 1.0) < 1e-9
    assert abs(float(fast.json()["load_torque_nm"]["value"]) - 0.5) < 1e-9

    multi = client.post("/api/v1/engineering/applications", json=payload("multi_axis"), headers=headers(technician))
    assert multi.status_code == 201, multi.text
    point = multi.json()["document"]["load_model"]["operating_point"]
    assert abs(float(point["load_torque_nm"]["value"]) - 2.0) < 1e-9
    assert multi.json()["document"]["application"]["axes"][0]["axis_id"] == "axis-x"

    simulation = client.post(
        "/api/v1/engineering/applications/app-winding/simulate",
        json={"steps": 2000, "dt_s": "0.0001", "motor_torque_nm": "1.2"}, headers=headers(technician),
    )
    assert simulation.status_code == 200, simulation.text
    assert simulation.json()["data_class"] == "simulado"
    assert simulation.json()["trace_sha256"]

    invalid = payload("multi_axis")
    invalid["application"]["axes"] = invalid["application"]["axes"][:1]
    rejected = client.post("/api/v1/engineering/applications/preview", json=invalid, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"


def test_all_eight_application_kinds_are_parameterised(client):
    technician = seed_project(client)
    laws = {
        "conveyor": "constant_plus_gravity", "pump": "affinity_law", "fan": "affinity_law",
        "compressor": "declared_pressure_flow", "hoist": "gravity",
        "positioning": "motion_profile", "winding": "variable_radius_tension",
        "multi_axis": "coordinated_axes",
    }
    for kind, law in laws.items():
        payload_kind = payload(kind)
        payload_kind["application"]["application_id"] = f"app-test-{kind}"
        response = client.post("/api/v1/engineering/applications/preview", json=payload_kind, headers=headers(technician))
        assert response.status_code == 200, (kind, response.text)
        assert response.json()["document"]["load_model"]["law"] == law
        assert response.json()["document"]["load_model"]["operating_point"]["validity"]["domain"] in {"nominal", "condicional", "fuera_de_dominio"}


def test_application_runs_on_core_b7_b9_model(client):
    technician = seed_project(client)
    light = payload("conveyor")
    light["application"]["application_id"] = "app-core"
    light["parameters"]["mass_kg"]["value"] = "1"
    light["parameters"]["friction_coefficient"]["value"] = "0.02"
    created = client.post("/api/v1/engineering/applications", json=light, headers=headers(technician))
    assert created.status_code == 201, created.text
    result = client.post(
        "/api/v1/engineering/applications/app-core/simulate-core",
        json={"steps": 1000, "dt_s": "0.001"}, headers=headers(technician),
    )
    assert result.status_code == 200, result.text
    body = result.json()
    assert body["model"] == "core_family"
    assert body["family"] == "dc"
    assert body["trace_sha256"]
    assert body["state"] in {"RUNNING", "FAULT", "READY", "ENABLED"}
    assert float(body["final_speed_rpm"]) >= 0


def test_multiaxis_application_uses_core_coordinated_group(client):
    technician = seed_project(client)
    multi = payload("multi_axis")
    multi["application"]["application_id"] = "app-multi-core"
    multi["parameters"]["sync_tolerance_rad"]["value"] = "1.0"
    created = client.post("/api/v1/engineering/applications", json=multi, headers=headers(technician))
    assert created.status_code == 201, created.text
    run = client.post(
        "/api/v1/engineering/applications/app-multi-core/simulate-multiaxis",
        json={"master_rpm": "100", "duration_ms": 300}, headers=headers(technician),
    )
    assert run.status_code == 200, run.text
    body = run.json()
    assert body["axis_count"] == 2
    assert body["model"] == "core_family"
    assert len(body["axes"]) == 2
    assert body["trace_sha256"]
    faulted = client.post(
        "/api/v1/engineering/applications/app-multi-core/simulate-multiaxis",
        json={"master_rpm": "100", "duration_ms": 300, "fault_axis": 0, "fault": "bus_undervoltage"},
        headers=headers(technician),
    )
    assert faulted.status_code == 200, faulted.text
    assert faulted.json()["faulted"] is True


def test_all_eight_applications_execute_on_core_model(client):
    technician = seed_project(client)
    for kind in ("conveyor", "pump", "fan", "compressor", "hoist", "positioning", "winding", "multi_axis"):
        item = payload(kind)
        item["application"]["application_id"] = f"app-core-{kind}"
        if kind == "multi_axis":
            item["parameters"]["sync_tolerance_rad"]["value"] = "1.0"
        created = client.post("/api/v1/engineering/applications", json=item, headers=headers(technician))
        assert created.status_code == 201, (kind, created.text)
        if kind == "multi_axis":
            result = client.post(f"/api/v1/engineering/applications/app-core-{kind}/simulate-multiaxis", json={"master_rpm": "50", "duration_ms": 50}, headers=headers(technician))
        else:
            result = client.post(f"/api/v1/engineering/applications/app-core-{kind}/simulate-core", json={"steps": 50, "dt_s": "0.001"}, headers=headers(technician))
        assert result.status_code == 200, (kind, result.text)
        assert result.json()["model"] == "core_family"
        assert result.json()["data_class"] == "simulado"


def test_positioning_requires_explicit_kinematic_link(client):
    technician = seed_project(client)
    radius = payload("positioning")
    radius["application"]["application_id"] = "app-pos-radius"
    created = client.post("/api/v1/engineering/applications", json=radius, headers=headers(technician))
    assert created.status_code == 201, created.text
    torque_radius = created.json()["document"]["load_model"]["operating_point"]["load_torque_nm"]["value"]

    angular = payload("positioning")
    angular["application"]["application_id"] = "app-pos-angular"
    angular["parameters"].pop("drive_radius_m")
    angular["parameters"]["angular_acceleration_rad_s2"] = val("40", "rad/s2")
    direct = client.post("/api/v1/engineering/applications", json=angular, headers=headers(technician))
    assert direct.status_code == 201, direct.text
    torque_angular = direct.json()["document"]["load_model"]["operating_point"]["load_torque_nm"]["value"]
    assert torque_radius == torque_angular == "0.6"

    legacy = payload("positioning")
    legacy["application"]["application_id"] = "app-pos-legacy"
    legacy["parameters"].pop("drive_radius_m")
    rejected = client.post("/api/v1/engineering/applications/preview", json=legacy, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"


def test_multiaxis_coupling_effort_and_trace_clock(client):
    technician = seed_project(client)
    item = payload("multi_axis")
    item["application"]["application_id"] = "app-multi-check"
    item["parameters"]["sync_tolerance_rad"]["value"] = "3"
    item["parameters"]["coupling_stiffness_nm_rad"]["value"] = "0.02"
    item["application"]["axes"][1]["ratio"] = val("2", "1")
    item["application"]["kinematic_relations"] = [{
        "relation_id": "rel-x-y", "kind": "flexible_coupling",
        "master_axis": "axis-x", "follower_axis": "axis-y",
        "ratio": val("2", "1"), "offset_rad": val("0", "rad"),
        "stiffness_nm_rad": val("0.02", "N*m/rad"),
        "damping_nms_rad": val("0.02", "N*m*s/rad"),
    }]
    created = client.post("/api/v1/engineering/applications", json=item, headers=headers(technician))
    assert created.status_code == 201, created.text
    run = client.post(
        "/api/v1/engineering/applications/app-multi-check/simulate-multiaxis",
        json={"master_rpm": "100", "duration_ms": 300, "coupling": True},
        headers=headers(technician),
    )
    assert run.status_code == 200, run.text
    trace = run.json()["trace"]
    assert [row["t_ms"] for row in trace] == list(range(300))
    stiffness, damping, ratio = 0.02, 0.02, 2.0
    rpm_to_rad_s = 2.0 * 3.141592653589793 / 60.0
    for row in trace:
        positions = row["axis_positions"]
        speeds = [value * rpm_to_rad_s for value in row["axis_speeds"]]
        loads = row["coupling_torques_nm"]
        error = positions[1] - ratio * positions[0]
        rate = speeds[1] - ratio * speeds[0]
        effort = stiffness * error + damping * rate
        # Load convention: master -rT, follower +T. Mechanical power from the
        # external loads must equal T * e_dot with the physical pair.
        assert abs(loads[1] - effort) < 1e-4
        assert abs(loads[0] + ratio * effort) < 1e-4
        power = loads[0] * speeds[0] + loads[1] * speeds[1]
        assert abs(power - effort * rate) < 1e-3


def test_compressor_speed_coherence_and_domain(client):
    technician = seed_project(client)
    for compressor_type in ("reciprocating", "screw", "scroll", "centrifugal"):
        item = payload("compressor")
        item["application"]["application_id"] = f"app-comp-{compressor_type}"
        item["application"]["compressor_type"] = compressor_type
        created = client.post("/api/v1/engineering/applications", json=item, headers=headers(technician))
        assert created.status_code == 201, created.text
        rated = client.post(f"/api/v1/engineering/applications/app-comp-{compressor_type}/evaluate", json={"speed_rad_s": "100"}, headers=headers(technician))
        half = client.post(f"/api/v1/engineering/applications/app-comp-{compressor_type}/evaluate", json={"speed_rad_s": "50"}, headers=headers(technician))
        stall = client.post(f"/api/v1/engineering/applications/app-comp-{compressor_type}/evaluate", json={"speed_rad_s": "0"}, headers=headers(technician))
        above = client.post(f"/api/v1/engineering/applications/app-comp-{compressor_type}/evaluate", json={"speed_rad_s": "150"}, headers=headers(technician))
        assert rated.status_code == half.status_code == stall.status_code == above.status_code == 200
        rated_body, half_body = rated.json(), half.json()
        assert abs(float(rated_body["load_power_w"]["value"]) - 2857.142857) < 1e-4
        if compressor_type == "centrifugal":
            assert abs(float(half_body["load_power_w"]["value"]) - 2857.142857 / 8.0) < 1e-4
            assert abs(float(half_body["load_torque_nm"]["value"]) - 28.571429 / 4.0) < 1e-4
            assert float(stall.json()["load_torque_nm"]["value"]) == 0.0
        else:
            assert abs(float(half_body["load_power_w"]["value"]) - 2857.142857 / 2.0) < 1e-4
            assert abs(float(half_body["load_torque_nm"]["value"]) - 28.571429) < 1e-4
            assert abs(float(stall.json()["load_torque_nm"]["value"]) - 28.571429) < 1e-4
        assert float(stall.json()["load_power_w"]["value"]) == 0.0
        assert rated_body["assumptions"]
        assert above.json()["validity"]["domain"] == "fuera_de_dominio"
        assert any("nominal" in warning for warning in above.json()["validity"]["warnings"])


def test_simulation_requires_physical_inertia_and_marks_envelope(client):
    technician = seed_project(client)
    pump = payload("pump")
    pump["application"]["application_id"] = "app-pump-no-inertia"
    created = client.post("/api/v1/engineering/applications", json=pump, headers=headers(technician))
    assert created.status_code == 201, created.text
    rejected = client.post(
        "/api/v1/engineering/applications/app-pump-no-inertia/simulate",
        json={"steps": 10, "dt_s": "0.0001", "motor_torque_nm": "1"},
        headers=headers(technician),
    )
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"

    conveyor = payload("conveyor")
    conveyor["application"]["application_id"] = "app-conveyor-envelope"
    client.post("/api/v1/engineering/applications", json=conveyor, headers=headers(technician))
    over = client.post(
        "/api/v1/engineering/applications/app-conveyor-envelope/simulate",
        json={"steps": 1000, "dt_s": "0.0001", "motor_torque_nm": "10000"},
        headers=headers(technician),
    )
    assert over.status_code == 200, over.text
    body = over.json()
    assert body["validity"] == "fuera_de_dominio"
    assert body["warnings"]
    assert body["stability"]["valid"] in {True, False}


def test_simulation_energy_definitions_and_time_refinement(client):
    technician = seed_project(client)
    hoist = payload("hoist")
    hoist["application"]["application_id"] = "app-hoist-negative-power"
    hoist["parameters"]["mass_kg"]["value"] = "5"
    hoist["parameters"]["counterweight_kg"]["value"] = "20"
    created = client.post("/api/v1/engineering/applications", json=hoist, headers=headers(technician))
    assert created.status_code == 201, created.text
    response = client.post(
        "/api/v1/engineering/applications/app-hoist-negative-power/simulate",
        json={"speed_rad_s": "10", "steps": 1000, "dt_s": "0.0001", "motor_torque_nm": "0"},
        headers=headers(technician),
    )
    assert response.status_code == 200, response.text
    body = response.json()
    assert float(body["net_energy_j"]) < 0
    assert float(body["activity_energy_j"]) >= abs(float(body["net_energy_j"]))
    assert body["integrated_energy_j"] == body["activity_energy_j"]

    winding = payload("winding")
    winding["application"]["application_id"] = "app-winding-refine"
    client.post("/api/v1/engineering/applications", json=winding, headers=headers(technician))
    coarse = client.post(
        "/api/v1/engineering/applications/app-winding-refine/simulate",
        json={"steps": 2000, "dt_s": "0.0001", "motor_torque_nm": "1.2"},
        headers=headers(technician),
    )
    fine = client.post(
        "/api/v1/engineering/applications/app-winding-refine/simulate",
        json={"steps": 4000, "dt_s": "0.00005", "motor_torque_nm": "1.2"},
        headers=headers(technician),
    )
    assert coarse.status_code == fine.status_code == 200
    coarse_speed = float(coarse.json()["final_speed_rad_s"])
    fine_speed = float(fine.json()["final_speed_rad_s"])
    assert abs(coarse_speed - fine_speed) <= max(1e-3, abs(fine_speed) * 1e-3)


def test_core_simulation_rejects_sub_millisecond_step(client):
    technician = seed_project(client)
    light = payload("conveyor")
    light["application"]["application_id"] = "app-core-dt"
    created = client.post("/api/v1/engineering/applications", json=light, headers=headers(technician))
    assert created.status_code == 201, created.text
    rejected = client.post(
        "/api/v1/engineering/applications/app-core-dt/simulate-core",
        json={"steps": 10, "dt_s": "0.0005"},
        headers=headers(technician),
    )
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"
