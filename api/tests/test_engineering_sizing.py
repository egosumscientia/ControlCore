from __future__ import annotations

import math

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references


def val(value: str, unit: str, source: str = "test:declared", **extra) -> dict:
    return {"value": value, "unit": unit, "data_class": "declarado", "source_ref": source, "validity": "nominal", **extra}


def inputs() -> dict:
    return {
        "load": {
            "static_torque_nm": val("0.1", "N*m"),
            "friction_torque_nm": val("0.01", "N*m"),
            "inertia_kg_m2": val("0.001", "kg*m2"),
            "motor_inertia_kg_m2": val("0.00001", "kg*m2"),
        },
        "transmission": {"ratio": val("2", "1"), "efficiency": val("0.9", "1")},
        "motion": {
            "initial_speed_rad_s": val("0", "rad/s"),
            "final_speed_rad_s": val("100", "rad/s"),
            "acceleration_time_s": val("0.5", "s"),
        },
        "cycle": {"segments": [
            {"duration_s": val("1", "s"), "speed_rad_s": val("50", "rad/s"), "torque_nm": val("0.1", "N*m")},
            {"duration_s": val("2", "s"), "speed_rad_s": val("100", "rad/s"), "torque_nm": val("0.12", "N*m")},
        ]},
        "braking": {
            "torque_nm": val("0.2", "N*m"),
            "initial_speed_rad_s": val("100", "rad/s"),
            "final_speed_rad_s": val("0", "rad/s"),
        },
        "thermal": {
            "resistance_k_per_w": val("2", "K/W"),
            "time_constant_s": val("60", "s"),
            "motor_efficiency": val("0.8", "1"),
        },
        "environment": {"ambient_temperature_c": val("30", "C"), "altitude_m": val("2600", "m"), "cooling": val("natural", "1")},
        "supply": {"voltage_v": val("24", "V")},
        "limits": {
            "max_speed_rad_s": val("300", "rad/s"),
            "max_torque_nm": val("0.25", "N*m"),
            "max_power_w": val("100", "W"),
            "max_ambient_temperature_c": val("40", "C"),
        },
    }


def study() -> dict:
    return {
        "study_id": "siz-001", "project_id": "prj-line-1", "installation_id": "inst-01",
        "asset_id": "asset-0000", "axis_id": "axis-0000", "purpose": "seleccion_motor",
        "method_version": "controlcore.sizing.method/1", "status": "borrador",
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
    created = client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=headers(technician))
    assert created.status_code == 201, created.text
    return technician


def test_sizing_calculation_reference_and_selection(client):
    technician = seed_project(client)
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": inputs()}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    document = preview.json()["document"]
    results = document["results"]
    assert abs(float(results["required_torque_nm"]["value"]) - 0.165111) < 1e-4
    assert abs(float(results["required_power_w"]["value"]) - 33.0222) < 1e-2
    assert abs(float(results["reflected_inertia_kg_m2"]["value"]) - 0.00026) < 1e-9
    assert results["braking_energy_j"]["unit"] == "J"
    assert document["selection"]["status"] == "propuesta"
    assert document["validity"]["domain"] == "nominal"

    created = client.post("/api/v1/engineering/sizing", json={"study": study(), "inputs": inputs()}, headers=headers(technician))
    assert created.status_code == 201, created.text
    assert created.json()["record_id"] == "siz-001"
    duplicate = client.post("/api/v1/engineering/sizing", json={"study": study(), "inputs": inputs()}, headers=headers(technician))
    assert duplicate.status_code == 409


def test_sizing_rejects_missing_units_and_out_of_domain_selection(client):
    technician = seed_project(client)
    bad = inputs()
    bad["load"]["static_torque_nm"]["unit"] = ""
    rejected = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": bad}, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "SIZING_UNIT_MISSING"

    oversized = inputs()
    oversized["load"]["static_torque_nm"]["value"] = "1.0"
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": oversized}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    document = preview.json()["document"]
    assert document["results"]["required_torque_nm"]["validity"] == "fuera_de_dominio"
    assert document["selection"]["status"] == "no_cumple"


