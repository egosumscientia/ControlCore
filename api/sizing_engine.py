"""Deterministic electromechanical sizing for B42.

Only declared inputs are used. Every calculation carries a formula reference,
unit, data class and validity. No manufacturer value is inferred. The engine is
independent from the control core and from PostgreSQL.
"""

from __future__ import annotations

import copy
import math
from decimal import Decimal, InvalidOperation
from typing import Any

from decimal_guard import ensure_representable, format_decimal
from engineering_contract import (
    B22_ALTERNATIVES,
    B22_CATALOG,
    EngineeringError,
    SCHEMA_SIZING,
    content_hash,
    now_iso,
    seal_document,
    verify_document,
)

METHOD_VERSION = "controlcore.sizing.method/1"
FORMULA_PREFIX = "controlcore.sizing.formula"
UNITS = {
    "torque": "N*m", "speed": "rad/s", "inertia": "kg*m2", "power": "W",
    "energy": "J", "time": "s", "temperature": "C", "ratio": "1",
    "efficiency": "1", "voltage": "V", "current": "A", "temperature_rise": "K",
    "resistance": "ohm", "torque_constant": "N*m/A",
}
# F05: copper-loss convention per declared motor family. The declared
# winding resistance is the one seen by the current used with the torque
# constant: armature resistance for dc, line-to-line resistance for bldc
# (two phases conducting) and per-phase resistance for pmsm in the
# amplitude-invariant dq frame (P_cu = 1.5 R i_q^2 with i_d = 0).
COPPER_LOSS_FACTORS = {"dc": Decimal(1), "bldc": Decimal(1), "pmsm": Decimal("1.5")}
MOTOR_FAMILIES = frozenset({"dc", "bldc", "pmsm", "induction", "synchronous", "stepper", "srm"})
_STANDSTILL_FIELDS = (
    "winding_resistance_ohm", "torque_constant_nm_per_a",
    "stator_resistance_ohm", "rotor_resistance_ohm",
    "magnetizing_inductance_h", "rotor_inductance_h", "rotor_flux_wb",
    "field_resistance_ohm", "field_current_a", "phase_resistance_ohm",
    "holding_current_a", "holding_torque_nm", "energized_phases",
    "minimum_inductance_h", "maximum_inductance_h",
    "saturation_current_a", "rotor_teeth", "maximum_current_a", "pole_pairs",
)
_FAMILY_FIELDS = {
    "dc": ("winding_resistance_ohm", "torque_constant_nm_per_a"),
    "bldc": ("winding_resistance_ohm", "torque_constant_nm_per_a"),
    "pmsm": ("winding_resistance_ohm", "torque_constant_nm_per_a"),
    "induction": ("stator_resistance_ohm", "rotor_resistance_ohm",
                  "magnetizing_inductance_h", "rotor_inductance_h",
                  "rotor_flux_wb", "pole_pairs"),
    "synchronous": ("stator_resistance_ohm", "field_resistance_ohm",
                    "magnetizing_inductance_h", "field_current_a", "pole_pairs"),
    "stepper": ("phase_resistance_ohm", "holding_current_a",
                "holding_torque_nm", "energized_phases"),
    "srm": ("phase_resistance_ohm", "minimum_inductance_h",
            "maximum_inductance_h", "saturation_current_a", "rotor_teeth",
            "maximum_current_a", "energized_phases"),
}
REQUIRED_INPUTS = {
    "load.static_torque_nm": ("N*m", "torque"),
    "load.friction_torque_nm": ("N*m", "torque"),
    "load.inertia_kg_m2": ("kg*m2", "inertia"),
    "load.motor_inertia_kg_m2": ("kg*m2", "inertia"),
    "transmission.ratio": ("1", "ratio"),
    "transmission.efficiency": ("1", "efficiency"),
    "motion.initial_speed_rad_s": ("rad/s", "speed"),
    "motion.final_speed_rad_s": ("rad/s", "speed"),
    "motion.acceleration_time_s": ("s", "time"),
}


def _error(code: str, message: str, path: str = "") -> None:
    raise EngineeringError(code, message, path=path)


def _decimal(value: Any, path: str) -> Decimal:
    if not isinstance(value, str):
        _error("SIZING_UNIT_MISSING", "Se requiere cadena decimal con unidad", path)
    try:
        number = Decimal(value)
    except InvalidOperation as error:
        raise EngineeringError("SIZING_VALUE_INVALID", "Decimal inválido", path=path) from error
    if not number.is_finite():
        _error("SIZING_VALUE_INVALID", "Decimal no finito", path)
    ensure_representable(number, code="SIZING_VALUE_INVALID", path=path)
    return number


def _value_object(obj: Any, path: str) -> Decimal:
    if not isinstance(obj, dict):
        _error("SIZING_VALUE_INVALID", "Se requiere objeto de valor", path)
    if not obj.get("unit"):
        _error("SIZING_UNIT_MISSING", "Valor sin unidad", path)
    if obj.get("data_class") not in {"declarado", "calculado", "simulado", "estimado", "medido", "seleccionado"}:
        _error("SIZING_VALUE_INVALID", "Clase de dato inválida", f"{path}/data_class")
    if not obj.get("source_ref"):
        _error("SIZING_INPUT_UNSOURCED", "Entrada sin fuente declarada", f"{path}/source_ref")
    return _decimal(obj.get("value"), f"{path}/value")


def _nested(inputs: dict[str, Any], key: str) -> dict[str, Any]:
    group, field = key.split(".")
    if not isinstance(inputs.get(group), dict) or field not in inputs[group]:
        _error("SIZING_INPUT_MISSING", f"Entrada requerida: {key}", f"/inputs/{group}/{field}")
    return inputs[group][field]


def _text(number: Decimal, places: int = 6) -> str:
    return format_decimal(number, code="SIZING_VALUE_INVALID", places=places)


def result(value: Decimal, unit: str, *, validity: str = "nominal") -> dict[str, Any]:
    return {"value": _text(value), "unit": unit, "data_class": "calculado", "validity": validity}


def _calc(calc_id: str, value: Decimal, unit: str, inputs: dict[str, str], *, validity: str = "nominal", version: int = 1) -> dict[str, Any]:
    return {
        "calc_id": calc_id,
        "formula_ref": f"{FORMULA_PREFIX}/{calc_id}@{version}",
        "inputs": inputs,
        "value": _text(value),
        "unit": unit,
        "data_class": "calculado",
        "validity": validity,
    }


