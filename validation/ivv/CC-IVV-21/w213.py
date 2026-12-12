"""CC-IVV-21.3 — PMSM and induction machines against motulator."""
from __future__ import annotations

import json
import math

import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import root

from lib21 import BASE, margin, md_table, probe, record, write_wave
from motulator.drive.utils._parameters import (InductionMachinePars,
                                               SynchronousMachinePars)

RESULTS = []
RAW = {}


def add(experiment, passed, metrics, tolerance, comparator, implementation,
        conditions, notes):
    RESULTS.append(record(experiment, "conforme" if passed else "no conforme",
                          metrics=metrics, tolerance=tolerance,
                          comparator=comparator, implementation=implementation,
                          conditions=conditions, notes=notes))


def solve_sm(pars, omega_e, vd, vq):
    def residual(x):
        i = x[0] + 1j * x[1]
        psi = pars.psi_s_dq(i)
        return [vd - (pars.R_s * i.real - omega_e * psi.imag),
                vq - (pars.R_s * i.imag + omega_e * psi.real)]
    sol = root(residual, [vd / pars.R_s, vq / pars.R_s])
    if not sol.success:
        raise RuntimeError("motulator SM solve failed")
    i = sol.x[0] + 1j * sol.x[1]
    psi = pars.psi_s_dq(i)
    torque = float(pars.magnetic_map(psi, 1.0)[1]) * pars.n_p
    return {"id": float(i.real), "iq": float(i.imag),
            "torque": torque, "psi_d": float(psi.real),
            "psi_q": float(psi.imag)}


def pmsm_case(experiment, pars, omega_m, vd, vq, label):
    p = {"model": "pmsm", "variant": "spm" if abs(pars.L_d - pars.L_q) < 1e-12 else "ipm",
         "rs": pars.R_s, "ld": pars.L_d, "lq": pars.L_q,
         "psi": pars.psi_f, "pp": pars.n_p, "j": 1.0e6}
    out = probe("ac", *[f"{k}={v}" for k, v in p.items()],
                f"x0=0,0,{omega_m},0", f"vd={vd}", f"vq={vq}",
                "steps=40000", "h=1e-5", "stride=40000")
    y = out["y"][-1]
    ref = solve_sm(pars, pars.n_p * omega_m, vd, vq)
    m_id = margin(y[0], ref["id"], 1e-3, 1e-2)
    m_iq = margin(y[1], ref["iq"], 1e-3, 1e-2)
    m_t = margin(y[4], ref["torque"], 1e-3, 1e-2)
    RAW[experiment] = {"product": {"id": y[0], "iq": y[1], "torque": y[4]},
                       "motulator": ref}
    add(experiment, m_id["pass"] and m_iq["pass"] and m_t["pass"],
        {"id": m_id, "iq": m_iq, "torque": m_t},
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "motulator", "version": "0.30.0",
         "model": "SynchronousMachinePars"},
        {"entry": "PmsmMotorModel"},
        [label, f"omega_m={omega_m}", f"vd={vd}", f"vq={vq}"],
        "Regimen permanente con tension dq impuesta por el estator.")


def experiment_301():
    pars = SynchronousMachinePars(n_p=2, R_s=0.5, L_d=0.002, L_q=0.002,
                                  psi_f=0.05)
    pmsm_case("CC21-3-01", pars, 100.0, -2.0, 6.0, "SPM")


def experiment_302():
    pars = SynchronousMachinePars(n_p=2, R_s=0.5, L_d=0.0015, L_q=0.003,
                                  psi_f=0.04)
    pmsm_case("CC21-3-02", pars, 100.0, -1.0, 5.0, "IPM")


def induction_ref(pars, omega_s, omega_e, vpk):
    def residual(x):
        psi_s = x[0] + 1j * x[1]
        psi_r = x[2] + 1j * x[3]
        i_s, i_r, _ = pars.magnetic_map(psi_s, psi_r, 1.0)
        return [vpk - (pars.R_s * i_s.real - omega_s * psi_s.imag),
                -(pars.R_s * i_s.imag + omega_s * psi_s.real),
                -(pars.R_r * i_r.real - (omega_s - omega_e) * psi_r.imag),
                -(pars.R_r * i_r.imag + (omega_s - omega_e) * psi_r.real)]
    sol = root(residual, [0.2, 0.0, 0.2, 0.0])
    if not sol.success:
        raise RuntimeError("motulator IM solve failed")
    psi_s = sol.x[0] + 1j * sol.x[1]
    psi_r = sol.x[2] + 1j * sol.x[3]
    i_s, _, tau = pars.magnetic_map(psi_s, psi_r, 1.0)
    return {"current_magnitude": float(abs(i_s)),
            "torque": float(tau) * pars.n_p,
            "psi_s": [float(psi_s.real), float(psi_s.imag)]}


