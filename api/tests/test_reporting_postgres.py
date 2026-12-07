from __future__ import annotations

import os

import pytest
from fastapi.testclient import TestClient

psycopg = pytest.importorskip("psycopg")

from history_store import PostgresHistoryStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService

PG_URI = os.environ.get("CONTROLCORE_PG_URI", "")
pytestmark = pytest.mark.skipif(not PG_URI, reason="CONTROLCORE_PG_URI is required")


def headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def login(client: TestClient, username: str) -> str:
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": f"{username}-local"},
    )
    assert response.status_code == 200, response.text
    return response.json()["token"]


def ensure_history_session(store, session_id: str, installation_id: str) -> None:
    with store._connect() as connection:
        connection.execute(
            """INSERT INTO history_session
               (session_id, installation_id, clock_domain, time_scale, seed,
                origin, started_ns, started_at)
               VALUES (%s, %s, 'real', '1', NULL, 'simulado', 0, now())
               ON CONFLICT (session_id) DO NOTHING""",
            (session_id, installation_id),
        )


def test_postgres_history_persists_across_service_restart():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    assert service.db_available
    assert service.history_persistent
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        client.post("/api/v1/commands", json={"type": "enable", "reference_rpm": 0}, headers=headers(operator))
        service.history_capture()
        service.advance(300)
        service.history_capture()
        session_id = service.history.session["session_id"]
        samples = service.history_store.query_samples(
            installation_id="lab", session_id=session_id, start_ns=0, end_ns=10**18
        )
        assert samples["records"]
        states = service.history_store.query_states(
            installation_id="lab", session_id=session_id, start_ns=0, end_ns=10**18
        )
        assert states["records"]

    fresh = PostgresHistoryStore(PG_URI)
    assert fresh.initialize()
    persisted = fresh.query_samples(
        installation_id="lab", session_id=session_id, start_ns=0, end_ns=10**18
    )
    assert persisted["records"]
    assert persisted["records"][0]["sample_id"].startswith("sample-")
    session = fresh.get_session(session_id)
    assert session is not None
    assert session["installation_id"] == "lab"
    status = fresh.retention_status()
    assert status["samples"] >= 1


def test_postgres_report_statistics_series_power_and_archive():
    from datetime import datetime, timedelta, timezone

    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    assert service.history_persistent
    app = create_app(service)
    now = datetime.now(timezone.utc).replace(microsecond=0)
    with TestClient(app) as client:
        operator = login(client, "operator")
        client.post("/api/v1/commands", json={"type": "enable", "reference_rpm": 0}, headers=headers(operator))
        client.post("/api/v1/commands", json={"type": "start", "reference_rpm": 300}, headers=headers(operator))
        service.advance(400)
        service.history_capture()
        service.advance(400)
        service.history_capture()
        body = {
            "families": ["R-MAG-01", "R-MAG-04", "R-OPE-02"],
            "scope": {"installation_id": "lab", "asset_ids": ["core-01"]},
            "period": {
                "start": (now - timedelta(hours=1)).isoformat(),
                "end": (now + timedelta(hours=1)).isoformat(),
                "timezone": "UTC",
                "granularity": "hour",
            },
            "options": {"include_simulated": True},
            "template": "mantenimiento-mensual",
        }
        preview = client.post("/api/v1/reports/preview", json=body, headers=headers(operator))
        assert preview.status_code == 200, preview.text
        document = preview.json()
        assert document["sections"]
        assert any(section["family"] == "R-MAG-01" for section in document["sections"])
        admin = login(client, "admin")
        archived = client.post(
            "/api/v1/reports/archive",
            json={"document": document, "reason": "postgres"},
            headers=headers(admin),
        )
        assert archived.status_code == 200, archived.text
        technician = login(client, "technician")
        listed = client.get("/api/v1/reports/archive?installation_id=lab", headers=headers(technician))
        assert listed.status_code == 200
        assert listed.json()


