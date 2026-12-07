from __future__ import annotations

import math

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references


def val(value, unit, source="test:declared", data_class="declarado"):
    return {"value": str(value), "unit": unit, "data_class": data_class, "source_ref": source, "validity": "nominal"}


def synthetic_samples(gain=2.0, tau=0.5, dt=0.01, count=1000):
    y = 0.0
    samples = []
    for index in range(count):
        u = 0.0 if index < 50 else 1.0
        samples.append({"input": f"{u:.6f}", "output": f"{y:.9f}"})
        y += dt / tau * (gain * u - y)
    return samples


def plant(gain=2.0, tau=0.5):
    return {
        "model_ref": {"kind": "identified", "id": "model-001", "revision": "1"},
        "structure": "first_order", "order": 1,
        "parameters": {"gain": val(gain, "1", "samples"), "tau_s": val(tau, "s", "samples")},
        "source": "identificado",
        "validity": {"domain": "nominal", "input_min": "0", "input_max": "1"},
    }


def experiment():
    return {
        "excitation": "step",
        "amplitude": val(1.0, "1"),
        "duration_s": "5", "sample_period_s": "0.01", "seed": 12345,
        "safety_limits": {"max_speed_rad_s": val(100, "rad/s"), "max_current_a": val(10, "A"), "max_temperature_c": val(80, "C")},
    }


def algorithm():
    return {
        "name": "optimization", "version": "1", "objective": "tracking",
        "constraints": {"kp_max": "1", "ki_max": "10", "actuator_max": "10", "overshoot_max_pct": "20", "settling_max_s": "5"},
        "convergence": {"tolerance": "0.001", "max_iterations": 100},
    }


