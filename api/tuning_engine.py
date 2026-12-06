"""Deterministic identification and PI/PID tuning for B44.

Identification uses a first-order ARX fit on declared samples. Tuning uses an
IMC initialisation followed by bounded coordinate search. Stability margins and
transient metrics are computed from the identified model. No parameter is
applied here: B17 remains the only configuration path.
"""

from __future__ import annotations

import copy
import hashlib
import math
from decimal import Decimal, InvalidOperation
from typing import Any

from engineering_contract import EngineeringError, SCHEMA_TUNING, canonical_json, now_iso, seal_document, verify_document

METHOD_VERSION = "controlcore.tuning.method/1"
MODES = {"offline", "virtual_bench", "commissioning", "production"}
CONTROLLERS = {"pi_speed", "pid_speed", "pi_current", "pid_position"}
ALGORITHMS = {"least_squares", "imc", "optimization", "ziegler_nichols", "frequency_response"}


def _error(code: str, message: str, path: str = "") -> None:
    raise EngineeringError(code, message, path=path)


def _dec(value: Any, path: str = "") -> Decimal:
    try:
        number = Decimal(str(value))
    except (InvalidOperation, ValueError) as error:
        raise EngineeringError("TUNING_VALUE_INVALID", "Decimal inválido", path=path) from error
    if not number.is_finite():
        _error("TUNING_VALUE_INVALID", "Decimal no finito", path)
    return number


def _fmt(value: Decimal | float, places: int = 6) -> str:
    number = value if isinstance(value, Decimal) else Decimal(str(value))
    text = format(number.quantize(Decimal(1).scaleb(-places)), "f")
    return text.rstrip("0").rstrip(".") if "." in text else (text or "0")


def _val(value: Decimal | float, unit: str, data_class: str = "calculado") -> dict[str, Any]:
    return {"value": _fmt(value), "unit": unit, "data_class": data_class, "validity": "nominal"}


