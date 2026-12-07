"""C01 portfolio installation over real ControlCore engines."""

from __future__ import annotations

import copy

import pytest

from engineering_store import InMemoryEngineeringStore
from service import RuntimeService
from spatial_store import InMemorySpatialStore

from test_b47_contract import base_document, catalog as spatial_catalog


@pytest.fixture()
def service():
    runtime = RuntimeService(autostep=False)
    runtime.engineering.store = InMemoryEngineeringStore()
    runtime.engineering.persistent = False
    runtime.spatial_store = InMemorySpatialStore()
    runtime.spatial_available = True
    runtime.portfolio.engineering = runtime.engineering
    runtime.portfolio.spatial_store = runtime.spatial_store
    return runtime


def install_one(service):
    return service.portfolio_install(
        [{"code": "CC-P01", "document": base_document(), "catalog": spatial_catalog()}],
        "admin", "admin",
    )


def test_install_creates_real_artifacts_and_is_idempotent(service):
    result = install_one(service)
    entry = result["projects"][0]
    assert entry["status"] == "installed"
    project = service.engineering.store.get("project", "prj-CC-P01")
    assert project is not None and project["revision"] == 2
    assert service.engineering.store.get("sizing", "siz-CC-P01") is not None
    assert service.engineering.store.get("application", "app-CC-P01") is not None
    assert service.engineering.store.get("sequence", "seq-CC-P01")["status"] == "aprobado"
    assert service.engineering.store.get("commissioning", "prt-CC-P01-acceptance")["status"] == "aprobado"
    runs = service.engineering.store.list("simulation_run")
    assert len(runs) == 1
    assert runs[0]["payload"]["signals"]
    assert runs[0]["payload"]["trace_sha256"]
    commissioning_runs = service.engineering.store.list("commissioning_run")
    assert commissioning_runs
    listed = service.portfolio_list()
    assert listed[0]["installed"] is True
    assert listed[0]["simulation_run_id"].startswith("run-CC-P01-")
    again = install_one(service)
    assert again["projects"][0]["status"] == "existing"
    assert len(service.engineering.store.list("simulation_run")) == 1


def test_restore_and_clone_keep_references(service):
    install_one(service)
    head = service.engineering.store.get("project", "prj-CC-P01")
    changed = copy.deepcopy(head["payload"])
    changed["project"]["name"] = "Modificado por usuario"
    saved = service.engineering.save_project("prj-CC-P01", changed, expected_revision=head["revision"], actor="admin", role="admin")
    assert saved["revision"] == 3
    restored = service.portfolio_restore("CC-P01", "admin", "admin")
    assert restored["project_revision"] == 4
    assert service.engineering.store.get("project", "prj-CC-P01")["payload"]["project"]["name"] == "Sistema de bombeo"
    cloned = service.portfolio_clone("CC-P01", "CC-P01-CLONE", "Bombeo clonado", "admin", "admin")
    assert cloned["project_id"] == "prj-CC-P01-CLONE"
    assert service.engineering.store.get("project", "prj-CC-P01-CLONE") is not None
    assert service.spatial_store.get(cloned["spatial_id"]) is not None


def test_simulation_run_is_persisted_and_recovered(service):
    install_one(service)
    run = service.portfolio_simulate("CC-P01", "admin", "admin", seed=99)
    assert run["run_id"] != "run-CC-P01-001"
    assert run["trace"]
    latest = service.portfolio_latest_run("CC-P01")
    assert latest["record_id"] == run["run_id"]
    assert latest["signals"]


def test_all_eight_projects_install(service):
    entries = []
    for code in [f"CC-P{i:02d}" for i in range(1, 9)]:
        document = base_document()
        document["spatial_id"] = f"spatial:{code}"
        document["title"] = code
        entries.append({"code": code, "document": document, "catalog": spatial_catalog()})
    result = service.portfolio_install(entries, "admin", "admin")
    installed = [item for item in result["projects"] if item["status"] == "installed"]
    assert len(installed) == 8
    listed = service.portfolio_list()
    assert len(listed) == 8 and all(item["installed"] for item in listed)
    for code in [f"CC-P{i:02d}" for i in range(1, 9)]:
        assert service.engineering.store.get("application", f"app-{code}") is not None
        assert service.engineering.store.get("sequence", f"seq-{code}")["status"] == "aprobado"
        runs = [row for row in service.engineering.store.list("simulation_run") if row["payload"].get("project_id") == f"prj-{code}"]
        assert runs