def validate_sizing(document: dict[str, Any], *, project: dict[str, Any] | None = None, validate_integrity: bool = True) -> None:
    if not isinstance(document, dict) or document.get("schema_version") != SCHEMA_SIZING:
        _error("SIZING_SCHEMA_UNSUPPORTED", "Contrato de dimensionamiento no admitido", "/schema_version")
    if validate_integrity:
        for key in ("record_id", "revision", "status", "created_by", "created_at", "provenance"):
            if key not in document:
                _error("SIZING_SCHEMA_INVALID", f"Campo requerido: {key}", f"/{key}")
        if not verify_document(document):
            _error("SIZING_INTEGRITY_MISMATCH", "El hash del estudio no coincide", "/content_hash")
    study = document.get("study")
    if not isinstance(study, dict):
        _error("SIZING_SCHEMA_INVALID", "Bloque study requerido", "/study")
    if study.get("study_id") != document.get("record_id"):
        _error("SIZING_SCHEMA_INVALID", "study_id debe coincidir con record_id", "/study/study_id")
    for key in ("project_id", "installation_id", "asset_id", "purpose", "status"):
        if not isinstance(study.get(key), str) or not study.get(key):
            _error("SIZING_SCHEMA_INVALID", f"study.{key} requerido", f"/study/{key}")
    if study.get("method_version") != METHOD_VERSION:
        _error("SIZING_METHOD_UNSUPPORTED", "Versión de método no admitida", "/study/method_version")
    if project is not None:
        if study["project_id"] != project.get("record_id"):
            _error("SIZING_PROJECT_MISMATCH", "El estudio no pertenece al proyecto", "/study/project_id")
        installation_ids = {item["installation_id"] for item in project.get("installations", [])}
        asset_ids = {item["asset_id"] for item in project.get("assets", [])}
        if study["installation_id"] not in installation_ids:
            _error("SIZING_REFERENCE_MISSING", "Instalación inexistente en el proyecto", "/study/installation_id")
        if study["asset_id"] not in asset_ids:
            _error("SIZING_REFERENCE_MISSING", "Equipo inexistente en el proyecto", "/study/asset_id")
    inputs = document.get("inputs")
    if not isinstance(inputs, dict):
        _error("SIZING_SCHEMA_INVALID", "Bloque inputs requerido", "/inputs")
    for key, (unit, _kind) in REQUIRED_INPUTS.items():
        obj = _nested(inputs, key)
        _value_object(obj, f"/inputs/{key.replace('.', '/')}")
        if obj.get("unit") != unit:
            _error("SIZING_UNIT_INVALID", f"Unidad esperada {unit}", f"/inputs/{key.replace('.', '/')}/unit")
    for key in ("load.inertia_kg_m2", "load.motor_inertia_kg_m2"):
        value = _value_object(_nested(inputs, key), f"/inputs/{key.replace('.', '/')}")
        if value < 0:
            _error("SIZING_VALUE_INVALID", "La inercia no puede ser negativa", f"/inputs/{key.replace('.', '/')}")
    ratio = _value_object(_nested(inputs, "transmission.ratio"), "/inputs/transmission/ratio")
    if ratio <= 0:
        _error("SIZING_VALUE_INVALID", "La relación de transmisión debe ser positiva", "/inputs/transmission/ratio")
    efficiency = _value_object(_nested(inputs, "transmission.efficiency"), "/inputs/transmission/efficiency")
    if not Decimal(0) < efficiency <= Decimal(1):
        _error("SIZING_VALUE_INVALID", "Eficiencia fuera de (0,1]", "/inputs/transmission/efficiency")
    acceleration_time = _value_object(_nested(inputs, "motion.acceleration_time_s"), "/inputs/motion/acceleration_time_s")
    if acceleration_time <= 0:
        _error("SIZING_VALUE_INVALID", "Tiempo de aceleración positivo requerido", "/inputs/motion/acceleration_time_s")

    cycle = inputs.get("cycle")
    if not isinstance(cycle, dict) or not isinstance(cycle.get("segments"), list) or not cycle["segments"]:
        _error("SIZING_SCHEMA_INVALID", "Ciclo de trabajo requerido", "/inputs/cycle/segments")
    durations: list[Decimal] = []
    for index, segment in enumerate(cycle["segments"]):
        if not isinstance(segment, dict):
            _error("SIZING_SCHEMA_INVALID", "Segmento de ciclo inválido", f"/inputs/cycle/segments/{index}")
        duration = _value_object(segment.get("duration_s"), f"/inputs/cycle/segments/{index}/duration_s")
        if duration <= 0:
            _error("SIZING_VALUE_INVALID", "Duración positiva requerida", f"/inputs/cycle/segments/{index}/duration_s")
        if segment.get("duration_s", {}).get("unit") != "s":
            _error("SIZING_UNIT_INVALID", "Unidad esperada s", f"/inputs/cycle/segments/{index}/duration_s/unit")
        if segment.get("speed_rad_s", {}).get("unit") != "rad/s":
            _error("SIZING_UNIT_INVALID", "Unidad esperada rad/s", f"/inputs/cycle/segments/{index}/speed_rad_s/unit")
        if segment.get("torque_nm", {}).get("unit") != "N*m":
            _error("SIZING_UNIT_INVALID", "Unidad esperada N*m", f"/inputs/cycle/segments/{index}/torque_nm/unit")
        durations.append(duration)
        _value_object(segment.get("speed_rad_s"), f"/inputs/cycle/segments/{index}/speed_rad_s")
        _value_object(segment.get("torque_nm"), f"/inputs/cycle/segments/{index}/torque_nm")
    if sum(durations) <= 0:
        _error("SIZING_VALUE_INVALID", "Ciclo vacío", "/inputs/cycle/segments")

    for key in ("thermal", "braking", "environment", "supply", "limits"):
        if key in inputs and inputs[key] is not None and not isinstance(inputs[key], dict):
            _error("SIZING_SCHEMA_INVALID", f"Bloque {key} debe ser objeto", f"/inputs/{key}")

    thermal = inputs.get("thermal")
    if isinstance(thermal, dict) and thermal:
        _thermal_value(thermal, "resistance_k_per_w", "K/W")
        _thermal_value(thermal, "time_constant_s", "s")
        motor_efficiency = _thermal_value(thermal, "motor_efficiency", "1")
        if not Decimal(0) < motor_efficiency <= Decimal(1):
            _error("SIZING_VALUE_INVALID", "Eficiencia fuera de (0,1]", "/inputs/thermal/motor_efficiency")
        if thermal.get("standstill_excitation", "auto") not in {"auto", "energizado", "desenergizado"}:
            _error("SIZING_VALUE_INVALID", "Modo de excitación en reposo inválido", "/inputs/thermal/standstill_excitation")
        if "motor_family" in thermal and thermal["motor_family"] not in MOTOR_FAMILIES:
            _error("SIZING_VALUE_INVALID", "Familia de motor no admitida", "/inputs/thermal/motor_family")
        _standstill_copper_model(thermal)

    braking = inputs.get("braking")
    if isinstance(braking, dict):
        if "torque_nm" in braking:
            torque = _value_object(braking["torque_nm"], "/inputs/braking/torque_nm")
            if braking["torque_nm"].get("unit") != "N*m":
                _error("SIZING_UNIT_INVALID", "Unidad esperada N*m", "/inputs/braking/torque_nm/unit")
            if torque <= 0:
                _error("SIZING_VALUE_INVALID", "Par de frenado positivo requerido", "/inputs/braking/torque_nm")
        for key in ("initial_speed_rad_s", "final_speed_rad_s"):
            if key in braking:
                _value_object(braking[key], f"/inputs/braking/{key}")
                if braking[key].get("unit") != "rad/s":
                    _error("SIZING_UNIT_INVALID", "Unidad esperada rad/s", f"/inputs/braking/{key}/unit")

    limits = inputs.get("limits")
    if isinstance(limits, dict):
        expected_units = {
            "max_speed_rad_s": "rad/s", "max_torque_nm": "N*m",
            "max_power_w": "W", "max_ambient_temperature_c": "C",
        }
        for key, unit in expected_units.items():
            if key in limits:
                value = _value_object(limits[key], f"/inputs/limits/{key}")
                if limits[key].get("unit") != unit:
                    _error("SIZING_UNIT_INVALID", f"Unidad esperada {unit}", f"/inputs/limits/{key}/unit")
                if key != "max_ambient_temperature_c" and value < 0:
                    _error("SIZING_VALUE_INVALID", "Límite no negativo requerido", f"/inputs/limits/{key}")

    environment = inputs.get("environment")
    if isinstance(environment, dict):
        for key, unit in (("ambient_temperature_c", "C"), ("altitude_m", "m")):
            if key in environment:
                _value_object(environment[key], f"/inputs/environment/{key}")
                if environment[key].get("unit") != unit:
                    _error("SIZING_UNIT_INVALID", f"Unidad esperada {unit}", f"/inputs/environment/{key}/unit")

    supply = inputs.get("supply")
    if isinstance(supply, dict) and "voltage_v" in supply:
        voltage = _value_object(supply["voltage_v"], "/inputs/supply/voltage_v")
        if supply["voltage_v"].get("unit") != "V":
            _error("SIZING_UNIT_INVALID", "Unidad esperada V", "/inputs/supply/voltage_v/unit")
        if voltage <= 0:
            _error("SIZING_VALUE_INVALID", "Tensión de alimentación positiva requerida", "/inputs/supply/voltage_v")

    candidates = inputs.get("catalog_candidates")
    if candidates is not None:
        if not isinstance(candidates, list) or any(not isinstance(item, str) for item in candidates):
            _error("SIZING_SCHEMA_INVALID", "catalog_candidates debe ser lista de textos", "/inputs/catalog_candidates")
    _declared_correlations(inputs)
    for path in SENSITIVITY_RELEVANT:
        group, field = path.split(".")
        _input_uncertainty(inputs[group][field], path)

    selection = document.get("selection")
    if selection is not None and not isinstance(selection, dict):
        _error("SIZING_SCHEMA_INVALID", "selection debe ser objeto", "/selection")
    if isinstance(selection, dict) and selection.get("components"):
        if not isinstance(selection["components"], list):
            _error("SIZING_SCHEMA_INVALID", "selection.components debe ser lista", "/selection/components")
        for index, component in enumerate(selection["components"]):
            if not isinstance(component, dict) or not isinstance(component.get("catalog_ref"), dict):
                _error("SIZING_SCHEMA_INVALID", "Componente de selección inválido", f"/selection/components/{index}")
            ref = component.get("catalog_ref", {})
            if not ref.get("id") or ref.get("id") not in B22_CATALOG["components"]:
                _error("SIZING_CATALOG_MISSING", "Componente B22 inexistente", f"/selection/components/{index}/catalog_ref")


