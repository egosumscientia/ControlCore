"""Deterministic virtual commissioning for B46.

Protocols and cases are data. The runner executes a declared first-order test
double, injects faults only in that virtual model and emits immutable evidence.
No physical execution, hardware access or industrial acceptance is implied.
"""

from __future__ import annotations

import hashlib
import json
import math
import random
from decimal import Decimal, InvalidOperation
from typing import Any

from engineering_contract import EngineeringError, SCHEMA_COMMISSIONING, canonical_json, now_iso, seal_document, verify_document

MODES = {"virtual"}
METRICS = {"final_output", "peak_output", "mean_output", "rms_output"}
CORE_METRICS = {
    "final_speed_rpm", "peak_speed_rpm", "final_current_a", "peak_current_a",
    "final_position_rad", "final_bus_voltage_v", "final_motor_temperature_c",
}
CORE_QUANTITIES = {"speed_rpm", "current_a", "position_rad", "bus_voltage_v", "motor_temperature_c"}
CORE_QUANTITY_UNITS = {
    "speed_rpm": "rpm", "current_a": "A", "position_rad": "rad",
    "bus_voltage_v": "V", "motor_temperature_c": "degC",
}
VERDICTS = {"pass", "fail", "inconclusive", "not_run"}


def _error(code: str, message: str, path: str = "") -> None:
    raise EngineeringError(code, message, path=path)


def _dec(value: Any, path: str = "") -> Decimal:
    try:
        number = Decimal(str(value))
    except (InvalidOperation, ValueError) as error:
        raise EngineeringError("COMMISSIONING_CASE_INVALID", "Decimal inválido", path=path) from error
    if not number.is_finite():
        _error("COMMISSIONING_CASE_INVALID", "Decimal no finito", path)
    return number


def _fmt(value: Decimal | float, places: int = 6) -> str:
    number = value if isinstance(value, Decimal) else Decimal(str(value))
    text = format(number.quantize(Decimal(1).scaleb(-places)), "f")
    return text.rstrip("0").rstrip(".") if "." in text else (text or "0")