def test_sizing_approval_and_sensitivity(client):
    technician = seed_project(client)
    admin = login(client, "admin")
    created = client.post("/api/v1/engineering/sizing", json={"study": study(), "inputs": inputs()}, headers=headers(technician))
    assert created.status_code == 201
    revision = created.json()["revision"]
    assert client.post("/api/v1/engineering/sizing/siz-001/status", json={"status": "en_revision"}, headers=headers(technician)).status_code == 200
    approved = client.post("/api/v1/engineering/sizing/siz-001/status", json={"status": "aprobado"}, headers=headers(admin))
    assert approved.status_code == 200, approved.text
    assert approved.json()["document"]["approved_by"] == "admin"
    denied = client.post("/api/v1/engineering/sizing/siz-001/status", json={"status": "archivado"}, headers=headers(technician))
    assert denied.status_code == 403
    sensitivity = client.post("/api/v1/engineering/sizing/siz-001/sensitivity", headers=headers(technician))
    assert sensitivity.status_code == 200, sensitivity.text
    assert sensitivity.json()["sensitivity"]
    assert "required_torque_nm" in sensitivity.json()["combined_uncertainty"]


def test_braking_rms_cycle_and_thermal_reference(client):
    technician = seed_project(client)
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": inputs()}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    results = preview.json()["document"]["results"]
    assert abs(float(results["braking_energy_j"]["value"]) - 5.2) < 1e-6
    assert abs(float(results["braking_time_s"]["value"]) - 0.26) < 1e-6
    assert abs(float(results["rms_torque_nm"]["value"]) - 0.063169) < 1e-4
    assert float(results["thermal_rise_k"]["value"]) > 0
    assert results["thermal_rise_k"]["data_class"] == "calculado"

    hot = inputs()
    hot["environment"]["ambient_temperature_c"]["value"] = "45"
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": hot}, headers=headers(technician))
    assert preview.status_code == 200
    assert preview.json()["document"]["validity"]["domain"] == "fuera_de_dominio"
    assert preview.json()["document"]["selection"]["status"] == "no_cumple"


def test_selection_margins_alternatives_and_study_comparison(client):
    technician = seed_project(client)
    first = client.post("/api/v1/engineering/sizing", json={"study": study(), "inputs": inputs()}, headers=headers(technician))
    assert first.status_code == 201, first.text
    selection = first.json()["document"]["selection"]
    check_ids = {item["check_id"] for item in selection["components"][0]["checks"]}
    assert {"torque_margin", "rms_torque_margin", "speed_margin", "power_margin", "current_margin"}.issubset(check_ids)
    assert all(item["margin"] for item in selection["components"][0]["checks"])
    assert len(selection["alternatives"]) == 1
    alternative = selection["alternatives"][0]
    assert alternative["manufacturer"] == "maxon"
    assert alternative["source_ref"].startswith("https://www.maxongroup.com")
    assert alternative["verdict"] in {"cumple", "no_cumple"}
    assert "B22" in selection["source"]
    assert "Alternativas comparadas" in selection["justification"]

    larger = study()
    larger["study_id"] = "siz-002"
    heavier = inputs()
    heavier["load"]["static_torque_nm"]["value"] = "0.5"
    second = client.post("/api/v1/engineering/sizing", json={"study": larger, "inputs": heavier}, headers=headers(technician))
    assert second.status_code == 201, second.text
    assert second.json()["document"]["selection"]["status"] == "no_cumple"
    comparison = client.post(
        "/api/v1/engineering/sizing/compare",
        json={"left": "siz-001", "right": "siz-002"}, headers=headers(technician),
    )
    assert comparison.status_code == 200, comparison.text
    assert comparison.json()["same_inputs"] is False
    assert any(item["field"] == "required_torque_nm" for item in comparison.json()["differences"])