def _motor_torque(load_torque: Decimal, ratio: Decimal, efficiency: Decimal,
                  load_speed: Decimal) -> Decimal:
    """Reflect load torque to the motor shaft by energy-flow quadrant.

    Motoring (load power positive): the motor delivers load/eta, so the
    reflected torque is T_load/(ratio*eta). Regenerating (load power
    negative): the transmission returns eta of the load power, so the
    reflected torque is T_load*eta/ratio. At zero speed the static branch is
    used; no energy is created either way.
    """
    if load_torque * load_speed >= 0:
        return load_torque / (ratio * efficiency)
    return load_torque * efficiency / ratio


def _thermal_value(thermal: dict[str, Any], name: str, unit: str,
                   *, positive: bool = True) -> Decimal:
    value = thermal.get(name)
    if not isinstance(value, dict):
        _error("SIZING_INPUT_MISSING", f"Valor requerido: {name}", f"/inputs/thermal/{name}")
    if value.get("unit") != unit:
        _error("SIZING_UNIT_INVALID", f"Unidad esperada {unit}", f"/inputs/thermal/{name}/unit")
    number = _value_object(value, f"/inputs/thermal/{name}")
    if positive and number <= 0:
        _error("SIZING_VALUE_INVALID", "Valor positivo requerido", f"/inputs/thermal/{name}")
    return number


def _thermal_integer(thermal: dict[str, Any], name: str) -> int:
    number = _thermal_value(thermal, name, "1")
    if number != number.to_integral_value():
        _error("SIZING_VALUE_INVALID", "Entero requerido", f"/inputs/thermal/{name}")
    return int(number)


def _log_cosh(value: float) -> float:
    magnitude = abs(value)
    return magnitude + math.log1p(math.exp(-2.0 * magnitude)) - math.log(2.0)


def _srm_torque(current: float, delta_inductance: float, teeth: int,
                saturation_current: float) -> float:
    return 0.5 * delta_inductance * teeth * saturation_current * saturation_current * \
        _log_cosh(current / saturation_current)


def _srm_current_for_torque(target: Decimal, spec: dict[str, Any]) -> float:
    target_value = float(target)
    low, high = 0.0, float(spec["maximum_current"])
    if target_value > _srm_torque(high, float(spec["delta_inductance"]),
                                  spec["rotor_teeth"], float(spec["saturation_current"])):
        _error(
            "SIZING_VALUE_INVALID",
            "Par de retención SRM fuera del dominio de corriente declarado",
            "/inputs/cycle/segments/torque_nm",
        )
    for _ in range(200):
        middle = 0.5 * (low + high)
        if _srm_torque(middle, float(spec["delta_inductance"]),
                       spec["rotor_teeth"], float(spec["saturation_current"])) < target_value:
            low = middle
        else:
            high = middle
    return 0.5 * (low + high)


def _standstill_copper_model(thermal: dict[str, Any]) -> dict[str, Any] | None:
    """Parse and validate the family-specific standstill loss model.

    The electrical group is optional as a whole. When present, every
    parameter required by the declared family must be supplied; a partial
    declaration is rejected instead of being silently ignored.
    """
    if not any(name in thermal for name in _STANDSTILL_FIELDS):
        return None
    family = thermal.get("motor_family")
    if family not in MOTOR_FAMILIES:
        _error(
            "SIZING_VALUE_INVALID",
            "Familia sin convención de pérdida de cobre declarada",
            "/inputs/thermal/motor_family",
        )
    required = _FAMILY_FIELDS[family]
    missing = [name for name in required if name not in thermal]
    if missing:
        _error(
            "SIZING_INPUT_MISSING",
            "Faltan parámetros del modelo de pérdida en retención: " + ", ".join(missing),
            "/inputs/thermal",
        )
    spec: dict[str, Any] = {"family": family}
    if family in COPPER_LOSS_FACTORS:
        spec["factor"] = COPPER_LOSS_FACTORS[family]
        spec["resistance"] = _thermal_value(thermal, "winding_resistance_ohm", "ohm")
        spec["torque_constant"] = _thermal_value(thermal, "torque_constant_nm_per_a", "N*m/A")
        return spec
    if family == "induction":
        spec["stator_resistance"] = _thermal_value(thermal, "stator_resistance_ohm", "ohm")
        spec["rotor_resistance"] = _thermal_value(thermal, "rotor_resistance_ohm", "ohm")
        spec["magnetizing_inductance"] = _thermal_value(thermal, "magnetizing_inductance_h", "H")
        spec["rotor_inductance"] = _thermal_value(thermal, "rotor_inductance_h", "H")
        spec["rotor_flux"] = _thermal_value(thermal, "rotor_flux_wb", "Wb")
        spec["pole_pairs"] = _thermal_integer(thermal, "pole_pairs")
        if spec["rotor_inductance"] <= spec["magnetizing_inductance"]:
            _error("SIZING_VALUE_INVALID", "La inductancia de rotor debe superar la magnetizante", "/inputs/thermal/rotor_inductance_h")
        spec["inductance_ratio"] = spec["magnetizing_inductance"] / spec["rotor_inductance"]
        spec["isq_coefficient"] = spec["rotor_inductance"] / (
            Decimal("1.5") * spec["pole_pairs"] * spec["rotor_flux"] * spec["magnetizing_inductance"])
        return spec
    if family == "synchronous":
        spec["stator_resistance"] = _thermal_value(thermal, "stator_resistance_ohm", "ohm")
        spec["field_resistance"] = _thermal_value(thermal, "field_resistance_ohm", "ohm")
        spec["magnetizing_inductance"] = _thermal_value(thermal, "magnetizing_inductance_h", "H")
        spec["field_current"] = _thermal_value(thermal, "field_current_a", "A")
        spec["pole_pairs"] = _thermal_integer(thermal, "pole_pairs")
        spec["isq_coefficient"] = Decimal(1) / (
            Decimal("1.5") * spec["pole_pairs"] * spec["magnetizing_inductance"] * spec["field_current"])
        return spec
    if family == "stepper":
        spec["phase_resistance"] = _thermal_value(thermal, "phase_resistance_ohm", "ohm")
        spec["holding_current"] = _thermal_value(thermal, "holding_current_a", "A")
        spec["holding_torque"] = _thermal_value(thermal, "holding_torque_nm", "N*m")
        spec["energized_phases"] = _thermal_integer(thermal, "energized_phases")
        return spec
    # SRM
    spec["phase_resistance"] = _thermal_value(thermal, "phase_resistance_ohm", "ohm")
    spec["minimum_inductance"] = _thermal_value(thermal, "minimum_inductance_h", "H")
    spec["maximum_inductance"] = _thermal_value(thermal, "maximum_inductance_h", "H")
    spec["saturation_current"] = _thermal_value(thermal, "saturation_current_a", "A")
    spec["rotor_teeth"] = _thermal_integer(thermal, "rotor_teeth")
    spec["maximum_current"] = _thermal_value(thermal, "maximum_current_a", "A")
    spec["energized_phases"] = _thermal_integer(thermal, "energized_phases")
    if spec["maximum_inductance"] <= spec["minimum_inductance"]:
        _error("SIZING_VALUE_INVALID", "La inductancia máxima debe superar la mínima", "/inputs/thermal/maximum_inductance_h")
    spec["delta_inductance"] = spec["maximum_inductance"] - spec["minimum_inductance"]
    return spec


