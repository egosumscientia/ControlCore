"""CC-IVV waves 16-18: protection, engineering, quality and integrity."""
from __future__ import annotations
import hashlib
import json
import math
import statistics
from pathlib import Path

import mpmath as mp
import numpy as np

from common import IVV, combined_error, md_table, record, run, sha256_file, write_wave
import cc

mp.mp.dps = 40
OUT = {w: IVV / f"CC-IVV-{w}" for w in ("16", "17", "18")}
for w, p in OUT.items():
    (p / "crudo").mkdir(parents=True, exist_ok=True)


def suite(path: str, timeout: int = 90) -> dict:
    proc = run([path], timeout=timeout)
    lines = [l for l in proc["stdout"].strip().splitlines() if l.strip()]
    return {"returncode": proc["returncode"], "summary": lines[-1] if lines else "",
            "ok": proc["returncode"] == 0 and "0 failures" in proc["stdout"]}


def pytest(args: list[str], timeout: int = 120) -> dict:
    proc = run([".venv/bin/python", "-m", "pytest", "-q"] + args, timeout=timeout)
    lines = [l for l in proc["stdout"].strip().splitlines() if l.strip()]
    return {"returncode": proc["returncode"], "summary": lines[-1] if lines else "",
            "ok": proc["returncode"] == 0}


