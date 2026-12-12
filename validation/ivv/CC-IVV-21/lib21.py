"""CC-IVV-21 shared harness: product probe, external tools, evidence."""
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
BASE = ROOT / "validation" / "ivv" / "CC-IVV-21"
PROBE = ROOT / ".controlcore" / "ivv21" / "cc21_probe"
VENV_PY = ROOT / ".controlcore" / "ivv-venv" / "bin" / "python"
PRODUCT_PY = ROOT / ".venv" / "bin" / "python"
API = ROOT / "api"


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1 << 20), b""):
            digest.update(chunk)
    return digest.hexdigest()


def environment() -> dict[str, Any]:
    return {
        "date": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
        "platform": platform.platform(),
        "machine": platform.machine(),
        "python": sys.version.split()[0],
        "executable": sys.executable,
    }


def run(cmd: list[str], *, env: dict[str, str] | None = None,
        timeout: int = 300, input_text: str | None = None) -> dict[str, Any]:
    proc = subprocess.run(cmd, cwd=ROOT, env=env, capture_output=True,
                          text=True, timeout=timeout, input=input_text)
    return {"cmd": cmd, "returncode": proc.returncode,
            "stdout": proc.stdout, "stderr": proc.stderr}


def probe(*args: str, timeout: int = 120) -> dict[str, Any]:
    proc = run([str(PROBE), *args], timeout=timeout)
    if proc["returncode"] != 0:
        raise RuntimeError(f"probe failed: {proc['stderr']}")
    return json.loads(proc["stdout"])


def py(code: str, *, python: str | None = None,
       timeout: int = 300) -> dict[str, Any]:
    return run([python or str(VENV_PY), "-I", "-c", code], timeout=timeout)


def octave(code: str, timeout: int = 120) -> dict[str, Any]:
    return run(["octave", "--no-gui", "--quiet", "--eval", code], timeout=timeout)


def ngspice(netlist: Path, timeout: int = 120) -> dict[str, Any]:
    return run(["ngspice", "-b", str(netlist)], timeout=timeout)


def margin(value: float, ref: float, atol: float, rtol: float) -> dict[str, Any]:
    value = float(value)
    ref = float(ref)
    error = abs(value - ref)
    denominator = abs(atol) + abs(rtol) * abs(ref)
    normalized = error / denominator if denominator else (0.0 if error == 0 else float("inf"))
    return {"value": value, "ref": ref, "abs_error": error, "E": normalized,
            "atol": atol, "rtol": rtol, "pass": bool(normalized <= 1.0)}


def nrms(values: list[float], refs: list[float]) -> float:
    import math
    num = math.sqrt(sum((a - b) ** 2 for a, b in zip(values, refs)))
    den = math.sqrt(sum(b * b for b in refs))
    return num / den if den else (0.0 if num == 0 else float("inf"))


def record(experiment: str, status: str, *, metrics: dict[str, Any] | None = None,
           tolerance: dict[str, Any] | None = None,
           comparator: dict[str, Any] | None = None,
           implementation: dict[str, Any] | None = None,
           conditions: list[str] | None = None, notes: str = "") -> dict[str, Any]:
    return {"experiment": experiment, "status": status,
            "metrics": metrics or {}, "tolerance": tolerance or {},
            "comparator": comparator or {}, "implementation": implementation or {},
            "conditions": conditions or [], "notes": notes}


def write_wave(wave: str, results: list[dict[str, Any]], report: str,
               extra: dict[str, Any] | None = None) -> Path:
    out = BASE / f"CC-IVV-21.{wave}"
    out.mkdir(parents=True, exist_ok=True)
    payload = {"wave": f"21.{wave}", "environment": environment(),
               "results": results}
    if extra:
        payload.update(extra)
    (out / "resultados.json").write_text(
        json.dumps(payload, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")
    (out / "informe.md").write_text(report, encoding="utf-8")
    files = sorted(p for p in out.rglob("*")
                   if p.is_file() and p.name != "manifiesto.sha256")
    lines = [f"{sha256_file(p)}  {p.relative_to(out)}" for p in files]
    (out / "manifiesto.sha256").write_text("\n".join(lines) + "\n", encoding="utf-8")
    return out


def md_table(rows: list[list[Any]], header: list[str]) -> str:
    lines = ["| " + " | ".join(header) + " |",
             "| " + " | ".join("---" for _ in header) + " |"]
    for row in rows:
        lines.append("| " + " | ".join(str(cell) for cell in row) + " |")
    return "\n".join(lines)