def _standstill_copper_loss(spec: dict[str, Any], torque: Decimal,
                            energized: bool) -> Decimal:
    torque = abs(torque)
    family = spec["family"]
    if family in COPPER_LOSS_FACTORS:
        current = torque / spec["torque_constant"]
        return spec["factor"] * spec["resistance"] * current * current
    if not energized and torque == 0:
        return Decimal(0)
    if family == "induction":
        magnetizing_current = spec["rotor_flux"] / spec["magnetizing_inductance"]
        stator_q = torque * spec["isq_coefficient"]
        rotor_q = spec["inductance_ratio"] * stator_q
        return Decimal("1.5") * (
            spec["stator_resistance"] * (magnetizing_current * magnetizing_current + stator_q * stator_q)
            + spec["rotor_resistance"] * rotor_q * rotor_q
        )
    if family == "synchronous":
        stator_q = torque * spec["isq_coefficient"]
        return Decimal("1.5") * spec["stator_resistance"] * stator_q * stator_q + \
            spec["field_resistance"] * spec["field_current"] * spec["field_current"]
    if family == "stepper":
        if torque == 0:
            current = spec["holding_current"]
        else:
            if torque > spec["holding_torque"]:
                _error(
                    "SIZING_VALUE_INVALID",
                    "Par de retención superior al par de sostenimiento declarado",
                    "/inputs/cycle/segments/torque_nm",
                )
            current = spec["holding_current"] * torque / spec["holding_torque"]
        return spec["energized_phases"] * spec["phase_resistance"] * current * current
    # SRM
    if torque == 0:
        return Decimal(0)
    current = Decimal(str(_srm_current_for_torque(torque, spec)))
    return spec["energized_phases"] * spec["phase_resistance"] * current * current


def _rc_cycle_rise(segment_losses: list[tuple[Decimal, Decimal]], resistance: Decimal,
                   time_constant: Decimal, initial_rise: Decimal = Decimal(0)) -> Decimal:
    """Analytic one-node RC response to piecewise-constant losses."""
    rise = initial_rise
    for loss, duration in segment_losses:
        steady = loss * resistance
        decay = Decimal(str(math.exp(-float(duration / time_constant))))
        rise = steady + (rise - steady) * decay
    return rise