def test_sensitivity_uncertainty_and_repeatability(client):
    from engineering_contract import canonical_json
    from sizing_engine import calculate
    technician = seed_project(client)
    uncertain = inputs()
    uncertain["load"]["static_torque_nm"]["uncertainty"] = {
        "status": "cuantificada", "value": "0.01", "unit": "N*m", "method_ref": "declared",
    }
    uncertain["load"]["inertia_kg_m2"]["uncertainty"] = {
        "status": "cuantificada", "value": "0.00005", "unit": "kg*m2", "method_ref": "declared",
    }
    created = client.post("/api/v1/engineering/sizing", json={"study": study(), "inputs": uncertain}, headers=headers(technician))
    assert created.status_code == 201, created.text
    sensitivity = client.post("/api/v1/engineering/sizing/siz-001/sensitivity", headers=headers(technician))
    assert sensitivity.status_code == 200, sensitivity.text
    assert float(sensitivity.json()["combined_uncertainty"]["required_torque_nm"]) > 0
    first = canonical_json(calculate(uncertain))
    second = canonical_json(calculate(uncertain))
    assert first == second
    assert created.json()["document"]["results"]["required_torque_nm"]["value"] == calculate(uncertain)["results"]["required_torque_nm"]["value"]


def test_analytical_reference_within_zero_point_one_percent(client):
    from decimal import Decimal
    technician = seed_project(client)
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": inputs()}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    results = preview.json()["document"]["results"]

    j_ref = Decimal("0.00001") + Decimal("0.001") / (Decimal("2") ** 2)
    alpha = (Decimal("100") - Decimal("0")) * Decimal("2") / Decimal("0.5")
    torque = j_ref * alpha + (Decimal("0.1") + Decimal("0.01")) / (Decimal("2") * Decimal("0.9"))
    power = torque * Decimal("200")
    braking = Decimal("0.5") * j_ref * (Decimal("200") ** 2 - Decimal("0") ** 2)
    rms = ((Decimal("0.1") / Decimal("1.8")) ** 2 + 2 * (Decimal("0.12") / Decimal("1.8")) ** 2).sqrt() / Decimal("3").sqrt()

    for key, expected in (("required_torque_nm", torque), ("required_power_w", power),
                          ("braking_energy_j", braking), ("rms_torque_nm", rms)):
        observed = Decimal(results[key]["value"])
        relative = abs(observed - expected) / abs(expected)
        assert relative <= Decimal("0.001"), (key, observed, expected, relative)


def _thermal_calculation(document: dict, calc_id: str) -> dict:
    return next(item for item in document["calculations"] if item["calc_id"] == calc_id)


def test_thermal_losses_are_segment_based_and_nonnegative(client):
    technician = seed_project(client)
    reversing = inputs()
    reversing["cycle"]["segments"] = [
        {"duration_s": val("1", "s"), "speed_rad_s": val("50", "rad/s"), "torque_nm": val("0.1", "N*m")},
        {"duration_s": val("1", "s"), "speed_rad_s": val("-50", "rad/s"), "torque_nm": val("-0.1", "N*m")},
    ]
    response = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": reversing}, headers=headers(technician))
    assert response.status_code == 200, response.text
    document = response.json()["document"]
    loss = float(_thermal_calculation(document, "loss_power")["value"])
    # Independent oracle: motor torque = 0.1/(2*0.9), motor speed = 100,
    # P_mech = 5.555... W; P_loss = P_mech (1/0.8 - 1) per segment.
    expected = (0.1 / (2 * 0.9) * 100.0) * (1.0 / 0.8 - 1.0)
    assert abs(loss - expected) < 1e-6
    assert abs(float(_thermal_calculation(document, "cycle_loss_energy")["value"]) - 2 * expected) < 1e-6
    assert float(_thermal_calculation(document, "thermal_rise")["value"]) > 0
    assert document["results"]["thermal_rise_k"]["validity"] == "nominal"


def test_standstill_copper_loss_is_flagged_not_invented(client):
    technician = seed_project(client)
    stall = inputs()
    stall["cycle"]["segments"] = [
        {"duration_s": val("1", "s"), "speed_rad_s": val("0", "rad/s"), "torque_nm": val("0.1", "N*m")},
    ]
    response = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": stall}, headers=headers(technician))
    assert response.status_code == 200, response.text
    document = response.json()["document"]
    assert float(_thermal_calculation(document, "loss_power")["value"]) == 0.0
    assert document["results"]["thermal_rise_k"]["validity"] == "condicional"
    assert any("retención" in warning for warning in document["validity"]["warnings"])


