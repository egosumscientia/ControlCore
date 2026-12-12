"""CC-IVV-21.1 — transforms, integration and convergence."""
from __future__ import annotations

import math

import mpmath as mp
import numpy as np
from scipy.integrate import solve_ivp

from lib21 import BASE, margin, md_table, nrms, probe, record, write_wave

mp.mp.dps = 40
RESULTS = []
RAW = {}


def p1(values, refs, atol=1e-12, rtol=1e-12):
    rows = [margin(v, r, atol, rtol) for v, r in zip(values, refs)]
    return {"max_E": max(r["E"] for r in rows), "pass": all(r["pass"] for r in rows),
            "max_abs": max(r["abs_error"] for r in rows)}


def experiment_101():
    angles = [i * math.pi / 12.0 for i in range(24)]
    abc = [1.0, -0.5, -0.25]
    out = probe("transforms", f"abc={','.join(map(str, abc))}",
                f"theta={','.join(map(str, angles))}")
    d_ref, q_ref = [], []
    ca, cb, cc = map(mp.mpf, abc)
    for theta in angles:
        t = mp.mpf(theta)
        d = mp.mpf(2) / 3 * (ca * mp.cos(t) + cb * mp.cos(t - 2 * mp.pi / 3) +
                            cc * mp.cos(t + 2 * mp.pi / 3))
        q = -mp.mpf(2) / 3 * (ca * mp.sin(t) + cb * mp.sin(t - 2 * mp.pi / 3) +
                              cc * mp.sin(t + 2 * mp.pi / 3))
        d_ref.append(float(d))
        q_ref.append(float(q))
    RAW["1-01"] = {"product": out, "reference_d": d_ref, "reference_q": q_ref}
    d = [row["d"] for row in out["rows"]]
    q = [row["q"] for row in out["rows"]]
    md = p1(d + q, d_ref + q_ref)
    RESULTS.append(record("CC21-1-01", "conforme" if md["pass"] else "no conforme",
                          metrics=md, tolerance={"profile": "P1", "atol": 1e-12,
                                                 "rtol": 1e-12},
                          comparator={"tool": "mpmath", "version": mp.__version__,
                                      "method": "Clarke-Park matrix at 40 dps"},
                          implementation={"entry": "abc_to_dq (header)"},
                          conditions=["24 angles", "abc=(1,-0.5,-0.25)"],
                          notes="Identidad algebraica en doble precision."))
    return md


def experiment_102():
    angles = [i * math.pi / 10.0 for i in range(20)]
    abc = [0.3, -0.7, 1.1]
    out = probe("transforms", f"abc={','.join(map(str, abc))}",
                f"theta={','.join(map(str, angles))}")
    errors = []
    RAW["1-02"] = {"product": out}
    for row, theta in zip(out["rows"], angles):
        t = mp.mpf(theta)
        a_ref = mp.mpf(row["d"]) * mp.cos(t) - mp.mpf(row["q"]) * mp.sin(t)
        b_ref = mp.mpf(row["d"]) * mp.cos(t - 2 * mp.pi / 3) - mp.mpf(row["q"]) * mp.sin(t - 2 * mp.pi / 3)
        c_ref = mp.mpf(row["d"]) * mp.cos(t + 2 * mp.pi / 3) - mp.mpf(row["q"]) * mp.sin(t + 2 * mp.pi / 3)
        errors += [(row["a"], float(a_ref)), (row["b"], float(b_ref)),
                   (row["c"], float(c_ref))]
    md = p1([e[0] for e in errors], [e[1] for e in errors])
    RESULTS.append(record("CC21-1-02", "conforme" if md["pass"] else "no conforme",
                          metrics=md, tolerance={"profile": "P1", "atol": 1e-12,
                                                 "rtol": 1e-12},
                          comparator={"tool": "mpmath", "version": mp.__version__,
                                      "method": "inverse Park at 40 dps"},
                          implementation={"entry": "dq_to_abc (header)"},
                          conditions=["20 angles", "abc=(0.3,-0.7,1.1)"],
                          notes="Ida y vuelta dq->abc."))
    return md