def test_archive_streaming_concurrency_and_failed_sync(tmp_path, monkeypatch):
    import hashlib
    import json
    from concurrent.futures import ThreadPoolExecutor
    from pathlib import Path

    import history_store

    store = PostgresHistoryStore(PG_URI)
    assert store.initialize()
    installation = "archive-efficiency"
    ensure_history_session(store, "eff", installation)
    with store._connect() as connection:
        connection.execute(
            """INSERT INTO history_sample
               (sample_id, session_id, installation_id, asset_id, magnitude, unit,
                time_ns, wall_time, sequence, value, value_numeric, sample_status,
                quality, data_mode, source_kind, source_ref)
               SELECT 'eff-' || n, 'eff', %s, 'asset', 'current_a', 'A', n, now(), n,
                      '1', 1, 'valid', 'valida', 'simulado', 'test', 'eff'
               FROM generate_series(1, 1002) AS n""",
            (installation,),
        )

    def archive():
        return store.archive_and_purge(
            before_ns=1002, actor="admin", reason="test", archive_dir=str(tmp_path),
            installation_id=installation,
        )

    def fail_sync(_descriptor):
        raise OSError("simulated sync failure")

    with monkeypatch.context() as patch:
        patch.setattr(history_store.os, "fsync", fail_sync)
        with pytest.raises(OSError, match="simulated sync failure"):
            archive()
    assert list(tmp_path.iterdir()) == []
    with store._connect() as connection:
        assert connection.execute(
            "SELECT count(*) AS total FROM history_sample WHERE installation_id = %s",
            (installation,),
        ).fetchone()["total"] == 1002

    sync_directory = history_store._sync_directory

    def change_selected_row(path):
        sync_directory(path)
        with store._connect() as connection:
            connection.execute("UPDATE history_sample SET value = '2' WHERE sample_id = 'eff-1'")

    with monkeypatch.context() as patch:
        patch.setattr(history_store, "_sync_directory", change_selected_row)
        with pytest.raises(psycopg.errors.SerializationFailure):
            archive()
    with store._connect() as connection:
        assert connection.execute(
            "SELECT count(*) AS total FROM history_sample WHERE installation_id = %s",
            (installation,),
        ).fetchone()["total"] == 1002
        assert connection.execute(
            "SELECT rows FROM history_archive WHERE installation_id = %s", (installation,),
        ).fetchall() == []
    assert list(tmp_path.iterdir()) == []

    with ThreadPoolExecutor(max_workers=2) as executor:
        a, b = executor.submit(archive), executor.submit(archive)
        first, second = sorted([a.result(), b.result()], key=lambda item: -item["archived"])
    assert (first["archived"], second["archived"]) == (1001, 0)
    payload = Path(first["path"]).read_bytes()
    assert hashlib.sha256(payload).hexdigest() == first["sha256"]
    assert [json.loads(line)["time_ns"] for line in payload.splitlines()] == list(range(1, 1002))
    with store._connect() as connection:
        assert connection.execute(
            "SELECT time_ns FROM history_sample WHERE installation_id = %s",
            (installation,),
        ).fetchall() == [{"time_ns": 1002}]
        assert connection.execute(
            "SELECT rows, sha256 FROM history_archive WHERE installation_id = %s",
            (installation,),
        ).fetchall() == [{"rows": 1001, "sha256": first["sha256"]}]


def test_writer_connection_reuse_and_recovery():
    store = PostgresHistoryStore(PG_URI)
    assert store.initialize()
    ensure_history_session(store, "eff-writer", "eff-writer")
    gap = {
        "session_id": "eff-writer", "installation_id": "eff-writer", "asset_id": "asset",
        "start_ns": 0, "end_ns": 1, "cause": "test", "quality": "no_valida", "dropped": 1,
    }
    with store.writer():
        with store.write_transaction():
            store.record_gap(gap)
        original = store._writer.connection
        with pytest.raises(RuntimeError, match="rollback"):
            with store.write_transaction():
                store.record_gap(gap)
                raise RuntimeError("rollback")
        assert store._writer.connection is original
        with store._connect() as control:
            control.execute("SELECT pg_terminate_backend(%s, 2000)", (original.info.backend_pid,))
        with pytest.raises(psycopg.OperationalError):
            with store.write_transaction():
                store.record_gap(gap)
        assert original.closed
        with store.write_transaction():
            store.record_gap(gap)
        replacement = store._writer.connection
        assert replacement is not original and not replacement.closed
    assert replacement.closed
    with store._connect() as connection:
        assert connection.execute(
            "SELECT count(*) AS total FROM history_gap WHERE installation_id = 'eff-writer'",
        ).fetchone()["total"] == 2


