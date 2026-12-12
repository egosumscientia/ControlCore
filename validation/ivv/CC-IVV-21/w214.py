"""CC-IVV-21.4 — synchronous machine, stepper and SRM."""
from __future__ import annotations

import json
import math

import mpmath as mp
import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import root

from lib21 import BASE, margin, md_table, probe, record, write_wave

mp.mp.dps = 35
RESULTS = []
RAW = {}


def add(experiment, passed, metrics, tolerance, comparator, implementation,
        conditions, notes):
    RESULTS.append(record(experiment, "conforme" if passed else "no conforme",
                          metrics=metrics, tolerance=tolerance,
                          comparator=comparator, implementation=implementation,
                          conditions=conditions, notes=notes))


def experiment_401():
    rs, ld, lq, lf, lm, rf, pp = 0.5, 0.002, 0.003, 0.4, 0.02, 10.0, 2
    vfield, vpk, freq, omega_m = 20.0, 10.0, 100.0, 50.0
    out = probe("ac", "model=synchronous", f"rs={rs}", f"ld={ld}", f"lq={lq}",
                f"lf={lf}", f"lm={lm}", f"rf={rf}", f"pp={pp}", "j=1000000",
                f"x0=0,0,0,{omega_m},0", f"vfield={vfield}", f"vpk={vpk}",
                f"freq={freq}", "steps=200000", "h=1e-5", "stride=200000")
    y = out["y"][-1]
    ifield = vfield / rf
    det = ld * lf - 1.5 * lm * lm

    def residual(x):
        id_, iq = x
        psid = ld * id_ + lm * ifield
        psiq = lq * iq
        return [vpk - (rs * id_ - freq * psiq),
                0.0 - (rs * iq + freq * psid)]
    sol = root(residual, [0.0, -10.0])
    id_ref, iq_ref = sol.x
    psid = ld * id_ref + lm * ifield
    psiq = lq * iq_ref
    torque_ref = 1.5 * pp * (psid * iq_ref - psiq * id_ref)
    m_id = margin(y[0], id_ref, 1e-3, 1e-2)
    m_iq = margin(y[1], iq_ref, 1e-3, 1e-2)
    m_if = margin(y[2], ifield, 1e-3, 1e-2)
    m_t = margin(y[5], torque_ref, 1e-3, 1e-2)
    RAW["4-01"] = {"product": {"id": y[0], "iq": y[1], "if": y[2],
                               "torque": y[5]},
                   "reference": {"id": id_ref, "iq": iq_ref, "if": ifield,
                                 "torque": torque_ref}}
    add("CC21-4-01", all(m["pass"] for m in (m_id, m_iq, m_if, m_t)),
        {"id": m_id, "iq": m_iq, "if": m_if, "torque": m_t},
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "SciPy", "version": "1.18.1",
         "method": "root of the steady-state dq equations"},
        {"entry": "SynchronousMotorModel"},
        ["sincrona saliente", "ωe=100 rad/s", "vf=20 V"],
        "Campo y saliencia incluidos.")


