"""Parametric industrial applications for B43.

Applications describe load laws and operating envelopes over existing models.
They do not duplicate physical simulation models, geometry or protection logic.
All parameters are declared with unit, source and data class.
"""

from __future__ import annotations

import copy
import hashlib
import math
from decimal import Decimal, InvalidOperation
from typing import Any

from decimal_guard import ensure_representable, format_decimal
from engineering_contract import EngineeringError, SCHEMA_APPLICATION, canonical_json, now_iso, seal_document, verify_document

MAX_SIMULATION_STEPS = 1_000_000

MODEL_VERSION = "controlcore.application.model/1"
KINDS = ("conveyor", "pump", "fan", "compressor", "hoist", "positioning", "winding", "multi_axis")
SCHEMAS: dict[str, dict[str, str]] = {
    "conveyor": {
        "mass_kg": "kg", "belt_speed_m_s": "m/s", "friction_coefficient": "1",
        "incline_deg": "deg", "pulley_radius_m": "m", "gear_ratio": "1",
        "gear_efficiency": "1",
    },
    "pump": {
        "flow_m3_s": "m3/s", "head_m": "m", "density_kg_m3": "kg/m3",
        "efficiency": "1", "static_head_m": "m", "rated_speed_rad_s": "rad/s",
    },
    "fan": {
        "flow_m3_s": "m3/s", "pressure_pa": "Pa", "density_kg_m3": "kg/m3",
        "efficiency": "1", "rated_speed_rad_s": "rad/s",
    },
    "compressor": {
        "flow_m3_s": "m3/s", "suction_pressure_pa": "Pa", "discharge_pressure_pa": "Pa",
        "efficiency": "1", "rated_speed_rad_s": "rad/s",
    },
    "hoist": {
        "mass_kg": "kg", "gravity_m_s2": "m/s2", "radius_m": "m",
        "counterweight_kg": "kg", "brake_torque_nm": "N*m", "speed_m_s": "m/s",
    },
    "positioning": {
        "mass_kg": "kg", "inertia_kg_m2": "kg*m2", "stroke_m": "m",
        "acceleration_m_s2": "m/s2", "deceleration_m_s2": "m/s2",
        "dwell_s": "s", "precision_m": "m", "friction_nm": "N*m",
    },
    "winding": {
        "tension_n": "N", "radius_min_m": "m", "radius_max_m": "m",
        "width_m": "m", "line_speed_m_s": "m/s", "inertia_kg_m2": "kg*m2",
        "taper": "1",
    },
    "multi_axis": {
        "sync_tolerance_rad": "rad", "coupling_stiffness_nm_rad": "N*m/rad",
        "max_speed_rad_s": "rad/s",
    },
}
LAWS = {
    "conveyor": "constant_plus_gravity",
    "pump": "affinity_law",
    "fan": "affinity_law",
    "compressor": "declared_pressure_flow",
    "hoist": "gravity",
    "positioning": "motion_profile",
    "winding": "variable_radius_tension",
    "multi_axis": "coordinated_axes",
}
ENVELOPE_KEYS = {"max_speed_rad_s": "rad/s", "max_torque_nm": "N*m", "max_power_w": "W", "max_acceleration_rad_s2": "rad/s2"}


def _error(code: str, message: str, path: str = "") -> None:
    raise EngineeringError(code, message, path=path)


def _text(value: Any, path: str) -> str:
    if not isinstance(value, str) or not value:
        _error("APPLICATION_PARAMETER_INVALID", "Texto requerido", path)
    return value


def _decimal(value: Any, path: str) -> Decimal:
    if not isinstance(value, str):
        _error("APPLICATION_PARAMETER_INVALID", "Cadena decimal requerida", path)
    try:
        result = Decimal(value)
    except InvalidOperation as error:
        raise EngineeringError("APPLICATION_PARAMETER_INVALID", "Decimal inválido", path=path) from error
    if not result.is_finite():
        _error("APPLICATION_PARAMETER_INVALID", "Decimal no finito", path)
    ensure_representable(result, code="APPLICATION_PARAMETER_INVALID", path=path)
    return result


def _request_decimal(value: Any, path: str) -> Decimal:
    """Parses a request-level decimal string (or finite number) with limits."""
    if isinstance(value, bool) or not isinstance(value, (str, int, float, Decimal)):
        _error("APPLICATION_PARAMETER_INVALID", "Decimal requerido", path)
    return _decimal(str(value), path)


def _number(obj: Any, path: str, expected_unit: str | None = None) -> Decimal:
    if not isinstance(obj, dict):
        _error("APPLICATION_PARAMETER_INVALID", "Objeto de valor requerido", path)
    if not obj.get("unit"):
        _error("APPLICATION_PARAMETER_INVALID", "Unidad requerida", path)
    if expected_unit and obj["unit"] != expected_unit:
        _error("APPLICATION_PARAMETER_INVALID", f"Unidad esperada {expected_unit}", f"{path}/unit")
    if not obj.get("source_ref"):
        _error("APPLICATION_PARAMETER_INVALID", "Fuente requerida", f"{path}/source_ref")
    if obj.get("data_class") not in {"declarado", "calculado", "simulado", "estimado", "medido", "seleccionado"}:
        _error("APPLICATION_PARAMETER_INVALID", "Clase de dato inválida", f"{path}/data_class")
    return _decimal(obj.get("value"), f"{path}/value")


def _fmt(value: Decimal, places: int = 6) -> str:
    return format_decimal(value, code="APPLICATION_PARAMETER_INVALID", places=places)


def _result(value: Decimal, unit: str, *, validity: str = "nominal") -> dict[str, Any]:
    return {"value": _fmt(value), "unit": unit, "data_class": "calculado", "validity": validity}


