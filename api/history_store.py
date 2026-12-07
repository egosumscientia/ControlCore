"""B40.1 historical persistence.

The API owns PostgreSQL. The control core never links this module. The store is
append-oriented: samples, state intervals, event projections and gaps are added
in bounded batches. Reports and exports are immutable revisions.
"""

from __future__ import annotations

import hashlib
import json
import os
import struct
import threading
from contextlib import contextmanager
from tempfile import TemporaryFile, NamedTemporaryFile
from uuid import uuid4
from pathlib import Path
from typing import Any

from datetime import datetime
from decimal import Decimal, InvalidOperation

from pg_pool import get_pool
from history_contract import (
    bucket_start,
    coverage_record,
    decimal_text,
    digest,
    union_duration,
    validate_sample,
    validate_session,
    validate_state_interval,
)


def _quantile(ordered: list[Decimal], probability: Decimal) -> Decimal:
    """Linear-interpolation quantile equivalent to PostgreSQL ``percentile_cont``.

    The rank is ``h = (n - 1) p`` on the sorted sample; the result interpolates
    between ``x[floor(h)]`` and ``x[floor(h) + 1]``. For ``[0, 100]`` this gives
    ``P95 = 95`` in memory and in PostgreSQL, instead of the rounded order
    statistic 100.
    """
    last = len(ordered) - 1
    rank = Decimal(last) * probability
    lower = int(rank)
    upper = min(lower + 1, last)
    fraction = rank - Decimal(lower)
    return ordered[lower] + (ordered[upper] - ordered[lower]) * fraction


def _stats(values: list[Decimal]) -> dict[str, str | int | None]:
    if not values:
        return {"count": 0, "minimum": None, "maximum": None, "mean": None, "p50": None, "p95": None}
    ordered = sorted(values)
    total = sum(ordered, Decimal("0"))
    return {
        "count": len(ordered),
        "minimum": decimal_text(ordered[0]),
        "maximum": decimal_text(ordered[-1]),
        "mean": decimal_text(total / Decimal(len(ordered))),
        "p50": decimal_text(_quantile(ordered, Decimal("0.5"))),
        "p95": decimal_text(_quantile(ordered, Decimal("0.95"))),
    }


def _interval_wall_ok(item: dict[str, Any], start_wall: str | None, end_wall: str | None) -> bool:
    if start_wall is None and end_wall is None:
        return True
    try:
        start = datetime.fromisoformat(str(item["start_at"]).replace("Z", "+00:00"))
        end = datetime.fromisoformat(str(item["end_at"]).replace("Z", "+00:00"))
        left = datetime.fromisoformat(start_wall.replace("Z", "+00:00")) if start_wall else None
        right = datetime.fromisoformat(end_wall.replace("Z", "+00:00")) if end_wall else None
    except (KeyError, ValueError):
        # Malformed wall timestamps are returned, not dropped: consumers must
        # count or flag them instead of silently omitting persisted data.
        return True
    if left is not None and end <= left:
        return False
    if right is not None and start >= right:
        return False
    return True


def _wall_ok(value: Any, start_wall: str | None, end_wall: str | None) -> bool:
    if start_wall is None and end_wall is None:
        return True
    try:
        parsed = datetime.fromisoformat(str(value).replace("Z", "+00:00"))
    except ValueError:
        return False
    if start_wall is not None and parsed < datetime.fromisoformat(start_wall.replace("Z", "+00:00")):
        return False
    if end_wall is not None and parsed >= datetime.fromisoformat(end_wall.replace("Z", "+00:00")):
        return False
    return True

try:  # pragma: no cover - dependency availability is environment specific
    import psycopg
    from psycopg.rows import dict_row
    from psycopg.types.json import Jsonb
except ImportError:  # pragma: no cover
    psycopg = None
    dict_row = None
    Jsonb = None

SCHEMA_SQL = """
CREATE TABLE IF NOT EXISTS history_session (
    session_id TEXT PRIMARY KEY,
    installation_id TEXT NOT NULL,
    clock_domain TEXT NOT NULL,
    time_scale TEXT NOT NULL,
    seed TEXT,
    origin TEXT NOT NULL,
    family TEXT NOT NULL DEFAULT '',
    variant TEXT NOT NULL DEFAULT '',
    configuration_version INTEGER NOT NULL DEFAULT 0,
    configuration_hash TEXT NOT NULL DEFAULT '',
    scenario_ref TEXT,
    started_ns BIGINT NOT NULL,
    started_at TIMESTAMPTZ NOT NULL,
    ended_ns BIGINT,
    ended_at TIMESTAMPTZ,
    recorded_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS history_sample (
    id BIGSERIAL PRIMARY KEY,
    sample_id TEXT NOT NULL UNIQUE,
    session_id TEXT NOT NULL,
    installation_id TEXT NOT NULL,
    asset_id TEXT NOT NULL,
    axis_id TEXT NOT NULL DEFAULT '',
    magnitude TEXT NOT NULL,
    unit TEXT NOT NULL,
    time_ns BIGINT NOT NULL,
    wall_time TIMESTAMPTZ NOT NULL,
    sequence BIGINT NOT NULL,
    value TEXT,
    value_numeric NUMERIC,
    sample_status TEXT NOT NULL,
    quality TEXT NOT NULL,
    data_mode TEXT NOT NULL,
    source_kind TEXT NOT NULL,
    source_ref TEXT NOT NULL,
    recorded_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS history_state_interval (
    id BIGSERIAL PRIMARY KEY,
    interval_id TEXT NOT NULL UNIQUE,
    session_id TEXT NOT NULL,
    installation_id TEXT NOT NULL,
    asset_id TEXT NOT NULL,
    axis_id TEXT NOT NULL DEFAULT '',
    state TEXT NOT NULL,
    state_code INTEGER NOT NULL,
    start_ns BIGINT NOT NULL,
    end_ns BIGINT NOT NULL,
    start_at TIMESTAMPTZ NOT NULL,
    end_at TIMESTAMPTZ NOT NULL,
    quality TEXT NOT NULL,
    data_mode TEXT NOT NULL,
    source_kind TEXT NOT NULL,
    source_ref TEXT NOT NULL,
    recorded_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS history_event_projection (
    id BIGSERIAL PRIMARY KEY,
    source_event_id TEXT NOT NULL UNIQUE,
    session_id TEXT NOT NULL,
    installation_id TEXT NOT NULL,
    asset_id TEXT NOT NULL,
    axis_id TEXT NOT NULL DEFAULT '',
    event_type TEXT NOT NULL,
    severity TEXT NOT NULL,
    state TEXT NOT NULL,
    code TEXT NOT NULL DEFAULT '',
    cause TEXT NOT NULL DEFAULT '',
    context TEXT NOT NULL DEFAULT '',
    correlation TEXT NOT NULL DEFAULT '',
    time_ns BIGINT NOT NULL,
    wall_time TIMESTAMPTZ NOT NULL,
    source_kind TEXT NOT NULL DEFAULT 'event_log',
    source_ref TEXT NOT NULL,
    recorded_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS history_gap (
    id BIGSERIAL PRIMARY KEY,
    gap_id TEXT,
    session_id TEXT NOT NULL,
    installation_id TEXT NOT NULL,
    asset_id TEXT NOT NULL DEFAULT '',
    start_ns BIGINT NOT NULL,
    end_ns BIGINT NOT NULL,
    cause TEXT NOT NULL,
    quality TEXT NOT NULL,
    dropped INTEGER NOT NULL DEFAULT 0,
    recorded_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS history_retention_policy (
    category TEXT PRIMARY KEY,
    enabled BOOLEAN NOT NULL DEFAULT true,
    days INTEGER NOT NULL,
    updated_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS history_archive (
    id BIGSERIAL PRIMARY KEY,
    archive_id TEXT NOT NULL UNIQUE,
    installation_id TEXT NOT NULL,
    category TEXT NOT NULL,
    cutoff_ns BIGINT NOT NULL,
    path TEXT NOT NULL,
    sha256 TEXT NOT NULL,
    bytes BIGINT NOT NULL,
    rows BIGINT NOT NULL,
    actor TEXT NOT NULL,
    reason TEXT NOT NULL,
    created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    table_name TEXT NOT NULL DEFAULT 'history_sample'
);
CREATE TABLE IF NOT EXISTS report_document (
    id BIGSERIAL PRIMARY KEY,
    report_id TEXT NOT NULL,
    revision INTEGER NOT NULL,
    content_hash TEXT NOT NULL,
    installation_id TEXT NOT NULL,
    period_start TIMESTAMPTZ NOT NULL,
    period_end TIMESTAMPTZ NOT NULL,
    template_id TEXT NOT NULL DEFAULT '',
    actor TEXT NOT NULL,
    reason TEXT NOT NULL DEFAULT '',
    payload JSONB NOT NULL,
    created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    UNIQUE (report_id, revision)
);
CREATE TABLE IF NOT EXISTS report_export (
    id BIGSERIAL PRIMARY KEY,
    export_id TEXT NOT NULL UNIQUE,
    report_id TEXT NOT NULL,
    revision INTEGER NOT NULL,
    format TEXT NOT NULL,
    sha256 TEXT NOT NULL,
    bytes BIGINT NOT NULL,
    actor TEXT NOT NULL,
    manifest JSONB NOT NULL,
    created_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
ALTER TABLE history_sample ADD COLUMN IF NOT EXISTS value_numeric NUMERIC;
CREATE INDEX IF NOT EXISTS history_sample_scope_time
    ON history_sample (installation_id, asset_id, magnitude, time_ns);
CREATE INDEX IF NOT EXISTS history_sample_session_time
    ON history_sample (session_id, time_ns);
CREATE INDEX IF NOT EXISTS history_sample_wall_time
    ON history_sample USING BRIN (wall_time);
CREATE INDEX IF NOT EXISTS history_state_scope_time
    ON history_state_interval (installation_id, asset_id, start_ns);
CREATE INDEX IF NOT EXISTS history_event_scope_time
    ON history_event_projection (installation_id, asset_id, time_ns);
CREATE INDEX IF NOT EXISTS history_gap_scope_time
    ON history_gap (installation_id, start_ns);
CREATE UNIQUE INDEX IF NOT EXISTS history_gap_gap_id
    ON history_gap (gap_id);
CREATE INDEX IF NOT EXISTS report_document_scope_period
    ON report_document (installation_id, period_start, period_end);
CREATE INDEX IF NOT EXISTS report_export_report
    ON report_export (report_id, revision, format);
"""