def _with_copper(cycle: dict, family: str = "dc", resistance: str = "1.2", torque_constant: str = "0.064") -> dict:
    data = inputs()
    data["cycle"] = cycle
    data["thermal"]["motor_family"] = family
    data["thermal"]["winding_resistance_ohm"] = val(resistance, "ohm")
    data["thermal"]["torque_constant_nm_per_a"] = val(torque_constant, "N*m/A")
    return data


def test_standstill_copper_loss_uses_declared_electrical_model(client):
    technician = seed_project(client)
    stall = {"segments": [{"duration_s": val("1", "s"), "speed_rad_s": val("0", "rad/s"), "torque_nm": val("0.1", "N*m")}]}
    data = _with_copper(stall)
    response = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": data}, headers=headers(technician))
    assert response.status_code == 200, response.text
    document = response.json()["document"]
    # Independent oracle: I = (0.1/(2*0.9))/0.064; P = I^2 * 1.2.
    current = 0.1 / (2 * 0.9) / 0.064
    expected = current * current * 1.2
    assert abs(float(_thermal_calculation(document, "loss_power")["value"]) - expected) < 1e-6
    assert abs(float(_thermal_calculation(document, "standstill_copper_energy")["value"]) - expected) < 1e-6
    expected_rise = expected * 2.0 * (1.0 - math.exp(-1.0 / 60.0))
    assert abs(float(_thermal_calculation(document, "thermal_rise")["value"]) - expected_rise) < 1e-6
    assert abs(float(_thermal_calculation(document, "thermal_rise_periodic")["value"]) - expected * 2.0) < 1e-6
    assert document["results"]["thermal_rise_k"]["validity"] == "nominal"

    # Heating, an idle cooling segment and heating again: the first-cycle
    # response must follow the analytic piecewise RC solution.
    mixed = _with_copper({"segments": [
        {"duration_s": val("1", "s"), "speed_rad_s": val("0", "rad/s"), "torque_nm": val("0.1", "N*m")},
        {"duration_s": val("1", "s"), "speed_rad_s": val("0", "rad/s"), "torque_nm": val("0", "N*m")},
        {"duration_s": val("1", "s"), "speed_rad_s": val("0", "rad/s"), "torque_nm": val("0.1", "N*m")},
    ]})
    cooling = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": mixed}, headers=headers(technician))
    assert cooling.status_code == 200, cooling.text
    rise = 0.0
    for loss in (expected, 0.0, expected):
        steady = loss * 2.0
        rise = steady + (rise - steady) * math.exp(-1.0 / 60.0)
    observed = float(_thermal_calculation(cooling.json()["document"], "thermal_rise")["value"])
    assert abs(observed - rise) < 1e-6

    idle = _with_copper({"segments": [{"duration_s": val("1", "s"), "speed_rad_s": val("0", "rad/s"), "torque_nm": val("0", "N*m")}]})
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": idle}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    idle_document = preview.json()["document"]
    assert float(_thermal_calculation(idle_document, "loss_power")["value"]) == 0.0
    assert idle_document["results"]["thermal_rise_k"]["validity"] == "nominal"
    assert not any("retención" in warning for warning in idle_document["validity"]["warnings"])


def test_pmsm_copper_convention_and_mixed_cycle(client):
    technician = seed_project(client)
    stall = {"segments": [{"duration_s": val("1", "s"), "speed_rad_s": val("0", "rad/s"), "torque_nm": val("0.1", "N*m")}]}
    data = _with_copper(stall, family="pmsm", resistance="0.4", torque_constant="0.05")
    response = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": data}, headers=headers(technician))
    assert response.status_code == 200, response.text
    current = 0.1 / (2 * 0.9) / 0.05
    expected = 1.5 * current * current * 0.4
    assert abs(float(_thermal_calculation(response.json()["document"], "loss_power")["value"]) - expected) < 1e-6

    mixed = _with_copper({"segments": [
        {"duration_s": val("1", "s"), "speed_rad_s": val("0", "rad/s"), "torque_nm": val("0.1", "N*m")},
        {"duration_s": val("1", "s"), "speed_rad_s": val("50", "rad/s"), "torque_nm": val("0.1", "N*m")},
    ]})
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": mixed}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    document = preview.json()["document"]
    dc_current = 0.1 / (2 * 0.9) / 0.064
    copper = dc_current * dc_current * 1.2
    moving = (0.1 / (2 * 0.9) * 100.0) * (1.0 / 0.8 - 1.0)
    assert abs(float(_thermal_calculation(document, "cycle_loss_energy")["value"]) - (copper + moving)) < 1e-6

    bad_unit = _with_copper(stall)
    bad_unit["thermal"]["winding_resistance_ohm"]["unit"] = "K/W"
    rejected = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": bad_unit}, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "SIZING_UNIT_INVALID"


