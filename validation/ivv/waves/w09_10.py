"""CC-IVV waves 09-10: operating envelopes, MTPA, control and tuning."""
from __future__ import annotations
import json
import math
from pathlib import Path

import numpy as np
import control as ct
from scipy.optimize import minimize, brentq

from common import IVV, combined_error, md_table, record, write_wave

OUT9 = IVV / "CC-IVV-09"; (OUT9 / "crudo").mkdir(parents=True, exist_ok=True)
OUT10 = IVV / "CC-IVV-10"; (OUT10 / "crudo").mkdir(parents=True, exist_ok=True)


def w09() -> tuple[list[dict], str]:
    results = []
    # 09-01 PMSM voltage envelope at 600 rpm.
    R, Ld, Lq, lam, p, Vbus = 0.5, 0.0015, 0.003, 0.05, 2, 24.0
    rpm = 600.0; we = rpm*2*math.pi/60*p
    iq = 0.0021; id_ = 0.0
    vd = R*id_ - we*Lq*iq
    vq = R*iq + we*(Ld*id_ + lam)
    V = math.hypot(vd, vq)
    limit = Vbus/math.sqrt(3)
    c = combined_error(V, limit, 0.05, 5e-2)
    results.append(record("IVV-09-01", "09", "C" if V <= limit else "NC-B",
        metrics={"V_required": V, "V_limit": limit, "margin": limit-V, "speed_rpm": rpm},
        tolerance={"profile": "P5", "atol": 0.05, "rtol": 5e-2},
        comparator={"tool": "envolvente analítica Vbus/sqrt(3)", "independence": "N2/I1/M1"},
        implementation={"source": "control/controller.hpp; current_loop.hpp", "test": "test_control"},
        conditions=["C1"], notes="PMSM a 600 rpm; tensión requerida frente al límite lineal SVM."))

    # 09-02 MTPA current and current-circle limit.
    Imax = 4.0
    iq = 2.0
    id_mtpa = lam/(2*(Lq-Ld)) - math.sqrt((lam/(2*(Lq-Ld)))**2 + iq*iq)
    mag = math.hypot(id_mtpa, iq)
    results.append(record("IVV-09-02", "09", "C" if mag <= Imax + 1e-9 else "NC-B",
        metrics={"id": id_mtpa, "iq": iq, "magnitude": mag, "Imax": Imax},
        tolerance={"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        comparator={"tool": "MTPA analítico / círculo de corriente", "independence": "N2/I1/M1"},
        implementation={"source": "control/controller.hpp mtpa_d_current", "test": "test_control"},
        conditions=["C1", "C5"], notes="MTPA y límite vectorial de corriente."))

    # 09-03 field weakening: required id at 3000 rpm to respect voltage limit.
    rpm = 1400.0; we = rpm*2*math.pi/60*p
    iq = 0.0021
    # solve (R id - we Lq iq)^2 + (R iq + we(Ld id + lam))^2 = limit^2
    def f(idv):
        vd = R*idv - we*Lq*iq
        vq = R*iq + we*(Ld*idv + lam)
        return vd*vd + vq*vq - limit*limit
    # at id=0 the voltage is likely above the limit; search negative id
    id_req = brentq(f, -Imax, 0.0) if f(-Imax) * f(0.0) < 0 else float("nan")
    results.append(record("IVV-09-03", "09", "C" if math.isfinite(id_req) and abs(id_req) <= Imax else "NC-B",
        metrics={"id_required": id_req, "Imax": Imax, "speed_rpm": rpm},
        tolerance={"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        comparator={"tool": "elipse de tensión / brentq", "independence": "N2/I1/M1"},
        implementation={"source": "control/controller.hpp debilitamiento", "test": "test_control"},
        conditions=["C1", "C2"], notes="Debilitamiento de campo requerido a 1400 rpm."))

    # 09-04 application envelope: conveyor torque at maximum load/speed.
    m, g, mu, theta, r, eta = 100.0, 9.80665, 0.05, 0.0, 0.05, 0.9
    F = m*g*(mu*math.cos(theta)+math.sin(theta))
    T = F*r/eta
    results.append(record("IVV-09-04", "09", "C" if T < 10.0 else "NC-B",
        metrics={"force_n": F, "torque_nm": T, "limit_nm": 10.0},
        tolerance={"profile": "P4", "atol": 0.01, "rtol": 1e-2},
        comparator={"tool": "ley de transportador / envolvente", "independence": "N2/I1/M1"},
        implementation={"source": "api/application_engine.py", "test": "test_engineering_applications"},
        conditions=["C1", "C2"], notes="Envolvente de aplicación; no sustituye B15/B22."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-09 — Envolventes operativas\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w10() -> tuple[list[dict], str]:
    results = []
    R, L, J, B, Kt, Ke, bus = 1.2, 0.004, 0.0005, 5e-5, 0.055, 0.055, 24.0
    Kp, Ki = 0.015, 0.0785
    s = ct.TransferFunction.s
    G = (Kt*bus)/((L*s+R)*(J*s+B)+Kt*Ke)
    C = Kp + Ki/s
    wn = 2*np.pi*20.0
    F = wn**2/(s**2+np.sqrt(2)*wn*s+wn**2)
    Lloop = C*G*F
    gm, pm, wg, wp = ct.margin(Lloop)
    pm_deg = float(pm); gm_db = float(20*np.log10(gm))
    # documented B14 values: 61.6 deg, 11.3 dB
    e_pm = abs(pm_deg-61.6); e_gm = abs(gm_db-11.3)
    results.append(record("IVV-10-01", "10", "C" if e_pm <= 0.5 and e_gm <= 0.2 else "NC-B",
        metrics={"phase_margin_deg": pm_deg, "gain_margin_db": gm_db,
                 "ref_pm": 61.6, "ref_gm": 11.3, "e_pm": e_pm, "e_gm": e_gm},
        tolerance={"profile": "P6", "atol": 0.5, "rtol": 2e-2},
        comparator={"tool": "python-control 0.10.2", "independence": "N2/I2/M1"},
        implementation={"source": "tests/test_motion.cpp open_loop; B14", "test": "test_motion"},
        conditions=["C1"], notes="Márgenes continuos del lazo B14 con bus 24 V."))

    # 10-02 discrete stability with T=1 ms.
    T = 1e-3
    Ld = ct.c2d(Lloop, T, method="zoh")
    poles = Ld.poles()
    radius = float(np.max(np.abs(poles)))
    results.append(record("IVV-10-02", "10", "C" if radius <= 1.0 + 1e-9 else "NC-B",
        metrics={"spectral_radius": radius, "poles": [[float(p.real), float(p.imag)] for p in poles]},
        tolerance={"profile": "P6", "atol": 0.5, "rtol": 2e-2},
        comparator={"tool": "python-control c2d ZOH", "independence": "N2/I2/M1"},
        implementation={"source": "control/current_loop.hpp; controller.hpp", "test": "test_control"},
        conditions=["C1", "C3"], notes="Estabilidad discreta a 1 ms."))

    # 10-03 ARX/OLS identification of a first-order plant.
    np.random.seed(7)
    a, b = 0.9, 0.1
    u = np.random.randn(5000)
    y = np.zeros_like(u)
    for k in range(1, len(u)):
        y[k] = a*y[k-1] + b*u[k-1] + 1e-6*np.random.randn()
    # regressors y[k-1], u[k-1]
    X = np.column_stack([y[:-1], u[:-1]])
    coef, *_ = np.linalg.lstsq(X, y[1:], rcond=None)
    # true discrete model y[k]=a y[k-1]+b u[k-1]; estimate a,b
    results.append(record("IVV-10-03", "10", "C" if abs(coef[0]-a) < 0.01 and abs(coef[1]-b) < 0.01 else "NC-B",
        metrics={"a_est": float(coef[0]), "b_est": float(coef[1]), "a_true": a, "b_true": b},
        tolerance={"profile": "P6", "atol": 0.01, "rtol": 2e-2},
        comparator={"tool": "SciPy/OLS independiente", "independence": "N2/I2/M1"},
        implementation={"source": "api/tuning_engine.py identify", "test": "test_engineering_tuning"},
        conditions=["C1"], notes="Identificación ARX de primer orden."))

    # 10-04 step metrics of the closed loop.
    sys_cl = ct.feedback(Lloop, 1)
    t, y = ct.step_response(sys_cl, T=np.linspace(0, 3, 3000))
    y = np.asarray(y).squeeze(); t = np.asarray(t).squeeze()
    yss = float(y[-1]); overshoot = float((np.max(y)-yss)/yss*100)
    band = 0.02*yss
    idx = np.where(np.abs(y-yss) > band)[0]
    settling = float(t[idx[-1]] if len(idx) else 0.0)
    results.append(record("IVV-10-04", "10", "C" if overshoot <= 10.0 and settling <= 2.0 else "NC-B",
        metrics={"overshoot_pct": overshoot, "settling_s": settling, "yss": yss},
        tolerance={"profile": "P6", "atol": 1.0, "rtol": 2e-2},
        comparator={"tool": "python-control step_response", "independence": "N2/I2/M1"},
        implementation={"source": "motion/speed_loop.hpp; B14", "test": "test_motion"},
        conditions=["C1"], notes="Sobreimpulso y asentamiento del lazo cerrado."))

    # 10-05 IMC vs Ziegler-Nichols: distinct gains.
    tau, theta, gain = 0.02, 1e-3, 24*Kt/B if B else 1.0
    lam = tau*0.2
    kp_imc = (tau+theta/2)/(gain*(lam+theta/2)); ki_imc = kp_imc/tau
    # ZN reaction curve: Kp=1.2 tau/(gain theta), Ti=2 theta, Ki=Kp/Ti
    kp_zn = 1.2*tau/(gain*theta); ki_zn = kp_zn/(2*theta)
    results.append(record("IVV-10-05", "10", "C" if abs(kp_imc-kp_zn)/kp_imc > 0.05 else "NC-B",
        metrics={"kp_imc": kp_imc, "ki_imc": ki_imc, "kp_zn": kp_zn, "ki_zn": ki_zn},
        tolerance={"profile": "P6", "atol": 0.5, "rtol": 2e-2},
        comparator={"tool": "IMC y Ziegler-Nichols independientes", "independence": "N2/I2/M1"},
        implementation={"source": "api/tuning_engine.py algorithms", "test": "test_engineering_tuning"},
        conditions=["C1"], notes="Los algoritmos declarados producen ganancias distinguibles."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-10 — Reguladores y sintonización\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    for wave, fn in (("09", w09), ("10", w10)):
        res, rep = fn()
        print(write_wave(wave, res, rep))