HISTORY_TABLES = frozenset({
    "history_sample", "history_state_interval", "history_event_projection",
    "history_gap", "report_document", "report_export", "history_session",
    "history_archive", "history_retention_policy",
})

SELECT_ORDERS = frozenset({
    ("history_sample", "time_ns, id"),
    ("history_state_interval", "start_ns, id"),
    ("history_event_projection", "time_ns, id"),
    ("history_gap", "start_ns"),
    ("report_document", "period_start DESC, report_id, revision DESC"),
    ("report_export", "created_at DESC"),
})

ARCHIVE_TIME_SQL = {
    "history_sample": "time_ns < %s",
    "history_state_interval": "start_ns < %s",
    "history_event_projection": "time_ns < %s",
    "history_gap": "start_ns < %s",
    "report_export": "created_at < to_timestamp(%s/1e9)",
    "report_document": "period_end < to_timestamp(%s/1e9)",
}


def _normalize(value: Any) -> Any:
    if isinstance(value, bytes):
        return value.decode("utf-8", errors="replace")
    if isinstance(value, datetime):
        return value.isoformat()
    if isinstance(value, dict):
        return {key: _normalize(item) for key, item in value.items()}
    if isinstance(value, (list, tuple)):
        return [_normalize(item) for item in value]
    return value


def _row(record) -> dict[str, Any]:
    return _normalize(dict(record))


