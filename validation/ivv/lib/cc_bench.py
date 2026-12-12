"""Benchmark FamilyRuntime advance and snapshot in the product venv."""
from __future__ import annotations
import json
import resource
import statistics
import time

import controlcore_core as core


def main() -> int:
    rt = core.FamilyRuntime(); rt.select("pmsm", "spm")
    rt.command("enable"); rt.command("start", 600)
    times = []
    for _ in range(500):
        t0 = time.perf_counter_ns()
        rt.advance_ms(1)
        times.append((time.perf_counter_ns()-t0)/1e6)
    snaps = []
    for _ in range(500):
        t0 = time.perf_counter_ns()
        rt.snapshot()
        snaps.append((time.perf_counter_ns()-t0)/1e6)
    rss = resource.getrusage(resource.RUSAGE_SELF).ru_maxrss
    json.dump({
        "advance_ms": {"p50": statistics.median(times),
                       "p95": sorted(times)[int(0.95*len(times))-1],
                       "max": max(times)},
        "snapshot_ms": {"p50": statistics.median(snaps),
                        "p95": sorted(snaps)[int(0.95*len(snaps))-1],
                        "max": max(snaps)},
        "rss_kb": rss,
    }, __import__("sys").stdout, indent=2)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