@pytest.mark.parametrize("persisted, verify", [(True, True), (False, True), (False, False)])
def test_archive_commit_result_uncertain(tmp_path, monkeypatch, persisted, verify):
    import hashlib
    from contextlib import contextmanager

    store = PostgresHistoryStore(PG_URI)
    assert store.initialize()
    installation = f"archive-uncertain-{persisted}-{verify}"
    ensure_history_session(store, "eff", installation)
    connect = store._connect
    with connect() as connection:
        connection.execute(
            """INSERT INTO history_sample
               (sample_id, session_id, installation_id, asset_id, magnitude, unit,
                time_ns, wall_time, sequence, value, value_numeric, sample_status,
                quality, data_mode, source_kind, source_ref)
               VALUES (%s, 'eff', %s, 'asset', 'current_a', 'A', 1, now(), 1,
                       '1', 1, 'valid', 'valida', 'simulado', 'test', 'eff')""",
            (installation, installation),
        )

    connections = 0

    @contextmanager
    def open_connection():
        nonlocal connections
        connections += 1
        if connections > 1:
            if not verify:
                raise psycopg.OperationalError("verification unavailable")
            with connect() as connection:
                yield connection
            return

        with connect() as connection:
            transaction = connection.transaction

            @contextmanager
            def lose_commit_response():
                with transaction():
                    yield
                    if not persisted:
                        raise psycopg.OperationalError("commit response lost")
                raise psycopg.OperationalError("commit response lost")

            connection.transaction = lose_commit_response
            yield connection

    with monkeypatch.context() as patch:
        patch.setattr(store, "_connect", open_connection)
        with pytest.raises(psycopg.OperationalError, match="commit response lost") as failure:
            store.archive_and_purge(
                before_ns=2, actor="admin", reason="test", archive_dir=str(tmp_path),
                installation_id=installation,
            )
    assert connections == 2
    with connect() as connection:
        assert connection.execute(
            "SELECT count(*) AS total FROM history_sample WHERE installation_id = %s",
            (installation,),
        ).fetchone()["total"] == int(not persisted)
        record = connection.execute(
            "SELECT sha256 FROM history_archive WHERE installation_id = %s", (installation,),
        ).fetchone()
    files = list(tmp_path.glob("*.jsonl"))
    assert len(files) == int(persisted or not verify)
    if persisted:
        assert record["sha256"] == hashlib.sha256(files[0].read_bytes()).hexdigest()
    else:
        assert record is None
    if not verify:
        assert any("verification unavailable" in note for note in failure.value.__notes__)


