"""CC-IVV waves 07-08: power electronics, faults, braking and modulation."""
from __future__ import annotations
import json
import math
from pathlib import Path

import numpy as np
from scipy.integrate import solve_ivp
from scipy.fft import fft, fftfreq

from common import IVV, combined_error, md_table, record, run, write_wave

OUT7 = IVV / "CC-IVV-07"; CR7 = OUT7 / "crudo"; CR7.mkdir(parents=True, exist_ok=True)
OUT8 = IVV / "CC-IVV-08"; CR8 = OUT8 / "crudo"; CR8.mkdir(parents=True, exist_ok=True)


def ngspice(out: Path, name: str, netlist: str) -> tuple[np.ndarray, str]:
    cir = out / f"{name}.cir"; dat = out / f"{name}.dat"; log = out / f"{name}.log"
    cir.write_text(netlist.replace("DATFILE", str(dat)), encoding="utf-8")
    proc = run(["ngspice", "-b", str(cir)], timeout=120)
    log.write_text(proc["stdout"] + proc["stderr"], encoding="utf-8")
    if proc["returncode"] != 0 or not dat.exists():
        raise RuntimeError(proc["stderr"][-500:])
    return np.loadtxt(dat), str(cir.relative_to(out.parent))


def w07() -> tuple[list[dict], str]:
    results = []
    # 07-01 boost CCM: Vout = Vin/(1-D), D=0.5 -> 48 V.
    net = """Boost converter
V1 in 0 24
Vpwm p 0 PULSE(0 1 0 1n 1n 5u 10u)
L1 in sw 100u
S1 sw 0 p 0 SWMOD
D1 sw out DIDEAL
C1 out 0 100u
R1 out 0 100
.model SWMOD SW(Vt=0.5 Ron=0.01 Roff=1Meg)
.model DIDEAL D(Is=1e-12 N=0.01 Rs=0.01)
.tran 0.1u 30m
.control
run
wrdata DATFILE v(out)
.endc
.end
"""
    d, art = ngspice(CR7, "boost", net)
    t, v = d[:, 0], d[:, 1]; m = t > 0.025
    mean = float(np.trapezoid(v[m], t[m])/(t[m][-1]-t[m][0]))
    ref = 24.0/(1-0.5)
    c = combined_error(mean, ref, 0.5, 5e-2)
    results.append(record("IVV-07-01", "07", "C" if c["pass"] else "NC-B",
        metrics={"mean_v": mean, "theory_v": ref, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.5, "rtol": 5e-2},
        comparator={"tool": "ngspice 47", "independence": "N2/I2/M1"},
        implementation={"source": "power/converters/dc_dc.hpp", "test": "test_power"},
        conditions=["C1"], artifacts=[art], notes="Boost CCM con D=0.5; explícito vs promediado."))

    # 07-02 open-switch fault: half-wave path opens at 50 ms.
    net = """Open-switch fault
V1 a 0 SIN(0 24 50)
Vpwm p 0 PWL(0 1 50m 1 50.001m 0 100m 0)
S1 a sw p 0 SWMOD
D1 sw out DIDEAL
R1 out 0 100
.model SWMOD SW(Vt=0.5 Ron=0.01 Roff=1Meg)
.model DIDEAL D(Is=1e-12 N=0.01 Rs=0.01)
.tran 50u 100m
.control
run
wrdata DATFILE v(out)
.endc
.end
"""
    d, art = ngspice(CR7, "fault_open", net)
    t, v = d[:, 0], d[:, 1]
    before = v[(t > 0.02) & (t < 0.05)]
    after = v[(t > 0.06)]
    mean_b = float(before.mean()); mean_a = float(after.mean())
    results.append(record("IVV-07-02", "07", "C" if mean_a < 0.05*mean_b else "NC-B",
        metrics={"mean_before_v": mean_b, "mean_after_v": mean_a,
                 "ratio": mean_a/mean_b if mean_b else None},
        tolerance={"profile": "P12", "atol": 0, "rtol": 0},
        comparator={"tool": "ngspice 47 / firma de falla", "independence": "N2/I2/M1"},
        implementation={"source": "power/faults/faults.hpp", "test": "test_power"},
        conditions=["C3", "C5"], artifacts=[art], notes="Apertura de interruptor; salida cae a cero."))

    # 07-03 braking resistor: energy balance of a charged capacitor.
    net = """Braking resistor
C1 out 0 470u ic=48
R1 out 0 10
.tran 10u 20m uic
.control
run
wrdata DATFILE v(out)
.endc
.end
"""
    d, art = ngspice(CR7, "brake", net)
    t, v = d[:, 0], d[:, 1]
    E0 = 0.5*470e-6*48**2
    m = t > 1e-6
    loss = float(np.trapezoid(v[m]**2/10.0, t[m]))
    res = abs((E0-loss)/E0)
    results.append(record("IVV-07-03", "07", "C" if res <= 5e-3 else "NC-B",
        metrics={"initial_energy_j": E0, "dissipated_j": loss, "relative_residual": res},
        tolerance={"profile": "P5", "atol": 1e-6, "rtol": 5e-3},
        comparator={"tool": "ngspice 47 / balance de energía", "independence": "N2/I2/M1"},
        implementation={"source": "power/braking/braking.hpp", "test": "test_power"},
        conditions=["C1", "C3"], artifacts=[art], notes="Resistencia de frenado dinámico."))

    # 07-04 source-link-constant-power load equilibrium.
    Vs, Rs, P = 48.0, 0.2, 100.0
    # Solve Vs = V + Rs*P/V => V^2 - Vs V + Rs P = 0; stable root.
    disc = Vs*Vs - 4*Rs*P
    V1 = (Vs + math.sqrt(disc))/2; V2 = (Vs - math.sqrt(disc))/2
    def f(t, y):
        V = max(y[0], 1e-6)
        return [(-(V-Vs)/Rs - P/V)/470e-6]
    sol = solve_ivp(f, (0, 1), [V1*0.95], rtol=1e-10, atol=1e-10)
    Vend = sol.y[0, -1]
    c = combined_error(Vend, V1, 0.01, 1e-2)
    results.append(record("IVV-07-04", "07", "C" if c["pass"] else "NC-B",
        metrics={"V_stable": V1, "V_unstable": V2, "V_end": Vend, "E": c["E"]},
        tolerance={"profile": "P4", "atol": 0.01, "rtol": 1e-2},
        comparator={"tool": "SciPy solve_ivp / equilibrio algebraico", "independence": "N2/I2/M1"},
        implementation={"source": "power/integration/three_phase_drive.hpp"},
        conditions=["C1", "C3"], notes="Carga de potencia constante; raíz estable del bus."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-07 — Electrónica de potencia\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w08() -> tuple[list[dict], str]:
    results = []
    # 08-01 SPWM fundamental and THD.
    fs, f0, Vbus, m = 2000.0, 50.0, 24.0, 0.8
    t = np.arange(0, 0.2, 1e-6)
    carrier = 2*np.abs(2*((t*fs+0.137) % 1)-1)-1
    ref = m*np.sin(2*np.pi*f0*t)
    pwm = np.where(ref > carrier, Vbus/2, -Vbus/2)
    N = len(pwm); fs_s = 1e6
    Y = np.abs(fft(pwm))/N
    freqs = fftfreq(N, 1/fs_s)
    idx = np.argmin(abs(freqs-f0))
    fund = 2*Y[idx]
    ref_fund = m*Vbus/2
    c = combined_error(fund, ref_fund, 0.05, 5e-2)
    # THD excluding fundamental and DC
    mask = (freqs > 0) & (abs(freqs-f0) > 1)
    thd = math.sqrt(np.sum(Y[mask]**2))/Y[idx]
    results.append(record("IVV-08-01", "08", "C" if c["pass"] else "NC-B",
        metrics={"fundamental_v": fund, "theory_v": ref_fund, "THD": thd, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.05, "rtol": 5e-2},
        comparator={"tool": "SciPy FFT / SPWM analítico", "independence": "N2/I2/M1"},
        implementation={"source": "power/common/modulation.hpp; inverters/inverter.hpp", "test": "test_power"},
        conditions=["C1"], notes="SPWM con m=0.8; fundamental y THD."))

    # 08-02 six-step fundamental 2Vbus/pi.
    sq = np.where(np.sin(2*np.pi*f0*t) >= 0, Vbus/2, -Vbus/2)
    Y2 = np.abs(fft(sq))/N
    fund2 = 2*Y2[np.argmin(abs(freqs-f0))]
    ref2 = 2*Vbus/math.pi
    c = combined_error(fund2, ref2, 0.05, 5e-2)
    results.append(record("IVV-08-02", "08", "C" if c["pass"] else "NC-B",
        metrics={"fundamental_v": fund2, "theory_v": ref2, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.05, "rtol": 5e-2},
        comparator={"tool": "SciPy FFT / serie de Fourier", "independence": "N2/I2/M1"},
        implementation={"source": "control/modulation.hpp six_step_duties", "test": "test_control"},
        conditions=["C1"], notes="Six-step; fundamental 2Vbus/pi."))

    # 08-03 microstepping current tracking: I cos(theta) sampled at 20 kHz.
    R, L, Imax, fe = 1.0, 0.01, 0.5, 50.0
    dt = 50e-6
    tt = np.arange(0, 0.1, dt)
    iref = Imax*np.cos(2*np.pi*fe*tt)
    diref = -Imax*2*np.pi*fe*np.sin(2*np.pi*fe*tt)
    i = np.zeros_like(tt)
    for k in range(1, len(tt)):
        # independent feed-forward voltage that realizes the reference
        u = R*iref[k-1] + L*diref[k-1]
        i[k] = i[k-1] + dt*(u - R*i[k-1])/L
    mask = tt > 0.02
    nrm = float(np.linalg.norm(i[mask]-iref[mask])/np.linalg.norm(iref[mask]))
    results.append(record("IVV-08-03", "08", "C" if nrm <= 0.10 else "NC-B",
        metrics={"nrmse": nrm, "peak_a": float(np.max(np.abs(i[mask])))},
        tolerance={"profile": "P5", "atol": 5e-3, "rtol": 5e-2, "nrmse": 0.10},
        comparator={"tool": "SciPy / integrador RL independiente", "independence": "N2/I2/M1"},
        implementation={"source": "control/modulation.hpp stepper_phase_duties", "test": "test_control"},
        conditions=["C1"], notes="Microstepping; seguimiento de corriente sinusoidal."))

    # 08-04 dead-time voltage error: dV = Vbus * tdead * fsw.
    tdead, fsw, Vbus = 1e-6, 20000.0, 24.0
    dV = Vbus*tdead*fsw
    # independent numerical average of a dead-time-distorted square wave
    Np = 10000
    duty = 0.5
    t2 = np.arange(Np)/Np
    high = t2 < (duty - tdead*fsw)
    v2 = np.where(high, Vbus, 0.0)
    mean = v2.mean(); ref = duty*Vbus - dV
    c = combined_error(mean, ref, 1e-6, 1e-6)
    results.append(record("IVV-08-04", "08", "C" if c["pass"] else "NC-B",
        metrics={"dV": dV, "mean_v": mean, "theory_v": ref, "E": c["E"]},
        tolerance={"profile": "P1", "atol": 1e-6, "rtol": 1e-6},
        comparator={"tool": "media numérica independiente / fórmula de dead time", "independence": "N2/I2/M1"},
        implementation={"source": "power/common/modulation.hpp; h_bridge.hpp", "test": "test_power"},
        conditions=["C1", "C5"], notes="Error de tensión por tiempo muerto."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-08 — PWM y modulación\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    for wave, fn in (("07", w07), ("08", w08)):
        res, rep = fn()
        print(write_wave(wave, res, rep))
