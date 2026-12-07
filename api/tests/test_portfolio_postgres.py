"""C05 portfolio persistence and restart on an isolated PostgreSQL instance."""

from __future__ import annotations

import os

import pytest

from service import RuntimeService

from test_b47_contract import base_document, catalog as spatial_catalog


@pytest.mark.skipif(not os.environ.get("CONTROLCORE_PG_URI"), reason="PostgreSQL aislado no configurado")
def test_install_survives_restart_in_isolated_postgres():
    service = RuntimeService(autostep=False)
    assert service.engineering.persistent is True
    assert service.spatial_available is True
    result = service.portfolio_install(
        [{"code": "CC-P01", "document": base_document(), "catalog": spatial_catalog()}],
        "admin", "admin",
    )
    assert result["projects"][0]["status"] == "installed"
    assert service.portfolio_list()[0]["installed"] is True
    simulation = service.portfolio_simulate("CC-P01", "admin", "admin", seed=5)
    assert simulation["signals"]

    restarted = RuntimeService(autostep=False)
    assert restarted.engineering.persistent is True
    listing = restarted.portfolio_list()
    assert listing[0]["installed"] is True
    assert listing[0]["project_id"] == "prj-CC-P01"
    assert restarted.engineering.store.get("project", "prj-CC-P01") is not None
    assert restarted.engineering.store.get("simulation_run", simulation["run_id"]) is not None
    assert restarted.spatial_store.get(base_document()["spatial_id"]) is not None
