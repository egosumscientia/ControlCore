"""B47.6 persistence: additive documents survive revisions and projects stay isolated."""

from __future__ import annotations

import os

import pytest

from spatial_contract import require_valid
from spatial_store import InMemorySpatialStore, PostgresSpatialStore

from test_b47_contract import base_document, catalog


def project_document(index: int) -> tuple[dict, dict]:
    document = base_document()
    document["spatial_id"] = f"industrial:test-{index}"
    document["title"] = f"Proyecto {index}"
    document["placements"][0]["placement_id"] = f"pump-{index}"
    document["placements"][1]["placement_id"] = f"tank-{index}"
    document["routes"][0]["from"]["placement_id"] = f"pump-{index}"
    document["routes"][0]["to"]["placement_id"] = f"tank-{index}"
    document["bindings"]["equipment"][0]["spatial_id"] = f"pump-{index}"
    document["bindings"]["equipment"][1]["spatial_id"] = f"tank-{index}"
    document["bindings"]["telemetry"][0]["spatial_id"] = f"pump-{index}"
    document["bindings"]["visual"][0]["spatial_id"] = f"pump-{index}"
    document["relations"][0]["from"]["placement_id"] = f"pump-{index}"
    document["relations"][0]["to"]["placement_id"] = f"tank-{index}"
    value = catalog()
    value["symbols"]["cc.fluid.pump.centrifugal"]["ports"][1]["connection_types"] = ["hydraulic_line"]
    return require_valid(document, value), value


def test_in_memory_roundtrip_and_isolation():
    store = InMemorySpatialStore()
    for index in range(8):
        document, symbols = project_document(index)
        store.create(document, symbols, "tester")
    assert len(store.list()) == 8
    for index in range(8):
        record = store.get(f"industrial:test-{index}")
        assert record is not None
        payload = record["payload"]
        assert payload["bindings"]["visual"][0]["binding_id"] == "vb-pump"
        assert payload["relations"][0]["relation_id"] == "rel-1"
        assert payload["spatial_id"] == f"industrial:test-{index}"


def test_in_memory_revision_and_recovery():
    store = InMemorySpatialStore()
    document, symbols = project_document(0)
    created = store.create(document, symbols, "tester")
    updated = dict(created["payload"])
    updated["title"] = "Proyecto actualizado"
    saved = store.save(updated, symbols, 1, "tester")
    assert saved["revision"] == 2
    assert store.get("industrial:test-0")["payload"]["title"] == "Proyecto actualizado"
    assert store.get_revision("industrial:test-0", 1)["payload"]["title"] == "Proyecto 0"
    assert [item["revision"] for item in store.revisions("industrial:test-0")] == [2, 1]


@pytest.mark.skipif(not os.environ.get("CONTROLCORE_PG_URI"), reason="PostgreSQL aislado no configurado")
def test_postgres_roundtrip_and_isolation():
    import psycopg

    uri = os.environ["CONTROLCORE_PG_URI"]
    store = PostgresSpatialStore(uri)
    assert store.initialize()
    created_ids = []
    try:
        for index in range(8):
            document, symbols = project_document(index)
            record = store.create(document, symbols, "tester-b47")
            created_ids.append(document["spatial_id"])
            assert record["revision"] == 1
        for index in range(8):
            record = store.get(f"industrial:test-{index}")
            assert record is not None
            payload = record["payload"]
            assert payload["bindings"]["visual"][0]["part_id"] == "impeller"
            assert payload["relations"][0]["ratio"] == 1
        updated = dict(store.get(created_ids[0])["payload"])
        updated["title"] = "Recuperado"
        store.save(updated, catalog(), 1, "tester-b47")
        assert store.get(created_ids[0])["payload"]["title"] == "Recuperado"
        assert [item["revision"] for item in store.revisions(created_ids[0])] == [2, 1]
    finally:
        with psycopg.connect(uri, connect_timeout=2) as connection:
            with connection.cursor() as cursor:
                cursor.execute("SET session_replication_role='replica'")
                for spatial_id in created_ids:
                    cursor.execute("DELETE FROM spatial_audit WHERE spatial_id=%s", (spatial_id,))
                    cursor.execute("DELETE FROM spatial_revision WHERE spatial_id=%s", (spatial_id,))
                    cursor.execute("DELETE FROM spatial_head WHERE spatial_id=%s", (spatial_id,))
                    cursor.execute("DELETE FROM spatial_document WHERE spatial_id=%s", (spatial_id,))
                cursor.execute("SET session_replication_role='origin'")
            connection.commit()
