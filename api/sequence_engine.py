"""Deterministic SFC/GRAFCET model, compiler and runtime for B45.

The runtime consumes only a verified compiled artifact and emits symbolic
command intents. It never accesses hardware or bypasses B15/B16.
"""

from __future__ import annotations

import copy
import hashlib
import json
import math
from typing import Any

from engineering_contract import (
    COMPILER_VERSION,
    EngineeringError,
    SCHEMA_SEQUENCE,
    canonical_json,
    now_iso,
    seal_document,
    verify_document,
)

QUALIFIERS = {"N", "S", "R", "L", "D", "P", "SD", "DS", "SL"}
EXPR_OPS = {"and", "or", "not", "eq", "ne", "lt", "le", "gt", "ge", "add", "sub", "mul", "div", "timer"}
FORBIDDEN_KEYS = {"hardware", "register", "coil", "direct_write", "bypass", "disable_protection", "eval", "exec", "sql"}
ARTIFACT_VERSION = "controlcore.sfc.compiled/1"
# Límites de expresión alineados con el intérprete nativo L2 aprobado
# (include/controlcore/sequence/sfc_runtime.hpp: kMaxExpressionDepth/Nodes).
MAX_EXPRESSION_DEPTH = 32
MAX_EXPRESSION_NODES = 8192


def _error(code: str, message: str, path: str = "") -> None:
    raise EngineeringError(code, message, path=path)


def _scan_forbidden(value: Any, path: str = "") -> None:
    if isinstance(value, dict):
        for key, item in value.items():
            if str(key).lower() in FORBIDDEN_KEYS:
                _error("SEQUENCE_PROTECTION_BYPASS", f"Clave prohibida: {key}", f"{path}/{key}")
            _scan_forbidden(item, f"{path}/{key}")
    elif isinstance(value, list):
        for index, item in enumerate(value):
            _scan_forbidden(item, f"{path}/{index}")
    elif isinstance(value, str):
        lowered = value.lower()
        if any(token in lowered for token in ("eval(", "exec(", "subprocess", "os.system", "drop table")):
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Contenido ejecutable prohibido", path)


def _variables(interface: dict[str, Any]) -> dict[str, str]:
    variables: dict[str, str] = {}
    for group in ("inputs", "outputs", "internal_vars"):
        entries = interface.get(group, [])
        if not isinstance(entries, list):
            _error("SEQUENCE_INVALID", f"interface.{group} debe ser lista", f"/interface/{group}")
        for index, item in enumerate(entries):
            if not isinstance(item, dict):
                _error("SEQUENCE_INVALID", "Variable inválida", f"/interface/{group}/{index}")
            name = item.get("name")
            if not isinstance(name, str) or not name:
                _error("SEQUENCE_INVALID", "Variable sin nombre", f"/interface/{group}/{index}")
            if name in variables:
                _error("SEQUENCE_INVALID", f"Variable duplicada: {name}", f"/interface/{group}/{index}")
            variables[name] = item.get("type", "real")
            if group == "inputs" and not item.get("source_ref"):
                _error("SEQUENCE_INVALID", "Entrada sin fuente B16/B19/B39", f"/interface/{group}/{index}/source_ref")
            if group == "inputs" and not item.get("unit"):
                _error("SEQUENCE_INVALID", "Entrada sin unidad", f"/interface/{group}/{index}/unit")
            if group == "outputs" and not item.get("command_ref"):
                _error("SEQUENCE_INVALID", "Salida sin command_ref B16", f"/interface/{group}/{index}/command_ref")
    return variables


def _operand(
    value: Any,
    variables: dict[str, str],
    path: str,
    *,
    step_ids: set[str] | None = None,
    depth: int = 0,
    counter: list[int] | None = None,
) -> None:
    if not isinstance(value, dict):
        _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Operando inválido", path)
    if "var" in value:
        if not isinstance(value["var"], str) or value["var"] not in variables:
            _error("SEQUENCE_INVALID", f"Variable inexistente: {value['var']}", f"{path}/var")
    elif "const" in value:
        constant = value["const"]
        if not isinstance(constant, (str, int, float, bool)):
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Constante inválida", f"{path}/const")
        if isinstance(constant, float) and not math.isfinite(constant):
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Constante no finita", f"{path}/const")
    elif "op" in value:
        _expression(value, variables, path, step_ids=step_ids, depth=depth + 1, counter=counter)
    else:
        _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Operando sin var/const/op", path)


