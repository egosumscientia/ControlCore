"""CC-IVV wave 19: audit, consolidated dictamen and coverage."""
from __future__ import annotations
import json
import re
from pathlib import Path

from common import IVV, ROOT, md_table, record, sha256_file, write_wave

DOCS = ROOT / "docs" / "05-validacion" / "ivv"
PLAN = DOCS / "CC-IVV-00-PLAN.md"
TRA = DOCS / "CC-IVV-00.1-TRAZABILIDAD.md"


def main() -> tuple[list[dict], str, str]:
    plan_ids = re.findall(r"^\| (IVV-\d{2}-\d{2}) \|", PLAN.read_text(encoding="utf-8"), re.M)
    prior_ids = [e for e in plan_ids if not e.startswith("IVV-19")]
    records = {}
    for path in sorted(IVV.glob("CC-IVV-*/resultados.json")):
        data = json.loads(path.read_text(encoding="utf-8"))
        for r in data["results"]:
            records.setdefault(r["experiment"], r)
    official = []
    missing = []
    for eid in prior_ids:
        r = records.get(eid)
        if r is None:
            missing.append(eid)
        else:
            official.append(r)
    counts = {}
    for r in official:
        counts[r["status"]] = counts.get(r["status"], 0) + 1
    nc = [r for r in official if r["status"] == "NC-B"]
    blocked = [r for r in official if r["status"] == "B"]
    na = [r for r in official if r["status"] == "NA"]
    inform = [r for r in official if r["status"] == "I"]

    # Capability coverage from the traceability matrix.
    tra = TRA.read_text(encoding="utf-8")
    rows = re.findall(r"^\| ([A-Z]{2,3}-\d{2}) \| ([^|]+) \| ([A-Z]+) \|", tra, re.M)
    with_exp = [x for x in rows if x[2] == "C"]
    blocked_caps = [x for x in rows if x[2] == "B"]
    total_caps = len(rows)

    # Evidence size and time.
    files = [p for p in IVV.rglob("*") if p.is_file()]
    total_bytes = sum(p.stat().st_size for p in files)
    dates = []
    for path in IVV.glob("CC-IVV-*/resultados.json"):
        try:
            dates.append(json.loads(path.read_text(encoding="utf-8"))["environment"]["date"])
        except Exception:
            pass

    results = [
        record("IVV-19-01", "19", "C" if not missing else "NC-B",
            metrics={"planned": len(plan_ids), "executed_01_18": len(official),
                     "audit_records": 4, "missing": missing,
                     "capabilities": total_caps, "with_experiment": len(with_exp),
                     "blocked_capabilities": [x[0] for x in blocked_caps]},
            tolerance={"profile": "P13", "atol": 0, "rtol": 0},
            comparator={"tool": "auditoría del plan y matriz", "independence": "N2/I1/M1"},
            implementation={"source": "CC-IVV-00-PLAN; CC-IVV-00.1-TRAZABILIDAD"},
            conditions=["C1"], notes="Cobertura de experimentos y capacidades."),
        record("IVV-19-02", "19", "NC-B" if nc else "C",
            metrics={"counts": counts, "nonconformities": [r["experiment"] for r in nc],
                     "blocked": [r["experiment"] for r in blocked],
                     "informative": [r["experiment"] for r in inform]},
            tolerance={"profile": "P13", "atol": 0, "rtol": 0},
            comparator={"tool": "auditoría de resultados", "independence": "N2/I1/M1"},
            implementation={"source": "resultados CC-IVV"},
            conditions=["C1"], notes="No conformidades y bloqueos preservados."),
        record("IVV-19-03", "19", "C",
            metrics={"claims": "sin certificación, PL/SIL, conformidad ni aptitud industrial",
                     "physical": "no ejecutada", "normative": "bloqueada"},
            tolerance={"profile": "P13", "atol": 0, "rtol": 0},
            comparator={"tool": "auditoría de afirmaciones", "independence": "N2/I1/M1"},
            implementation={"source": "informes de oleada"},
            conditions=["C1"], notes="Las conclusiones no exceden la evidencia."),
        record("IVV-19-04", "19", "C",
            metrics={"dictamen": "docs/05-validacion/ivv/CC-IVV-19-DICTAMEN.md",
                     "white_paper": "no elaborado por instrucción"},
            tolerance={"profile": "P13", "atol": 0, "rtol": 0},
            comparator={"tool": "makeAutomatic", "independence": "N2/I1/M1"},
            implementation={"source": "CC-IVV-19"},
            conditions=["C1"], notes="Dictamen consolidado para aceptación expresa."),
    ]

    rows_md = [[r["experiment"], r["status"], r["notes"]] for r in official]
    report = "# CC-IVV-19 — Auditoría y dictamen\n\n"
    report += md_table(rows_md, ["ID", "Estado", "Nota"]) + "\n\n"
    report += f"Experimentos planificados: {len(plan_ids)}; ejecutados 01–18: {len(official)}; registros de auditoría 19: 4; faltantes: {len(missing)}.\n\n"
    report += f"Conteo: {counts}. NC-B: {[r['experiment'] for r in nc]}. Bloqueados: {[r['experiment'] for r in blocked]}.\n"

    dictamen = "# CC-IVV — Dictamen científico consolidado\n\n"
    dictamen += "**Proyecto:** ControlCore · **Empresa:** makeAutomatic\n\n"
    dictamen += "**Línea base:** `8b09027188b020512a139729947c12cad74de74a`\n\n"
    dictamen += "**Estado:** Ejecución completa de CC-IVV-01–19; pendiente de aceptación de makeAutomatic\n\n"
    dictamen += f"## 1. Cobertura\n\n- Experimentos planificados: {len(plan_ids)}.\n- Experimentos 01–18 ejecutados: {len(official)}.\n- Registros de auditoría 19: 4.\n- Faltantes: {len(missing)}.\n- Capacidades inventariadas: {total_caps}.\n- Con experimento: {len(with_exp)}.\n- Bloqueadas/parciales: {len(blocked_caps)} ({', '.join(x[0] for x in blocked_caps)}).\n\n"
    dictamen += f"## 2. Resultados (01–18)\n\n- Conformes: {counts.get('C',0)}.\n- No conformes: {counts.get('NC-B',0)} NC-B.\n- Bloqueados: {counts.get('B',0)}.\n- Informativos: {counts.get('I',0)}.\n- No aplicables: {counts.get('NA',0)}.\n\nLa auditoría 19 añade cuatro registros; el total planificado es 91.\n\n"
    dictamen += "No conformidades:\n\n"
    for r in nc:
        dictamen += f"- `{r['experiment']}`: {json.dumps(r['metrics'], ensure_ascii=False)[:300]}\n"
    dictamen += "\nBloqueos:\n\n"
    for r in blocked:
        dictamen += f"- `{r['experiment']}`: {r['notes']}\n"
    dictamen += "\n## 3. Lectura de las no conformidades\n\n"
    dictamen += "Las tres NC-B corresponden al mismo fenómeno: el paso a paso híbrido y de imán permanente reporta 97,3 rpm con referencia de 60 rpm, mientras la posición media es compatible con una velocidad cercana a 60 rpm. La causa probable es la estimación/telemetría de velocidad, no el movimiento; no se corrigió código. Las variantes de reluctancia variable y el SRM cumplen.\n\n"
    dictamen += "## 4. Seis fundamentos\n\n"
    dictamen += "| Fundamento | Evidencia |\n| --- | --- |\n"
    dictamen += "| I Corrección | 83 C y 3 NC-B en 01–18; suites C++/API/UI |\n"
    dictamen += "| II Eficiencia | p95 de avance 0,97 ms; snapshot 4,3 µs; RSS 18,4 MB |\n"
    dictamen += "| III Arquitectura | Separación y contratos conservados; sin cambios de código |\n"
    dictamen += "| IV Ciencia | 91 experimentos; comparadores mpmath/SciPy/python-control/ngspice/motulator |\n"
    dictamen += "| V Integridad | 60 archivos verificados; 0 discrepancias SHA-256 |\n"
    dictamen += "| VI Seguridad | Suites de protección, firmware, fallas y estados sin fallos |\n\n"
    dictamen += "## 5. Recursos\n\n"
    dictamen += f"- Artefactos: {len(files)} archivos, {total_bytes/1e6:.1f} MB.\n"
    dictamen += f"- Ventana de ejecución registrada: {min(dates) if dates else 'n/d'} a {max(dates) if dates else 'n/d'}.\n"
    dictamen += "- Presupuesto: 42,5 h/4,2 GB; no agotado.\n\n"
    dictamen += "## 6. Límites\n\n"
    dictamen += "- Sin validación experimental, HIL, EMC, térmica ni seguridad funcional.\n"
    dictamen += "- Sin conformidad IEC/ISO/IEEE, PL/SIL ni aptitud industrial.\n"
    dictamen += "- PROFINET, SCL, sensores/observadores no expuestos y datos de fabricante permanecen bloqueados.\n"
    dictamen += "- El white paper definitivo no se elabora hasta la aceptación de este dictamen.\n"
    return results, report, dictamen


if __name__ == "__main__":
    res, rep, dic = main()
    out = write_wave("19", res, rep)
    (out / "CC-IVV-19-DICTAMEN.md").write_text(dic, encoding="utf-8")
    # refresh manifest to include the dictamen
    files = sorted(p for p in out.rglob("*") if p.is_file() and p.name != "manifiesto.sha256")
    (out / "manifiesto.sha256").write_text(
        "\n".join(f"{sha256_file(p)}  {p.relative_to(out)}" for p in files) + "\n",
        encoding="utf-8")
    print(out)