IM_P = {"model": "induction", "rs": 0.8, "rr": 0.6, "ls": 0.085,
        "lr": 0.094, "lm": 0.085, "pp": 2, "j": 1.0e6}


def im_run(omega_s, omega_e, vpk=10.0, steps=50000, stride=50000, h=2e-5):
    out = probe("ac", *[f"{k}={v}" for k, v in IM_P.items()],
                f"x0=0,0,0,0,{omega_e / 2.0},0", f"freq={omega_s}",
                f"vpk={vpk}", f"steps={steps}", f"h={h}", f"stride={stride}")
    return out


def experiment_303():
    pars = InductionMachinePars(n_p=2, R_s=0.8, R_r=0.6, L_ell=0.009, L_s=0.085)
    out = im_run(50.0, 47.5)
    y = out["y"][-1]
    ref = induction_ref(pars, 50.0, 47.5, 10.0)
    m_i = margin(math.hypot(y[0], y[1]), ref["current_magnitude"], 1e-3, 1e-2)
    m_t = margin(y[6], ref["torque"], 1e-3, 1e-2)
    m_s = margin(y[7], 0.05, 1e-3, 1e-2)
    RAW["3-03"] = {"product": {"is": math.hypot(y[0], y[1]), "torque": y[6],
                               "slip": y[7]}, "motulator": ref}
    add("CC21-3-03", m_i["pass"] and m_t["pass"] and m_s["pass"],
        {"current": m_i, "torque": m_t, "slip": m_s},
        {"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        {"tool": "motulator", "version": "0.30.0",
         "model": "InductionMachinePars (Gamma)"},
        {"entry": "InductionMotorModel"},
        ["jaula", "omega_s=50", "s=0.05", "V=10"],
        "Correspondencia Lm=Ls(mot), Lr=Ls+Lsigma.")


def experiment_304():
    pars = InductionMachinePars(n_p=2, R_s=0.8, R_r=0.6, L_ell=0.009, L_s=0.085)
    out = im_run(50.0, 47.5, steps=2500, stride=25, h=2e-5)
    t = np.array(out["t"])
    ids = np.array([row[0] for row in out["y"]])
    iqs = np.array([row[1] for row in out["y"]])
    det = 0.085 * 0.094 - 0.085 ** 2
    lr, lm, ls = 0.094, 0.085, 0.085
    rs, rr = 0.8, 0.6
    ws, we = 50.0, 47.5

    h = 2e-5
    x = np.array([0.0, 0.0, 0.0, 0.0])
    ref_id, ref_iq = [], []

    def make_rhs(tk):
        def rhs(t, y):
            psid, psiq, psidr, psiqr = y
            ids = (lr * psid - lm * psidr) / det
            iqs = (lr * psiq - lm * psiqr) / det
            idr = (ls * psidr - lm * psid) / det
            iqr = (ls * psiqr - lm * psiq) / det
            vd = 10.0 * math.cos(ws * (tk - t))
            vq = -10.0 * math.sin(ws * (t - tk))
            return [vd - rs * ids + ws * psiq,
                    vq - rs * iqs - ws * psid,
                    -rr * idr + (ws - we) * psiqr,
                    -rr * iqr - (ws - we) * psidr]
        return rhs
    for k in range(2501):
        tk = k * h
        if k % 25 == 0:
            ref_id.append((lr * x[0] - lm * x[2]) / det)
            ref_iq.append((lr * x[1] - lm * x[3]) / det)
        if k == 2500:
            break
        sol = solve_ivp(make_rhs(tk), (tk, tk + h), x, method="DOP853",
                        rtol=1e-12, atol=1e-14)
        x = sol.y[:, -1]
    ref_id = np.array(ref_id)
    ref_iq = np.array(ref_iq)
    e_id = float(np.max(np.abs(ids - ref_id)))
    e_iq = float(np.max(np.abs(iqs - ref_iq)))
    n_id = float(np.sqrt(np.sum((ids - ref_id) ** 2) / np.sum(ref_id ** 2)))
    n_iq = float(np.sqrt(np.sum((iqs - ref_iq) ** 2) / np.sum(ref_iq ** 2)))
    passed = (n_id <= 1e-7 and n_iq <= 1e-7 and
              e_id <= 1e-9 + 1e-7 * float(np.max(np.abs(ref_id))) and
              e_iq <= 1e-9 + 1e-7 * float(np.max(np.abs(ref_iq))))
    RAW["3-04"] = {"t": out["t"][:50], "product_id": ids.tolist()[:50],
                   "ref_id": ref_id.tolist()[:50]}
    add("CC21-3-04", passed,
        {"nrms_id": n_id, "nrms_iq": n_iq, "max_id": e_id, "max_iq": e_iq},
        {"profile": "P3", "atol": 1e-9, "rtol": 1e-7, "nrms": 1e-7},
        {"tool": "SciPy", "version": "1.18.1",
         "method": "independent T-model integration (DOP853)"},
        {"entry": "InductionMotorModel"},
        ["arranque desde flujo nulo", "0.05 s", "ws=50"],
        "Serie corta de 2501 muestras; la referencia resuelve las mismas "
        "ecuaciones T de forma independiente.")