def validate_protocol(document: dict[str, Any], *, validate_integrity: bool = True) -> None:
    if not isinstance(document, dict) or document.get("schema_version") != SCHEMA_COMMISSIONING:
        _error("COMMISSIONING_SCHEMA_UNSUPPORTED", "Contrato de puesta en marcha no admitido", "/schema_version")
    if validate_integrity:
        for key in ("record_id", "revision", "status", "created_by", "created_at", "provenance"):
            if key not in document:
                _error("COMMISSIONING_CASE_INVALID", f"Campo requerido: {key}", f"/{key}")
        if not verify_document(document):
            _error("COMMISSIONING_EVIDENCE_MISSING", "El hash del protocolo no coincide", "/content_hash")
    protocol = document.get("protocol")
    if not isinstance(protocol, dict):
        _error("COMMISSIONING_CASE_INVALID", "Bloque protocol requerido", "/protocol")
    if protocol.get("protocol_id") != document.get("record_id"):
        _error("COMMISSIONING_CASE_INVALID", "protocol_id debe coincidir con record_id", "/protocol/protocol_id")
    if protocol.get("mode") != "virtual":
        _error("COMMISSIONING_PHYSICAL_UNAUTHORIZED", "Solo se autoriza ejecución virtual", "/protocol/mode")
    if protocol.get("safety") != "sin_energizacion":
        _error("COMMISSIONING_PHYSICAL_UNAUTHORIZED", "Debe declararse sin energización", "/protocol/safety")
    for key in ("project_id", "installation_id", "objective"):
        if not isinstance(protocol.get(key), str) or not protocol.get(key):
            _error("COMMISSIONING_CASE_INVALID", f"protocol.{key} requerido", f"/protocol/{key}")
    if not isinstance(protocol.get("scope"), dict):
        _error("COMMISSIONING_CASE_INVALID", "Alcance requerido", "/protocol/scope")
    if not isinstance(protocol.get("roles"), list) or not protocol.get("roles"):
        _error("COMMISSIONING_CASE_INVALID", "Roles requeridos", "/protocol/roles")
    preconditions = document.get("preconditions")
    if not isinstance(preconditions, list):
        _error("COMMISSIONING_CASE_INVALID", "preconditions debe ser lista", "/preconditions")
    for index, item in enumerate(preconditions):
        if item.get("kind") not in {"record_approved", "project"}:
            _error("COMMISSIONING_CASE_INVALID", "Precondición no admitida", f"/preconditions/{index}/kind")
        if item.get("kind") == "record_approved" and (not item.get("record_type") or not item.get("record_id")):
            _error("COMMISSIONING_CASE_INVALID", "Precondición sin referencia", f"/preconditions/{index}")
    cases = document.get("cases")
    if not isinstance(cases, list) or not cases:
        _error("COMMISSIONING_CASE_INVALID", "Se requiere al menos un caso", "/cases")
    case_ids = set()
    for index, case in enumerate(cases):
        case_id = case.get("case_id")
        if not isinstance(case_id, str) or not case_id or case_id in case_ids:
            _error("COMMISSIONING_CASE_INVALID", "case_id duplicado o inválido", f"/cases/{index}/case_id")
        case_ids.add(case_id)
        if not isinstance(case.get("scenario_ref"), dict) or not case["scenario_ref"].get("id"):
            _error("COMMISSIONING_CASE_INVALID", "Escenario requerido", f"/cases/{index}/scenario_ref")
        expected = case.get("expected")
        if not isinstance(expected, dict) or "value" not in expected or not expected.get("unit") or "tolerance" not in expected:
            _error("COMMISSIONING_CASE_INVALID", "Expectativa o tolerancia ausente", f"/cases/{index}/expected")
        try:
            tolerance = _dec(expected["tolerance"], f"/cases/{index}/expected/tolerance")
            if tolerance < 0:
                raise ValueError
        except (InvalidOperation, ValueError, EngineeringError):
            _error("COMMISSIONING_CASE_INVALID", "Tolerancia inválida", f"/cases/{index}/expected/tolerance")
        if expected.get("metric") not in METRICS | CORE_METRICS:
            _error("COMMISSIONING_CASE_INVALID", "Métrica no admitida", f"/cases/{index}/expected/metric")
        if not isinstance(case.get("abort_conditions"), list) or not case.get("abort_conditions"):
            _error("COMMISSIONING_CASE_INVALID", "Condiciones de aborto requeridas", f"/cases/{index}/abort_conditions")
        if not isinstance(case.get("evidence_required"), list) or not case.get("evidence_required"):
            _error("COMMISSIONING_CASE_INVALID", "Evidencia mínima requerida", f"/cases/{index}/evidence_required")
        simulation = case.get("simulation")
        if not isinstance(simulation, dict):
            _error("COMMISSIONING_CASE_INVALID", "Simulación declarada requerida", f"/cases/{index}/simulation")
        if simulation.get("model", "first_order") not in {"first_order", "core_family"}:
            _error("COMMISSIONING_CASE_INVALID", "Modelo de simulación no admitido", f"/cases/{index}/simulation/model")
        metric = str(expected["metric"])
        if simulation.get("model", "first_order") == "core_family":
            if metric not in CORE_METRICS:
                _error("COMMISSIONING_METRIC_INVALID", "El núcleo exige una métrica de cantidad B7/B9", f"/cases/{index}/expected/metric")
            quantity = metric.split("_", 1)[1]
            if expected["unit"] != CORE_QUANTITY_UNITS[quantity]:
                _error(
                    "COMMISSIONING_UNIT_INVALID",
                    f"Unidad esperada {CORE_QUANTITY_UNITS[quantity]} para {quantity}",
                    f"/cases/{index}/expected/unit",
                )
        else:
            if metric not in METRICS:
                _error("COMMISSIONING_METRIC_INVALID", "La ruta sintética exige una métrica de salida", f"/cases/{index}/expected/metric")
            if not isinstance(expected["unit"], str) or not expected["unit"].strip():
                _error("COMMISSIONING_UNIT_INVALID", "Unidad declarada requerida", f"/cases/{index}/expected/unit")
        for abort_index, condition in enumerate(case["abort_conditions"]):
            if not isinstance(condition, dict) or condition.get("op") != "gt":
                _error("COMMISSIONING_CASE_INVALID", "Condición de aborto no admitida", f"/cases/{index}/abort_conditions/{abort_index}")
            _dec(condition.get("value", "0"), f"/cases/{index}/abort_conditions/{abort_index}/value")
            if simulation.get("model", "first_order") == "core_family" and condition.get("quantity") not in CORE_QUANTITIES:
                _error("COMMISSIONING_CASE_INVALID", "Cantidad de aborto desconocida", f"/cases/{index}/abort_conditions/{abort_index}/quantity")
        for key in ("duration_ms", "sample_period_ms"):
            if key not in simulation:
                _error("COMMISSIONING_CASE_INVALID", f"Simulación sin {key}", f"/cases/{index}/simulation/{key}")
        if simulation.get("model", "first_order") == "core_family":
            if not simulation.get("family") or not simulation.get("variant"):
                _error("COMMISSIONING_CASE_INVALID", "Familia y variante B7/B9 requeridas", f"/cases/{index}/simulation")
            continue
        for key in ("gain", "tau_s"):
            if key not in simulation:
                _error("COMMISSIONING_CASE_INVALID", f"Simulación sin {key}", f"/cases/{index}/simulation/{key}")
        if _dec(simulation["tau_s"], f"/cases/{index}/simulation/tau_s") <= 0:
            _error("COMMISSIONING_CASE_INVALID", "tau_s debe ser positivo", f"/cases/{index}/simulation/tau_s")
        if int(simulation["duration_ms"]) <= 0 or int(simulation["sample_period_ms"]) <= 0:
            _error("COMMISSIONING_CASE_INVALID", "Tiempos positivos requeridos", f"/cases/{index}/simulation")
        for fault_index, fault in enumerate(simulation.get("faults", [])):
            if fault.get("fault") not in {"sensor_loss", "actuator_loss", "output_bias"}:
                _error("COMMISSIONING_CASE_INVALID", "Falla no admitida", f"/cases/{index}/simulation/faults/{fault_index}/fault")