def validate_application(document: dict[str, Any], *, project: dict[str, Any] | None = None, validate_integrity: bool = True) -> None:
    if not isinstance(document, dict) or document.get("schema_version") != SCHEMA_APPLICATION:
        _error("APPLICATION_SCHEMA_UNSUPPORTED", "Contrato de aplicación no admitido", "/schema_version")
    if validate_integrity:
        for key in ("record_id", "revision", "status", "created_by", "created_at", "provenance"):
            if key not in document:
                _error("APPLICATION_SCHEMA_INVALID", f"Campo requerido: {key}", f"/{key}")
        if not verify_document(document):
            _error("APPLICATION_INTEGRITY_MISMATCH", "El hash de la aplicación no coincide", "/content_hash")
    application = document.get("application")
    if not isinstance(application, dict):
        _error("APPLICATION_SCHEMA_INVALID", "Bloque application requerido", "/application")
    kind = application.get("kind")
    if kind not in KINDS:
        _error("APPLICATION_KIND_UNSUPPORTED", "Tipo de aplicación no admitido", "/application/kind")
    if application.get("application_id") != document.get("record_id"):
        _error("APPLICATION_SCHEMA_INVALID", "application_id debe coincidir con record_id", "/application/application_id")
    for key in ("project_id", "installation_id", "asset_id", "model_version", "status"):
        _text(application.get(key), f"/application/{key}")
    if application["model_version"] != f"controlcore.application.{kind}/1":
        _error("APPLICATION_MODEL_UNSUPPORTED", "Versión de modelo no admitida", "/application/model_version")
    if kind == "compressor" and application.get("compressor_type") not in {"reciprocating", "screw", "scroll", "centrifugal"}:
        _error("APPLICATION_PARAMETER_INVALID", "Tipo funcional de compresor no declarado", "/application/compressor_type")
    parameters = document.get("parameters")
    if not isinstance(parameters, dict):
        _error("APPLICATION_SCHEMA_INVALID", "parameters requerido", "/parameters")
    optional_parameters = {
        "compressor": {"thermodynamic_model", "suction_temperature_k", "specific_heat_ratio", "gas_constant_j_kg_k"},
        "positioning": {"drive_radius_m", "angular_acceleration_rad_s2"},
        "multi_axis": {"coupling_damping_nms_rad"},
    }.get(kind, set()) | {"inertia_kg_m2"}
    allowed = set(SCHEMAS[kind]) | optional_parameters
    for name in parameters:
        if name not in allowed:
            _error("APPLICATION_PARAMETER_INVALID", f"Parámetro no admitido para {kind}", f"/parameters/{name}")
    values: dict[str, Decimal] = {}
    for name, unit in SCHEMAS[kind].items():
        if name not in parameters:
            _error("APPLICATION_PARAMETER_INVALID", f"Parámetro requerido: {name}", f"/parameters/{name}")
        values[name] = _number(parameters[name], f"/parameters/{name}", unit)

    def require_positive(name: str, label: str) -> None:
        if values[name] <= 0:
            _error("APPLICATION_PARAMETER_INVALID", f"{label} positivo requerido", f"/parameters/{name}")

    def require_nonnegative(name: str, label: str) -> None:
        if values[name] < 0:
            _error("APPLICATION_PARAMETER_INVALID", f"{label} no puede ser negativo", f"/parameters/{name}")

    if kind == "conveyor":
        require_nonnegative("mass_kg", "La masa")
        require_nonnegative("belt_speed_m_s", "La velocidad de banda")
        require_nonnegative("friction_coefficient", "El coeficiente de fricción")
        require_positive("pulley_radius_m", "El radio de polea")
    elif kind == "pump":
        require_nonnegative("flow_m3_s", "El caudal")
        require_nonnegative("head_m", "La altura")
        require_nonnegative("static_head_m", "La altura estática")
        require_positive("density_kg_m3", "La densidad")
        require_positive("rated_speed_rad_s", "La velocidad nominal")
    elif kind == "fan":
        require_nonnegative("flow_m3_s", "El caudal")
        require_nonnegative("pressure_pa", "La presión")
        require_positive("density_kg_m3", "La densidad")
        require_positive("rated_speed_rad_s", "La velocidad nominal")
    elif kind == "compressor":
        require_nonnegative("flow_m3_s", "El caudal")
        require_positive("rated_speed_rad_s", "La velocidad nominal")
    elif kind == "hoist":
        require_nonnegative("mass_kg", "La masa")
        require_nonnegative("counterweight_kg", "El contrapeso")
        require_positive("gravity_m_s2", "La gravedad")
        require_positive("radius_m", "El radio")
        require_nonnegative("brake_torque_nm", "El par de freno")
        require_nonnegative("speed_m_s", "La velocidad")
    elif kind == "positioning":
        require_nonnegative("mass_kg", "La masa")
        require_nonnegative("inertia_kg_m2", "La inercia")
        require_nonnegative("stroke_m", "La carrera")
        require_nonnegative("acceleration_m_s2", "La aceleración")
        require_nonnegative("deceleration_m_s2", "La desaceleración")
        require_nonnegative("dwell_s", "La permanencia")
        require_positive("precision_m", "La precisión")
        require_nonnegative("friction_nm", "La fricción")
    elif kind == "winding":
        require_nonnegative("tension_n", "La tensión")
        require_positive("radius_min_m", "El radio mínimo")
        require_positive("radius_max_m", "El radio máximo")
        require_positive("width_m", "El ancho")
        require_nonnegative("line_speed_m_s", "La velocidad de línea")
        require_nonnegative("inertia_kg_m2", "La inercia")
    elif kind == "multi_axis":
        require_positive("sync_tolerance_rad", "La tolerancia de sincronización")
        require_nonnegative("coupling_stiffness_nm_rad", "La rigidez de acoplamiento")
        require_positive("max_speed_rad_s", "La velocidad máxima")
    if "inertia_kg_m2" in parameters and "inertia_kg_m2" not in SCHEMAS[kind]:
        inertia = _number(parameters["inertia_kg_m2"], "/parameters/inertia_kg_m2", "kg*m2")
        if inertia <= 0:
            _error("APPLICATION_PARAMETER_INVALID", "Inercia positiva requerida", "/parameters/inertia_kg_m2")
    if "coupling_damping_nms_rad" in parameters:
        damping_parameter = _number(
            parameters["coupling_damping_nms_rad"],
            "/parameters/coupling_damping_nms_rad",
            "N*m*s/rad",
        )
        if damping_parameter < 0:
            _error("APPLICATION_PARAMETER_INVALID", "El amortiguamiento no puede ser negativo", "/parameters/coupling_damping_nms_rad")
    ratio = Decimal(1)
    if "gear_ratio" in parameters:
        ratio = _number(parameters["gear_ratio"], "/parameters/gear_ratio", "1")
        if ratio <= 0:
            _error("APPLICATION_PARAMETER_INVALID", "Relación positiva requerida", "/parameters/gear_ratio")
    if "gear_efficiency" in parameters:
        efficiency = _number(parameters["gear_efficiency"], "/parameters/gear_efficiency", "1")
        if not Decimal(0) < efficiency <= Decimal(1):
            _error("APPLICATION_PARAMETER_INVALID", "Eficiencia fuera de (0,1]", "/parameters/gear_efficiency")
    if "efficiency" in parameters:
        efficiency = _number(parameters["efficiency"], "/parameters/efficiency", "1")
        if not Decimal(0) < efficiency <= Decimal(1):
            _error("APPLICATION_PARAMETER_INVALID", "Eficiencia fuera de (0,1]", "/parameters/efficiency")
    if kind == "compressor":
        suction = _number(parameters["suction_pressure_pa"], "/parameters/suction_pressure_pa", "Pa")
        discharge = _number(parameters["discharge_pressure_pa"], "/parameters/discharge_pressure_pa", "Pa")
        if suction <= 0:
            _error("APPLICATION_PARAMETER_INVALID", "Presión absoluta de aspiración positiva requerida", "/parameters/suction_pressure_pa")
        mode = _compressor_mode(parameters)
        if mode != "flow_work":
            if discharge <= suction:
                _error("APPLICATION_PARAMETER_INVALID", "La descarga debe superar la aspiración", "/parameters/discharge_pressure_pa")
            temperature = _number(parameters.get("suction_temperature_k"), "/parameters/suction_temperature_k", "K")
            gamma = _number(parameters.get("specific_heat_ratio"), "/parameters/specific_heat_ratio", "1")
            gas_constant = _number(parameters.get("gas_constant_j_kg_k"), "/parameters/gas_constant_j_kg_k", "J/(kg*K)")
            if temperature <= 0:
                _error("APPLICATION_PARAMETER_INVALID", "Temperatura de aspiración positiva requerida", "/parameters/suction_temperature_k")
            if gamma <= 1:
                _error("APPLICATION_PARAMETER_INVALID", "Relación de calores específicos mayor que 1 requerida", "/parameters/specific_heat_ratio")
            if gas_constant <= 0:
                _error("APPLICATION_PARAMETER_INVALID", "Constante específica del gas positiva requerida", "/parameters/gas_constant_j_kg_k")
    if kind == "positioning":
        # F01: linear acceleration and rotational inertia need an explicit
        # kinematic link. Either a drive radius or an angular acceleration is
        # accepted; legacy documents lacking both remain storable but cannot
        # be evaluated without silently reinterpreting units.
        if "drive_radius_m" in parameters:
            radius = _number(parameters["drive_radius_m"], "/parameters/drive_radius_m", "m")
            if radius <= 0:
                _error("APPLICATION_PARAMETER_INVALID", "Radio de accionamiento positivo requerido", "/parameters/drive_radius_m")
        if "angular_acceleration_rad_s2" in parameters:
            _number(parameters["angular_acceleration_rad_s2"], "/parameters/angular_acceleration_rad_s2", "rad/s2")
    if kind == "winding":
        if _number(parameters["radius_min_m"], "/parameters/radius_min_m", "m") >= _number(parameters["radius_max_m"], "/parameters/radius_max_m", "m"):
            _error("APPLICATION_PARAMETER_INVALID", "Rango de radio inválido", "/parameters/radius_max_m")
    if kind == "multi_axis":
        axes = application.get("axes")
        if not isinstance(axes, list) or len(axes) < 2:
            _error("APPLICATION_PARAMETER_INVALID", "Multieje requiere al menos dos ejes", "/application/axes")
        axis_ids = set()
        for index, axis in enumerate(axes):
            axis_id = _text(axis.get("axis_id"), f"/application/axes/{index}/axis_id")
            if axis_id in axis_ids:
                _error("APPLICATION_PARAMETER_INVALID", "Eje duplicado", f"/application/axes/{index}/axis_id")
            axis_ids.add(axis_id)
            axis_inertia = _number(axis.get("inertia_kg_m2"), f"/application/axes/{index}/inertia_kg_m2", "kg*m2")
            axis_speed = _number(axis.get("max_speed_rad_s"), f"/application/axes/{index}/max_speed_rad_s", "rad/s")
            axis_torque = _number(axis.get("max_torque_nm"), f"/application/axes/{index}/max_torque_nm", "N*m")
            if axis_inertia <= 0:
                _error("APPLICATION_PARAMETER_INVALID", "Inercia del eje positiva requerida", f"/application/axes/{index}/inertia_kg_m2")
            if axis_speed <= 0:
                _error("APPLICATION_PARAMETER_INVALID", "Velocidad máxima del eje positiva requerida", f"/application/axes/{index}/max_speed_rad_s")
            if axis_torque <= 0:
                _error("APPLICATION_PARAMETER_INVALID", "Par máximo del eje positivo requerido", f"/application/axes/{index}/max_torque_nm")
            for name, unit in (("ratio", "1"), ("offset_rad", "rad"), ("following_error_limit_rad", "rad")):
                if name in axis:
                    value = _number(axis[name], f"/application/axes/{index}/{name}", unit)
                    if name == "ratio" and value <= 0:
                        _error("APPLICATION_PARAMETER_INVALID", "Relación positiva requerida", f"/application/axes/{index}/ratio")
                    if name == "following_error_limit_rad" and value <= 0:
                        _error("APPLICATION_PARAMETER_INVALID", "Límite de seguimiento positivo requerido", f"/application/axes/{index}/following_error_limit_rad")
        relations = application.get("kinematic_relations", [])
        if not isinstance(relations, list):
            _error("APPLICATION_SCHEMA_INVALID", "kinematic_relations debe ser lista", "/application/kinematic_relations")
        relation_ids = set()
        for index, relation in enumerate(relations):
            if not isinstance(relation, dict):
                _error("APPLICATION_SCHEMA_INVALID", "Relación inválida", f"/application/kinematic_relations/{index}")
            relation_id = _text(relation.get("relation_id"), f"/application/kinematic_relations/{index}/relation_id")
            if relation_id in relation_ids:
                _error("APPLICATION_PARAMETER_INVALID", "Relación duplicada", f"/application/kinematic_relations/{index}/relation_id")
            relation_ids.add(relation_id)
            if relation.get("kind") not in {"rigid_gearing", "flexible_coupling"}:
                _error("APPLICATION_PARAMETER_INVALID", "Tipo de relación inválido", f"/application/kinematic_relations/{index}/kind")
            for axis_key in ("master_axis", "follower_axis"):
                if relation.get(axis_key) not in axis_ids:
                    _error("APPLICATION_REFERENCE_MISSING", "Eje de relación inexistente", f"/application/kinematic_relations/{index}/{axis_key}")
            for name, unit in (("ratio", "1"), ("offset_rad", "rad"), ("stiffness_nm_rad", "N*m/rad"), ("damping_nms_rad", "N*m*s/rad")):
                if name in relation:
                    value = _number(relation[name], f"/application/kinematic_relations/{index}/{name}", unit)
                    if name == "ratio" and value <= 0:
                        _error("APPLICATION_PARAMETER_INVALID", "Relación positiva requerida", f"/application/kinematic_relations/{index}/{name}")
                    if value < 0 and name != "offset_rad":
                        _error("APPLICATION_PARAMETER_INVALID", "Valor negativo no admitido", f"/application/kinematic_relations/{index}/{name}")
    envelope = document.get("operating_envelope")
    if not isinstance(envelope, dict):
        _error("APPLICATION_SCHEMA_INVALID", "operating_envelope requerido", "/operating_envelope")
    for key, unit in ENVELOPE_KEYS.items():
        if key not in envelope:
            _error("APPLICATION_PARAMETER_INVALID", f"Envolvente requiere {key}", f"/operating_envelope/{key}")
        value = _number(envelope[key], f"/operating_envelope/{key}", unit)
        if value < 0:
            _error("APPLICATION_PARAMETER_INVALID", "Límite de envolvente no negativo requerido", f"/operating_envelope/{key}")
    temperature_range = envelope.get("temperature_range_c")
    if temperature_range is not None:
        if not isinstance(temperature_range, dict):
            _error("APPLICATION_SCHEMA_INVALID", "temperature_range_c debe ser objeto", "/operating_envelope/temperature_range_c")
        low = _number(temperature_range.get("min"), "/operating_envelope/temperature_range_c/min", "C")
        high = _number(temperature_range.get("max"), "/operating_envelope/temperature_range_c/max", "C")
        if low > high:
            _error("APPLICATION_PARAMETER_INVALID", "Rango de temperatura invertido", "/operating_envelope/temperature_range_c")
    interlocks = envelope.get("interlocks")
    if interlocks is not None and (
        not isinstance(interlocks, list)
        or any(not isinstance(item, str) or not item for item in interlocks)
    ):
        _error("APPLICATION_SCHEMA_INVALID", "interlocks debe ser lista de referencias", "/operating_envelope/interlocks")
    if document.get("interface") is not None:
        interface = document["interface"]
        if not isinstance(interface, dict):
            _error("APPLICATION_SCHEMA_INVALID", "interface debe ser objeto", "/interface")
        for key in ("inputs", "outputs", "axis_refs"):
            if key in interface and not isinstance(interface[key], list):
                _error("APPLICATION_SCHEMA_INVALID", f"interface.{key} debe ser lista", f"/interface/{key}")
    binding = document.get("simulation_binding")
    if not isinstance(binding, dict):
        _error("APPLICATION_SCHEMA_INVALID", "simulation_binding requerido", "/simulation_binding")
    if not isinstance(binding.get("model_ref"), dict) or not binding["model_ref"].get("id"):
        _error("APPLICATION_MODEL_MISSING", "Vínculo de modelo ausente", "/simulation_binding/model_ref")
    if not isinstance(binding.get("scenario_ref"), dict) or not binding["scenario_ref"].get("id"):
        _error("APPLICATION_SCENARIO_MISSING", "Vínculo de escenario ausente", "/simulation_binding/scenario_ref")
    if binding.get("data_mode") not in {"simulado", "fisico", "declarado"}:
        _error("APPLICATION_PARAMETER_INVALID", "Modo de dato inválido", "/simulation_binding/data_mode")
    if binding.get("data_mode") == "simulado" and (
        not isinstance(binding.get("seed"), int) or isinstance(binding.get("seed"), bool)
    ):
        _error("APPLICATION_PARAMETER_INVALID", "Escenario simulado sin semilla", "/simulation_binding/seed")
    if binding.get("clock_domain") not in {"simulated", "real", "accelerated", "paused"}:
        _error("APPLICATION_PARAMETER_INVALID", "Dominio de reloj inválido", "/simulation_binding/clock_domain")
    if "time_scale" in binding:
        if not isinstance(binding["time_scale"], str):
            _error("APPLICATION_PARAMETER_INVALID", "time_scale debe ser cadena decimal", "/simulation_binding/time_scale")
        scale = _request_decimal(binding["time_scale"], "/simulation_binding/time_scale")
        if scale <= 0:
            _error("APPLICATION_PARAMETER_INVALID", "time_scale positivo requerido", "/simulation_binding/time_scale")
    constraints = document.get("constraints", {})
    if not isinstance(constraints, dict):
        _error("APPLICATION_SCHEMA_INVALID", "constraints debe ser objeto", "/constraints")
    if constraints.get("interlocks") is not None and (
        not isinstance(constraints.get("interlocks"), list)
        or any(not isinstance(item, str) or not item for item in constraints["interlocks"])
    ):
        _error("APPLICATION_SCHEMA_INVALID", "constraints.interlocks debe ser lista de referencias", "/constraints/interlocks")
    if "coupling_damping_nms_rad" in constraints:
        damping = _request_decimal(constraints["coupling_damping_nms_rad"], "/constraints/coupling_damping_nms_rad")
        if damping < 0:
            _error("APPLICATION_PARAMETER_INVALID", "El amortiguamiento no puede ser negativo", "/constraints/coupling_damping_nms_rad")
    if project is not None:
        if application["project_id"] != project.get("record_id"):
            _error("APPLICATION_PROJECT_MISMATCH", "La aplicación no pertenece al proyecto", "/application/project_id")
        if application["installation_id"] not in {item["installation_id"] for item in project.get("installations", [])}:
            _error("APPLICATION_REFERENCE_MISSING", "Instalación inexistente", "/application/installation_id")
        if application["asset_id"] not in {item["asset_id"] for item in project.get("assets", [])}:
            _error("APPLICATION_REFERENCE_MISSING", "Equipo inexistente", "/application/asset_id")