def test_transmission_loss_uses_output_definition_and_direction(client):
    technician = seed_project(client)
    response = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": inputs()}, headers=headers(technician))
    assert response.status_code == 200, response.text
    document = response.json()["document"]
    # mechanical power = (0.1 + 0.01) * 100 = 11 W (load side).
    assert abs(float(_thermal_calculation(document, "transmission_loss")["value"]) - 11.0 * (1.0 / 0.9 - 1.0)) < 1e-6

    reverse = inputs()
    reverse["motion"]["final_speed_rad_s"] = val("-100", "rad/s")
    reverse["braking"]["initial_speed_rad_s"] = val("-100", "rad/s")
    reverse["braking"]["final_speed_rad_s"] = val("0", "rad/s")
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": reverse}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    reverse_document = preview.json()["document"]
    assert abs(float(_thermal_calculation(reverse_document, "transmission_loss")["value"]) - 11.0 * (1.0 - 0.9)) < 1e-6


def test_speed_limit_uses_magnitude_and_braking_quadrants(client):
    technician = seed_project(client)
    reverse = inputs()
    reverse["motion"]["final_speed_rad_s"] = val("-400", "rad/s")
    reverse["limits"]["max_speed_rad_s"] = val("300", "rad/s")
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": reverse}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    assert preview.json()["document"]["validity"]["domain"] == "fuera_de_dominio"

    inertia = 1.0e-5 + 1.0e-3 / 4.0
    crossing = inputs()
    crossing["braking"]["initial_speed_rad_s"] = val("100", "rad/s")
    crossing["braking"]["final_speed_rad_s"] = val("-100", "rad/s")
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": crossing}, headers=headers(technician))
    assert preview.status_code == 200, preview.text
    document = preview.json()["document"]
    assert abs(float(document["results"]["braking_energy_j"]["value"]) - 0.5 * inertia * 200.0 ** 2) < 1e-9
    assert abs(float(document["results"]["braking_time_s"]["value"]) - inertia * 200.0 / 0.2) < 1e-9
    assert document["results"]["braking_energy_j"]["validity"] == "condicional"
    assert any("cruce por cero" in warning for warning in document["validity"]["warnings"])

    negative = inputs()
    negative["braking"]["initial_speed_rad_s"] = val("-100", "rad/s")
    negative["braking"]["final_speed_rad_s"] = val("-50", "rad/s")
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": negative}, headers=headers(technician))
    document = preview.json()["document"]
    assert abs(float(document["results"]["braking_energy_j"]["value"]) - 0.5 * inertia * (200.0 ** 2 - 100.0 ** 2)) < 1e-9
    assert abs(float(document["results"]["braking_time_s"]["value"]) - inertia * (200.0 - 100.0) / 0.2) < 1e-9

    accelerating = inputs()
    accelerating["braking"]["initial_speed_rad_s"] = val("0", "rad/s")
    accelerating["braking"]["final_speed_rad_s"] = val("100", "rad/s")
    preview = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": accelerating}, headers=headers(technician))
    document = preview.json()["document"]
    assert float(document["results"]["braking_energy_j"]["value"]) == 0.0
    assert float(document["results"]["braking_time_s"]["value"]) == 0.0


def _family_inputs(thermal_extra: dict, torque: str, speed: str = "0") -> dict:
    data = inputs()
    data["transmission"]["ratio"]["value"] = "1"
    data["transmission"]["efficiency"]["value"] = "1"
    data["cycle"] = {"segments": [
        {"duration_s": val("1", "s"), "speed_rad_s": val(speed, "rad/s"), "torque_nm": val(torque, "N*m")},
    ]}
    data["thermal"].update(thermal_extra)
    return data