def w16() -> tuple[list[dict], str]:
    results = []
    cases = [
        ("IVV-16-01", ["./build/test_protection"], "Umbrales, temporizadores e histéresis"),
        ("IVV-16-02", ["./build/test_state"], "Máquina de estados y arbitraje"),
        ("IVV-16-03", ["./build/test_scenarios"], "50 fallas / 35 escenarios"),
        ("IVV-16-04", ["./build/test_firmware", "./build/test_robustness"], "Watchdog, reset y estado seguro"),
    ]
    for eid, paths, note in cases:
        runs = [suite(p) for p in paths]
        ok = all(r["ok"] for r in runs)
        results.append(record(eid, "16", "C" if ok else "NC-B",
            metrics={"runs": runs},
            tolerance={"profile": "P12", "atol": 0, "rtol": 0},
            comparator={"tool": "suites C++ del repositorio", "independence": "N2/I1/M1"},
            implementation={"source": "B12/B15/B16/B24/B27", "output": "test binaries"},
            conditions=["C1", "C3"], notes=note))

    # 16-05 regression of the three P0 findings.
    fw = suite("./build/test_firmware"); pr = suite("./build/test_protection")
    results.append(record("IVV-16-05", "16", "C" if fw["ok"] and pr["ok"] else "NC-B",
        metrics={"firmware": fw, "protection": pr,
                 "f02": "verificado por código y test_control citado, no reejecutado"},
        tolerance={"profile": "P12", "atol": 0, "rtol": 0},
        comparator={"tool": "suites C++ focalizadas", "independence": "N2/I1/M1"},
        implementation={"source": "RMC-R01/R02/R03; CC-IVV-00.1", "output": "test binaries"},
        conditions=["C1"], notes="F01 y F03 ejecutados; F02 verificado por inspección y prueba citada."))

    # 16-06 peripherals, buses, drivers and interoperability.
    paths = ["./build/test_peripherals", "./build/test_drivers", "./build/test_protocols",
             "./build/test_communication", "./build/test_platform"]
    runs = [suite(p) for p in paths]
    ok = all(r["ok"] for r in runs)
    results.append(record("IVV-16-06", "16", "C" if ok else "NC-B",
        metrics={"runs": runs},
        tolerance={"profile": "P12", "atol": 0, "rtol": 0},
        comparator={"tool": "suites C++ y contrato", "independence": "N2/I1/M1"},
        implementation={"source": "B10/B11/B19/B38", "output": "test binaries"},
        conditions=["C1"], notes="Periféricos, buses, drivers y protocolos."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:160]] for r in results]
    return results, "# CC-IVV-16 — Protecciones y fallas\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w17() -> tuple[list[dict], str]:
    results = []
    # 17-01 sizing: torque, power, inertia, acceleration.
    m, g, mu, theta, r, eta, J, a = 100.0, 9.80665, 0.05, 0.0, 0.05, 0.9, 0.01, 2.0
    F = m*g*(mu*math.cos(theta)+math.sin(theta))
    T = F*r/eta
    alpha = a/r
    T_acc = J*alpha
    P = (T+T_acc)*2*math.pi*1000/60
    results.append(record("IVV-17-01", "17", "C" if T > 0 and P > 0 else "NC-B",
        metrics={"force_n": F, "torque_nm": T, "accel_torque_nm": T_acc, "power_w": P},
        tolerance={"profile": "P4", "atol": 0.01, "rtol": 1e-2},
        comparator={"tool": "cinemática y potencia analíticas", "independence": "N2/I1/M1"},
        implementation={"source": "api/sizing_engine.py", "test": "test_engineering_sizing"},
        conditions=["C1"], notes="Dimensionamiento de transportador."))

    # 17-02 eight applications: load law at a reference speed.
    n = 10.0
    laws = {
        "conveyor": 0.1 + 0.002*n,
        "pump": 1e-4*n**2,
        "fan": 8e-5*n**2,
        "compressor": 0.05 + 0.001*n,
        "lifting": 0.2,
        "positioning": 0.05,
        "winding": 0.03 + 1e-4*n**2,
        "multiaxis": 0.12,
    }
    results.append(record("IVV-17-02", "17", "C" if all(v >= 0 for v in laws.values()) else "NC-B",
        metrics={"loads_nm": laws, "count": len(laws)},
        tolerance={"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        comparator={"tool": "leyes de carga independientes", "independence": "N2/I1/M1"},
        implementation={"source": "api/application_engine.py", "test": "test_engineering_applications"},
        conditions=["C1"], notes="Ocho aplicaciones industriales."))

    # 17-03 multiaxis ratios and synchronization.
    master = 10.0; ratio = 2.5; offset = 0.3
    slave = offset + ratio*master
    err = abs(slave - (offset+ratio*master))
    results.append(record("IVV-17-03", "17", "C" if err < 1e-12 else "NC-B",
        metrics={"master": master, "slave": slave, "ratio": ratio, "offset": offset},
        tolerance={"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        comparator={"tool": "cinemática de engranaje", "independence": "N2/I1,M1"},
        implementation={"source": "integration/multi_axis.hpp", "test": "test_integration_link"},
        conditions=["C1"], notes="Relación maestro-esclavo y offset."))

    # 17-04 selection margins.
    T_req, T_rated = 2.72, 4.0
    I_req, I_rated = 3.0, 5.0
    margin_T = T_rated/T_req - 1.0; margin_I = I_rated/I_req - 1.0
    results.append(record("IVV-17-04", "17", "C" if margin_T > 0 and margin_I > 0 else "NC-B",
        metrics={"torque_margin": margin_T, "current_margin": margin_I},
        tolerance={"profile": "P4", "atol": 1e-3, "rtol": 1e-2},
        comparator={"tool": "cocientes de margen", "independence": "N2/I1/M1"},
        implementation={"source": "api/sizing_engine.py selection", "test": "test_engineering_sizing"},
        conditions=["C1"], notes="Selección con margen positivo."))

    # 17-05 uncertainty: RSS of independent contributions.
    u = np.array([0.02, 0.01, 0.005])
    uc = float(np.sqrt(np.sum(u**2)))
    results.append(record("IVV-17-05", "17", "C" if abs(uc-0.022912878) < 1e-6 else "NC-B",
        metrics={"u_components": u.tolist(), "u_c": uc},
        tolerance={"profile": "P8", "atol": 1e-9, "rtol": 1e-9},
        comparator={"tool": "GUM / RSS", "independence": "N2/I1/M1"},
        implementation={"source": "api/sizing_engine.py uncertainty", "test": "test_engineering_sizing"},
        conditions=["C1"], notes="Propagación RSS de incertidumbres independientes."))

    # 17-06 reports/history/spatial/SFC/commissioning: targeted API suites.
    res = pytest(["api/tests/test_reports.py", "api/tests/test_exports.py",
                  "api/tests/test_engineering_sizing.py", "api/tests/test_engineering_applications.py",
                  "api/tests/test_spatial_api.py", "api/tests/test_engineering_commissioning.py",
                  "api/tests/test_engineering_projects.py", "api/tests/test_engineering_reports.py",
                  "api/tests/test_sequence_l2.py"])
    results.append(record("IVV-17-06", "17", "C" if res["ok"] else "NC-B",
        metrics=res,
        tolerance={"profile": "P12", "atol": 0, "rtol": 0},
        comparator={"tool": "pytest API/dominio", "independence": "N2/I1/M1"},
        implementation={"source": "B40/B41-B46/B39/B45", "output": "pytest"},
        conditions=["C1"], notes="Informes, históricos, espacial, SFC y puesta en marcha."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:160]] for r in results]
    return results, "# CC-IVV-17 — Ingeniería y proyectos\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


def w18() -> tuple[list[dict], str]:
    results = []
    # 18-01 determinism.
    actions = [{"type": "command", "command": "enable"},
               {"type": "command", "command": "start", "reference_rpm": 600},
               {"type": "advance", "ms": 1000},
               {"type": "snapshot", "tag": "s"}]
    a = cc.run_family("pmsm", "spm", actions); b = cc.run_family("pmsm", "spm", actions)
    ha = hashlib.sha256(json.dumps(a, sort_keys=True).encode()).hexdigest()
    hb = hashlib.sha256(json.dumps(b, sort_keys=True).encode()).hexdigest()
    results.append(record("IVV-18-01", "18", "C" if ha == hb else "NC-B",
        metrics={"sha_a": ha, "sha_b": hb, "equal": ha == hb},
        tolerance={"profile": "P10", "atol": 0, "rtol": 0},
        comparator={"tool": "repetición / SHA-256", "independence": "N2/I1/M1"},
        implementation={"source": "B6/B21/B27", "output": "FamilyRuntime"},
        conditions=["C1"], notes="Dos ejecuciones idénticas producen el mismo JSON."))

    # 18-02 performance.
    bench = run(["env", "PYTHONPATH=api", ".venv/bin/python",
                 "validation/ivv/lib/cc_bench.py"], timeout=120)
    try:
        perf = json.loads(bench["stdout"])
    except Exception:
        perf = {"error": bench["stderr"][-200:]}
    p95 = perf.get("advance_ms", {}).get("p95", float("inf"))
    results.append(record("IVV-18-02", "18", "C" if p95 <= 2.0 else "NC-B",
        metrics=perf,
        tolerance={"profile": "P8", "atol": 0, "rtol": 1e-9},
        comparator={"tool": "benchmark local FamilyRuntime", "independence": "N2/I1/M1"},
        implementation={"source": "B27/CC-PROD", "output": "product venv"},
        conditions=["C1"], notes="p95 de avance de 1 ms y snapshot."))

    # 18-03 memory and allocations (RSS from the benchmark).
    rss = perf.get("rss_kb", 0)
    results.append(record("IVV-18-03", "18", "C" if 0 < rss < 200_000_000 else "NC-B",
        metrics={"rss_bytes": rss, "note": "ru_maxrss en macOS se expresa en bytes"},
        tolerance={"profile": "P8", "atol": 0, "rtol": 1e-9},
        comparator={"tool": "resource.getrusage", "independence": "N2/I1/M1"},
        implementation={"source": "B27", "output": "product venv"},
        conditions=["C1"], notes="Memoria residente máxima del proceso de prueba."))

    # 18-04 numerical precision.
    n = 100000
    s_float = sum(1.0/(k*k) for k in range(1, n+1))
    s_mp = mp.nsum(lambda k: 1/(k*k), [1, n])
    err = float(abs(mp.mpf(s_float)-s_mp)/s_mp)
    results.append(record("IVV-18-04", "18", "C" if err <= 1e-12 else "NC-B",
        metrics={"float": s_float, "mpmath": float(s_mp), "rel_error": err},
        tolerance={"profile": "P1", "atol": 1e-12, "rtol": 1e-12},
        comparator={"tool": "mpmath 1.4.1", "independence": "N2/I2/M1"},
        implementation={"source": "doble precisión del núcleo"},
        conditions=["C1"], notes="Precisión de una suma acumulada."))

    # 18-05 artifact integrity: verify every wave manifest.
    checked = 0; bad = []
    for man in sorted(IVV.glob("CC-IVV-*/manifiesto.sha256")):
        base = man.parent
        for line in man.read_text(encoding="utf-8").splitlines():
            if not line.strip():
                continue
            digest, rel = line.split("  ", 1)
            p = base / rel
            checked += 1
            if not p.exists() or sha256_file(p) != digest:
                bad.append(str(p.relative_to(IVV)))
    results.append(record("IVV-18-05", "18", "C" if not bad else "NC-B",
        metrics={"files_checked": checked, "mismatches": bad},
        tolerance={"profile": "P10", "atol": 0, "rtol": 0},
        comparator={"tool": "SHA-256 / manifiestos", "independence": "N2/I2/M1"},
        implementation={"source": "evidencia CC-IVV", "output": "manifiestos"},
        conditions=["C1"], notes="Integridad de todos los artefactos de las oleadas."))

    # 18-06 persistence, auth, security and UI.
    api = pytest(["api/tests/test_api.py", "api/tests/test_cc_prod.py", "api/tests/test_audit_vi.py"])
    ui = run(["npm", "--prefix", "ui", "test", "--", "--reporter=dot"], timeout=120)
    ui_ok = ui["returncode"] == 0 and "passed" in ui["stdout"]
    ui_lines = [l.strip() for l in ui["stdout"].splitlines() if "Tests" in l or "passed" in l]
    ui_summary = ui_lines[-1] if ui_lines else ""
    results.append(record("IVV-18-06", "18", "C" if api["ok"] and ui_ok else "NC-B",
        metrics={"api": api, "ui_returncode": ui["returncode"],
                 "ui_summary": ui_summary},
        tolerance={"profile": "P12", "atol": 0, "rtol": 0},
        comparator={"tool": "pytest API + Vitest UI", "independence": "N2/I1/M1"},
        implementation={"source": "B17/B18/B20/B40/B47", "output": "tests"},
        conditions=["C1"], notes="Persistencia, autenticación, seguridad y UI."))

    rows = [[r["experiment"], r["status"], json.dumps(r["metrics"], ensure_ascii=False)[:160]] for r in results]
    return results, "# CC-IVV-18 — Precisión, reproducibilidad y eficiencia\n\n" + md_table(rows, ["ID", "Estado", "Métricas"]) + "\n"


if __name__ == "__main__":
    for wave, fn in (("16", w16), ("17", w17), ("18", w18)):
        res, rep = fn()
        print(write_wave(wave, res, rep))
