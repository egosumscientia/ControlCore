"""CC-ROB-03: pruebas focalizadas de admisión, precisiones y dominios de signo."""

from __future__ import annotations

from decimal import Decimal

import pytest

import application_engine as ae
import commissioning_engine as ce
import sizing_engine as se
import tuning_engine as te
import test_engineering_applications as app_fixtures
import test_engineering_commissioning as comm_fixtures
import test_engineering_sizing as sizing_fixtures
import test_engineering_tuning as tuning_fixtures
from engineering_contract import EngineeringError


def test_tuning_budget_admission_lower_equal_upper_without_simulation():
    # The shared admission mechanism is checked directly at the three boundaries.
    te._check_simulation_budget(Decimal("999999"), Decimal("1"))
    te._check_simulation_budget(Decimal("1000000"), Decimal("1"))
    with pytest.raises(EngineeringError) as error:
        te._check_simulation_budget(Decimal("1000001"), Decimal("1"))
    assert error.value.code == "TUNING_VALUE_INVALID"

    experiment = tuning_fixtures.experiment()
    experiment["duration_s"] = "0.01"
    experiment["sample_period_s"] = "0.01"
    document = te.new_tuning_document(
        study=tuning_fixtures.study(),
        plant_model=tuning_fixtures.plant(),
        experiment=experiment,
        algorithm=tuning_fixtures.algorithm(),
        controller="pi_speed",
        actor="test",
    )
    document["experiment"]["sample_period_s"] = "1"
    for duration in ("999999", "1000000"):
        document["experiment"]["duration_s"] = duration
        te.validate_tuning(document, validate_integrity=False)
    document["experiment"]["duration_s"] = "1000001"
    with pytest.raises(EngineeringError) as error:
        te.validate_tuning(document, validate_integrity=False)
    assert error.value.code == "TUNING_VALUE_INVALID"


def test_commissioning_sample_budget_admission_lower_equal_upper_without_execution():
    assert ce._sample_count(999_998, 1) == 999_999
    assert ce._sample_count(999_999, 1) == 1_000_000
    assert ce._sample_count(1_000_000, 1) == 1_000_001
    protocol = comm_fixtures.protocol()
    case = comm_fixtures.case()
    case["simulation"]["sample_period_ms"] = 1
    for duration in (999_998, 999_999):
        case["simulation"]["duration_ms"] = duration
        document = ce.new_protocol_document(
            protocol=protocol, preconditions=[], cases=[case], actor="test"
        )
        ce.validate_protocol(document)
    case["simulation"]["duration_ms"] = 1_000_000
    document = ce.new_protocol_document(
        protocol=protocol, preconditions=[], cases=[case], actor="test"
    )
    with pytest.raises(EngineeringError) as error:
        ce.validate_protocol(document)
    assert error.value.code == "COMMISSIONING_CASE_INVALID"


def _application_document(kind: str, field: str, value: str):
    payload = app_fixtures.payload(kind)
    payload["parameters"][field]["value"] = value
    application = payload["application"]
    kwargs = {
        "application": application,
        "parameters": payload["parameters"],
        "envelope": payload["operating_envelope"],
        "simulation_binding": payload["simulation_binding"],
        "actor": "test",
        "constraints": payload.get("constraints"),
    }
    if kind == "multi_axis":
        kwargs["axes"] = application.get("axes")
    return ae.new_application_document(**kwargs)


def _accepts(kind: str, field: str, value: str) -> bool:
    try:
        document = _application_document(kind, field, value)
        ae.validate_application(document, validate_integrity=False)
        return True
    except EngineeringError:
        return False


@pytest.mark.parametrize(
    "kind,field,expected",
    [
        ("pump", "static_head_m", {"-1": True, "0": True, "1": True}),
        ("hoist", "brake_torque_nm", {"-1": False, "0": True, "1": True}),
        ("positioning", "stroke_m", {"-1": False, "0": True, "1": True}),
        ("positioning", "dwell_s", {"-1": False, "0": True, "1": True}),
        ("positioning", "precision_m", {"-1": False, "0": False, "1": True}),
        ("positioning", "friction_nm", {"-1": False, "0": True, "1": True}),
        ("winding", "taper", {"-1": True, "0": True, "1": True}),
    ],
)
def test_sign_domains_b42_b43_fields(kind: str, field: str, expected: dict[str, bool]):
    for value, allowed in expected.items():
        assert _accepts(kind, field, value) is allowed, (kind, field, value, allowed)


def test_decimal_layers_inputs_internal_and_presentation():
    # Persisted application parameter retains the exact declared decimal string.
    document = _application_document("conveyor", "mass_kg", "0.0000004")
    assert document["parameters"]["mass_kg"]["value"] == "0.0000004"

    # Internal calculation is not quantized by presentation formatting; only
    # returned values are formatted to six decimals.
    inputs = sizing_fixtures.inputs()
    inputs["load"]["static_torque_nm"]["value"] = "0.0000004"
    inputs["load"]["friction_torque_nm"]["value"] = "0"
    inputs["motion"]["final_speed_rad_s"]["value"] = "0"
    inputs["motion"]["initial_speed_rad_s"]["value"] = "0"
    inputs["load"]["inertia_kg_m2"]["value"] = "0"
    inputs["load"]["motor_inertia_kg_m2"]["value"] = "0"
    computed = se._calculate(inputs)
    assert computed["internals"]["torque_total"] > Decimal(0)
    result_value = computed["results"]["required_torque_nm"]["value"]
    assert Decimal(result_value) == computed["internals"]["torque_total"]
    assert Decimal(result_value) > Decimal(0)
    assert se.calculate(inputs)["inputs"]["load"]["static_torque_nm"]["value"] == "0.0000004"


def test_nonzero_small_results_and_trace_hash_preserve_precision():
    # B46: a nonzero simulated output below 5e-7 is not collapsed to "0".
    case = comm_fixtures.case()
    case["simulation"].update({
        "gain": "0.0000004", "tau_s": "0.5", "initial_output": "0",
        "duration_ms": 100, "sample_period_ms": 10, "noise_sigma": "0",
        "inputs": [{"at_ms": 0, "value": "1"}], "faults": [],
    })
    case["expected"] = {"metric": "final_output", "value": "0", "unit": "1", "tolerance": "1"}
    result = ce._run_case(case, 0)
    assert Decimal(result["observed"]["value"]) > Decimal(0)

    # B44: trace digest must distinguish trajectories differing below 6 decimals.
    def simulate(gain: Decimal) -> dict:
        return te._simulate(
            Decimal("1"), Decimal("1"), Decimal("0"), gain, Decimal("0.5"),
            dt=Decimal("0.1"), duration=Decimal("1"), setpoint=Decimal("0.001"),
            actuator_max=Decimal("1"), tracking_time_s=Decimal("0.01"),
        )
    first = simulate(Decimal("1"))
    second = simulate(Decimal("1.00000001"))
    assert first["trace_sha256"] != second["trace_sha256"]