def identify(samples: list[dict[str, Any]], *, sample_period_s: str, seed: int | None = None) -> dict[str, Any]:
    if len(samples) < 10:
        _error("TUNING_IDENTIFICATION_FAILED", "Se requieren al menos 10 muestras", "/samples")
    dt = _dec(sample_period_s, "/sample_period_s")
    if dt <= 0:
        _error("TUNING_VALUE_INVALID", "Período de muestreo positivo requerido", "/sample_period_s")
    u = [_dec(item.get("input"), "/samples/input") for item in samples]
    y = [_dec(item.get("output"), "/samples/output") for item in samples]
    if any(not value.is_finite() for value in u + y):
        _error("TUNING_VALUE_INVALID", "Muestra no finita", "/samples")
    split = max(5, int(len(samples) * 0.7))
    train_u = u[:split]
    train_y = y[:split]
    # Least squares with intercept: y[k] = a*y[k-1] + b*u[k-1] + c.
    s11 = s12 = s13 = s22 = s23 = s33 = t1 = t2 = t3 = Decimal(0)
    for index in range(1, split):
        x1 = y[index - 1]
        x2 = u[index - 1]
        target = y[index]
        s11 += x1 * x1
        s12 += x1 * x2
        s13 += x1
        s22 += x2 * x2
        s23 += x2
        s33 += Decimal(1)
        t1 += x1 * target
        t2 += x2 * target
        t3 += target
    matrix = [[s11, s12, s13, t1], [s12, s22, s23, t2], [s13, s23, s33, t3]]
    for column in range(3):
        pivot = max(range(column, 3), key=lambda row: abs(matrix[row][column]))
        if abs(matrix[pivot][column]) < Decimal("1e-24"):
            _error("TUNING_IDENTIFICATION_FAILED", "Excitación insuficiente", "/samples")
        matrix[column], matrix[pivot] = matrix[pivot], matrix[column]
        divisor = matrix[column][column]
        matrix[column] = [value / divisor for value in matrix[column]]
        for row in range(3):
            if row == column:
                continue
            factor = matrix[row][column]
            if factor:
                matrix[row] = [matrix[row][i] - factor * matrix[column][i] for i in range(4)]
    a, b, _c = matrix[0][3], matrix[1][3], matrix[2][3]
    if not Decimal(0) < a < Decimal(1) or b == 0:
        _error("TUNING_IDENTIFICATION_FAILED", "El modelo identificado no es estable o no es identificable", "/samples")
    gain = b / (Decimal(1) - a)
    tau = -dt / Decimal(str(math.log(float(a))))
    if tau <= 0:
        _error("TUNING_IDENTIFICATION_FAILED", "Constante de tiempo inválida", "/samples")
    y0 = Decimal(0)
    u0 = Decimal(0)
    c = _c
    predicted = [a * y[0] + b * u[0] + c]
    for index in range(1, len(samples)):
        predicted.append(a * predicted[-1] + b * u[index - 1] + c)
    residuals = [float(y[i] - predicted[i]) for i in range(1, len(y))]
    rmse = math.sqrt(sum(value * value for value in residuals) / len(residuals))
    span = float(max(y) - min(y)) or 1.0
    train = samples[:split]
    test = samples[split:]
    test_predicted = y[split - 1]
    test_residuals = []
    for index in range(split, len(samples)):
        test_predicted = a * test_predicted + b * u[index - 1] + c
        test_residuals.append(float(y[index] - test_predicted))
    test_rmse = math.sqrt(sum(value * value for value in test_residuals) / len(test_residuals)) if test_residuals else rmse
    quality = "nominal" if test_rmse / span <= 0.05 else "condicional"
    return {
        "structure": "first_order",
        "order": 1,
        "parameters": {
            "gain": {**_val(gain, "1", "estimado"), "uncertainty": {"status": "residual", "value": _fmt(rmse), "unit": "", "method_ref": "RMSE"}},
            "tau_s": {**_val(tau, "s", "estimado"), "uncertainty": {"status": "residual", "value": _fmt(rmse), "unit": "", "method_ref": "RMSE"}},
        },
        "source": "identificado",
        "validity": {
            "domain": quality,
            "input_min": _fmt(min(u)), "input_max": _fmt(max(u)),
            "output_min": _fmt(min(y)), "output_max": _fmt(max(y)),
            "train_samples": len(train), "test_samples": len(test), "rmse": _fmt(rmse), "test_rmse": _fmt(test_rmse),
            "note": "Válido solo en la región excitada; no es un modelo físico validado.",
        },
        "seed": seed,
        "sample_period_s": _fmt(dt),
        "data_class": "estimado",
    }