def _param(document: dict[str, Any], name: str) -> Decimal:
    return _number(document["parameters"][name], f"/parameters/{name}")


def _rated_speed(document: dict[str, Any]) -> Decimal:
    kind = document["application"]["kind"]
    if "rated_speed_rad_s" in document["parameters"]:
        return _param(document, "rated_speed_rad_s")
    if kind == "conveyor":
        radius = _param(document, "pulley_radius_m")
        return _param(document, "belt_speed_m_s") / radius if radius else Decimal(0)
    if kind == "hoist":
        radius = _param(document, "radius_m")
        return _param(document, "speed_m_s") / radius if radius else Decimal(0)
    if kind == "winding":
        radius = (_param(document, "radius_min_m") + _param(document, "radius_max_m")) / 2
        return _param(document, "line_speed_m_s") / radius if radius else Decimal(0)
    return Decimal(0)


def _compressor_mode(parameters: dict[str, Any]) -> str:
    """Select the compression model without breaking legacy documents.

    An explicit ``thermodynamic_model`` always wins. When it is absent and the
    three ideal-gas properties are declared, the scientifically general
    isentropic model is the default; documents without those properties keep
    the legacy ``flow_work`` approximation, which is only valid for a small
    pressure ratio.
    """
    mode = parameters.get("thermodynamic_model")
    if mode is None:
        required = ("suction_temperature_k", "specific_heat_ratio",
                    "gas_constant_j_kg_k")
        if all(name in parameters for name in required):
            return "isentropic"
        return "flow_work"
    if not isinstance(mode, str) or mode not in {"flow_work", "isentropic", "polytropic"}:
        _error("APPLICATION_PARAMETER_INVALID", "Modelo termodinámico no admitido", "/parameters/thermodynamic_model")
    return mode