def experiment_402():
    rs, ld, lq, lf, lm, rf = 0.5, 0.002, 0.003, 0.4, 0.02, 10.0
    out = probe("ac", "model=synchronous", f"rs={rs}", f"ld={ld}", f"lq={lq}",
                f"lf={lf}", f"lm={lm}", f"rf={rf}", "pp=2", "j=1000000",
                "x0=0,0,0,0,0", "vfield=12", "vpk=0", "freq=0",
                "steps=20000", "h=1e-5", "stride=20000")
    y = out["y"][-1]
    det = ld * lf - 1.5 * lm * lm

    def rhs(_t, x):
        psid, psiq, psif = x
        id_ = (lf * psid - lm * psif) / det
        iq = psiq / lq
        ifield = (ld * psif - 1.5 * lm * psid) / det
        return [-rs * id_, -rs * iq, 12.0 - rf * ifield]
    sol = solve_ivp(rhs, (0.0, 0.2), [0.0, 0.0, 0.0], method="DOP853",
                    rtol=1e-12, atol=1e-14, dense_output=True)
    psid_ref, _, psif_ref = sol.sol(0.2)
    if_ref = (ld * psif_ref - 1.5 * lm * psid_ref) / det
    m = margin(y[2], if_ref, 1e-9, 1e-7)
    RAW["4-02"] = {"product_if": y[2], "reference_if": if_ref}
    add("CC21-4-02", m["pass"], m,
        {"profile": "P3", "atol": 1e-9, "rtol": 1e-7},
        {"tool": "SciPy", "version": "1.18.1", "method": "solve_ivp DOP853"},
        {"entry": "SynchronousMotorModel"},
        ["sincrona cilindrica", "escalon de campo 12 V", "0.2 s"],
        "Transitorio de campo con acoplamiento de eje d.")


def stepper_torque(ia, ib, theta, l0, dl, magnet, detent, teeth=50, phases=2):
    torque = 0.0
    for k, current in enumerate([ia, ib]):
        offset = math.pi * k / phases if phases == 2 else 2 * math.pi * k / phases
        angle = teeth * theta - offset
        torque += 0.5 * current ** 2 * (-dl * teeth * math.sin(angle))
        torque += current * (-magnet * teeth * math.sin(angle))
    return torque - detent * math.sin(teeth * theta)


def experiment_403():
    p = {"model": "stepper", "variant": "hybrid", "phases": 2, "teeth": 50,
         "r": 1.0, "l0": 0.01, "dl": 0.002, "magnet": 0.001,
         "detent": 0.002, "j": 0.000001}
    cases = [(1.5, -0.7, 0.013), (0.8, 1.1, 0.007), (-1.2, 0.4, 0.021)]
    errors = []
    rows = []
    for ia, ib, theta in cases:
        out = probe("sim", *[f"{k}={v}" for k, v in p.items()],
                    f"x0={ia},{ib},0,{theta}", "u=0,0,0", "steps=0", "h=1e-4")
        torque = out["y"][0][4]
        ref = stepper_torque(ia, ib, theta, 0.01, 0.002, 0.001, 0.002)
        errors.append(margin(torque, ref, 1e-3, 1e-2))
        rows.append({"ia": ia, "ib": ib, "theta": theta, "torque": torque,
                     "ref": ref})
    RAW["4-03"] = rows
    add("CC21-4-03", all(e["pass"] for e in errors),
        {"max_E": max(e["E"] for e in errors)},
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "mpmath", "version": mp.__version__,
         "method": "analytic holding torque"},
        {"entry": "StepperMotorModel"},
        ["hibrido", "3 puntos de retencion"], "Par de retencion a rotor parado.")


def experiment_404():
    p = {"model": "stepper", "variant": "hybrid", "phases": 2, "teeth": 50,
         "r": 1.0, "l0": 0.01, "dl": 0.002, "magnet": 0.0, "detent": 0.0,
         "j": 1000000.0}
    out = probe("sim", *[f"{k}={v}" for k, v in p.items()],
                "x0=0,0,0,0", "u=12,0,0", "steps=6000", "h=1e-5", "stride=6000")
    current = out["y"][-1][0]
    tau = 0.012 / 1.0
    ref = 12.0 / 1.0 * (1.0 - math.exp(-6.0 * 1e-5 / tau * 100 * 10))
    ref = 12.0 * (1.0 - math.exp(-0.06 / tau))
    m = margin(current, ref, 1e-3, 1e-2)
    RAW["4-04"] = {"product": current, "reference": ref, "t": out["t"][-1]}
    add("CC21-4-04", m["pass"], m,
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "analytic", "method": "RL step response"},
        {"entry": "StepperMotorModel"},
        ["rotor bloqueado", "12 V", "L=12 mH"], "Escalon de corriente.")