def _expression(
    expression: Any,
    variables: dict[str, str],
    path: str,
    *,
    step_ids: set[str] | None = None,
    depth: int = 0,
    counter: list[int] | None = None,
) -> None:
    if depth > MAX_EXPRESSION_DEPTH:
        _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Expresión demasiado profunda", path)
    if counter is not None:
        counter[0] += 1
        if counter[0] > MAX_EXPRESSION_NODES:
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Expresión con demasiados nodos", path)
    if not isinstance(expression, dict):
        _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Expresión inválida", path)
    op = expression.get("op")
    if op not in EXPR_OPS:
        _error("SEQUENCE_EXPRESSION_UNSUPPORTED", f"Operador no admitido: {op}", f"{path}/op")
    if op in {"and", "or"}:
        args = expression.get("args")
        if not isinstance(args, list) or not args:
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "and/or requieren argumentos", f"{path}/args")
        for index, item in enumerate(args):
            _expression(item, variables, f"{path}/args/{index}", step_ids=step_ids, depth=depth + 1, counter=counter)
        return
    if op == "not":
        _expression(expression.get("arg"), variables, f"{path}/arg", step_ids=step_ids, depth=depth + 1, counter=counter)
        return
    if op == "timer":
        if "step_id" not in expression or "ms" not in expression:
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Temporizador incompleto", path)
        step_id = expression.get("step_id")
        if not isinstance(step_id, str) or step_id not in (step_ids or set()):
            _error("SEQUENCE_INVALID", "Temporizador con etapa inexistente", f"{path}/step_id")
        milliseconds = expression.get("ms")
        if isinstance(milliseconds, bool) or not isinstance(milliseconds, (int, float)):
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Temporizador inválido", f"{path}/ms")
        try:
            value = float(milliseconds)
        except (OverflowError, ValueError):
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Temporizador inválido", f"{path}/ms")
        if not math.isfinite(value) or value < 0:
            _error("SEQUENCE_EXPRESSION_UNSUPPORTED", "Temporizador inválido", f"{path}/ms")
        return
    _operand(expression.get("left"), variables, f"{path}/left", step_ids=step_ids, depth=depth + 1, counter=counter)
    _operand(expression.get("right"), variables, f"{path}/right", step_ids=step_ids, depth=depth + 1, counter=counter)


def _walk_keys(value: Any, path: str = "") -> None:
    if isinstance(value, dict):
        for key, item in value.items():
            if str(key).lower() in FORBIDDEN_KEYS:
                _error("SEQUENCE_PROTECTION_BYPASS", f"Clave prohibida: {key}", f"{path}/{key}")
            _walk_keys(item, f"{path}/{key}")
    elif isinstance(value, list):
        for index, item in enumerate(value):
            _walk_keys(item, f"{path}/{index}")


