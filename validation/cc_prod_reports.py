#!/usr/bin/env python3
"""Concurrent report/PDF/export measurement for CC-PROD.

Seeds a representative one-hour history in PostgreSQL and measures concurrent
CSV/PDF generation through the same service used by the API. Verifies document
and export integrity against the persisted SHA-256. Requires the
`CONTROLCORE_*_PASSWORD` test fixtures because it reuses the report fixture.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import resource
import statistics
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from datetime import timedelta
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "api"), str(ROOT / "api" / "tests")]

import psycopg

from service import RuntimeService
from test_reports import MAGNITUDES, request_body, seed_history


def percentile(values: list[float], fraction: float) -> float:
    if not values:
        return 0.0
    ordered = sorted(values)
    index = min(len(ordered) - 1, max(0, int(round(fraction * (len(ordered) - 1)))))
    return round(ordered[index], 3)


def seed_bulk(service: RuntimeService, start) -> None:
    samples = []
    for second in range(3600):
        wall = (start + timedelta(seconds=second)).isoformat()
        for magnitude, unit, value in MAGNITUDES:
            samples.append({
                "sample_id": f"bulk-{second}-{magnitude}",
                "session_id": "ses-report-01",
                "installation_id": "lab",
                "asset_id": "core-01",
                "axis_id": "axis-1",
                "magnitude": magnitude,
                "unit": unit,
                "time_ns": second * 1_000_000_000,
                "wall_time": wall,
                "sequence": second,
                "value": value,
                "sample_status": "valid",
                "quality": "valida",
                "data_mode": "simulado",
                "source_kind": "test",
                "source_ref": "bulk",
            })
    for offset in range(0, len(samples), 1000):
        service.history_store.append_samples(samples[offset:offset + 1000])


def run(args) -> dict:
    service = RuntimeService(autostep=False)
    start, end = seed_history(service)
    seed_bulk(service, start)
    body = request_body(start, end, "R-OPE-01")

    # Warm the engine once so the first call does not pay import/JIT cost.
    service.report_export(body, "csv", actor="bench")

    latencies: dict[str, list[float]] = {"csv": [], "pdf": []}
    sizes: dict[str, list[int]] = {"csv": [], "pdf": []}
    manifests: list[tuple[str, str, str, int]] = []
    errors: list[str] = []
    lock = threading.Lock()

    def one(index: int) -> None:
        fmt = "pdf" if index % 2 else "csv"
        started = time.perf_counter()
        try:
            data, media, name, manifest = service.report_export(
                dict(body), fmt, actor="bench"
            )
            elapsed = (time.perf_counter() - started) * 1000
            expected_media = "application/pdf" if fmt == "pdf" else "text/csv"
            if not media.startswith(expected_media):
                raise RuntimeError(f"unexpected media {media}")
            if manifest["files"][0]["sha256"] != "sha256:" + hashlib.sha256(data).hexdigest():
                raise RuntimeError("export hash mismatch")
            with lock:
                latencies[fmt].append(elapsed)
                sizes[fmt].append(len(data))
                manifests.append((manifest["export_id"], manifest["report_id"], manifest["files"][0]["sha256"], len(data)))
        except Exception as error:  # noqa: BLE001
            with lock:
                errors.append(str(error))

    rss_before = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    cpu_before = resource.getrusage(resource.RUSAGE_SELF)
    wall_started = time.perf_counter()
    with ThreadPoolExecutor(max_workers=args.threads) as pool:
        list(pool.map(one, range(args.exports)))
    wall = time.perf_counter() - wall_started
    cpu_after = resource.getrusage(resource.RUSAGE_SELF)
    rss_after = cpu_after.ru_maxrss

    with psycopg.connect(args.uri, autocommit=True) as connection:
        with connection.cursor() as cursor:
            cursor.execute("SELECT count(*) FROM report_document")
            documents = int(cursor.fetchone()[0])
            cursor.execute("SELECT count(*) FROM report_export")
            exports = int(cursor.fetchone()[0])
            cursor.execute("SELECT count(DISTINCT export_id), count(*) FROM report_export")
            distinct_exports, export_rows = cursor.fetchone()
            cursor.execute("SELECT count(*) FROM report_export WHERE bytes <= 0")
            empty_exports = int(cursor.fetchone()[0])

    verified = 0
    with psycopg.connect(args.uri) as connection:
        with connection.cursor() as cursor:
            cursor.execute("SELECT export_id, sha256, bytes FROM report_export")
            stored = {row[0]: (row[1], row[2]) for row in cursor.fetchall()}
    for export_id, _report_id, sha, size in manifests:
        if stored.get(export_id) == (sha, size):
            verified += 1

    return {
        "config": {
            "threads": args.threads,
            "exports": args.exports,
            "history_samples": 3600 * len(MAGNITUDES) + 61 * len(MAGNITUDES),
        },
        "wall_s": round(wall, 3),
        "throughput_exports_s": round(args.exports / wall, 2),
        "errors": errors,
        "csv": {
            "count": len(latencies["csv"]),
            "p50_ms": percentile(latencies["csv"], 0.50),
            "p95_ms": percentile(latencies["csv"], 0.95),
            "p99_ms": percentile(latencies["csv"], 0.99),
            "max_ms": percentile(latencies["csv"], 1.0),
            "mean_bytes": round(statistics.fmean(sizes["csv"])) if sizes["csv"] else 0,
        },
        "pdf": {
            "count": len(latencies["pdf"]),
            "p50_ms": percentile(latencies["pdf"], 0.50),
            "p95_ms": percentile(latencies["pdf"], 0.95),
            "p99_ms": percentile(latencies["pdf"], 0.99),
            "max_ms": percentile(latencies["pdf"], 1.0),
            "mean_bytes": round(statistics.fmean(sizes["pdf"])) if sizes["pdf"] else 0,
        },
        "cpu_s": round((cpu_after.ru_utime + cpu_after.ru_stime) - (cpu_before.ru_utime + cpu_before.ru_stime), 3),
        "max_rss_kib_before": rss_before,
        "max_rss_kib_after": rss_after,
        "integrity": {
            "report_documents": documents,
            "report_exports": exports,
            "distinct_export_ids": int(distinct_exports),
            "export_rows": int(export_rows),
            "empty_exports": empty_exports,
            "manifests_verified": verified,
            "manifests_expected": len(manifests),
        },
    }


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--uri", default=os.environ.get("CONTROLCORE_PG_URI", ""))
    parser.add_argument("--threads", type=int, default=8)
    parser.add_argument("--exports", type=int, default=16)
    parser.add_argument("--out", default="")
    args = parser.parse_args()
    if not args.uri:
        raise SystemExit("CONTROLCORE_PG_URI or --uri is required")
    result = run(args)
    text = json.dumps(result, indent=2, sort_keys=True, ensure_ascii=False)
    print(text)
    if args.out:
        Path(args.out).write_text(text + "\n", encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
