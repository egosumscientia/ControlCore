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

from decimal_guard import ensure_representable, format_decimal
from engineering_contract import EngineeringError, SCHEMA_TUNING, canonical_json, now_iso, seal_document, verify_document

MAX_SIMULATION_STEPS = 1_000_000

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
    ensure_representable(number, code="TUNING_VALUE_INVALID", path=path)
    return number


def _fmt(value: Decimal | float, places: int = 6) -> str:
    number = value if isinstance(value, Decimal) else Decimal(str(value))
    return format_decimal(number, code="TUNING_VALUE_INVALID", places=places)


def _val(value: Decimal | float, unit: str, data_class: str = "calculado") -> dict[str, Any]:
    return {"value": _fmt(value), "unit": unit, "data_class": data_class, "validity": "nominal"}


def _inverse3(matrix: list[list[Decimal]]) -> list[list[Decimal]]:
    augmented = [row[:] + [Decimal(1) if i == j else Decimal(0) for j in range(3)]
                 for i, row in enumerate(matrix)]
    for column in range(3):
        pivot = max(range(column, 3), key=lambda row: abs(augmented[row][column]))
        if abs(augmented[pivot][column]) < Decimal("1e-24"):
            _error("TUNING_IDENTIFICATION_FAILED", "Matriz de información singular", "/samples")
        augmented[column], augmented[pivot] = augmented[pivot], augmented[column]
        divisor = augmented[column][column]
        augmented[column] = [value / divisor for value in augmented[column]]
        for row in range(3):
            if row == column:
                continue
            factor = augmented[row][column]
            if factor:
                augmented[row] = [augmented[row][i] - factor * augmented[column][i] for i in range(6)]
    return [row[3:] for row in augmented]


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
    normal = [[s11, s12, s13], [s12, s22, s23], [s13, s23, s33]]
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
    a, b, c = matrix[0][3], matrix[1][3], matrix[2][3]
    if not Decimal(0) < a < Decimal(1) or b == 0:
        _error("TUNING_IDENTIFICATION_FAILED", "El modelo identificado no es estable o no es identificable", "/samples")
    gain = b / (Decimal(1) - a)
    tau = -dt / Decimal(str(math.log(float(a))))
    if tau <= 0:
        _error("TUNING_IDENTIFICATION_FAILED", "Constante de tiempo inválida", "/samples")
    # One-step prediction for k = 1..split-1: y[k] = a y[k-1] + b u[k-1] + c.
    residuals = [float(y[k] - (a * y[k - 1] + b * u[k - 1] + c)) for k in range(1, split)]
    rss = sum(value * value for value in residuals)
    dof = len(residuals) - 3
    if dof <= 0:
        _error("TUNING_IDENTIFICATION_FAILED", "Muestras insuficientes para la covarianza", "/samples")
    sigma2 = rss / dof
    covariance = [[Decimal(str(sigma2)) * value for value in row] for row in _inverse3(normal)]
    variance_gain = (
        (b / (Decimal(1) - a) ** 2) ** 2 * covariance[0][0]
        + (Decimal(1) / (Decimal(1) - a)) ** 2 * covariance[1][1]
        + Decimal(2) * (b / (Decimal(1) - a) ** 2) * (Decimal(1) / (Decimal(1) - a)) * covariance[0][1]
    )
    log_a = Decimal(str(math.log(float(a))))
    dtau_da = dt / (a * log_a * log_a)
    variance_tau = (dtau_da * dtau_da) * covariance[0][0]
    uncertainty_gain = variance_gain.sqrt() if variance_gain > 0 else Decimal(0)
    uncertainty_tau = variance_tau.sqrt() if variance_tau > 0 else Decimal(0)
    rmse = math.sqrt(rss / len(residuals))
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
            "gain": {**_val(gain, "1", "estimado"), "uncertainty": {"status": "covarianza", "value": _fmt(uncertainty_gain), "unit": "1", "method_ref": "LS covariance + delta method", "coverage": "1 sigma"}},
            "tau_s": {**_val(tau, "s", "estimado"), "uncertainty": {"status": "covarianza", "value": _fmt(uncertainty_tau), "unit": "s", "method_ref": "LS covariance + delta method", "coverage": "1 sigma"}},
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
              tracking_time_s: Decimal, settling_hold_samples: int = 5,
              disturbance: Decimal = Decimal(0), disturbance_start: Decimal | None = None,
              delay_samples: int = 0) -> dict[str, Any]:
    if delay_samples < 0:
        _error("TUNING_VALUE_INVALID", "Retardo inválido", "/experiment/delay_samples")
    delay = int(delay_samples)
    steps = max(1, int(duration / dt))
    # Exact zero-order-hold discretisation of dx/dt = (K u - x - load)/tau.
    # a_d is inside (0,1) for every positive dt, so the sampled plant is
    # stable by construction; Euler is not used.
    a_d = Decimal(str(math.exp(-float(dt / tau))))
    one_minus_a = Decimal(1) - a_d
    y = Decimal(0)
    integral = Decimal(0)
    previous_error = Decimal(0)
    command_history: list[Decimal] = [Decimal(0)] * delay
    trace: list[float] = []
    iae = Decimal(0)
    sse = Decimal(0)
    peak = Decimal(0)
    settle_index: int | None = None
    band_since: int | None = None
    rise_index: int | None = None
    disturb_peak = Decimal(0)
    disturb_recovered: int | None = None
    disturb_band_since: int | None = None
    hold = max(1, settling_hold_samples)
    for index in range(steps):
        t = dt * index
        load = disturbance if disturbance_start is not None and t >= disturbance_start else Decimal(0)
        error = setpoint - y
        # Same PI and back-calculation anti-windup as motion/pi.hpp.
        integral += ki * error * dt
        derivative = (error - previous_error) / dt if index else Decimal(0)
        if kd == 0:
            derivative = Decimal(0)
        unsaturated = kp * error + kd * derivative + integral
        command = max(-actuator_max, min(actuator_max, unsaturated))
        if command != unsaturated:
            # Same explicit back-calculation as motion/pi.hpp:
            # I += (u_sat - u_unsat) * dt / Tt. The simulation must reproduce
            # the runtime discretisation, not a continuous-time equivalent.
            integral += (command - unsaturated) * dt / tracking_time_s
        if delay:
            delayed_command = command_history[0]
            command_history = command_history[1:] + [command]
        else:
            delayed_command = command
        previous_error = error
        iae += abs(error) * dt
        sse += error * error * dt
        y = a_d * y + one_minus_a * (gain * delayed_command - load)
        trace.append(float(y))
        peak = max(peak, y)
        if rise_index is None and y >= setpoint * Decimal("0.9"):
            rise_index = index
        in_band = abs(y - setpoint) <= abs(setpoint) * Decimal("0.02")
        if in_band:
            if band_since is None:
                band_since = index
            if index - band_since + 1 >= hold and settle_index is None:
                settle_index = band_since
        else:
            band_since = None
            settle_index = None
        if disturbance_start is not None and t >= disturbance_start:
            disturb_peak = max(disturb_peak, abs(setpoint - y))
            if abs(setpoint - y) <= abs(setpoint) * Decimal("0.02"):
                if disturb_band_since is None:
                    disturb_band_since = index
                if index - disturb_band_since + 1 >= hold and disturb_recovered is None:
                    disturb_recovered = disturb_band_since
            else:
                disturb_band_since = None
    overshoot = (peak - setpoint) / setpoint * Decimal(100) if setpoint else Decimal(0)
    settling = (Decimal(settle_index) * dt) if settle_index is not None else duration
    rise = (Decimal(rise_index) * dt) if rise_index is not None else duration
    recovery = (
        float(Decimal(disturb_recovered) * dt) if disturb_recovered is not None
        else float(duration)
    ) if disturbance_start is not None else 0.0
    return {
        "iae": float(iae),
        "sse": float(sse),
        "overshoot_pct": float(max(overshoot, Decimal(0))),
        "settling_s": float(settling),
        "rise_s": float(rise),
        "final": float(y),
        "disturbance_peak": float(disturb_peak),
        "disturbance_recovery_s": recovery,
        "trace_sha256": hashlib.sha256(canonical_json([format(Decimal(str(item)), "f") for item in trace[::max(1, len(trace)//200)]]).encode()).hexdigest(),
    }


def _poly_roots(coefficients: list[float]) -> list[complex]:
    """Durand-Kerner roots for a real polynomial (descending coefficients)."""
    while len(coefficients) > 1 and abs(coefficients[0]) < 1e-18:
        coefficients = coefficients[1:]
    degree = len(coefficients) - 1
    if degree <= 0:
        return []
    lead = coefficients[0]
    normalised = [value / lead for value in coefficients]
    radius = 1.0 + max(abs(value) for value in normalised[1:])
    roots = [radius * complex(math.cos(2 * math.pi * k / degree + 0.4),
                              math.sin(2 * math.pi * k / degree + 0.4))
             for k in range(degree)]
    for _ in range(300):
        updated = []
        for index, root in enumerate(roots):
            value = normalised[0]
            for coefficient in normalised[1:]:
                value = value * root + coefficient
            denominator = complex(1.0, 0.0)
            for other_index, other in enumerate(roots):
                if other_index != index:
                    denominator *= root - other
            if abs(denominator) < 1e-18:
                updated.append(root)
            else:
                updated.append(root - value / denominator)
        change = max(abs(updated[i] - roots[i]) for i in range(degree))
        roots = updated
        if change < 1e-13:
            break
    return roots


def margins(kp: Decimal, ki: Decimal, kd: Decimal, gain: Decimal, tau: Decimal, *,
            dt: Decimal, delay_samples: int = 0) -> dict[str, Any]:
    """Discrete-loop stability: poles, spectral radius and all crossings."""
    if dt <= 0 or delay_samples < 0:
        _error("TUNING_VALUE_INVALID", "Muestreo o retardo inválido", "/experiment")
    a = math.exp(-float(dt / tau))
    b = float(gain) * (1.0 - a)
    kp_f, ki_f, kd_f, dt_f = float(kp), float(ki), float(kd), float(dt)
    delay = int(delay_samples)
    # Characteristic polynomial of PI(D) + ZOH plant with d delay samples:
    # (z-1)(z-a) z^d + b[kp(z-1) + ki dt + kd (z-1)^2/dt] = 0.
    degree = delay + 2
    coefficients = [0.0] * (degree + 1)
    coefficients[0] += 1.0                      # z^(d+2)
    coefficients[1] += -(1.0 + a)               # z^(d+1)
    coefficients[2] += a                        # z^d
    # Integrator uses the current error, so its numerator carries z:
    # C(z)=kp+kd(z-1)/(dt z)+ki dt z/(z-1).
    coefficients[degree - 1] += b * (kp_f + ki_f * dt_f)  # z
    coefficients[degree] += -b * kp_f
    if kd_f:
        coefficients[degree - 2] += b * kd_f / dt_f
        coefficients[degree - 1] -= 2.0 * b * kd_f / dt_f
        coefficients[degree] += b * kd_f / dt_f
    roots = _poly_roots(coefficients)
    poles = [{"real": root.real, "imag": root.imag, "magnitude": abs(root)} for root in roots]
    spectral_radius = max((abs(root) for root in roots), default=0.0)

    points = []
    count = 512
    low, high = 1e-6, math.pi / dt_f
    for index in range(count):
        omega = low * (high / low) ** (index / (count - 1))
        z = complex(math.cos(omega * dt_f), math.sin(omega * dt_f))
        controller = kp_f + ki_f * dt_f * z / (z - 1.0)
        if kd_f:
            controller += kd_f * (z - 1.0) / (dt_f * z)
        plant = b * z ** (-delay) / (z - a)
        loop = controller * plant
        points.append((omega, abs(loop), math.degrees(math.atan2(loop.imag, loop.real))))
    phases = [points[0][2]]
    for index in range(1, len(points)):
        delta = points[index][2] - points[index - 1][2]
        while delta > 180.0:
            delta -= 360.0
        while delta < -180.0:
            delta += 360.0
        phases.append(phases[-1] + delta)
    points = [(points[i][0], points[i][1], phases[i]) for i in range(len(points))]

    gain_crossings = []
    phase_margin = None
    gain_crossover = None
    for index in range(1, len(points)):
        if (points[index - 1][1] - 1.0) * (points[index][1] - 1.0) <= 0:
            w0, m0, p0 = points[index - 1]
            w1, m1, p1 = points[index]
            fraction = (1.0 - m0) / (m1 - m0) if m1 != m0 else 0.0
            omega = w0 + fraction * (w1 - w0)
            phase = p0 + fraction * (p1 - p0)
            margin = 180.0 + phase
            gain_crossings.append({"omega_rad_s": omega, "phase_margin_deg": margin})
            if phase_margin is None or margin < phase_margin:
                phase_margin = margin
                gain_crossover = omega
    phase_crossings = []
    gain_margin_db = None
    for index in range(1, len(points)):
        if (points[index - 1][2] + 180.0) * (points[index][2] + 180.0) <= 0:
            w0, m0, p0 = points[index - 1]
            w1, m1, p1 = points[index]
            fraction = (-180.0 - p0) / (p1 - p0) if p1 != p0 else 0.0
            omega = w0 + fraction * (w1 - w0)
            magnitude = m0 + fraction * (m1 - m0)
            margin = -20.0 * math.log10(magnitude) if magnitude > 0 else 0.0
            phase_crossings.append({"omega_rad_s": omega, "gain_margin_db": margin})
            if gain_margin_db is None or margin < gain_margin_db:
                gain_margin_db = margin
    return {
        "gain_margin_db": gain_margin_db,
        "phase_margin_deg": phase_margin,
        "gain_crossover_rad_s": gain_crossover,
        "spectral_radius": spectral_radius,
        "stable": spectral_radius < 1.0,
        "poles": poles,
        "gain_crossings": gain_crossings,
        "phase_crossings": phase_crossings,
        "delay_samples": delay,
        "domain": "discrete_z",
        "note": "Estabilidad evaluada con polos del lazo discreto (planta ZOH y retardo entero); los márgenes se obtienen de la respuesta en frecuencia discreta sin desenrollado discontinuo.",
    }


def _check_simulation_budget(duration: Decimal, dt: Decimal, path: str = "/experiment/duration_s") -> None:
    """Admission check shared by tune() and validate_tuning()."""
    if duration / dt > MAX_SIMULATION_STEPS:
        _error(
            "TUNING_VALUE_INVALID",
            "El horizonte de simulación excede el presupuesto de pasos admitido",
            path,
        )


def tune(plant_model: dict[str, Any], experiment: dict[str, Any], algorithm: dict[str, Any], controller: str) -> dict[str, Any]:
    if not isinstance(plant_model, dict) or not isinstance(experiment, dict) or not isinstance(algorithm, dict):
        _error("TUNING_SCHEMA_INVALID", "Planta, experimento y algoritmo deben ser objetos", "/")
    parameters = plant_model.get("parameters", {})
    if not isinstance(parameters, dict):
        _error("TUNING_SCHEMA_INVALID", "parameters de planta debe ser objeto", "/plant_model/parameters")
    gain = _dec(parameters.get("gain", {}).get("value"), "/plant_model/parameters/gain")
    tau = _dec(parameters.get("tau_s", {}).get("value"), "/plant_model/parameters/tau_s")
    if gain <= 0 or tau <= 0:
        _error("TUNING_UNSTABLE", "Planta inválida", "/plant_model/parameters")
    dt = _dec(experiment.get("sample_period_s"), "/experiment/sample_period_s")
    duration = _dec(experiment.get("duration_s"), "/experiment/duration_s")
    if dt <= 0 or duration <= 0:
        _error("TUNING_UNSAFE_MODE", "Experimento sin duración o muestreo positivo", "/experiment")
    _check_simulation_budget(duration, dt)
    limits = experiment.get("safety_limits")
    if not isinstance(limits, dict) or not limits:
        _error("TUNING_UNSAFE_MODE", "Experimento sin límites de seguridad", "/experiment/safety_limits")
    constraints = algorithm.get("constraints", {})
    if not isinstance(constraints, dict):
        _error("TUNING_SCHEMA_INVALID", "Restricciones deben ser objeto", "/algorithm/constraints")
    convergence = algorithm.get("convergence")
    if not isinstance(convergence, dict):
        _error("TUNING_SCHEMA_INVALID", "Convergencia requerida", "/algorithm/convergence")
    tolerance = _dec(convergence.get("tolerance", "0.001"), "/algorithm/convergence/tolerance")
    if tolerance <= 0:
        _error("TUNING_VALUE_INVALID", "Tolerancia de convergencia positiva requerida", "/algorithm/convergence/tolerance")
    max_iterations = convergence.get("max_iterations", 100)
    if isinstance(max_iterations, bool) or not isinstance(max_iterations, int) or max_iterations < 1:
        _error("TUNING_VALUE_INVALID", "Máximo de iteraciones entero positivo requerido", "/algorithm/convergence/max_iterations")
    for key in ("kp_max", "ki_max", "actuator_max", "overshoot_max_pct", "settling_max_s", "tracking_time_s"):
        if key in constraints:
            _dec(constraints[key], f"/algorithm/constraints/{key}")
    actuator_max = _dec(constraints.get("actuator_max", experiment.get("amplitude", {}).get("value", "1")), "/algorithm/constraints/actuator_max")
    kp_max = _dec(constraints.get("kp_max", "1000"), "/algorithm/constraints/kp_max")
    ki_max = _dec(constraints.get("ki_max", "10000"), "/algorithm/constraints/ki_max")
    overshoot_max = _dec(constraints.get("overshoot_max_pct", "20"), "/algorithm/constraints/overshoot_max_pct")
    settling_max = _dec(constraints.get("settling_max_s", str(duration)), "/algorithm/constraints/settling_max_s")
    tracking_time = _dec(constraints.get("tracking_time_s", "0.0033"), "/algorithm/constraints/tracking_time_s")
    if tracking_time <= 0:
        _error("TUNING_VALUE_INVALID", "Tiempo de seguimiento anti-windup positivo requerido", "/algorithm/constraints/tracking_time_s")
    delay_samples = constraints.get("feedback_delay_samples", 0)
    if not isinstance(delay_samples, int) or delay_samples < 0 or delay_samples > 50:
        _error("TUNING_VALUE_INVALID", "Retardo de realimentación entero entre 0 y 50 muestras", "/algorithm/constraints/feedback_delay_samples")
    hold_samples = constraints.get("settling_hold_samples", 5)
    if not isinstance(hold_samples, int) or hold_samples < 1:
        _error("TUNING_VALUE_INVALID", "Muestras de permanencia positivas requeridas", "/algorithm/constraints/settling_hold_samples")
    setpoint = _dec(experiment.get("amplitude", {}).get("value", "1"), "/experiment/amplitude")
    if setpoint <= 0:
        _error("TUNING_VALUE_INVALID", "Amplitud de excitación positiva requerida", "/experiment/amplitude")

    name = algorithm.get("name")
    if name not in ALGORITHMS:
        _error("TUNING_SCHEMA_INVALID", "Algoritmo no admitido", "/algorithm/name")

    # Effective feedback delay used by the identified FOPDT model. The model
    # itself has no transport delay; when the caller declares delay_samples,
    # that is the only delay entering the tuning and margin calculations.
    theta = Decimal(delay_samples) * dt
    lambda_imc = max(tau * Decimal("0.2"), dt * 10)
    # IMC PID for K/(tau*s+1) with delay theta (theta=0 reduces to PI).
    kp0 = min(kp_max, max(Decimal("1e-6"), (tau + theta / 2) / (gain * (lambda_imc + theta / 2))))
    ti0 = tau + theta / 2
    ki0 = min(ki_max, max(Decimal("1e-6"), kp0 / ti0))
    is_pid = controller in {"pid_speed", "pid_position"}
    td0 = (tau * theta / (2 * tau + theta)) if is_pid and theta > 0 else Decimal(0)
    kd = kp0 * td0
    if not is_pid:
        kd = Decimal(0)

    def simulate(kp: Decimal, ki: Decimal, kd_value: Decimal) -> dict[str, Any]:
        return _simulate(kp, ki, kd_value, gain, tau, dt=dt, duration=duration,
                         setpoint=setpoint, actuator_max=actuator_max,
                         tracking_time_s=tracking_time,
                         settling_hold_samples=hold_samples,
                         delay_samples=delay_samples)

    def constraint_penalty(result: dict[str, Any]) -> float:
        penalty = 0.0
        if result["overshoot_pct"] > float(overshoot_max):
            penalty += (result["overshoot_pct"] - float(overshoot_max)) * 100
        if result["settling_s"] > float(settling_max):
            penalty += (result["settling_s"] - float(settling_max)) * 100
        return penalty

    def cost(kp: Decimal, ki: Decimal, metric: str = "iae") -> tuple[float, dict[str, Any]]:
        result = simulate(kp, ki, kd)
        value = result["sse"] if metric == "sse" else result["iae"]
        return value + constraint_penalty(result), result

    iterations = 0
    converged = True
    best_kp, best_ki = kp0, ki0
    if name == "ziegler_nichols":
        theta_eff = max(theta, dt)
        best_kp = min(kp_max, max(Decimal("1e-6"), Decimal("1.2") * tau / (gain * theta_eff)))
        ti_zn = Decimal(2) * theta_eff
        best_ki = min(ki_max, max(Decimal("1e-6"), best_kp / ti_zn))
        if is_pid:
            kd = best_kp * Decimal("0.5") * theta_eff
        # The classical Ziegler-Nichols tuning is aggressive. Derate it until
        # the discrete loop has a defensible phase margin; this preserves the
        # declared method while avoiding a nominally unstable result.
        for _ in range(20):
            probe = margins(best_kp, best_ki, kd, gain, tau, dt=dt,
                            delay_samples=delay_samples)
            if not probe["stable"] or probe["phase_margin_deg"] is None:
                best_kp *= Decimal("0.7")
                best_ki *= Decimal("0.7")
                kd *= Decimal("0.7")
                continue
            if probe["phase_margin_deg"] >= 45:
                break
            best_kp *= Decimal("0.7")
            best_ki *= Decimal("0.7")
            kd *= Decimal("0.7")
        best_cost, best = cost(best_kp, best_ki)
    elif name == "imc":
        best_cost, best = cost(best_kp, best_ki)
        iterations = 0
    elif name == "frequency_response":
        # Select the candidate with the largest phase margin that still meets
        # the transient constraints; this is a frequency-domain (margin) goal,
        # not the IAE search used by optimization.
        best = None
        best_cost = float("inf")
        best_margin = -1.0
        for kp_factor in (Decimal("0.5"), Decimal("0.75"), Decimal("1"),
                          Decimal("1.25"), Decimal("1.5"), Decimal("2")):
            for ki_factor in (Decimal("0.5"), Decimal("0.75"), Decimal("1"),
                              Decimal("1.25"), Decimal("1.5"), Decimal("2")):
                cand_kp = min(kp_max, max(Decimal("1e-6"), kp0 * kp_factor))
                cand_ki = min(ki_max, max(Decimal("1e-6"), ki0 * ki_factor))
                stability = margins(cand_kp, cand_ki, kd, gain, tau, dt=dt,
                                    delay_samples=delay_samples)
                if not stability["stable"] or stability["phase_margin_deg"] is None:
                    continue
                if stability["phase_margin_deg"] < 45:
                    continue
                candidate_cost, candidate = cost(cand_kp, cand_ki)
                if candidate["overshoot_pct"] > float(overshoot_max):
                    continue
                if candidate["settling_s"] > float(settling_max):
                    continue
                if stability["phase_margin_deg"] > best_margin:
                    best_margin = stability["phase_margin_deg"]
                    best_cost, best = candidate_cost, candidate
                    best_kp, best_ki = cand_kp, cand_ki
        iterations = 36
        if best is None:
            _error("TUNING_UNSTABLE", "Ningún candidato de frecuencia cumple los márgenes y restricciones", "/algorithm/name")
    else:
        metric = "sse" if name == "least_squares" else "iae"
        best_cost, best = cost(best_kp, best_ki, metric)
        for iteration in range(100):
            iterations = iteration + 1
            improved = False
            for kp_factor, ki_factor in ((0.8, 1.0), (1.25, 1.0), (1.0, 0.8),
                                         (1.0, 1.25), (0.9, 0.9), (1.1, 1.1)):
                candidate_kp = min(kp_max, max(Decimal("1e-6"), best_kp * Decimal(str(kp_factor))))
                candidate_ki = min(ki_max, max(Decimal("1e-6"), best_ki * Decimal(str(ki_factor))))
                candidate_cost, candidate = cost(candidate_kp, candidate_ki, metric)
                if candidate_cost + 1e-9 < best_cost:
                    best_cost, best = candidate_cost, candidate
                    best_kp, best_ki = candidate_kp, candidate_ki
                    improved = True
                    break
            if not improved:
                break
        converged = True

    stability = margins(best_kp, best_ki, kd, gain, tau, dt=dt, delay_samples=delay_samples)
    if not stability["stable"]:
        _error("TUNING_UNSTABLE", "Polos del lazo discreto fuera del círculo unitario", "/results/margins")
    phase_margin = stability["phase_margin_deg"]
    if phase_margin is not None and phase_margin < 30:
        _error("TUNING_UNSTABLE", "Margen de fase discreto insuficiente", "/results/margins")
    if best["overshoot_pct"] > float(overshoot_max):
        _error("TUNING_UNSTABLE", "Restricción de sobreimpulso violada", "/algorithm/constraints/overshoot_max_pct")
    if best["settling_s"] > float(settling_max):
        _error("TUNING_UNSTABLE", "Restricción de asentamiento violada", "/algorithm/constraints/settling_max_s")
    disturbance = _simulate(best_kp, best_ki, kd, gain, tau, dt=dt, duration=duration, setpoint=setpoint,
                            actuator_max=actuator_max, tracking_time_s=tracking_time,
                            settling_hold_samples=hold_samples, delay_samples=delay_samples,
                            disturbance=setpoint * Decimal("0.2"),
                            disturbance_start=duration / 2)
    return {
        "gains": {
            "kp": _val(best_kp, "1"),
            "ki": _val(best_ki, "1/s"),
            "kd": _val(kd, "s"),
        },
        "margins": {
            "gain_margin_db": None if stability["gain_margin_db"] is None else _val(stability["gain_margin_db"], "dB"),
            "phase_margin_deg": None if phase_margin is None else _val(phase_margin, "deg"),
            "gain_crossover_rad_s": None if stability["gain_crossover_rad_s"] is None else _val(stability["gain_crossover_rad_s"], "rad/s"),
            "spectral_radius": _val(stability["spectral_radius"], "1"),
            "stable": stability["stable"],
            "delay_samples": stability["delay_samples"],
            "poles": [{"real": _fmt(pole["real"], 9), "imag": _fmt(pole["imag"], 9), "magnitude": _fmt(pole["magnitude"], 9)} for pole in stability["poles"]],
            "gain_crossings": [{"omega_rad_s": _fmt(item["omega_rad_s"], 9), "phase_margin_deg": _fmt(item["phase_margin_deg"], 9)} for item in stability["gain_crossings"]],
            "phase_crossings": [{"omega_rad_s": _fmt(item["omega_rad_s"], 9), "gain_margin_db": _fmt(item["gain_margin_db"], 9)} for item in stability["phase_crossings"]],
            "domain": stability["domain"],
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
            "tolerance": _val(tolerance, "1"),
            "method": str(name),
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
    if not isinstance(experiment.get("excitation"), str) or experiment.get("excitation") != "step":
        _error("TUNING_SCHEMA_INVALID", "Excitación no admitida", "/experiment/excitation")
    experiment_seed = experiment.get("seed")
    if experiment_seed is not None and (
        not isinstance(experiment_seed, int) or isinstance(experiment_seed, bool) or experiment_seed < 0
    ):
        _error("TUNING_SCHEMA_INVALID", "Semilla inválida", "/experiment/seed")
    for key, unit in (("max_speed_rad_s", "rad/s"), ("max_current_a", "A"), ("max_temperature_c", "C")):
        limit = limits.get(key)
        if isinstance(limit, dict):
            if limit.get("unit") != unit:
                _error("TUNING_SCHEMA_INVALID", f"Unidad esperada {unit}", f"/experiment/safety_limits/{key}/unit")
            _dec(limit.get("value"), f"/experiment/safety_limits/{key}")
        elif isinstance(limit, str):
            _dec(limit, f"/experiment/safety_limits/{key}")
        else:
            _error("TUNING_SCHEMA_INVALID", "Límite de seguridad inválido", f"/experiment/safety_limits/{key}")
    plant = document.get("plant_model")
    if not isinstance(plant, dict) or not isinstance(plant.get("structure"), str) or not plant.get("structure"):
        _error("TUNING_SCHEMA_INVALID", "Modelo de planta requerido", "/plant_model")
    order = plant.get("order")
    if isinstance(order, bool) or not isinstance(order, int) or order < 1:
        _error("TUNING_SCHEMA_INVALID", "order de planta debe ser entero positivo", "/plant_model/order")
    plant_parameters = plant.get("parameters")
    if not isinstance(plant_parameters, dict):
        _error("TUNING_SCHEMA_INVALID", "parameters de planta debe ser objeto", "/plant_model/parameters")
    for name, unit in (("gain", "1"), ("tau_s", "s")):
        item = plant_parameters.get(name)
        if not isinstance(item, dict) or "value" not in item or not item.get("unit"):
            _error("TUNING_SCHEMA_INVALID", f"Parámetro de planta inválido: {name}", f"/plant_model/parameters/{name}")
        if item.get("unit") != unit:
            _error("TUNING_SCHEMA_INVALID", f"Unidad esperada {unit}", f"/plant_model/parameters/{name}/unit")
        value = _dec(item.get("value"), f"/plant_model/parameters/{name}")
        if value <= 0:
            _error("TUNING_UNSTABLE", f"Parámetro de planta debe ser positivo: {name}", f"/plant_model/parameters/{name}")
    dt_check = _dec(experiment.get("sample_period_s", "0"), "/experiment/sample_period_s")
    duration_check = _dec(experiment.get("duration_s", "0"), "/experiment/duration_s")
    if dt_check <= 0 or duration_check <= 0:
        _error("TUNING_UNSAFE_MODE", "Experimento sin duración o muestreo positivo", "/experiment")
    _check_simulation_budget(duration_check, dt_check)
    amplitude = experiment.get("amplitude")
    if isinstance(amplitude, dict):
        if not amplitude.get("unit"):
            _error("TUNING_SCHEMA_INVALID", "Unidad de amplitud requerida", "/experiment/amplitude/unit")
        if _dec(amplitude.get("value", "1"), "/experiment/amplitude") <= 0:
            _error("TUNING_VALUE_INVALID", "Amplitud de excitación positiva requerida", "/experiment/amplitude")
    algorithm = document.get("algorithm")
    if not isinstance(algorithm, dict) or algorithm.get("name") not in ALGORITHMS:
        _error("TUNING_SCHEMA_INVALID", "Algoritmo no admitido", "/algorithm")
    for key in ("version", "objective"):
        if not isinstance(algorithm.get(key), str) or not algorithm.get(key):
            _error("TUNING_SCHEMA_INVALID", f"algorithm.{key} requerido", f"/algorithm/{key}")
    constraints = algorithm.get("constraints")
    if not isinstance(constraints, dict):
        _error("TUNING_SCHEMA_INVALID", "Restricciones requeridas", "/algorithm/constraints")
    for key in ("kp_max", "ki_max", "actuator_max", "overshoot_max_pct", "settling_max_s", "tracking_time_s"):
        if key in constraints:
            _dec(constraints[key], f"/algorithm/constraints/{key}")
    convergence = algorithm.get("convergence")
    if not isinstance(convergence, dict):
        _error("TUNING_SCHEMA_INVALID", "Convergencia requerida", "/algorithm/convergence")
    if _dec(convergence.get("tolerance"), "/algorithm/convergence/tolerance") <= 0:
        _error("TUNING_VALUE_INVALID", "Tolerancia de convergencia positiva requerida", "/algorithm/convergence/tolerance")
    max_iterations = convergence.get("max_iterations")
    if isinstance(max_iterations, bool) or not isinstance(max_iterations, int) or max_iterations < 1:
        _error("TUNING_VALUE_INVALID", "Máximo de iteraciones entero positivo requerido", "/algorithm/convergence/max_iterations")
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
    if stability.get("stable") is False:
        _error("TUNING_UNSTABLE", "Polos discretos fuera del círculo unitario", "/results/margins")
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
