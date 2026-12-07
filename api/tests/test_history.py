from __future__ import annotations

import os
from datetime import datetime, timezone

from fastapi.testclient import TestClient

from history_acquisition import HistoryAcquisition
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService


def login(client: TestClient, username: str) -> str:
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": f"{username}-local"},
    )
    assert response.status_code == 200, response.text
    return response.json()["token"]


def headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def make_service() -> RuntimeService:
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    return RuntimeService(autostep=False)


def test_capture_persists_samples_states_and_query_contract():
    service = make_service()
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        technician = login(client, "technician")
        client.post("/api/v1/commands", json={"type": "enable", "reference_rpm": 0}, headers=headers(operator))
        client.post("/api/v1/commands", json={"type": "start", "reference_rpm": 300}, headers=headers(operator))
        service.advance(700)
        first = service.history_capture()
        assert first["samples"] > 0
        client.post("/api/v1/commands", json={"type": "stop", "reference_rpm": 0}, headers=headers(operator))
        service.advance(500)
        service.history_capture()

        samples = client.get(
            "/api/v1/history/samples?limit=50", headers=headers(operator)
        ).json()
        assert samples["records"]
        sample = samples["records"][0]
        for key in (
            "sample_id", "session_id", "installation_id", "asset_id", "magnitude",
            "unit", "time_ns", "wall_time", "sample_status", "quality", "data_mode",
        ):
            assert key in sample
        assert sample["data_mode"] == "simulado"
        assert all(item["sample_status"] in ("valid", "stale", "invalid", "absent") for item in samples["records"])

        states = client.get(
            "/api/v1/history/states?limit=50", headers=headers(operator)
        ).json()
        assert states["records"]
        assert any(item["state"] == "RUNNING" for item in states["records"])

        coverage = client.get(
            "/api/v1/history/coverage?start_ns=0&end_ns=1000000000000",
            headers=headers(operator),
        ).json()
        assert coverage["ratio"] is not None
        assert coverage["status"] in ("completo", "parcial", "vacio")

        status = client.get("/api/v1/history/status", headers=headers(technician)).json()
        assert status["backend"] == "memory"
        assert status["persistent"] is False
        assert status["retention"]["samples"] >= 0


def test_history_permissions_and_metadata_endpoints():
    service = make_service()
    app = create_app(service)
    with TestClient(app) as client:
        operator = login(client, "operator")
        technician = login(client, "technician")
        admin = login(client, "admin")
        assert client.get("/api/v1/history/status", headers=headers(operator)).status_code == 403
        assert client.get("/api/v1/history/status", headers=headers(technician)).status_code == 200
        assert client.get("/api/v1/history/retention", headers=headers(technician)).status_code == 403
        assert client.get("/api/v1/history/retention", headers=headers(admin)).status_code == 200
        sessions = client.get("/api/v1/history/sessions", headers=headers(technician))
        assert sessions.status_code == 200


def test_bounded_queue_drops_and_records_gap():
    service = make_service()
    acquisition = HistoryAcquisition(service, service.history_store, queue_size=1)
    acquisition.capture_once()
    acquisition._enqueue({"kind": "sample", "payload": {}})
    acquisition._enqueue({"kind": "sample", "payload": {}})
    assert acquisition.dropped >= 1
    gaps = service.history_store.query_gaps(
        installation_id=acquisition.installation_id, start_ns=0, end_ns=10**18
    )
    assert gaps
    assert any(gap["cause"] == "queue_full" for gap in gaps)
    acquisition.stop()


def test_retention_archive_writes_verified_file_and_removes_samples(tmp_path, monkeypatch):
    service = make_service()
    monkeypatch.setenv("CONTROLCORE_HISTORY_ARCHIVE_DIR", str(tmp_path))
    service.history_store.create_session(
        {
            "session_id": "ses-old",
            "installation_id": "lab",
            "clock_domain": "real",
            "time_scale": "1",
            "seed": None,
            "origin": "simulado",
            "started_ns": 1,
            "started_at": datetime.now(timezone.utc).isoformat(),
        }
    )
    now = datetime.now(timezone.utc).isoformat()
    service.history_store.append_samples(
        [
            {
                "sample_id": f"sample-old-{index}",
                "session_id": "ses-old",
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "axis-1",
                "magnitude": "current_a",
                "unit": "A",
                "time_ns": index,
                "wall_time": now,
                "sequence": index,
                "value": "1.5",
                "sample_status": "valid",
                "quality": "valida",
                "data_mode": "simulado",
                "source_kind": "test",
                "source_ref": "seed",
            }
            for index in range(1, 4)
        ]
    )
    result = service.history_archive(before_ns=10**6, actor="admin", reason="prueba")
    assert result["archived"] == 3
    assert os.path.exists(result["path"])
    assert len(result["sha256"]) == 64
    remaining = service.history_store.query_samples(
        installation_id="lab", start_ns=0, end_ns=10**18
    )
    assert remaining["records"] == []
    status = service.history_store.retention_status()
    assert status["samples"] == 0


