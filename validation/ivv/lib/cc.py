"""Call the product-side ControlCore runtime in a separate process."""
from __future__ import annotations
import json
import os
from pathlib import Path
from typing import Any
from common import PRODUCT_PY, API, ROOT, run

RUNNER = ROOT / "validation" / "ivv" / "lib" / "cc_runner.py"


def run_family(family: str, variant: str, actions: list[dict[str, Any]]) -> dict[str, Any]:
    env = dict(os.environ)
    env["PYTHONPATH"] = str(API)
    spec = {"family": family, "variant": variant, "actions": actions}
    proc = run([str(PRODUCT_PY), str(RUNNER)], env=env,
               input_text=json.dumps(spec), timeout=120)
    if proc["returncode"] != 0:
        return {"error": proc["stderr"] or proc["stdout"], "spec": spec}
    return json.loads(proc["stdout"])