def _simulate(kp: Decimal, ki: Decimal, kd: Decimal, gain: Decimal, tau: Decimal, *,
              dt: Decimal, duration: Decimal, setpoint: Decimal, actuator_max: Decimal,
              disturbance: Decimal = Decimal(0), disturbance_start: Decimal | None = None) -> dict[str, Any]:
    steps = max(1, int(duration / dt))
    y = Decimal(0)
    integral = Decimal(0)
    previous_error = Decimal(0)
    trace: list[float] = []
    iae = Decimal(0)
    peak = Decimal(0)
    settle_start: int | None = None
    rise_index: int | None = None
    disturb_peak = Decimal(0)
    disturb_recovered: int | None = None
    for index in range(steps):
        t = dt * index
        load = disturbance if disturbance_start is not None and t >= disturbance_start else Decimal(0)
        error = setpoint - y
        integral += error * dt
        derivative = (error - previous_error) / dt if index else Decimal(0)
        if kd == 0:
            derivative = Decimal(0)
        command = kp * error + ki * integral + kd * derivative
        command = max(-actuator_max, min(actuator_max, command))
        previous_error = error
        iae += abs(error) * dt
        y += dt / tau * (gain * command - y - load)
        trace.append(float(y))
        peak = max(peak, y)
        if rise_index is None and y >= setpoint * Decimal("0.9"):
            rise_index = index
        if abs(y - setpoint) <= abs(setpoint) * Decimal("0.02"):
            if settle_start is None:
                settle_start = index
        else:
            settle_start = None
        if disturbance_start is not None and t >= disturbance_start:
            disturb_peak = max(disturb_peak, abs(setpoint - y))
            if disturb_recovered is None and abs(setpoint - y) <= abs(setpoint) * Decimal("0.02"):
                disturb_recovered = index
    overshoot = (peak - setpoint) / setpoint * Decimal(100) if setpoint else Decimal(0)
    settling = (Decimal(settle_start) * dt) if settle_start is not None else duration
    rise = (Decimal(rise_index) * dt) if rise_index is not None else duration
    return {
        "iae": float(iae),
        "overshoot_pct": float(max(overshoot, Decimal(0))),
        "settling_s": float(settling),
        "rise_s": float(rise),
        "final": float(y),
        "disturbance_peak": float(disturb_peak),
        "disturbance_recovery_s": float((disturb_recovered or steps) * dt) if disturbance_start is not None else 0.0,
        "trace_sha256": hashlib.sha256(canonical_json([_fmt(Decimal(str(item)), 6) for item in trace[::max(1, len(trace)//200)]]).encode()).hexdigest(),
    }


def _loop(kp: Decimal, ki: Decimal, kd: Decimal, gain: Decimal, tau: Decimal, omega: float) -> tuple[float, float]:
    s = complex(0, omega)
    controller = complex(kp) + complex(ki) / s + complex(kd) * s
    plant = complex(gain) / (complex(tau) * s + 1)
    loop = complex(controller) * complex(plant)
    magnitude = abs(loop)
    phase = math.degrees(math.atan2(loop.imag, loop.real))
    return magnitude, phase


def margins(kp: Decimal, ki: Decimal, kd: Decimal, gain: Decimal, tau: Decimal) -> dict[str, Any]:
    points = []
    for index in range(260):
        omega = 10 ** (-3 + index * 6 / 259)
        magnitude, phase = _loop(kp, ki, kd, gain, tau, omega)
        points.append((omega, magnitude, phase))
    crossover = None
    for index in range(1, len(points)):
        if (points[index - 1][1] - 1) * (points[index][1] - 1) <= 0:
            crossover = index
            break
    if crossover is None:
        phase_margin = None
    else:
        w0, m0, p0 = points[crossover - 1]
        w1, m1, p1 = points[crossover]
        fraction = (1 - m0) / (m1 - m0) if m1 != m0 else 0
        phase = p0 + fraction * (p1 - p0)
        phase_margin = 180 + phase
    phase_cross = None
    for index in range(1, len(points)):
        if (points[index - 1][2] + 180) * (points[index][2] + 180) <= 0 and points[index][2] < -90:
            phase_cross = index
            break
    gain_margin_db = None
    if phase_cross is not None:
        w0, m0, p0 = points[phase_cross - 1]
        w1, m1, p1 = points[phase_cross]
        fraction = (-180 - p0) / (p1 - p0) if p1 != p0 else 0
        magnitude = m0 + fraction * (m1 - m0)
        gain_margin_db = -20 * math.log10(magnitude) if magnitude > 0 else 0.0
    return {
        "gain_margin_db": gain_margin_db,
        "phase_margin_deg": phase_margin,
        "gain_crossover_rad_s": points[crossover][0] if crossover is not None else None,
        "note": "Margen de fase calculado numéricamente; el margen de ganancia puede no existir en un PI con planta de primer orden.",
    }


def tune(plant_model: dict[str, Any], experiment: dict[str, Any], algorithm: dict[str, Any], controller: str) -> dict[str, Any]:
    parameters = plant_model.get("parameters", {})
    gain = _dec(parameters.get("gain", {}).get("value"), "/plant_model/parameters/gain")
    tau = _dec(parameters.get("tau_s", {}).get("value"), "/plant_model/parameters/tau_s")
    if gain <= 0 or tau <= 0:
        _error("TUNING_UNSTABLE", "Planta inválida", "/plant_model/parameters")
    dt = _dec(experiment.get("sample_period_s"), "/experiment/sample_period_s")
    duration = _dec(experiment.get("duration_s"), "/experiment/duration_s")
    if dt <= 0 or duration <= 0:
        _error("TUNING_UNSAFE_MODE", "Experimento sin duración o muestreo positivo", "/experiment")
    limits = experiment.get("safety_limits")
    if not isinstance(limits, dict) or not limits:
        _error("TUNING_UNSAFE_MODE", "Experimento sin límites de seguridad", "/experiment/safety_limits")
    constraints = algorithm.get("constraints", {})
    actuator_max = _dec(constraints.get("actuator_max", experiment.get("amplitude", {}).get("value", "1")), "/algorithm/constraints/actuator_max")
    kp_max = _dec(constraints.get("kp_max", "1000"), "/algorithm/constraints/kp_max")
    ki_max = _dec(constraints.get("ki_max", "10000"), "/algorithm/constraints/ki_max")
    overshoot_max = _dec(constraints.get("overshoot_max_pct", "20"), "/algorithm/constraints/overshoot_max_pct")
    settling_max = _dec(constraints.get("settling_max_s", str(duration)), "/algorithm/constraints/settling_max_s")
    setpoint = Decimal(experiment.get("amplitude", {}).get("value", "1"))

    lambda_imc = max(tau * Decimal("0.2"), dt * 10)
    kp0 = min(kp_max, max(Decimal("1e-6"), tau / (gain * lambda_imc)))
    ki0 = min(ki_max, max(Decimal("1e-6"), kp0 / tau))
    kd = Decimal(0)
    if controller in {"pid_speed", "pid_position"}:
        kd = Decimal(0)

    def cost(kp: Decimal, ki: Decimal) -> tuple[float, dict[str, Any]]:
        result = _simulate(kp, ki, kd, gain, tau, dt=dt, duration=duration, setpoint=setpoint, actuator_max=actuator_max)
        penalty = 0.0
        if result["overshoot_pct"] > float(overshoot_max):
            penalty += (result["overshoot_pct"] - float(overshoot_max)) * 100
        if result["settling_s"] > float(settling_max):
            penalty += (result["settling_s"] - float(settling_max)) * 100
        return result["iae"] + penalty, result

    best_cost, best = cost(kp0, ki0)
    best_kp, best_ki = kp0, ki0
    iterations = 0
    converged = False
    for iteration in range(100):
        iterations = iteration + 1
        improved = False
        for kp_factor, ki_factor in ((0.8, 1.0), (1.25, 1.0), (1.0, 0.8), (1.0, 1.25), (0.9, 0.9), (1.1, 1.1)):
            candidate_kp = min(kp_max, max(Decimal("1e-6"), best_kp * Decimal(str(kp_factor))))
            candidate_ki = min(ki_max, max(Decimal("1e-6"), best_ki * Decimal(str(ki_factor))))
            candidate_cost, candidate = cost(candidate_kp, candidate_ki)
            if candidate_cost + 1e-9 < best_cost:
                best_cost, best = candidate_cost, candidate
                best_kp, best_ki = candidate_kp, candidate_ki
                improved = True
                break
        if not improved:
            converged = True
            break
    stability = margins(best_kp, best_ki, kd, gain, tau)
    phase_margin = stability["phase_margin_deg"]
    if phase_margin is None:
        _error("TUNING_UNSTABLE", "No se pudo establecer margen de fase", "/results/margins")
    if phase_margin < 30:
        _error("TUNING_UNSTABLE", "Margen de fase insuficiente", "/results/margins")
    if best["overshoot_pct"] > float(overshoot_max):
        _error("TUNING_UNSTABLE", "Restricción de sobreimpulso violada", "/algorithm/constraints/overshoot_max_pct")
    if best["settling_s"] > float(settling_max):
        _error("TUNING_UNSTABLE", "Restricción de asentamiento violada", "/algorithm/constraints/settling_max_s")
    disturbance = _simulate(best_kp, best_ki, kd, gain, tau, dt=dt, duration=duration, setpoint=setpoint,
                            actuator_max=actuator_max, disturbance=setpoint * Decimal("0.2"),
                            disturbance_start=duration / 2)
    return {
        "gains": {
            "kp": _val(best_kp, "1"),
            "ki": _val(best_ki, "1/s"),
            "kd": _val(kd, "s"),
        },
        "margins": {
            "gain_margin_db": None if stability["gain_margin_db"] is None else _val(stability["gain_margin_db"], "dB"),
            "phase_margin_deg": _val(phase_margin, "deg"),
            "gain_crossover_rad_s": None if stability["gain_crossover_rad_s"] is None else _val(stability["gain_crossover_rad_s"], "rad/s"),
            "note": stability["note"],
        },
        "transient": {
            "overshoot_pct": _val(best["overshoot_pct"], "%"),
            "settling_s": _val(best["settling_s"], "s"),
            "rise_s": _val(best["rise_s"], "s"),
        },
        "disturbance": {
            "peak_deviation": _val(disturbance["disturbance_peak"], "1"),
            "recovery_s": _val(disturbance["disturbance_recovery_s"], "s"),
            "data_class": "simulado",
        },
        "convergence": {
            "iterations": iterations,
            "converged": converged,
            "tolerance": _val(algorithm.get("convergence", {}).get("tolerance", "0.001"), "1"),
            "method": "bounded_coordinate_search",
        },
        "simulation": {"iae": _val(best["iae"], "1"), "trace_sha256": best["trace_sha256"], "data_class": "simulado"},
        "method_version": METHOD_VERSION,
    }


def validate_tuning(document: dict[str, Any], *, project: dict[str, Any] | None = None, validate_integrity: bool = True) -> None:
    if not isinstance(document, dict) or document.get("schema_version") != SCHEMA_TUNING:
        _error("TUNING_SCHEMA_UNSUPPORTED", "Contrato de sintonización no admitido", "/schema_version")
    if validate_integrity:
        for key in ("record_id", "revision", "status", "created_by", "created_at", "provenance"):
            if key not in document:
                _error("TUNING_SCHEMA_INVALID", f"Campo requerido: {key}", f"/{key}")
        if not verify_document(document):
            _error("TUNING_INTEGRITY_MISMATCH", "El hash del estudio no coincide", "/content_hash")
    study = document.get("study")
    if not isinstance(study, dict):
        _error("TUNING_SCHEMA_INVALID", "Bloque study requerido", "/study")
    if study.get("tuning_id") != document.get("record_id"):
        _error("TUNING_SCHEMA_INVALID", "tuning_id debe coincidir con record_id", "/study/tuning_id")
    if study.get("mode") not in MODES:
        _error("TUNING_SCHEMA_INVALID", "Modo inválido", "/study/mode")
    if study.get("mode") == "production":
        _error("TUNING_UNSAFE_MODE", "Sintonización en producción no autorizada", "/study/mode")
    if study.get("controller") not in CONTROLLERS:
        _error("TUNING_SCHEMA_INVALID", "Controlador no admitido", "/study/controller")
    if study.get("method_version") != METHOD_VERSION:
        _error("TUNING_METHOD_UNSUPPORTED", "Versión de método no admitida", "/study/method_version")
    experiment = document.get("experiment")
    if not isinstance(experiment, dict):
        _error("TUNING_SCHEMA_INVALID", "experimento requerido", "/experiment")
    limits = experiment.get("safety_limits")
    if not isinstance(limits, dict) or not limits:
        _error("TUNING_UNSAFE_MODE", "Experimento sin límites de seguridad", "/experiment/safety_limits")
    for key in ("max_speed_rad_s", "max_current_a", "max_temperature_c"):
        if key not in limits:
            _error("TUNING_UNSAFE_MODE", f"Límite requerido: {key}", "/experiment/safety_limits")
    experiment_seed = experiment.get("seed")
    if experiment_seed is not None and (not isinstance(experiment_seed, int) or experiment_seed < 0):
        _error("TUNING_SCHEMA_INVALID", "Semilla inválida", "/experiment/seed")
    plant = document.get("plant_model")
    if not isinstance(plant, dict) or not plant.get("structure"):
        _error("TUNING_SCHEMA_INVALID", "Modelo de planta requerido", "/plant_model")
    for name in ("gain", "tau_s"):
        item = plant.get("parameters", {}).get(name)
        if not isinstance(item, dict) or "value" not in item or not item.get("unit"):
            _error("TUNING_SCHEMA_INVALID", f"Parámetro de planta inválido: {name}", f"/plant_model/parameters/{name}")
    algorithm = document.get("algorithm")
    if not isinstance(algorithm, dict) or algorithm.get("name") not in ALGORITHMS:
        _error("TUNING_SCHEMA_INVALID", "Algoritmo no admitido", "/algorithm")
    constraints = algorithm.get("constraints")
    if not isinstance(constraints, dict):
        _error("TUNING_SCHEMA_INVALID", "Restricciones requeridas", "/algorithm/constraints")
    results = document.get("results")
    if not isinstance(results, dict):
        _error("TUNING_SCHEMA_INVALID", "Resultados requeridos", "/results")
    for key in ("kp", "ki"):
        gain = results.get("gains", {}).get(key)
        if not isinstance(gain, dict) or not gain.get("value") or not gain.get("unit"):
            _error("TUNING_UNSTABLE", f"Ganancia sin unidad: {key}", f"/results/gains/{key}")
    stability = results.get("margins")
    if not isinstance(stability, dict) or "phase_margin_deg" not in stability:
        _error("TUNING_UNSTABLE", "Márgenes de estabilidad requeridos", "/results/margins")
    if results.get("convergence", {}).get("converged") is not True:
        _error("TUNING_UNSTABLE", "El ajuste no convergió", "/results/convergence")
    application = document.get("application")
    if not isinstance(application, dict) or not application.get("requires_approval"):
        _error("TUNING_APPLY_DENIED", "La aplicación requiere aprobación B17", "/application")
    if project is not None:
        if study.get("project_id") != project.get("record_id"):
            _error("TUNING_PROJECT_MISMATCH", "El estudio no pertenece al proyecto", "/study/project_id")
        if study.get("installation_id") not in {item["installation_id"] for item in project.get("installations", [])}:
            _error("TUNING_REFERENCE_MISSING", "Instalación inexistente", "/study/installation_id")
        if study.get("asset_id") not in {item["asset_id"] for item in project.get("assets", [])}:
            _error("TUNING_REFERENCE_MISSING", "Equipo inexistente", "/study/asset_id")


def new_tuning_document(*, study: dict[str, Any], plant_model: dict[str, Any], experiment: dict[str, Any],
                        algorithm: dict[str, Any], controller: str, actor: str) -> dict[str, Any]:
    tuning_id = study.get("tuning_id") or f"tun-{study.get('project_id', 'project')}"
    if study.get("mode") not in MODES:
        _error("TUNING_SCHEMA_INVALID", "Modo inválido", "/study/mode")
    if study.get("mode") == "production":
        _error("TUNING_UNSAFE_MODE", "Sintonización en producción no autorizada", "/study/mode")
    experiment = copy.deepcopy(experiment)
    if "seed" not in experiment:
        experiment["seed"] = 0
    results = tune(plant_model, experiment, algorithm, controller)
    document = {
        "schema_version": SCHEMA_TUNING,
        "record_id": tuning_id,
        "revision": 1,
        "content_hash": "",
        "previous_revision": None,
        "status": "borrador",
        "created_at": now_iso(),
        "created_by": actor,
        "approved_by": None,
        "approved_at": None,
        "study": {**study, "tuning_id": tuning_id, "method_version": METHOD_VERSION, "status": "borrador"},
        "plant_model": copy.deepcopy(plant_model),
        "experiment": experiment,
        "algorithm": copy.deepcopy(algorithm),
        "results": results,
        "validation": {"status": "simulado", "cases": ["step", "disturbance"], "data_mode": "simulado"},
        "comparison": [],
        "application": {
            "configuration_ref": {"kind": "b17_configuration", "id": study.get("configuration_id", ""), "revision": "0"},
            "requires_approval": True,
            "applied": False,
            "verification": {"status": "pendiente", "method": "step_response", "evidence_ref": None},
        },
        "validity": plant_model.get("validity", {}),
        "provenance": {"origin": "humano", "tool": None, "source_refs": []},
        "integrity": {"algorithm": "SHA-256", "digest": ""},
    }
    return seal_document(document)


def recompute(document: dict[str, Any]) -> dict[str, Any]:
    updated = copy.deepcopy(document)
    updated["results"] = tune(updated["plant_model"], updated["experiment"], updated["algorithm"], updated["study"]["controller"])
    updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
    return seal_document(updated)
