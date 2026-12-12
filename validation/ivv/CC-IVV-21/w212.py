"""CC-IVV-21.2 — DC machines and BLDC."""
from __future__ import annotations

import json
import math

import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import brentq

from lib21 import BASE, margin, md_table, probe, record, write_wave

RESULTS = []
RAW = {}


def add(experiment, passed, metrics, tolerance, comparator, implementation,
        conditions, notes):
    RESULTS.append(record(experiment, "conforme" if passed else "no conforme",
                          metrics=metrics, tolerance=tolerance,
                          comparator=comparator, implementation=implementation,
                          conditions=conditions, notes=notes))


def experiment_201():
    p = {"model": "dc", "variant": "pmdc", "ra": 1.2, "la": 0.004,
         "ke": 0.055, "kt": 0.055, "j": 0.0008}
    out = probe("sim", *[f"{k}={v}" for k, v in p.items()],
                "x0=0,0,0,0", "u=12,0,0.02", "steps=6000", "h=1e-3", "stride=6000")
    ia, omega = out["y"][-1][0], out["y"][-1][2]
    ia_ref = 0.02 / 0.055
    omega_ref = (12.0 - 1.2 * ia_ref) / 0.055
    m_ia = margin(ia, ia_ref, 1e-3, 1e-2)
    m_w = margin(omega, omega_ref, 1e-3, 1e-2)
    RAW["2-01"] = out
    add("CC21-2-01", m_ia["pass"] and m_w["pass"],
        {"current": m_ia, "speed": m_w},
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "analytic", "method": "DC steady state"},
        {"entry": "DcMotorModel"},
        ["PMDC", "12 V", "TL=0.02 N m", "6 s"], "Regimen permanente.")


def experiment_202():
    p = {"model": "dc", "variant": "separately_excited", "ra": 1.2, "la": 0.004,
         "rf": 10.0, "lf": 0.2, "ke": 0.055, "kt": 0.055, "flux_sat": 100.0,
         "j": 0.0008}
    out = probe("sim", *[f"{k}={v}" for k, v in p.items()],
                "x0=0,0,0,0,0,0", "u=12,12,0", "steps=1000", "h=1e-4", "stride=1000")
    ia, ifield, omega = out["y"][-1][0], out["y"][-1][1], out["y"][-1][2]

    def rhs(_t, y):
        ia, ifield, w = y
        flux = (ifield / math.sqrt(1 + (ifield / 100.0) ** 2))
        ref = 1.0 / math.sqrt(1 + (1.0 / 100.0) ** 2)
        flux /= ref
        return [(12.0 - 1.2 * ia - 0.055 * flux * w) / 0.004,
                (12.0 - 10.0 * ifield) / 0.2,
                (0.055 * flux * ia) / 0.0008]
    sol = solve_ivp(rhs, (0.0, 0.1), [0.0, 0.0, 0.0], method="DOP853",
                    rtol=1e-12, atol=1e-14, dense_output=True)
    refs = sol.sol(0.1)
    m = [margin(v, float(r), 1e-9, 1e-7) for v, r in zip([ia, ifield, omega], refs)]
    RAW["2-02"] = out
    add("CC21-2-02", all(x["pass"] for x in m),
        {"current": m[0], "field": m[1], "speed": m[2]},
        {"profile": "P3", "atol": 1e-9, "rtol": 1e-7},
        {"tool": "SciPy", "version": "1.18.1", "method": "solve_ivp DOP853"},
        {"entry": "DcMotorModel"},
        ["excitacion separada", "0.1 s"], "Transitorio de inducido y campo.")


def experiment_203():
    p = {"model": "dc", "variant": "series", "ra": 1.2, "rse": 0.3,
         "la": 0.004, "lse": 0.1, "ke": 0.055, "kt": 0.055,
         "flux_sat": 100.0, "j": 0.001}
    out = probe("sim", *[f"{k}={v}" for k, v in p.items()],
                "x0=0,0,0,0", "u=12,0,0.01", "steps=300000", "h=1e-3", "stride=300000")
    ia, omega = out["y"][-1][0], out["y"][-1][2]

    def flux(i):
        return (i / math.sqrt(1 + (i / 100.0) ** 2)) / (1.0 / math.sqrt(1 + (1.0 / 100.0) ** 2))

    ia_ref = brentq(lambda i: 0.055 * flux(i) * i - 0.01, 1e-6, 50.0)
    omega_ref = (12.0 - 1.5 * ia_ref) / (0.055 * flux(ia_ref))
    m_ia = margin(ia, ia_ref, 1e-3, 1e-2)
    m_w = margin(omega, omega_ref, 1e-3, 1e-2)
    RAW["2-03"] = out
    add("CC21-2-03", m_ia["pass"] and m_w["pass"],
        {"current": m_ia, "speed": m_w},
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "SciPy", "version": "1.18.1", "method": "brentq steady state"},
        {"entry": "DcMotorModel"},
        ["serie", "12 V", "TL=0.01 N m", "300 s"], "Saturacion de flujo incluida.")


def trapezoid(theta):
    x = (theta % (2 * math.pi)) / (2 * math.pi)
    if x < 1 / 12:
        return 12 * x
    if x < 5 / 12:
        return 1.0
    if x < 7 / 12:
        return 1.0 - 12 * (x - 5 / 12)
    if x < 11 / 12:
        return -1.0
    return -1.0 + 12 * (x - 11 / 12)


def waveforms(theta):
    a = trapezoid(theta)
    b = trapezoid(theta - 2 * math.pi / 3)
    c = trapezoid(theta + 2 * math.pi / 3)
    common = (a + b + c) / 3
    return a - common, b - common, c - common


