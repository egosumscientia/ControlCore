"""Phase IX p95 budget harness (documented, reproducible, local)."""

from __future__ import annotations

import json
import statistics
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "api"), str(ROOT / "api" / "tests")]

from application_engine import new_application_document
from commissioning_engine import execute_protocol, new_protocol_document
from engineering_contract import project_bundle, seal_document
from engineering_store import InMemoryEngineeringStore
from engineering_service import EngineeringService
from sequence_engine import compile_sequence, new_sequence_document
from sizing_engine import calculate as sizing_calculate
from test_engineering_applications import payload as application_payload
from test_engineering_commissioning import case as commissioning_case, protocol as commissioning_protocol
from test_engineering_projects import project_document
from test_engineering_sizing import inputs as sizing_inputs
from test_engineering_tuning import algorithm, experiment, plant
from test_engineering_multiaxis import multi_payload
from tuning_engine import identify, tune


def p95(values: list[float]) -> float:
    ordered = sorted(values)
    index = max(0, min(len(ordered) - 1, int(round((len(ordered) - 1) * 0.95))))
    return ordered[index]


def measure(name: str, budget_ms: float, iterations: int, operation) -> dict:
    samples = []
    for _ in range(iterations):
        start = time.perf_counter()
        operation()
        samples.append((time.perf_counter() - start) * 1000)
    return {"name": name, "budget_ms": budget_ms, "iterations": iterations,
            "p50_ms": round(statistics.median(samples), 3), "p95_ms": round(p95(samples), 3),
            "max_ms": round(max(samples), 3)}


results = []
# B41: 1,000 assets and revision save.
service = EngineeringService(None)
counter = {"n": 0}
def b41_create():
    counter["n"] += 1
    document = project_document(assets=1000)
    document["project"]["project_id"] = f"prj-bench-{counter['n']}"
    document["record_id"] = f"prj-bench-{counter['n']}"
    document["scope"]["installation_ids"] = ["inst-01"]
    document["installations"][0]["asset_ids"] = [item["asset_id"] for item in document["assets"]]
    service.create_project(document, actor="bench", role="admin", references={
        "spatial_ids": ["sp:line-1"], "configuration_ids": ["cfg-001"], "scenario_ids": ["scn-001"],
    })
results.append(measure("B41 abrir proyecto 1.000 equipos", 500, 30, b41_create))

project = project_document(assets=100)
project = seal_document({**project, "revision": 1, "record_id": "prj-save", "project": {**project["project"], "project_id": "prj-save"}})
service.create_project(project, actor="bench", role="admin", references={"spatial_ids": ["sp:line-1"], "configuration_ids": ["cfg-001"], "scenario_ids": ["scn-001"]})
save_counter = {"n": 1}
def b41_save():
    head = service.store.get("project", "prj-save")
    save_counter["n"] += 1
    document = project_document(assets=100)
    document["record_id"] = "prj-save"
    document["project"]["project_id"] = "prj-save"
    document["project"]["name"] = f"Guardado {save_counter['n']}"
    service.save_project("prj-save", document, expected_revision=head["revision"], actor="bench", role="admin", references={"spatial_ids": ["sp:line-1"], "configuration_ids": ["cfg-001"], "scenario_ids": ["scn-001"]})
results.append(measure("B41 guardar revisión 100 equipos", 1000, 20, b41_save))

bundle_project = seal_document({
    "schema_version": "controlcore.project/1", "record_id": "prj-bundle", "revision": 1,
    "content_hash": "", "previous_revision": None, "status": "borrador",
    "created_at": "2026-12-06T08:00:00+00:00", "created_by": "bench",
    "approved_by": None, "approved_at": None,
    "project": {"project_id": "prj-bundle", "code": "B", "name": "Bundle", "customer_ref": None, "timezone": "America/Bogota", "description": ""},
    "scope": {"installation_ids": [], "asset_ids": [], "axis_ids": []},
    "installations": [], "assets": [], "configurations": [], "scenarios": [], "documents": [],
    "permissions": [], "traceability": [], "provenance": {}, "integrity": {"algorithm": "SHA-256", "digest": ""},
})
artifacts = [{"record_type": "sizing", "record_id": f"siz-{i}", "revision": 1, "payload": {"blob": "x" * 100_000}} for i in range(500)]
results.append(measure("B41 bundle 50 MB", 10_000, 5, lambda: project_bundle(bundle_project, artifacts)))

# B42
heavy_inputs = sizing_inputs()
heavy_inputs["cycle"]["segments"] = [
    {"duration_s": {"value": "1", "unit": "s", "data_class": "declarado", "source_ref": "bench"},
     "speed_rad_s": {"value": "50", "unit": "rad/s", "data_class": "declarado", "source_ref": "bench"},
     "torque_nm": {"value": "0.1", "unit": "N*m", "data_class": "declarado", "source_ref": "bench"}}
    for _ in range(10_000)
]
results.append(measure("B42 10.000 puntos de ciclo", 2_000, 20, lambda: sizing_calculate(heavy_inputs)))

# B43
application_doc = new_application_document(
    application=application_payload("conveyor")["application"],
    parameters=application_payload("conveyor")["parameters"],
    envelope=application_payload("conveyor")["operating_envelope"],
    simulation_binding=application_payload("conveyor")["simulation_binding"],
    actor="bench",
)
from application_engine import simulate as application_simulate
results.append(measure("B43 validación de aplicación", 100, 100, lambda: new_application_document(
    application=application_payload("conveyor")["application"],
    parameters=application_payload("conveyor")["parameters"],
    envelope=application_payload("conveyor")["operating_envelope"],
    simulation_binding=application_payload("conveyor")["simulation_binding"],
    actor="bench",
)))
results.append(measure("B43 10.000 pasos", 1_000, 20, lambda: application_simulate(application_doc, steps=10_000, dt_s="0.0001", motor_torque_nm="3")))

