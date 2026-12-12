"""Run ControlCore FamilyRuntime and emit JSON snapshots (product venv only)."""
from __future__ import annotations
import json
import sys

import controlcore_core as core


def main() -> int:
    spec = json.load(sys.stdin)
    rt = core.FamilyRuntime()
    if not rt.select(spec["family"], spec["variant"]):
        raise SystemExit("select failed")
    out = {"family": spec["family"], "variant": spec["variant"],
           "families": rt.families(), "commands": [], "snapshots": []}
    for action in spec.get("actions", []):
        kind = action["type"]
        if kind == "command":
            out["commands"].append(rt.command(action["command"], action.get("reference_rpm", 0.0)))
        elif kind == "advance":
            rt.advance_ms(int(action["ms"]))
        elif kind == "speed":
            rt.set_speed_reference(float(action["rpm"]))
        elif kind == "position":
            rt.set_position_reference(float(action["rad"]))
        elif kind == "torque":
            rt.set_torque_reference(float(action["nm"]))
        elif kind == "fault":
            rt.inject_fault(action["fault"], bool(action["active"]))
        elif kind == "clear_faults":
            rt.clear_faults()
        elif kind == "snapshot":
            out["snapshots"].append({"tag": action.get("tag", ""), **rt.snapshot()})
        else:
            raise SystemExit(f"unknown action {kind}")
    out["final"] = rt.snapshot()
    json.dump(out, sys.stdout, indent=2, ensure_ascii=False)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