def validate_sequence(document: dict[str, Any], *, validate_integrity: bool = True) -> dict[str, Any]:
    if not isinstance(document, dict) or document.get("schema_version") != SCHEMA_SEQUENCE:
        _error("SEQUENCE_SCHEMA_UNSUPPORTED", "Contrato de secuencia no admitido", "/schema_version")
    if validate_integrity:
        for key in ("record_id", "revision", "status", "created_by", "created_at", "provenance"):
            if key not in document:
                _error("SEQUENCE_INVALID", f"Campo requerido: {key}", f"/{key}")
        if not verify_document(document):
            _error("SEQUENCE_ARTIFACT_MISMATCH", "El hash del documento no coincide", "/content_hash")
    _walk_keys(document)
    sequence = document.get("sequence")
    if not isinstance(sequence, dict):
        _error("SEQUENCE_INVALID", "Bloque sequence requerido", "/sequence")
    if sequence.get("sequence_id") != document.get("record_id"):
        _error("SEQUENCE_INVALID", "sequence_id debe coincidir con record_id", "/sequence/sequence_id")
    if sequence.get("language") != "sfc":
        _error("SEQUENCE_INVALID", "Lenguaje no admitido", "/sequence/language")
    if sequence.get("profile") != "controlcore.sfc/1":
        _error("SEQUENCE_INVALID", "Perfil SFC no admitido", "/sequence/profile")
    interface = document.get("interface")
    if not isinstance(interface, dict):
        _error("SEQUENCE_INVALID", "Interfaz requerida", "/interface")
    for key in ("io_mapping", "axis_refs"):
        if key in interface and not isinstance(interface[key], list):
            _error("SEQUENCE_INVALID", f"interface.{key} debe ser lista", f"/interface/{key}")
    variables = _variables(interface)
    output_refs = {item.get("command_ref") for item in interface.get("outputs", [])}
    steps = document.get("steps")
    transitions = document.get("transitions")
    if not isinstance(steps, list) or not steps:
        _error("SEQUENCE_INVALID", "Se requiere al menos una etapa", "/steps")
    if not isinstance(transitions, list):
        _error("SEQUENCE_INVALID", "transitions debe ser lista", "/transitions")
    step_ids = []
    initial = []
    for index, step in enumerate(steps):
        if not isinstance(step, dict):
            _error("SEQUENCE_INVALID", "Etapa inválida", f"/steps/{index}")
        step_id = step.get("step_id")
        if not isinstance(step_id, str) or not step_id:
            _error("SEQUENCE_INVALID", "Etapa sin identificador", f"/steps/{index}")
        step_ids.append(step_id)
        if "position" in step and not isinstance(step["position"], dict):
            _error("SEQUENCE_INVALID", "Posición de etapa inválida", f"/steps/{index}/position")
        if step.get("initial") is True:
            initial.append(step_id)
        actions = step.get("actions", [])
        if not isinstance(actions, list):
            _error("SEQUENCE_INVALID", "Acciones inválidas", f"/steps/{index}/actions")
        set_actions, reset_actions = set(), set()
        for action_index, action in enumerate(actions):
            if not isinstance(action, dict):
                _error("SEQUENCE_INVALID", "Acción inválida", f"/steps/{index}/actions/{action_index}")
            qualifier = action.get("qualifier")
            if qualifier not in QUALIFIERS:
                _error("SEQUENCE_INVALID", f"Cualificador no admitido: {qualifier}", f"/steps/{index}/actions/{action_index}/qualifier")
            action_ref = action.get("action_ref")
            if action_ref not in output_refs:
                _error("SEQUENCE_INVALID", f"Acción no declarada como salida B16: {action_ref}", f"/steps/{index}/actions/{action_index}/action_ref")
            if qualifier == "S":
                set_actions.add(action_ref)
            if qualifier == "R":
                reset_actions.add(action_ref)
            duration = action.get("duration_ms")
            if duration is not None and (not isinstance(duration, int) or duration < 0):
                _error("SEQUENCE_INVALID", "Duración inválida", f"/steps/{index}/actions/{action_index}/duration_ms")
        if set_actions & reset_actions:
            _error("SEQUENCE_INVALID", "Conflicto S/R en la misma etapa", f"/steps/{index}/actions")
    if len(initial) != 1:
        _error("SEQUENCE_INVALID", "Exactamente una etapa inicial", "/steps")
    if len(step_ids) != len(set(step_ids)):
        _error("SEQUENCE_INVALID", "Etapa duplicada", "/steps")
    step_set = set(step_ids)
    reachable = {initial[0]}
    transition_ids = set()
    edges: list[tuple[set[str], set[str]]] = []
    for index, transition in enumerate(transitions):
        if not isinstance(transition, dict):
            _error("SEQUENCE_INVALID", "Transición inválida", f"/transitions/{index}")
        transition_id = transition.get("transition_id")
        if not isinstance(transition_id, str) or transition_id in transition_ids:
            _error("SEQUENCE_INVALID", "Transición duplicada o sin identificador", f"/transitions/{index}")
        transition_ids.add(transition_id)
        sources = transition.get("source_step_ids")
        targets = transition.get("target_step_ids")
        if not isinstance(sources, list) or not sources or not isinstance(targets, list) or not targets:
            _error("SEQUENCE_INVALID", "Transición sin origen o destino", f"/transitions/{index}")
        if any(not isinstance(item, str) for item in sources + targets):
            _error("SEQUENCE_INVALID", "Transición con identificador inválido", f"/transitions/{index}")
        if any(item not in step_set for item in sources + targets):
            _error("SEQUENCE_INVALID", "Transición referencia etapa inexistente", f"/transitions/{index}")
        condition_block = transition.get("condition")
        if not isinstance(condition_block, dict):
            _error("SEQUENCE_INVALID", "Transición sin condición", f"/transitions/{index}/condition")
        condition = condition_block.get("expression")
        _expression(
            condition,
            variables,
            f"/transitions/{index}/condition/expression",
            step_ids=step_set,
            counter=[0],
        )
        edges.append((set(sources), set(targets)))
    source_sets = [frozenset(set(sources)) for sources, _targets in edges]
    if len(source_sets) != len(set(source_sets)):
        _error("SEQUENCE_INVALID", "Conflicto de transiciones con el mismo origen", "/transitions")
    changed = True
    while changed:
        changed = False
        for sources, targets in edges:
            if sources.issubset(reachable) and not targets.issubset(reachable):
                reachable |= targets
                changed = True
    if reachable != step_set:
        missing = sorted(step_set - reachable)
        _error("SEQUENCE_INVALID", f"Etapas inalcanzables: {missing[0]}", "/steps")
    outgoing = {source for sources, _targets in edges for source in sources}
    for index, step in enumerate(steps):
        if step["step_id"] not in outgoing and step.get("terminal") is not True:
            _error("SEQUENCE_INVALID", f"Etapa sin salida y sin marca terminal: {step['step_id']}", f"/steps/{index}")
    branches = document.get("branches", [])
    if not isinstance(branches, list):
        _error("SEQUENCE_INVALID", "branches debe ser lista", "/branches")
    for index, branch in enumerate(branches):
        if not isinstance(branch, dict):
            _error("SEQUENCE_INVALID", "Rama inválida", f"/branches/{index}")
    branch_ids = {item.get("branch_id") for item in branches if isinstance(item.get("branch_id"), str)}
    for index, branch in enumerate(branches):
        if branch.get("type") not in {"parallel", "alternative", "simultaneous"}:
            _error("SEQUENCE_INVALID", "Tipo de rama inválido", f"/branches/{index}/type")
        refs = branch.get("branch_ids", [])
        if (
            not isinstance(refs, list) or len(refs) < 2
            or any(not isinstance(item, str) or item not in branch_ids for item in refs)
        ):
            _error("SEQUENCE_INVALID", "Rama inválida", f"/branches/{index}/branch_ids")
        if branch.get("type") in {"parallel", "simultaneous"} and branch.get("synchronization") not in {"all", "any", "declared"}:
            _error("SEQUENCE_INVALID", "Rama paralela sin sincronización", f"/branches/{index}/synchronization")
    timing = document.get("timing")
    if not isinstance(timing, dict):
        _error("SEQUENCE_INVALID", "timing requerido", "/timing")
    scan = timing.get("scan_period_ms")
    watchdog = timing.get("watchdog_ms")
    base_time = timing.get("time_base_ms")
    if isinstance(scan, bool) or not isinstance(scan, int) or scan <= 0:
        _error("SEQUENCE_INVALID", "Período de scan inválido", "/timing/scan_period_ms")
    if isinstance(base_time, bool) or not isinstance(base_time, int) or base_time <= 0:
        _error("SEQUENCE_INVALID", "Base de tiempo inválida", "/timing/time_base_ms")
    if isinstance(watchdog, bool) or not isinstance(watchdog, int) or watchdog < scan:
        _error("SEQUENCE_INVALID", "Watchdog inválido", "/timing/watchdog_ms")
    semantics = document.get("semantics")
    if not isinstance(semantics, dict) or semantics.get("firing_policy") != "deterministic_single_scan":
        _error("SEQUENCE_INVALID", "Política de disparo no admitida", "/semantics/firing_policy")
    maximum = semantics.get("max_transitions_per_scan")
    if isinstance(maximum, bool) or not isinstance(maximum, int) or maximum < 1:
        _error("SEQUENCE_INVALID", "Máximo de transiciones inválido", "/semantics/max_transitions_per_scan")
    return {"steps": len(step_ids), "transitions": len(transitions), "variables": len(variables)}