def experiment_103():
    angles = [i * math.pi / 8.0 for i in range(16)]
    va = [2.0, -1.0, -1.0]
    ia = [0.6, -0.9, 0.3]
    out_v = probe("transforms", f"abc={','.join(map(str, va))}",
                  f"theta={','.join(map(str, angles))}")
    out_i = probe("transforms", f"abc={','.join(map(str, ia))}",
                  f"theta={','.join(map(str, angles))}")
    p_ref = float(sum(v * i for v, i in zip(va, ia)))
    RAW["1-03"] = {"product_v": out_v, "product_i": out_i, "reference_power": p_ref}
    p_dq = [1.5 * (v["d"] * i["d"] + v["q"] * i["q"])
            for v, i in zip(out_v["rows"], out_i["rows"])]
    md = p1(p_dq, [p_ref] * len(p_dq))
    RESULTS.append(record("CC21-1-03", "conforme" if md["pass"] else "no conforme",
                          metrics=md, tolerance={"profile": "P1", "atol": 1e-12,
                                                 "rtol": 1e-12},
                          comparator={"tool": "mpmath", "version": mp.__version__,
                                      "method": "phase power identity"},
                          implementation={"entry": "abc_to_dq (header)"},
                          conditions=["16 angles", "balanced reference power"],
                          notes="Transformada de amplitud invariante."))
    return md


PMSM = {"model": "pmsm", "rs": 0.5, "ld": 0.002, "psi": 0.05, "pp": 2,
        "j": 0.001}


def pmsm_id_ref(t):
    # dq equations at standstill, theta=0, phase a voltage 5 V.
    vd = 2.0 / 3.0 * 5.0
    r, l = PMSM["rs"], PMSM["ld"]
    return vd / r * (1.0 - math.exp(-r / l * t))


def experiment_104():
    def run(h, steps):
        out = probe("sim", *[f"{k}={v}" for k, v in PMSM.items()],
                    "x0=0,0,0,0", "u=5,0,0,0", f"steps={steps}", f"h={h}",
                    f"stride={steps}")
        return out["t"][-1], out["y"][-1][0]
    errors = []
    levels = []
    for h, steps in [(1e-3, 50), (5e-4, 100), (2.5e-4, 200)]:
        t, value = run(h, steps)
        ref = pmsm_id_ref(t)
        RAW.setdefault("1-04", []).append({"t": t, "product": value, "reference": ref})
        errors.append(abs(value - ref))
        levels.append({"h": h, "value": value, "ref": ref, "abs_error": abs(value - ref)})

    # Independent DOP853 reference at the smallest step endpoint.
    def rhs(_t, y):
        return [(2.0 / 3.0 * 5.0 - PMSM["rs"] * y[0]) / PMSM["ld"]]
    RAW["1-04_scipy"] = {"ref_0_05": 0.0}
    sol = solve_ivp(rhs, (0.0, 0.05), [0.0], method="DOP853",
                    rtol=1e-12, atol=1e-14, dense_output=True)
    ref_scipy = float(sol.sol(0.05)[0])
    RAW["1-04_scipy"]["ref_0_05"] = ref_scipy
    t, value = run(2.5e-4, 200)
    md = margin(value, ref_scipy, 1e-9, 1e-7)
    order = math.log2(errors[0] / errors[1]) if errors[1] else float("inf")
    order2 = math.log2(errors[1] / errors[2]) if errors[2] else float("inf")
    passed = md["pass"] and abs(order - 4.0) <= 0.2 and abs(order2 - 4.0) <= 0.2
    RESULTS.append(record("CC21-1-04", "conforme" if passed else "no conforme",
                          metrics={**md, "levels": levels, "order_1": order,
                                   "order_2": order2},
                          tolerance={"profile": "P3", "atol": 1e-9, "rtol": 1e-7,
                                     "order": "4 +/- 0.2"},
                          comparator={"tool": "SciPy", "version": "1.18.1",
                                      "method": "solve_ivp DOP853 rtol 1e-12"},
                          implementation={"entry": "Rk4Integrator + PmsmMotorModel"},
                          conditions=["constante Vd", "0.05 s", "3 pasos"],
                          notes="Orden de convergencia y exactitud."))
    return md


DC = {"model": "dc", "variant": "pmdc", "ra": 1.2, "la": 0.004,
      "ke": 0.055, "kt": 0.055, "j": 0.0008}