class InMemoryHistoryStore:
    """Degraded-mode store with the same contract as PostgreSQL."""

    persistent = False
    backend = "memory"

    def __init__(self) -> None:
        self.last_error = ""
        self.sessions: list[dict[str, Any]] = []
        self.samples: list[dict[str, Any]] = []
        self.intervals: list[dict[str, Any]] = []
        self.events: list[dict[str, Any]] = []
        self.gaps: list[dict[str, Any]] = []
        self.archives: list[dict[str, Any]] = []
        self.reports: list[dict[str, Any]] = []
        self.exports: list[dict[str, Any]] = []
        self.policies: dict[str, dict[str, Any]] = {
            "samples": {"enabled": True, "days": 90},
            "aggregates": {"enabled": True, "days": 730},
            "events": {"enabled": True, "days": 365},
            "reports": {"enabled": True, "days": 1825},
        }

    def initialize(self) -> bool:
        return True

    def available(self) -> bool:
        return True

    def create_session(self, session: dict[str, Any]) -> None:
        validate_session(session)
        if not any(item["session_id"] == session["session_id"] for item in self.sessions):
            self.sessions.append(dict(session))

    def update_session(self, session_id: str, *, ended_ns: int, ended_at: str) -> None:
        for session in self.sessions:
            if session["session_id"] == session_id:
                session["ended_ns"] = int(ended_ns)
                session["ended_at"] = ended_at
                return

    def append_samples(self, samples: list[dict[str, Any]]) -> int:
        known = {item["sample_id"] for item in self.samples}
        added = 0
        for sample in samples:
            validate_sample(sample)
            if sample["sample_id"] in known:
                continue
            self.samples.append(dict(sample))
            known.add(sample["sample_id"])
            added += 1
        return added

    def append_state_intervals(self, intervals: list[dict[str, Any]]) -> int:
        by_id = {item["interval_id"]: item for item in self.intervals}
        added = 0
        for interval in intervals:
            validate_state_interval(interval)
            existing = by_id.get(interval["interval_id"])
            if existing is not None:
                existing["end_ns"] = interval["end_ns"]
                existing["end_at"] = interval["end_at"]
                existing["quality"] = interval["quality"]
                continue
            self.intervals.append(dict(interval))
            by_id[interval["interval_id"]] = self.intervals[-1]
            added += 1
        return added

    def append_events(self, events: list[dict[str, Any]]) -> int:
        known = {item["source_event_id"] for item in self.events}
        added = 0
        for event in events:
            if event["source_event_id"] in known:
                continue
            self.events.append(dict(event))
            known.add(event["source_event_id"])
            added += 1
        return added

    def record_gap(self, gap: dict[str, Any]) -> None:
        self.gaps.append(dict(gap))

    def list_sessions(self, limit: int = 50) -> list[dict[str, Any]]:
        return sorted(self.sessions, key=lambda item: item["started_ns"], reverse=True)[:limit]

    def get_session(self, session_id: str) -> dict[str, Any] | None:
        return next((item for item in self.sessions if item["session_id"] == session_id), None)

    def _filtered(
        self,
        records: list[dict[str, Any]],
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        axis_ids: list[str] | None,
        magnitudes: list[str] | None,
        session_id: str | None,
        start_ns: int | None,
        end_ns: int | None,
        statuses: list[str] | None,
        time_key: str,
    ) -> list[dict[str, Any]]:
        selected = []
        for record in records:
            if record.get("installation_id") != installation_id:
                continue
            if asset_ids and record.get("asset_id") not in asset_ids:
                continue
            if axis_ids and record.get("axis_id") not in axis_ids:
                continue
            if magnitudes and record.get("magnitude") not in magnitudes:
                continue
            if session_id and record.get("session_id") != session_id:
                continue
            if start_ns is not None and int(record.get(time_key, 0)) < start_ns:
                continue
            if end_ns is not None and int(record.get(time_key, 0)) >= end_ns:
                continue
            if statuses and record.get("sample_status") not in statuses:
                continue
            selected.append(record)
        selected.sort(key=lambda item: (int(item.get(time_key, 0)), int(item.get("id", 0))))
        return selected

    def query_samples(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None = None,
        axis_ids: list[str] | None = None,
        magnitudes: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        statuses: list[str] | None = None,
        limit: int = 500,
        cursor: str | None = None,
    ) -> dict[str, Any]:
        records = self._filtered(
            self.samples,
            installation_id=installation_id,
            asset_ids=asset_ids,
            axis_ids=axis_ids,
            magnitudes=magnitudes,
            session_id=session_id,
            start_ns=start_ns,
            end_ns=end_ns,
            statuses=statuses,
            time_key="time_ns",
        )
        records = [item for item in records if _wall_ok(item.get("wall_time"), start_wall, end_wall)]
        offset = 0
        if cursor:
            try:
                offset = int(cursor)
            except ValueError:
                offset = 0
        page = records[offset : offset + limit + 1]
        truncated = len(page) > limit
        return {
            "records": page[:limit],
            "truncated": truncated,
            "cursor": str(offset + limit) if truncated else None,
            "total_known": len(records),
        }

    def query_states(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None = None,
        axis_ids: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        limit: int = 500,
    ) -> dict[str, Any]:
        records = self._filtered(
            self.intervals,
            installation_id=installation_id,
            asset_ids=asset_ids,
            axis_ids=axis_ids,
            magnitudes=None,
            session_id=session_id,
            start_ns=start_ns,
            end_ns=end_ns,
            statuses=None,
            time_key="start_ns",
        )
        records = [item for item in records if end_ns is None or int(item["start_ns"]) < end_ns]
        records = [item for item in records if _interval_wall_ok(item, start_wall, end_wall)]
        return {"records": records[:limit], "truncated": len(records) > limit, "total_known": len(records)}

    def query_events(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        event_type: str | None = None,
        severity: str | None = None,
        limit: int = 500,
    ) -> dict[str, Any]:
        records = []
        for event in self.events:
            if event.get("installation_id") != installation_id:
                continue
            if asset_ids and event.get("asset_id") not in asset_ids:
                continue
            if session_id and event.get("session_id") != session_id:
                continue
            if start_ns is not None and int(event.get("time_ns", 0)) < start_ns:
                continue
            if end_ns is not None and int(event.get("time_ns", 0)) >= end_ns:
                continue
            if event_type and event.get("event_type") != event_type:
                continue
            if severity and event.get("severity") != severity:
                continue
            if not _wall_ok(event.get("wall_time"), start_wall, end_wall):
                continue
            records.append(event)
        records.sort(key=lambda item: (int(item.get("time_ns", 0)), int(item.get("id", 0))))
        return {"records": records[:limit], "truncated": len(records) > limit, "total_known": len(records)}

    def sample_statistics(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        magnitudes: list[str],
        start_wall: str,
        end_wall: str,
        session_id: str | None = None,
    ) -> dict[str, dict[str, Any]]:
        selected = [
            item
            for item in self.samples
            if item.get("installation_id") == installation_id
            and (not asset_ids or item.get("asset_id") in asset_ids)
            and (not session_id or item.get("session_id") == session_id)
            and item.get("magnitude") in magnitudes
            and _wall_ok(item.get("wall_time"), start_wall, end_wall)
        ]
        result: dict[str, dict[str, Any]] = {}
        for magnitude in magnitudes:
            rows = [item for item in selected if item.get("magnitude") == magnitude]
            valid = [item for item in rows if item.get("sample_status") == "valid" and item.get("value") is not None]
            values = [Decimal(str(item["value"])) for item in valid]
            stats = _stats(values)
            total = len(rows)
            count = len(valid)
            modes = [str(item.get("data_mode", "desconocido")) for item in rows]
            mode = max(set(modes), key=modes.count) if modes else "desconocido"
            result[magnitude] = {
                "total": total,
                "valid": count,
                "stale": sum(1 for item in rows if item.get("sample_status") == "stale"),
                "invalid": sum(1 for item in rows if item.get("sample_status") == "invalid"),
                "absent": sum(1 for item in rows if item.get("sample_status") == "absent"),
                "coverage": decimal_text(Decimal(count) / Decimal(total)) if total else None,
                "quality": "valida" if total and count == total else ("parcial" if count else "no_valida"),
                "data_mode": mode,
                **stats,
            }
        return result

    def sample_series(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        magnitudes: list[str],
        start_wall: str,
        end_wall: str,
        granularity: str,
        timezone_name: str,
        method: str = "mean",
    ) -> list[dict[str, Any]]:
        grouped: dict[tuple[str, str], list[dict[str, Any]]] = {}
        for item in self.samples:
            if item.get("installation_id") != installation_id:
                continue
            if asset_ids and item.get("asset_id") not in asset_ids:
                continue
            if item.get("magnitude") not in magnitudes:
                continue
            if not _wall_ok(item.get("wall_time"), start_wall, end_wall):
                continue
            try:
                parsed = datetime.fromisoformat(str(item["wall_time"]).replace("Z", "+00:00"))
            except ValueError:
                continue
            bucket = bucket_start(parsed, granularity, timezone_name).isoformat()
            grouped.setdefault((str(item["magnitude"]), bucket), []).append(item)
        output = []
        for (magnitude, bucket), rows in sorted(grouped.items()):
            valid = [Decimal(str(item["value"])) for item in rows if item.get("sample_status") == "valid" and item.get("value") is not None]
            if not valid:
                value = None
            elif method == "sum":
                value = decimal_text(sum(valid, Decimal("0")))
            elif method == "max":
                value = decimal_text(max(valid))
            elif method == "min":
                value = decimal_text(min(valid))
            elif method == "count":
                value = str(len(valid))
            else:
                value = decimal_text(sum(valid, Decimal("0")) / Decimal(len(valid)))
            output.append(
                {
                    "magnitude": magnitude,
                    "bucket_start": bucket,
                    "value": value,
                    "count": len(valid),
                    "coverage": decimal_text(Decimal(len(valid)) / Decimal(len(rows))) if rows else None,
                    "quality": "valida" if rows and len(valid) == len(rows) else ("parcial" if valid else "no_valida"),
                }
            )
        return output

    @staticmethod
    def _power_identity(item: dict[str, Any]) -> tuple[str, str, str, int]:
        """Full electrical identity: session, axis, asset and instant.

        Installation is fixed by the query; magnitude selects the channel side
        (current or bus voltage). Session and axis prevent pairing measurements
        from different runs or drives that happen to share ``time_ns``.
        """
        return (
            str(item.get("session_id", "")),
            str(item.get("axis_id", "")),
            str(item.get("asset_id", "")),
            int(item.get("time_ns", 0)),
        )

    def paired_power(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        start_wall: str,
        end_wall: str,
    ) -> dict[str, Any]:
        current = {
            self._power_identity(item): item
            for item in self.samples
            if item.get("installation_id") == installation_id
            and item.get("magnitude") == "current_a"
            and item.get("sample_status") == "valid"
            and item.get("value") is not None
            and _wall_ok(item.get("wall_time"), start_wall, end_wall)
            and (not asset_ids or item.get("asset_id") in asset_ids)
        }
        voltage = {
            self._power_identity(item): item
            for item in self.samples
            if item.get("installation_id") == installation_id
            and item.get("magnitude") == "bus_voltage_v"
            and item.get("sample_status") == "valid"
            and item.get("value") is not None
            and _wall_ok(item.get("wall_time"), start_wall, end_wall)
            and (not asset_ids or item.get("asset_id") in asset_ids)
        }
        output = []
        for key in sorted(set(current) & set(voltage)):
            session_id, axis_id, asset_id, time_ns = key
            amp = Decimal(str(current[key]["value"]))
            volt = Decimal(str(voltage[key]["value"]))
            output.append(
                {
                    "session_id": session_id,
                    "axis_id": axis_id,
                    "asset_id": asset_id,
                    "time_ns": time_ns,
                    "wall_time": current[key]["wall_time"],
                    "power_w": decimal_text(volt * amp),
                    "voltage_v": decimal_text(volt),
                    "current_a": decimal_text(amp),
                    "data_mode": current[key].get("data_mode", "desconocido"),
                }
            )
        return {"records": output, "truncated": False}

    def query_gaps(
        self,
        *,
        installation_id: str,
        start_ns: int | None = None,
        end_ns: int | None = None,
    ) -> list[dict[str, Any]]:
        records = [
            item
            for item in self.gaps
            if item.get("installation_id") == installation_id
            and (start_ns is None or int(item["end_ns"]) > start_ns)
            and (end_ns is None or int(item["start_ns"]) < end_ns)
        ]
        records.sort(key=lambda item: int(item["start_ns"]))
        return records

    def coverage(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        start_ns: int,
        end_ns: int,
    ) -> dict[str, Any]:
        intervals = [
            item
            for item in self.intervals
            if item.get("installation_id") == installation_id
            and (not asset_ids or item.get("asset_id") in asset_ids)
            and int(item["end_ns"]) > start_ns
            and int(item["start_ns"]) < end_ns
        ]
        gaps = self.query_gaps(installation_id=installation_id, start_ns=start_ns, end_ns=end_ns)
        covered = union_duration(intervals, start_ns, end_ns)
        dropped = sum(int(item.get("dropped", 0)) for item in gaps)
        return coverage_record(
            start_ns=start_ns,
            end_ns=end_ns,
            covered_ns=covered,
            gaps=gaps,
            dropped=dropped,
        )

    def retention_status(self) -> dict[str, Any]:
        return {
            "backend": self.backend,
            "samples": len(self.samples),
            "intervals": len(self.intervals),
            "events": len(self.events),
            "gaps": len(self.gaps),
            "reports": len(self.reports),
            "exports": len(self.exports),
            "policies": {key: dict(value) for key, value in self.policies.items()},
        }

    def archive_and_purge(
        self,
        *,
        before_ns: int,
        actor: str,
        reason: str,
        archive_dir: str,
        installation_id: str = "lab",
    ) -> dict[str, Any]:
        selected = [item for item in self.samples if int(item["time_ns"]) < before_ns]
        if not selected:
            return {"archived": 0, "path": "", "sha256": "", "bytes": 0}
        Path(archive_dir).mkdir(parents=True, exist_ok=True)
        stamp = hashlib.sha256(f"{before_ns}:{len(selected)}".encode()).hexdigest()[:12]
        path = Path(archive_dir) / f"history-{stamp}.jsonl"
        payload = "".join(
            json.dumps(item, ensure_ascii=False, sort_keys=True) + "\n" for item in selected
        ).encode("utf-8")
        path.write_bytes(payload)
        sha256 = hashlib.sha256(payload).hexdigest()
        self.archives.append(
            {
                "archive_id": f"archive-{stamp}",
                "installation_id": installation_id,
                "category": "samples",
                "cutoff_ns": before_ns,
                "path": str(path),
                "sha256": sha256,
                "bytes": len(payload),
                "rows": len(selected),
                "actor": actor,
                "reason": reason,
            }
        )
        keep = [item for item in self.samples if int(item["time_ns"]) >= before_ns]
        self.samples = keep
        return {"archived": len(selected), "path": str(path), "sha256": sha256, "bytes": len(payload)}

    def save_report(self, document: dict[str, Any], *, actor: str, reason: str = "") -> dict[str, Any]:
        report_id = document["report_id"]
        revision = int(document["revision"])
        if any(item["report_id"] == report_id and item["revision"] == revision for item in self.reports):
            existing = next(item for item in self.reports if item["report_id"] == report_id and item["revision"] == revision)
            return {"report_id": report_id, "revision": revision, "content_hash": existing["content_hash"]}
        self.reports.append(
            {"report_id": report_id, "revision": revision, "content_hash": document["content_hash"], "document": dict(document), "actor": actor, "reason": reason}
        )
        return {"report_id": report_id, "revision": revision, "content_hash": document["content_hash"]}

    def list_reports(self, installation_id: str, limit: int = 50) -> list[dict[str, Any]]:
        selected = [item for item in self.reports if item["document"].get("scope", {}).get("installation_id") == installation_id]
        return sorted(selected, key=lambda item: (item["report_id"], item["revision"]), reverse=True)[:limit]

    def get_report(self, report_id: str, revision: int) -> dict[str, Any] | None:
        return next(
            (item for item in self.reports if item["report_id"] == report_id and int(item["revision"]) == revision),
            None,
        )

    def save_export(self, manifest: dict[str, Any], *, actor: str) -> None:
        self.exports.append({"manifest": dict(manifest), "actor": actor})

    def list_exports(self, report_id: str) -> list[dict[str, Any]]:
        return [item for item in self.exports if item["manifest"].get("report_id") == report_id]


