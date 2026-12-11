"""Production observability: structured logs and bounded request metrics.

The API must remain operable without an external agent. Logs are emitted as
one JSON object per line on stdout and metrics are kept in bounded counters so
memory does not grow with traffic. Neither replaces industrial diagnostics.
"""

from __future__ import annotations

import json
import logging
import os
import platform
import resource
import sys
import threading
import time
from collections import defaultdict

LATENCY_BUCKETS = (
    0.005,
    0.01,
    0.025,
    0.05,
    0.1,
    0.25,
    0.5,
    1.0,
    2.5,
    5.0,
    10.0,
)


class JsonFormatter(logging.Formatter):
    def format(self, record: logging.LogRecord) -> str:
        payload: dict[str, object] = {
            "ts": round(record.created, 3),
            "level": record.levelname,
            "logger": record.name,
            "event": record.getMessage(),
        }
        fields = getattr(record, "fields", None)
        if isinstance(fields, dict):
            payload.update(fields)
        if record.exc_info:
            payload["exception"] = self.formatException(record.exc_info)
        return json.dumps(payload, ensure_ascii=False, allow_nan=False)


def configure_logging() -> logging.Logger:
    """Configure the controlcore logger once; keep uvicorn loggers untouched."""
    logger = logging.getLogger("controlcore")
    if not logger.handlers:
        handler = logging.StreamHandler(sys.stdout)
        handler.setFormatter(JsonFormatter())
        logger.addHandler(handler)
        logger.propagate = False
    level_name = os.environ.get("CONTROLCORE_LOG_LEVEL", "INFO").upper()
    logger.setLevel(getattr(logging, level_name, logging.INFO))
    return logger


def _max_rss_bytes() -> int:
    value = int(resource.getrusage(resource.RUSAGE_SELF).ru_maxrss)
    # Darwin reports bytes; Linux reports KiB.
    return value if platform.system() == "Darwin" else value * 1024


logger = configure_logging()


def log_event(event: str, level: int = logging.INFO, **fields: object) -> None:
    logger.log(level, event, extra={"fields": fields})


class RequestMetrics:
    """Counters keyed by route template, bounded by the application routes."""

    def __init__(self) -> None:
        self._lock = threading.Lock()
        self._counts: dict[tuple[str, str, int], int] = defaultdict(int)
        self._latency_sum: dict[tuple[str, str], float] = defaultdict(float)
        self._latency_count: dict[tuple[str, str], int] = defaultdict(int)
        self._buckets: dict[tuple[str, str, float], int] = defaultdict(int)
        self._started = time.monotonic()
        self._active = 0

    def enter(self) -> None:
        with self._lock:
            self._active += 1

    def leave(self) -> None:
        with self._lock:
            self._active = max(0, self._active - 1)

    def observe(self, method: str, route: str, status_code: int,
                seconds: float) -> None:
        method = method.upper()
        route = route or "unmatched"
        with self._lock:
            self._counts[(method, route, status_code)] += 1
            self._latency_sum[(method, route)] += seconds
            self._latency_count[(method, route)] += 1
            for bound in LATENCY_BUCKETS:
                if seconds <= bound:
                    self._buckets[(method, route, bound)] += 1

    def render(self, postgres_up: bool) -> str:
        lines = [
            "# HELP controlcore_up API process is serving requests.",
            "# TYPE controlcore_up gauge",
            "controlcore_up 1",
            "# HELP controlcore_postgres_up Central PostgreSQL is reachable.",
            "# TYPE controlcore_postgres_up gauge",
            f"controlcore_postgres_up {1 if postgres_up else 0}",
            "# HELP controlcore_uptime_seconds Seconds since the process started.",
            "# TYPE controlcore_uptime_seconds gauge",
            f"controlcore_uptime_seconds {time.monotonic() - self._started:.3f}",
            "# HELP controlcore_active_requests Requests currently being served.",
            "# TYPE controlcore_active_requests gauge",
            f"controlcore_active_requests {self._active}",
            "# HELP controlcore_process_max_rss_bytes Maximum resident set size.",
            "# TYPE controlcore_process_max_rss_bytes gauge",
            f"controlcore_process_max_rss_bytes {_max_rss_bytes()}",
            "# HELP controlcore_requests_total Requests by method, route and status.",
            "# TYPE controlcore_requests_total counter",
        ]
        with self._lock:
            for (method, route, code), count in sorted(self._counts.items()):
                lines.append(
                    f'controlcore_requests_total{{method="{method}",'
                    f'route="{route}",status="{code}"}} {count}'
                )
            lines.extend(
                [
                    "# HELP controlcore_request_duration_seconds Request latency.",
                    "# TYPE controlcore_request_duration_seconds histogram",
                ]
            )
            for (method, route), count in sorted(self._latency_count.items()):
                labels = f'method="{method}",route="{route}"'
                for bound in LATENCY_BUCKETS:
                    value = self._buckets.get((method, route, bound), 0)
                    lines.append(
                        "controlcore_request_duration_seconds_bucket"
                        f'{{{labels},le="{bound}"}} {value}'
                    )
                lines.append(
                    "controlcore_request_duration_seconds_bucket"
                    f'{{{labels},le="+Inf"}} {count}'
                )
                lines.append(
                    "controlcore_request_duration_seconds_sum"
                    f'{{{labels}}} {self._latency_sum[(method, route)]:.6f}'
                )
                lines.append(
                    "controlcore_request_duration_seconds_count"
                    f'{{{labels}}} {count}'
                )
        return "\n".join(lines) + "\n"
