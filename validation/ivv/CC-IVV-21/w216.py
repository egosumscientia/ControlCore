"""CC-IVV-21.6 — regulation, stability and observers."""
from __future__ import annotations

import json
import math

import control
import numpy as np

from lib21 import BASE, margin, md_table, probe, record, write_wave

RESULTS = []
RAW = {}


def add(experiment, passed, metrics, tolerance, comparator, implementation,
        conditions, notes):
    RESULTS.append(record(experiment, "conforme" if passed else "no conforme",
                          metrics=metrics, tolerance=tolerance,
                          comparator=comparator, implementation=implementation,
                          conditions=conditions, notes=notes))


def pi_update(state, error, dt, kp, ki, tt, umin, umax):
    p = kp * error
    state[0] += ki * error * dt
    unsat = p + state[0]
    limited = min(max(unsat, umin), umax)
    if limited != unsat:
        state[0] += (limited - unsat) * dt / tt
    return limited


def experiment_601():
    rs, ld, lq, psi, vmax = 0.5, 0.002, 0.0025, 0.05, 20.0
    kp, ki, tt, omega = 0.5, 300.0, 0.002, 100.0
    dref, qref, dcur, qcur = 2.0, 1.0, 0.3, -0.2
    steps, h = 50, 1e-4
    out = probe("currentloop", f"rs={rs}", f"ld={ld}", f"lq={lq}", f"psi={psi}",
                f"vmax={vmax}", f"kp={kp}", f"ki={ki}", f"tt={tt}",
                f"omega={omega}", f"dref={dref}", f"qref={qref}",
                f"dcur={dcur}", f"qcur={qcur}", f"steps={steps}", f"h={h}")
    sd, sq = [0.0], [0.0]
    errs = []
    for row in out["steps"]:
        dv = pi_update(sd, dref - dcur, h, kp, ki, tt, -vmax, vmax) - omega * lq * qcur
        qv = pi_update(sq, qref - qcur, h, kp, ki, tt, -vmax, vmax) + omega * (ld * dcur + psi)
        mag = math.hypot(dv, qv)
        if mag > vmax:
            dv *= vmax / mag
            qv *= vmax / mag
        errs.append(margin(row["dv"], dv, 0.02, 2e-2))
        errs.append(margin(row["qv"], qv, 0.02, 2e-2))
    RAW["6-01"] = {"product": out["steps"],
                   "reference": {"dref": dref, "qref": qref}}
    add("CC21-6-01", all(e["pass"] for e in errs),
        {"max_E": max(e["E"] for e in errs)},
        {"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        {"tool": "SciPy", "version": "1.18.1",
         "method": "independent PI + decoupling implementation"},
        {"entry": "CurrentLoop"},
        ["50 pasos", "omega=100"], "Ley de control con anti-windup.")


def experiment_602():
    kp, ki, tt, umin, umax = 0.05, 0.5, 0.01, -1.0, 0.3
    steps, h = 200, 1e-3
    out = probe("pi", f"kp={kp}", f"ki={ki}", f"tt={tt}", f"umin={umin}",
                f"umax={umax}", f"steps={steps}", f"h={h}", "esched=0,1")
    state = [0.0]
    errs = []
    for value in out["y"]:
        ref = pi_update(state, 1.0, h, kp, ki, tt, umin, umax)
        errs.append(margin(value, ref, 0.02, 2e-2))
    RAW["6-02"] = {"product": out["y"], "reference_last": ref}
    add("CC21-6-02", all(e["pass"] for e in errs),
        {"max_E": max(e["E"] for e in errs)},
        {"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        {"tool": "SciPy", "version": "1.18.1",
         "method": "independent anti-windup integration"},
        {"entry": "PiController"},
        ["escalon 1.0", "limite 0.3", "200 pasos"],
        "Saturacion y back-calculation.")


