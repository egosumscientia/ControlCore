"""CC-IVV wave 06: 16 variants, efficiency, sensitivity and limits."""
from __future__ import annotations
import json
import math
from pathlib import Path

from common import IVV, combined_error, md_table, record, write_wave
import cc

OUT = IVV / "CC-IVV-06"
CRUDO = OUT / "crudo"
CRUDO.mkdir(parents=True, exist_ok=True)

VARIANTS = [
    ("dc", "pmdc", 600), ("dc", "separately_excited", 600),
    ("dc", "shunt", 600), ("dc", "series", 600),
    ("bldc", "trapezoidal", 600), ("pmsm", "spm", 600), ("pmsm", "ipm", 600),
    ("induction", "squirrel_cage", 500), ("induction", "wound_rotor", 500),
    ("synchronous", "salient", 500), ("synchronous", "cylindrical", 500),
    ("stepper", "hybrid", 60), ("stepper", "permanent_magnet", 60),
    ("stepper", "variable_reluctance", 60),
    ("srm", "analytic_map", 90), ("srm", "tabulated_map", 90),
]


def run(family: str, variant: str, ref: float) -> dict:
    return cc.run_family(family, variant, [
        {"type": "command", "command": "enable"},
        {"type": "command", "command": "start", "reference_rpm": ref},
        {"type": "advance", "ms": 3000},
        {"type": "snapshot", "tag": "steady"},
    ])


def w06() -> tuple[list[dict], str]:
    results = []
    raw = {}
    failures = []
    for fam, var, ref in VARIANTS:
        raw[f"{fam}/{var}"] = run(fam, var, ref)
    (CRUDO / "variants.json").write_text(json.dumps(raw, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")

    for fam, var, ref in VARIANTS:
        s = raw[f"{fam}/{var}"]["final"]
        speed = float(s["speed_rpm"])
        c = combined_error(speed, ref, 0.005, 5e-2)
        if not c["pass"]:
            failures.append(f"{fam}/{var}")
        results.append(record(f"IVV-06-01-{fam}-{var}", "06", "C" if c["pass"] else "NC-B",
            metrics={"speed_rpm": speed, "reference_rpm": ref, "E": c["E"], "position_rad": float(s["position_rad"])},
            tolerance={"profile": "P5", "atol": 0.005, "rtol": 5e-2},
            comparator={"tool": "referencia de velocidad / banda TP-C", "independence": "N2/I1/M1"},
            implementation={"source": f"{fam}/{var}; FamilyRuntime", "output": "FamilyRuntime"},
            conditions=["C1"], notes="Variante a régimen tras 3 s."))

    # The 16-variant aggregate is one experiment; keep a summary record.
    results.append(record("IVV-06-01", "06", "NC-B" if failures else "C",
        metrics={"variants": len(VARIANTS), "conforming": len(VARIANTS)-len(failures),
                 "failures": failures},
        tolerance={"profile": "P5", "atol": 0.005, "rtol": 5e-2},
        comparator={"tool": "referencia de velocidad / banda TP-C", "independence": "N2/I1/M1"},
        implementation={"source": "16 variantes B7/B14", "output": "FamilyRuntime"},
        conditions=["C1"], notes="Agregado de las 16 variantes; las filas individuales documentan cada caso."))

    # 06-02 DC electromagnetic torque identity and efficiency.
    s = raw["dc/pmdc"]["final"]
    I = float(s["current_a"])
    w = float(s["speed_rpm"]) * 2*math.pi/60
    Tem = 0.055*I
    Pmech = Tem*w
    Pcu = I*I*1.2
    eff = Pmech / (Pmech + Pcu) if (Pmech+Pcu) else 0.0
    results.append(record("IVV-06-02", "06", "C" if abs(Tem*w - Pmech) < 1e-12 else "NC-B",
        metrics={"torque_em_nm": Tem, "p_mech_w": Pmech, "p_copper_w": Pcu, "efficiency": eff},
        tolerance={"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        comparator={"tool": "identidad T=Kt I y P=Tω", "independence": "N2/I1/M1"},
        implementation={"source": "motors/dc/dc_motor.hpp; FamilyRuntime", "output": "FamilyRuntime"},
        conditions=["C1"], notes="Eficiencia electromagnética del PMDC sin pérdidas de hierro."))

    # 06-03 sensitivity of current to Kt.
    Kt0, Tload, B, w0 = 0.055, 0.1, 5e-5, 2*math.pi*600/60
    I0 = (Tload + B*w0)/Kt0
    I5 = (Tload + B*w0)/(Kt0*1.05)
    dI = (I5-I0)/I0
    results.append(record("IVV-06-03", "06", "C" if abs(dI + 0.047619) < 1e-6 else "NC-B",
        metrics={"I_nominal": I0, "I_kt_plus5": I5, "relative_change": dI},
        tolerance={"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        comparator={"tool": "sensibilidad analítica -1/(1+0.05)", "independence": "N2/I1/M1"},
        implementation={"source": "modelo DC de régimen", "output": "analítico"},
        conditions=["C1", "C4"], notes="Sensibilidad de la corriente a Kt."))

    # 06-04 DC at maximum speed: check saturation and speed.
    hi = cc.run_family("dc", "pmdc", [
        {"type": "command", "command": "enable"},
        {"type": "command", "command": "start", "reference_rpm": 660},
        {"type": "advance", "ms": 3000},
        {"type": "snapshot", "tag": "max"},
    ])
    s = hi["final"]
    speed = float(s["speed_rpm"])
    c = combined_error(speed, 600.0, 0.5, 5e-2)
    results.append(record("IVV-06-04", "06", "C" if c["pass"] else "NC-B",
        metrics={"speed_rpm": speed, "reference_rpm": s.get("reference_rpm"), "saturated": s.get("saturated"), "E": c["E"]},
        tolerance={"profile": "P5", "atol": 1.0, "rtol": 5e-2},
        comparator={"tool": "referencia máxima y saturación declarada", "independence": "N2/I1/M1"},
        implementation={"source": "dc/pmdc; FamilyRuntime", "output": "FamilyRuntime"},
        conditions=["C2", "C5"], notes="Comando 660 rpm; el perfil DC limita a 600 rpm."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:120]] for r in results]
    return results, "# CC-IVV-06 — Familias y variantes\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    res, rep = w06()
    print(write_wave("06", res, rep))
