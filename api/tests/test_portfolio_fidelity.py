"""C03/C04 portfolio fidelity, evidence and report integration."""

from __future__ import annotations

import math

import pytest

from engineering_store import InMemoryEngineeringStore
from service import RuntimeService
from spatial_store import InMemorySpatialStore

from test_b47_contract import base_document, catalog as spatial_catalog


@pytest.fixture(scope="module")
def service():
    runtime = RuntimeService(autostep=False)
    runtime.engineering.store = InMemoryEngineeringStore()
    runtime.engineering.persistent = False
    runtime.spatial_store = InMemorySpatialStore()
    runtime.spatial_available = True
    runtime.portfolio.engineering = runtime.engineering
    runtime.portfolio.spatial_store = runtime.spatial_store
    entries = []
    for index in range(1, 9):
        document = base_document()
        document["spatial_id"] = f"spatial:CC-P{index:02d}"
        entries.append({"code": f"CC-P{index:02d}", "document": document, "catalog": spatial_catalog()})
    runtime.portfolio_install(entries, "admin", "admin")
    return runtime


def run_for(service, code):
    return service.portfolio_latest_run(code)


def value_at(run, spatial_id, quantity, index=-1):
    return next(
        value["value"] for value in (run["signals"][index]["values"])
        if value["spatial_id"] == spatial_id and value["quantity"] == quantity
    )


def test_all_projects_have_finite_persisted_signals(service):
    for index in range(1, 9):
        code = f"CC-P{index:02d}"
        run = run_for(service, code)
        assert run is not None
        assert run["trace_sha256"]
        assert run["signals"]
        for sample in run["signals"]:
            for value in sample["values"]:
                assert isinstance(value["value"], (int, float))
                if math.isnan(float(value["value"])) or math.isinf(float(value["value"])):
                    raise AssertionError((code, value))


def test_kinematic_signals_match_analytic_references(service):
    conveyor = run_for(service, "CC-P02")
    speed = float(conveyor["trace"][10]["speed_rpm"])
    expected = speed * (2 * math.pi / 60) / 2 * 0.1 * 1000
    assert abs(value_at(conveyor, "product-1", "velocity_mm_s", 10) - expected) < 1e-6

    positioning = run_for(service, "CC-P07")
    speed = float(positioning["trace"][10]["speed_rpm"])
    assert abs(value_at(positioning, "table-1", "velocity_mm_s", 10) - speed * 5 / 60) < 1e-6

    lifting = run_for(service, "CC-P04")
    speed = float(lifting["trace"][10]["speed_rpm"])
    expected_lift = -speed * (2 * math.pi / 60) * 0.1 * 1000
    assert abs(value_at(lifting, "load-1", "velocity_mm_s", 10) - expected_lift) < 1e-6

    pumping = run_for(service, "CC-P01")
    assert abs(value_at(pumping, "pump-1", "flow_l_min", 10) - 12) < 1e-9

    multiaxis = run_for(service, "CC-P08")
    assert any(value["quantity"] == "position_y_mm" for value in multiaxis["signals"][-1]["values"])


def test_commissioning_acceptance_and_fault_evidence(service):
    acceptance = [row["payload"] for row in service.engineering.store.list("commissioning_run") if "acceptance" in row["payload"].get("protocol_id", "")]
    fault = [row["payload"] for row in service.engineering.store.list("commissioning_run") if "fault" in row["payload"].get("protocol_id", "")]
    assert len(acceptance) >= 8
    assert len(fault) >= 8
    assert all(row.get("verdict", {}).get("status") in {"pass", "fail", "inconclusive"} for row in acceptance + fault)
    assert all(row.get("results") for row in acceptance + fault)


def test_engineering_report_embeds_spatial_evidence(service):
    preview = service.engineering.engineering_report_preview("prj-CC-P01", report_type="project_dossier", actor="admin", role="admin")
    report = preview["report"]
    sections = {section["section_id"]: section for section in report["sections"]}
    assert "spatial-evidence" in sections
    spatial = sections["spatial-evidence"]
    assert spatial["figures"][0]["plan"]["shapes"]
    assert spatial["tables"][0]["rows"]
    assert report["content_hash"].startswith("sha256:")
