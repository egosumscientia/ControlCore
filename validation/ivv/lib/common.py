"""CC-IVV common helpers: evidence, tolerances, manifests."""
from __future__ import annotations

import hashlib
import json
import os
import platform
import subprocess
import sys
import time
from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[3]
IVV = ROOT / "validation" / "ivv"
VENV = ROOT / ".controlcore" / "ivv-venv" / "bin" / "python"
PRODUCT_PY = ROOT / ".venv" / "bin" / "python"
API = ROOT / "api"


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as fh:
        for chunk in iter(lambda: fh.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def environment() -> dict[str, Any]:
    return {
        "date": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "platform": platform.platform(),
        "machine": platform.machine(),
        "python": sys.version.split()[0],
        "executable": sys.executable,
        "cwd": str(ROOT),
    }


def run(cmd: list[str], *, env: dict[str, str] | None = None,
        timeout: int = 300, input_text: str | None = None) -> dict[str, Any]:
    proc = subprocess.run(
        cmd, cwd=ROOT, env=env, capture_output=True, text=True,
        timeout=timeout, input=input_text,
    )
    return {
        "cmd": cmd,
        "returncode": proc.returncode,
        "stdout": proc.stdout,
        "stderr": proc.stderr,
    }


def combined_error(value: float, ref: float, atol: float, rtol: float) -> dict[str, Any]:
    err = abs(value - ref)
    denom = abs(atol) + abs(rtol) * abs(ref)
    E = err / denom if denom else (0.0 if err == 0 else float("inf"))
    return {"value": value, "ref": ref, "abs_error": err, "E": E,
            "atol": atol, "rtol": rtol, "pass": E <= 1.0}


def record(experiment: str, wave: str, status: str, *,
           metrics: dict[str, Any] | None = None,
           tolerance: dict[str, Any] | None = None,
           comparator: dict[str, Any] | None = None,
           implementation: dict[str, Any] | None = None,
           conditions: list[str] | None = None,
           notes: str = "", severity: str | None = None,
           artifacts: list[str] | None = None) -> dict[str, Any]:
    return {
        "experiment": experiment,
        "wave": wave,
        "status": status,
        "severity": severity,
        "metrics": metrics or {},
        "tolerance": tolerance or {},
        "comparator": comparator or {},
        "implementation": implementation or {},
        "conditions": conditions or [],
        "notes": notes,
        "artifacts": artifacts or [],
    }


def write_wave(wave: str, results: list[dict[str, Any]], report: str,
               extra: dict[str, Any] | None = None) -> Path:
    out = IVV / f"CC-IVV-{wave}"
    out.mkdir(parents=True, exist_ok=True)
    payload = {
        "wave": wave,
        "environment": environment(),
        "results": results,
    }
    if extra:
        payload.update(extra)
    (out / "resultados.json").write_text(
        json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    (out / "informe.md").write_text(report, encoding="utf-8")
    files = sorted(p for p in out.rglob("*") if p.is_file() and p.name != "manifiesto.sha256")
    lines = [f"{sha256_file(p)}  {p.relative_to(out)}" for p in files]
    (out / "manifiesto.sha256").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return out


def md_table(rows: list[list[Any]], header: list[str]) -> str:
    out = ["| " + " | ".join(header) + " |",
           "| " + " | ".join("---" for _ in header) + " |"]
    for row in rows:
        out.append("| " + " | ".join(str(x) for x in row) + " |")
    return "\n".join(out)