def experiment_105():
    out = probe("sim", *[f"{k}={v}" for k, v in DC.items()],
                "x0=0,0,0,0", "u=12,0,0", "steps=500", "h=1e-4", "stride=500")
    t, ia, omega = out["t"][-1], out["y"][-1][0], out["y"][-1][2]

    def rhs(_t, y):
        ia, w = y
        return [(12.0 - DC["ra"] * ia - DC["ke"] * w) / DC["la"],
                (DC["kt"] * ia) / DC["j"]]
    sol = solve_ivp(rhs, (0.0, 0.05), [0.0, 0.0], method="DOP853",
                    rtol=1e-12, atol=1e-14, dense_output=True)
    RAW["1-05"] = {"product": out}
    ia_ref = float(sol.sol(t)[0])
    w_ref = float(sol.sol(t)[1])
    m_ia = margin(ia, ia_ref, 1e-9, 1e-7)
    m_w = margin(omega, w_ref, 1e-9, 1e-7)
    passed = m_ia["pass"] and m_w["pass"]
    RESULTS.append(record("CC21-1-05", "conforme" if passed else "no conforme",
                          metrics={"current": m_ia, "speed": m_w},
                          tolerance={"profile": "P3", "atol": 1e-9, "rtol": 1e-7},
                          comparator={"tool": "SciPy", "version": "1.18.1",
                                      "method": "solve_ivp DOP853"},
                          implementation={"entry": "Rk4Integrator + DcMotorModel"},
                          conditions=["PMDC", "12 V", "0.05 s", "h=1e-4"],
                          notes="Transitorio acoplado electrico-mecanico."))
    return passed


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


def experiment_106():
    n = 360
    angles = [2 * math.pi * i / n for i in range(n)]
    out = probe("waveform", f"theta={','.join(map(str, angles))}")

    def coef(k):
        f = lambda th: trapezoid(th) * mp.sin(k * th)
        return 2 / mp.pi * mp.quad(f, [0, mp.pi])

    harmonics = [(k, coef(k)) for k in range(1, 200, 2)]
    refs = []
    for theta in angles:
        t = mp.mpf(theta)
        value = mp.mpf(0)
        for k, c in harmonics:
            value += c * mp.sin(k * t)
        refs.append(float(value))
    single = [row["single"] for row in out["rows"]]
    RAW["1-06"] = {"product": out, "fourier": refs}
    m = p1(single, refs, 1e-3, 1e-3)
    nrm = nrms(single, refs)
    passed = nrm <= 0.03 and m["max_abs"] <= 1e-3 + 1e-2 * max(abs(r) for r in refs)
    # Zero-sequence removal of the three-phase set.
    zero_ok = True
    for row in out["rows"]:
        zero_ok &= abs(row["a"] + row["b"] + row["c"]) <= 1e-12
    RESULTS.append(record("CC21-1-06", "conforme" if passed and zero_ok else "no conforme",
                          metrics={"nrms": nrm, "max_abs": m["max_abs"],
                                   "zero_sequence_ok": zero_ok},
                          tolerance={"profile": "P4", "atol": 1e-3, "rtol": 1e-2,
                                     "nrms": 0.03},
                          comparator={"tool": "mpmath", "version": mp.__version__,
                                      "method": "199-term Fourier reconstruction"},
                          implementation={"entry": "trapezoid_wave / bldc_waveforms"},
                          conditions=["360 angles", "odd harmonics 1..199"],
                          notes="Forma trapezoidal y supresion de secuencia cero."))
    return passed


def main():
    md1 = experiment_101()
    md2 = experiment_102()
    md3 = experiment_103()
    experiment_104()
    experiment_105()
    experiment_106()
    rows = [[r["experiment"], r["status"],
             f'{r["metrics"].get("max_E", r["metrics"].get("max_abs", "")):.3e}'
             if isinstance(r["metrics"].get("max_E", r["metrics"].get("max_abs")), float)
             else r["metrics"].get("max_E", "")] for r in RESULTS]
    report = "# CC-IVV-21.1 — Transformaciones, integración y convergencia\n\n"
    report += ("Contraste directo de las funciones de transformación y del "
               "integrador RK4 del producto frente a mpmath y SciPy.\n\n")
    report += md_table(rows, ["Experimento", "Estado", "Métrica"]) + "\n\n"
    report += ("Los detalles numéricos, tolerancias y condiciones están en "
               "`resultados.json`. No se modificó código funcional.\n")
    import json
    (BASE / "CC-IVV-21.1" / "crudo").mkdir(parents=True, exist_ok=True)
    (BASE / "CC-IVV-21.1" / "crudo" / "raw.json").write_text(
        json.dumps(RAW, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    write_wave("1", RESULTS, report)


if __name__ == "__main__":
    main()
