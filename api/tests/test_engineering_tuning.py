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


def synthetic_samples(gain=2.0, tau=0.5, dt=0.01, count=1000, step_at=50):
    y = 0.0
    samples = []
    for index in range(count):
        u = 0.0 if index < step_at else 1.0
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


def zoh_samples(gain=2.0, tau=0.5, dt=0.01, count=400, noise=0.0, step_at=50, initial=0.0, target=1.0):
    a = math.exp(-dt / tau)
    b = gain * (1.0 - a)
    y = 0.0
    samples = []
    for index in range(count):
        u = initial if index < step_at else target
        shown = y + noise * math.sin(0.7 * index)
        samples.append({"input": f"{u:.9f}", "output": f"{shown:.12f}"})
        y = a * y + b * u
    return samples


def test_arx_alignment_and_covariance_uncertainty(client):
    technician = seed_project(client)
    response = client.post(
        "/api/v1/engineering/tuning/identify",
        json={"samples": zoh_samples(step_at=50, initial=1.0, target=0.0), "sample_period_s": "0.01", "seed": 7},
        headers=headers(technician),
    )
    assert response.status_code == 200, response.text
    model = response.json()
    assert abs(float(model["parameters"]["gain"]["value"]) - 2.0) < 1e-6
    assert abs(float(model["parameters"]["tau_s"]["value"]) - 0.5) < 1e-6
    # The one-step prediction is aligned with u[k-1]; exact ZOH data leaves
    # essentially zero residual. The previous shifted prediction was not.
    assert float(model["validity"]["rmse"]) < 1e-6
    assert model["parameters"]["gain"]["uncertainty"]["status"] == "covarianza"
    assert model["parameters"]["gain"]["uncertainty"]["unit"] == "1"
    assert model["parameters"]["tau_s"]["uncertainty"]["unit"] == "s"

    noisy = client.post(
        "/api/v1/engineering/tuning/identify",
        json={"samples": zoh_samples(noise=1e-3), "sample_period_s": "0.01", "seed": 8},
        headers=headers(technician),
    )
    assert noisy.status_code == 200, noisy.text
    uncertainty = noisy.json()["parameters"]["gain"]["uncertainty"]
    assert float(uncertainty["value"]) > 0
    assert uncertainty["coverage"] == "1 sigma"


def test_discrete_poles_margins_and_delay():
    from decimal import Decimal
    from tuning_engine import margins
    stable = margins(Decimal("0.5"), Decimal("1"), Decimal(0), Decimal(2), Decimal("0.5"), dt=Decimal("0.01"))
    assert stable["domain"] == "discrete_z"
    assert stable["stable"] is True
    assert stable["spectral_radius"] < 1.0
    assert len(stable["poles"]) == 2
    assert stable["phase_margin_deg"] > 0

    unstable = margins(Decimal("100"), Decimal("500"), Decimal(0), Decimal(2), Decimal("0.5"), dt=Decimal("0.01"))
    assert unstable["stable"] is False
    assert unstable["spectral_radius"] > 1.0

    delayed = margins(Decimal("0.5"), Decimal("1"), Decimal(0), Decimal(2), Decimal("0.5"),
                      dt=Decimal("0.01"), delay_samples=5)
    assert len(delayed["poles"]) == 7
    assert delayed["phase_margin_deg"] < stable["phase_margin_deg"]
    assert delayed["gain_margin_db"] < stable["gain_margin_db"]
    assert delayed["phase_crossings"] and delayed["gain_crossings"]


def test_runtime_anti_windup_and_zoh_sampling():
    from decimal import Decimal
    from tuning_engine import _simulate
    kp, ki, gain, tau, dt, duration, setpoint, limit, tracking = 0.1, 10.0, 1.0, 0.5, 0.01, 10.0, 1.0, 1.1, 0.01
    result = _simulate(
        Decimal(str(kp)), Decimal(str(ki)), Decimal(0), Decimal(str(gain)), Decimal(str(tau)),
        dt=Decimal(str(dt)), duration=Decimal(str(duration)), setpoint=Decimal(str(setpoint)),
        actuator_max=Decimal(str(limit)), tracking_time_s=Decimal(str(tracking)),
    )
    # Independent reference with the same ZOH plant but no anti-windup.
    a = math.exp(-dt / tau)
    b = gain * (1.0 - a)
    y = 0.0
    integral = 0.0
    peak = 0.0
    for _ in range(int(duration / dt)):
        error = setpoint - y
        integral += ki * error * dt
        command = max(-limit, min(limit, kp * error + integral))
        y = a * y + b * command
        peak = max(peak, y)
    reference_overshoot = (peak - setpoint) / setpoint * 100.0
    assert result["overshoot_pct"] < reference_overshoot * 0.6
    assert abs(result["final"] - setpoint) < 0.01

    # Exact ZOH sampling remains stable when dt >> tau (Euler would not).
    stiff = _simulate(Decimal("0.01"), Decimal("0.01"), Decimal(0), Decimal(1), Decimal("0.1"),
                      dt=Decimal("2"), duration=Decimal("20"), setpoint=Decimal("1"),
                      actuator_max=Decimal("10"), tracking_time_s=Decimal("0.1"))
    assert math.isfinite(stiff["final"])