def _sample_times(duration_ms: int, dt_ms: int) -> list[int]:
    """Sample instants ``0..duration_ms`` including a final partial step.

    The horizon is exactly ``duration_ms``: no advance is performed after the
    last sample, and a duration that is not a multiple of ``dt_ms`` ends with
    one partial interval instead of being truncated.
    """
    times = list(range(0, duration_ms, dt_ms))
    if not times or times[-1] != duration_ms:
        times.append(duration_ms)
    return times


def _decision_rule(unit: str) -> dict[str, Any]:
    return {
        "rule": "|observado - esperado| <= tolerancia",
        "tolerance_unit": unit,
        "guard_band": "ninguna",
        "confidence": None,
        "limitations": [
            "tolerancia_declarada_sin_incertidumbre",
            "sin_regla_normativa_de_aceptacion_metrologica",
        ],
    }


def _run_core_case(case: dict[str, Any], seed: int) -> dict[str, Any]:
    try:
        import controlcore_core
    except ImportError as error:  # pragma: no cover - environment
        raise EngineeringError("COMMISSIONING_CORE_UNAVAILABLE", "Simulador B7/B9 no disponible") from error
    simulation = case["simulation"]
    runtime = controlcore_core.Runtime()
    selection = runtime.family_select(
        simulation["family"], simulation["variant"], f"b46-{case['case_id']}", 3,
        "B46 virtual commissioning", "B46-VIRTUAL",
    )
    if selection.get("accepted") == "false" and selection.get("rejection") != "values did not change":
        _error("COMMISSIONING_CASE_INVALID", f"Familia no seleccionable: {selection.get('rejection')}")
    commands = sorted(simulation.get("commands", []), key=lambda item: int(item.get("at_ms", 0)))
    faults = sorted(simulation.get("faults", []), key=lambda item: int(item.get("at_ms", 0)))
    speed_points = sorted(simulation.get("speed_rpm", []), key=lambda item: int(item.get("at_ms", 0)))
    torque_points = sorted(simulation.get("torque_nm", []), key=lambda item: int(item.get("at_ms", 0)))
    duration = int(simulation["duration_ms"])
    dt = int(simulation["sample_period_ms"])
    times = _sample_times(duration, dt)
    command_index = fault_index = speed_index = torque_index = 0
    trace = []
    values: dict[str, list[Decimal]] = {name: [] for name in CORE_QUANTITIES}
    abort = ""
    abort_detail: dict[str, Any] | None = None
    final_state = ""
    for position, step in enumerate(times):
        while command_index < len(commands) and int(commands[command_index].get("at_ms", 0)) <= step:
            command = commands[command_index]
            result = runtime.family_command(command.get("type", "enable"), float(command.get("reference_rpm", 0)))
            if result.get("accepted") != "true":
                abort = f"command rejected: {command.get('type')}"
                abort_detail = {"reason": "command_rejected", "command": command.get("type"), "t_ms": step, "state": final_state}
            command_index += 1
        if abort:
            break
        while speed_index < len(speed_points) and int(speed_points[speed_index].get("at_ms", 0)) <= step:
            runtime.family_set_speed(float(speed_points[speed_index].get("value", 0)))
            speed_index += 1
        while torque_index < len(torque_points) and int(torque_points[torque_index].get("at_ms", 0)) <= step:
            runtime.family_set_torque(float(torque_points[torque_index].get("value", 0)))
            torque_index += 1
        while fault_index < len(faults) and int(faults[fault_index].get("at_ms", 0)) <= step:
            fault = faults[fault_index]
            runtime.family_inject_fault(fault["fault"], bool(fault.get("active", True)))
            fault_index += 1
        snapshot = runtime.family_snapshot()
        final_state = snapshot.get("state", "")
        sample = {"t_ms": step, "state": final_state}
        for name in CORE_QUANTITIES:
            value = _dec(snapshot.get(name, "0"))
            values[name].append(value)
            sample[name] = _fmt(value)
        sample["protection_trip"] = snapshot.get("protection_trip", "false") == "true"
        trace.append(sample)
        for condition in case.get("abort_conditions", []):
            quantity = condition.get("quantity")
            if quantity in values and values[quantity] and condition.get("op") == "gt" and values[quantity][-1] > _dec(condition.get("value", "0")):
                abort = f"abort: {quantity} > {condition.get('value')}"
                abort_detail = {
                    "reason": "abort_condition", "quantity": quantity, "op": "gt",
                    "limit": str(condition.get("value")), "observed": _fmt(values[quantity][-1]),
                    "t_ms": step, "state": final_state,
                }
                break
        if abort:
            break
        if position + 1 < len(times):
            advance = times[position + 1] - step
            if advance > 0:
                runtime.family_advance_ms(advance)
    expected = case["expected"]
    metric = expected["metric"]
    prefix, quantity = metric.split("_", 1)
    if quantity not in values:
        _error("COMMISSIONING_CASE_INVALID", "Métrica sin cantidad asociada", f"/cases/{case['case_id']}/expected/metric")
    series = values[quantity]
    if not series:
        value = None
    elif prefix == "peak":
        value = max(series)
    else:
        value = series[-1]
    expected_value = _dec(expected["value"])
    tolerance = _dec(expected["tolerance"])
    if abort or value is None:
        status = "inconclusive"
    elif abs(value - expected_value) <= tolerance:
        status = "pass"
    else:
        status = "fail"
    evidence_bytes = canonical_json({"case_id": case["case_id"], "seed": seed, "trace": trace}).encode("utf-8")
    digest = hashlib.sha256(evidence_bytes).hexdigest()
    evidence = {
        "evidence_id": f"ev-{case['case_id']}-{digest[:12]}", "kind": "trace",
        "ref": f"artifact:sha256:{digest}", "sha256": f"sha256:{digest}",
        "bytes": len(evidence_bytes), "captured_at": now_iso(),
        "source": "ControlCore B7/B9 core simulator", "immutable": True,
    }
    return {
        "case_id": case["case_id"], "status": status,
        "observed": {"value": None if value is None else _fmt(value), "unit": expected["unit"], "data_class": "simulado"},
        "expected": {"value": _fmt(expected_value), "unit": expected["unit"], "tolerance": _fmt(tolerance)},
        "deviation": None if value is None else _fmt(value - expected_value), "evidence_refs": [evidence["evidence_id"]],
        "evidence": evidence, "abort": abort, "abort_detail": abort_detail,
        "data_mode": "simulado", "trace_samples": len(trace),
        "trace_complete": abort == "", "final_state": final_state,
        "horizon_ms": duration, "last_sample_ms": trace[-1]["t_ms"] if trace else None,
        "decision": _decision_rule(expected["unit"]), "simulation_model": "core_family",
    }


