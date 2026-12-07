"""Measure the nine R-ING-01 reports individually (generation + CSV/PDF).

Local, in-memory harness. It reuses the canonical B40 engine used by the API.
"""

from __future__ import annotations

import json
import statistics
import sys
import time
from pathlib import Path
from threading import RLock
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "api"), str(ROOT / "api" / "tests")]

from engineering_service import EngineeringService
from history_store import InMemoryHistoryStore
from report_engine import ENGINEERING_REPORT_TYPES
from report_export import export_bytes
from test_engineering_applications import payload as application_payload
from test_engineering_commissioning import case as commissioning_case, protocol as commissioning_protocol
from test_engineering_projects import project_document, references
from test_engineering_sequences import payload as sequence_payload
from test_engineering_sizing import inputs as sizing_inputs, study as sizing_study
from test_engineering_tuning import algorithm, experiment, plant, study as tuning_study

BUDGET_MS = 30_000.0
ITERATIONS = 10


def p95(values: list[float]) -> float:
    ordered = sorted(values)
    return ordered[min(len(ordered) - 1, int(round((len(ordered) - 1) * 0.95)))]


def measure(operation) -> dict:
    samples = []
    for _ in range(ITERATIONS):
        start = time.perf_counter()
        operation()
        samples.append((time.perf_counter() - start) * 1000)
    return {
        "iterations": ITERATIONS,
        "p50_ms": round(statistics.median(samples), 3),
        "p95_ms": round(p95(samples), 3),
        "max_ms": round(max(samples), 3),
        "budget_ms": BUDGET_MS,
    }


service = EngineeringService(None)
service.runtime = SimpleNamespace(history_store=InMemoryHistoryStore(), lock=RLock())
service.create_project(project_document(), actor="bench", role="admin", references=references())
service.create_sizing(sizing_study(), sizing_inputs(), actor="bench", role="admin")
service.create_application(application_payload("conveyor"), actor="bench", role="admin")
service.create_tuning(
    {"study": tuning_study(), "plant_model": plant(), "experiment": experiment(), "algorithm": algorithm()},
    actor="bench", role="admin",
)
service.create_sequence(sequence_payload(), actor="bench", role="admin")
commissioning = commissioning_protocol()
commissioning["protocol_id"] = "prt-bench-reports"
service.create_commissioning(
    {"protocol": commissioning, "preconditions": [{"kind": "project", "record_id": "prj-line-1"}],
     "cases": [commissioning_case()]},
    actor="bench", role="admin",
)

report_rows = []
for report_type, title in ENGINEERING_REPORT_TYPES.items():
    preview = measure(lambda rt=report_type: service.engineering_report_preview(
        "prj-line-1", report_type=rt, actor="bench", role="admin"))
    generated_holder = {}

    def generate(rt=report_type):
        generated_holder["result"] = service.engineering_report(
            "prj-line-1", report_type=rt, actor="bench", role="admin")

    generate_measure = measure(generate)
    document = generated_holder["result"]["report"]
    csv_measure = measure(lambda doc=document: export_bytes(doc, "csv"))
    pdf_measure = measure(lambda doc=document: export_bytes(doc, "pdf"))
    report_rows.append({
        "report_type": report_type,
        "title": title,
        "sections": len(document["sections"]),
        "tables": sum(len(section.get("tables", [])) for section in document["sections"]),
        "content_bytes": len(json.dumps(document, ensure_ascii=False).encode("utf-8")),
        "preview": preview,
        "generate": generate_measure,
        "csv": csv_measure,
        "pdf": pdf_measure,
    })

output = {
    "generated_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
    "environment": "local macOS, single run, in-memory B40 engine and history store",
    "reports": report_rows,
}
(ROOT / "validation" / "engineering_reports_p95.json").write_text(json.dumps(output, indent=2))

lines = [
    "# Presupuestos de los nueve informes R-ING-01",
    "",
    "**Fecha:** 2026-12-06 · **Método:** 10 repeticiones por operación; p95 por rango más cercano; motor B40 y almacén en memoria; entorno local. No sustituye una prueba de producción.",
    "",
    "| Informe | Secciones | Tablas | Vista previa p95 (ms) | Generación p95 (ms) | CSV p95 (ms) | PDF p95 (ms) | Presupuesto (ms) |",
    "|---|---:|---:|---:|---:|---:|---:|---:|",
]
for row in report_rows:
    lines.append(
        f"| {row['title']} | {row['sections']} | {row['tables']} | "
        f"{row['preview']['p95_ms']} | {row['generate']['p95_ms']} | "
        f"{row['csv']['p95_ms']} | {row['pdf']['p95_ms']} | {BUDGET_MS:.0f} |"
    )
lines += [
    "",
    "Los resultados completos están en `validation/engineering_reports_p95.json`.",
    "La generación incluye el almacenamiento en el historial en memoria; la persistencia PostgreSQL se verifica en `api/tests/test_engineering_postgres.py`.",
]
(ROOT / "docs" / "05-validacion" / "presupuestos-informes-ingenieria.md").write_text("\n".join(lines) + "\n")
print(json.dumps(output, indent=2))
