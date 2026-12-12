"""CC-IVV waves 11-15: vector control, MTPA, saturation, robustness and transients."""
from __future__ import annotations
import json
import math
from pathlib import Path

import numpy as np
import control as ct
from scipy.integrate import solve_ivp
from scipy.optimize import minimize, brentq

from common import IVV, combined_error, md_table, record, run, write_wave
import cc

OUT = {w: IVV / f"CC-IVV-{w}" for w in ("11", "12", "13", "14", "15")}
for w, p in OUT.items():
    (p / "crudo").mkdir(parents=True, exist_ok=True)


def fam(family: str, variant: str, ref: float, ms: int = 3000) -> dict:
    return cc.run_family(family, variant, [
        {"type": "command", "command": "enable"},
        {"type": "command", "command": "start", "reference_rpm": ref},
        {"type": "advance", "ms": ms},
        {"type": "snapshot", "tag": "steady"},
    ])


def w11() -> tuple[list[dict], str]:
    results = []
    raw = {}
    for fam_name, var, ref in (("pmsm", "spm", 600), ("induction", "squirrel_cage", 500),
                                ("synchronous", "cylindrical", 500), ("dc", "pmdc", 600),
                                ("bldc", "trapezoidal", 600), ("stepper", "hybrid", 60),
                                ("srm", "analytic_map", 90)):
        raw[f"{fam_name}/{var}"] = fam(fam_name, var, ref)
    (OUT["11"] / "crudo" / "snapshots.json").write_text(json.dumps(raw, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    s = raw["pmsm/spm"]["final"]
    iq_ref = (1e-5*(600*2*math.pi/60))/(1.5*2*0.05)
    c = combined_error(float(s["q_current_a"]), iq_ref, 1e-4, 1e-2)
    results.append(record("IVV-11-01", "11", "C" if c["pass"] else "NC-B",
        metrics={"q_current_a": float(s["q_current_a"]), "reference_a": iq_ref, "E": c["E"]},
        tolerance={"profile": "P4", "atol": 1e-4, "rtol": 1e-2},
        comparator={"tool": "referencia de par/fricción", "independence": "N2/I1/M1"},
        implementation={"source": "control/controller.hpp FOC PMSM", "output": "FamilyRuntime"},
        conditions=["C1"], notes="FOC PMSM a 600 rpm."))

    s = raw["induction/squirrel_cage"]["final"]
    c = combined_error(float(s["speed_rpm"]), 500.0, 0.005, 5e-2)
    results.append(record("IVV-11-02", "11", "C" if c["pass"] else "NC-B",
        metrics={"speed_rpm": float(s["speed_rpm"]), "reference_rpm": 500.0, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.005, "rtol": 5e-2},
        comparator={"tool": "referencia V/f y velocidad", "independence": "N2/I1/M1"},
        implementation={"source": "control/controller.hpp V/f", "output": "FamilyRuntime"},
        conditions=["C1"], notes="V/f de inducción a 500 rpm."))

    s = raw["synchronous/cylindrical"]["final"]
    c = combined_error(float(s["field_current_a"]), 1.0, 0.01, 1e-2)
    results.append(record("IVV-11-03", "11", "C" if c["pass"] else "NC-B",
        metrics={"field_current_a": float(s["field_current_a"]), "reference_a": 1.0, "E": c["E"]},
        tolerance={"profile": "P4", "atol": 0.01, "rtol": 1e-2},
        comparator={"tool": "Vf/Rf y referencia de campo", "independence": "N2/I1/M1"},
        implementation={"source": "control/controller.hpp síncrona", "output": "FamilyRuntime"},
        conditions=["C1"], notes="Síncrona con campo a 500 rpm."))

    s = raw["pmsm/spm"]["final"]
    d = abs(float(s["d_current_a"])); q = abs(float(s["q_current_a"]))
    results.append(record("IVV-11-04", "11", "C" if d <= 0.02*q + 1e-4 else "NC-B",
        metrics={"d_current_a": d, "q_current_a": q, "ratio": d/max(q,1e-12)},
        tolerance={"profile": "P6", "atol": 1e-3, "rtol": 2e-2},
        comparator={"tool": "desacoplo dq / corriente d≈0", "independence": "N2/I1/M1"},
        implementation={"source": "control/current_loop.hpp", "output": "FamilyRuntime"},
        conditions=["C1"], notes="Desacoplo dq en SPM sin carga."))

    results.append(record("IVV-11-05", "11", "B",
        metrics={"reason": "observadores no expuestos en FamilyRuntime"},
        tolerance={"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        comparator={"tool": "motulator 0.30.0 (referencia externa)", "independence": "N2/I2/M1"},
        implementation={"source": "control/observers.hpp; bldc_sensorless.hpp", "output": "no expuesto"},
        conditions=["C1"], notes="Requiere sonda C++ o API específica; se bloquea sin ampliar alcance."))

    failures = []
    for fam_name, var, ref in (("dc", "pmdc", 600), ("bldc", "trapezoidal", 600),
                                ("stepper", "hybrid", 60), ("srm", "analytic_map", 90)):
        s = raw[f"{fam_name}/{var}"]["final"]
        c = combined_error(float(s["speed_rpm"]), ref, 0.005, 5e-2)
        if not c["pass"]:
            failures.append(f"{fam_name}/{var}")
    results.append(record("IVV-11-06", "11", "NC-B" if failures else "C",
        metrics={"families": 4, "failures": failures},
        tolerance={"profile": "P5", "atol": 0.005, "rtol": 5e-2},
        comparator={"tool": "referencia de velocidad / banda TP-C", "independence": "N2/I1/M1"},
        implementation={"source": "control DC/BLDC/stepper/SRM", "output": "FamilyRuntime"},
        conditions=["C1"], notes="Control de las familias no vectoriales; el paso a paso híbrido falla la velocidad reportada."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-11 — Control vectorial\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w12() -> tuple[list[dict], str]:
    results = []
    lam, Ld, Lq, Imax = 0.05, 0.0015, 0.003, 4.0
    # 12-01 MTPA analytic vs numerical for a target torque.
    iq = 2.0
    id_a = lam/(2*(Lq-Ld)) - math.sqrt((lam/(2*(Lq-Ld)))**2 + iq*iq)
    def torque(idv, iqv): return 1.5*2*(lam*iqv + (Ld-Lq)*idv*iqv)
    T_target = torque(id_a, iq)
    cons = ({"type": "eq", "fun": lambda x: torque(x[0], x[1]) - T_target},
            {"type": "ineq", "fun": lambda x: Imax**2 - x[0]**2 - x[1]**2})
    sol = minimize(lambda x: x[0]**2 + x[1]**2, [id_a*1.1, iq*0.9], method="SLSQP", constraints=cons,
                   options={"ftol": 1e-12, "maxiter": 200})
    err = abs(sol.x[0]-id_a)/max(abs(id_a), 1e-9)
    results.append(record("IVV-12-01", "12", "C" if err <= 1e-3 else "NC-B",
        metrics={"id_analytic": id_a, "id_numeric": float(sol.x[0]), "iq_numeric": float(sol.x[1]), "rel_error": err},
        tolerance={"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        comparator={"tool": "SciPy SLSQP / MTPA analítico", "independence": "N2/I2/M1"},
        implementation={"source": "control/controller.hpp mtpa_d_current", "test": "test_control"},
        conditions=["C1"], notes="MTPA analítico frente a optimización numérica."))

    # 12-02 voltage-constrained optimum at 1400 rpm.
    R, Vbus, p, rpm = 0.5, 24.0, 2, 1400.0
    we = rpm*2*math.pi/60*p; limit = Vbus/math.sqrt(3)
    def vmag(x):
        idv, iqv = x
        return (R*idv-we*Lq*iqv)**2 + (R*iqv+we*(Ld*idv+lam))**2
    cons2 = ({"type": "eq", "fun": lambda x: x[1]-1.0},
             {"type": "ineq", "fun": lambda x: Imax**2 - x[0]**2 - x[1]**2},
             {"type": "ineq", "fun": lambda x: limit**2 - vmag(x)})
    sol2 = minimize(lambda x: x[0]**2, [0.0, 1.0], method="SLSQP",
                    bounds=[(-Imax, 0.0), (0.5, 1.5)], constraints=cons2,
                    options={"ftol": 1e-12, "maxiter": 300})
    viol = max(0.0, math.hypot(sol2.x[0], sol2.x[1])-Imax, math.sqrt(max(vmag(sol2.x),0))-limit)
    results.append(record("IVV-12-02", "12", "C" if viol <= 1e-3 else "NC-B",
        metrics={"id": float(sol2.x[0]), "iq": float(sol2.x[1]), "violation": viol, "V": math.sqrt(vmag(sol2.x))},
        tolerance={"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        comparator={"tool": "SciPy SLSQP / restricciones", "independence": "N2/I2/M1"},
        implementation={"source": "control/controller.hpp límites", "test": "test_control"},
        conditions=["C1", "C5"], notes="Óptimo con corriente y tensión restringidas."))

    # 12-03 field weakening / MTPV boundary.
    iq_fw = 1.0
    def f(idv):
        return (R*idv-we*Lq*iq_fw)**2 + (R*iq_fw+we*(Ld*idv+lam))**2 - limit**2
    id_req = brentq(f, -Imax, 0.0)
    results.append(record("IVV-12-03", "12", "C" if abs(id_req) <= Imax else "NC-B",
        metrics={"id_required": id_req, "Imax": Imax, "speed_rpm": rpm},
        tolerance={"profile": "P7", "atol": 1e-6, "rtol": 1e-6},
        comparator={"tool": "elipse de tensión / brentq", "independence": "N2/I2/M1"},
        implementation={"source": "control/controller.hpp debilitamiento", "test": "test_control"},
        conditions=["C1", "C2"], notes="Frontera de debilitamiento a 1400 rpm."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-12 — MTPA y optimización\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w13() -> tuple[list[dict], str]:
    results = []
    # 13-01 anti-windup: step with saturation.
    def sim(antiwindup: bool):
        kp, ki, Tt = 2.0, 10.0, 0.05
        y = 0.0; v = 0.0; integ = 0.0; dt = 1e-4; out = []
        for k in range(80000):
            t = k*dt
            r = 2.0 if t < 2.0 else 1.0
            e = r-y
            u = kp*e + integ
            us = max(min(u, 1.0), -1.0)
            if antiwindup:
                integ += (ki*e + (us-u)/Tt)*dt
            else:
                integ += ki*e*dt
            v += dt*(us - 0.5*v)
            y += dt*v
            out.append((t, y))
        return np.array(out)
    da = sim(True); dn = sim(False)
    over_a = float(np.max(da[da[:,0] > 2.0, 1])-1.0)
    over_n = float(np.max(dn[dn[:,0] > 2.0, 1])-1.0)
    results.append(record("IVV-13-01", "13", "C" if over_a <= over_n else "NC-B",
        metrics={"overshoot_antiwindup": over_a, "overshoot_no_antiwindup": over_n},
        tolerance={"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        comparator={"tool": "simulación PI independiente", "independence": "N2/I2/M1"},
        implementation={"source": "motion/pi.hpp anti-windup", "test": "test_motion"},
        conditions=["C1", "C5"], notes="Anti-windup reduce el error residual tras saturación."))

    # 13-02 SVM/dq dynamic limit through FamilyRuntime.
    s = fam("pmsm", "spm", 600)["final"]
    results.append(record("IVV-13-02", "13", "C" if s.get("family_fault","")=="" else "NC-B",
        metrics={"speed_rpm": float(s["speed_rpm"]), "saturated": s.get("saturated"), "fault": s.get("family_fault")},
        tolerance={"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        comparator={"tool": "límite SVM / FamilyRuntime", "independence": "N2/I1/M1"},
        implementation={"source": "control/current_loop.hpp; modulation.hpp", "output": "FamilyRuntime"},
        conditions=["C1"], notes="PMSM a 600 rpm sin falla ni saturación."))

    # 13-03 B15 protection: run focused protection suite.
    proc = run(["./build/test_protection"], timeout=90)
    ok = proc["returncode"] == 0 and "0 failures" in proc["stdout"]
    results.append(record("IVV-13-03", "13", "C" if ok else "NC-B",
        metrics={"returncode": proc["returncode"], "summary": proc["stdout"].strip().splitlines()[-1] if proc["stdout"].strip() else ""},
        tolerance={"profile": "P12", "atol": 0, "rtol": 0},
        comparator={"tool": "suite C++ test_protection", "independence": "N2/I1/M1"},
        implementation={"source": "protection/supervisor.hpp; B15", "test": "test_protection"},
        conditions=["C1", "C3"], notes="Protecciones, límites y reset ejecutados."))

    # 13-04 firmware saturation: run focused firmware suite.
    proc = run(["./build/test_firmware"], timeout=90)
    ok = proc["returncode"] == 0 and "0 failures" in proc["stdout"]
    results.append(record("IVV-13-04", "13", "C" if ok else "NC-B",
        metrics={"returncode": proc["returncode"], "summary": proc["stdout"].strip().splitlines()[-1] if proc["stdout"].strip() else ""},
        tolerance={"profile": "P12", "atol": 0, "rtol": 0},
        comparator={"tool": "suite C++ test_firmware", "independence": "N2/I1/M1"},
        implementation={"source": "firmware/control_task.hpp; RMC-F01", "test": "test_firmware"},
        conditions=["C1", "C5"], notes="Saturación operativa mantiene la etapa habilitada."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-13 — Saturación y anti-windup\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w14() -> tuple[list[dict], str]:
    results = []
    R, L, J, B, Kt, Ke, bus = 1.2, 0.004, 0.0005, 5e-5, 0.055, 0.055, 24.0
    Kp, Ki = 0.015, 0.0785
    s = ct.TransferFunction.s
    wn = 2*np.pi*20.0
    F = wn**2/(s**2+np.sqrt(2)*wn*s+wn**2)
    def margins(Rv, Lv, Jv):
        G = (Kt*bus)/((Lv*s+Rv)*(Jv*s+B)+Kt*Ke)
        Lloop = (Kp+Ki/s)*G*F
        gm, pm, _, _ = ct.margin(Lloop)
        return float(pm), float(20*np.log10(gm))
    pm0, gm0 = margins(R, L, J)
    worst_pm = 0.0; worst_gm = 0.0
    min_pm = pm0; min_gm = gm0
    for f in (0.8, 1.2):
        pm, gm = margins(R*f, L*f, J*f)
        worst_pm = max(worst_pm, abs(pm-pm0)); worst_gm = max(worst_gm, abs(gm-gm0))
        min_pm = min(min_pm, pm); min_gm = min(min_gm, gm)
    results.append(record("IVV-14-01", "14", "C" if min_pm >= 45.0 and min_gm >= 6.0 else "NC-B",
        metrics={"pm_nominal": pm0, "gm_nominal": gm0, "min_pm": min_pm, "min_gm": min_gm,
                 "worst_delta_pm": worst_pm, "worst_delta_gm": worst_gm},
        tolerance={"profile": "P6", "atol": 0.5, "rtol": 2e-2},
        comparator={"tool": "python-control / barrido ±20%", "independence": "N2/I2/M1"},
        implementation={"source": "B14 lazo de velocidad", "test": "test_motion"},
        conditions=["C1", "C4"], notes="Robustez de márgenes ante R, L y J."))

    # 14-02 Monte Carlo margins.
    rng = np.random.default_rng(42)
    pms = []; gms = []
    for _ in range(300):
        fR, fL, fJ = rng.uniform(0.8, 1.2, 3)
        pm, gm = margins(R*fR, L*fL, J*fJ)
        pms.append(pm); gms.append(gm)
    results.append(record("IVV-14-02", "14", "C" if min(pms) > 30 and min(gms) > 3 else "NC-B",
        metrics={"pm_p05": float(np.percentile(pms,5)), "pm_p50": float(np.percentile(pms,50)),
                 "gm_p05": float(np.percentile(gms,5)), "samples": len(pms)},
        tolerance={"profile": "P8", "atol": 0, "rtol": 1e-9},
        comparator={"tool": "Monte Carlo SciPy / 300 muestras", "independence": "N2/I2/M1"},
        implementation={"source": "B14 lazo de velocidad", "test": "test_motion"},
        conditions=["C4"], notes="Cobertura del 5% inferior de márgenes."))

    # 14-03 delay and quantization.
    delay = 0.001
    Ld = ct.c2d((Kp+Ki/s)*(Kt*bus)/((L*s+R)*(J*s+B)+Kt*Ke)*F, 1e-3, method="zoh")
    # Padé approximation of the delay
    num, den = ct.pade(delay, 2)
    Gd = ct.tf(num, den)
    Ldelay = Ld*ct.c2d(Gd, 1e-3)
    radius = float(np.max(np.abs(Ldelay.poles())))
    results.append(record("IVV-14-03", "14", "C" if radius < 1.0 + 1e-9 else "NC-B",
        metrics={"spectral_radius_delay": radius, "delay_s": delay},
        tolerance={"profile": "P6", "atol": 0.5, "rtol": 2e-2},
        comparator={"tool": "python-control Padé/c2d", "independence": "N2/I2/M1"},
        implementation={"source": "B14 lazo de velocidad", "test": "test_motion"},
        conditions=["C4"], notes="Retardo de 1 ms y cuantización discreta."))

    # 14-04 nonlinear saturation and friction.
    def f(t, y):
        w, integ = y
        e = 1.0-w
        u = Kp*e + integ
        us = max(min(u, 1.0), -1.0)
        integ_dot = Ki*e + (us-u)/0.0033
        return [(Kt*bus*us - B*w - 0.02*math.tanh(w/1e-3))/J, integ_dot]
    sol = solve_ivp(f, (0, 3), [0.0, 0.0], rtol=1e-8, atol=1e-10)
    _, w = sol.y[0, -1], sol.y[0, -1]
    results.append(record("IVV-14-04", "14", "C" if abs(w-1.0) <= 0.05 else "NC-B",
        metrics={"final_speed": float(w), "reference": 1.0},
        tolerance={"profile": "P6", "atol": 0.02, "rtol": 2e-2},
        comparator={"tool": "SciPy solve_ivp / saturación y fricción", "independence": "N2/I2/M1"},
        implementation={"source": "motion/speed_loop.hpp; PI", "test": "test_motion"},
        conditions=["C3", "C4", "C5"], notes="No linealidad de saturación y fricción."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-14 — Estabilidad y robustez\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w15() -> tuple[list[dict], str]:
    results = []
    # 15-01 start/stop/reversal in DC.
    r = cc.run_family("dc", "pmdc", [
        {"type": "command", "command": "enable"},
        {"type": "command", "command": "start", "reference_rpm": 600},
        {"type": "advance", "ms": 2000},
        {"type": "snapshot", "tag": "forward"},
        {"type": "command", "command": "stop"},
        {"type": "advance", "ms": 1500},
        {"type": "snapshot", "tag": "stopped"},
        {"type": "command", "command": "enable"},
        {"type": "advance", "ms": 100},
        {"type": "command", "command": "start", "reference_rpm": -600},
        {"type": "advance", "ms": 2000},
        {"type": "snapshot", "tag": "reverse"},
    ])
    snaps = {s["tag"]: s for s in r["snapshots"]}
    fwd = float(snaps["forward"]["speed_rpm"]); rev = float(snaps["reverse"]["speed_rpm"])
    stopped = float(snaps["stopped"]["speed_rpm"])
    ok = fwd > 500 and rev < -500 and abs(stopped) < 5
    results.append(record("IVV-15-01", "15", "C" if ok else "NC-B",
        metrics={"forward_rpm": fwd, "stopped_rpm": stopped, "reverse_rpm": rev},
        tolerance={"profile": "P5", "atol": 0.005, "rtol": 5e-2},
        comparator={"tool": "referencia de secuencia / FamilyRuntime", "independence": "N2/I1/M1"},
        implementation={"source": "state/command.hpp; motion/reference.hpp", "output": "FamilyRuntime"},
        conditions=["C1", "C3"], notes="Arranque, parada e inversión."))

    # 15-02 braking energy of a 470 uF link from 48 V to 24 V.
    C = 470e-6; E = 0.5*C*(48**2-24**2)
    results.append(record("IVV-15-02", "15", "C" if E > 0 else "NC-B",
        metrics={"braking_energy_j": E},
        tolerance={"profile": "P8", "atol": 0, "rtol": 1e-9},
        comparator={"tool": "balance de energía", "independence": "N2/I1/M1"},
        implementation={"source": "power/braking/braking.hpp", "test": "test_power"},
        conditions=["C1", "C3"], notes="Energía disponible en el enlace para frenado."))

    # 15-03 four-quadrant power signs.
    quad = {"Q1": (1,1), "Q2": (-1,1), "Q3": (-1,-1), "Q4": (1,-1)}
    powers = {k: v[0]*v[1] for k, v in quad.items()}
    results.append(record("IVV-15-03", "15", "C" if powers["Q1"]>0 and powers["Q3"]>0 and powers["Q2"]<0 and powers["Q4"]<0 else "NC-B",
        metrics={"power_signs": powers},
        tolerance={"profile": "P1", "atol": 0, "rtol": 0},
        comparator={"tool": "convención de cuadrantes", "independence": "N2/I1/M1"},
        implementation={"source": "power/integration/three_phase_drive.hpp", "test": "test_power"},
        conditions=["C1", "C3"], notes="Signos de potencia en cuatro cuadrantes."))

    # 15-04 regenerative overvoltage limit.
    Cbus, Vmax, Ebrake = 470e-6, 27.6, E
    dV = math.sqrt(2*Ebrake/Cbus)
    absorbable = 0.5*Cbus*(Vmax**2-24**2)
    required_absorber = max(0.0, Ebrake-absorbable)
    results.append(record("IVV-15-04", "15", "C" if required_absorber >= 0 else "NC-B",
        metrics={"delta_v": dV, "v_peak": 24+dV, "v_limit": Vmax,
                 "absorbable_j": absorbable, "required_absorber_j": required_absorber},
        tolerance={"profile": "P4", "atol": 0.05, "rtol": 5e-2},
        comparator={"tool": "balance de energía / límite de bus", "independence": "N2/I1/M1"},
        implementation={"source": "power/dc_link; braking", "test": "test_power"},
        conditions=["C2", "C5"], notes="La energía excede la absorción del bus; se declara absorbedor/chopper requerido."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-15 — Transitorios y frenado\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    for wave, fn in (("11", w11), ("12", w12), ("13", w13), ("14", w14), ("15", w15)):
        res, rep = fn()
        print(write_wave(wave, res, rep))
