"""B40.6 integrated performance measurement.

Runs the reporting module through the API (not an isolated demo), seeds a
representative history, and writes p50/p95 measurements as JSON. Set
CONTROLCORE_PG_URI to measure the PostgreSQL path.
"""

from __future__ import annotations

import json
import os
import statistics
import sys
import time
from datetime import datetime, timedelta, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "api"))
# Measurement fixture only: provide explicit local accounts when the operator
# has not configured passwords. Never use these values in a deployment.
os.environ.setdefault("CONTROLCORE_ADMIN_PASSWORD", "admin-local")
os.environ.setdefault("CONTROLCORE_TECHNICIAN_PASSWORD", "technician-local")
os.environ.setdefault("CONTROLCORE_OPERATOR_PASSWORD", "operator-local")

from fastapi.testclient import TestClient  # noqa: E402

from main import create_app  # noqa: E402
from security import access_log, session_store, user_directory  # noqa: E402
from service import RuntimeService  # noqa: E402

MAGNITUDES = [
    ("current_a", "A", "12.5"),
    ("bus_voltage_v", "V", "48.0"),
    ("speed_rpm", "rpm", "1500.0"),
    ("position_rad", "rad", "3.14"),
    ("torque_reference_nm", "N·m", "2.5"),
    ("motor_temperature_c", "°C", "42.0"),
    ("power_temperature_c", "°C", "38.0"),
]


def percentile(values: list[float], fraction: float) -> float:
    ordered = sorted(values)
    if not ordered:
        return 0.0
    index = min(len(ordered) - 1, max(0, int(round((len(ordered) - 1) * fraction))))
    return ordered[index]