def _calculate(inputs: dict[str, Any]) -> dict[str, Any]:
    if not isinstance(inputs, dict):
        _error("SIZING_SCHEMA_INVALID", "Bloque inputs requerido", "/inputs")
    for key in ("thermal", "braking", "environment", "supply", "limits"):
        if key in inputs and inputs[key] is not None and not isinstance(inputs[key], dict):
            _error("SIZING_SCHEMA_INVALID", f"Bloque {key} debe ser objeto", f"/inputs/{key}")
    static = _value_object(_nested(inputs, "load.static_torque_nm"), "/inputs/load/static_torque_nm")
    friction = _value_object(_nested(inputs, "load.friction_torque_nm"), "/inputs/load/friction_torque_nm")
    load_inertia = _value_object(_nested(inputs, "load.inertia_kg_m2"), "/inputs/load/inertia_kg_m2")
    motor_inertia = _value_object(_nested(inputs, "load.motor_inertia_kg_m2"), "/inputs/load/motor_inertia_kg_m2")
    if load_inertia < 0 or motor_inertia < 0:
        _error("SIZING_VALUE_INVALID", "La inercia no puede ser negativa", "/inputs/load")
    ratio = _value_object(_nested(inputs, "transmission.ratio"), "/inputs/transmission/ratio")
    if ratio <= 0:
        _error("SIZING_VALUE_INVALID", "La relación de transmisión debe ser positiva", "/inputs/transmission/ratio")
    efficiency = _value_object(_nested(inputs, "transmission.efficiency"), "/inputs/transmission/efficiency")
    if not Decimal(0) < efficiency <= Decimal(1):
        _error("SIZING_VALUE_INVALID", "Eficiencia fuera de (0,1]", "/inputs/transmission/efficiency")
    initial = _value_object(_nested(inputs, "motion.initial_speed_rad_s"), "/inputs/motion/initial_speed_rad_s")
    final = _value_object(_nested(inputs, "motion.final_speed_rad_s"), "/inputs/motion/final_speed_rad_s")
    acceleration_time = _value_object(_nested(inputs, "motion.acceleration_time_s"), "/inputs/motion/acceleration_time_s")
    if acceleration_time <= 0:
        _error("SIZING_VALUE_INVALID", "Tiempo de aceleración positivo requerido", "/inputs/motion/acceleration_time_s")

    inertia_reflected = motor_inertia + load_inertia / (ratio * ratio)
    acceleration_motor = (final - initial) * ratio / acceleration_time
    torque_acceleration = inertia_reflected * acceleration_motor
    load_motor = _motor_torque(static + friction, ratio, efficiency, final)
    torque_total = torque_acceleration + load_motor
    motor_speed = final * ratio
    power = torque_total * motor_speed
    mechanical_power = (static + friction) * final
    # F07: efficiency is defined as output/input. Motoring (P_out >= 0):
    # P_loss = P_out(1/eta - 1). Regenerating: P_loss = |P|(1 - eta).
    if mechanical_power >= 0:
        transmission_loss = mechanical_power * (Decimal(1) / efficiency - Decimal(1))
    else:
        transmission_loss = (-mechanical_power) * (Decimal(1) - efficiency)

    calculations = [
        _calc("inertia_reflected", inertia_reflected, "kg*m2", {"motor_inertia": _text(motor_inertia), "load_inertia": _text(load_inertia), "ratio": _text(ratio)}),
        _calc("acceleration", acceleration_motor, "rad/s2", {"delta_speed": _text(final - initial), "ratio": _text(ratio), "time": _text(acceleration_time)}),
        _calc("torque_acceleration", torque_acceleration, "N*m", {"inertia_reflected": _text(inertia_reflected), "acceleration": _text(acceleration_motor)}),
        _calc("torque_load", load_motor, "N*m", {"static_and_friction": _text(static + friction), "ratio": _text(ratio), "efficiency": _text(efficiency)}),
        _calc("torque_total", torque_total, "N*m", {"acceleration": _text(torque_acceleration), "load": _text(load_motor)}),
        _calc("power_required", power, "W", {"torque": _text(torque_total), "speed": _text(motor_speed)}),
        _calc("transmission_loss", transmission_loss, "W", {"mechanical_power": _text(mechanical_power), "efficiency": _text(efficiency)}, version=2),
    ]

    cycle = inputs.get("cycle")
    if not isinstance(cycle, dict) or not isinstance(cycle.get("segments"), list) or not cycle["segments"]:
        _error("SIZING_SCHEMA_INVALID", "Ciclo de trabajo requerido", "/inputs/cycle/segments")
    segments = cycle["segments"]
    weighted = Decimal(0)
    total_time = Decimal(0)
    weighted_speed = Decimal(0)
    motor_segments: list[tuple[Decimal, Decimal, Decimal]] = []
    for index, segment in enumerate(segments):
        if not isinstance(segment, dict):
            _error("SIZING_SCHEMA_INVALID", "Segmento de ciclo inválido", f"/inputs/cycle/segments/{index}")
        duration = _value_object(segment.get("duration_s"), f"/inputs/cycle/segments/{index}/duration_s")
        if duration <= 0:
            _error("SIZING_VALUE_INVALID", "Duración positiva requerida", f"/inputs/cycle/segments/{index}/duration_s")
        speed = _value_object(segment.get("speed_rad_s"), f"/inputs/cycle/segments/{index}/speed_rad_s")
        torque = _value_object(segment.get("torque_nm"), f"/inputs/cycle/segments/{index}/torque_nm")
        motor_segment_torque = _motor_torque(torque, ratio, efficiency, speed)
        motor_segment_speed = speed * ratio
        weighted += motor_segment_torque * motor_segment_torque * duration
        weighted_speed += motor_segment_speed * duration
        total_time += duration
        motor_segments.append((motor_segment_torque, motor_segment_speed, duration))
    rms_torque = (weighted / total_time).sqrt()
    average_speed = weighted_speed / total_time
    cycle_time = total_time
    calculations.append(_calc("rms_torque", rms_torque, "N*m", {"segments": str(len(segments)), "duration": _text(total_time)}))
    calculations.append(_calc("average_speed", average_speed, "rad/s", {"segments": str(len(segments))}))

    braking_energy = Decimal(0)
    braking_time = Decimal(0)
    braking_crossing = False
    braking_domain = "nominal"
    braking = inputs.get("braking")
    if isinstance(braking, dict) and "torque_nm" in braking:
        brake_torque = _value_object(braking["torque_nm"], "/inputs/braking/torque_nm")
        speed_high = _value_object(braking.get("initial_speed_rad_s", inputs["motion"]["final_speed_rad_s"]), "/inputs/braking/initial_speed_rad_s") * ratio
        speed_low = _value_object(braking.get("final_speed_rad_s", inputs["motion"]["initial_speed_rad_s"]), "/inputs/braking/final_speed_rad_s") * ratio
        braking_domain = "nominal"
        if speed_high * speed_low < 0:
            # Direction reversal: a passive brake opposes motion and stops
            # at zero; it cannot drive the opposite quadrant. The
            # calculation covers the stop, and the drive supplies the
            # reverse acceleration.
            braking_energy = Decimal("0.5") * inertia_reflected * speed_high * speed_high
            braking_time = inertia_reflected * abs(speed_high) / brake_torque
            braking_domain = "condicional"
            braking_crossing = True
        elif abs(speed_high) > abs(speed_low):
            # Same direction: the brake removes the kinetic-energy
            # difference at constant torque.
            braking_energy = Decimal("0.5") * inertia_reflected * (
                speed_high * speed_high - speed_low * speed_low)
            braking_time = inertia_reflected * (abs(speed_high) - abs(speed_low)) / brake_torque
        calculations.append(_calc("braking_energy", braking_energy, "J", {"inertia_reflected": _text(inertia_reflected), "speed_high": _text(speed_high), "speed_low": _text(speed_low)}, validity=braking_domain, version=2))
        calculations.append(_calc("braking_time", braking_time, "s", {"delta_speed": _text(abs(speed_high) - abs(speed_low)), "torque": _text(brake_torque)}, validity=braking_domain, version=2))

    thermal = inputs.get("thermal")
    thermal_rise = Decimal(0)
    loss_power = Decimal(0)
    thermal_validity = "nominal"
    thermal_uncovered = False
    if isinstance(thermal, dict):
        resistance = _value_object(thermal.get("resistance_k_per_w"), "/inputs/thermal/resistance_k_per_w")
        if resistance <= 0:
            _error("SIZING_VALUE_INVALID", "Resistencia térmica positiva requerida", "/inputs/thermal/resistance_k_per_w")
        time_constant = _value_object(thermal.get("time_constant_s"), "/inputs/thermal/time_constant_s")
        motor_efficiency = _value_object(thermal.get("motor_efficiency"), "/inputs/thermal/motor_efficiency")
        if not Decimal(0) < motor_efficiency <= Decimal(1):
            _error("SIZING_VALUE_INVALID", "Eficiencia del motor fuera de (0,1]", "/inputs/thermal/motor_efficiency")
        if time_constant <= 0:
            _error("SIZING_VALUE_INVALID", "Constante térmica positiva requerida", "/inputs/thermal/time_constant_s")
        # F05: loss per segment. Moving segments use the declared
        # efficiency (motoring: P(1/eta-1); regenerating: |P|(1-eta)).
        # Standstill uses the family-specific electrical model exactly once;
        # the efficiency estimate contributes zero there, so there is no
        # double counting. De-energized rest is zero; energized retention
        # (including zero torque when declared) keeps its magnetizing,
        # field or holding current losses. Missing electrical data is
        # reported as insufficient, never as a real zero.
        excitation_mode = thermal.get("standstill_excitation", "auto")
        if excitation_mode not in {"auto", "energizado", "desenergizado"}:
            _error(
                "SIZING_VALUE_INVALID",
                "Modo de excitación en reposo inválido",
                "/inputs/thermal/standstill_excitation",
            )
        copper_model = _standstill_copper_model(thermal)
        loss_energy = Decimal(0)
        standstill_energy = Decimal(0)
        segment_losses: list[tuple[Decimal, Decimal]] = []
        for motor_torque, motor_speed, duration in motor_segments:
            mechanical = motor_torque * motor_speed
            if mechanical > 0:
                segment_loss = mechanical * (Decimal(1) / motor_efficiency - Decimal(1))
            elif mechanical < 0:
                segment_loss = (-mechanical) * (Decimal(1) - motor_efficiency)
            else:
                if motor_torque != 0 and excitation_mode == "desenergizado":
                    _error(
                        "SIZING_VALUE_INVALID",
                        "No puede existir par en reposo con excitación desenergizada",
                        "/inputs/thermal/standstill_excitation",
                    )
                energized = motor_torque != 0 or excitation_mode == "energizado"
                if not energized:
                    segment_loss = Decimal(0)
                elif copper_model is None:
                    thermal_uncovered = True
                    segment_loss = Decimal(0)
                else:
                    segment_loss = _standstill_copper_loss(copper_model, motor_torque, energized)
                    standstill_energy += segment_loss * duration
            segment_losses.append((segment_loss, duration))
            loss_energy += segment_loss * duration
        loss_power = loss_energy / total_time
        thermal_rise = _rc_cycle_rise(segment_losses, resistance, time_constant)
        # Periodic steady state of the same piecewise-constant cycle:
        # the cycle map is affine, so two evaluations give its fixed point.
        end_from_zero = thermal_rise
        end_from_one = _rc_cycle_rise(segment_losses, resistance, time_constant, Decimal(1))
        contraction = end_from_one - end_from_zero
        periodic_rise = end_from_zero / (Decimal(1) - contraction) if contraction < 1 else end_from_zero
        if thermal_uncovered:
            thermal_validity = "condicional"
        calculations.append(_calc(
            "cycle_loss_energy", loss_energy, "J",
            {"segments": str(len(motor_segments)), "cycle_time": _text(cycle_time)},
            version=3,
        ))
        if copper_model is not None:
            calculations.append(_calc(
                "standstill_copper_energy", standstill_energy, "J",
                {"family": str(thermal.get("motor_family")), "reference_temperature": "declarada"},
                version=1,
            ))
        calculations.append(_calc(
            "loss_power", loss_power, "W",
            {"segments": str(len(motor_segments)), "cycle_time": _text(cycle_time), "efficiency": _text(motor_efficiency)},
            validity=thermal_validity, version=3,
        ))
        calculations.append(_calc("thermal_rise", thermal_rise, "K", {"loss_power": _text(loss_power), "resistance": _text(resistance), "time_constant": _text(time_constant), "cycle_time": _text(cycle_time)}, validity=thermal_validity, version=2))
        calculations.append(_calc("thermal_rise_periodic", periodic_rise, "K", {"resistance": _text(resistance), "time_constant": _text(time_constant), "cycle_time": _text(cycle_time)}, validity=thermal_validity, version=1))

    validity = "nominal"
    warnings: list[str] = []
    if thermal_uncovered:
        warnings.append("pérdida de cobre en retención no cuantificable con los datos declarados")
    if braking_crossing:
        warnings.append("cruce por cero en frenado: el freno pasivo detiene en cero y no invierte el sentido")
    limits = inputs.get("limits", {})
    if limits is None:
        limits = {}
    if not isinstance(limits, dict):
        _error("SIZING_SCHEMA_INVALID", "Bloque limits debe ser objeto", "/inputs/limits")
    for key in ("max_speed_rad_s", "max_torque_nm", "max_power_w"):
        if key in limits:
            limit = _value_object(limits[key], f"/inputs/limits/{key}")
            if limit < 0:
                _error("SIZING_VALUE_INVALID", "Límite no negativo requerido", f"/inputs/limits/{key}")
    if limits:
        checks = [
            ("max_speed_rad_s", abs(motor_speed), "rad/s"),
            ("max_torque_nm", abs(torque_total), "N*m"),
            ("max_power_w", abs(power), "W"),
        ]
        for key, observed, unit in checks:
            if key in limits:
                limit = _value_object(limits[key], f"/inputs/limits/{key}")
                if observed > limit:
                    validity = "fuera_de_dominio"
                    warnings.append(f"{key}: {_text(observed)} > {_text(limit)} {unit}")
        environment = inputs.get("environment", {})
        ambient = environment.get("ambient_temperature_c") if isinstance(environment, dict) else None
        if isinstance(ambient, dict) and "max_ambient_temperature_c" in limits:
            observed = _value_object(ambient, "/inputs/environment/ambient_temperature_c")
            limit = _value_object(limits["max_ambient_temperature_c"], "/inputs/limits/max_ambient_temperature_c")
            if observed > limit:
                validity = "fuera_de_dominio"
                warnings.append("Temperatura ambiente fuera de dominio")

    results = {
        "required_torque_nm": result(torque_total, "N*m", validity=validity),
        "required_power_w": result(power, "W", validity=validity),
        "rms_torque_nm": result(rms_torque, "N*m", validity=validity),
        "reflected_inertia_kg_m2": result(inertia_reflected, "kg*m2"),
        "braking_energy_j": result(braking_energy, "J", validity=validity if validity == "fuera_de_dominio" else braking_domain),
        "braking_time_s": result(braking_time, "s", validity=validity if validity == "fuera_de_dominio" else braking_domain),
        "thermal_rise_k": result(thermal_rise, "K", validity=thermal_validity),
        "max_speed_rad_s": result(abs(motor_speed), "rad/s", validity=validity),
    }
    return {
        "calculations": calculations,
        "results": results,
        "validity": {"domain": validity, "limits": list(limits), "warnings": warnings},
        "internals": {
            "torque_total": torque_total, "power": power, "rms_torque": rms_torque,
            "motor_speed": abs(motor_speed), "inertia_reflected": inertia_reflected,
            "transmission_loss": transmission_loss,
        },
    }


