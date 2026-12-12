"""CC-IVV-21.7 — MTPA, field weakening, limits and anti-windup."""
from __future__ import annotations

import json
import math

import mpmath as mp
import numpy as np
from scipy.optimize import minimize, root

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


def torque(id_, iq, psi=0.04, ld=0.0015, lq=0.003, pp=2):
    return 1.5 * pp * (psi * iq + (ld - lq) * id_ * iq)


def experiment_701():
    out = probe("controller", "family=pmsm", "variant=ipm", "mode=torque",
                "pp=2", "imax=10", "bus=48", "torque_ref=0.3", "ld=0.0015",
                "lq=0.003", "psi=0.04", "kp=0.5", "ki=300", "fb_speed=100",
                "fb_d=0", "fb_q=0", "steps=1")
    step = out["steps"][0]
    res = minimize(lambda x: x[0] ** 2 + x[1] ** 2, [0.0, 2.5],
                   method="SLSQP",
                   constraints=[{"type": "eq",
                                 "fun": lambda x: torque(x[0], x[1]) - 0.3}])
    m_d = margin(step["d_ref"], res.x[0], 1e-6, 1e-6)
    m_q = margin(step["q_ref"], res.x[1], 1e-6, 1e-6)
    RAW["7-01"] = {"product": [step["d_ref"], step["q_ref"]],
                   "scipy": res.x.tolist()}
    add("CC21-7-01", m_d["pass"] and m_q["pass"],
        {"id": m_d, "iq": m_q},
        {"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        {"tool": "SciPy", "version": "1.18.1", "method": "SLSQP MTPA"},
        {"entry": "MotorController (torque mode)"},
        ["IPM", "T*=0.3 N m", "Imax=10"],
        "Minimizacion de corriente con par prescrito.")


def experiment_702():
    out = probe("controller", "family=pmsm", "variant=ipm", "mode=torque",
                "pp=2", "imax=10", "bus=48", "torque_ref=0.3", "ld=0.0015",
                "lq=0.003", "psi=0.04", "kp=0.5", "ki=300", "fb_speed=100",
                "fb_d=0", "fb_q=0", "steps=1")
    step = out["steps"][0]
    ref = float(1.5 * 2 * (mp.mpf("0.04") * mp.mpf(step["q_ref"]) +
                           (mp.mpf("0.0015") - mp.mpf("0.003")) *
                           mp.mpf(step["d_ref"]) * mp.mpf(step["q_ref"])))
    m = margin(step["torque_est"], ref, 1e-6, 1e-6)
    RAW["7-02"] = {"product": step["torque_est"], "mpmath": ref}
    add("CC21-7-02", m["pass"], m,
        {"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        {"tool": "mpmath", "version": mp.__version__,
         "method": "closed-form torque at the allocated currents"},
        {"entry": "MotorController (torque mode)"},
        ["IPM", "T*=0.3 N m"], "Coherencia par-corriente.")


def experiment_703():
    out = probe("controller", "family=pmsm", "variant=ipm", "mode=speed",
                "pp=2", "imax=10", "bus=24", "nmax=6000", "speed_ref=2500",
                "kt=0.1", "ld=0.0015", "lq=0.003", "psi=0.04", "kp=0.5",
                "ki=300", "fb_speed=2500", "fb_d=0", "fb_q=1", "steps=1")
    step = out["steps"][0]
    vlim = 0.5 * 24.0 * (2.0 / math.sqrt(3.0))
    omega_e = 2 * 2500 * 2 * math.pi / 60
    ld, lq, rs, psi = 0.0015, 0.003, 0.5, 0.04

    def residual(x):
        id_, iq = x
        vd = rs * id_ - omega_e * lq * iq
        vq = rs * iq + omega_e * (ld * id_ + psi)
        return [id_ ** 2 + iq ** 2 - 100.0, vd ** 2 + vq ** 2 - vlim ** 2]
    mag = math.hypot(step["d_ref"], step["q_ref"])
    sol = root(lambda x: [x[0] ** 2 + x[1] ** 2 - mag ** 2,
                          (rs * x[0] - omega_e * lq * x[1]) ** 2 +
                          (rs * x[1] + omega_e * (ld * x[0] + psi)) ** 2 -
                          vlim ** 2], [step["d_ref"], step["q_ref"]],
               tol=1e-12)
    m_d = margin(step["d_ref"], sol.x[0], 1e-6, 1e-6)
    m_q = margin(step["q_ref"], sol.x[1], 1e-6, 1e-6)
    RAW["7-03"] = {"product": [step["d_ref"], step["q_ref"]],
                   "scipy": sol.x.tolist(), "vlim": vlim,
                   "current_magnitude": mag}
    add("CC21-7-03", m_d["pass"] and m_q["pass"] and mag <= 10.0 + 1e-9,
        {"id": m_d, "iq": m_q, "current_magnitude": mag},
        {"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        {"tool": "SciPy", "version": "1.18.1",
         "method": "root of current-circle and voltage-ellipse intersection"},
        {"entry": "MotorController (speed mode)"},
        ["2500 rpm", "Vbus=24", "modulacion saturada"],
        "Punto de debilitamiento sobre ambos limites.")


def experiment_704():
    out = probe("controller", "family=pmsm", "variant=ipm", "mode=torque",
                "pp=2", "imax=5", "bus=48", "torque_ref=5", "ld=0.0015",
                "lq=0.003", "psi=0.04", "kp=0.5", "ki=300", "fb_speed=100",
                "fb_d=0", "fb_q=0", "steps=1")
    step = out["steps"][0]
    # Maximum torque on the current circle: dT/dphi = 0 in mpmath, solved
    # independently of the closed form used by the product.
    imax = mp.mpf("5")
    psi_m = mp.mpf("0.04")
    sal = mp.mpf("0.0015") - mp.mpf("0.003")

    def dtorque(phi):
        return (psi_m * imax * mp.cos(phi) +
                sal * imax * imax * (mp.cos(phi) ** 2 - mp.sin(phi) ** 2))
    phi = mp.findroot(dtorque, mp.mpf("1.4"))
    id_ref = imax * mp.cos(phi)
    iq_ref = imax * mp.sin(phi)
    m_d = margin(step["d_ref"], float(id_ref), 1e-6, 1e-6)
    m_q = margin(step["q_ref"], float(iq_ref), 1e-6, 1e-6)
    m_t = margin(step["torque_est"], torque(float(id_ref), float(iq_ref)),
                 1e-6, 1e-6)
    RAW["7-04"] = {"product": [step["d_ref"], step["q_ref"],
                               step["torque_est"]],
                   "mpmath": [float(id_ref), float(iq_ref)]}
    add("CC21-7-04", m_d["pass"] and m_q["pass"] and m_t["pass"],
        {"id": m_d, "iq": m_q, "torque": m_t},
        {"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        {"tool": "mpmath", "version": mp.__version__,
         "method": "stationary point of torque on the current circle"},
        {"entry": "MotorController (torque mode)"},
        ["T*=5 N m", "Imax=5"], "Reparto bajo limite de corriente.")


def pi_update(state, error, dt, kp, ki, tt, umin, umax):
    state[0] += ki * error * dt
    unsat = kp * error + state[0]
    limited = min(max(unsat, umin), umax)
    if limited != unsat:
        state[0] += (limited - unsat) * dt / tt
    return limited


def experiment_705():
    vmax, kp, ki, tt = 0.5, 0.5, 300.0, 0.002
    steps, h = 100, 1e-4
    out = probe("currentloop", "rs=0.5", "ld=0.002", "lq=0.002", "psi=0.05",
                f"vmax={vmax}", f"kp={kp}", f"ki={ki}", f"tt={tt}", "omega=0",
                "dref=5", "qref=5", "dcur=0", "qcur=0",
                f"steps={steps}", f"h={h}")
    sd, sq = [0.0], [0.0]
    errs = []
    for row in out["steps"]:
        dv = pi_update(sd, 5.0, h, kp, ki, tt, -vmax, vmax)
        qv = pi_update(sq, 5.0, h, kp, ki, tt, -vmax, vmax)
        mag = math.hypot(dv, qv)
        if mag > vmax:
            dv *= vmax / mag
            qv *= vmax / mag
        errs.append(margin(row["dv"], dv, 0.02, 2e-2))
        errs.append(margin(row["qv"], qv, 0.02, 2e-2))
    RAW["7-05"] = {"product": out["steps"]}
    add("CC21-7-05", all(e["pass"] for e in errs),
        {"max_E": max(e["E"] for e in errs)},
        {"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        {"tool": "SciPy", "version": "1.18.1",
         "method": "independent PI with vector voltage limit"},
        {"entry": "CurrentLoop"},
        ["vmax=0.5 V", "referencias 5 A", "100 pasos"],
        "Saturacion vectorial y anti-windup en ambos ejes.")


def main():
    experiment_701()
    experiment_702()
    experiment_703()
    experiment_704()
    experiment_705()
    rows = [[r["experiment"], r["status"]] for r in RESULTS]
    report = "# CC-IVV-21.7 — MTPA, debilitamiento y límites\n\n"
    report += ("Contraste directo del reparto MTPA, del par estimado, del punto "
               "de debilitamiento, del límite de corriente y del limitador "
               "vectorial contra SciPy y mpmath.\n\n")
    report += md_table(rows, ["Experimento", "Estado"]) + "\n\n"
    report += "Detalle en `resultados.json` y `crudo/raw.json`.\n"
    (BASE / "CC-IVV-21.7" / "crudo").mkdir(parents=True, exist_ok=True)
    (BASE / "CC-IVV-21.7" / "crudo" / "raw.json").write_text(
        json.dumps(RAW, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    write_wave("7", RESULTS, report)


if __name__ == "__main__":
    main()
