"""CC-IVV wave 05: electromagnetic machine models against ControlCore."""
from __future__ import annotations
import json
import math
from pathlib import Path

from common import IVV, combined_error, md_table, record, write_wave
import cc

OUT = IVV / "CC-IVV-05"
CRUDO = OUT / "crudo"
CRUDO.mkdir(parents=True, exist_ok=True)


def snap(family: str, variant: str, ref: float, ms: int = 3000, torque: float | None = None) -> dict:
    actions = [
        {"type": "command", "command": "enable"},
        {"type": "command", "command": "start", "reference_rpm": ref},
        {"type": "advance", "ms": ms},
    ]
    if torque is not None:
        actions += [{"type": "torque", "nm": torque}, {"type": "advance", "ms": 1000}]
    actions.append({"type": "snapshot", "tag": "steady"})
    return cc.run_family(family, variant, actions)


def w05() -> tuple[list[dict], str]:
    results = []
    raw = {}
    cases = [
        ("dc", "pmdc", 600), ("bldc", "trapezoidal", 600),
        ("pmsm", "spm", 300), ("induction", "squirrel_cage", 500),
        ("synchronous", "cylindrical", 500), ("stepper", "hybrid", 60),
        ("srm", "analytic_map", 90),
    ]
    for fam, var, ref in cases:
        raw[f"{fam}/{var}"] = snap(fam, var, ref)
    (CRUDO / "snapshots.json").write_text(json.dumps(raw, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    # 05-01 DC steady state: I = (T_load + B w)/Kt.
    s = raw["dc/pmdc"]["final"]
    w = float(s["speed_rpm"]) * 2*math.pi/60
    I_ref = (0.1 + 5e-5*w) / 0.055
    I = float(s["current_a"])
    c = combined_error(I, I_ref, 0.01, 1e-2)
    results.append(record("IVV-05-01", "05", "C" if c["pass"] else "NC-B",
        metrics={"current_a": I, "current_ref_a": I_ref, "E": c["E"], "speed_rpm": float(s["speed_rpm"])},
        tolerance={"profile": "P4", "atol": 0.01, "rtol": 1e-2},
        comparator={"tool": "ecuación de régimen DC", "independence": "N2/I1/M1"},
        implementation={"source": "motors/dc/dc_motor.hpp; test_motors", "output": "FamilyRuntime"},
        conditions=["C1"], notes="PMDC a 600 rpm con carga 0.1 N·m."))

    # 05-02 BLDC speed tracking.
    s = raw["bldc/trapezoidal"]["final"]
    c = combined_error(float(s["speed_rpm"]), 600.0, 0.005, 5e-2)
    results.append(record("IVV-05-02", "05", "C" if c["pass"] else "NC-B",
        metrics={"speed_rpm": float(s["speed_rpm"]), "reference_rpm": 600.0, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.005, "rtol": 5e-2},
        comparator={"tool": "referencia de velocidad / banda TP-C", "independence": "N2/I1/M1"},
        implementation={"source": "motors/bldc/bldc_motor.hpp; test_motors", "output": "FamilyRuntime"},
        conditions=["C1"], notes="BLDC trapezoidal a 600 rpm."))

    # 05-03 PMSM SPM q current at no load: iq = (B w)/(1.5 p lambda).
    s = raw["pmsm/spm"]["final"]
    w = float(s["speed_rpm"]) * 2*math.pi/60
    iq_ref = (1e-5*w) / (1.5*2*0.05)
    iq = float(s["q_current_a"])
    c = combined_error(iq, iq_ref, 1e-4, 1e-2)
    results.append(record("IVV-05-03", "05", "C" if c["pass"] else "NC-B",
        metrics={"iq": iq, "iq_ref": iq_ref, "E": c["E"], "speed_rpm": float(s["speed_rpm"])},
        tolerance={"profile": "P4", "atol": 1e-4, "rtol": 1e-2},
        comparator={"tool": "par de fricción / ecuación PMSM", "independence": "N2/I1/M1"},
        implementation={"source": "motors/pmsm/pmsm_motor.hpp; test_motors", "output": "FamilyRuntime"},
        conditions=["C1"], notes="SPM sin carga; iq compensa fricción."))

    # 05-04 induction speed tracking.
    s = raw["induction/squirrel_cage"]["final"]
    c = combined_error(float(s["speed_rpm"]), 500.0, 0.005, 5e-2)
    results.append(record("IVV-05-04", "05", "C" if c["pass"] else "NC-B",
        metrics={"speed_rpm": float(s["speed_rpm"]), "reference_rpm": 500.0, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.005, "rtol": 5e-2},
        comparator={"tool": "referencia de velocidad / banda TP-C", "independence": "N2/I1/M1"},
        implementation={"source": "motors/induction/induction_motor.hpp; test_motors", "output": "FamilyRuntime"},
        conditions=["C1"], notes="Inducción jaula a 500 rpm."))

    # 05-05 synchronous field current: If = Vf/Rf = 1.0 A.
    s = raw["synchronous/cylindrical"]["final"]
    If = float(s["field_current_a"])
    c = combined_error(If, 1.0, 0.01, 1e-2)
    results.append(record("IVV-05-05", "05", "C" if c["pass"] else "NC-B",
        metrics={"field_current_a": If, "reference_a": 1.0, "E": c["E"]},
        tolerance={"profile": "P4", "atol": 0.01, "rtol": 1e-2},
        comparator={"tool": "Vf/Rf / referencia de campo", "independence": "N2/I1/M1"},
        implementation={"source": "motors/synchronous/synchronous_motor.hpp; test_motors", "output": "FamilyRuntime"},
        conditions=["C1"], notes="Síncrona cilíndrica a 500 rpm."))

    # 05-06 stepper position over a 3 s ramp: average speed 60 rpm.
    s = raw["stepper/hybrid"]["final"]
    pos = float(s["position_rad"])
    pos_ref = 60.0 * 2*math.pi/60 * 3.0
    c = combined_error(pos, pos_ref, 0.05, 5e-2)
    results.append(record("IVV-05-06", "05", "C" if c["pass"] else "NC-B",
        metrics={"position_rad": pos, "position_ref_rad": pos_ref, "E": c["E"], "speed_rpm": float(s["speed_rpm"])},
        tolerance={"profile": "P5", "atol": 0.05, "rtol": 5e-2},
        comparator={"tool": "cinemática de rampa 60 rpm / 3 s", "independence": "N2/I1/M1"},
        implementation={"source": "motors/stepper/stepper_motor.hpp; test_motors", "output": "FamilyRuntime"},
        conditions=["C1", "C3"], notes="Posición media compatible con 60 rpm; la velocidad reportada se evalúa en 06-01."))

    # 05-07 SRM speed tracking.
    s = raw["srm/analytic_map"]["final"]
    c = combined_error(float(s["speed_rpm"]), 90.0, 0.005, 5e-2)
    results.append(record("IVV-05-07", "05", "C" if c["pass"] else "NC-B",
        metrics={"speed_rpm": float(s["speed_rpm"]), "reference_rpm": 90.0, "E": c["E"]},
        tolerance={"profile": "P5", "atol": 0.005, "rtol": 5e-2},
        comparator={"tool": "referencia de velocidad / banda TP-C", "independence": "N2/I1/M1"},
        implementation={"source": "motors/srm/srm_motor.hpp; test_motors", "output": "FamilyRuntime"},
        conditions=["C1"], notes="SRM con mapa analítico a 90 rpm."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:140]] for r in results]
    return results, "# CC-IVV-05 — Modelos electromagnéticos\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    res, rep = w05()
    print(write_wave("05", res, rep))