def _selection(inputs: dict[str, Any], computed: dict[str, Any], *, voltage: Decimal | None = None) -> dict[str, Any]:
    if computed["validity"]["domain"] == "fuera_de_dominio":
        return {"status": "no_cumple", "components": [], "alternatives": [], "reason": "resultado fuera de dominio"}
    motor = B22_CATALOG["components"]["b22-motor-dc-gr63x55"]
    drive = B22_CATALOG["components"]["b22-drive-vnh5019"]
    required_torque = computed["internals"]["torque_total"]
    rms_torque = computed["internals"]["rms_torque"]
    required_speed = computed["internals"]["motor_speed"]
    rated_torque = Decimal(motor["rated_torque_nm"])
    rated_speed = Decimal(motor["rated_speed_rpm"]) * Decimal("0.10471975511965977")
    rated_power = rated_torque * rated_speed
    required_power = computed["internals"]["power"]
    checks = [
        {"check_id": "torque_margin", "required": _text(required_torque), "offered": _text(rated_torque), "unit": "N*m", "margin": _text(rated_torque / required_torque if required_torque > 0 else Decimal("999")), "verdict": "cumple" if rated_torque >= required_torque else "no_cumple"},
        {"check_id": "rms_torque_margin", "required": _text(rms_torque), "offered": _text(rated_torque), "unit": "N*m", "margin": _text(rated_torque / rms_torque if rms_torque > 0 else Decimal("999")), "verdict": "cumple" if rated_torque >= rms_torque else "no_cumple"},
        {"check_id": "speed_margin", "required": _text(required_speed), "offered": _text(rated_speed), "unit": "rad/s", "margin": _text(rated_speed / required_speed if required_speed > 0 else Decimal("999")), "verdict": "cumple" if rated_speed >= required_speed else "no_cumple"},
        {"check_id": "power_margin", "required": _text(required_power), "offered": _text(rated_power), "unit": "W", "margin": _text(rated_power / required_power if required_power > 0 else Decimal("999")), "verdict": "cumple" if rated_power >= required_power else "no_cumple"},
    ]
    if voltage is not None:
        checks.append({"check_id": "voltage", "required": _text(voltage), "offered": motor["rated_voltage_v"], "unit": "V", "margin": _text(Decimal(motor["rated_voltage_v"]) / voltage if voltage else Decimal("999")), "verdict": "cumple" if voltage <= Decimal(motor["rated_voltage_v"]) else "no_cumple"})
    torque_constant = Decimal(motor["torque_constant_nm_per_a"])
    required_current = max(required_torque, rms_torque) / torque_constant
    checks.append({
        "check_id": "current_margin",
        "required": _text(required_current),
        "offered": motor["rated_current_a"],
        "unit": "A",
        "margin": _text(Decimal(motor["rated_current_a"]) / required_current if required_current > 0 else Decimal("999")),
        "verdict": "cumple" if required_current <= Decimal(motor["rated_current_a"]) else "no_cumple",
    })
    status = "propuesta" if all(item["verdict"] == "cumple" for item in checks) else "no_cumple"
    component = {
        "role": "motor",
        "catalog_ref": {"kind": "catalog_component", "id": "b22-motor-dc-gr63x55", "revision": "3"},
        "checks": checks,
        "selection_class": "seleccionado",
        "limitations": ["Propuesta calculada; no es compra, certificación ni validación física."],
    }
    alternatives = []
    candidate_pool = dict(B22_ALTERNATIVES)
    candidate_pool.update(B22_CATALOG["components"])
    for candidate_id in inputs.get("catalog_candidates", []):
        if not isinstance(candidate_id, str) or candidate_id == "b22-motor-dc-gr63x55":
            continue
        candidate = candidate_pool.get(candidate_id)
        if candidate is None or candidate.get("kind") != "motor":
            continue
        candidate_torque = Decimal(candidate.get("rated_torque_nm", "0"))
        candidate_speed = Decimal(candidate.get("rated_speed_rpm", "0")) * Decimal("0.10471975511965977")
        candidate_checks = [
            {"check_id": "torque_margin", "required": _text(required_torque), "offered": _text(candidate_torque), "unit": "N*m", "margin": _text(candidate_torque / required_torque if required_torque > 0 else Decimal("999")), "verdict": "cumple" if candidate_torque >= required_torque else "no_cumple"},
            {"check_id": "speed_margin", "required": _text(required_speed), "offered": _text(candidate_speed), "unit": "rad/s", "margin": _text(candidate_speed / required_speed if required_speed > 0 else Decimal("999")), "verdict": "cumple" if candidate_speed >= required_speed else "no_cumple"},
        ]
        alternatives.append({
            "role": "motor",
            "catalog_ref": {"kind": "catalog_component", "id": candidate_id, "revision": "1"},
            "manufacturer": candidate.get("manufacturer", ""),
            "model": candidate.get("model", ""),
            "source_ref": candidate.get("source_ref", ""),
            "source_revision": candidate.get("source_revision", ""),
            "catalog_status": candidate.get("catalog_status", "aprobado"),
            "checks": candidate_checks,
            "selection_class": "seleccionado",
            "limitations": ["Alternativa verificada para comparación; no es una recomendación de compra ni sustituye la aprobación B22."],
            "verdict": "cumple" if all(item["verdict"] == "cumple" for item in candidate_checks) else "no_cumple",
        })
    drive_check = {
        "role": "drive",
        "catalog_ref": {"kind": "catalog_component", "id": "b22-drive-vnh5019", "revision": "3"},
        "checks": [{"check_id": "operating_voltage", "required": _text(voltage) if voltage is not None else "24", "offered": drive["operating_voltage_v"], "unit": "V", "margin": "1", "verdict": "cumple" if voltage is None or voltage <= Decimal(drive["operating_voltage_v"]) else "no_cumple"}],
        "selection_class": "seleccionado",
        "limitations": [],
    }
    primary_ok = all(item["verdict"] == "cumple" for item in checks)
    feasible_alternatives = [item for item in alternatives if item["verdict"] == "cumple"]
    justification = (
        "El componente primario cumple todos los márgenes declarados."
        if primary_ok
        else "El componente primario no cumple todos los márgenes; no se declara selección válida."
    )
    if alternatives:
        justification += f" Alternativas comparadas: {len(alternatives)}; conformes: {len(feasible_alternatives)}."
    return {
        "status": status,
        "components": [component, drive_check],
        "alternatives": alternatives,
        "justification": justification,
        "approved_by": None,
        "source": B22_CATALOG["source"],
        "note": "La selección es una propuesta calculada sujeta a revisión.",
    }


