"""B40 history contracts: validation, canonicalization and time handling.

These contracts are owned by ControlCore. They do not contain vendor names,
foreign contracts or control logic. Values are exact decimal strings; the
module never imputes zeros or converts missing measurements into valid data.
"""

from __future__ import annotations

import hashlib
import json
import re
from datetime import datetime, timedelta, timezone
from decimal import Decimal, InvalidOperation
from typing import Any
from zoneinfo import ZoneInfo, ZoneInfoNotFoundError

SCHEMA_VERSION = "controlcore.history/1"
STATUSES = frozenset({"completo", "parcial", "vacio", "no_disponible", "invalido"})
QUALITIES = frozenset({"valida", "parcial", "no_valida", "no_calculable"})
SAMPLE_STATUSES = frozenset({"valid", "stale", "invalid", "absent"})
DATA_MODES = frozenset({"fisico", "simulado", "desconocido"})
CLOCK_DOMAINS = frozenset({"real", "simulated", "accelerated", "paused"})
ORIGINS = frozenset({"real", "simulado", "banco", "importado"})
GRANULARITIES = frozenset({"none", "hour", "day", "week", "month", "year"})
ID_PATTERN = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$")
DECIMAL_PATTERN = re.compile(r"^-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?$")

MAGNITUDES: dict[str, str] = {
    "speed_rpm": "rpm",
    "reference_rpm": "rpm",
    "current_a": "A",
    "bus_voltage_v": "V",
    "motor_temperature_c": "°C",
    "power_temperature_c": "°C",
    "duty": "",
    "d_current_a": "A",
    "q_current_a": "A",
    "field_current_a": "A",
    "position_rad": "rad",
    "torque_reference_nm": "N·m",
}


class HistoryValidationError(ValueError):
    def __init__(self, code: str, message: str, *, path: str = "") -> None:
        super().__init__(message)
        self.code = code
        self.path = path

    def as_dict(self) -> dict[str, str]:
        return {"code": self.code, "message": str(self), "path": self.path}


def canonical_json(value: Any) -> str:
    return json.dumps(
        value,
        ensure_ascii=False,
        sort_keys=True,
        separators=(",", ":"),
        allow_nan=False,
    )