def experiment_305():
    pars = SynchronousMachinePars(n_p=2, R_s=0.5, L_d=0.002, L_q=0.002,
                                  psi_f=0.05)
    p = {"model": "pmsm", "rs": 0.5, "ld": 0.002, "lq": 0.002, "psi": 0.05,
         "pp": 2, "j": 1.0e6}
    out = probe("ac", *[f"{k}={v}" for k, v in p.items()],
                "x0=0,0,100,0", "vd=-2", "vq=6", "steps=40000", "h=1e-5",
                "stride=40000")
    y = out["y"][-1]
    i = complex(y[0], y[1])
    psi = pars.psi_s_dq(i)
    tau = float(pars.magnetic_map(psi, 1.0)[1]) * pars.n_p
    m = margin(y[4], tau, 1e-12, 1e-12)
    RAW["3-05"] = {"product": {"id": y[0], "iq": y[1], "torque": y[4]},
                   "motulator_torque": tau, "psi": [psi.real, psi.imag]}
    add("CC21-3-05", m["pass"], m,
        {"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        {"tool": "motulator", "version": "0.30.0",
         "method": "magnetic_map torque from the product currents"},
        {"entry": "PmsmMotorModel"},
        ["SPM", "punto de 3-01"], "Relacion par-flujo-corriente.")


def experiment_306():
    pars = InductionMachinePars(n_p=2, R_s=0.8, R_r=0.6, L_ell=0.009, L_s=0.085)
    slips = [0.02, 0.035, 0.05, 0.075, 0.10]
    rows = []
    ok = True
    for s in slips:
        omega_s = 50.0
        omega_e = omega_s * (1.0 - s)
        out = im_run(omega_s, omega_e, steps=40000, stride=40000, h=2e-5)
        torque = out["y"][-1][6]
        ref = induction_ref(pars, omega_s, omega_e, 10.0)
        m = margin(torque, ref["torque"], 5e-3, 2e-2)
        ok &= m["pass"]
        rows.append({"slip": s, "torque": torque, "ref": ref["torque"],
                     "E": m["E"]})
    RAW["3-06"] = rows
    add("CC21-3-06", ok,
        {"max_E": max(row["E"] for row in rows), "points": rows},
        {"profile": "P5", "atol": 5e-3, "rtol": 2e-2},
        {"tool": "motulator", "version": "0.30.0",
         "method": "static magnetic map at five slips"},
        {"entry": "InductionMotorModel"},
        ["5 deslizamientos 2-10 %"], "Curva par-deslizamiento.")


def main():
    experiment_301()
    experiment_302()
    experiment_303()
    experiment_304()
    experiment_305()
    experiment_306()
    rows = [[r["experiment"], r["status"]] for r in RESULTS]
    report = "# CC-IVV-21.3 — PMSM e inducción frente a motulator\n\n"
    report += ("Contraste directo del modelo PMSM (SPM e IPM) y del modelo de "
               "inducción de ControlCore contra motulator 0.30.0, con "
               "equivalencia de parámetros declarada.\n\n")
    report += md_table(rows, ["Experimento", "Estado"]) + "\n\n"
    report += ("Las diferencias de convención (Γ frente a T, vectores pico, "
               "referencia de rotor) se eliminaron antes de comparar. Detalle "
               "en `resultados.json` y `crudo/raw.json`.\n")
    (BASE / "CC-IVV-21.3" / "crudo").mkdir(parents=True, exist_ok=True)
    (BASE / "CC-IVV-21.3" / "crudo" / "raw.json").write_text(
        json.dumps(RAW, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    write_wave("3", RESULTS, report)


if __name__ == "__main__":
    main()