def compile_sequence(document: dict[str, Any]) -> tuple[dict[str, Any], dict[str, Any]]:
    validate_sequence(document)
    source_hash = document["content_hash"]
    artifact = {
        "artifact_version": ARTIFACT_VERSION,
        "compiler_version": COMPILER_VERSION,
        "source_hash": source_hash,
        "steps": [
            {
                "step_id": step["step_id"],
                "initial": step.get("initial", False),
                "actions": sorted(step.get("actions", []), key=lambda item: (item.get("action_ref", ""), item.get("qualifier", ""))),
            }
            for step in document["steps"]
        ],
        "transitions": [
            {
                "transition_id": transition["transition_id"],
                "source_step_ids": sorted(transition["source_step_ids"]),
                "target_step_ids": sorted(transition["target_step_ids"]),
                "condition": transition["condition"]["expression"],
            }
            for transition in document["transitions"]
        ],
        "timing": document["timing"],
        "semantics": document["semantics"],
        "interface": document["interface"],
    }
    payload = canonical_json(artifact).encode("utf-8")
    digest = hashlib.sha256(payload).hexdigest()
    compiled = {
        "artifact_ref": f"artifact:sha256:{digest}",
        "sha256": f"sha256:{digest}",
        "compiler_version": COMPILER_VERSION,
        "source_hash": source_hash,
        "bytecode_version": "1",
        "validated": True,
        "bytes": len(payload),
    }
    artifact["sha256"] = compiled["sha256"]
    return compiled, artifact