def _run_case(case: dict[str, Any], seed: int) -> dict[str, Any]:
    simulation = case["simulation"]
    if simulation.get("model") == "core_family":
        return _run_core_case(case, seed)
    gain = _dec(simulation["gain"])
    tau = _dec(simulation["tau_s"])
    dt_ms = int(simulation["sample_period_ms"])
    duration_ms = int(simulation["duration_ms"])
    times = _sample_times(duration_ms, dt_ms)
    output = _dec(simulation.get("initial_output", "0"))
    inputs = sorted(simulation.get("inputs", []), key=lambda item: int(item.get("at_ms", 0)))
    faults = sorted(simulation.get("faults", []), key=lambda item: int(item.get("at_ms", 0)))
    noise_sigma = float(simulation.get("noise_sigma", "0") or 0)
    rng = random.Random(seed)
    trace = []
    observed = []
    input_value = Decimal(0)
    input_index = 0
    fault_active = {"sensor_loss": False, "actuator_loss": False, "output_bias": Decimal(0)}
    fault_index = 0
    abort = ""
    abort_detail: dict[str, Any] | None = None
    for position, step in enumerate(times):
        while input_index < len(inputs) and int(inputs[input_index].get("at_ms", 0)) <= step:
            input_value = _dec(inputs[input_index].get("value", "0"))
            input_index += 1
        while fault_index < len(faults) and int(faults[fault_index].get("at_ms", 0)) <= step:
            fault = faults[fault_index]
            active = bool(fault.get("active", True))
            if fault["fault"] == "sensor_loss":
                fault_active["sensor_loss"] = active
            elif fault["fault"] == "actuator_loss":
                fault_active["actuator_loss"] = active
            elif fault["fault"] == "output_bias":
                fault_active["output_bias"] = _dec(fault.get("bias", "0")) if active else Decimal(0)
            fault_index += 1
        effective_input = Decimal(0) if fault_active["actuator_loss"] else input_value
        measured = output
        if fault_active["sensor_loss"]:
            measured = Decimal(0)
        measured += fault_active["output_bias"]
        if noise_sigma:
            measured += Decimal(str(rng.gauss(0, noise_sigma)))
        trace.append({"t_ms": step, "input": _fmt(effective_input), "output": _fmt(measured)})
        observed.append(measured)
        for condition in case.get("abort_conditions", []):
            if condition.get("op") == "gt" and measured > _dec(condition.get("value", "0")):
                abort = f"abort: output > {condition.get('value')}"
                abort_detail = {
                    "reason": "abort_condition", "quantity": "output", "op": "gt",
                    "limit": str(condition.get("value")), "observed": _fmt(measured),
                    "t_ms": step, "state": f"output={_fmt(output)}",
                }
                break
        if abort:
            break
        if position + 1 < len(times):
            dt_s = Decimal(times[position + 1] - step) / Decimal(1000)
            steady = gain * effective_input
            factor = Decimal(str(math.exp(-float(dt_s / tau))))
            output = steady + (output - steady) * factor
    expected = case["expected"]
    metric = expected.get("metric", "final_output")
    if metric == "final_output":
        value = observed[-1]
    elif metric == "peak_output":
        value = max(observed)
    elif metric == "mean_output":
        value = sum(observed) / len(observed)
    else:
        value = (sum(item * item for item in observed) / len(observed)).sqrt()
    evidence_bytes = canonical_json({"case_id": case["case_id"], "seed": seed, "trace": trace}).encode("utf-8")
    digest = hashlib.sha256(evidence_bytes).hexdigest()
    evidence = {
        "evidence_id": f"ev-{case['case_id']}-{digest[:12]}",
        "kind": "trace",
        "ref": f"artifact:sha256:{digest}",
        "sha256": f"sha256:{digest}",
        "bytes": len(evidence_bytes),
        "captured_at": now_iso(),
        "source": "B46 virtual runner",
        "immutable": True,
    }
    expected_value = _dec(expected["value"])
    tolerance = _dec(expected["tolerance"])
    deviation = value - expected_value
    if abort:
        status = "inconclusive"
    elif abs(deviation) <= tolerance:
        status = "pass"
    else:
        status = "fail"
    return {
        "case_id": case["case_id"],
        "status": status,
        "observed": {"value": _fmt(value), "unit": expected["unit"], "data_class": "simulado"},
        "expected": {"value": _fmt(expected_value), "unit": expected["unit"], "tolerance": _fmt(tolerance)},
        "deviation": _fmt(deviation),
        "evidence_refs": [evidence["evidence_id"]],
        "evidence": evidence,
        "abort": abort,
        "abort_detail": abort_detail,
        "data_mode": "simulado",
        "trace_samples": len(trace),
        "trace_complete": abort == "",
        "final_state": f"output={_fmt(output)}",
        "horizon_ms": duration_ms,
        "last_sample_ms": trace[-1]["t_ms"] if trace else None,
        "decision": _decision_rule(expected["unit"]),
    }