def calculate(inputs: dict[str, Any], *, include_selection: bool = True) -> dict[str, Any]:
    computed = _calculate(inputs)
    selection: dict[str, Any] = {}
    if include_selection:
        inputs = dict(inputs)
        candidates = inputs.get("catalog_candidates")
        if candidates is not None and (
            not isinstance(candidates, list) or any(not isinstance(item, str) for item in candidates)
        ):
            _error("SIZING_SCHEMA_INVALID", "catalog_candidates debe ser lista de textos", "/inputs/catalog_candidates")
        inputs.setdefault("catalog_candidates", list(B22_ALTERNATIVES))
        supply = inputs.get("supply", {})
        if supply is not None and not isinstance(supply, dict):
            _error("SIZING_SCHEMA_INVALID", "Bloque supply debe ser objeto", "/inputs/supply")
        voltage = None
        if isinstance(supply, dict) and isinstance(supply.get("voltage_v"), dict):
            voltage = _value_object(supply["voltage_v"], "/inputs/supply/voltage_v")
            if voltage <= 0:
                _error("SIZING_VALUE_INVALID", "Tensión de alimentación positiva requerida", "/inputs/supply/voltage_v")
        selection = _selection(inputs, computed, voltage=voltage)
    return {
        "inputs": copy.deepcopy(inputs),
        "calculations": computed["calculations"],
        "results": computed["results"],
        "selection": selection,
        "validity": computed["validity"],
    }


SENSITIVITY_OUTPUTS = {
    "required_torque_nm": "torque_total",
    "required_power_w": "power",
    "transmission_loss_w": "transmission_loss",
    "motor_speed_rad_s": "motor_speed",
}

# Every input that physically enters each declared output. The mapping is
# explicit so that an input with a zero derivative at the operating point is
# still counted as a relevant uncertainty source (a zero derivative is a
# property of the point, not of the dimensional dependence).
SENSITIVITY_RELEVANT = {
    "load.static_torque_nm": ("required_torque_nm", "required_power_w", "transmission_loss_w"),
    "load.friction_torque_nm": ("required_torque_nm", "required_power_w", "transmission_loss_w"),
    "load.inertia_kg_m2": ("required_torque_nm", "required_power_w"),
    "load.motor_inertia_kg_m2": ("required_torque_nm", "required_power_w"),
    "transmission.ratio": ("required_torque_nm", "required_power_w", "motor_speed_rad_s"),
    "transmission.efficiency": ("required_torque_nm", "required_power_w", "transmission_loss_w"),
    "motion.initial_speed_rad_s": ("required_torque_nm", "required_power_w"),
    "motion.final_speed_rad_s": ("required_torque_nm", "required_power_w", "transmission_loss_w", "motor_speed_rad_s"),
    "motion.acceleration_time_s": ("required_torque_nm", "required_power_w"),
}


def _input_uncertainty(obj: dict[str, Any], path: str) -> dict[str, Any]:
    """Classify one declared uncertainty per JCGM 100:2008 vocabulary.

    ``cuantificada`` carries a finite standard uncertainty in the input unit;
    ``nula`` is an explicit zero; ``desconocida`` is the absence of a usable
    declaration. A malformed declaration is invalid, never silently zero.
    """
    uncertainty = obj.get("uncertainty")
    if uncertainty is None:
        return {"status": "desconocida", "value": None, "reason": "no_declarada"}
    if not isinstance(uncertainty, dict):
        _error("SIZING_UNCERTAINTY_INVALID", "Incertidumbre debe ser objeto", f"/inputs/{path}/uncertainty")
    status = uncertainty.get("status")
    if status in {"no_cuantificada", "desconocida"}:
        return {"status": "desconocida", "value": None, "reason": "no_cuantificada"}
    if status in {"nula", "cero"}:
        raw = uncertainty.get("value")
        if raw not in (None, ""):
            try:
                declared_zero = Decimal(str(raw)) == 0
            except InvalidOperation:
                declared_zero = False
            if not declared_zero:
                _error("SIZING_UNCERTAINTY_INVALID", "Incertidumbre nula con valor distinto de cero", f"/inputs/{path}/uncertainty/value")
        return {"status": "nula", "value": Decimal(0), "reason": "cero_declarado"}
    if status != "cuantificada":
        _error("SIZING_UNCERTAINTY_INVALID", "Estado de incertidumbre no admitido", f"/inputs/{path}/uncertainty/status")
    raw = uncertainty.get("value")
    if raw in (None, ""):
        _error("SIZING_UNCERTAINTY_INVALID", "Incertidumbre cuantificada sin valor", f"/inputs/{path}/uncertainty/value")
    if uncertainty.get("unit") != obj.get("unit"):
        _error("SIZING_UNCERTAINTY_INVALID", "Unidad de incertidumbre incompatible con la entrada", f"/inputs/{path}/uncertainty/unit")
    try:
        value = Decimal(str(raw))
    except InvalidOperation as error:
        raise EngineeringError("SIZING_UNCERTAINTY_INVALID", "Incertidumbre no decimal", path=f"/inputs/{path}/uncertainty/value") from error
    if not value.is_finite() or value < 0:
        _error("SIZING_UNCERTAINTY_INVALID", "Incertidumbre finita no negativa requerida", f"/inputs/{path}/uncertainty/value")
    return {"status": "nula" if value == 0 else "cuantificada", "value": value, "reason": "declarada"}


