#!/usr/bin/env python3
"""Concurrent PostgreSQL write measurement for CC-PROD.

Measures project creation, revision saves, same-revision contention and
configuration persistence. Verifies audit chains, duplicate absence and
revision integrity. Requires an isolated PostgreSQL database and the
`CONTROLCORE_*_PASSWORD` test fixtures because it reuses the project fixture.
"""

from __future__ import annotations

import argparse
import json
import os
import resource
import statistics
import sys
import threading
import time
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path[:0] = [str(ROOT / "api"), str(ROOT / "api" / "tests")]

import psycopg

from engineering_store import PostgresEngineeringStore
from engineering_service import EngineeringService
from engineering_contract import EngineeringConflict
from test_engineering_projects import project_document


def percentile(values: list[float], fraction: float) -> float:
    if not values:
        return 0.0
    ordered = sorted(values)
    index = min(len(ordered) - 1, max(0, int(round(fraction * (len(ordered) - 1)))))
    return round(ordered[index], 3)


def measure(name: str, operation) -> dict:
    cpu = resource.getrusage(resource.RUSAGE_SELF)
    started = time.perf_counter()
    started_cpu = cpu.ru_utime + cpu.ru_stime
    operation()
    elapsed = time.perf_counter() - started
    cpu_used = resource.getrusage(resource.RUSAGE_SELF)
    cpu_seconds = (cpu_used.ru_utime + cpu_used.ru_stime) - started_cpu
    return {
        "operation": name,
        "wall_s": round(elapsed, 3),
        "cpu_s": round(cpu_seconds, 3),
        "errors": 0,
    }


def unique_document(index: int, assets: int) -> dict:
    document = project_document(assets=assets)
    project_id = f"prj-write-{index:05d}"
    document["record_id"] = project_id
    document["project"]["project_id"] = project_id
    document["project"]["code"] = f"W{index:05d}"
    document["project"]["name"] = f"Proyecto concurrente {index}"
    return document


REFERENCES = {
    "spatial_ids": ["sp:line-1"],
    "configuration_ids": ["cfg-001"],
    "scenario_ids": ["scn-001"],
}