def sha256_hex(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def digest(value: Any) -> str:
    return "sha256:" + sha256_hex(canonical_json(value))


def new_id(prefix: str) -> str:
    # UUID text is stable and collision-resistant; the prefix is ControlCore-owned.
    import uuid

    return f"{prefix}-{uuid.uuid4().hex}"


def now_iso() -> str:
    return datetime.now(timezone.utc).isoformat()


def decimal_text(value: Any) -> str | None:
    if value is None:
        return None
    try:
        number = Decimal(str(value))
    except (InvalidOperation, ValueError) as error:
        raise HistoryValidationError("HISTORY_DECIMAL_INVALID", "Valor decimal inválido") from error
    if not number.is_finite():
        raise HistoryValidationError("HISTORY_DECIMAL_INVALID", "Valor no finito")
    text = format(number, "f")
    if "." in text:
        text = text.rstrip("0").rstrip(".")
    return text or "0"


def parse_instant(value: str) -> datetime:
    try:
        parsed = datetime.fromisoformat(str(value).replace("Z", "+00:00"))
    except ValueError as error:
        raise HistoryValidationError("HISTORY_INSTANT_INVALID", "Instante inválido") from error
    if parsed.tzinfo is None:
        raise HistoryValidationError("HISTORY_INSTANT_INVALID", "El instante requiere offset")
    return parsed


def parse_zone(name: str) -> ZoneInfo:
    try:
        return ZoneInfo(name)
    except (ZoneInfoNotFoundError, ValueError) as error:
        raise HistoryValidationError("HISTORY_TIMEZONE_INVALID", "Zona horaria inválida") from error


def validate_period(period: dict[str, Any]) -> dict[str, Any]:
    if not isinstance(period, dict):
        raise HistoryValidationError("HISTORY_PERIOD_INVALID", "Período requerido")
    try:
        start = parse_instant(period["start"])
        end = parse_instant(period["end"])
    except KeyError as error:
        raise HistoryValidationError("HISTORY_PERIOD_INVALID", "Período incompleto") from error
    if end <= start:
        raise HistoryValidationError("HISTORY_PERIOD_INVALID", "end debe ser posterior a start")
    zone_name = str(period.get("timezone", ""))
    parse_zone(zone_name)
    granularity = str(period.get("granularity", "none"))
    if granularity not in GRANULARITIES and not granularity.startswith("custom:"):
        raise HistoryValidationError("HISTORY_GRANULARITY_INVALID", "Granularidad no admitida")
    fold = period.get("dst_fold")
    if fold not in (None, "earlier", "later"):
        raise HistoryValidationError("HISTORY_TIMEZONE_AMBIGUOUS", "dst_fold inválido")
    return {
        "start": start.isoformat(),
        "end": end.isoformat(),
        "timezone": zone_name,
        "semi_open": True,
        "granularity": granularity,
        "dst_fold": fold,
        "start_ns": int(start.timestamp() * 1_000_000_000),
        "end_ns": int(end.timestamp() * 1_000_000_000),
    }


def validate_sample(sample: dict[str, Any]) -> dict[str, Any]:
    for key in (
        "sample_id", "session_id", "installation_id", "asset_id", "magnitude",
        "unit", "time_ns", "wall_time", "sequence", "sample_status", "quality",
        "data_mode", "source_kind", "source_ref",
    ):
        if key not in sample:
            raise HistoryValidationError("HISTORY_SCHEMA_INVALID", f"Campo requerido: {key}", path=f"/{key}")
    if sample["sample_status"] not in SAMPLE_STATUSES:
        raise HistoryValidationError("HISTORY_STATUS_INVALID", "sample_status inválido", path="/sample_status")
    if sample["quality"] not in QUALITIES:
        raise HistoryValidationError("HISTORY_QUALITY_INVALID", "quality inválido", path="/quality")
    if sample["data_mode"] not in DATA_MODES:
        raise HistoryValidationError("HISTORY_DATA_MODE_INVALID", "data_mode inválido", path="/data_mode")
    magnitude = str(sample["magnitude"])
    expected_unit = MAGNITUDES.get(magnitude)
    if expected_unit is None:
        raise HistoryValidationError("HISTORY_MAGNITUDE_UNKNOWN", "Magnitud desconocida", path="/magnitude")
    if str(sample["unit"]) != expected_unit:
        raise HistoryValidationError("HISTORY_UNIT_INVALID", "Unidad incompatible", path="/unit")
    value = sample.get("value")
    if sample["sample_status"] == "absent":
        if value is not None:
            raise HistoryValidationError("HISTORY_ABSENT_VALUE", "absent no admite valor", path="/value")
    elif value is not None:
        if not DECIMAL_PATTERN.match(str(value)):
            raise HistoryValidationError("HISTORY_DECIMAL_INVALID", "Valor no canónico", path="/value")
    if sample["sample_status"] == "valid" and value is None:
        raise HistoryValidationError("HISTORY_VALUE_MISSING", "valid requiere valor", path="/value")
    sample["value"] = None if value is None else str(value)
    return sample


def validate_state_interval(interval: dict[str, Any]) -> dict[str, Any]:
    for key in (
        "interval_id", "session_id", "installation_id", "asset_id", "state",
        "state_code", "start_ns", "end_ns", "start_at", "end_at", "quality",
        "data_mode", "source_kind", "source_ref",
    ):
        if key not in interval:
            raise HistoryValidationError("HISTORY_SCHEMA_INVALID", f"Campo requerido: {key}", path=f"/{key}")
    if int(interval["end_ns"]) < int(interval["start_ns"]):
        raise HistoryValidationError("HISTORY_INTERVAL_INVALID", "Intervalo negativo", path="/end_ns")
    if interval["quality"] not in QUALITIES:
        raise HistoryValidationError("HISTORY_QUALITY_INVALID", "quality inválido", path="/quality")
    if interval["data_mode"] not in DATA_MODES:
        raise HistoryValidationError("HISTORY_DATA_MODE_INVALID", "data_mode inválido", path="/data_mode")
    return interval


def validate_session(session: dict[str, Any]) -> dict[str, Any]:
    for key in (
        "session_id", "installation_id", "clock_domain", "time_scale", "origin",
        "started_ns", "started_at",
    ):
        if key not in session:
            raise HistoryValidationError("HISTORY_SCHEMA_INVALID", f"Campo requerido: {key}", path=f"/{key}")
    if session["clock_domain"] not in CLOCK_DOMAINS:
        raise HistoryValidationError("HISTORY_CLOCK_INVALID", "clock_domain inválido", path="/clock_domain")
    if session["origin"] not in ORIGINS:
        raise HistoryValidationError("HISTORY_ORIGIN_INVALID", "origin inválido", path="/origin")
    if session["clock_domain"] in ("simulated", "accelerated") and session.get("seed") is None:
        raise HistoryValidationError("HISTORY_SEED_REQUIRED", "La simulación requiere semilla", path="/seed")
    return session


def validate_query(query: dict[str, Any]) -> dict[str, Any]:
    if not query.get("installation_id"):
        raise HistoryValidationError("HISTORY_SCOPE_REQUIRED", "installation_id requerido", path="/installation_id")
    if not isinstance(query.get("period"), dict):
        raise HistoryValidationError("HISTORY_PERIOD_INVALID", "Período requerido", path="/period")
    validate_period(query["period"])
    limit = int(query.get("limit", 500))
    if limit < 1 or limit > 5000:
        raise HistoryValidationError("HISTORY_LIMIT_INVALID", "Límite fuera de rango", path="/limit")
    return query


def bucket_start(value: datetime, granularity: str, timezone_name: str) -> datetime:
    zone = parse_zone(timezone_name)
    local = value.astimezone(zone)
    if granularity == "none":
        return local.replace(tzinfo=zone)
    if granularity == "hour":
        local = local.replace(minute=0, second=0, microsecond=0)
    elif granularity == "day":
        local = local.replace(hour=0, minute=0, second=0, microsecond=0)
    elif granularity == "week":
        local = local.replace(hour=0, minute=0, second=0, microsecond=0)
        local -= timedelta(days=local.weekday())
    elif granularity == "month":
        local = local.replace(day=1, hour=0, minute=0, second=0, microsecond=0)
    elif granularity == "year":
        local = local.replace(month=1, day=1, hour=0, minute=0, second=0, microsecond=0)
    else:
        return local.replace(tzinfo=zone)
    return local


def bucket_end(value: datetime, granularity: str, timezone_name: str) -> datetime:
    if granularity == "none":
        return value
    if granularity == "hour":
        return value + timedelta(hours=1)
    if granularity == "day":
        return value + timedelta(days=1)
    if granularity == "week":
        return value + timedelta(days=7)
    if granularity in ("month", "year"):
        import calendar

        months = 1 if granularity == "month" else 12
        month = value.month - 1 + months
        year = value.year + month // 12
        month = month % 12 + 1
        day = min(value.day, calendar.monthrange(year, month)[1])
        return value.replace(year=year, month=month, day=day)
    if granularity.startswith("custom:"):
        return value + timedelta(seconds=int(granularity.split(":", 1)[1]))
    return value


def union_duration(intervals: list[dict[str, Any]], start_ns: int, end_ns: int) -> int:
    """Return the union duration of intervals clipped to ``[start_ns, end_ns)``."""
    ranges: list[tuple[int, int]] = []
    for interval in intervals:
        left = max(int(interval.get("start_ns", start_ns)), start_ns)
        right = min(int(interval.get("end_ns", end_ns)), end_ns)
        if right > left:
            ranges.append((left, right))
    if not ranges:
        return 0
    ranges.sort()
    total = 0
    current_start, current_end = ranges[0]
    for left, right in ranges[1:]:
        if left <= current_end:
            current_end = max(current_end, right)
        else:
            total += current_end - current_start
            current_start, current_end = left, right
    total += current_end - current_start
    return total


def coverage_record(
    *,
    start_ns: int,
    end_ns: int,
    covered_ns: int,
    gaps: list[dict[str, Any]],
    dropped: int,
) -> dict[str, Any]:
    expected = max(0, end_ns - start_ns)
    covered = max(0, min(covered_ns, expected))
    ratio = None if expected == 0 else decimal_text(Decimal(covered) / Decimal(expected))
    if ratio is None:
        status = "no_disponible"
    elif covered >= expected:
        status = "completo"
    elif covered > 0:
        status = "parcial"
    else:
        status = "vacio"
    return {
        "expected_ns": expected,
        "covered_ns": covered,
        "ratio": ratio,
        "status": status,
        "gaps": gaps,
        "dropped_samples": dropped,
    }