def _compressor_model(document: dict[str, Any], speed_rad_s: Decimal) -> tuple[Decimal, Decimal, list[str], dict[str, Any]]:
    """Compressor load law with an explicit thermodynamic option.

    ``flow_work`` preserves the legacy Q*delta_p approximation. The
    ``isentropic`` and ``polytropic`` modes use an ideal gas with constant
    cp, absolute suction pressure, suction temperature and the declared gas
    constant. Volumetric flow is referenced to suction at rated speed and
    scales with speed (positive displacement and centrifugal affinity).
    """
    parameters = document["parameters"]
    flow_rated = _param(document, "flow_m3_s")
    suction = _param(document, "suction_pressure_pa")
    discharge = _param(document, "discharge_pressure_pa")
    if suction <= 0:
        _error("APPLICATION_PARAMETER_INVALID", "Presión absoluta de aspiración positiva requerida", "/parameters/suction_pressure_pa")
    if discharge < suction:
        _error("APPLICATION_PARAMETER_INVALID", "Presión de descarga menor que aspiración", "/parameters/discharge_pressure_pa")
    rated = _param(document, "rated_speed_rad_s")
    if rated <= 0:
        _error("APPLICATION_PARAMETER_INVALID", "Velocidad nominal positiva requerida", "/parameters/rated_speed_rad_s")
    efficiency = _param(document, "efficiency")
    compressor_type = document["application"].get("compressor_type")
    centrifugal = compressor_type == "centrifugal"
    speed_ratio = speed_rad_s / rated
    if centrifugal:
        discharge_effective = suction + (discharge - suction) * speed_ratio * speed_ratio
    else:
        discharge_effective = discharge
    mode = _compressor_mode(parameters)
    selection = ("explicit" if "thermodynamic_model" in parameters
                 else ("gas_properties" if mode == "isentropic" else "legacy"))
    pressure_ratio = discharge_effective / suction
    if mode == "flow_work":
        flow = flow_rated * speed_ratio
        power = flow * (discharge_effective - suction) / efficiency
        if speed_rad_s > 0:
            torque = power / speed_rad_s
        elif centrifugal:
            torque = Decimal(0)
        else:
            torque = flow_rated * (discharge - suction) / (efficiency * rated)
        details = {
            "model": mode,
            "model_selection": selection,
            "domain": "incompressible/low pressure ratio; Q*delta_p approximation",
            "pressure_ratio": _fmt(pressure_ratio),
            "mass_flow_kg_s": None,
            "specific_work_j_kg": None,
            "discharge_temperature_k": None,
        }
        return torque, power, [], details
    if mode not in {"isentropic", "polytropic"}:
        _error("APPLICATION_PARAMETER_INVALID", "Modelo termodinámico no admitido", "/parameters/thermodynamic_model")
    if discharge_effective < suction:
        _error("APPLICATION_PARAMETER_INVALID", "La descarga debe superar la aspiración", "/parameters/discharge_pressure_pa")
    temperature = _number(parameters.get("suction_temperature_k"), "/parameters/suction_temperature_k", "K")
    gamma = _number(parameters.get("specific_heat_ratio"), "/parameters/specific_heat_ratio", "1")
    gas_constant = _number(parameters.get("gas_constant_j_kg_k"), "/parameters/gas_constant_j_kg_k", "J/(kg*K)")
    if temperature <= 0 or gamma <= 1 or gas_constant <= 0:
        _error("APPLICATION_PARAMETER_INVALID", "Propiedades del gas fuera de dominio", "/parameters")
    ratio = float(pressure_ratio)
    if mode == "isentropic":
        exponent = float((gamma - Decimal(1)) / gamma)
        ideal_ratio = ratio ** exponent - 1.0
        specific_work = float(gamma * gas_constant / (gamma - Decimal(1)) * temperature) * ideal_ratio / float(efficiency)
        discharge_temperature = float(temperature) * (1.0 + ideal_ratio / float(efficiency))
    else:
        exponent = float((gamma - Decimal(1)) / (gamma * efficiency))
        ratio_term = ratio ** exponent
        specific_work = float(gamma * gas_constant / (gamma - Decimal(1)) * temperature) * (ratio_term - 1.0)
        discharge_temperature = float(temperature) * ratio_term
    specific_work_decimal = Decimal(str(specific_work))
    density = suction / (gas_constant * temperature)
    mass_flow = flow_rated * density * speed_ratio
    power = mass_flow * specific_work_decimal
    if speed_rad_s > 0:
        torque = power / speed_rad_s
    elif centrifugal:
        torque = Decimal(0)
    else:
        torque = flow_rated * density * specific_work_decimal / rated
    details = {
        "model": mode,
        "model_selection": selection,
        "domain": "ideal gas, constant cp, isentropic/polytropic with efficiency",
        "pressure_ratio": _fmt(pressure_ratio),
        "mass_flow_kg_s": _fmt(mass_flow),
        "specific_work_j_kg": _fmt(specific_work_decimal),
        "discharge_temperature_k": _fmt(Decimal(str(discharge_temperature))),
    }
    return torque, power, [], details


def load_torque(document: dict[str, Any], speed_rad_s: Decimal) -> tuple[Decimal, Decimal, list[str]]:
    kind = document["application"]["kind"]
    warnings: list[str] = []
    ratio = _param(document, "gear_ratio") if "gear_ratio" in document["parameters"] else Decimal(1)
    efficiency = _param(document, "gear_efficiency") if "gear_efficiency" in document["parameters"] else Decimal(1)
    if kind == "conveyor":
        mass = _param(document, "mass_kg")
        radius = _param(document, "pulley_radius_m")
        friction = _param(document, "friction_coefficient")
        angle = _param(document, "incline_deg") * Decimal(str(math.pi / 180.0))
        gravity = Decimal("9.80665")
        force = mass * gravity * (friction * Decimal(str(math.cos(float(angle)))) + Decimal(str(math.sin(float(angle)))))
        torque = force * radius / (ratio * efficiency)
        return torque, torque * speed_rad_s * ratio, warnings
    if kind in {"pump", "fan"}:
        rated = _param(document, "rated_speed_rad_s")
        if rated <= 0:
            _error("APPLICATION_PARAMETER_INVALID", "Velocidad nominal requerida", "/parameters/rated_speed_rad_s")
        speed_ratio = speed_rad_s / rated
        if kind == "pump":
            flow = _param(document, "flow_m3_s") * speed_ratio
            head = _param(document, "head_m") * speed_ratio * speed_ratio
            hydraulic = _param(document, "density_kg_m3") * Decimal("9.80665") * flow * head
        else:
            flow = _param(document, "flow_m3_s") * speed_ratio
            pressure = _param(document, "pressure_pa") * speed_ratio * speed_ratio
            hydraulic = flow * pressure
        efficiency_pump = _param(document, "efficiency")
        power = hydraulic / efficiency_pump
        torque = power / speed_rad_s if speed_rad_s else Decimal(0)
        return torque, power, warnings
    if kind == "compressor":
        torque, power, warnings, _details = _compressor_model(document, speed_rad_s)
        return torque, power, warnings
    if kind == "hoist":
        mass = _param(document, "mass_kg") - _param(document, "counterweight_kg")
        torque = mass * _param(document, "gravity_m_s2") * _param(document, "radius_m") / (ratio * efficiency)
        return torque, torque * speed_rad_s * ratio, warnings
    if kind == "positioning":
        inertia = _param(document, "inertia_kg_m2")
        if "angular_acceleration_rad_s2" in document["parameters"]:
            angular_acceleration = _param(document, "angular_acceleration_rad_s2")
        elif "drive_radius_m" in document["parameters"]:
            radius = _param(document, "drive_radius_m")
            if radius <= 0:
                _error("APPLICATION_PARAMETER_INVALID", "Radio de accionamiento positivo requerido", "/parameters/drive_radius_m")
            # Explicit kinematic relation: alpha = a_linear / r_drive.
            angular_acceleration = _param(document, "acceleration_m_s2") / radius
        else:
            _error(
                "APPLICATION_PARAMETER_INVALID",
                "Posicionamiento requiere drive_radius_m o angular_acceleration_rad_s2",
                "/parameters/drive_radius_m",
            )
        torque = inertia * angular_acceleration + _param(document, "friction_nm")
        return torque, torque * speed_rad_s, warnings
    if kind == "winding":
        radius = max(_param(document, "radius_min_m"), min(_param(document, "radius_max_m"), _param(document, "radius_min_m")))
        if speed_rad_s > 0:
            radius = max(_param(document, "radius_min_m"), min(_param(document, "radius_max_m"), _param(document, "line_speed_m_s") / speed_rad_s))
        torque = _param(document, "tension_n") * radius
        return torque, torque * speed_rad_s, warnings
    if kind == "multi_axis":
        total_torque = Decimal(0)
        total_power = Decimal(0)
        for axis in document["application"]["axes"]:
            torque = _number(axis["max_torque_nm"], "/axes/max_torque_nm")
            total_torque += torque
            total_power += torque * speed_rad_s
        return total_torque, total_power, warnings
    _error("APPLICATION_KIND_UNSUPPORTED", "Tipo sin ley de carga", "/application/kind")
    return Decimal(0), Decimal(0), warnings