def run(args) -> dict:
    store = PostgresEngineeringStore(args.uri)
    if not store.initialize():
        raise SystemExit(store.last_error)
    service = EngineeringService(None)
    service.store = store
    service.persistent = True

    docs = [unique_document(index, args.assets) for index in range(args.projects)]
    create_times: list[float] = []
    create_lock = threading.Lock()

    def create_one(document: dict) -> None:
        started = time.perf_counter()
        service.create_project(document, actor="bench", role="admin", references=REFERENCES)
        with create_lock:
            create_times.append((time.perf_counter() - started) * 1000)

    create_info = measure(
        "create_project",
        lambda: _run_threads(args.threads, docs, create_one),
    )

    save_docs = []
    for index in range(args.projects):
        base = project_document(assets=args.assets)
        project_id = f"prj-write-{index:05d}"
        base["record_id"] = project_id
        base["project"]["project_id"] = project_id
        base["project"]["code"] = f"W{index:05d}"
        base["project"]["name"] = "Revisión concurrente"
        save_docs.append(base)

    save_times: list[float] = []
    save_lock = threading.Lock()

    def save_one(index_doc):
        index, document = index_doc
        for revision in range(1, args.revisions + 1):
            document["project"]["name"] = f"Revisión {revision}"
            started = time.perf_counter()
            service.save_project(
                f"prj-write-{index:05d}",
                document,
                expected_revision=revision,
                actor="bench",
                role="admin",
                references=REFERENCES,
            )
            with save_lock:
                save_times.append((time.perf_counter() - started) * 1000)

    save_info = measure(
        "save_revisions",
        lambda: _run_threads(args.threads, list(enumerate(save_docs)), save_one),
    )

    # Same expected revision from several writers: exactly one wins.
    base = project_document(assets=args.assets)
    base["record_id"] = "prj-contended"
    base["project"]["project_id"] = "prj-contended"
    base["project"]["code"] = "CONTENDED"
    base["project"]["name"] = "Contención"
    service.create_project(base, actor="bench", role="admin", references=REFERENCES)
    contention = {"accepted": 0, "conflict": 0, "other": 0}
    contention_lock = threading.Lock()

    def contend(index: int):
        document = project_document(assets=args.assets)
        document["record_id"] = "prj-contended"
        document["project"]["project_id"] = "prj-contended"
        document["project"]["code"] = "CONTENDED"
        document["project"]["name"] = f"Contención {index}"
        try:
            service.save_project(
                "prj-contended", document, expected_revision=1,
                actor="bench", role="admin", references=REFERENCES,
            )
            key = "accepted"
        except EngineeringConflict:
            key = "conflict"
        except Exception:
            key = "other"
        with contention_lock:
            contention[key] += 1

    with ThreadPoolExecutor(max_workers=args.contention) as pool:
        list(pool.map(contend, range(args.contention)))

    contention_head = store.get("project", "prj-contended")
    contention_ok = (
        contention["accepted"] == 1
        and contention["conflict"] == args.contention - 1
        and contention["other"] == 0
        and int(contention_head["revision"]) == 2
    )

    audit_ok = store.verify_audit()
    audit_count = store.audit_count()

    # Configuration writes use the runtime service and its own audited store.
    from service import RuntimeService

    runtime = RuntimeService(autostep=False)
    if not runtime.db_available:
        raise RuntimeError("configuration persistence unavailable")
    config_times: list[float] = []
    config_errors: list[str] = []
    config_lock = threading.Lock()

    def change(index: int) -> None:
        value = round(0.0100 + index * 0.0001, 6)
        started = time.perf_counter()
        try:
            result = runtime.change_configuration(
                {"speed_kp": value}, "bench", 2, "CC-PROD write", f"AUTH-{index}", False
            )
            if not result["accepted"]:
                raise RuntimeError(result["rejection"])
            with config_lock:
                config_times.append((time.perf_counter() - started) * 1000)
        except Exception as error:  # noqa: BLE001
            with config_lock:
                config_errors.append(str(error))

    with ThreadPoolExecutor(max_workers=min(4, args.threads)) as pool:
        list(pool.map(change, range(args.config_writes)))

    with psycopg.connect(args.uri, autocommit=True) as connection:
        with connection.cursor() as cursor:
            cursor.execute(
                "SELECT count(*) FROM engineering_revision WHERE record_type='project'"
            )
            revisions = int(cursor.fetchone()[0])
            cursor.execute(
                "SELECT count(*) FROM (SELECT record_type, record_id, revision "
                "FROM engineering_revision GROUP BY 1,2,3 HAVING count(*) > 1) d"
            )
            duplicates = int(cursor.fetchone()[0])
            cursor.execute("SELECT count(*) FROM engineering_project")
            projects = int(cursor.fetchone()[0])
            cursor.execute(
                "SELECT numbackends FROM pg_stat_database WHERE datname=current_database()"
            )
            backends = int(cursor.fetchone()[0])
            cursor.execute("SHOW max_connections")
            max_connections = int(cursor.fetchone()[0])
            cursor.execute("SELECT count(*) FROM config_version")
            config_versions = int(cursor.fetchone()[0])
            cursor.execute("SELECT count(*) FROM config_audit")
            config_audit = int(cursor.fetchone()[0])

    expected_revisions = args.projects * (1 + args.revisions) + 2
    return {
        "config": {
            "threads": args.threads,
            "projects": args.projects,
            "assets_per_project": args.assets,
            "revisions_per_project": args.revisions,
            "contention_writers": args.contention,
        },
        "create": {
            **create_info,
            "operations": len(create_times),
            "throughput_ops_s": round(len(create_times) / create_info["wall_s"], 2),
            "p50_ms": percentile(create_times, 0.50),
            "p95_ms": percentile(create_times, 0.95),
            "p99_ms": percentile(create_times, 0.99),
            "max_ms": percentile(create_times, 1.0),
        },
        "save": {
            **save_info,
            "operations": len(save_times),
            "throughput_ops_s": round(len(save_times) / save_info["wall_s"], 2),
            "p50_ms": percentile(save_times, 0.50),
            "p95_ms": percentile(save_times, 0.95),
            "p99_ms": percentile(save_times, 0.99),
            "max_ms": percentile(save_times, 1.0),
        },
        "contention": contention,
        "config_writes": {
            "operations": len(config_times),
            "errors": config_errors,
            "p50_ms": percentile(config_times, 0.50),
            "p95_ms": percentile(config_times, 0.95),
            "p99_ms": percentile(config_times, 0.99),
            "max_ms": percentile(config_times, 1.0),
            "versions": config_versions,
            "audit_entries": config_audit,
        },
        "integrity": {
            "audit_verified": audit_ok,
            "audit_entries": audit_count,
            "project_count": projects,
            "project_revisions": revisions,
            "expected_project_revisions": expected_revisions,
            "duplicate_revisions": duplicates,
            "contention_single_winner": contention_ok,
            "backends": backends,
            "max_connections": max_connections,
            "max_rss_kib": resource.getrusage(resource.RUSAGE_SELF).ru_maxrss,
        },
    }


def _run_threads(count: int, items, operation) -> None:
    with ThreadPoolExecutor(max_workers=count) as pool:
        list(pool.map(operation, items))


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--uri", default=os.environ.get("CONTROLCORE_PG_URI", ""))
    parser.add_argument("--threads", type=int, default=8)
    parser.add_argument("--projects", type=int, default=32)
    parser.add_argument("--assets", type=int, default=100)
    parser.add_argument("--revisions", type=int, default=3)
    parser.add_argument("--contention", type=int, default=6)
    parser.add_argument("--config-writes", type=int, default=20)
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