def experiment_204():
    p = {"model": "bldc", "r": 0.5, "l": 0.004, "m": 0.0005, "ke": 0.05,
         "kt": 0.05, "pp": 1, "j": 0.001}
    out = probe("sim", *[f"{k}={v}" for k, v in p.items()],
                "x0=0,0,0,0", "u=12,0,0,0,-1", "steps=500", "h=2e-4", "stride=500")
    ia, ib, omega = out["y"][-1][0], out["y"][-1][1], out["y"][-1][3]

    def rhs(_t, y):
        ia, ib, w, th = y
        ic = -ia - ib
        fa, fb, fc = waveforms(th)
        emf = [0.05 * f * w for f in (fa, fb, fc)]
        neutral = (12.0 + 0.0 + 0.0 - sum(emf)) / 3
        eff = 0.004 - 0.0005
        torque = 0.05 * (fa * ia + fb * ib + fc * ic)
        return [(12.0 - neutral - 0.5 * ia - emf[0]) / eff,
                (0.0 - neutral - 0.5 * ib - emf[1]) / eff,
                torque / 0.001, w]
    sol = solve_ivp(rhs, (0.0, 0.1), [0.0, 0.0, 0.0, 0.0], method="DOP853",
                    rtol=1e-10, atol=1e-12, dense_output=True)
    refs = sol.sol(0.1)
    m = [margin(v, float(r), 5e-3, 5e-2) for v, r in zip([ia, ib, omega], [refs[0], refs[1], refs[2]])]
    RAW["2-04"] = out
    add("CC21-2-04", all(x["pass"] for x in m),
        {"ia": m[0], "ib": m[1], "speed": m[2]},
        {"profile": "P5", "atol": 5e-3, "rtol": 5e-2},
        {"tool": "SciPy", "version": "1.18.1", "method": "solve_ivp DOP853"},
        {"entry": "BldcMotorModel"},
        ["BLDC", "12 V fase A", "0.1 s"], "Conmutacion no incluida; modelo fisico.")


def experiment_205():
    p = {"model": "bldc", "r": 0.5, "l": 0.004, "m": 0.0005, "ke": 0.05,
         "kt": 0.05, "pp": 1, "j": 1.0e6}
    angles = [0.1, 0.5, 0.9, 1.3, 1.7, 2.1, 2.5, 2.9]
    errors = []
    rows = []
    for theta in angles:
        out = probe("sim", *[f"{k}={v}" for k, v in p.items()],
                    f"x0=1.2,-0.8,100,{theta}", "u=0,0,0,0,-1",
                    "steps=0", "h=1e-4")
        torque = out["y"][0][5]
        fa, fb, fc = waveforms(theta)
        ref = 0.05 * (fa * 1.2 + fb * (-0.8) + fc * (-1.2 - (-0.8)))
        errors.append(margin(torque, ref, 1e-3, 1e-2))
        rows.append({"theta": theta, "torque": torque, "ref": ref})
    RAW["2-05"] = rows
    add("CC21-2-05", all(e["pass"] for e in errors),
        {"max_E": max(e["E"] for e in errors),
         "max_abs": max(e["abs_error"] for e in errors)},
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "analytic", "method": "trapezoidal EMF and torque"},
        {"entry": "BldcMotorModel"},
        ["8 angulos", "ia=1.2 A", "ib=-0.8 A"], "Par electromagnetico.")


def experiment_206():
    p = "rs=1.2 l=0.004 ke=0.055 bw=300 minemf=0.02 maxspeed=400 conf=0.002"
    out = probe("dcobserver", *p.split(), "omega=100", "current=0.5",
                "steps=5000", "h=1e-4", "stride=500")
    speed = out["speed"][-1]
    # Independent implementation of the declared observer law.
    h = 1e-4
    current_hat = 0.5
    emf = 0.0
    gain = 2.0 * 300.0 - 1.2 / 0.004
    emf_gain = 0.004 * 300.0 * 300.0
    ref_speed = 0.0
    for _ in range(5000):
        voltage = 1.2 * 0.5 + 0.055 * 100.0
        error = 0.5 - current_hat
        current_hat += h * ((voltage - 1.2 * current_hat - emf) / 0.004 + gain * error)
        emf -= h * emf_gain * error
        ref_speed = emf / 0.055
    m = margin(speed, ref_speed, 0.02, 2e-2)
    RAW["2-06"] = out
    add("CC21-2-06", m["pass"], m,
        {"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        {"tool": "SciPy", "version": "1.18.1", "method": "independent observer integration"},
        {"entry": "DcBackEmfObserver"},
        ["omega=100 rad/s", "0.5 s"], "Observador DC; verdad 100 rad/s.")


def main():
    experiment_201()
    experiment_202()
    experiment_203()
    experiment_204()
    experiment_205()
    experiment_206()
    rows = [[r["experiment"], r["status"]] for r in RESULTS]
    report = "# CC-IVV-21.2 — Máquinas DC y BLDC\n\n"
    report += ("Contraste directo del modelo DC (PM, excitación separada y serie), "
               "el modelo BLDC y el observador DC contra soluciones analíticas, "
               "SciPy y una integración independiente.\n\n")
    report += md_table(rows, ["Experimento", "Estado"]) + "\n\n"
    report += "Detalle numérico en `resultados.json` y `crudo/raw.json`.\n"
    (BASE / "CC-IVV-21.2" / "crudo").mkdir(parents=True, exist_ok=True)
    (BASE / "CC-IVV-21.2" / "crudo" / "raw.json").write_text(
        json.dumps(RAW, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    write_wave("2", RESULTS, report)


if __name__ == "__main__":
    main()