def _declared_correlations(inputs: dict[str, Any]) -> list[dict[str, Any]]:
    """Optional pairwise correlation coefficients between declared inputs."""
    raw = inputs.get("correlations")
    if raw is None:
        return []
    if not isinstance(raw, list):
        _error("SIZING_UNCERTAINTY_INVALID", "correlations debe ser lista", "/inputs/correlations")
    entries: list[dict[str, Any]] = []
    seen: set[tuple[str, str]] = set()
    for index, item in enumerate(raw):
        if not isinstance(item, dict):
            _error("SIZING_UNCERTAINTY_INVALID", "Correlación debe ser objeto", f"/inputs/correlations/{index}")
        first, second = item.get("first"), item.get("second")
        if first not in SENSITIVITY_RELEVANT or second not in SENSITIVITY_RELEVANT or first == second:
            _error("SIZING_UNCERTAINTY_INVALID", "Par de correlación inválido", f"/inputs/correlations/{index}")
        key = tuple(sorted((first, second)))
        if key in seen:
            _error("SIZING_UNCERTAINTY_INVALID", "Correlación duplicada", f"/inputs/correlations/{index}")
        seen.add(key)
        try:
            coefficient = Decimal(str(item.get("coefficient")))
        except (InvalidOperation, ValueError) as error:
            raise EngineeringError("SIZING_UNCERTAINTY_INVALID", "Coeficiente no decimal", path=f"/inputs/correlations/{index}/coefficient") from error
        if not coefficient.is_finite() or not -1 <= coefficient <= 1:
            _error("SIZING_UNCERTAINTY_INVALID", "Coeficiente fuera de [-1,1]", f"/inputs/correlations/{index}/coefficient")
        entries.append({"first": first, "second": second, "coefficient": coefficient})
    return entries


def sensitivity(inputs: dict[str, Any], *, relative_step: str = "0.01") -> dict[str, Any]:
    """First-order local sensitivity and JCGM 100:2008 uncertainty propagation.

    Central differences are evaluated with full-precision perturbed inputs so
    that the six-decimal presentation rounding never quantizes the derivative.
    Only explicitly quantified uncertainties enter the combined sum; an
    unknown declaration is reported as partial or indeterminate, never as zero.
    """
    try:
        step = Decimal(str(relative_step))
    except (InvalidOperation, ValueError) as error:
        raise EngineeringError("SIZING_UNCERTAINTY_INVALID", "Paso relativo decimal inválido", path="/relative_step") from error
    if not step.is_finite() or step <= 0:
        _error("SIZING_UNCERTAINTY_INVALID", "Paso relativo positivo requerido", "/relative_step")
    ensure_representable(step, code="SIZING_UNCERTAINTY_INVALID", path="/relative_step")
    base = _calculate(inputs)
    base_results = base["internals"]
    correlations = _declared_correlations(inputs)
    states: dict[str, dict[str, Any]] = {}
    derivatives: dict[tuple[str, str], Decimal] = {}
    rows: list[dict[str, Any]] = []
    for path, outputs in SENSITIVITY_RELEVANT.items():
        group, field = path.split(".")
        original = _value_object(inputs[group][field], f"/inputs/{group}/{field}")
        state = _input_uncertainty(inputs[group][field], path)
        states[path] = state
        delta = abs(original * step)
        if delta == 0:
            delta = step
        low_value, high_value = original - delta, original + delta
        perturbed = copy.deepcopy(inputs)
        perturbed[group][field]["value"] = str(high_value)
        high = _calculate(perturbed)["internals"]
        perturbed[group][field]["value"] = str(low_value)
        low = _calculate(perturbed)["internals"]
        for output_key in outputs:
            internal_key = SENSITIVITY_OUTPUTS[output_key]
            derivative = (high[internal_key] - low[internal_key]) / (Decimal(2) * delta)
            derivatives[(path, output_key)] = derivative
            uncertainty = state["value"]
            rows.append({
                "input": path,
                "output": output_key,
                "step": _text(delta),
                "derivative": _text(derivative),
                "relative": _text(derivative * original / base_results[internal_key]) if base_results[internal_key] != 0 else None,
                "uncertainty": _text(uncertainty) if uncertainty is not None else None,
                "uncertainty_status": state["status"],
                "contribution": _text(derivative * uncertainty) if uncertainty is not None else None,
            })
    combined: dict[str, str | None] = {}
    coverage: dict[str, dict[str, Any]] = {}
    for output_key in SENSITIVITY_OUTPUTS:
        relevant = [path for path, outputs in SENSITIVITY_RELEVANT.items() if output_key in outputs]
        variance = Decimal(0)
        quantified = [path for path in relevant if states[path]["value"] is not None]
        unknown = [path for path in relevant if states[path]["value"] is None]
        for path in quantified:
            variance += (derivatives[(path, output_key)] * states[path]["value"]) ** 2
        applied = []
        for entry in correlations:
            first, second = entry["first"], entry["second"]
            if first not in relevant or second not in relevant:
                continue
            if states[first]["value"] is None or states[second]["value"] is None:
                continue
            term = (Decimal(2) * entry["coefficient"] * states[first]["value"]
                    * states[second]["value"] * derivatives[(first, output_key)]
                    * derivatives[(second, output_key)])
            variance += term
            applied.append({"first": first, "second": second, "coefficient": _text(entry["coefficient"])})
        if variance < 0:
            variance = Decimal(0)
        total = variance.sqrt()
        if unknown and quantified:
            status = "parcial"
        elif unknown:
            status, total = "indeterminada", None
        elif any(states[path]["status"] == "cuantificada" for path in relevant):
            status = "completa"
        else:
            status = "nula"
        combined[output_key] = _text(total) if total is not None else None
        coverage[output_key] = {
            "status": status,
            "relevant_inputs": relevant,
            "quantified_inputs": quantified,
            "unknown_inputs": unknown,
            "correlations_applied": applied,
            "basis": "JCGM 100:2008 §5.1–5.2; Taylor de primer orden; covarianzas declaradas" if applied else "JCGM 100:2008 §5.1–5.2; Taylor de primer orden; entradas independientes no declaradas",
        }
    return {
        "base": {key: _text(value) for key, value in base_results.items()},
        "sensitivity": rows,
        "combined_uncertainty": combined,
        "uncertainty_coverage": coverage,
        "method": {
            "standard": "JCGM 100:2008",
            "model": "first-order Taylor; central difference",
            "relative_step": str(step),
            "covariances": "declaradas" if correlations else "no_declaradas",
            "domain": "local; linearization around the declared operating point",
        },
    }


def new_sizing_document(
    *, study: dict[str, Any], inputs: dict[str, Any], actor: str, record_id: str | None = None,
    status: str = "borrador", apply_selection: bool = True,
) -> dict[str, Any]:
    study_id = record_id or study.get("study_id") or f"siz-{study.get('project_id', 'project')}"
    computed = calculate(inputs, include_selection=apply_selection)
    document = {
        "schema_version": SCHEMA_SIZING,
        "record_id": study_id,
        "revision": 1,
        "content_hash": "",
        "previous_revision": None,
        "status": status,
        "created_at": now_iso(),
        "created_by": actor,
        "approved_by": None,
        "approved_at": None,
        "study": {**study, "study_id": study_id, "method_version": METHOD_VERSION, "status": status},
        "inputs": computed["inputs"],
        "assumptions": study.get("assumptions", []),
        "calculations": computed["calculations"],
        "results": computed["results"],
        "selection": computed["selection"],
        "validity": computed["validity"],
        "evidence": [],
        "provenance": {"origin": "humano", "tool": None, "source_refs": []},
        "integrity": {"algorithm": "SHA-256", "digest": ""},
    }
    return seal_document(document)


def recompute(document: dict[str, Any]) -> dict[str, Any]:
    computed = calculate(document["inputs"])
    updated = copy.deepcopy(document)
    updated["calculations"] = computed["calculations"]
    updated["results"] = computed["results"]
    updated["selection"] = computed["selection"]
    updated["validity"] = computed["validity"]
    updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
    return seal_document(updated)