def _preview_document(client, technician, data: dict) -> dict:
    response = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": data}, headers=headers(technician))
    assert response.status_code == 200, response.text
    return response.json()["document"]


def test_induction_retention_loss_balances_dq_currents(client):
    technician = seed_project(client)
    thermal = {
        "motor_family": "induction",
        "stator_resistance_ohm": val("0.5", "ohm"),
        "rotor_resistance_ohm": val("0.4", "ohm"),
        "magnetizing_inductance_h": val("0.05", "H"),
        "rotor_inductance_h": val("0.06", "H"),
        "rotor_flux_wb": val("0.1", "Wb"),
        "pole_pairs": val("2", "1"),
    }
    motor_torque = 0.2
    stator_d = 0.1 / 0.05
    stator_q = motor_torque * 0.06 / (1.5 * 2 * 0.1 * 0.05)
    rotor_q = 0.05 / 0.06 * stator_q
    expected = 1.5 * (0.5 * (stator_d ** 2 + stator_q ** 2) + 0.4 * rotor_q ** 2)
    document = _preview_document(client, technician, _family_inputs(thermal, "0.2"))
    assert abs(float(_thermal_calculation(document, "loss_power")["value"]) - expected) < 1e-6

    energized = dict(thermal)
    energized["standstill_excitation"] = "energizado"
    zero = _preview_document(client, technician, _family_inputs(energized, "0"))
    assert abs(float(_thermal_calculation(zero, "loss_power")["value"]) - 1.5 * 0.5 * stator_d ** 2) < 1e-6

    unexcited = dict(thermal)
    unexcited["standstill_excitation"] = "desenergizado"
    rest = _preview_document(client, technician, _family_inputs(unexcited, "0"))
    assert float(_thermal_calculation(rest, "loss_power")["value"]) == 0.0


def test_synchronous_retention_loss_includes_field_branch(client):
    technician = seed_project(client)
    thermal = {
        "motor_family": "synchronous",
        "stator_resistance_ohm": val("0.5", "ohm"),
        "field_resistance_ohm": val("2.0", "ohm"),
        "magnetizing_inductance_h": val("0.05", "H"),
        "field_current_a": val("5", "A"),
        "pole_pairs": val("2", "1"),
    }
    torque = 0.2
    stator_q = torque / (1.5 * 2 * 0.05 * 5)
    expected = 1.5 * 0.5 * stator_q ** 2 + 2.0 * 25
    document = _preview_document(client, technician, _family_inputs(thermal, "0.2"))
    assert abs(float(_thermal_calculation(document, "loss_power")["value"]) - expected) < 1e-6

    energized = dict(thermal)
    energized["standstill_excitation"] = "energizado"
    zero = _preview_document(client, technician, _family_inputs(energized, "0"))
    assert abs(float(_thermal_calculation(zero, "loss_power")["value"]) - 50.0) < 1e-6


def test_stepper_and_srm_retention_losses(client):
    technician = seed_project(client)
    stepper = {
        "motor_family": "stepper",
        "phase_resistance_ohm": val("1.0", "ohm"),
        "holding_current_a": val("2", "A"),
        "holding_torque_nm": val("0.4", "N*m"),
        "energized_phases": val("2", "1"),
    }
    document = _preview_document(client, technician, _family_inputs(stepper, "0.2"))
    assert abs(float(_thermal_calculation(document, "loss_power")["value"]) - 2.0) < 1e-6
    energized = dict(stepper)
    energized["standstill_excitation"] = "energizado"
    zero = _preview_document(client, technician, _family_inputs(energized, "0"))
    assert abs(float(_thermal_calculation(zero, "loss_power")["value"]) - 8.0) < 1e-6

    srm = {
        "motor_family": "srm",
        "phase_resistance_ohm": val("0.5", "ohm"),
        "minimum_inductance_h": val("0.001", "H"),
        "maximum_inductance_h": val("0.01", "H"),
        "saturation_current_a": val("5", "A"),
        "rotor_teeth": val("6", "1"),
        "maximum_current_a": val("20", "A"),
        "energized_phases": val("1", "1"),
    }
    current = 2.0
    torque = 0.5 * (0.01 - 0.001) * 6 * 5.0 ** 2 * (0.4 + math.log1p(math.exp(-0.8)) - math.log(2.0))
    expected = 1 * 0.5 * current ** 2
    document = _preview_document(client, technician, _family_inputs(srm, f"{torque:.12f}"))
    assert abs(float(_thermal_calculation(document, "loss_power")["value"]) - expected) < 1e-5

    too_much = _family_inputs(stepper, "0.5")
    rejected = client.post("/api/v1/engineering/sizing/preview", json={"study": study(), "inputs": too_much}, headers=headers(technician))
    assert rejected.status_code == 422
    assert rejected.json()["error"]["code"] == "SIZING_VALUE_INVALID"


