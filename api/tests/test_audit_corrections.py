"""Focused persistence checks for the static audit corrections."""

import os
from concurrent.futures import ThreadPoolExecutor
from threading import Barrier

import psycopg
import pytest

from engineering_contract import seal_document
from engineering_store import PostgresEngineeringStore
from service import RuntimeService
from test_portfolio_install import install_one, service  # noqa: F401

URI = os.environ.get("CONTROLCORE_PG_URI")
postgres = pytest.mark.skipif(not URI, reason="PostgreSQL aislado no configurado")


def concurrent(operation, workers=4):
    barrier = Barrier(workers, timeout=10)

    def start(index):
        barrier.wait()
        return operation(index)

    with ThreadPoolExecutor(max_workers=workers) as pool:
        return list(pool.map(start, range(workers)))


@postgres
def test_audit_global_chain_across_connections():
    store = PostgresEngineeringStore(URI)
    assert store.initialize(), store.last_error
    with psycopg.connect(URI) as connection:
        connection.execute("""
            CREATE FUNCTION delay_audit_write() RETURNS trigger LANGUAGE plpgsql AS $$
            BEGIN PERFORM pg_sleep(0.025); RETURN NEW; END $$;
            CREATE TRIGGER delay_audit_write BEFORE INSERT ON engineering_audit
            FOR EACH ROW EXECUTE FUNCTION delay_audit_write();
        """)
    try:
        records = concurrent(lambda index: PostgresEngineeringStore(URI).create(
            "simulation_run", {"record_id": f"chain-check-{index}", "status": "borrador"}, "admin",
        ))
        assert len(records) == 4
        entries = store.audit_entries()
        assert len({row["previous_entry_hash"] for row in entries}) == len(entries)
        assert store.verify_audit()
    finally:
        with psycopg.connect(URI) as connection:
            connection.execute("DROP TRIGGER delay_audit_write ON engineering_audit; DROP FUNCTION delay_audit_write()")


@postgres
def test_restore_rolls_back_both_revisions_and_audits_and_runs_remain_unique(monkeypatch):
    runtime = RuntimeService(autostep=False)
    assert runtime.engineering.persistent and runtime.spatial_available
    installed = install_one(runtime)["projects"][0]
    project_id, spatial_id = installed["project_id"], installed["spatial_id"]
    store, spatial = runtime.engineering.store, runtime.spatial_store
    first = spatial.get(spatial_id)
    spatial.save({**first["payload"], "title": "Plano modificado"}, first["catalog"], first["revision"], "admin")

    def snapshot():
        return (
            store.get("project", project_id), store.revisions("project", project_id),
            store.audit_entries(), spatial.get(spatial_id), spatial.revisions(spatial_id),
            spatial.audit_entries(),
        )

    before = snapshot()
    original_insert = spatial._insert

    def fail_after_spatial_audit(*args, **kwargs):
        original_insert(*args, **kwargs)
        raise RuntimeError("fallo inducido tras escribir la auditoría espacial")

    with monkeypatch.context() as patch:
        patch.setattr(spatial, "_insert", fail_after_spatial_audit)
        with pytest.raises(RuntimeError, match="fallo inducido"):
            runtime.portfolio_restore("CC-P01", "admin", "admin")
    assert snapshot() == before

    restored = runtime.portfolio_restore("CC-P01", "admin", "admin")
    assert restored["project_revision"] == before[0]["revision"] + 1
    assert restored["spatial_revision"] == before[3]["revision"] + 1
    assert spatial.get(spatial_id)["payload"]["title"] == first["payload"]["title"]

    seed_run = store.get("simulation_run", installed["simulation_run_id"])["payload"]
    historical_id = "run-CC-P01-001"
    store.create("simulation_run", seal_document({
        **seed_run, "record_id": historical_id, "created_at": "2020-01-01T00:00:00+00:00",
    }), "admin")

    with monkeypatch.context() as patch:
        def reject_history_scan(*args, **kwargs):
            pytest.fail("la generación de IDs leyó el historial")

        patch.setattr(store, "list", reject_history_scan)
        runs = concurrent(lambda index: runtime.portfolio_simulate("CC-P01", "admin", "admin", seed=index))
    ids = {run["run_id"] for run in runs}
    assert len(ids) == 4 and historical_id not in ids
    assert all(store.get("simulation_run", run_id) for run_id in ids | {historical_id})
    latest = runtime.portfolio_latest_run("CC-P01")["record_id"]
    assert latest in ids
    assert runtime.portfolio_list()[0]["simulation_run_id"] == latest
    assert store.verify_audit()


def test_restore_is_atomic_in_memory(service, monkeypatch):
    installed = install_one(service)["projects"][0]
    store, spatial = service.engineering.store, service.spatial_store
    project_id, spatial_id = installed["project_id"], installed["spatial_id"]
    first = spatial.get(spatial_id)
    changed = spatial.save({**first["payload"], "title": "Plano modificado"}, first["catalog"], 1, "admin")
    project = store.get("project", project_id)
    mirror = dict(store.projects[project_id])
    audits = (len(store.audit), len(spatial.audit))
    original_save = spatial.save

    def fail_after_save(*args, **kwargs):
        original_save(*args, **kwargs)
        raise RuntimeError("fallo inducido")

    monkeypatch.setattr(spatial, "save", fail_after_save)
    with pytest.raises(RuntimeError, match="fallo inducido"):
        service.portfolio_restore("CC-P01", "admin", "admin")
    assert store.get("project", project_id) == project
    assert store.projects[project_id] == mirror
    assert spatial.get(spatial_id) == changed
    assert (len(store.audit), len(spatial.audit)) == audits
    assert store.get_revision("project", project_id, project["revision"] + 1) is None
    assert spatial.get_revision(spatial_id, changed["revision"] + 1) is None