def study(mode="virtual_bench"):
    return {
        "tuning_id": "tun-001", "project_id": "prj-line-1", "installation_id": "inst-01",
        "asset_id": "asset-0000", "axis_id": "axis-0000", "mode": mode,
        "controller": "pi_speed", "objective": "tracking", "method_version": "controlcore.tuning.method/1",
        "status": "borrador", "configuration_id": "cfg-001",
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


def test_identification_recovers_first_order_model(client):
    technician = seed_project(client)
    response = client.post(
        "/api/v1/engineering/tuning/identify",
        json={"samples": synthetic_samples(), "sample_period_s": "0.01", "seed": 12345},
        headers=headers(technician),
    )
    assert response.status_code == 200, response.text
    model = response.json()
    assert model["structure"] == "first_order"
    assert abs(float(model["parameters"]["gain"]["value"]) - 2.0) < 0.05
    assert abs(float(model["parameters"]["tau_s"]["value"]) - 0.5) < 0.05
    assert model["data_class"] == "estimado"
    assert model["seed"] == 12345
    assert model["validity"]["train_samples"] + model["validity"]["test_samples"] == 1000
    assert float(model["validity"]["test_rmse"]) < 0.05
    assert model["validity"]["domain"] == "nominal"


def test_tuning_rejects_production_mode_and_missing_safety_limits(client):
    technician = seed_project(client)
    payload = {"study": study("production"), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}
    rejected = client.post("/api/v1/engineering/tuning/preview", json=payload, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "TUNING_UNSAFE_MODE"

    unsafe = experiment()
    del unsafe["safety_limits"]
    payload = {"study": study(), "plant_model": plant(), "experiment": unsafe, "algorithm": algorithm()}
    rejected = client.post("/api/v1/engineering/tuning/preview", json=payload, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "TUNING_UNSAFE_MODE"


def test_tuning_is_deterministic_and_respects_constraints(client):
    import time
    from engineering_contract import canonical_json
    technician = seed_project(client)
    payload = {"study": study(), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}
    start = time.perf_counter()
    created = client.post("/api/v1/engineering/tuning", json=payload, headers=headers(technician))
    elapsed = time.perf_counter() - start
    assert created.status_code == 201, created.text
    assert elapsed < 5.0
    document = created.json()["document"]
    results = document["results"]
    assert float(results["gains"]["kp"]["value"]) > 0
    assert float(results["gains"]["ki"]["value"]) > 0
    assert results["convergence"]["converged"] is True
    assert results["convergence"]["iterations"] <= 100
    assert float(results["transient"]["overshoot_pct"]["value"]) <= 20
    assert float(results["margins"]["phase_margin_deg"]["value"]) >= 30
    preview = client.post("/api/v1/engineering/tuning/preview", json=payload, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    assert canonical_json(preview.json()["document"]["results"]) == canonical_json(results)
    duplicate = client.post("/api/v1/engineering/tuning", json=payload, headers=headers(technician))
    assert duplicate.status_code == 409


def test_stability_margins_transient_and_disturbance(client):
    technician = seed_project(client)
    payload = {"study": study(), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}
    created = client.post("/api/v1/engineering/tuning", json=payload, headers=headers(technician))
    assert created.status_code == 201, created.text
    results = created.json()["document"]["results"]
    phase = float(results["margins"]["phase_margin_deg"]["value"])
    assert 30 <= phase < 180
    assert results["margins"]["gain_margin_db"] is None or float(results["margins"]["gain_margin_db"]["value"]) > 0
    assert 0 <= float(results["transient"]["overshoot_pct"]["value"]) <= 20
    assert float(results["transient"]["settling_s"]["value"]) <= 5
    assert float(results["transient"]["rise_s"]["value"]) > 0
    assert float(results["disturbance"]["peak_deviation"]["value"]) >= 0
    assert float(results["disturbance"]["recovery_s"]["value"]) >= 0
    assert results["margins"]["note"]


def test_tuning_rejects_unreachable_transient_constraints(client):
    technician = seed_project(client)
    tight = algorithm()
    tight["constraints"]["settling_max_s"] = "0.001"
    tight["constraints"]["overshoot_max_pct"] = "0.001"
    payload = {"study": study(), "plant_model": plant(), "experiment": experiment(), "algorithm": tight}
    rejected = client.post("/api/v1/engineering/tuning/preview", json=payload, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "TUNING_UNSTABLE"


def test_compare_apply_and_rollback_through_b17(client, app):
    technician = seed_project(client)
    admin = login(client, "admin")
    payload = {"study": study(), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}
    created = client.post("/api/v1/engineering/tuning", json=payload, headers=headers(technician))
    assert created.status_code == 201, created.text
    second_study = study()
    second_study["tuning_id"] = "tun-002"
    second = client.post("/api/v1/engineering/tuning", json={"study": second_study, "plant_model": plant(3.0, 0.7), "experiment": experiment(), "algorithm": algorithm()}, headers=headers(technician))
    assert second.status_code == 201, second.text
    comparison = client.post("/api/v1/engineering/tuning/compare", json={"left": "tun-001", "right": "tun-002"}, headers=headers(technician))
    assert comparison.status_code == 200
    assert comparison.json()["same_conditions"] is False

    client.post("/api/v1/engineering/tuning/tun-001/status", json={"status": "en_revision"}, headers=headers(technician))
    approved = client.post("/api/v1/engineering/tuning/tun-001/status", json={"status": "aprobado"}, headers=headers(admin))
    assert approved.status_code == 200, approved.text
    denied = client.post("/api/v1/engineering/tuning/tun-001/apply", json={"authorization_id": "auth-001"}, headers=headers(technician))
    assert denied.status_code == 403
    engineering = app.state.service.engineering
    engineering.runtime.parameters = lambda: {"parameters": [
        {"key": "speed_kp", "value": "0.015"}, {"key": "speed_ki", "value": "0.0785"},
    ]}
    engineering.runtime.change_configuration = lambda updates, identity, role, reason, authorization, operational: {
        "accepted": True, "version": 7, "hash": "sha256:" + "a" * 64,
    }
    applied = client.post("/api/v1/engineering/tuning/tun-001/apply", json={"authorization_id": "auth-001"}, headers=headers(admin))
    assert applied.status_code == 200, applied.text
    assert applied.json()["accepted"] is True
    assert set(applied.json()["applied"]) == {"speed_kp", "speed_ki"}
    previous = applied.json()["previous"]
    assert previous
    rolled = client.post(
        "/api/v1/engineering/tuning/tun-001/rollback",
        json={"previous": previous, "authorization_id": "auth-002"}, headers=headers(admin),
    )
    assert rolled.status_code == 200, rolled.text
    assert rolled.json()["rolled_back"] is True


def test_tuning_rejects_experiment_outside_application_envelope(client):
    technician = seed_project(client)
    from test_engineering_applications import payload as application_payload
    created_app = client.post("/api/v1/engineering/applications", json=application_payload("conveyor"), headers=headers(technician))
    assert created_app.status_code == 201, created_app.text
    linked = study()
    linked["application_id"] = "app-conveyor"
    payload = {"study": linked, "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}
    accepted = client.post("/api/v1/engineering/tuning/preview", json=payload, headers=headers(technician))
    assert accepted.status_code == 200, accepted.text
    unsafe = experiment()
    unsafe["safety_limits"]["max_speed_rad_s"]["value"] = "500"
    payload = {"study": linked, "plant_model": plant(), "experiment": unsafe, "algorithm": algorithm()}
    rejected = client.post("/api/v1/engineering/tuning/preview", json=payload, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "TUNING_UNSAFE_MODE"