def _sync_directory(path: Path) -> None:
    descriptor = os.open(path, os.O_RDONLY | os.O_DIRECTORY)
    try:
        os.fsync(descriptor)
    finally:
        os.close(descriptor)


class PostgresHistoryStore:
    persistent = True
    backend = "postgresql"

    def __init__(self, uri: str | None = None) -> None:
        self.uri = uri or os.environ.get("CONTROLCORE_PG_URI", "")
        self.last_error = ""
        self._writer = threading.local()

    def _connect(self):
        if psycopg is None:
            raise RuntimeError("psycopg is not installed")
        if not self.uri:
            raise RuntimeError("CONTROLCORE_PG_URI is not configured")
        return get_pool(self.uri, autocommit=True, row_factory=dict_row).connection()

    def _new_connection(self):
        if psycopg is None:
            raise RuntimeError("psycopg is not installed")
        if not self.uri:
            raise RuntimeError("CONTROLCORE_PG_URI is not configured")
        return psycopg.connect(
            self.uri,
            autocommit=True,
            connect_timeout=2,
            row_factory=dict_row if dict_row is not None else None,
        )

    @contextmanager
    def writer(self):
        """Keep one connection owned by the acquisition thread."""
        self._writer.active = True
        self._writer.connection = None
        try:
            yield
        finally:
            if self._writer.connection is not None:
                self._writer.connection.close()
            self._writer.active = False
            self._writer.connection = None

    @contextmanager
    def _write_connection(self):
        if not getattr(self._writer, "active", False):
            with self._connect() as connection:
                yield connection
            return
        connection = self._writer.connection
        if connection is None or connection.closed:
            connection = self._writer.connection = self._new_connection()
        yield connection

    @contextmanager
    def write_transaction(self):
        try:
            with self._write_connection() as connection, connection.transaction():
                yield
        except (psycopg.OperationalError, psycopg.InterfaceError):
            connection = getattr(self._writer, "connection", None)
            if connection is not None:
                connection.close()
                self._writer.connection = None
            raise

    def initialize(self) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(SCHEMA_SQL)
                    cursor.execute(
                        """
                        INSERT INTO history_retention_policy (category, enabled, days)
                        VALUES ('samples', true, 90),
                               ('aggregates', true, 730),
                               ('events', true, 365),
                               ('reports', true, 1825)
                        ON CONFLICT (category) DO NOTHING
                        """
                    )
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return False

    def available(self) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute("SELECT 1")
                    cursor.fetchone()
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return False

    def create_session(self, session: dict[str, Any]) -> None:
        validate_session(session)
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    """
                    INSERT INTO history_session
                        (session_id, installation_id, clock_domain, time_scale, seed,
                         origin, family, variant, configuration_version,
                         configuration_hash, scenario_ref, started_ns, started_at)
                    VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)
                    ON CONFLICT (session_id) DO NOTHING
                    """,
                    (
                        session["session_id"],
                        session["installation_id"],
                        session["clock_domain"],
                        str(session["time_scale"]),
                        None if session.get("seed") is None else str(session["seed"]),
                        session["origin"],
                        session.get("family", ""),
                        session.get("variant", ""),
                        int(session.get("configuration_version", 0)),
                        session.get("configuration_hash", ""),
                        session.get("scenario_ref"),
                        int(session["started_ns"]),
                        session["started_at"],
                    ),
                )

    def update_session(self, session_id: str, *, ended_ns: int, ended_at: str) -> None:
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    "UPDATE history_session SET ended_ns=%s, ended_at=%s WHERE session_id=%s",
                    (int(ended_ns), ended_at, session_id),
                )

    def append_samples(self, samples: list[dict[str, Any]]) -> int:
        if not samples:
            return 0
        for sample in samples:
            validate_sample(sample)
        with self._write_connection() as connection:
            with connection.cursor() as cursor:
                cursor.executemany(
                    """
                    INSERT INTO history_sample
                        (sample_id, session_id, installation_id, asset_id, axis_id,
                         magnitude, unit, time_ns, wall_time, sequence, value,
                         value_numeric, sample_status, quality, data_mode,
                         source_kind, source_ref)
                    VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)
                    ON CONFLICT (sample_id) DO NOTHING
                    """,
                    [
                        (
                            item["sample_id"], item["session_id"], item["installation_id"],
                            item["asset_id"], item.get("axis_id", ""), item["magnitude"],
                            item["unit"], int(item["time_ns"]), item["wall_time"],
                            int(item["sequence"]), item.get("value"),
                            (None if item.get("value") is None
                             else Decimal(str(item["value"]))),
                            item["sample_status"], item["quality"],
                            item["data_mode"], item["source_kind"],
                            item["source_ref"],
                        )
                        for item in samples
                    ],
                )
                return max(0, cursor.rowcount)

    def append_state_intervals(self, intervals: list[dict[str, Any]]) -> int:
        if not intervals:
            return 0
        for interval in intervals:
            validate_state_interval(interval)
        with self._write_connection() as connection:
            with connection.cursor() as cursor:
                cursor.executemany(
                    """
                    INSERT INTO history_state_interval
                        (interval_id, session_id, installation_id, asset_id, axis_id,
                         state, state_code, start_ns, end_ns, start_at, end_at,
                         quality, data_mode, source_kind, source_ref)
                    VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)
                    ON CONFLICT (interval_id) DO UPDATE SET
                        end_ns = EXCLUDED.end_ns,
                        end_at = EXCLUDED.end_at,
                        quality = EXCLUDED.quality,
                        data_mode = EXCLUDED.data_mode
                    """,
                    [
                        (
                            item["interval_id"], item["session_id"], item["installation_id"],
                            item["asset_id"], item.get("axis_id", ""), item["state"],
                            int(item["state_code"]), int(item["start_ns"]), int(item["end_ns"]),
                            item["start_at"], item["end_at"], item["quality"],
                            item["data_mode"], item["source_kind"], item["source_ref"],
                        )
                        for item in intervals
                    ],
                )
                return max(0, cursor.rowcount)

    def append_events(self, events: list[dict[str, Any]]) -> int:
        if not events:
            return 0
        with self._write_connection() as connection:
            with connection.cursor() as cursor:
                cursor.executemany(
                    """
                    INSERT INTO history_event_projection
                        (source_event_id, session_id, installation_id, asset_id,
                         axis_id, event_type, severity, state, code, cause, context,
                         correlation, time_ns, wall_time, source_kind, source_ref)
                    VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)
                    ON CONFLICT (source_event_id) DO NOTHING
                    """,
                    [
                        (
                            item["source_event_id"], item["session_id"], item["installation_id"],
                            item["asset_id"], item.get("axis_id", ""), item["event_type"],
                            item["severity"], item["state"], item.get("code", ""),
                            item.get("cause", ""), item.get("context", ""),
                            item.get("correlation", ""), int(item["time_ns"]),
                            item["wall_time"], item.get("source_kind", "event_log"),
                            item["source_ref"],
                        )
                        for item in events
                    ],
                )
                return max(0, cursor.rowcount)

    def record_gap(self, gap: dict[str, Any]) -> None:
        with self._write_connection() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    """
                    INSERT INTO history_gap
                        (gap_id, session_id, installation_id, asset_id, start_ns, end_ns,
                         cause, quality, dropped)
                    VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s)
                    ON CONFLICT (gap_id) DO NOTHING
                    """,
                    (
                        gap.get("gap_id"), gap["session_id"], gap["installation_id"],
                        gap.get("asset_id", ""), int(gap["start_ns"]),
                        int(gap["end_ns"]), gap["cause"], gap["quality"],
                        int(gap.get("dropped", 0)),
                    ),
                )
                return cursor.rowcount > 0

    def list_sessions(self, limit: int = 50) -> list[dict[str, Any]]:
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    "SELECT * FROM history_session ORDER BY started_ns DESC LIMIT %s",
                    (limit,),
                )
                return [_row(item) for item in cursor.fetchall()]

    def get_session(self, session_id: str) -> dict[str, Any] | None:
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute("SELECT * FROM history_session WHERE session_id=%s", (session_id,))
                row = cursor.fetchone()
                return None if row is None else _row(row)

    def _select(
        self,
        table: str,
        where: list[str],
        params: list[Any],
        *,
        order: str,
        limit: int,
    ) -> list[dict[str, Any]]:
        if table not in HISTORY_TABLES:
            raise ValueError("history table not allowed")
        if (table, order) not in SELECT_ORDERS:
            raise ValueError("history order not allowed")
        sql = f"SELECT * FROM {table}"
        if where:
            sql += " WHERE " + " AND ".join(where)
        sql += f" ORDER BY {order} LIMIT %s"
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(sql, (*params, limit))
                return [_row(item) for item in cursor.fetchall()]

    def query_samples(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None = None,
        axis_ids: list[str] | None = None,
        magnitudes: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        statuses: list[str] | None = None,
        limit: int = 500,
        cursor: str | None = None,
    ) -> dict[str, Any]:
        where = ["installation_id=%s"]
        params: list[Any] = [installation_id]
        if asset_ids:
            where.append("asset_id = ANY(%s)")
            params.append(asset_ids)
        if axis_ids:
            where.append("axis_id = ANY(%s)")
            params.append(axis_ids)
        if magnitudes:
            where.append("magnitude = ANY(%s)")
            params.append(magnitudes)
        if session_id:
            where.append("session_id=%s")
            params.append(session_id)
        if start_ns is not None:
            where.append("time_ns >= %s")
            params.append(int(start_ns))
        if end_ns is not None:
            where.append("time_ns < %s")
            params.append(int(end_ns))
        if start_wall is not None:
            where.append("wall_time >= %s")
            params.append(start_wall)
        if end_wall is not None:
            where.append("wall_time < %s")
            params.append(end_wall)
        if statuses:
            where.append("sample_status = ANY(%s)")
            params.append(statuses)
        if cursor:
            try:
                cursor_time, cursor_id = cursor.split(":", 1)
                where.append("(time_ns, id) > (%s, %s)")
                params.extend([int(cursor_time), int(cursor_id)])
            except ValueError:
                pass
        records = self._select("history_sample", where, params, order="time_ns, id", limit=limit + 1)
        truncated = len(records) > limit
        page = records[:limit]
        next_cursor = None
        if truncated and page:
            next_cursor = f"{page[-1]['time_ns']}:{page[-1]['id']}"
        return {"records": page, "truncated": truncated, "cursor": next_cursor, "total_known": None}

    def query_states(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None = None,
        axis_ids: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        limit: int = 500,
    ) -> dict[str, Any]:
        where = ["installation_id=%s", "end_ns > %s"]
        params: list[Any] = [installation_id, int(start_ns or 0)]
        if asset_ids:
            where.append("asset_id = ANY(%s)")
            params.append(asset_ids)
        if axis_ids:
            where.append("axis_id = ANY(%s)")
            params.append(axis_ids)
        if session_id:
            where.append("session_id=%s")
            params.append(session_id)
        if end_ns is not None:
            where.append("start_ns < %s")
            params.append(int(end_ns))
        if start_wall is not None:
            where.append("end_at > %s")
            params.append(start_wall)
        if end_wall is not None:
            where.append("start_at < %s")
            params.append(end_wall)
        records = self._select("history_state_interval", where, params, order="start_ns, id", limit=limit + 1)
        truncated = len(records) > limit
        return {"records": records[:limit], "truncated": truncated, "total_known": None}

    def query_events(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        event_type: str | None = None,
        severity: str | None = None,
        limit: int = 500,
    ) -> dict[str, Any]:
        where = ["installation_id=%s"]
        params: list[Any] = [installation_id]
        if asset_ids:
            where.append("asset_id = ANY(%s)")
            params.append(asset_ids)
        if session_id:
            where.append("session_id=%s")
            params.append(session_id)
        if start_ns is not None:
            where.append("time_ns >= %s")
            params.append(int(start_ns))
        if end_ns is not None:
            where.append("time_ns < %s")
            params.append(int(end_ns))
        if start_wall is not None:
            where.append("wall_time >= %s")
            params.append(start_wall)
        if end_wall is not None:
            where.append("wall_time < %s")
            params.append(end_wall)
        if event_type:
            where.append("event_type=%s")
            params.append(event_type)
        if severity:
            where.append("severity=%s")
            params.append(severity)
        records = self._select("history_event_projection", where, params, order="time_ns, id", limit=limit + 1)
        truncated = len(records) > limit
        return {"records": records[:limit], "truncated": truncated, "total_known": None}

    def sample_statistics(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        magnitudes: list[str],
        start_wall: str,
        end_wall: str,
        session_id: str | None = None,
    ) -> dict[str, dict[str, Any]]:
        where = ["installation_id=%s", "wall_time >= %s", "wall_time < %s", "magnitude = ANY(%s)"]
        params: list[Any] = [installation_id, start_wall, end_wall, magnitudes]
        if asset_ids:
            where.append("asset_id = ANY(%s)")
            params.append(asset_ids)
        if session_id:
            where.append("session_id=%s")
            params.append(session_id)
        sql = f"""
            SELECT magnitude,
                   count(*) AS total,
                   count(*) FILTER (WHERE sample_status = 'valid') AS valid,
                   count(*) FILTER (WHERE sample_status = 'stale') AS stale,
                   count(*) FILTER (WHERE sample_status = 'invalid') AS invalid,
                   count(*) FILTER (WHERE sample_status = 'absent') AS absent,
                   min(value_numeric) FILTER (WHERE sample_status = 'valid') AS minimum,
                   max(value_numeric) FILTER (WHERE sample_status = 'valid') AS maximum,
                   avg(value_numeric) FILTER (WHERE sample_status = 'valid') AS mean,
                   percentile_cont(0.5) WITHIN GROUP (ORDER BY value_numeric)
                       FILTER (WHERE sample_status = 'valid') AS p50,
                   percentile_cont(0.95) WITHIN GROUP (ORDER BY value_numeric)
                       FILTER (WHERE sample_status = 'valid') AS p95,
                   mode() WITHIN GROUP (ORDER BY data_mode) AS data_mode
            FROM history_sample
            WHERE {' AND '.join(where)}
            GROUP BY magnitude
        """
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(sql, params)
                rows = cursor.fetchall()
        result: dict[str, dict[str, Any]] = {}
        for row in rows:
            total = int(row["total"])
            count = int(row["valid"])
            result[str(row["magnitude"])] = {
                "total": total,
                "valid": count,
                "stale": int(row["stale"]),
                "invalid": int(row["invalid"]),
                "absent": int(row["absent"]),
                "coverage": decimal_text(Decimal(count) / Decimal(total)) if total else None,
                "quality": "valida" if total and count == total else ("parcial" if count else "no_valida"),
                "data_mode": str(row["data_mode"] or "desconocido"),
                "count": count,
                "minimum": decimal_text(row["minimum"]),
                "maximum": decimal_text(row["maximum"]),
                "mean": decimal_text(row["mean"]),
                "p50": decimal_text(row["p50"]),
                "p95": decimal_text(row["p95"]),
            }
        return result

    def sample_series(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        magnitudes: list[str],
        start_wall: str,
        end_wall: str,
        granularity: str,
        timezone_name: str,
        method: str = "mean",
    ) -> list[dict[str, Any]]:
        method_sql = {
            "sum": "sum(value_numeric)",
            "max": "max(value_numeric)",
            "min": "min(value_numeric)",
            "count": "count(*)",
            "mean": "avg(value_numeric)",
        }.get(method, "avg(value_numeric)")
        where = ["installation_id=%s", "wall_time >= %s", "wall_time < %s", "magnitude = ANY(%s)"]
        params: list[Any] = [installation_id, start_wall, end_wall, magnitudes]
        if asset_ids:
            where.append("asset_id = ANY(%s)")
            params.append(asset_ids)
        sql = f"""
            SELECT magnitude,
                   date_trunc(%s, wall_time AT TIME ZONE %s) AT TIME ZONE %s AS bucket_start,
                   {method_sql} FILTER (WHERE sample_status = 'valid') AS value,
                   count(*) FILTER (WHERE sample_status = 'valid') AS valid,
                   count(*) AS total
            FROM history_sample
            WHERE {' AND '.join(where)}
            GROUP BY magnitude, bucket_start
            ORDER BY bucket_start, magnitude
        """
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(sql, [granularity, timezone_name, timezone_name, *params])
                rows = cursor.fetchall()
        return [
            {
                "magnitude": str(row["magnitude"]),
                "bucket_start": row["bucket_start"].isoformat() if hasattr(row["bucket_start"], "isoformat") else str(row["bucket_start"]),
                "value": decimal_text(row["value"]),
                "count": int(row["valid"]),
                "coverage": decimal_text(Decimal(int(row["valid"])) / Decimal(int(row["total"]))) if int(row["total"]) else None,
                "quality": "valida" if int(row["total"]) and int(row["valid"]) == int(row["total"]) else ("parcial" if int(row["valid"]) else "no_valida"),
            }
            for row in rows
        ]

    def paired_power(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        start_wall: str,
        end_wall: str,
    ) -> dict[str, Any]:
        where = [
            "a.installation_id=%s",
            "b.installation_id=%s",
            "a.wall_time >= %s",
            "a.wall_time < %s",
            "b.wall_time >= %s",
            "b.wall_time < %s",
            "a.magnitude='current_a'",
            "b.magnitude='bus_voltage_v'",
            "a.sample_status='valid'",
            "b.sample_status='valid'",
            "a.value IS NOT NULL",
            "b.value IS NOT NULL",
        ]
        params: list[Any] = [installation_id, installation_id, start_wall, end_wall, start_wall, end_wall]
        if asset_ids:
            where.append("a.asset_id = ANY(%s)")
            where.append("b.asset_id = ANY(%s)")
            params.extend([asset_ids, asset_ids])
        sql = f"""
            SELECT a.session_id, a.axis_id, a.asset_id, a.time_ns, a.wall_time,
                   (b.value_numeric * a.value_numeric) AS power_w,
                   b.value_numeric AS voltage_v,
                   a.value_numeric AS current_a,
                   a.data_mode AS data_mode
            FROM history_sample a
            JOIN history_sample b
              ON a.session_id = b.session_id
             AND a.installation_id = b.installation_id
             AND a.asset_id = b.asset_id
             AND a.axis_id = b.axis_id
             AND a.time_ns = b.time_ns
            WHERE {' AND '.join(where)}
            ORDER BY a.session_id, a.asset_id, a.axis_id, a.time_ns
            LIMIT 50001
        """
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(sql, params)
                rows = cursor.fetchall()
        truncated = len(rows) > 50000
        records = [
            {
                "session_id": str(row["session_id"]),
                "axis_id": str(row["axis_id"] or ""),
                "asset_id": str(row["asset_id"]),
                "time_ns": int(row["time_ns"]),
                "wall_time": row["wall_time"].isoformat() if hasattr(row["wall_time"], "isoformat") else str(row["wall_time"]),
                "power_w": decimal_text(row["power_w"]),
                "voltage_v": decimal_text(row["voltage_v"]),
                "current_a": decimal_text(row["current_a"]),
                "data_mode": str(row["data_mode"]),
            }
            for row in rows[:50000]
        ]
        return {"records": records, "truncated": truncated}

    def query_gaps(
        self,
        *,
        installation_id: str,
        start_ns: int | None = None,
        end_ns: int | None = None,
    ) -> list[dict[str, Any]]:
        where = ["installation_id=%s"]
        params: list[Any] = [installation_id]
        if start_ns is not None:
            where.append("end_ns > %s")
            params.append(int(start_ns))
        if end_ns is not None:
            where.append("start_ns < %s")
            params.append(int(end_ns))
        return self._select("history_gap", where, params, order="start_ns", limit=5000)

    def coverage(
        self,
        *,
        installation_id: str,
        asset_ids: list[str] | None,
        start_ns: int,
        end_ns: int,
    ) -> dict[str, Any]:
        intervals = self.query_states(
            installation_id=installation_id,
            asset_ids=asset_ids,
            start_ns=start_ns,
            end_ns=end_ns,
            limit=5000,
        )["records"]
        gaps = self.query_gaps(installation_id=installation_id, start_ns=start_ns, end_ns=end_ns)
        covered = union_duration(intervals, start_ns, end_ns)
        dropped = sum(int(item.get("dropped", 0)) for item in gaps)
        return coverage_record(
            start_ns=start_ns,
            end_ns=end_ns,
            covered_ns=covered,
            gaps=gaps,
            dropped=dropped,
        )

    def retention_status(self) -> dict[str, Any]:
        with self._connect() as connection:
            with connection.cursor() as cursor:
                counts = {}
                for table in ("history_sample", "history_state_interval", "history_event_projection", "history_gap", "report_document", "report_export"):
                    if table not in HISTORY_TABLES:
                        raise ValueError("history table not allowed")
                    cursor.execute(f"SELECT count(*) AS total FROM {table}")
                    counts[table] = int(cursor.fetchone()["total"])
                cursor.execute("SELECT category, enabled, days FROM history_retention_policy")
                policies = {
                    str(row["category"]): {"enabled": bool(row["enabled"]), "days": int(row["days"])}
                    for row in cursor.fetchall()
                }
        return {
            "backend": self.backend,
            "samples": counts["history_sample"],
            "intervals": counts["history_state_interval"],
            "events": counts["history_event_projection"],
            "gaps": counts["history_gap"],
            "reports": counts["report_document"],
            "exports": counts["report_export"],
            "policies": policies,
        }

    def archive_and_purge(
        self,
        *,
        before_ns: int,
        actor: str,
        reason: str,
        archive_dir: str,
        installation_id: str = "lab",
    ) -> dict[str, Any]:
        block_size = 1000
        row_id = struct.Struct("!q")
        count = 0
        byte_count = 0
        checksum = hashlib.sha256()
        destination = Path(archive_dir)
        stamp = uuid4().hex
        archive_id = f"archive-{stamp}"
        lock_sql = "SELECT pg_advisory_lock(hashtext('controlcore.history.archive'), hashtext(%s))"
        path = destination / f"history-{stamp}.jsonl"
        temporary_path: Path | None = None
        published = False
        commit_started = False
        committed = False
        try:
            with self._connect() as connection, TemporaryFile() as ids:
                # Acquire the lock before taking the snapshot so a waiting run sees
                # its predecessor's commit. Closing the connection releases the lock.
                connection.execute(lock_sql, (installation_id,))
                connection.isolation_level = psycopg.IsolationLevel.REPEATABLE_READ
                with connection.transaction(), connection.cursor() as cursor:
                    with connection.cursor(name="history_archive_samples") as samples:
                        samples.execute(
                            """SELECT * FROM history_sample
                               WHERE installation_id = %s AND time_ns < %s
                               ORDER BY time_ns, id LIMIT 100000""",
                            (installation_id, int(before_ns)),
                        )
                        rows = samples.fetchmany(block_size)
                        if not rows:
                            return {"archived": 0, "path": "", "sha256": "", "bytes": 0}

                        # Sync each newly created directory entry before publishing the file.
                        missing = []
                        parent = destination.absolute()
                        while not parent.is_dir():
                            missing.append(parent)
                            if parent == parent.parent:
                                raise OSError(f"Cannot create archive directory: {destination}")
                            parent = parent.parent
                        for directory in reversed(missing):
                            directory.mkdir(exist_ok=True)
                            _sync_directory(directory.parent)

                        with NamedTemporaryFile(dir=destination, delete=False) as output:
                            temporary_path = Path(output.name)
                            while rows:
                                for row in rows:
                                    line = (json.dumps(
                                        _row(row), ensure_ascii=False, sort_keys=True, default=str,
                                    ) + "\n").encode("utf-8")
                                    output.write(line)
                                    checksum.update(line)
                                    byte_count += len(line)
                                    ids.write(row_id.pack(row["id"]))
                                count += len(rows)
                                rows = samples.fetchmany(block_size)
                            output.flush()
                            os.fsync(output.fileno())

                    sha256 = checksum.hexdigest()
                    with temporary_path.open("rb") as persisted:
                        if hashlib.file_digest(persisted, "sha256").hexdigest() != sha256:
                            raise OSError("History archive verification failed")
                    os.link(temporary_path, path)
                    published = True
                    temporary_path.unlink()
                    temporary_path = None
                    _sync_directory(destination)

                    cursor.execute(
                        """INSERT INTO history_archive
                           (archive_id, installation_id, category, cutoff_ns, path,
                            sha256, bytes, rows, actor, reason)
                           VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)""",
                        (archive_id, installation_id, "samples", int(before_ns),
                         str(path), sha256, byte_count, count, actor, reason),
                    )
                    # A concurrent change to a selected row aborts the whole
                    # transaction under REPEATABLE READ. New rows stay untouched.
                    ids.seek(0)
                    while block := ids.read(block_size * row_id.size):
                        selected = [item for (item,) in row_id.iter_unpack(block)]
                        cursor.execute("DELETE FROM history_sample WHERE id = ANY(%s)", (selected,))
                        if cursor.rowcount != len(selected):
                            raise RuntimeError("History archive deletion did not match archived rows")
                    commit_started = True
                committed = True
        except BaseException as error:
            if published and not committed:
                try:
                    keep_file = False
                    if commit_started:
                        with self._connect() as verification:
                            # Wait for the original session before checking committed data.
                            verification.execute(lock_sql, (installation_id,))
                            keep_file = verification.execute(
                                "SELECT 1 FROM history_archive WHERE archive_id = %s",
                                (archive_id,),
                            ).fetchone() is not None
                    if keep_file:
                        error.add_note(f"PostgreSQL committed history archive {archive_id}; file retained.")
                    else:
                        path.unlink()
                        _sync_directory(destination)
                except Exception as cleanup_error:
                    error.add_note(f"Could not reconcile history archive {archive_id}: {cleanup_error}")
            raise
        finally:
            if temporary_path is not None:
                temporary_path.unlink(missing_ok=True)
        return {"archived": count, "path": str(path), "sha256": sha256, "bytes": byte_count}

    def _archive_table(self, *, category: str, table: str, time_sql: str,
                       before_ns: int, archive_dir: str, actor: str,
                       reason: str, installation_id: str | None = None) -> dict[str, Any]:
        """Bounded archive/delete for one whitelisted table."""
        if table not in ARCHIVE_TIME_SQL or time_sql != ARCHIVE_TIME_SQL[table]:
            raise ValueError("archive table/time not allowed")
        block = 1000
        row_id = struct.Struct("!q")
        destination = Path(archive_dir)
        stamp = uuid4().hex
        archive_id = f"archive-{stamp}"
        path = destination / f"{category}-{table}-{stamp}.jsonl"
        temporary_path = None
        published = False
        count = 0
        byte_count = 0
        checksum = hashlib.sha256()
        sql = f"SELECT * FROM {table} WHERE {time_sql}"
        params: list[Any] = [before_ns]
        if installation_id is not None and table != "report_export":
            sql += " AND installation_id=%s"
            params.append(installation_id)
        sql += " ORDER BY id LIMIT 100000"
        destination.mkdir(parents=True, exist_ok=True)
        try:
            with self._connect() as connection:
                connection.execute(
                    "SELECT pg_advisory_lock(hashtext('controlcore.history.archive'), hashtext(%s))",
                    (f"{category}:{table}:{installation_id or ''}",),
                )
                try:
                    connection.isolation_level = psycopg.IsolationLevel.REPEATABLE_READ
                    with connection.transaction(), TemporaryFile() as ids:
                        with connection.cursor(name=f"archive_{table}") as cursor:
                            cursor.execute(sql, tuple(params))
                            rows = cursor.fetchmany(block)
                            if not rows:
                                return {"archived": 0, "path": "", "sha256": "", "bytes": 0}
                            with NamedTemporaryFile(dir=destination, delete=False) as output:
                                temporary_path = Path(output.name)
                                while rows:
                                    for row in rows:
                                        line = (json.dumps(_row(row), ensure_ascii=False,
                                                           sort_keys=True, default=str) + "\n").encode("utf-8")
                                        output.write(line)
                                        checksum.update(line)
                                        byte_count += len(line)
                                        ids.write(row_id.pack(row["id"]))
                                    count += len(rows)
                                    rows = cursor.fetchmany(block)
                                output.flush()
                                os.fsync(output.fileno())
                        sha256 = checksum.hexdigest()
                        with temporary_path.open("rb") as persisted:
                            if hashlib.file_digest(persisted, "sha256").hexdigest() != sha256:
                                raise OSError("archive verification failed")
                        os.link(temporary_path, path)
                        published = True
                        temporary_path.unlink()
                        temporary_path = None
                        _sync_directory(destination)
                        connection.execute(
                            "INSERT INTO history_archive "
                            "(archive_id, installation_id, category, cutoff_ns, path, sha256, "
                            "bytes, rows, actor, reason, table_name) "
                            "VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)",
                            (archive_id, installation_id or "all", category, int(before_ns),
                             str(path), sha256, byte_count, count, actor, reason, table),
                        )
                        ids.seek(0)
                        while chunk := ids.read(block * row_id.size):
                            selected = [item for (item,) in row_id.iter_unpack(chunk)]
                            connection.execute(f"DELETE FROM {table} WHERE id = ANY(%s)", (selected,))
                    return {"archived": count, "path": str(path), "sha256": sha256,
                            "bytes": byte_count, "archive_id": archive_id}
                finally:
                    connection.execute("SELECT pg_advisory_unlock_all()")
        except BaseException:
            if temporary_path is not None:
                temporary_path.unlink(missing_ok=True)
            if published:
                try:
                    with self._connect() as verification:
                        keep = verification.execute(
                            "SELECT 1 FROM history_archive WHERE archive_id=%s",
                            (archive_id,),
                        ).fetchone() is not None
                    if not keep:
                        path.unlink(missing_ok=True)
                except Exception:
                    pass
            raise

    def apply_retention(self, *, archive_dir: str, actor: str, reason: str,
                        now_ns: int | None = None,
                        installation_id: str = "lab") -> dict[str, Any]:
        now_ns = int(now_ns if now_ns is not None else time.time_ns())
        with self._connect() as connection:
            policies = connection.execute(
                "SELECT category, enabled, days FROM history_retention_policy"
            ).fetchall()
        result: dict[str, Any] = {}
        for row in policies:
            category = str(row["category"])
            if not row["enabled"]:
                result[category] = {"archived": 0, "skipped": True}
                continue
            cutoff = now_ns - int(row["days"]) * 86400 * 1_000_000_000
            if category == "samples":
                result[category] = self.archive_and_purge(
                    before_ns=cutoff, actor=actor, reason=reason,
                    archive_dir=archive_dir, installation_id=installation_id,
                )
            elif category == "aggregates":
                result[category] = self._archive_table(
                    category="aggregates", table="history_state_interval",
                    time_sql="start_ns < %s", before_ns=cutoff,
                    archive_dir=archive_dir, actor=actor, reason=reason,
                    installation_id=installation_id,
                )
            elif category == "events":
                first = self._archive_table(
                    category="events", table="history_event_projection",
                    time_sql="time_ns < %s", before_ns=cutoff,
                    archive_dir=archive_dir, actor=actor, reason=reason,
                    installation_id=installation_id,
                )
                second = self._archive_table(
                    category="events", table="history_gap",
                    time_sql="start_ns < %s", before_ns=cutoff,
                    archive_dir=archive_dir, actor=actor, reason=reason,
                    installation_id=installation_id,
                )
                result[category] = {"archived": first["archived"] + second["archived"],
                                    "archives": [first, second]}
            elif category == "reports":
                exports = self._archive_table(
                    category="reports", table="report_export",
                    time_sql="created_at < to_timestamp(%s/1e9)", before_ns=cutoff,
                    archive_dir=archive_dir, actor=actor, reason=reason,
                )
                documents = self._archive_table(
                    category="reports", table="report_document",
                    time_sql="period_end < to_timestamp(%s/1e9)", before_ns=cutoff,
                    archive_dir=archive_dir, actor=actor, reason=reason,
                    installation_id=installation_id,
                )
                result[category] = {"archived": exports["archived"] + documents["archived"],
                                    "archives": [exports, documents]}
        return result

    RESTORE_TABLES = {
        "history_sample": "sample_id",
        "history_state_interval": "interval_id",
        "history_event_projection": "source_event_id",
        "history_gap": "id",
        "report_document": ("report_id", "revision"),
        "report_export": "export_id",
    }
    RESTORE_ORDER = {
        "report_document": 0, "report_export": 1,
        "history_sample": 2, "history_state_interval": 2,
        "history_event_projection": 2, "history_gap": 2,
    }

    @staticmethod
    def _validate_restore_columns(
        table: str, columns: list[str], allowed: set[str]
    ) -> None:
        unknown = set(columns) - allowed
        if unknown:
            raise ValueError(f"archive column not allowed in {table}: {sorted(unknown)}")

    def restore_archives(self, archive_ids: list[str]) -> int:
        if not archive_ids:
            return 0
        with self._connect() as connection:
            rows = connection.execute(
                "SELECT archive_id, path, sha256, category, table_name "
                "FROM history_archive WHERE archive_id = ANY(%s)",
                (archive_ids,),
            ).fetchall()
        found = {row["archive_id"]: row for row in rows}
        if len(found) != len(set(archive_ids)):
            raise ValueError("archive not found")
        prepared = []
        for archive_id in archive_ids:
            row = found[archive_id]
            table = row["table_name"] or "history_sample"
            if table not in self.RESTORE_TABLES:
                raise ValueError("archive table not allowed")
            data = Path(row["path"]).read_bytes()
            if hashlib.sha256(data).hexdigest() != row["sha256"]:
                raise ValueError("archive checksum mismatch")
            records = [json.loads(line) for line in data.decode("utf-8").splitlines() if line]
            prepared.append((table, records))
        prepared.sort(key=lambda item: self.RESTORE_ORDER[item[0]])
        with self._connect() as connection:
            with connection.transaction(), connection.cursor() as cursor:
                def adapt(value):
                    if isinstance(value, (dict, list)) and Jsonb is not None:
                        return Jsonb(value)
                    return value

                for table, records in prepared:
                    pk = self.RESTORE_TABLES[table]
                    allowed = {
                        row["column_name"] for row in cursor.execute(
                            "SELECT column_name FROM information_schema.columns "
                            "WHERE table_name=%s",
                            (table,),
                        ).fetchall()
                    }
                    for record in records:
                        if not isinstance(record, dict):
                            raise ValueError("archive record must be an object")
                        columns = list(record.keys())
                        self._validate_restore_columns(table, columns, allowed)
                        sql = (f"INSERT INTO {table} ({','.join(columns)}) "
                               f"VALUES ({','.join(['%s'] * len(columns))})")
                        values = tuple(adapt(record.get(column)) for column in columns)
                        try:
                            with connection.transaction():
                                cursor.execute(sql, values)
                        except psycopg.errors.UniqueViolation:
                            if isinstance(pk, tuple):
                                existing = cursor.execute(
                                    f"SELECT * FROM {table} WHERE {pk[0]}=%s AND {pk[1]}=%s",
                                    (record[pk[0]], record[pk[1]]),
                                ).fetchone()
                            else:
                                existing = cursor.execute(
                                    f"SELECT * FROM {table} WHERE {pk}=%s",
                                    (record[pk],),
                                ).fetchone()
                            if existing is None:
                                raise ValueError("restore identity conflict")
                            normalized = _row(existing)

                            def same(left, right):
                                if isinstance(left, (dict, list)) or isinstance(right, (dict, list)):
                                    return (json.dumps(left, sort_keys=True, default=str) ==
                                            json.dumps(right, sort_keys=True, default=str))
                                return str(left) == str(right)

                            if any(not same(normalized.get(column), record.get(column))
                                   for column in columns if column != "recorded_at"):
                                raise ValueError("restore identity conflict")
                for table in {item[0] for item in prepared}:
                    cursor.execute(
                        "SELECT setval(pg_get_serial_sequence(%s, 'id'), "
                        "COALESCE((SELECT MAX(id) FROM " + table + "), 1))",
                        (table,),
                    )
        return sum(len(records) for _, records in prepared)

    def restore_archive(self, archive_id: str) -> int:
        return self.restore_archives([archive_id])

    def save_report(self, document: dict[str, Any], *, actor: str, reason: str = "") -> dict[str, Any]:
        period = document["period"]
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    """
                    INSERT INTO report_document
                        (report_id, revision, content_hash, installation_id,
                         period_start, period_end, template_id, actor, reason, payload)
                    VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)
                    ON CONFLICT (report_id, revision) DO NOTHING
                    RETURNING revision
                    """,
                    (
                        document["report_id"], int(document["revision"]),
                        document["content_hash"],
                        document["scope"]["installation_id"],
                        period["start"], period["end"],
                        document["template"]["template_id"],
                        actor, reason, Jsonb(document),
                    ),
                )
                row = cursor.fetchone()
                if row is not None:
                    return {"report_id": document["report_id"], "revision": int(row["revision"]), "content_hash": document["content_hash"]}
                cursor.execute(
                    "SELECT revision FROM report_document WHERE report_id=%s AND revision=%s",
                    (document["report_id"], int(document["revision"])),
                )
                existing = cursor.fetchone()
                return {"report_id": document["report_id"], "revision": int(existing["revision"]) if existing else int(document["revision"]), "content_hash": document["content_hash"]}

    def list_reports(self, installation_id: str, limit: int = 50) -> list[dict[str, Any]]:
        return self._select(
            "report_document",
            ["installation_id=%s"],
            [installation_id],
            order="period_start DESC, report_id, revision DESC",
            limit=limit,
        )

    def get_report(self, report_id: str, revision: int) -> dict[str, Any] | None:
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    "SELECT * FROM report_document WHERE report_id=%s AND revision=%s",
                    (report_id, revision),
                )
                row = cursor.fetchone()
                return None if row is None else _row(row)

    def save_export(self, manifest: dict[str, Any], *, actor: str) -> None:
        with self._connect() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    """
                    INSERT INTO report_export
                        (export_id, report_id, revision, format, sha256, bytes,
                         actor, manifest)
                    VALUES (%s,%s,%s,%s,%s,%s,%s,%s)
                    ON CONFLICT (export_id) DO NOTHING
                    """,
                    (
                        manifest["export_id"], manifest["report_id"],
                        int(manifest["revision"]), manifest["format"],
                        manifest["files"][0]["sha256"],
                        int(manifest["files"][0]["bytes"]),
                        actor, Jsonb(manifest),
                    ),
                )

    def list_exports(self, report_id: str) -> list[dict[str, Any]]:
        return self._select(
            "report_export",
            ["report_id=%s"],
            [report_id],
            order="created_at DESC",
            limit=200,
        )