from application_engine import simulate_multiaxis_core
multi = multi_payload()
multi_document = new_application_document(
    application=multi["application"], parameters=multi["parameters"],
    envelope=multi["operating_envelope"], simulation_binding=multi["simulation_binding"],
    axes=multi["application"].get("axes"), constraints=multi.get("constraints"), actor="bench",
)
results.append(measure("B43 multieje 500 ms acoplado", 60_000, 10, lambda: simulate_multiaxis_core(
    multi_document, master_rpm="100", duration_ms=500, coupling=True, seed=3)))

# B44
samples = []
y = 0.0
for index in range(10_000):
    u = 0.0 if index < 50 else 1.0
    samples.append({"input": f"{u:.6f}", "output": f"{y:.9f}"})
    y += 0.01 / 0.5 * (2.0 * u - y)
results.append(measure("B44 identificación 10.000 muestras", 30_000, 10, lambda: identify(samples, sample_period_s="0.01", seed=1)))
results.append(measure("B44 ajuste 100 iteraciones", 5_000, 20, lambda: tune(plant(), experiment(), algorithm(), "pi_speed")))

# B45
steps = []
transitions = []
for index in range(500):
    steps.append({"step_id": f"s{index}", "name": f"s{index}", "initial": index == 0,
                  "actions": [{"qualifier": "N", "action_ref": "cmd-run", "duration_ms": None}],
                  "position": {"x": index, "y": 0}})
    transitions.append({"transition_id": f"t{index}", "source_step_ids": [f"s{index}"],
                        "target_step_ids": [f"s{(index + 1) % 500}"],
                        "condition": {"expression_ref": f"e{index}", "expression": {"op": "eq", "left": {"const": 1}, "right": {"const": 1}}}})
for index in range(500):
    transitions.append({"transition_id": f"u{index}", "source_step_ids": [f"s{index}", f"s{(index + 1) % 500}"],
                        "target_step_ids": [f"s{(index + 2) % 500}"],
                        "condition": {"expression_ref": f"f{index}", "expression": {"op": "eq", "left": {"const": 0}, "right": {"const": 1}}}})
sequence_doc = new_sequence_document(
    sequence={"sequence_id": "seq-bench", "project_id": "prj-bench", "installation_id": "inst-01"},
    interface={"inputs": [], "outputs": [{"name": "run", "command_ref": "cmd-run", "type": "bool"}], "internal_vars": [], "io_mapping": [], "axis_refs": []},
    steps=steps, transitions=transitions,
    timing={"scan_period_ms": 1, "time_base_ms": 1, "watchdog_ms": 1000},
    semantics={"firing_policy": "deterministic_single_scan", "max_transitions_per_scan": 1},
    actor="bench",
)
results.append(measure("B45 compilación 500/1.000", 2_000, 10, lambda: compile_sequence(sequence_doc)))
compiled, artifact = compile_sequence(sequence_doc)
from sequence_engine import SequenceRuntime
runtime = SequenceRuntime(artifact, run_id="bench")
def scan_1000():
    for index in range(1000):
        runtime.scan({}, index)
results.append(measure("B45 1.000 scans", 1_000, 20, scan_1000))

# B46
cases = []
for index in range(100):
    item = commissioning_case()
    item["case_id"] = f"c{index:03d}"
    cases.append(item)
protocol_doc = new_protocol_document(
    protocol=commissioning_protocol(), preconditions=[{"kind": "project", "record_id": "prj-bench"}],
    cases=cases, actor="bench",
)
run_payload = execute_protocol(protocol_doc, seed=1, precondition_status={"precondition-0": True}, run_id="run-bench")
results.append(measure("B46 100 casos virtuales", 600_000, 5, lambda: execute_protocol(
    protocol_doc, seed=1, precondition_status={"precondition-0": True}, run_id="run-bench")))
report_service = EngineeringService(None)
report_service.store.create("commissioning_run", {**run_payload, "record_id": "run-bench", "revision": 1, "status": run_payload["verdict"]["status"], "created_at": run_payload.get("started_at", ""), "created_by": "bench", "provenance": {}}, "bench")
results.append(measure("B46 informe B40", 30_000, 10, lambda: report_service.commissioning_report("run-bench", actor="bench", role="admin")))

output = {
    "generated_at": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
    "environment": "local macOS, single run, in-memory where applicable; PostgreSQL budgets measured separately",
    "results": results,
}
(ROOT / "validation" / "phase_ix_p95.json").write_text(json.dumps(output, indent=2))
lines = ["# Presupuestos de rendimiento Fase IX — p95", "",
         "**Fecha:** 2026-12-06 · **Método:** 5–100 repeticiones por operación, percentil 95 por rango más cercano; entorno local; no sustituye una prueba de producción.", "",
         "| Operación | Repeticiones | p50 (ms) | p95 (ms) | Máximo (ms) | Presupuesto (ms) |",
         "|---|---:|---:|---:|---:|---:|"]
for item in results:
    lines.append(f"| {item['name']} | {item['iterations']} | {item['p50_ms']} | {item['p95_ms']} | {item['max_ms']} | {item['budget_ms']} |")
lines += ["", "Los resultados completos están en `validation/phase_ix_p95.json`. Las mediciones usan dobles en memoria; la persistencia PostgreSQL se verifica en `api/tests/test_engineering_postgres.py`."]
(ROOT / "docs" / "05-validacion" / "presupuestos-fase-IX.md").write_text("\n".join(lines) + "\n")
print(json.dumps(output, indent=2))