def test_sensitivity_complete_jacobian_convergence_and_uncertainty_status():
    from decimal import Decimal
    from engineering_contract import EngineeringError
    from sizing_engine import sensitivity

    data = inputs()
    for key in ("static_torque_nm", "friction_torque_nm", "inertia_kg_m2", "motor_inertia_kg_m2"):
        data["load"][key]["uncertainty"] = {
            "status": "cuantificada", "value": "0.01", "unit": data["load"][key]["unit"], "method_ref": "declared",
        }
    for key in ("ratio", "efficiency"):
        data["transmission"][key]["uncertainty"] = {
            "status": "cuantificada", "value": "0.001", "unit": data["transmission"][key]["unit"], "method_ref": "declared",
        }
    for key in ("initial_speed_rad_s", "final_speed_rad_s", "acceleration_time_s"):
        data["motion"][key]["uncertainty"] = {
            "status": "cuantificada", "value": "0.01", "unit": data["motion"][key]["unit"], "method_ref": "declared",
        }
    result = sensitivity(data)
    rows = {(row["input"], row["output"]): Decimal(row["derivative"]) for row in result["sensitivity"]}
    for path in (
        "load.static_torque_nm", "load.friction_torque_nm", "load.inertia_kg_m2",
        "load.motor_inertia_kg_m2", "transmission.ratio", "transmission.efficiency",
        "motion.initial_speed_rad_s", "motion.final_speed_rad_s", "motion.acceleration_time_s",
    ):
        assert (path, "required_torque_nm") in rows
        assert (path, "required_power_w") in rows
    # Analytic Jacobian at the fixture point (J_ref=0.00026, alpha=400, T=0.165111...).
    analytic = {
        "load.static_torque_nm": Decimal("0.5555555555555556"),
        "load.friction_torque_nm": Decimal("0.5555555555555556"),
        "load.inertia_kg_m2": Decimal("100"),
        "load.motor_inertia_kg_m2": Decimal("400"),
        "transmission.ratio": Decimal("-0.07855555555555556"),
        "transmission.efficiency": Decimal("-0.06790123456790123"),
        "motion.initial_speed_rad_s": Decimal("-0.00104"),
        "motion.final_speed_rad_s": Decimal("0.00104"),
        "motion.acceleration_time_s": Decimal("-0.208"),
    }
    for path, expected in analytic.items():
        assert abs(rows[(path, "required_torque_nm")] - expected) <= abs(expected) * Decimal("0.002") + Decimal("1e-12")
    fine = sensitivity(data, relative_step="0.001")
    fine_rows = {(row["input"], row["output"]): Decimal(row["derivative"]) for row in fine["sensitivity"]}
    for key, value in rows.items():
        assert abs(fine_rows[key] - value) <= abs(value) * Decimal("5e-4") + Decimal("1e-12")
    # Correlated inputs: covariance term, not independent RSS. All other
    # uncertainties are explicitly null so the covariance term is isolated.
    corr_data = inputs()
    for path in (
        "load.static_torque_nm", "load.friction_torque_nm", "load.inertia_kg_m2",
        "load.motor_inertia_kg_m2", "transmission.ratio", "transmission.efficiency",
        "motion.initial_speed_rad_s", "motion.final_speed_rad_s", "motion.acceleration_time_s",
    ):
        group, field = path.split(".")
        corr_data[group][field]["uncertainty"] = {
            "status": "cuantificada", "value": "0.01", "unit": corr_data[group][field]["unit"],
            "method_ref": "declared",
        }
    for path in (
        "load.inertia_kg_m2", "load.motor_inertia_kg_m2", "transmission.ratio",
        "transmission.efficiency", "motion.initial_speed_rad_s", "motion.final_speed_rad_s",
        "motion.acceleration_time_s",
    ):
        group, field = path.split(".")
        corr_data[group][field]["uncertainty"] = {"status": "nula", "value": "0", "unit": corr_data[group][field]["unit"]}
    corr_data["correlations"] = [
        {"first": "load.static_torque_nm", "second": "load.friction_torque_nm", "coefficient": "1"},
    ]
    correlated = sensitivity(corr_data)
    assert correlated["uncertainty_coverage"]["required_torque_nm"]["status"] == "completa"
    expected_correlated = Decimal("0.011111111111111112")
    assert abs(Decimal(correlated["combined_uncertainty"]["required_torque_nm"]) - expected_correlated) < Decimal("1e-4")
    # A malformed declaration is invalid, never a silent zero.
    broken = inputs()
    broken["load"]["static_torque_nm"]["uncertainty"] = {"status": "cuantificada", "value": "x", "unit": "N*m"}
    with pytest.raises(EngineeringError) as error:
        sensitivity(broken)
    assert error.value.code == "SIZING_UNCERTAINTY_INVALID"