def test_ivc_quantiles_and_power_identity_match_memory_and_postgres():
    from datetime import datetime, timezone

    from history_store import InMemoryHistoryStore

    postgres = PostgresHistoryStore(PG_URI)
    assert postgres.initialize()
    memory = InMemoryHistoryStore()
    installation = "ivc-equivalence"
    wall = datetime.now(timezone.utc).replace(microsecond=0).isoformat()
    samples = []
    for index in range(101):
        samples.append({
            "sample_id": f"ivc-p95-{index}", "session_id": "ivc", "installation_id": installation,
            "asset_id": "asset-1", "axis_id": "axis-1", "magnitude": "speed_rpm", "unit": "rpm",
            "time_ns": index * 1_000_000_000, "wall_time": wall, "sequence": index,
            "value": str(index), "sample_status": "valid", "quality": "valida",
            "data_mode": "simulado", "source_kind": "test", "source_ref": "ivc",
        })
    for session, current in (("ivc-a", "-2"), ("ivc-b", "3")):
        for magnitude, unit, value in (("current_a", "A", current), ("bus_voltage_v", "V", "10")):
            samples.append({
                "sample_id": f"ivc-pair-{session}-{magnitude}", "session_id": session,
                "installation_id": installation, "asset_id": "asset-1", "axis_id": "axis-1",
                "magnitude": magnitude, "unit": unit, "time_ns": 0, "wall_time": wall,
                "sequence": 0, "value": value, "sample_status": "valid", "quality": "valida",
                "data_mode": "simulado", "source_kind": "test", "source_ref": "ivc",
            })
    for session in ("ivc", "ivc-a", "ivc-b"):
        ensure_history_session(postgres, session, installation)
    postgres.append_samples(samples)
    memory.append_samples(samples)
    kwargs = {
        "installation_id": installation, "asset_ids": None,
        "magnitudes": ["speed_rpm"],
        "start_wall": "2000-01-01T00:00:00+00:00", "end_wall": "2100-01-01T00:00:00+00:00",
    }
    pg_stats = postgres.sample_statistics(**kwargs)["speed_rpm"]
    mem_stats = memory.sample_statistics(**kwargs)["speed_rpm"]
    assert pg_stats["p95"] == mem_stats["p95"] == "95"
    assert pg_stats["p50"] == mem_stats["p50"] == "50"
    power_kwargs = {
        "installation_id": installation, "asset_ids": None,
        "start_wall": "2000-01-01T00:00:00+00:00", "end_wall": "2100-01-01T00:00:00+00:00",
    }
    pg_pairs = postgres.paired_power(**power_kwargs)
    mem_pairs = memory.paired_power(**power_kwargs)
    assert [(item["session_id"], item["power_w"]) for item in pg_pairs["records"]] == [
        (item["session_id"], item["power_w"]) for item in mem_pairs["records"]
    ] == [("ivc-a", "-20"), ("ivc-b", "30")]
    assert pg_pairs["truncated"] is False and mem_pairs["truncated"] is False
    # Report coverage uses the same union/exposure logic over both stores.
    from datetime import timedelta

    from report_engine import build_report

    period_start = datetime.now(timezone.utc).replace(microsecond=0) - timedelta(hours=1)
    period_end = period_start + timedelta(hours=1)
    half = period_start + timedelta(minutes=30)
    intervals = [
        {
            "interval_id": f"ivc-state-{asset}", "session_id": "ivc", "installation_id": installation,
            "asset_id": asset, "axis_id": "axis-1", "state": "RUNNING", "state_code": 1,
            "start_ns": 0, "end_ns": 1_800_000_000_000,
            "start_at": period_start.isoformat(), "end_at": half.isoformat(),
            "quality": "valida", "data_mode": "simulado", "source_kind": "test", "source_ref": "ivc",
        }
        for asset in ("asset-a", "asset-b")
    ]
    postgres.append_state_intervals(intervals)
    memory.append_state_intervals(intervals)
    request = {
        "families": ["R-OPE-02"],
        "scope": {"installation_id": installation, "asset_ids": ["asset-a", "asset-b"]},
        "period": {
            "start": period_start.isoformat(), "end": period_end.isoformat(),
            "timezone": "UTC", "granularity": "hour",
        },
        "options": {"include_simulated": True},
        "template": "operativo-turno",
    }
    pg_metrics = {metric["metric_id"]: metric["value"] for metric in build_report(postgres, request)["sections"][0]["metrics"]}
    mem_metrics = {metric["metric_id"]: metric["value"] for metric in build_report(memory, request)["sections"][0]["metrics"]}
    for key in ("exposure_coverage", "chronological_coverage", "unclassified_time"):
        assert pg_metrics[key] == mem_metrics[key]
    assert float(pg_metrics["exposure_coverage"]) == 50.0
    assert float(pg_metrics["chronological_coverage"]) == 50.0