def new_sequence_document(*, sequence: dict[str, Any], interface: dict[str, Any], steps: list[dict[str, Any]],
                          transitions: list[dict[str, Any]], timing: dict[str, Any], semantics: dict[str, Any],
                          branches: list[dict[str, Any]] | None = None, actor: str) -> dict[str, Any]:
    sequence_id = sequence.get("sequence_id") or f"seq-{sequence.get('project_id', 'project')}"
    document = {
        "schema_version": SCHEMA_SEQUENCE,
        "record_id": sequence_id,
        "revision": 1,
        "content_hash": "",
        "previous_revision": None,
        "status": "borrador",
        "created_at": now_iso(),
        "created_by": actor,
        "approved_by": None,
        "approved_at": None,
        "sequence": {**sequence, "sequence_id": sequence_id, "language": "sfc", "profile": "controlcore.sfc/1", "status": "borrador"},
        "interface": copy.deepcopy(interface),
        "steps": copy.deepcopy(steps),
        "transitions": copy.deepcopy(transitions),
        "branches": copy.deepcopy(branches or []),
        "timing": copy.deepcopy(timing),
        "semantics": copy.deepcopy(semantics),
        "compiled": {},
        "supervision": {"watchdog_expired": False, "last_scan_ms": None, "status": "detenido"},
        "provenance": {"origin": "humano", "tool": None, "source_refs": []},
        "integrity": {"algorithm": "SHA-256", "digest": ""},
    }
    return seal_document(document)


def _operand_value(operand: dict[str, Any], variables: dict[str, Any], timers: dict[str, int]) -> Any:
    if "var" in operand:
        value = variables.get(operand["var"], False)
        if isinstance(value, dict):
            return value.get("value") if value.get("valid", False) else False
        return value
    if "const" in operand:
        return operand["const"]
    return _eval(operand, variables, timers)


def _eval(expression: dict[str, Any], variables: dict[str, Any], timers: dict[str, int]) -> Any:
    op = expression.get("op")
    if op == "and":
        return all(bool(_eval(item, variables, timers)) for item in expression.get("args", []))
    if op == "or":
        return any(bool(_eval(item, variables, timers)) for item in expression.get("args", []))
    if op == "not":
        return not bool(_eval(expression.get("arg", {}), variables, timers))
    if op == "timer":
        return timers.get(expression.get("step_id", ""), 0) >= int(float(expression.get("ms", 0)))
    left = _operand_value(expression.get("left", {}), variables, timers)
    right = _operand_value(expression.get("right", {}), variables, timers)
    if op == "eq":
        return left == right
    if op == "ne":
        return left != right
    if op == "lt":
        return left < right
    if op == "le":
        return left <= right
    if op == "gt":
        return left > right
    if op == "ge":
        return left >= right
    if op == "add":
        return float(left) + float(right)
    if op == "sub":
        return float(left) - float(right)
    if op == "mul":
        return float(left) * float(right)
    if op == "div":
        return float(left) / float(right)
    raise EngineeringError("SEQUENCE_EXPRESSION_UNSUPPORTED", f"Operador no evaluable: {op}")