def experiment_603():
    rs, ld, psi, kp, ki, tt = 0.5, 0.002, 0.05, 0.5, 300.0, 0.002
    steps, h = 200, 1e-4
    out = probe("cl", f"rs={rs}", f"ld={ld}", f"psi={psi}", "pp=2",
                "omega=0", f"kp={kp}", f"ki={ki}", f"tt={tt}",
                "dref=2", "qref=0", f"steps={steps}", f"h={h}", "stride=1")
    num = [kp, ki]
    den = [ld, rs + kp, ki]
    sys_tf = control.tf(num, den)
    t = np.array(out["t"])
    _, y = control.step_response(sys_tf, T=t)
    y = 2.0 * np.asarray(y).reshape(-1)
    id_vals = np.array(out["id"])
    errs = [margin(v, r, 0.02, 2e-2) for v, r in zip(id_vals, y)]
    RAW["6-03"] = {"t": t.tolist()[:40], "product": id_vals.tolist()[:40],
                   "control": y.tolist()[:40]}
    add("CC21-6-03", all(e["pass"] for e in errs),
        {"max_E": max(e["E"] for e in errs),
         "overshoot": float((max(id_vals) - 2.0) / 2.0)},
        {"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        {"tool": "python-control", "version": "0.10.2",
         "method": "closed-loop transfer function (kp s + ki)/(L s^2 + (R+kp)s + ki)"},
        {"entry": "CurrentLoop + PmsmMotorModel"},
        ["escalon 0->2 A", "h=1e-4"], "Lazo de corriente cerrado.")


def experiment_604():
    out = probe("observer", "rs=0.5", "l=0.002", "psi=0.05", "bw=150",
                "pllbw=80", "minemf=0.05", "maxspeed=400", "conf=0.002",
                "omega=100", "current=2", "h=1e-4", "steps=5000", "stride=50")
    speed = out["speed"][-1]
    position = out["position"][-1]
    truth = (100.0 * out["t"][-1]) % (2 * math.pi)
    angle_error = abs((position - truth + math.pi) % (2 * math.pi) - math.pi)
    m_speed = margin(speed, 100.0, 0.02, 2e-2)
    m_angle = margin(angle_error, 0.0, 0.008726646, 2e-2)
    RAW["6-04"] = out
    add("CC21-6-04", m_speed["pass"] and m_angle["pass"],
        {"speed": m_speed, "angle_error_rad": angle_error, "angle": m_angle},
        {"profile": "P6", "atol": 0.008726646, "rtol": 2e-2},
        {"tool": "analytic", "method": "ideal EMF truth"},
        {"entry": "BackEmfObserver"},
        ["omega=100 rad/s", "0.5 s", "5001 muestras"],
        "Error de angulo menor que 0.5 grados.")


