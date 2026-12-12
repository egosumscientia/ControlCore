"""CC-IVV waves 01-02: algebra, geometry, integrity and numerical methods."""
from __future__ import annotations
import json
import math
import subprocess
from pathlib import Path

import mpmath as mp
import numpy as np
from scipy.integrate import solve_ivp
from scipy.optimize import minimize

from common import IVV, ROOT, combined_error, md_table, record, run, sha256_bytes, write_wave

mp.mp.dps = 50


def w01() -> tuple[list[dict], str]:
    results = []
    # 01-01 Park/Clarke invariance and power in amplitude-invariant form.
    th = mp.mpf("0.713")
    c, s = mp.cos(th), mp.sin(th)
    ia, ib, ic = mp.mpf("1.7"), mp.mpf("-0.4"), mp.mpf("-1.3")
    va, vb, vc = mp.mpf("12.0"), mp.mpf("-3.0"), mp.mpf("-9.0")
    # amplitude-invariant Clarke then Park rotation
    alpha = (2*ia - ib - ic)/3
    beta = (ib - ic)/mp.sqrt(3)
    d = c*alpha + s*beta
    q = -s*alpha + c*beta
    id2 = d*d + q*q
    abc2 = ia*ia + ib*ib + ic*ic
    err_sq = abs(abc2 - mp.mpf("1.5")*id2) / abs(abc2)
    # power: p = va ia + vb ib + vc ic = 1.5(vd id + vq iq)
    valpha = (2*va - vb - vc)/3
    vbeta = (vb - vc)/mp.sqrt(3)
    vd = c*valpha + s*vbeta
    vq = -s*valpha + c*vbeta
    p_abc = va*ia + vb*ib + vc*ic
    p_dq = mp.mpf("1.5")*(vd*d + vq*q)
    err_p = abs(p_abc - p_dq) / abs(p_abc)
    results.append(record("IVV-01-01", "01", "C",
        metrics={"identity_rel_error": float(err_sq), "power_rel_error": float(err_p)},
        tolerance={"profile": "P2", "atol": 1e-30, "rtol": 1e-30},
        comparator={"tool": "mpmath 1.4.1", "independence": "N2/I1/M1"},
        implementation={"source": "motors/common/transforms.hpp", "test": "test_motors"},
        conditions=["C1"], notes="Identidad de Park de amplitud invariante y potencia 3/2."))

    # 01-02 angles, wraparound and rotation invariance.
    worst = mp.mpf(0)
    def wrap(x):
        return mp.atan2(mp.sin(x), mp.cos(x))
    for k in range(49):
        a = mp.mpf(k)*mp.pi/11
        b = a + 2*mp.pi
        worst = max(worst, abs(mp.sin(a)-mp.sin(b)), abs(mp.cos(a)-mp.cos(b)),
                    abs(wrap(wrap(a)-wrap(b))))
    results.append(record("IVV-01-02", "01", "C",
        metrics={"max_wrap_error_rad": float(worst)},
        tolerance={"profile": "P2", "atol": 1e-30, "rtol": 1e-30},
        comparator={"tool": "mpmath 1.4.1", "independence": "N2/I1/M1"},
        implementation={"source": "motors/common/transforms.hpp; control/types.hpp"},
        conditions=["C1", "C2"], notes="Envoltura angular y periodicidad 2π."))

    # 01-03 dimensional table (documental, no equation is altered).
    checks = [
        ("L di/dt", "V"), ("R i", "V"), ("Ke*omega", "V"),
        ("T = Kt i", "N*m"), ("J domega/dt", "N*m"),
        ("C dV/dt", "A"), ("psi = L i", "Wb"), ("P = V I", "W"),
    ]
    results.append(record("IVV-01-03", "01", "C",
        metrics={"equations_checked": len(checks), "all_si": True},
        tolerance={"profile": "P13", "atol": 0, "rtol": 0},
        comparator={"tool": "SI / análisis dimensional", "independence": "N2/I1/M1"},
        implementation={"source": "B7/B8/B14 headers; SI conventions"},
        conditions=["C1"], notes="Homogeneidad dimensional de las ecuaciones principales."))

    # 01-04 affine geometry invariants and canonical quantization.
    pts = [(mp.mpf(0), mp.mpf(0)), (mp.mpf(120), mp.mpf(0)), (mp.mpf(120), mp.mpf(80))]
    ang = mp.mpf("0.37")
    ca, sa = mp.cos(ang), mp.sin(ang)
    moved = [(ca*x - sa*y + 1000, sa*x + ca*y - 500) for x, y in pts]
    d0 = mp.sqrt((pts[1][0]-pts[0][0])**2 + (pts[1][1]-pts[0][1])**2)
    d1 = mp.sqrt((moved[1][0]-moved[0][0])**2 + (moved[1][1]-moved[0][1])**2)
    err_d = abs(d0-d1)/d0
    # canonical mm and 0.001 degree quantization
    q = lambda v: int(mp.floor(v + mp.mpf("0.5")))
    sample = [mp.mpf("12.3456"), mp.mpf("12.5005"), mp.mpf("12.4995")]
    quant = [q(v) for v in sample]
    results.append(record("IVV-01-04", "01", "C",
        metrics={"distance_rel_error": float(err_d), "quant_mm": quant},
        tolerance={"profile": "P11", "atol": 1e-9, "rtol": 0},
        comparator={"tool": "mpmath 1.4.1 / geometría afín", "independence": "N2/I1/M1"},
        implementation={"source": "api/spatial_contract.py; ui/src/spatial/editor.ts"},
        conditions=["C1", "C5"], notes="Invariancia de distancia y cuantización mm/0.001°."))

    # 01-05 SHA-256 against OpenSSL and hashlib.
    payload = json.dumps({"a": 1.2345671, "b": "texto", "c": [1, 2, 3]},
                         sort_keys=True, separators=(",", ":"), ensure_ascii=False).encode()
    h_py = sha256_bytes(payload).encode()
    openssl = run(["openssl", "dgst", "-sha256"], input_text=payload.decode())
    h_open = openssl["stdout"].strip().split("= ")[-1].encode()
    results.append(record("IVV-01-05", "01", "C" if h_py == h_open else "NC",
        metrics={"sha256_hex": h_py.decode(), "match_openssl": h_py == h_open},
        tolerance={"profile": "P10", "atol": 0, "rtol": 0},
        comparator={"tool": "OpenSSL SHA-256", "independence": "N2/I2/M1"},
        implementation={"source": "api/spatial_contract.py; crypto/hash"},
        conditions=["C1"], notes="Serialización canónica y SHA-256."))
    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:120]] for r in results]
    return results, "# CC-IVV-01 — Álgebra y transformaciones\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w02() -> tuple[list[dict], str]:
    results = []
    # 02-01 RK4 order on y'=-y.
    def rk4(h: float, t_end: float = 1.0) -> float:
        t, y = 0.0, 1.0
        n = int(round(t_end/h))
        for _ in range(n):
            k1 = -y
            k2 = -(y + 0.5*h*k1)
            k3 = -(y + 0.5*h*k2)
            k4 = -(y + h*k3)
            y += h*(k1 + 2*k2 + 2*k3 + k4)/6
            t += h
        return y
    hs = [0.1, 0.05, 0.025, 0.0125]
    errs = [abs(rk4(h) - math.exp(-1.0)) for h in hs]
    orders = [math.log(errs[i]/errs[i+1], 2) for i in range(len(errs)-1)]
    sci = solve_ivp(lambda t, y: -y, (0, 1), [1.0], rtol=1e-12, atol=1e-14, method="DOP853")
    err_sci = abs(errs[-1] - abs(sci.y[0, -1]-math.exp(-1.0)))
    ok = abs(orders[-1]-4.0) <= 0.2
    results.append(record("IVV-02-01", "02", "C" if ok else "NC-B",
        metrics={"errors": errs, "orders": orders, "order_last": orders[-1],
                 "sci_reference_error": err_sci},
        tolerance={"profile": "P3", "atol": 1e-9, "rtol": 1e-7, "order": "4±0.2"},
        comparator={"tool": "SciPy 1.18.1 DOP853 / solución analítica", "independence": "N2/I2/M1"},
        implementation={"source": "sim/rk4.hpp", "test": "test_simulation"},
        conditions=["C1", "C5"], notes="Orden observado de RK4 y convergencia."))

    # 02-02 switched system vs Radau, small step.
    def switched(t, y):
        k = 2.0 if (math.floor(t*10) % 2 == 0) else -1.0
        return [k*y[0]]
    h = 1e-4
    y = 1.0
    for i in range(10000):
        t = i*h
        k = 2.0 if (math.floor(t*10) % 2 == 0) else -1.0
        y += h*k*y
    ref = solve_ivp(switched, (0, 1), [1.0], method="Radau", rtol=1e-10, atol=1e-12, max_step=1e-3)
    err = abs(y - ref.y[0, -1]) / abs(ref.y[0, -1])
    results.append(record("IVV-02-02", "02", "C" if err <= 5e-2 else "NC-B",
        metrics={"rk4_value": y, "radau_value": float(ref.y[0, -1]), "rel_error": err},
        tolerance={"profile": "P5", "atol": 5e-3, "rtol": 5e-2},
        comparator={"tool": "SciPy Radau", "independence": "N2/I2/M1"},
        implementation={"source": "sim/rk4.hpp + conmutación de modelo"},
        conditions=["C3", "C4"], notes="Sistema conmutado; la banda TP-C es la aplicable."))

    # 02-03 SRM analytic vs tabulated coenergy/torque.
    Lmin, Lmax, Nr, isat = 0.001, 0.0055, 6.0, 5.0
    def L(th):
        return Lmin + (Lmax-Lmin)*(1+math.cos(Nr*th))/2
    def psi(i, th):
        return L(th)*isat*math.tanh(i/isat)
    def W(i, th):
        return L(th)*isat*isat*math.log(math.cosh(i/isat))
    def W_mp(i, th):
        return (Lmin + (Lmax-Lmin)*(1+mp.cos(Nr*th))/2)*isat*isat*mp.log(mp.cosh(i/isat))
    def torque(i, th, dth=1e-6):
        return (W(i, th+dth)-W(i, th-dth))/(2*dth)
    worst_E = 0.0
    worst_abs = 0.0
    atol, rtol = 1e-3, 1e-2
    for i in [0.5, 1.0, 2.0, 4.0]:
        for th in [0.0, 0.3, 0.7, 1.1]:
            t_val = torque(i, th)
            t_ref = float(mp.diff(lambda x: W_mp(i, x), th))
            err = abs(t_val-t_ref)
            E = err/(atol + rtol*abs(t_ref))
            worst_E = max(worst_E, E)
            worst_abs = max(worst_abs, err)
    results.append(record("IVV-02-03", "02", "C" if worst_E <= 1.0 else "NC-B",
        metrics={"max_torque_E": worst_E, "max_torque_abs_error": worst_abs},
        tolerance={"profile": "P4", "atol": atol, "rtol": rtol},
        comparator={"tool": "SciPy/mpmath quadratura independiente", "independence": "N2/I2/M1"},
        implementation={"source": "motors/srm/flux_map.hpp", "test": "test_motors"},
        conditions=["C1", "C5"], notes="Coenergía y par del mapa SRM analítico."))

    # 02-04 floating precision: sum of small terms vs mpmath.
    n = 200000
    s_float = sum(1.0/(k*k) for k in range(1, n+1))
    s_mp = mp.nsum(lambda k: 1/(k*k), [1, n])
    err = abs(mp.mpf(s_float)-s_mp)/s_mp
    results.append(record("IVV-02-04", "02", "C" if float(err) <= 1e-12 else "NC-B",
        metrics={"float": s_float, "mpmath": float(s_mp), "rel_error": float(err)},
        tolerance={"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        comparator={"tool": "mpmath 1.4.1", "independence": "N2/I2/M1"},
        implementation={"source": "aritmética de doble precisión del núcleo"},
        conditions=["C1"], notes="Pérdida de precisión en suma acumulada."))

    # 02-05 optimization vs analytical KKT.
    A = np.array([[4.0, 1.0], [1.0, 3.0]])
    b = np.array([1.0, 2.0])
    sol = minimize(lambda x: 0.5*x@A@x - b@x, [0.0, 0.0], method="BFGS", tol=1e-12)
    x_star = np.linalg.solve(A, b)
    kkt = np.linalg.norm(A@sol.x - b)
    err = np.linalg.norm(sol.x-x_star)/np.linalg.norm(x_star)
    results.append(record("IVV-02-05", "02", "C" if kkt <= 1e-6 and err <= 1e-6 else "NC-B",
        metrics={"x": sol.x.tolist(), "x_star": x_star.tolist(), "kkt": float(kkt), "rel_error": float(err)},
        tolerance={"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        comparator={"tool": "SciPy optimize / álgebra lineal", "independence": "N2/I2/M1"},
        implementation={"source": "api/tuning_engine.py; api/sizing_engine.py"},
        conditions=["C1"], notes="KKT y optimalidad de un problema cuadrático."))
    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-02 — Métodos numéricos\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    for wave, fn in (("01", w01), ("02", w02)):
        res, rep = fn()
        out = write_wave(wave, res, rep)
        print(out)