class SequenceRuntime:
    """Deterministic compiled sequence interpreter. It only emits intent."""

    def __init__(self, artifact: dict[str, Any], *, run_id: str) -> None:
        self.artifact = artifact
        self.run_id = run_id
        self.steps = {item["step_id"]: item for item in artifact["steps"]}
        self.transitions = artifact["transitions"]
        self.timing = artifact["timing"]
        self.semantics = artifact["semantics"]
        self.initial = next((item["step_id"] for item in artifact["steps"] if item.get("initial")), "")
        self.active: set[str] = {self.initial}
        self.entered: dict[str, int] = {self.initial: 0}
        self.latched: dict[str, bool] = {}
        self.pulsed: dict[str, bool] = {}
        self.last_scan_ms: int | None = None
        self.safe_reason = ""
        self.status = "listo"
        self.history: list[dict[str, Any]] = []
        self.commands: dict[str, bool] = {}
        self.output_names = {item.get("command_ref"): item.get("name", item.get("command_ref")) for item in artifact["interface"].get("outputs", [])}

    def _timers(self, now_ms: int) -> dict[str, int]:
        return {step_id: max(0, now_ms - self.entered.get(step_id, now_ms)) for step_id in self.active}

    def _safe(self, now_ms: int, reason: str) -> dict[str, Any]:
        self.active = set()
        self.latched = {}
        self.pulsed = {}
        self.status = "seguro"
        self.safe_reason = reason
        self.commands = {name: False for name in self.output_names}
        self.last_scan_ms = now_ms
        return {"run_id": self.run_id, "status": "seguro", "reason": reason, "active_steps": [], "outputs": self.commands, "transitions": [], "alarms": [reason], "time_ms": now_ms}

    def scan(self, inputs: dict[str, Any], now_ms: int, *, protection_trip: bool = False, command_channel_enabled: bool = True) -> dict[str, Any]:
        if self.status == "seguro":
            return self._safe(now_ms, self.safe_reason or "safe_state")
        if protection_trip or not command_channel_enabled:
            return self._safe(now_ms, "protection_or_command_channel")
        if self.last_scan_ms is not None and now_ms - self.last_scan_ms > self.timing["watchdog_ms"]:
            return self._safe(now_ms, "watchdog")
        if self.last_scan_ms is not None and now_ms < self.last_scan_ms:
            return self._safe(now_ms, "time_regression")
        variables = dict(inputs)
        variables.update({"__now_ms__": now_ms})
        timers = self._timers(now_ms)
        fired = []
        if self.status in {"listo", "ejecutando"}:
            for transition in self.transitions:
                if len(fired) >= self.semantics["max_transitions_per_scan"]:
                    break
                sources = transition["source_step_ids"]
                if not set(sources).issubset(self.active):
                    continue
                try:
                    matched = bool(_eval(transition["condition"], variables, timers))
                except (TypeError, ValueError, ZeroDivisionError, OverflowError, ArithmeticError, EngineeringError):
                    return self._safe(now_ms, "expression_error")
                if not matched:
                    continue
                for step_id in sources:
                    self.active.discard(step_id)
                    self.entered.pop(step_id, None)
                for step_id in transition["target_step_ids"]:
                    self.active.add(step_id)
                    self.entered[step_id] = now_ms
                    self.pulsed[step_id] = True
                fired.append(transition["transition_id"])
        commands = {name: False for name in self.output_names}
        for step_id in sorted(self.active):
            step = self.steps[step_id]
            elapsed = max(0, now_ms - self.entered.get(step_id, now_ms))
            for action in step["actions"]:
                ref = action["action_ref"]
                qualifier = action["qualifier"]
                duration = action.get("duration_ms")
                if qualifier == "S":
                    self.latched[ref] = True
                elif qualifier == "R":
                    self.latched[ref] = False
                elif qualifier == "P":
                    if self.pulsed.get(step_id, False):
                        commands[ref] = True
                elif qualifier == "D":
                    if duration is None or elapsed >= duration:
                        commands[ref] = True
                elif qualifier == "SD":
                    if duration is None or elapsed >= duration:
                        self.latched[ref] = True
                elif qualifier == "DS":
                    if duration is None or elapsed >= duration:
                        self.latched[ref] = True
                elif qualifier == "SL":
                    if duration is None or elapsed <= duration:
                        commands[ref] = True
                else:
                    if duration is None or elapsed <= duration:
                        commands[ref] = True
        for ref, value in self.latched.items():
            if value:
                commands[ref] = True
        self.pulsed = {step_id: False for step_id in self.active}
        self.commands = commands
        self.status = "ejecutando"
        self.last_scan_ms = now_ms
        result = {
            "run_id": self.run_id,
            "status": self.status,
            "active_steps": sorted(self.active),
            "outputs": commands,
            "transitions": fired,
            "alarms": [],
            "time_ms": now_ms,
            "scan_period_ms": self.timing["scan_period_ms"],
        }
        self.history.append({"time_ms": now_ms, "active_steps": sorted(self.active), "transitions": fired})
        return result

    def stop(self) -> dict[str, Any]:
        self.status = "detenido"
        self.active = set()
        self.commands = {name: False for name in self.output_names}
        return {"run_id": self.run_id, "status": self.status, "active_steps": [], "outputs": self.commands}