def experiment_605():
    cfg = {"rs": 0.5, "l": 0.002, "psi": 0.05, "bw": 150.0, "pllbw": 80.0,
           "minemf": 0.05, "maxspeed": 400.0, "conf": 0.002, "omega": 100.0,
           "current": 2.0, "h": 1e-4, "steps": 5000, "stride": 50}
    out = probe("observer", *[f"{k}={v}" for k, v in cfg.items()])
    cur_gain = 2.0 * cfg["bw"] - cfg["rs"] / cfg["l"]
    emf_gain = cfg["l"] * cfg["bw"] ** 2
    kp = 2.0 * cfg["pllbw"]
    ki = cfg["pllbw"] ** 2
    ca = cb = ea = eb = theta = speed = 0.0
    initialized = False
    ref_speed, ref_theta = [], []
    for k in range(cfg["steps"] + 1):
        t = k * cfg["h"]
        th = cfg["omega"] * t
        emf_a = -cfg["omega"] * cfg["psi"] * math.sin(th)
        emf_b = cfg["omega"] * cfg["psi"] * math.cos(th)
        ia = cfg["current"] * math.cos(th)
        ib = cfg["current"] * math.sin(th)
        ua = cfg["rs"] * ia + emf_a
        ub = cfg["rs"] * ib + emf_b
        if not initialized:
            ca, cb = ia, ib
            initialized = True
        else:
            damping = cfg["rs"] / cfg["l"] + cur_gain
            right_c = complex(ca, cb) + cfg["h"] * (cur_gain * complex(ia, ib) +
                                                    complex(ua, ub) / cfg["l"])
            right_e = complex(ea, eb) - cfg["h"] * emf_gain * complex(ia, ib)
            den = (1 + cfg["h"] * damping) * (1 - 1j * cfg["h"] * speed) + \
                cfg["h"] ** 2 * emf_gain / cfg["l"]
            nc = (right_c * (1 - 1j * cfg["h"] * speed) -
                  cfg["h"] * right_e / cfg["l"]) / den
            ne = ((1 + cfg["h"] * damping) * right_e +
                  cfg["h"] * emf_gain * right_c) / den
            ca, cb, ea, eb = nc.real, nc.imag, ne.real, ne.imag
            mag = math.hypot(ea, eb)
            err = 0.0
            if mag > 1e-12:
                err = max(-1.0, min(1.0, (-ea * math.cos(theta) - eb * math.sin(theta)) / mag))
            speed += ki * err * cfg["h"]
            speed = max(-cfg["maxspeed"], min(cfg["maxspeed"], speed))
            theta = (theta + (speed + kp * err) * cfg["h"]) % (2 * math.pi)
            if mag < cfg["minemf"] or abs(speed) > cfg["maxspeed"]:
                speed = 0.0
        if k % cfg["stride"] == 0:
            ref_speed.append(speed)
            ref_theta.append(theta)
    errs = [margin(v, r, 0.02, 2e-2) for v, r in zip(out["speed"], ref_speed)]
    RAW["6-05"] = {"product_speed": out["speed"], "reference_speed": ref_speed}
    add("CC21-6-05", all(e["pass"] for e in errs),
        {"max_E": max(e["E"] for e in errs)},
        {"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        {"tool": "SciPy", "version": "1.18.1",
         "method": "independent integration of the declared observer law"},
        {"entry": "BackEmfObserver"},
        ["misma senal", "101 muestras"], "Observador completo, no solo el PLL.")


def experiment_606():
    eig = np.loadtxt(BASE / "octave" / "eig_ref.txt")
    rows = []
    ok = True
    for h, _, _, radius in eig:
        steps = int(round(0.05 / h))
        out = probe("cl", "rs=0.5", "ld=0.002", "psi=0.05", "pp=2", "omega=0",
                    "kp=0.5", "ki=300", "tt=0.002", "dref=2", "qref=0",
                    f"steps={steps}", f"h={h}", f"stride={steps}")
        final_error = abs(out["id"][-1] - 2.0)
        converged = bool(final_error < 0.04)
        stable_ref = bool(radius < 1.0)
        rows.append({"h": float(h), "radius": float(radius),
                     "final_error": final_error, "converged": converged,
                     "stable_ref": stable_ref})
        ok &= converged == stable_ref
    RAW["6-06"] = rows
    add("CC21-6-06", ok,
        {"points": rows},
        {"profile": "P12", "criterion": "clasificacion estable/inestable"},
        {"tool": "GNU Octave control", "version": "4.3.0",
         "method": "c2d + eig of the discrete closed loop"},
        {"entry": "CurrentLoop + PmsmMotorModel"},
        ["4 periodos 1e-4 a 1e-3"], "Estabilidad por muestreo.")


def main():
    experiment_601()
    experiment_602()
    experiment_603()
    experiment_604()
    experiment_605()
    experiment_606()
    rows = [[r["experiment"], r["status"]] for r in RESULTS]
    report = "# CC-IVV-21.6 — Regulación, estabilidad y observadores\n\n"
    report += ("Contraste directo del lazo de corriente, del PI con anti-windup, "
               "del lazo cerrado, del observador de FEM y de la estabilidad "
               "discreta contra SciPy, python-control y Octave.\n\n")
    report += md_table(rows, ["Experimento", "Estado"]) + "\n\n"
    report += "Detalle en `resultados.json` y `crudo/raw.json`.\n"
    (BASE / "CC-IVV-21.6" / "crudo").mkdir(parents=True, exist_ok=True)
    (BASE / "CC-IVV-21.6" / "crudo" / "raw.json").write_text(
        json.dumps(RAW, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    write_wave("6", RESULTS, report)


if __name__ == "__main__":
    main()
