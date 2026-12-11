#!/usr/bin/env python3
"""Focused load and latency measurement for a running ControlCore API.

This is a measurement tool, not a benchmark of the motor core. It exercises
authenticated read endpoints, reports deterministic percentiles, and can run a
controlled burst to confirm the request limiter fails safe.
"""

from __future__ import annotations

import argparse
import asyncio
import json
import statistics
import subprocess
import time

import httpx

READS = (
    "/api/v1/state",
    "/api/v1/health",
    "/api/v1/alarms",
    "/api/v1/events?limit=50",
)


def percentile(values: list[float], fraction: float) -> float:
    if not values:
        return 0.0
    ordered = sorted(values)
    index = min(len(ordered) - 1, max(0, int(round(fraction * (len(ordered) - 1)))))
    return ordered[index]


def rss_kib(pid: int | None) -> int | None:
    if not pid:
        return None
    try:
        output = subprocess.check_output(
            ["ps", "-o", "rss=", "-p", str(pid)], text=True
        ).strip()
        return int(output) if output else None
    except (subprocess.SubprocessError, ValueError):
        return None


async def worker(client: httpx.AsyncClient, headers: dict[str, str],
                 deadline: float, latencies: list[float],
                 statuses: dict[str, int], lock: asyncio.Lock) -> None:
    index = 0
    while time.monotonic() < deadline:
        path = READS[index % len(READS)]
        index += 1
        started = time.perf_counter()
        try:
            response = await client.get(path, headers=headers)
            elapsed = time.perf_counter() - started
            key = str(response.status_code)
        except httpx.HTTPError:
            elapsed = time.perf_counter() - started
            key = "transport_error"
        async with lock:
            latencies.append(elapsed)
            statuses[key] = statuses.get(key, 0) + 1


async def burst(client: httpx.AsyncClient, headers: dict[str, str],
                count: int) -> dict[str, int]:
    statuses: dict[str, int] = {}

    async def one() -> None:
        try:
            response = await client.get("/api/v1/health", headers=headers)
            key = str(response.status_code)
        except httpx.HTTPError:
            key = "transport_error"
        statuses[key] = statuses.get(key, 0) + 1

    await asyncio.gather(*(one() for _ in range(count)))
    return statuses


async def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--base", default="http://127.0.0.1:8010")
    parser.add_argument("--user", default="operator")
    parser.add_argument("--password", default="operator-local")
    parser.add_argument("--duration", type=float, default=30.0)
    parser.add_argument("--concurrency", type=int, default=20)
    parser.add_argument("--burst", type=int, default=300)
    parser.add_argument("--pid", type=int, default=0)
    parser.add_argument("--out", default="")
    args = parser.parse_args()

    limits = httpx.Limits(
        max_connections=args.concurrency + 10,
        max_keepalive_connections=args.concurrency + 10,
    )
    timeout = httpx.Timeout(10.0)
    async with httpx.AsyncClient(
        base_url=args.base, limits=limits, timeout=timeout
    ) as client:
        login = await client.post(
            "/api/v1/auth/login",
            json={"username": args.user, "password": args.password},
        )
        login.raise_for_status()
        headers = {"Authorization": f"Bearer {login.json()['token']}"}

        cold: dict[str, float] = {}
        for path in READS:
            started = time.perf_counter()
            response = await client.get(path, headers=headers)
            response.raise_for_status()
            cold[path] = round(time.perf_counter() - started, 6)

        rss_before = rss_kib(args.pid)
        latencies: list[float] = []
        statuses: dict[str, int] = {}
        lock = asyncio.Lock()
        deadline = time.monotonic() + args.duration
        started = time.monotonic()
        await asyncio.gather(
            *(
                worker(client, headers, deadline, latencies, statuses, lock)
                for _ in range(args.concurrency)
            )
        )
        elapsed = time.monotonic() - started
        rss_after = rss_kib(args.pid)

        await asyncio.sleep(2.1)
        burst_statuses = await burst(client, headers, args.burst)

    errors = sum(
        count for code, count in statuses.items() if not code.startswith("2")
    )
    result = {
        "target": args.base,
        "duration_s": round(elapsed, 3),
        "concurrency": args.concurrency,
        "requests": len(latencies),
        "throughput_rps": round(len(latencies) / elapsed, 2),
        "errors": errors,
        "error_rate": round(errors / max(1, len(latencies)), 6),
        "statuses": statuses,
        "latency_s": {
            "mean": round(statistics.fmean(latencies), 6) if latencies else 0.0,
            "p50": round(percentile(latencies, 0.50), 6),
            "p95": round(percentile(latencies, 0.95), 6),
            "p99": round(percentile(latencies, 0.99), 6),
            "max": round(max(latencies), 6) if latencies else 0.0,
        },
        "cold_start_s": cold,
        "rss_kib_before": rss_before,
        "rss_kib_after": rss_after,
        "rss_growth_kib": (
            rss_after - rss_before
            if rss_before is not None and rss_after is not None
            else None
        ),
        "burst_statuses": burst_statuses,
    }
    text = json.dumps(result, indent=2, sort_keys=True)
    print(text)
    if args.out:
        with open(args.out, "w", encoding="utf-8") as handle:
            handle.write(text + "\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(asyncio.run(main()))