def seed(service: RuntimeService, count_minutes: int = 1440) -> tuple[datetime, datetime]:
    end = datetime.now(timezone.utc).replace(microsecond=0)
    start = end - timedelta(minutes=count_minutes)
    session = {
        "session_id": "ses-b40-perf",
        "installation_id": "lab",
        "clock_domain": "real",
        "time_scale": "1",
        "seed": None,
        "origin": "simulado",
        "family": "bldc",
        "variant": "bldc-48v",
        "configuration_version": 1,
        "configuration_hash": "sha256:perf",
        "scenario_ref": "perf-scene",
        "started_ns": 0,
        "started_at": start.isoformat(),
        "ended_ns": count_minutes * 60 * 1_000_000_000,
        "ended_at": end.isoformat(),
    }
    service.history_store.create_session(session)
    samples = []
    for index in range(count_minutes):
        wall = (start + timedelta(minutes=index)).isoformat()
        time_ns = index * 60_000_000_000
        for magnitude, unit, value in MAGNITUDES:
            samples.append(
                {
                    "sample_id": f"sample-perf-{index}-{magnitude}",
                    "session_id": session["session_id"],
                    "installation_id": "lab",
                    "asset_id": "core-01",
                    "axis_id": "axis-1",
                    "magnitude": magnitude,
                    "unit": unit,
                    "time_ns": time_ns,
                    "wall_time": wall,
                    "sequence": index,
                    "value": value,
                    "sample_status": "valid",
                    "quality": "valida",
                    "data_mode": "simulado",
                    "source_kind": "performance",
                    "source_ref": "seed",
                }
            )
    for offset in range(0, len(samples), 2000):
        service.history_store.append_samples(samples[offset : offset + 2000])
    intervals = [
        ("READY", 0, count_minutes // 4, 0),
        ("RUNNING", count_minutes // 4, count_minutes // 2, 1),
        ("STOPPING", count_minutes // 2, count_minutes // 2 + 30, 2),
        ("DISABLED", count_minutes // 2 + 30, count_minutes, 3),
    ]
    service.history_store.append_state_intervals(
        [
            {
                "interval_id": f"state-perf-{index}",
                "session_id": session["session_id"],
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "axis-1",
                "state": state,
                "state_code": code,
                "start_ns": begin * 60 * 1_000_000_000,
                "end_ns": finish * 60 * 1_000_000_000,
                "start_at": (start + timedelta(minutes=begin)).isoformat(),
                "end_at": (start + timedelta(minutes=finish)).isoformat(),
                "quality": "valida",
                "data_mode": "simulado",
                "source_kind": "performance",
                "source_ref": "seed",
            }
            for index, (state, begin, finish, code) in enumerate(intervals)
        ]
    )
    service.history_store.append_events(
        [
            {
                "source_event_id": f"evt-perf-{index}",
                "session_id": session["session_id"],
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "",
                "event_type": "alarm_activation" if index % 2 == 0 else "alarm_resolved",
                "severity": "warning",
                "state": "active" if index % 2 == 0 else "resolved",
                "code": "PERF",
                "cause": "",
                "context": "",
                "correlation": "",
                "time_ns": (index + 1) * 60_000_000_000,
                "wall_time": (start + timedelta(minutes=index + 1)).isoformat(),
                "source_kind": "event_log",
                "source_ref": f"evt-perf-{index}",
            }
            for index in range(10)
        ]
    )
    return start, end


def main() -> None:
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    start, end = seed(service)
    app = create_app(service)
    body = {
        "families": ["R-MAG-01", "R-OPE-02", "R-ALR-01"],
        "scope": {"installation_id": "lab", "asset_ids": ["core-01"]},
        "period": {
            "start": start.isoformat(),
            "end": end.isoformat(),
            "timezone": "UTC",
            "granularity": "hour",
        },
        "options": {"include_simulated": True},
        "template": "supervision-diaria",
    }
    with TestClient(app) as client:
        password = os.environ.get("CONTROLCORE_OPERATOR_PASSWORD", "operator-local")
        login = client.post("/api/v1/auth/login", json={"username": "operator", "password": password})
        token = login.json()["token"]
        headers = {"Authorization": f"Bearer {token}"}
        for _ in range(2):
            client.post("/api/v1/reports/preview", json=body, headers=headers)
        preview = []
        for _ in range(10):
            started = time.perf_counter()
            response = client.post("/api/v1/reports/preview", json=body, headers=headers)
            preview.append((time.perf_counter() - started) * 1000)
            assert response.status_code == 200, response.text
        csv_times = []
        pdf_times = []
        sample_times = []
        for _ in range(5):
            started = time.perf_counter()
            response = client.post("/api/v1/reports/export", json={**body, "format": "csv"}, headers=headers)
            csv_times.append((time.perf_counter() - started) * 1000)
            assert response.status_code == 200, response.text
        for _ in range(3):
            started = time.perf_counter()
            response = client.post("/api/v1/reports/export", json={**body, "format": "pdf"}, headers=headers)
            pdf_times.append((time.perf_counter() - started) * 1000)
            assert response.status_code == 200, response.text
        for _ in range(3):
            started = time.perf_counter()
            response = client.get(
                "/api/v1/history/export.csv",
                params={"start": start.isoformat(), "end": end.isoformat(), "timezone": "UTC"},
                headers=headers,
            )
            sample_times.append((time.perf_counter() - started) * 1000)
            assert response.status_code == 200, response.text
    result = {
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "backend": service.history_store.backend,
        "persistent": service.history_persistent,
        "samples_seeded": 1440 * len(MAGNITUDES),
        "measurements_ms": {
            "preview_p50": round(statistics.median(preview), 2),
            "preview_p95": round(percentile(preview, 0.95), 2),
            "csv_p50": round(statistics.median(csv_times), 2),
            "csv_p95": round(percentile(csv_times, 0.95), 2),
            "pdf_p50": round(statistics.median(pdf_times), 2),
            "pdf_p95": round(percentile(pdf_times, 0.95), 2),
            "raw_csv_p50": round(statistics.median(sample_times), 2),
            "raw_csv_p95": round(percentile(sample_times, 0.95), 2),
        },
        "budgets": {
            "preview_p95_ms": 2000,
            "csv_p95_ms": 10000,
            "pdf_p95_ms": 30000,
            "raw_csv_p95_ms": 10000,
        },
    }
    result["within_budget"] = {
        "preview_p95": result["measurements_ms"]["preview_p95"] <= result["budgets"]["preview_p95_ms"],
        "csv_p95": result["measurements_ms"]["csv_p95"] <= result["budgets"]["csv_p95_ms"],
        "pdf_p95": result["measurements_ms"]["pdf_p95"] <= result["budgets"]["pdf_p95_ms"],
        "raw_csv_p95": result["measurements_ms"]["raw_csv_p95"] <= result["budgets"]["raw_csv_p95_ms"],
    }
    print(json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