def experiment_405():
    lmin, lmax, isat, teeth = 0.01, 0.05, 20.0, 6
    currents = [2.0, 5.0, 10.0, 20.0]
    angles = [0.0, 0.1, 0.3, 0.5]
    out = probe("fluxmap", f"lmin={lmin}", f"lmax={lmax}", f"isat={isat}",
                f"teeth={teeth}", "current=" + ",".join(map(str, currents)),
                "theta=" + ",".join(map(str, angles)))
    errors = []
    rows = []
    for row in out["rows"]:
        i, theta = row["i"], row["theta"]
        inductance = lmin + 0.5 * (lmax - lmin) * (1 + math.cos(teeth * theta))
        coenergy_ref = float(mp.quad(
            lambda x: inductance * isat * mp.tanh(x / isat), [0, i]))
        m = margin(row["coenergy"], coenergy_ref, 1e-3, 1e-2)
        errors.append(m)
        rows.append({"i": i, "theta": theta, "coenergy": row["coenergy"],
                     "ref": coenergy_ref})
    RAW["4-05"] = rows
    add("CC21-4-05", all(e["pass"] for e in errors),
        {"max_E": max(e["E"] for e in errors)},
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "mpmath", "version": mp.__version__,
         "method": "quadrature of the declared flux map"},
        {"entry": "AnalyticSrmFluxMap"},
        ["4 corrientes x 4 angulos"], "Coenergia frente a integral de flujo.")


def experiment_406():
    lmin, lmax, isat, teeth = 0.01, 0.05, 20.0, 6
    currents = [5.0, 10.0, 20.0]
    angles = [0.1, 0.3, 0.5]
    out = probe("fluxmap", f"lmin={lmin}", f"lmax={lmax}", f"isat={isat}",
                f"teeth={teeth}", "current=" + ",".join(map(str, currents)),
                "theta=" + ",".join(map(str, angles)))
    errors = []
    rows = []
    for row in out["rows"]:
        i, theta = row["i"], row["theta"]

        def coenergy(th):
            inductance = lmin + 0.5 * (lmax - lmin) * (1 + mp.cos(teeth * th))
            return inductance * isat * isat * mp.log(mp.cosh(i / isat))
        torque_ref = float(mp.diff(coenergy, mp.mpf(theta)))
        m = margin(row["torque"], torque_ref, 1e-6, 1e-6)
        errors.append(m)
        rows.append({"i": i, "theta": theta, "torque": row["torque"],
                     "ref": torque_ref})
    RAW["4-06"] = rows
    add("CC21-4-06", all(e["pass"] for e in errors),
        {"max_E": max(e["E"] for e in errors)},
        {"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        {"tool": "mpmath", "version": mp.__version__,
         "method": "numerical dW'/dtheta at 35 dps"},
        {"entry": "AnalyticSrmFluxMap"},
        ["3 corrientes x 3 angulos"], "Par como derivada de coenergia.")


def main():
    experiment_401()
    experiment_402()
    experiment_403()
    experiment_404()
    experiment_405()
    experiment_406()
    rows = [[r["experiment"], r["status"]] for r in RESULTS]
    report = "# CC-IVV-21.4 — Síncrona, paso a paso y SRM\n\n"
    report += ("Contraste directo de la máquina síncrona con campo, del motor "
               "paso a paso y del mapa de flujo SRM contra SciPy, mpmath y "
               "soluciones analíticas.\n\n")
    report += md_table(rows, ["Experimento", "Estado"]) + "\n\n"
    report += "Detalle en `resultados.json` y `crudo/raw.json`.\n"
    (BASE / "CC-IVV-21.4" / "crudo").mkdir(parents=True, exist_ok=True)
    (BASE / "CC-IVV-21.4" / "crudo" / "raw.json").write_text(
        json.dumps(RAW, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    write_wave("4", RESULTS, report)


if __name__ == "__main__":
    main()
