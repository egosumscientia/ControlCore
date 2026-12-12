"""CC-IVV-21.5 — power electronics, converters and PWM."""
from __future__ import annotations

import json
import math
import re

import numpy as np

from lib21 import BASE, margin, md_table, ngspice, octave, probe, record, write_wave

RESULTS = []
RAW = {}


def add(experiment, passed, metrics, tolerance, comparator, implementation,
        conditions, notes):
    RESULTS.append(record(experiment, "conforme" if passed else "no conforme",
                          metrics=metrics, tolerance=tolerance,
                          comparator=comparator, implementation=implementation,
                          conditions=conditions, notes=notes))


def p1(values, refs):
    rows = [margin(v, r, 1e-12, 1e-12) for v, r in zip(values, refs)]
    return {"max_E": max(r["E"] for r in rows),
            "max_abs": max(r["abs_error"] for r in rows),
            "pass": all(r["pass"] for r in rows)}


def experiment_501():
    theta = [2 * math.pi * i / 23 for i in range(23)]
    out = probe("modulation", "theta=" + ",".join(map(str, theta)), "m=0.8")
    ref = np.loadtxt(BASE / "octave" / "pwm_ref.txt")
    values = [x for row in out["spwm"] for x in row]
    refs = [x for row in ref[:, 1:4] for x in row]
    md = p1(values, refs)
    RAW["5-01"] = {"product": out["spwm"], "octave": ref[:, 1:4].tolist()}
    add("CC21-5-01", md["pass"], md,
        {"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        {"tool": "GNU Octave", "version": "11.3.0",
         "method": "sine-triangle duties"},
        {"entry": "sine_phase_duties"},
        ["23 angulos", "m=0.8"], "Duty SPWM.")


def experiment_502():
    theta = [2 * math.pi * i / 23 for i in range(23)]
    out = probe("modulation", "theta=" + ",".join(map(str, theta)), "m=1.0")
    ref = np.loadtxt(BASE / "octave" / "pwm_ref.txt")
    values = [x for row in out["sixstep"] for x in row]
    refs = [x for row in ref[:, 4:7] for x in row]
    md = p1(values, refs)
    RAW["5-02"] = {"product": out["sixstep"], "octave": ref[:, 4:7].tolist()}
    add("CC21-5-02", md["pass"], md,
        {"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        {"tool": "GNU Octave", "version": "11.3.0",
         "method": "six sectors table"},
        {"entry": "six_step_duties"},
        ["23 angulos", "amplitud 1"], "Conmutacion de seis pasos.")


def experiment_503():
    ref = np.loadtxt(BASE / "octave" / "svm_ref.txt")
    alpha = ref[:, 0]
    beta = ref[:, 1]
    out = probe("modulation", "bus=24",
                "alpha=" + ",".join(repr(float(x)) for x in alpha),
                "beta=" + ",".join(repr(float(x)) for x in beta))
    limit = 2.0 / math.sqrt(3.0)
    values, refs = [], []
    for row, mi in zip(out["svm"], ref[:, 2]):
        expected = min(float(mi), limit)
        values.append(row["m"])
        refs.append(expected)
    md = p1(values, refs)
    flags = all((row["limited"] == (float(mi) > limit * (1 + 1e-12)))
                for row, mi in zip(out["svm"], ref[:, 2]))
    RAW["5-03"] = {"product": out["svm"], "octave_mi": ref[:, 2].tolist()}
    add("CC21-5-03", md["pass"] and flags,
        {**md, "limit_flags": flags},
        {"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        {"tool": "GNU Octave", "version": "11.3.0",
         "method": "atan2 and 2/sqrt(3) clamp"},
        {"entry": "voltage_to_svm"},
        ["8 puntos", "Vbus=24"], "Indice y limite lineal SVM.")


def parse_meas(text, key):
    match = re.search(rf"{key}\s*=\s*([-+0-9.eE]+)", text)
    if not match:
        raise RuntimeError(f"ngspice measurement {key} not found")
    return float(match.group(1))


def experiment_504():
    out = probe("inverter", "modulation=sine", "u=24,0,0,0,0.8,0.3,1")
    result = ngspice(BASE / "ngspice" / "inverter.cir")
    if result["returncode"] not in (0, 1):
        raise RuntimeError(result["stderr"])
    vals = [parse_meas(result["stdout"], "avg_pa"),
            parse_meas(result["stdout"], "avg_pb"),
            parse_meas(result["stdout"], "avg_pc")]
    refs = out["phase"]
    ms = [margin(v, r, 5e-3, 5e-2) for v, r in zip(vals, refs)]
    RAW["5-04"] = {"ngspice": vals, "product": refs,
                   "stdout_tail": result["stdout"][-400:]}
    add("CC21-5-04", all(m["pass"] for m in ms),
        {"phases": ms},
        {"profile": "P5", "atol": 5e-3, "rtol": 5e-2},
        {"tool": "ngspice", "version": "47",
         "method": "switched legs at 20 kHz, average over 5 carrier periods"},
        {"entry": "ThreePhaseInverterModel"},
        ["Vbus=24", "m=0.8", "theta=0.3", "promedio conmutado"],
        "Promedio de conmutacion frente a modelo promediado.")


