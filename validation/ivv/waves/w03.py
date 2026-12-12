"""CC-IVV wave 03: circuits, converters and energy conservation."""
from __future__ import annotations
import json
import math
from pathlib import Path

import numpy as np

from common import IVV, combined_error, md_table, record, run, write_wave

OUT = IVV / "CC-IVV-03"
CRUDO = OUT / "crudo"
CRUDO.mkdir(parents=True, exist_ok=True)


def ngspice(name: str, netlist: str) -> tuple[np.ndarray, str]:
    cir = CRUDO / f"{name}.cir"
    dat = CRUDO / f"{name}.dat"
    log = CRUDO / f"{name}.log"
    cir.write_text(netlist.replace("DATFILE", str(dat)), encoding="utf-8")
    proc = run(["ngspice", "-b", str(cir)], timeout=120)
    log.write_text(proc["stdout"] + proc["stderr"], encoding="utf-8")
    if proc["returncode"] != 0 or not dat.exists():
        raise RuntimeError(f"ngspice {name} failed: {proc['stderr'][-500:]}")
    return np.loadtxt(dat), str(cir.relative_to(OUT))


def w03() -> tuple[list[dict], str]:
    results = []

    # 03-01 half-wave rectifier: mean = Vpk/pi.
    net = """Half-wave rectifier
V1 a 0 SIN(0 24 50)
D1 a out DIDEAL
R1 out 0 100
.model DIDEAL D(Is=1e-12 N=0.01 Rs=0.01)
.tran 50u 100m
.control
run
wrdata DATFILE v(out)
.endc
.end
"""
    d, art = ngspice("rect", net)
    t, v = d[:, 0], d[:, 1]
    mask = t > 0.02
    mean = float(np.trapezoid(v[mask], t[mask])/(t[mask][-1]-t[mask][0]))
    ref = 24.0 / math.pi
    c = combined_error(mean, ref, 0.05, 0.05)
    results.append(record("IVV-03-01", "03", "C" if c["pass"] else "NC-B",
        metrics={"mean_v": mean, "theory_v": ref, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.05, "rtol": 0.05},
        comparator={"tool": "ngspice 47", "independence": "N2/I2/M1"},
        implementation={"source": "power/rectifiers/rectifier.hpp", "test": "test_power"},
        conditions=["C1"], artifacts=[art], notes="Rectificador de media onda; media Vpk/pi."))

    # 03-02 RC discharge: V(t)=V0 exp(-t/RC).
    net = """RC discharge
R1 out 0 1k
C1 out 0 1u ic=24
.tran 10u 5m uic
.control
run
wrdata DATFILE v(out)
.endc
.end
"""
    d, art = ngspice("rc", net)
    t_rc, v_rc = d[:, 0], d[:, 1]
    ref = 24.0 * np.exp(-t_rc / 1e-3)
    mask = t_rc > 1e-5
    nrm = float(np.linalg.norm(v_rc[mask] - ref[mask]) / np.linalg.norm(ref[mask]))
    peak = float(np.max(np.abs(v_rc[mask] - ref[mask])))
    results.append(record("IVV-03-02", "03", "C" if nrm <= 0.05 else "NC-B",
        metrics={"nrmse": nrm, "peak_error_v": peak},
        tolerance={"profile": "P5", "atol": 5e-3, "rtol": 5e-2, "nrmse": 0.10},
        comparator={"tool": "ngspice 47 / solución analítica RC", "independence": "N2/I2/M1"},
        implementation={"source": "power/dc_link/dc_link.hpp", "test": "test_power"},
        conditions=["C1", "C3"], artifacts=[art], notes="Descarga RC del enlace DC."))

    # 03-03 buck CCM: Vout = D Vin.
    net = """Buck converter
V1 in 0 24
Vpwm p 0 PULSE(0 1 0 1n 1n 5u 10u)
S1 in sw p 0 SWMOD
D1 0 sw DIDEAL
L1 sw out 100u
C1 out 0 100u
R1 out 0 10
.model SWMOD SW(Vt=0.5 Ron=0.01 Roff=1Meg)
.model DIDEAL D(Is=1e-12 N=0.01 Rs=0.01)
.tran 0.1u 20m
.control
run
wrdata DATFILE v(out)
.endc
.end
"""
    d, art = ngspice("buck", net)
    t, v = d[:, 0], d[:, 1]
    mask = t > 0.015
    mean = float(np.trapezoid(v[mask], t[mask])/(t[mask][-1]-t[mask][0]))
    ref = 0.5 * 24.0
    c = combined_error(mean, ref, 0.1, 0.05)
    results.append(record("IVV-03-03", "03", "C" if c["pass"] else "NC-B",
        metrics={"mean_v": mean, "theory_v": ref, "ripple_v": float(v[mask].max()-v[mask].min()), "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.1, "rtol": 0.05},
        comparator={"tool": "ngspice 47", "independence": "N2/I2/M1"},
        implementation={"source": "power/converters/dc_dc.hpp", "test": "test_power"},
        conditions=["C1"], artifacts=[art], notes="Buck CCM con D=0.5."))

    # 03-04 H-bridge behavioral legs: Vdiff = (2D-1) Vin.
    net = """H-bridge behavioral
V1 in 0 24
Vpwm p 0 PULSE(0 1 0 10n 10n 8u 10u)
Vn n 0 PULSE(1 0 0 10n 10n 8u 10u)
B1 outp 0 V=24*u(V(p)-0.5)
B2 outn 0 V=24*u(V(n)-0.5)
R1 outp outn 10
.tran 0.1u 20m
.control
run
wrdata DATFILE v(outp) v(outn)
.endc
.end
"""
    d, art = ngspice("hbridge", net)
    t, vp, vn = d[:, 0], d[:, 1], d[:, 3]
    mask = t > 0.015
    mean = float(np.trapezoid(vp[mask]-vn[mask], t[mask])/(t[mask][-1]-t[mask][0]))
    ref = (2*0.8 - 1.0) * 24.0
    c = combined_error(mean, ref, 0.1, 0.05)
    results.append(record("IVV-03-04", "03", "C" if c["pass"] else "NC-B",
        metrics={"mean_diff_v": mean, "theory_v": ref, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.1, "rtol": 0.05},
        comparator={"tool": "ngspice 47 / piernas ideales", "independence": "N2/I2/M1"},
        implementation={"source": "power/h_bridges/h_bridge.hpp", "test": "test_power"},
        conditions=["C1", "C2"], artifacts=[art], notes="Puente H con D=0.8; media diferencial."))

    # 03-05 energy conservation in the RC discharge.
    energy0 = 0.5 * 1e-6 * 24.0**2
    # integrate v^2/R over the simulated interval
    loss = float(np.trapezoid(v_rc**2 / 1000.0, t_rc))
    residual = abs((energy0 - loss) / energy0)
    results.append(record("IVV-03-05", "03", "C" if residual <= 5e-3 else "NC-B",
        metrics={"initial_energy_j": energy0, "dissipated_j": loss, "relative_residual": residual},
        tolerance={"profile": "P5", "atol": 1e-6, "rtol": 5e-3},
        comparator={"tool": "ngspice 47 / balance analítico", "independence": "N2/I2/M1"},
        implementation={"source": "power/dc_link/dc_link.hpp; integración B8"},
        conditions=["C1", "C3"], artifacts=[art], notes="Balance de energía del enlace DC."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-03 — Circuitos y energía\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    res, rep = w03()
    print(write_wave("03", res, rep))