def evaluate(document: dict[str, Any], speed_rad_s: Decimal | str | float) -> dict[str, Any]:
    speed = speed_rad_s if isinstance(speed_rad_s, Decimal) else _request_decimal(speed_rad_s, "/speed_rad_s")
    if not speed.is_finite():
        _error("APPLICATION_PARAMETER_INVALID", "Velocidad no finita", "/speed_rad_s")
    ensure_representable(speed, code="APPLICATION_PARAMETER_INVALID", path="/speed_rad_s")
    if speed < 0:
        _error("APPLICATION_PARAMETER_INVALID", "Velocidad negativa fuera del modelo", "/speed_rad_s")
    kind = document["application"]["kind"]
    process_details: dict[str, Any] | None = None
    if kind == "compressor":
        torque, power, warnings, process_details = _compressor_model(document, speed)
    else:
        torque, power, warnings = load_torque(document, speed)
    envelope = document["operating_envelope"]
    max_speed = _number(envelope["max_speed_rad_s"], "/operating_envelope/max_speed_rad_s")
    max_torque = _number(envelope["max_torque_nm"], "/operating_envelope/max_torque_nm")
    max_power = _number(envelope["max_power_w"], "/operating_envelope/max_power_w")
    validity = "nominal"
    if speed > max_speed:
        validity = "fuera_de_dominio"; warnings.append("velocidad fuera de envolvente")
    if abs(torque) > max_torque:
        validity = "fuera_de_dominio"; warnings.append("par fuera de envolvente")
    if abs(power) > max_power:
        validity = "fuera_de_dominio"; warnings.append("potencia fuera de envolvente")
    assumptions: list[str] = []
    formula_version = 1
    if kind == "compressor" and process_details is not None:
        rated = _param(document, "rated_speed_rad_s")
        if speed > rated:
            validity = "fuera_de_dominio"
            warnings.append("velocidad por encima de la nominal del compresor")
        mode = process_details["model"]
        if mode == "flow_work":
            formula_version = 2
            assumptions = [
                "Q*delta_p es trabajo de flujo; no modela calor, refrigeración ni propiedades del gas.",
                "Desplazamiento positivo: Q proporcional a la velocidad y delta_p constante.",
                "Centrífugo: Q proporcional a la velocidad y delta_p proporcional al cuadrado.",
                "La potencia es de eje; el par en retención es el par estático del modelo.",
            ]
        else:
            formula_version = 3
            assumptions = [
                "Gas ideal con cp constante; se requieren mapas de fabricante fuera de este dominio.",
                "Flujo volumétrico referido a la aspiración y proporcional a la velocidad.",
                "Presión de aspiración absoluta; la relación de presiones incluye la descarga efectiva.",
            ]
            if mode == "isentropic":
                assumptions.append("Compresión adiabática con eficiencia isentrópica declarada.")
            else:
                assumptions.append("Eficiencia politrópica declarada; exponente derivado de gamma y la eficiencia.")
            if document["application"].get("compressor_type") == "centrifugal":
                assumptions.append("Centrífugo: la elevación de presión sigue la ley de afinidad cuadrática; a velocidad nula el trabajo es cero.")
            else:
                assumptions.append("Desplazamiento positivo: relación de presiones constante y par de retención estático.")
    result = {
        "speed_rad_s": _result(speed, "rad/s", validity=validity),
        "load_torque_nm": _result(torque, "N*m", validity=validity),
        "load_power_w": _result(power, "W", validity=validity),
        "validity": {"domain": validity, "warnings": warnings},
        "law": LAWS[kind],
        "formula_ref": f"controlcore.application.load/{kind}@{formula_version}",
        "assumptions": assumptions,
    }
    if process_details is not None:
        result["process_details"] = process_details
    return result


def _simulation_inertia(document: dict[str, Any], ratio: Decimal) -> Decimal:
    """F10: only declared or mechanically derived inertia is accepted.

    Mass-derived inertias are load-side and are reflected to the motor by
    ratio^2; an explicit inertia_kg_m2 is taken as already motor-referred.
    """
    parameters = document["parameters"]
    if "inertia_kg_m2" in parameters:
        inertia = _param(document, "inertia_kg_m2")
    elif "mass_kg" in parameters and "pulley_radius_m" in parameters:
        inertia = _param(document, "mass_kg") * _param(document, "pulley_radius_m") ** 2 / (ratio * ratio)
    elif "mass_kg" in parameters and "radius_m" in parameters:
        mass = _param(document, "mass_kg")
        if "counterweight_kg" in parameters:
            mass += _param(document, "counterweight_kg")
        inertia = mass * _param(document, "radius_m") ** 2 / (ratio * ratio)
    else:
        _error(
            "APPLICATION_PARAMETER_INVALID",
            "Simulación requiere inertia_kg_m2 o una relación masa-radio declarada",
            "/parameters/inertia_kg_m2",
        )
    if inertia <= 0:
        _error("APPLICATION_PARAMETER_INVALID", "Inercia positiva requerida", "/parameters/inertia_kg_m2")
    return inertia


def simulate(document: dict[str, Any], *, speed_rad_s: str = "0", steps: int = 10000, dt_s: str = "0.0001", motor_torque_nm: str | None = None) -> dict[str, Any]:
    """Deterministic first-order mechanical integration of the load model."""
    if isinstance(steps, bool) or not isinstance(steps, int) or steps < 0 or steps > MAX_SIMULATION_STEPS:
        _error("APPLICATION_PARAMETER_INVALID", "Número de pasos fuera de rango", "/steps")
    dt = _request_decimal(dt_s, "/dt_s")
    if dt <= 0:
        _error("APPLICATION_PARAMETER_INVALID", "Paso temporal positivo requerido", "/dt_s")
    speed = _request_decimal(speed_rad_s, "/speed_rad_s")
    if speed < 0:
        _error("APPLICATION_PARAMETER_INVALID", "Velocidad negativa fuera del modelo", "/speed_rad_s")
    ratio = _param(document, "gear_ratio") if "gear_ratio" in document["parameters"] else Decimal(1)
    if ratio <= 0:
        _error("APPLICATION_PARAMETER_INVALID", "Relación positiva requerida", "/parameters/gear_ratio")
    inertia = _simulation_inertia(document, ratio)
    motor_torque = _request_decimal(motor_torque_nm, "/motor_torque_nm") if motor_torque_nm is not None else Decimal(0)
    envelope = document["operating_envelope"]
    max_speed = _number(envelope["max_speed_rad_s"], "/operating_envelope/max_speed_rad_s")
    max_torque = _number(envelope["max_torque_nm"], "/operating_envelope/max_torque_nm")
    max_power = _number(envelope["max_power_w"], "/operating_envelope/max_power_w")
    initial_speed = speed
    peak_speed = speed
    peak_load_speed = speed / ratio
    peak_torque = Decimal(0)
    peak_power = Decimal(0)
    net_energy = Decimal(0)
    activity_energy = Decimal(0)
    motor_energy = Decimal(0)
    projected = False
    diverged = False
    executed = 0
    divergence_limit = max(max_speed * ratio, Decimal(1)) * Decimal(10)
    for executed in range(1, steps + 1):
        torque, power, _warnings = load_torque(document, speed / ratio)
        peak_torque = max(peak_torque, abs(torque))
        peak_power = max(peak_power, abs(power))
        net_energy += power * dt
        activity_energy += abs(power) * dt
        motor_energy += motor_torque * speed * dt
        speed += dt * (motor_torque - torque) / inertia
        if not speed.is_finite() or abs(speed) > divergence_limit:
            diverged = True
            break
        if speed < 0:
            speed = Decimal(0)
            projected = True
        peak_speed = max(peak_speed, speed)
        peak_load_speed = max(peak_load_speed, speed / ratio)
    # Explicit-Euler stability domain: |dT/domega| dt / J < 2 is the
    # linearised necessary condition; the criterion below keeps half of that
    # limit (J / |dT/domega|) and is sampled over the operating envelope.
    slope_max = Decimal(0)
    samples = 32
    for index in range(samples + 1):
        probe = max_speed * Decimal(index) / Decimal(samples)
        delta_speed = max(Decimal("0.001"), abs(probe) * Decimal("0.001"))
        torque_plus = load_torque(document, probe + delta_speed)[0]
        torque_minus = load_torque(document, max(probe - delta_speed, Decimal(0)))[0]
        slope_load = abs(torque_plus - torque_minus) / (Decimal(2) * delta_speed)
        slope_max = max(slope_max, slope_load / ratio)
    dt_limit = inertia / slope_max if slope_max > 0 else None
    stable = dt_limit is None or dt <= dt_limit
    kinetic_initial = Decimal("0.5") * inertia * initial_speed * initial_speed
    kinetic_final = Decimal("0.5") * inertia * speed * speed
    kinetic_change = kinetic_final - kinetic_initial
    energy_error = motor_energy - net_energy - kinetic_change
    energy_scale = max(abs(motor_energy), abs(net_energy), Decimal(1))
    warnings: list[str] = []
    validity = "nominal"
    if diverged:
        validity = "fuera_de_dominio"; warnings.append("divergencia numérica detectada")
    if peak_load_speed > max_speed:
        validity = "fuera_de_dominio"; warnings.append("velocidad fuera de envolvente")
    if peak_torque > max_torque:
        validity = "fuera_de_dominio"; warnings.append("par fuera de envolvente")
    if peak_power > max_power:
        validity = "fuera_de_dominio"; warnings.append("potencia fuera de envolvente")
    if projected:
        warnings.append("velocidad proyectada a cero por el modelo unidireccional")
    if not stable:
        validity = "condicional"
        warnings.append("paso temporal fuera del límite de estabilidad linealizada")
    digest = hashlib.sha256(canonical_json({
        "steps": steps, "executed": executed, "dt_s": _fmt(dt), "motor_torque_nm": _fmt(motor_torque),
        "final_speed": _fmt(speed), "peak_speed": _fmt(peak_speed),
        "peak_torque": _fmt(peak_torque), "net_energy": _fmt(net_energy),
        "activity_energy": _fmt(activity_energy), "energy_error": _fmt(energy_error),
    }).encode()).hexdigest()
    return {
        "data_class": "simulado",
        "steps": steps,
        "steps_executed": executed,
        "dt_s": _fmt(dt),
        "final_speed_rad_s": _fmt(speed),
        "final_load_speed_rad_s": _fmt(speed / ratio),
        "peak_speed_rad_s": _fmt(peak_speed),
        "peak_load_speed_rad_s": _fmt(peak_load_speed),
        "peak_load_torque_nm": _fmt(peak_torque),
        "integrated_energy_j": _fmt(activity_energy),
        "net_energy_j": _fmt(net_energy),
        "activity_energy_j": _fmt(activity_energy),
        "motor_energy_j": _fmt(motor_energy),
        "kinetic_energy_initial_j": _fmt(kinetic_initial),
        "kinetic_energy_final_j": _fmt(kinetic_final),
        "energy_balance_error_j": _fmt(energy_error),
        "energy_balance_relative": _fmt(abs(energy_error) / energy_scale),
        "diverged": diverged,
        "stability": {
            "dt_limit_s": None if dt_limit is None else _fmt(dt_limit),
            "slope_max_nm_s": _fmt(slope_max),
            "sampled_points": samples + 1,
            "criterion": "Euler explícito linealizado; |dT/domega| dt / J <= 1",
            "basis": "estabilidad numérica, no estabilidad física del proceso",
            "valid": stable,
        },
        "trace_sha256": digest,
        "validity": validity,
        "warnings": warnings,
    }