def execute_protocol(document: dict[str, Any], *, seed: int, precondition_status: dict[str, bool], run_id: str) -> dict[str, Any]:
    validate_protocol(document)
    if not all(precondition_status.values()):
        failed = [key for key, value in precondition_status.items() if not value]
        results = [{
            "case_id": case["case_id"], "status": "not_run", "reason": f"precondición no cumplida: {failed[0]}",
            "observed": None, "expected": case["expected"], "deviation": None, "evidence_refs": [],
        } for case in document["cases"]]
        return {
            "run_id": run_id,
            "protocol_id": document["record_id"],
            "status": "not_run",
            "seed": seed,
            "clock_domain": "simulated",
            "data_mode": "simulado",
            "results": results,
            "verdict": {"status": "inconclusive", "reason": "precondiciones no cumplidas", "cases": len(results)},
            "evidence": [],
            "coverage": {"total": len(results), "run": 0, "pass": 0, "fail": 0},
        }
    results = [_run_case(case, seed) for case in document["cases"]]
    evidence = [result["evidence"] for result in results if result.get("evidence")]
    statuses = {result["status"] for result in results}
    if statuses == {"pass"}:
        verdict = "pass"
    elif "fail" in statuses:
        verdict = "fail"
    else:
        verdict = "inconclusive"
    return {
        "run_id": run_id,
        "protocol_id": document["record_id"],
        "status": verdict,
        "seed": seed,
        "clock_domain": "simulated",
        "data_mode": "simulado",
        "started_at": now_iso(),
        "ended_at": now_iso(),
        "results": results,
        "verdict": {"status": verdict, "reason": "", "cases": len(results)},
        "evidence": evidence,
        "coverage": {
            "total": len(results),
            "run": sum(1 for result in results if result["status"] != "not_run"),
            "pass": sum(1 for result in results if result["status"] == "pass"),
            "fail": sum(1 for result in results if result["status"] == "fail"),
        },
    }


