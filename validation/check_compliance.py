"""B21 compliance-matrix consistency check."""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
MATRIX = ROOT / "docs" / "05-validacion" / "matriz-cumplimiento-B21.md"
REPORT = ROOT / "docs" / "05-validacion" / "validacion-integral-B21.md"

EXPECTED = {"RF": 27, "RNF": 5, "SR": 14, "RES": 7}
VALID_STATES = ("Cumplido", "Parcial", "Documental")


def main() -> int:
    if not MATRIX.is_file() or not REPORT.is_file():
        print("[FAIL] B21 validation documents are missing", file=sys.stderr)
        return 1
    text = MATRIX.read_text(encoding="utf-8")
    counts = {}
    for prefix, expected in EXPECTED.items():
        rows = re.findall(rf"^\| {prefix}-\d+ \|.*$", text, re.MULTILINE)
        counts[prefix] = len(rows)
        if len(rows) != expected:
            print(
                f"[FAIL] {prefix}: expected {expected} rows, found {len(rows)}",
                file=sys.stderr,
            )
            return 1
        for row in rows:
            if not any(state in row for state in VALID_STATES):
                print(f"[FAIL] unclassified requirement row: {row}", file=sys.stderr)
                return 1
    required = [
        ROOT / "validation" / "run_b21.sh",
        ROOT / "validation" / "postgres_autonomy_check.py",
        ROOT / "api" / "tests" / "test_b21.py",
        ROOT / "ui" / "e2e" / "operator-flow.spec.ts",
        ROOT / "ui" / "e2e" / "technician-config-audit.spec.ts",
        ROOT / "ui" / "e2e" / "admin-safety.spec.ts",
    ]
    for path in required:
        if not path.is_file():
            print(f"[FAIL] missing evidence artifact: {path}", file=sys.stderr)
            return 1
    print(
        "[PASS] compliance matrix: "
        + ", ".join(f"{key}={value}" for key, value in counts.items())
        + f"; total={sum(counts.values())}"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