def simulate_core(document: dict[str, Any], *, steps: int = 10000, dt_s: str = "0.001") -> dict[str, Any]:
    """Couple the application load law to a real B7/B9 core family model."""
    try:
        import controlcore_core
    except ImportError as error:  # pragma: no cover
        raise EngineeringError("APPLICATION_CORE_UNAVAILABLE", "Simulador B7/B9 no disponible") from error
    binding = document.get("simulation_binding", {})
    family = binding.get("family")
    variant = binding.get("variant")
    if not family or not variant:
        raise EngineeringError("APPLICATION_MODEL_MISSING", "Vínculo B7/B9 sin familia o variante", path="/simulation_binding")
    if isinstance(steps, bool) or not isinstance(steps, int) or steps <= 0 or steps > MAX_SIMULATION_STEPS:
        raise EngineeringError("APPLICATION_PARAMETER_INVALID", "Pasos fuera de rango", path="/steps")
    dt = _request_decimal(dt_s, "/dt_s")
    # The core advances in whole milliseconds. A step below 1 ms cannot be
    # honoured, so it is rejected instead of being silently clamped with a
    # fictitious trace timestamp (F10).
    if dt < Decimal("0.001") or dt > Decimal("0.01"):
        raise EngineeringError("APPLICATION_PARAMETER_INVALID", "Paso temporal entre 0.001 y 0.01 s", path="/dt_s")
    if dt * 1000 != (dt * 1000).to_integral_value():
        raise EngineeringError("APPLICATION_PARAMETER_INVALID", "El paso temporal debe ser un número entero de milisegundos", path="/dt_s")
    runtime = controlcore_core.Runtime()
    try:
        selection = runtime.family_select(family, variant, "b43-application", 3, "B43 application simulation", "B43-VIRTUAL")
    except Exception as error:
        raise EngineeringError("APPLICATION_MODEL_MISSING", f"Familia/variante B7/B9 no disponible: {family}/{variant}") from error
    if selection.get("accepted") == "false" and selection.get("rejection") != "values did not change":
        raise EngineeringError("APPLICATION_MODEL_MISSING", f"Familia no seleccionable: {selection.get('rejection')}")
    effective = dt
    ratio = _param(document, "gear_ratio") if "gear_ratio" in document["parameters"] else Decimal(1)
    if ratio <= 0:
        raise EngineeringError("APPLICATION_PARAMETER_INVALID", "Relación positiva requerida", path="/parameters/gear_ratio")
    reference = _rated_speed(document)
    if reference <= 0:
        reference = _number(document["operating_envelope"]["max_speed_rad_s"], "/operating_envelope/max_speed_rad_s") / 2
    # _rated_speed is an application/load speed; the core is commanded in
    # motor speed, so the gear ratio is applied once.
    reference_rpm = float(reference * ratio * Decimal("9.549296585513721"))
    runtime.family_command("enable", 0)
    started = runtime.family_command("start", reference_rpm)
    if started.get("accepted") != "true":
        raise EngineeringError("APPLICATION_PARAMETER_INVALID", f"El núcleo rechazó la marcha: {started.get('reason')}")
    trace = []
    net_energy = Decimal(0)
    activity_energy = Decimal(0)
    peak_torque = Decimal(0)
    peak_power = Decimal(0)
    peak_speed = Decimal(0)
    for index in range(steps):
        snapshot = runtime.family_snapshot()
        motor_speed = Decimal(snapshot.get("speed_rpm", "0")) * Decimal("0.10471975511965977")
        peak_speed = max(peak_speed, abs(motor_speed))
        load_speed = motor_speed / ratio if ratio else motor_speed
        torque, power, _warnings = load_torque(document, max(load_speed, Decimal(0)))
        peak_torque = max(peak_torque, abs(torque))
        peak_power = max(peak_power, abs(power))
        net_energy += power * effective
        activity_energy += abs(power) * effective
        runtime.family_set_torque(float(torque))
        runtime.family_advance_ms(int(effective * 1000))
        if index % max(1, steps // 200) == 0:
            trace.append({"t_ms": int((effective * 1000) * index), "speed_rpm": snapshot.get("speed_rpm", "0"), "load_torque_nm": _fmt(torque)})
    snapshot = runtime.family_snapshot()
    envelope = document["operating_envelope"]
    max_speed = _number(envelope["max_speed_rad_s"], "/operating_envelope/max_speed_rad_s")
    max_torque = _number(envelope["max_torque_nm"], "/operating_envelope/max_torque_nm")
    max_power = _number(envelope["max_power_w"], "/operating_envelope/max_power_w")
    warnings: list[str] = []
    validity = "nominal"
    if snapshot.get("protection_trip", "false") == "true":
        validity = "fuera_de_dominio"; warnings.append("protección del núcleo activada")
    if peak_speed / ratio > max_speed:
        validity = "fuera_de_dominio"; warnings.append("velocidad fuera de envolvente")
    if peak_torque > max_torque:
        validity = "fuera_de_dominio"; warnings.append("par fuera de envolvente")
    if peak_power > max_power:
        validity = "fuera_de_dominio"; warnings.append("potencia fuera de envolvente")
    digest = hashlib.sha256(canonical_json(trace).encode()).hexdigest()
    return {
        "data_class": "simulado", "model": "core_family", "family": family, "variant": variant,
        "steps": steps, "dt_s": _fmt(effective),
        "final_speed_rpm": snapshot.get("speed_rpm", "0"),
        "peak_speed_rad_s": _fmt(peak_speed),
        "peak_load_speed_rad_s": _fmt(peak_speed / ratio),
        "state": snapshot.get("state", ""),
        "peak_load_torque_nm": _fmt(peak_torque),
        "integrated_load_energy_j": _fmt(activity_energy),
        "net_load_energy_j": _fmt(net_energy),
        "activity_load_energy_j": _fmt(activity_energy),
        "trace": trace, "trace_sha256": digest,
        "validity": validity,
        "warnings": warnings,
    }


def _axis_value(axis: dict[str, Any], name: str, default: Decimal) -> Decimal:
    value = axis.get(name)
    return _number(value, f"/axes/{name}") if isinstance(value, dict) else default


def simulate_multiaxis_core(
    document: dict[str, Any], *, master_rpm: str = "100", duration_ms: int = 1000,
    fault_axis: int | None = None, fault: str = "", master_position_rad: str | None = None,
    disturbance_axis: int | None = None, disturbance_torque_nm: str | None = None,
    coupling: bool = True, seed: int = 0,
) -> dict[str, Any]:
    """Coordinated simulation over the real C++ MultiAxisRuntime.

    Electronic gearing is enforced by the core (ratio and offset). Flexible
    coupling is applied through each axis external load-torque input before
    every one-millisecond slice, so the coupling torque is part of the same
    deterministic integration and never bypasses B15/B16 per axis.
    """
    if document["application"]["kind"] != "multi_axis":
        raise EngineeringError("APPLICATION_KIND_UNSUPPORTED", "La simulación multiaje requiere kind=multi_axis", path="/application/kind")
    if duration_ms < 1 or duration_ms > 60_000:
        _error("APPLICATION_PARAMETER_INVALID", "Duración fuera de rango", "/duration_ms")
    try:
        import controlcore_core
    except ImportError as error:  # pragma: no cover
        raise EngineeringError("APPLICATION_CORE_UNAVAILABLE", "Simulador B7/B9 no disponible") from error
    binding = document.get("simulation_binding", {})
    family, variant = binding.get("family"), binding.get("variant")
    if not family or not variant:
        raise EngineeringError("APPLICATION_MODEL_MISSING", "Vínculo B7/B9 sin familia o variante", path="/simulation_binding")
    axes = document["application"].get("axes", [])
    axis_ids = [axis["axis_id"] for axis in axes]
    index_of = {axis_id: index for index, axis_id in enumerate(axis_ids)}
    ratios = [float(_axis_value(axis, "ratio", Decimal(1))) for axis in axes]
    offsets = [float(_axis_value(axis, "offset_rad", Decimal(0))) for axis in axes]
    max_torque = [float(_number(axis["max_torque_nm"], "/axes/max_torque_nm", "N*m")) for axis in axes]
    tolerance = float(_param(document, "sync_tolerance_rad"))
    master_rpm_value = _request_decimal(master_rpm, "/master_rpm")
    master_position_value = (
        _request_decimal(master_position_rad, "/master_position_rad")
        if master_position_rad is not None else None
    )
    disturbance_value = (
        _request_decimal(disturbance_torque_nm, "/disturbance_torque_nm")
        if disturbance_torque_nm is not None else None
    )
    allowed_faults = {"bus_undervoltage", "bus_overvoltage", "motor_overtemperature", "phase_loss", "encoder_loss"}
    if fault_axis is not None:
        if isinstance(fault_axis, bool) or not isinstance(fault_axis, int) or fault_axis < 0 or fault_axis >= len(axes):
            _error("APPLICATION_PARAMETER_INVALID", "Eje de falla fuera de rango", "/fault_axis")
        if fault not in allowed_faults:
            _error("APPLICATION_PARAMETER_INVALID", "Falla no admitida", "/fault")
    elif fault:
        _error("APPLICATION_PARAMETER_INVALID", "Falla sin eje", "/fault_axis")
    if disturbance_axis is not None and (isinstance(disturbance_axis, bool) or not isinstance(disturbance_axis, int)):
        _error("APPLICATION_PARAMETER_INVALID", "Eje de perturbación inválido", "/disturbance_axis")
    if disturbance_value is not None and disturbance_axis is None:
        _error("APPLICATION_PARAMETER_INVALID", "Perturbación sin eje", "/disturbance_axis")
    following_limits = [
        float(_axis_value(axis, "following_error_limit_rad", Decimal(str(tolerance))))
        for axis in axes
    ]
    # The FamilyBench speed mode keeps a zero position reference, so its core
    # following-error watchdog is not used here. Synchronization and tracking
    # limits are monitored explicitly against the declared values below; axis
    # faults and group interlocks remain enforced by the C++ group.
    try:
        group = controlcore_core.MultiAxisRuntime(
            family, variant, len(axes), ratios, 1.0e9, offsets
        )
        group.enable_and_start(float(master_rpm_value))
        if master_position_value is not None:
            group.set_master_position(float(master_position_value))
    except (ValueError, IndexError, RuntimeError) as error:
        raise EngineeringError("APPLICATION_PARAMETER_INVALID", str(error), path="/master_rpm") from error

    stiffness = float(_param(document, "coupling_stiffness_nm_rad"))
    damping_value = document["parameters"].get("coupling_damping_nms_rad")
    if isinstance(damping_value, dict):
        damping_decimal = _number(damping_value, "/parameters/coupling_damping_nms_rad", "N*m*s/rad")
    else:
        constraints_block = document.get("constraints", {})
        if constraints_block is None:
            constraints_block = {}
        if not isinstance(constraints_block, dict):
            _error("APPLICATION_SCHEMA_INVALID", "constraints debe ser objeto", "/constraints")
        damping_decimal = _request_decimal(
            constraints_block.get("coupling_damping_nms_rad", "0.05"),
            "/constraints/coupling_damping_nms_rad",
        )
    if damping_decimal < 0:
        _error("APPLICATION_PARAMETER_INVALID", "El amortiguamiento no puede ser negativo", "/constraints/coupling_damping_nms_rad")
    damping = float(damping_decimal)
    relations = []
    for relation in document["application"].get("kinematic_relations", []):
        master = index_of[relation["master_axis"]]
        follower = index_of[relation["follower_axis"]]
        relation_k = float(_number(relation["stiffness_nm_rad"], "/kinematic_relations/stiffness_nm_rad", "N*m/rad")) if isinstance(relation.get("stiffness_nm_rad"), dict) else stiffness
        relation_c = float(_number(relation["damping_nms_rad"], "/kinematic_relations/damping_nms_rad", "N*m*s/rad")) if isinstance(relation.get("damping_nms_rad"), dict) else damping
        relation_ratio = float(_number(relation["ratio"], "/kinematic_relations/ratio", "1")) if isinstance(relation.get("ratio"), dict) else ratios[follower] / ratios[master] if ratios[master] else 1.0
        relation_offset = float(_number(relation["offset_rad"], "/kinematic_relations/offset_rad", "rad")) if isinstance(relation.get("offset_rad"), dict) else offsets[follower]
        relations.append({
            "relation_id": relation["relation_id"], "kind": relation["kind"],
            "master": master, "follower": follower, "ratio": relation_ratio,
            "offset": relation_offset, "stiffness": relation_k, "damping": relation_c,
        })
    if not relations:
        for index in range(1, len(axes)):
            relations.append({
                "relation_id": f"adjacent-{index - 1}-{index}", "kind": "flexible_coupling",
                "master": index - 1, "follower": index, "ratio": 1.0, "offset": 0.0,
                "stiffness": stiffness, "damping": damping,
            })
    coupling_enabled = bool(coupling and relations)
    disturbance = float(disturbance_value) if disturbance_value is not None else 0.0
    if disturbance_axis is not None and (disturbance_axis < 0 or disturbance_axis >= len(axes)):
        _error("APPLICATION_PARAMETER_INVALID", "Eje de perturbación fuera de rango", "/disturbance_axis")

    state = group.snapshot()
    positions = [float(item["position_rad"]) for item in state[1:]]
    speeds = [float(item["speed_rpm"]) for item in state[1:]]
    trace: list[dict[str, Any]] = []
    applied_coupling = [0.0] * len(axes)
    saturated = False
    faulted = False
    sync_violation = ""
    maximum_relation_error = 0.0
    maximum_tracking_error = 0.0
    sample = max(1, duration_ms // 200)
    for index in range(duration_ms):
        if fault_axis is not None and index == duration_ms // 2:
            try:
                group.inject_fault(fault_axis, fault, True)
            except (ValueError, IndexError, RuntimeError) as error:
                raise EngineeringError("APPLICATION_PARAMETER_INVALID", str(error), path="/fault") from error
        applied_coupling = [0.0] * len(axes)
        if coupling_enabled and not faulted:
            for relation in relations:
                master = relation["master"]
                follower = relation["follower"]
                ratio_relation = relation["ratio"]
                expected = relation["offset"] + ratio_relation * positions[master]
                error = positions[follower] - expected
                rpm_to_rad_s = 2.0 * math.pi / 60.0
                relative_speed = (speeds[follower] - ratio_relation * speeds[master]) * rpm_to_rad_s
                torque = relation["stiffness"] * error + relation["damping"] * relative_speed
                # F02: e = theta_f - r*theta_m - o and T = k e + c e_dot.
                # The generalized effort T must respect both axes: the
                # follower sees T, the master sees -r*T (load convention).
                follower_limit = max(max_torque[follower] * 2.0, 1.0)
                master_limit = max(max_torque[master] * 2.0, 1.0)
                limit = min(follower_limit, master_limit / ratio_relation) if ratio_relation > 0 else follower_limit
                if abs(torque) > limit:
                    saturated = True
                    torque = limit if torque > 0 else -limit
                applied_coupling[follower] += torque
                applied_coupling[master] -= ratio_relation * torque
                maximum_relation_error = max(maximum_relation_error, abs(error))
        applied_loads = [0.0] * len(axes)
        for axis_index in range(len(axes)):
            load = applied_coupling[axis_index]
            if disturbance_axis == axis_index:
                load += disturbance
            limit = max(max_torque[axis_index] * 2.0, 1.0)
            if abs(load) > limit:
                saturated = True
                load = limit if load > 0 else -limit
            applied_loads[axis_index] = load
            group.set_axis_load_torque(axis_index, load)
        # F16: label each sample with the state clock it belongs to. The
        # snapshot below is taken before advancing the 1 ms slice, so the
        # state and the applied loads correspond to t = index ms.
        if index % sample == 0:
            trace.append({
                "t_ms": index,
                "maximum_error_rad": state[0]["maximum_position_error_rad"],
                "axis_positions": positions,
                "axis_speeds": speeds,
                "axis_tracking_errors": [item["tracking_error_rad"] for item in state[1:]],
                "coupling_torques_nm": applied_loads,
            })
        group.advance_ms(1)
        state = group.snapshot()
        positions = [float(item["position_rad"]) for item in state[1:]]
        speeds = [float(item["speed_rpm"]) for item in state[1:]]
        tracking = [abs(float(item["tracking_error_rad"])) for item in state[1:]]
        if tracking:
            maximum_tracking_error = max(maximum_tracking_error, max(tracking))
        if state[0].get("faulted") == "true":
            faulted = True
        if not faulted and not sync_violation:
            for axis_index, error in enumerate(tracking):
                if error > following_limits[axis_index]:
                    sync_violation = f"tracking:{axis_ids[axis_index]}"
                    break
            if not sync_violation and maximum_relation_error > tolerance:
                sync_violation = "synchronization"
            if sync_violation:
                group.disable_all()
    state = group.snapshot()
    digest = hashlib.sha256(canonical_json({"seed": seed, "trace": trace}).encode()).hexdigest()
    final_relation_errors = []
    for relation in relations:
        master_position = float(state[1 + relation["master"]]["position_rad"])
        follower_position = float(state[1 + relation["follower"]]["position_rad"])
        expected = relation["offset"] + relation["ratio"] * master_position
        final_relation_errors.append({"relation_id": relation["relation_id"], "error_rad": _fmt(Decimal(str(follower_position - expected)))})
    analytical = [
        {
            "axis_id": axis["axis_id"], "ratio": _fmt(Decimal(str(ratios[index]))),
            "offset_rad": _fmt(Decimal(str(offsets[index]))),
            "expected_speed_rpm": _fmt(master_rpm_value * Decimal(str(ratios[index]))),
            "observed_speed_rpm": state[1 + index]["speed_rpm"],
        }
        for index, axis in enumerate(axes)
    ]
    return {
        "data_class": "simulado", "model": "core_family", "family": family, "variant": variant,
        "axis_count": len(axes), "master_rpm": master_rpm,
        "master_position_rad": master_position_rad,
        "maximum_position_error_rad": state[0]["maximum_position_error_rad"],
        "maximum_relation_error_rad": _fmt(Decimal(str(maximum_relation_error))),
        "maximum_tracking_error_rad": _fmt(Decimal(str(maximum_tracking_error))),
        "sync_tolerance_rad": _fmt(Decimal(str(tolerance))),
        "sync_violation": sync_violation,
        "faulted": faulted, "fault_axis": state[0].get("fault_axis", ""),
        "axes": state[1:], "trace": trace, "trace_sha256": digest, "seed": seed,
        "coupling": {
            "enabled": coupling_enabled,
            "stiffness_nm_rad": _fmt(Decimal(str(stiffness))),
            "damping_nms_rad": _fmt(Decimal(str(damping))),
            "relations": [
                {key: value for key, value in relation.items() if key not in {"master", "follower"}}
                | {"master_axis": axis_ids[relation["master"]], "follower_axis": axis_ids[relation["follower"]]}
                for relation in relations
            ],
            "torque_saturated": saturated,
            "final_relation_errors": final_relation_errors,
        },
        "disturbance": {
            "axis_index": disturbance_axis,
            "torque_nm": _fmt(Decimal(str(disturbance))),
        },
        "analytical": analytical,
        "validity": "fuera_de_dominio" if (faulted or sync_violation) else "nominal",
        "limitations": [
            "Simulación multieje sobre B7/B9; el acoplamiento flexible se aplica como par externo.",
            "La sincronización se evalúa contra la tolerancia declarada; no acredita validación física ni aptitud industrial.",
        ],
    }


def compute_load_model(document: dict[str, Any]) -> dict[str, Any]:
    speed = _rated_speed(document)
    operating = evaluate(document, speed)
    kind = document["application"]["kind"]
    coefficients: list[dict[str, Any]] = []
    if kind == "conveyor":
        torque = Decimal(operating["load_torque_nm"]["value"])
        coefficients = [{"name": "constant_torque_nm", "value": _fmt(torque), "unit": "N*m", "data_class": "calculado"}]
    elif kind in {"pump", "fan"}:
        coefficients = [
            {"name": "flow_exponent", "value": "1", "unit": "1", "data_class": "calculado"},
            {"name": "pressure_exponent", "value": "2", "unit": "1", "data_class": "calculado"},
            {"name": "power_exponent", "value": "3", "unit": "1", "data_class": "calculado"},
        ]
    elif kind == "winding":
        coefficients = [{"name": "variable_radius", "value": _fmt(_param(document, "radius_min_m")), "unit": "m", "data_class": "calculado"}]
    return {
        "law": LAWS[kind],
        "coefficients": coefficients,
        "operating_point": operating,
        "speed_range_rad_s": {"min": "0", "max": _fmt(_number(document["operating_envelope"]["max_speed_rad_s"], "/operating_envelope/max_speed_rad_s"))},
        "direction": "bidireccional" if kind in {"conveyor", "pump", "fan", "winding"} else "unidireccional",
        "validity": operating["validity"]["domain"],
    }


def new_application_document(
    *, application: dict[str, Any], parameters: dict[str, Any], envelope: dict[str, Any],
    simulation_binding: dict[str, Any], actor: str, constraints: dict[str, Any] | None = None,
    axes: list[dict[str, Any]] | None = None, interface: dict[str, Any] | None = None,
) -> dict[str, Any]:
    application_id = application.get("application_id") or f"app-{application.get('project_id', 'project')}"
    kind = application.get("kind")
    if kind not in KINDS:
        _error("APPLICATION_KIND_UNSUPPORTED", "Tipo de aplicación no admitido", "/application/kind")
    document = {
        "schema_version": SCHEMA_APPLICATION,
        "record_id": application_id,
        "revision": 1,
        "content_hash": "",
        "previous_revision": None,
        "status": "borrador",
        "created_at": now_iso(),
        "created_by": actor,
        "approved_by": None,
        "approved_at": None,
        "application": {
            **application,
            "application_id": application_id,
            "model_version": f"controlcore.application.{kind}/1",
            "status": "borrador",
        },
        "parameters": copy.deepcopy(parameters),
        "load_model": {},
        "operating_envelope": copy.deepcopy(envelope),
        "constraints": constraints or {},
        "simulation_binding": copy.deepcopy(simulation_binding),
        "interface": interface or {"inputs": [], "outputs": [], "axis_refs": []},
        "validity": {},
        "provenance": {"origin": "humano", "tool": None, "source_refs": []},
        "integrity": {"algorithm": "SHA-256", "digest": ""},
    }
    for name, unit in SCHEMAS[kind].items():
        if name not in parameters:
            _error("APPLICATION_PARAMETER_INVALID", f"Parámetro requerido: {name}", f"/parameters/{name}")
        _number(parameters[name], f"/parameters/{name}", unit)
    document["load_model"] = compute_load_model(document)
    document["validity"] = document["load_model"]["operating_point"]["validity"]
    return seal_document(document)


def recompute(document: dict[str, Any]) -> dict[str, Any]:
    updated = copy.deepcopy(document)
    updated["load_model"] = compute_load_model(updated)
    updated["validity"] = updated["load_model"]["operating_point"]["validity"]
    updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
    return seal_document(updated)