# ---------------------------------------------------------------------------
# Native L2 plan (R02)
#
# The compiler and the canonical artifact stay in L3. The native plan is a
# deterministic, indexed translation of the verified artifact for the C++20
# SFC interpreter. It contains no source expressions and is validated again by
# the core before the runtime is armed.
# ---------------------------------------------------------------------------

_NATIVE_OPS = {
    "eq": 5, "ne": 6, "lt": 7, "le": 8, "gt": 9, "ge": 10,
    "add": 11, "sub": 12, "mul": 13, "div": 14,
}
_NATIVE_QUALIFIERS = {"N": 0, "S": 1, "R": 2, "P": 3, "D": 4, "SD": 5, "DS": 6, "SL": 7, "L": 0}
_NATIVE_COMMANDS = {"enable": 1, "start": 2, "stop": 3, "disable": 4, "reset": 5}


def _native_kind(type_name: Any) -> int:
    text = str(type_name).lower()
    if text in {"bool", "boolean"}:
        return 1
    if text in {"string", "text", "str"}:
        return 2
    return 0


def _native_command(command_ref: str) -> int:
    name = command_ref.strip().lower()
    for prefix in ("cmd-", "b16:", "command:"):
        if name.startswith(prefix):
            name = name[len(prefix):]
            break
    return _NATIVE_COMMANDS.get(name, 0)