def experiment_505():
    out = probe("sim", "model=dcdc", "topology=buck", "l=0.0001", "rl=0.1",
                "x0=0", "u=24,10,0.5,1", "steps=20000", "h=1e-6", "stride=20000")
    il = out["y"][-1][2]
    result = ngspice(BASE / "ngspice" / "buck.cir")
    avg_il = parse_meas(result["stdout"], "avg_il")
    max_il = parse_meas(result["stdout"], "max_il")
    min_il = parse_meas(result["stdout"], "min_il")
    m = margin(il, avg_il, 5e-3, 5e-2)
    ripple_ref = (24.0 - 10.0 - 0.1 * 20.0) * 0.5 * 1e-5 / 1e-4
    m_ripple = margin(max_il - min_il, ripple_ref, 5e-3, 5e-2)
    RAW["5-05"] = {"product_il": il, "ngspice": [avg_il, max_il, min_il],
                   "ripple_ref": ripple_ref}
    add("CC21-5-05", m["pass"] and m_ripple["pass"],
        {"current": m, "ripple": m_ripple},
        {"profile": "P5", "atol": 5e-3, "rtol": 5e-2},
        {"tool": "ngspice", "version": "47",
         "method": "switched buck at 100 kHz, average over 2 ms"},
        {"entry": "DcDcConverterModel"},
        ["buck", "Vin=24", "Vout=10", "D=0.5", "L=100uH"],
        "Regimen y rizado de corriente.")


def experiment_506():
    out = probe("rectifier", "topology=three", "vpk=10", "f=50", "rsrc=0.1",
                "u=10,-5,-5,14")
    result = ngspice(BASE / "ngspice" / "rectifier.cir")
    avg_idc = parse_meas(result["stdout"], "avg_idc")
    m = margin(out["dc_current"], avg_idc, 5e-3, 5e-2)
    RAW["5-06"] = {"product": out, "ngspice_avg_idc": avg_idc}
    add("CC21-5-06", m["pass"], m,
        {"profile": "P5", "atol": 5e-3, "rtol": 5e-2},
        {"tool": "ngspice", "version": "47",
         "method": "six-pulse bridge, stiff 14 V load, 20 ms average"},
        {"entry": "RectifierModel"},
        ["Vpk=10", "50 Hz", "Rs=0.1", "Vdc=14"],
        "Corriente media del rectificador.")


def experiment_507():
    out = probe("rectifier", "topology=three", "vpk=10", "f=50", "rsrc=0.1",
                "cap=0.001", "u=10,-5,-5,14")
    code = f"x={out['dc_current']!r}; printf('%.17g\\n', abs(x)/(6*50*0.001));"
    result = octave(code)
    ref = float(result["stdout"].strip().splitlines()[-1])
    m = margin(out["ripple"], ref, 5e-3, 5e-2)
    RAW["5-07"] = {"product_ripple": out["ripple"], "octave": ref}
    add("CC21-5-07", m["pass"], m,
        {"profile": "P5", "atol": 5e-3, "rtol": 5e-2},
        {"tool": "GNU Octave", "version": "11.3.0",
         "method": "Idc/(6 f C)"},
        {"entry": "RectifierModel"},
        ["C=1000uF", "ripple_frequency=300 Hz"],
        "Estimacion analitica de rizado.")


def main():
    experiment_501()
    experiment_502()
    experiment_503()
    experiment_504()
    experiment_505()
    experiment_506()
    experiment_507()
    rows = [[r["experiment"], r["status"]] for r in RESULTS]
    report = "# CC-IVV-21.5 — Electrónica de potencia, convertidores y PWM\n\n"
    report += ("Contraste directo de las funciones de modulación, del inversor "
               "promediado, del convertidor buck y del rectificador contra "
               "Octave 11.3.0 y ngspice 47.\n\n")
    report += md_table(rows, ["Experimento", "Estado"]) + "\n\n"
    report += "Netlists y matrices de referencia en `ngspice/` y `octave/`.\n"
    (BASE / "CC-IVV-21.5" / "crudo").mkdir(parents=True, exist_ok=True)
    (BASE / "CC-IVV-21.5" / "crudo" / "raw.json").write_text(
        json.dumps(RAW, indent=1, ensure_ascii=False) + "\n", encoding="utf-8")
    write_wave("5", RESULTS, report)


if __name__ == "__main__":
    main()
