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
            "max_speed_rad_s": val("200", "rad/s"), "max_torque_nm": val("10", "N*m"),
            "max_power_w": val("2000", "W"), "max_acceleration_rad_s2": val("100", "rad/s2"),
            "temperature_range_c": {"min": val("0", "C"), "max": val("40", "C")},
            "duty_cycle": "S1", "interlocks": [],
        },
        "simulation_binding": {
            "model_ref": {"kind": "b7_model", "id": "bldc-48v", "revision": "1"},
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