def _history_sample(index: int, magnitude: str, unit: str, value: str, **extra) -> dict:
    base = {
        "sample_id": f"sample-{index}-{magnitude}-{extra.get('session_id', 's')}-{extra.get('axis_id', 'a')}",
        "session_id": "ses-1", "installation_id": "lab", "asset_id": "asset-1", "axis_id": "axis-1",
        "magnitude": magnitude, "unit": unit, "time_ns": index * 1_000_000_000,
        "wall_time": datetime.now(timezone.utc).isoformat(), "sequence": index,
        "value": value, "sample_status": "valid", "quality": "valida", "data_mode": "simulado",
        "source_kind": "test", "source_ref": "iv-c",
    }
    base.update(extra)
    return base


def test_percentiles_match_postgresql_percentile_cont_estimator():
    from history_store import InMemoryHistoryStore

    store = InMemoryHistoryStore()
    store.append_samples([
        _history_sample(index, "current_a", "A", str(index)) for index in range(101)
    ])
    stats = store.sample_statistics(
        installation_id="lab", asset_ids=None, magnitudes=["current_a"],
        start_wall="2000-01-01T00:00:00+00:00", end_wall="2100-01-01T00:00:00+00:00",
    )["current_a"]
    assert stats["p95"] == "95"
    assert stats["p50"] == "50"
    # Pairs, repeated values and asymmetric samples keep linear interpolation.
    single = InMemoryHistoryStore()
    single.append_samples([_history_sample(0, "current_a", "A", "7")])
    one = single.sample_statistics(
        installation_id="lab", asset_ids=None, magnitudes=["current_a"],
        start_wall="2000-01-01T00:00:00+00:00", end_wall="2100-01-01T00:00:00+00:00",
    )["current_a"]
    assert one["p95"] == "7" and one["p50"] == "7"
    pair = InMemoryHistoryStore()
    pair.append_samples([
        _history_sample(0, "current_a", "A", "0"), _history_sample(1, "current_a", "A", "100"),
    ])
    two = pair.sample_statistics(
        installation_id="lab", asset_ids=None, magnitudes=["current_a"],
        start_wall="2000-01-01T00:00:00+00:00", end_wall="2100-01-01T00:00:00+00:00",
    )["current_a"]
    assert two["p95"] == "95" and two["p50"] == "50"


def test_power_pairing_uses_full_identity_and_preserves_sign():
    from history_store import InMemoryHistoryStore

    store = InMemoryHistoryStore()
    samples = []
    for session, current in (("ses-a", "-2"), ("ses-b", "3")):
        samples.extend([
            _history_sample(0, "current_a", "A", current, session_id=session, time_ns=1_000_000_000),
            _history_sample(0, "bus_voltage_v", "V", "10", session_id=session, time_ns=1_000_000_000),
        ])
    samples.extend([
        _history_sample(0, "current_a", "A", "4", axis_id="axis-2", time_ns=1_000_000_000),
        _history_sample(0, "bus_voltage_v", "V", "10", axis_id="axis-2", time_ns=1_000_000_000),
    ])
    store.append_samples(samples)
    page = store.paired_power(
        installation_id="lab", asset_ids=None,
        start_wall="2000-01-01T00:00:00+00:00", end_wall="2100-01-01T00:00:00+00:00",
    )
    records = page["records"]
    assert page["truncated"] is False
    assert len(records) == 3
    assert {(item["session_id"], item["axis_id"]) for item in records} == {
        ("ses-a", "axis-1"), ("ses-b", "axis-1"), ("ses-1", "axis-2"),
    }
    assert {item["power_w"] for item in records} == {"-20", "30", "40"}