def build_native_plan(artifact: dict[str, Any], *, run_id: str, sequence_id: str = "") -> dict[str, Any]:
    """Translate a verified controlcore.sfc.compiled/1 artifact into an
    indexed plan for the fixed-memory C++ L2 interpreter."""
    if not isinstance(artifact, dict) or artifact.get("artifact_version") != ARTIFACT_VERSION:
        _error("SEQUENCE_ARTIFACT_UNSUPPORTED", "Artefacto nativo no admitido", "/artifact_version")
    interface = artifact.get("interface")
    if not isinstance(interface, dict):
        _error("SEQUENCE_INVALID", "Interfaz requerida", "/interface")
    variable_names: list[str] = []
    variable_kinds: list[int] = []
    input_variables: list[int] = []
    outputs = interface.get("outputs", [])
    for group in ("inputs", "outputs", "internal_vars"):
        entries = interface.get(group, [])
        if not isinstance(entries, list):
            _error("SEQUENCE_INVALID", f"interface.{group} debe ser lista", f"/interface/{group}")
        for item in entries:
            name = item.get("name")
            if name in variable_names:
                _error("SEQUENCE_INVALID", f"Variable duplicada: {name}", f"/interface/{group}")
            if group == "inputs":
                input_variables.append(len(variable_names))
            variable_names.append(name)
            variable_kinds.append(_native_kind(item.get("type", "real")))
    output_refs = [item["command_ref"] for item in outputs]
    output_commands = [_native_command(ref) for ref in output_refs]
    steps_sorted = sorted(artifact.get("steps", []), key=lambda item: item["step_id"])
    step_index = {step["step_id"]: index for index, step in enumerate(steps_sorted)}
    actions: list[dict[str, Any]] = []
    steps: list[dict[str, Any]] = []
    for step in steps_sorted:
        start = len(actions)
        for action in step.get("actions", []):
            try:
                output = output_refs.index(action["action_ref"])
            except ValueError as error:
                raise EngineeringError("SEQUENCE_NATIVE_UNSUPPORTED", "Acción sin salida", "/actions") from error
            duration = action.get("duration_ms")
            actions.append({
                "qualifier": _NATIVE_QUALIFIERS[action["qualifier"]],
                "output": output,
                "duration_ms": -1 if duration is None else int(duration),
            })
        steps.append({
            "initial": bool(step.get("initial", False)),
            "action_start": start,
            "action_count": len(actions) - start,
        })
    nodes: list[dict[str, Any]] = []

    def add_expression(expression: dict[str, Any], depth: int = 0) -> int:
        if depth > 32:
            _error("SEQUENCE_NATIVE_UNSUPPORTED", "Expresión demasiado profunda", "/expression")
        if "var" in expression:
            name = expression.get("var")
            if name not in variable_names:
                _error("SEQUENCE_INVALID", f"Variable inexistente: {name}", "/expression/var")
            nodes.append({"op": 1, "var": variable_names.index(name)})
            return len(nodes) - 1
        if "const" in expression:
            value = expression.get("const")
            if isinstance(value, bool):
                nodes.append({"op": 0, "kind": 1, "flag": value})
            elif isinstance(value, (int, float)):
                nodes.append({"op": 0, "kind": 0, "number": float(value)})
            elif isinstance(value, str):
                nodes.append({"op": 0, "kind": 2, "text": value})
            else:
                _error("SEQUENCE_NATIVE_UNSUPPORTED", "Constante no admitida", "/expression/const")
            return len(nodes) - 1
        op = expression.get("op")
        if op in {"and", "or"}:
            args = expression.get("args") or []
            if not args:
                _error("SEQUENCE_NATIVE_UNSUPPORTED", "and/or sin argumentos", "/expression/args")
            current = add_expression(args[0], depth + 1)
            for item in args[1:]:
                child = add_expression(item, depth + 1)
                nodes.append({"op": 2 if op == "and" else 3, "a": current, "b": child})
                current = len(nodes) - 1
            return current
        if op == "not":
            child = add_expression(expression.get("arg", {}), depth + 1)
            nodes.append({"op": 4, "a": child})
            return len(nodes) - 1
        if op == "timer":
            step_id = expression.get("step_id")
            if step_id not in step_index:
                _error("SEQUENCE_INVALID", "Temporizador con etapa inexistente", "/expression/step_id")
            nodes.append({"op": 15, "timer_step": step_index[step_id], "timer_ms": int(float(expression.get("ms", 0)))})
            return len(nodes) - 1
        if op in _NATIVE_OPS:
            left = add_expression(expression.get("left", {}), depth + 1)
            right = add_expression(expression.get("right", {}), depth + 1)
            nodes.append({"op": _NATIVE_OPS[op], "a": left, "b": right})
            return len(nodes) - 1
        _error("SEQUENCE_EXPRESSION_UNSUPPORTED", f"Operador no soportado en L2: {op}", "/expression/op")
        return -1

    transition_steps: list[int] = []
    transitions: list[dict[str, Any]] = []
    transition_ids: list[str] = []
    for transition in artifact.get("transitions", []):
        expression = add_expression(transition["condition"])
        sources = sorted(step_index[item] for item in transition["source_step_ids"])
        targets = sorted(step_index[item] for item in transition["target_step_ids"])
        source_start = len(transition_steps)
        transition_steps.extend(sources)
        target_start = len(transition_steps)
        transition_steps.extend(targets)
        transitions.append({
            "expression": expression,
            "source_start": source_start, "source_count": len(sources),
            "target_start": target_start, "target_count": len(targets),
        })
        transition_ids.append(transition["transition_id"])
    initial = [index for index, step in enumerate(steps) if step["initial"]]
    if len(initial) != 1:
        _error("SEQUENCE_INVALID", "Exactamente una etapa inicial", "/steps")
    timing = artifact.get("timing", {})
    semantics = artifact.get("semantics", {})
    return {
        "run_id": run_id,
        "sequence_id": sequence_id or artifact.get("source_hash", "") or run_id,
        "artifact_sha256": artifact.get("sha256", ""),
        "source_hash": artifact.get("source_hash", ""),
        "scan_period_ms": int(timing.get("scan_period_ms", 1)),
        "watchdog_ms": int(timing.get("watchdog_ms", 1000)),
        "max_transitions_per_scan": int(semantics.get("max_transitions_per_scan", 1)),
        "initial_step": initial[0],
        "actions": actions,
        "steps": steps,
        "transitions": transitions,
        "transition_steps": transition_steps,
        "nodes": nodes,
        "variable_names": variable_names,
        "variable_kinds": variable_kinds,
        "input_variables": input_variables,
        "output_refs": output_refs,
        "output_commands": output_commands,
        "step_ids": [step["step_id"] for step in steps_sorted],
        "transition_ids": transition_ids,
    }