def test_simulator_matches_runtime_antwindup_trajectory():
    from decimal import Decimal
    from tuning_engine import _simulate

    kp, ki, gain, tau = 10.0, 5.0, 2.0, 0.2
    dt, tracking, setpoint, limit = 0.001, 0.0033, 1.0, 1.0
    duration = 0.2

    def reference(correction):
        a = math.exp(-dt / tau)
        b = gain * (1.0 - a)
        y = 0.0
        integral = 0.0
        iae = 0.0
        sse = 0.0
        for _ in range(int(round(duration / dt))):
            error = setpoint - y
            integral += ki * error * dt
            unsaturated = kp * error + integral
            command = max(-limit, min(limit, unsaturated))
            if command != unsaturated:
                integral += (command - unsaturated) * correction
            iae += abs(error) * dt
            sse += error * error * dt
            y = a * y + b * command
        return iae, sse, y

    result = _simulate(
        Decimal(str(kp)), Decimal(str(ki)), Decimal(0), Decimal(str(gain)),
        Decimal(str(tau)), dt=Decimal(str(dt)), duration=Decimal(str(duration)),
        setpoint=Decimal(str(setpoint)), actuator_max=Decimal(str(limit)),
        tracking_time_s=Decimal(str(tracking)),
    )
    # Independent reference of the runtime recurrence in motion/pi.hpp:
    # I += ki*e*dt; u = kp*e + I; on saturation I += (u_sat-u)*dt/Tt.
    iae, sse, final = reference(dt / tracking)
    assert abs(result["iae"] - iae) < 1e-9
    assert abs(result["sse"] - sse) < 1e-9
    assert abs(result["final"] - final) < 1e-9

    # The previous continuous-time ZOH correction 1-exp(-dt/Tt) is 13.9 %
    # smaller at these settings and changes the trajectory measurably; the
    # aligned rule must not reproduce it.
    zoh_iae, _, _ = reference(1.0 - math.exp(-dt / tracking))
    assert abs(zoh_iae - iae) / iae > 0.005


def test_tuning_reports_discrete_stability(client):
    technician = seed_project(client)
    payload = {"study": study(), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()}
    response = client.post("/api/v1/engineering/tuning/preview", json=payload, headers=headers(technician))
    assert response.status_code == 200, response.text
    margins_result = response.json()["document"]["results"]["margins"]
    assert margins_result["domain"] == "discrete_z"
    assert margins_result["stable"] is True
    assert float(margins_result["spectral_radius"]["value"]) < 1.0
    assert len(margins_result["poles"]) == 2
    assert float(margins_result["phase_margin_deg"]["value"]) >= 30

    slower = experiment()
    slower["sample_period_s"] = "0.02"
    slower["duration_s"] = "10"
    preview = client.post("/api/v1/engineering/tuning/preview", json={"study": study(), "plant_model": plant(), "experiment": slower, "algorithm": algorithm()}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    assert preview.json()["document"]["results"]["margins"]["stable"] is True


def test_discrete_controller_matches_simulator_and_delay_is_simulated():
    from decimal import Decimal
    from tuning_engine import margins, _simulate

    # Correct current-error integrator: C(z)=kp+ki dt z/(z-1).
    stability = margins(Decimal("0.1"), Decimal("2.561137"), Decimal(0),
                        Decimal(1), Decimal("0.5"), dt=Decimal("0.25"))
    assert abs(stability["spectral_radius"] - 0.753116) < 1e-5
    assert abs(stability["phase_margin_deg"] - 49.06185) < 1e-3

    base = _simulate(
        Decimal(1), Decimal("7.629395"), Decimal(0), Decimal(1), Decimal("0.5"),
        dt=Decimal("0.01"), duration=Decimal(5), setpoint=Decimal(1),
        actuator_max=Decimal(100), tracking_time_s=Decimal("0.01"),
    )
    delayed = _simulate(
        Decimal(1), Decimal("7.629395"), Decimal(0), Decimal(1), Decimal("0.5"),
        dt=Decimal("0.01"), duration=Decimal(5), setpoint=Decimal(1),
        actuator_max=Decimal(100), tracking_time_s=Decimal("0.01"), delay_samples=8,
    )
    assert delayed["overshoot_pct"] > base["overshoot_pct"] + 10
    assert delayed["settling_s"] > base["settling_s"]


def test_all_declared_algorithms_and_pid_delay_are_effective():
    import tuning_engine
    from engineering_contract import EngineeringError

    for name in sorted(tuning_engine.ALGORITHMS):
        alg = algorithm()
        alg["name"] = name
        alg["constraints"]["feedback_delay_samples"] = 2
        alg["constraints"]["kp_max"] = "100"
        alg["constraints"]["ki_max"] = "1000"
        result = tuning_engine.tune(plant(), experiment(), alg, "pid_speed")
        assert result["convergence"]["method"] == name
        kd = float(result["gains"]["kd"]["value"])
        assert kd > 0.0
        assert float(result["gains"]["kp"]["value"]) > 0.0
        assert float(result["gains"]["ki"]["value"]) > 0.0

    pi_alg = algorithm()
    pi_alg["constraints"]["feedback_delay_samples"] = 2
    pi_result = tuning_engine.tune(plant(), experiment(), pi_alg, "pi_speed")
    assert float(pi_result["gains"]["kd"]["value"]) == 0.0

    bad = algorithm()
    bad["name"] = "not_declared"
    with pytest.raises(EngineeringError):
        tuning_engine.tune(plant(), experiment(), bad, "pi_speed")