def new_protocol_document(*, protocol: dict[str, Any], preconditions: list[dict[str, Any]], cases: list[dict[str, Any]], actor: str) -> dict[str, Any]:
    if protocol.get("mode") not in {None, "virtual"}:
        _error("COMMISSIONING_PHYSICAL_UNAUTHORIZED", "Ejecución física no autorizada", "/protocol/mode")
    if protocol.get("safety") not in {None, "sin_energizacion"}:
        _error("COMMISSIONING_PHYSICAL_UNAUTHORIZED", "Debe declararse sin energización", "/protocol/safety")
    protocol_id = protocol.get("protocol_id") or f"prt-{protocol.get('project_id', 'project')}"
    document = {
        "schema_version": SCHEMA_COMMISSIONING,
        "record_id": protocol_id,
        "revision": 1,
        "content_hash": "",
        "previous_revision": None,
        "status": "borrador",
        "created_at": now_iso(),
        "created_by": actor,
        "approved_by": None,
        "approved_at": None,
        "protocol": {
            **protocol,
            "protocol_id": protocol_id,
            "mode": "virtual",
            "safety": "sin_energizacion",
            "status": "borrador",
        },
        "preconditions": preconditions,
        "cases": cases,
        "execution": {},
        "results": [],
        "verdict": {},
        "evidence": [],
        "provenance": {"origin": "humano", "tool": None, "source_refs": []},
        "integrity": {"algorithm": "SHA-256", "digest": ""},
    }
    return seal_document(document)