def test_sensitivity_unknown_is_indeterminate_not_zero():
    from sizing_engine import sensitivity

    result = sensitivity(inputs())
    assert result["combined_uncertainty"]["required_torque_nm"] is None
    coverage = result["uncertainty_coverage"]["required_torque_nm"]
    assert coverage["status"] == "indeterminada"
    assert coverage["quantified_inputs"] == []
    assert len(coverage["unknown_inputs"]) == 9


def test_mechanical_transmission_quadrants_conserve_energy():
    from sizing_engine import calculate

    motoring = inputs()
    motoring["load"]["static_torque_nm"] = val("0.5", "N*m")
    motoring["load"]["friction_torque_nm"] = val("0", "N*m")
    motoring["motion"]["initial_speed_rad_s"] = val("10", "rad/s")
    motoring["motion"]["final_speed_rad_s"] = val("10", "rad/s")
    motoring["transmission"] = {"ratio": val("1", "1"), "efficiency": val("0.8", "1")}
    motoring["cycle"]["segments"] = [
        {"duration_s": val("1", "s"), "speed_rad_s": val("10", "rad/s"),
         "torque_nm": val("0", "N*m")}]
    motor_result = calculate(motoring, include_selection=False)
    assert float(motor_result["results"]["required_torque_nm"]["value"]) == pytest.approx(0.625)
    loss = float(next(item["value"] for item in motor_result["calculations"]
                      if item["calc_id"] == "transmission_loss"))
    assert loss == pytest.approx(1.25)

    regenerating = inputs()
    regenerating["load"]["static_torque_nm"] = val("-0.5", "N*m")
    regenerating["load"]["friction_torque_nm"] = val("0", "N*m")
    regenerating["motion"]["initial_speed_rad_s"] = val("10", "rad/s")
    regenerating["motion"]["final_speed_rad_s"] = val("10", "rad/s")
    regenerating["transmission"] = {"ratio": val("1", "1"), "efficiency": val("0.8", "1")}
    regenerating["cycle"]["segments"] = [
        {"duration_s": val("1", "s"), "speed_rad_s": val("10", "rad/s"),
         "torque_nm": val("0", "N*m")}]
    regen_result = calculate(regenerating, include_selection=False)
    torque = float(regen_result["results"]["required_torque_nm"]["value"])
    loss = float(next(item["value"] for item in regen_result["calculations"]
                      if item["calc_id"] == "transmission_loss"))
    assert torque == pytest.approx(-0.4)
    assert loss == pytest.approx(1.0)
    # Motor power = load power + loss: -0.4*10 = -0.5*10 + 1.0.
    assert torque * 10.0 == pytest.approx(-0.5 * 10.0 + loss)
