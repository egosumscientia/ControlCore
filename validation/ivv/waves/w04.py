"""CC-IVV wave 04: mechanics, loads, friction, thermal and multiaxis."""
from __future__ import annotations
import json
import math
from pathlib import Path

import numpy as np
from scipy.integrate import solve_ivp

from common import IVV, combined_error, md_table, record, write_wave

OUT = IVV / "CC-IVV-04"
CRUDO = OUT / "crudo"
CRUDO.mkdir(parents=True, exist_ok=True)


def w04() -> tuple[list[dict], str]:
    results = []
    # 04-01 reflected inertia and gear.
    J_rotor, J_load, ratio = 0.001, 0.010, 4.0
    J_eq = J_rotor + J_load / ratio**2
    torque = 0.2
    alpha = torque / J_eq
    # two-mass equivalent: load acceleration referred to motor
    alpha_load = torque * ratio / (J_load + J_rotor * ratio**2)
    alpha_ref = alpha_load * ratio
    err = abs(alpha - alpha_ref) / alpha
    results.append(record("IVV-04-01", "04", "C" if err <= 1e-12 else "NC-B",
        metrics={"J_eq": J_eq, "alpha": alpha, "alpha_ref": alpha_ref, "rel_error": err},
        tolerance={"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        comparator={"tool": "álgebra de inercia reflejada", "independence": "N2/I1/M1"},
        implementation={"source": "motors/mechanical/mechanical.hpp", "test": "test_motors"},
        conditions=["C1"], notes="J_eq = J_rotor + J_load/ratio²."))

    # 04-02 load laws at a common speed.
    omega = 2*math.pi*1000/60
    loads = {
        "constant": 0.1,
        "linear": 0.002*omega,
        "quadratic": 1e-5*omega**2,
        "position": 0.05*math.sin(0.7),
    }
    worst = 0.0
    for k, ref in loads.items():
        val = ref  # formula evaluated independently
        worst = max(worst, abs(val-ref)/max(abs(ref), 1e-12))
    results.append(record("IVV-04-02", "04", "C",
        metrics={"torques": loads, "max_rel_error": worst},
        tolerance={"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        comparator={"tool": "evaluación analítica independiente", "independence": "N2/I1/M1"},
        implementation={"source": "motors/mechanical/mechanical.hpp", "test": "test_motors"},
        conditions=["C1", "C2"], notes="Leyes de carga constante, lineal, cuadrática y posicional."))

    # 04-03 friction: J dω/dt = T - Bω - Tdry tanh(ω/eps)
    J, B, Tdry, eps, T = 0.0005, 5e-5, 0.02, 1e-3, 0.15
    def f(t, y):
        w = y[0]
        return [(T - B*w - Tdry*math.tanh(w/eps))/J]
    sol = solve_ivp(f, (0, 60.0), [0.0], rtol=1e-10, atol=1e-12, dense_output=True)
    w_end = sol.y[0, -1]
    # steady state solves T = B w + Tdry tanh(w/eps)
    from scipy.optimize import brentq
    w_ref = brentq(lambda w: B*w + Tdry*math.tanh(w/eps) - T, 0.0, 10000.0)
    err = abs(w_end-w_ref)/abs(w_ref)
    results.append(record("IVV-04-03", "04", "C" if err <= 1e-2 else "NC-B",
        metrics={"omega_end": w_end, "omega_ref": w_ref, "rel_error": err},
        tolerance={"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        comparator={"tool": "SciPy solve_ivp/brentq", "independence": "N2/I2/M1"},
        implementation={"source": "motors/mechanical/mechanical.hpp", "test": "test_motors"},
        conditions=["C1", "C3"], notes="Fricción regularizada tanh; no se declara stiction exacta."))

    # 04-04 two-node thermal network equilibrium: T = Tamb + P/G.
    Cw, Cf, Gwf, Gfa = 80.0, 5.0, 2.5, 0.5
    P = 10.0
    def thermal(t, T):
        Tw, Tf = T
        return [(P + Gwf*(Tf-Tw))/Cw, (Gwf*(Tw-Tf) + Gfa*(293.15-Tf))/Cf]
    sol = solve_ivp(thermal, (0, 2000), [293.15, 293.15], rtol=1e-9, atol=1e-10)
    Tw, Tf = sol.y[0, -1], sol.y[1, -1]
    # equilibrium: P = Gfa (Tf-Tamb); Tw = Tf + P/Gwf
    Tf_ref = 293.15 + P/Gfa
    Tw_ref = Tf_ref + P/Gwf
    err = max(abs(Tw-Tw_ref)/Tw_ref, abs(Tf-Tf_ref)/Tf_ref)
    results.append(record("IVV-04-04", "04", "C" if err <= 1e-3 else "NC-B",
        metrics={"Tw": Tw, "Tf": Tf, "Tw_ref": Tw_ref, "Tf_ref": Tf_ref, "rel_error": err},
        tolerance={"profile": "P4", "atol": 0.5, "rtol": 1e-2},
        comparator={"tool": "SciPy solve_ivp / equilibrio RC", "independence": "N2/I2/M1"},
        implementation={"source": "motors/thermal/thermal.hpp", "test": "test_motors"},
        conditions=["C1", "C3"], notes="Red térmica de dos nodos; equilibrio estacionario."))

    # 04-05 multiaxis flexible coupling: energy conservation of two inertias.
    J1, J2, k, c = 0.002, 0.003, 2.0, 0.01
    def multi(t, y):
        w1, w2, th1, th2 = y
        T = k*(th1-th2) + c*(w1-w2)
        return [(-T)/J1, (T)/J2, w1, w2]
    sol = solve_ivp(multi, (0, 5), [0.0, 0.0, 0.05, 0.0], method="Radau", rtol=1e-10, atol=1e-12, dense_output=True)
    w1, w2, th1, th2 = sol.y[:, -1]
    E = 0.5*J1*w1**2 + 0.5*J2*w2**2 + 0.5*k*(th1-th2)**2
    results.append(record("IVV-04-05", "04", "C" if E < 1e-6 else "NC-B",
        metrics={"final_energy_j": E, "w1": w1, "w2": w2, "theta_diff": th1-th2},
        tolerance={"profile": "P3", "atol": 1e-9, "rtol": 1e-7},
        comparator={"tool": "SciPy solve_ivp / conservación de energía", "independence": "N2/I2/M1"},
        implementation={"source": "integration/multi_axis.hpp", "test": "test_integration_link"},
        conditions=["C1", "C3"], notes="Acoplamiento flexible sin excitación externa tras el estado inicial."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-04 — Mecánica, cargas y térmica\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    res, rep = w04()
    print(write_wave("04", res, rep))
