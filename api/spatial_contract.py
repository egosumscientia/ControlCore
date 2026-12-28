"""Contratos espaciales `controlcore.*` en la capa API (B39.6).

Canonicalización, validación estructural y bundles. La API es la autoridad de
persistencia; este módulo no accede al núcleo C++ ni crea topología funcional.
"""

from __future__ import annotations

import hashlib
import io
import json
import math
import zipfile
from typing import Any

SPATIAL_CONTRACT = "controlcore.spatial/1"
SCENE_CONTRACT = "controlcore.scene/1"
SYMBOLS_CONTRACT = "controlcore.symbols/1"
BUNDLE_CONTRACT = "controlcore.spatial.bundle/1"

MAX_ENTRIES = 512
MAX_UNCOMPRESSED = 67108864
MAX_BUNDLE = 33554432
MAX_ENTITIES = 10000
MAX_ROUTES = 20000

DOMAINS = {
    "electrical": {"power_ac", "power_dc", "control_signal", "field", "earth"},
    "mechanical": {"shaft", "coupling", "linear", "mount", "brake", "belt", "rope", "lead_screw", "rack", "guide"},
    "communication": {"ethernet", "modbus_rtu", "modbus_tcp", "profinet", "opc_ua", "spi", "i2c", "uart"},
    "containment": {"cable_tray", "conduit"},
    "hydraulic": {"hydraulic_pressure", "hydraulic_return", "hydraulic_line"},
    "pneumatic": {"air_supply", "air_exhaust", "vacuum"},
}
ROLES = {
    "motor", "drive", "supply", "sensor", "controller", "load", "protection", "connectivity",
    "transmission", "fluid", "air", "pneumatic", "conveying", "lifting", "winding", "motion",
}
AGGREGATIONS = {"instant", "mean", "max", "min", "sum"}
VISUAL_PROPERTIES = {"rotation", "translation_x", "translation_y", "scale_x", "scale_y", "flow", "state", "visibility"}
VISUAL_QUANTITIES = {
    "shaft_angle_deg": {"deg"},
    "shaft_speed_rpm": {"rpm"},
    "angular_acceleration_rad_s2": {"rad/s2"},
    "position_mm": {"mm"},
    "position_y_mm": {"mm"},
    "velocity_mm_s": {"mm/s"},
    "acceleration_mm_s2": {"mm/s2"},
    "torque_nm": {"N·m", "Nm"},
    "pressure_bar": {"bar", "kPa", "MPa"},
    "flow_l_min": {"L/min", "m3/h"},
    "tension_n": {"N"},
    "diameter_mm": {"mm"},
    "temperature_c": {"°C"},
    "operating_state": {"1"},
}
RELATION_KINDS = {"gear", "belt", "coupling", "pulley", "lead_screw", "rack_pinion", "hoist"}


class SpatialValidationError(ValueError):
    def __init__(self, issues: list[dict[str, Any]]):
        self.issues = issues
        super().__init__("; ".join(issue.get("message", "") for issue in issues[:3]) or "espacial inválido")


class SpatialConflict(RuntimeError):
    pass


def _issue(code: str, severity: str, message: str, path: str = "", item_id: str = "") -> dict[str, Any]:
    result = {"code": code, "severity": severity, "message": message, "path": path}
    if item_id:
        result["item_id"] = item_id
    return result


def _round_half_up(value: float) -> int:
    return int(math.floor(value + 0.5)) if value >= 0 else -int(math.floor(-value + 0.5))


def _finite_float(value: Any, label: str) -> float:
    if isinstance(value, bool) or not isinstance(value, (int, float)):
        raise ValueError(f"{label} inválida")
    try:
        number = float(value)
    except (OverflowError, TypeError, ValueError) as error:
        raise ValueError(f"{label} inválida") from error
    if not math.isfinite(number):
        raise ValueError(f"{label} no finita")
    return number


def _length(value: Any) -> int:
    number = _finite_float(value, "longitud")
    return _round_half_up(number)


def _angle(value: Any) -> float:
    number = _finite_float(value, "ángulo")
    normalized = number % 360.0
    rounded = round(normalized, 3) % 360.0
    return 0.0 if rounded == 0 else rounded


def _point(value: dict[str, Any] | None) -> dict[str, int]:
    point = value or {}
    return {"x": _length(point.get("x", 0)), "y": _length(point.get("y", 0))}


def _normalize_value(value: Any) -> Any:
    if isinstance(value, float):
        if not math.isfinite(value):
            raise ValueError("número no finito")
        return 0 if value == 0 else value
    if isinstance(value, dict):
        return {key: _normalize_value(value[key]) for key in sorted(value)}
    if isinstance(value, list):
        return [_normalize_value(entry) for entry in value]
    return value


def normalize_document(document: dict[str, Any]) -> dict[str, Any]:
    frames = []
    for frame in document.get("frames", []):
        normalized = {
            **frame,
            "origin_mm": _point(frame.get("origin_mm")),
            "rotation_deg": _angle(frame.get("rotation_deg", 0)),
        }
        if "extent_mm" in frame:
            extent = frame["extent_mm"] or {}
            normalized["extent_mm"] = {
                "x": _length(extent.get("x", 0)), "y": _length(extent.get("y", 0)),
                "width": _length(extent.get("width", 0)), "height": _length(extent.get("height", 0)),
            }
        if "elevation_mm" in frame:
            normalized["elevation_mm"] = _length(frame["elevation_mm"])
        frames.append(normalized)
    placements = []
    for placement in document.get("placements", []):
        footprint = placement.get("footprint_mm") or {}
        normalized = {
            **placement,
            "anchor_mm": _point(placement.get("anchor_mm")),
            "rotation_deg": _angle(placement.get("rotation_deg", 0)),
            "footprint_mm": {
                "x": _length(footprint.get("x", 0)), "y": _length(footprint.get("y", 0)),
                "width": _length(footprint.get("width", 0)), "height": _length(footprint.get("height", 0)),
            },
        }
        if "z_index" in placement:
            normalized["z_index"] = _length(placement["z_index"])
        placements.append(normalized)
    routes = []
    for route in document.get("routes", []):
        normalized = {**route, "waypoints_mm": [_point(point) for point in route.get("waypoints_mm", [])]}
        routes.append(normalized)
    layers = []
    for layer in document.get("layers", []):
        normalized = {**layer, "order": _length(layer.get("order", 0))}
        if "opacity" in layer:
            normalized["opacity"] = max(0.0, min(1.0, float(layer["opacity"])))
        layers.append(normalized)
    annotations = []
    for annotation in document.get("annotations", []):
        normalized = {**annotation, "anchor_mm": _point(annotation.get("anchor_mm"))}
        if "rotation_deg" in annotation:
            normalized["rotation_deg"] = _angle(annotation["rotation_deg"])
        annotations.append(normalized)
    groups = [{**group, "placement_ids": list(group.get("placement_ids", []))} for group in document.get("groups", [])]
    bindings = document.get("bindings") or {}
    normalized_bindings = {
        "equipment": sorted(bindings.get("equipment", []), key=lambda entry: entry.get("spatial_id", "")),
        "telemetry": sorted(bindings.get("telemetry", []), key=lambda entry: entry.get("binding_id", "")),
        "alarms": sorted(bindings.get("alarms", []), key=lambda entry: entry.get("binding_id", "")),
        "controls": sorted(bindings.get("controls", []), key=lambda entry: entry.get("spatial_id", "")),
    }
    if "visual" in bindings:
        normalized_bindings["visual"] = sorted(bindings.get("visual") or [], key=lambda entry: entry.get("binding_id", ""))
    normalized = {
        "contract": SPATIAL_CONTRACT,
        "schema_version": 1,
        "spatial_id": document.get("spatial_id", ""),
        "revision": _length(document.get("revision", 0)),
        "units": {"length": "mm", "angle": "deg"},
        "coordinate_system": {"x": "right", "y": "up", "rotation": "counterclockwise"},
        "frames": sorted(frames, key=lambda entry: entry.get("frame_id", "")),
        "placements": sorted(placements, key=lambda entry: entry.get("placement_id", "")),
        "routes": sorted(routes, key=lambda entry: entry.get("route_id", "")),
        "layers": sorted(layers, key=lambda entry: entry.get("layer_id", "")),
        "annotations": sorted(annotations, key=lambda entry: entry.get("annotation_id", "")),
        "groups": sorted(groups, key=lambda entry: entry.get("group_id", "")),
        "bindings": normalized_bindings,
        "metadata": _normalize_value(document.get("metadata") or {}),
        "integrity": {"algorithm": "SHA-256", "digest": (document.get("integrity") or {}).get("digest", "")},
    }
    if "relations" in document:
        normalized["relations"] = sorted(document.get("relations") or [], key=lambda entry: entry.get("relation_id", ""))
    if "title" in document:
        normalized["title"] = document["title"]
    return normalized


def canonical_json(value: Any) -> str:
    return json.dumps(_normalize_value(value), sort_keys=True, separators=(",", ":"), ensure_ascii=False, allow_nan=False)


def document_digest(document: dict[str, Any]) -> str:
    payload = normalize_document(document)
    payload.pop("integrity", None)
    return hashlib.sha256(canonical_json(payload).encode("utf-8")).hexdigest()


def seal_document(document: dict[str, Any]) -> dict[str, Any]:
    normalized = normalize_document(document)
    normalized["integrity"] = {"algorithm": "SHA-256", "digest": document_digest(normalized)}
    return normalized


def verify_integrity(document: dict[str, Any]) -> bool:
    integrity = document.get("integrity") or {}
    return integrity.get("algorithm") == "SHA-256" and bool(integrity.get("digest")) and integrity["digest"] == document_digest(document)


def _catalog_ports(catalog: dict[str, Any] | None, symbol_id: str | None) -> list[dict[str, Any]]:
    if not symbol_id or not isinstance(catalog, dict):
        return []
    symbols = catalog.get("symbols") or {}
    if not isinstance(symbols, dict):
        return []
    definition = symbols.get(symbol_id)
    if isinstance(definition, dict):
        ports = definition.get("ports") or []
        return [port for port in ports if isinstance(port, dict)] if isinstance(ports, list) else []
    entries = catalog.get("entries") or []
    if not isinstance(entries, list):
        return []
    for entry in entries:
        if isinstance(entry, dict) and entry.get("symbol_id") == symbol_id:
            ports = entry.get("ports") or []
            return [port for port in ports if isinstance(port, dict)] if isinstance(ports, list) else []
    return []


def normalize_catalog(catalog: dict[str, Any] | None) -> dict[str, Any] | None:
    if catalog is None:
        return None
    if not isinstance(catalog, dict):
        raise ValueError("catálogo inválido")
    symbols = catalog.get("symbols") or {}
    if not isinstance(symbols, dict):
        raise ValueError("símbolos inválidos")
    normalized = dict(catalog)
    normalized["symbols"] = {key: symbols[key] for key in sorted(symbols)}
    if "entries" in catalog:
        entries = catalog.get("entries") or []
        if not isinstance(entries, list) or any(not isinstance(entry, dict) for entry in entries):
            raise ValueError("entradas de catálogo inválidas")
        normalized["entries"] = sorted(entries, key=lambda entry: entry.get("catalog_id", ""))
    return normalized


def validate_symbols(catalog: dict[str, Any] | None) -> list[dict[str, Any]]:
    issues: list[dict[str, Any]] = []
    if not catalog:
        return [_issue("SPATIAL_SYMBOL_MISSING", "error", "Catálogo de símbolos obligatorio.", "/symbols")]
    if not isinstance(catalog, dict):
        return [_issue("SYMBOL_SCHEMA", "error", "Catálogo inválido.", "/symbols")]
    if catalog.get("contract") != SYMBOLS_CONTRACT:
        issues.append(_issue("SYMBOL_SCHEMA_VERSION", "error", "Contrato de catálogo no soportado.", "/contract"))
    symbols = catalog.get("symbols")
    if not isinstance(symbols, dict) or not symbols:
        issues.append(_issue("SYMBOL_SCHEMA", "error", "Catálogo sin símbolos.", "/symbols"))
        return issues
    fallback = catalog.get("fallback_id")
    if fallback not in symbols:
        issues.append(_issue("SPATIAL_SYMBOL_MISSING", "error", "Falta el símbolo de reserva.", "/fallback_id"))
    for symbol_id, definition in symbols.items():
        if not isinstance(definition, dict):
            issues.append(_issue("SYMBOL_SCHEMA", "error", f"Símbolo '{symbol_id}' inválido.", f"/symbols/{symbol_id}"))
            continue
        if definition.get("id") != symbol_id:
            issues.append(_issue("SYMBOL_ID_MISMATCH", "error", f"Símbolo '{symbol_id}' con id distinto.", f"/symbols/{symbol_id}"))
        ports = definition.get("ports") or []
        if not isinstance(ports, list):
            issues.append(_issue("SYMBOL_SCHEMA", "error", f"Puertos inválidos en '{symbol_id}'.", f"/symbols/{symbol_id}/ports"))
            ports = []
        port_ids = set()
        for index, port in enumerate(ports):
            if not isinstance(port, dict):
                issues.append(_issue("SYMBOL_SCHEMA", "error", f"Puerto inválido en '{symbol_id}'.", f"/symbols/{symbol_id}/ports/{index}"))
                continue
            if port.get("port_id") in port_ids:
                issues.append(_issue("SYMBOL_PORT_DUPLICATE", "error", f"Puerto repetido en '{symbol_id}'.", f"/symbols/{symbol_id}/ports/{index}"))
            port_ids.add(port.get("port_id"))
            domain = port.get("domain")
            connections = port.get("connection_types") or []
            if not isinstance(connections, list):
                connections = []
            if domain not in DOMAINS or not set(connections).issubset(DOMAINS[domain]):
                issues.append(_issue("SYMBOL_PORT_DOMAIN", "error", f"Puerto incoherente en '{symbol_id}'.", f"/symbols/{symbol_id}/ports/{index}"))
            if not isinstance(port.get("max_connections"), int) or isinstance(port.get("max_connections"), bool) or port.get("max_connections", 0) < 1:
                issues.append(_issue("SYMBOL_PORT_CARDINALITY", "error", f"Cardinalidad inválida en '{symbol_id}'.", f"/symbols/{symbol_id}/ports/{index}"))
        parts = definition.get("moving_parts") or []
        if not isinstance(parts, list):
            issues.append(_issue("SYMBOL_SCHEMA", "error", f"Partes móviles inválidas en '{symbol_id}'.", f"/symbols/{symbol_id}/moving_parts"))
            parts = []
        part_ids = set()
        for index, part in enumerate(parts):
            if not isinstance(part, dict):
                issues.append(_issue("SYMBOL_SCHEMA", "error", f"Parte móvil inválida en '{symbol_id}'.", f"/symbols/{symbol_id}/moving_parts/{index}"))
                continue
            part_id = part.get("part_id")
            if not part_id or part_id in part_ids:
                issues.append(_issue("SYMBOL_PART_DUPLICATE", "error", f"Parte móvil repetida en '{symbol_id}'.", f"/symbols/{symbol_id}/moving_parts/{index}"))
            part_ids.add(part_id)
            pivot = part.get("pivot_mm") or {}
            if not isinstance(pivot, dict) or not isinstance(pivot.get("x"), (int, float)) or not isinstance(pivot.get("y"), (int, float)):
                issues.append(_issue("SYMBOL_PART_GEOMETRY", "error", f"Pivote inválido en '{symbol_id}'.", f"/symbols/{symbol_id}/moving_parts/{index}"))
    return issues


def _structure_issues(document: dict[str, Any], catalog: dict[str, Any] | None) -> list[dict[str, Any]]:
    issues: list[dict[str, Any]] = []
    for key in ("frames", "placements", "routes", "layers", "annotations", "groups", "relations"):
        value = document.get(key)
        if value is None:
            continue
        if not isinstance(value, list):
            issues.append(_issue("SPATIAL_STRUCTURE", "error", f"{key} debe ser lista.", f"/{key}"))
            continue
        for index, item in enumerate(value):
            if not isinstance(item, dict):
                issues.append(_issue("SPATIAL_STRUCTURE", "error", f"Elemento inválido en {key}.", f"/{key}/{index}"))
                break
    for key in ("frames", "placements", "routes", "layers", "annotations", "groups"):
        value = document.get(key)
        if not isinstance(value, list):
            continue
        for index, item in enumerate(value):
            if not isinstance(item, dict):
                continue
            optional_dicts: tuple[str, ...] = ()
            if key == "frames":
                optional_dicts = ("origin_mm", "extent_mm")
            elif key == "placements":
                optional_dicts = ("anchor_mm", "footprint_mm")
            elif key == "routes":
                optional_dicts = ("from", "to")
            elif key == "annotations":
                optional_dicts = ("anchor_mm",)
            for field in optional_dicts:
                if field in item and item[field] is not None and not isinstance(item[field], dict):
                    issues.append(_issue("SPATIAL_STRUCTURE", "error", f"{field} debe ser objeto.", f"/{key}/{index}/{field}"))
            if key == "routes":
                waypoints = item.get("waypoints_mm")
                if waypoints is not None:
                    if not isinstance(waypoints, list):
                        issues.append(_issue("SPATIAL_STRUCTURE", "error", "waypoints_mm debe ser lista.", f"/routes/{index}/waypoints_mm"))
                    elif any(not isinstance(point, dict) for point in waypoints):
                        issues.append(_issue("SPATIAL_STRUCTURE", "error", "Punto de ruta inválido.", f"/routes/{index}/waypoints_mm"))
            if key == "groups":
                refs = item.get("placement_ids")
                if refs is not None and not isinstance(refs, list):
                    issues.append(_issue("SPATIAL_STRUCTURE", "error", "placement_ids debe ser lista.", f"/groups/{index}/placement_ids"))
            if key == "layers" and "opacity" in item and item["opacity"] is not None:
                opacity = item["opacity"]
                if isinstance(opacity, bool) or not isinstance(opacity, (int, float)) or not math.isfinite(float(opacity)):
                    issues.append(_issue("SPATIAL_STRUCTURE", "error", "opacidad inválida.", f"/layers/{index}/opacity"))
    bindings = document.get("bindings")
    if bindings is not None:
        if not isinstance(bindings, dict):
            issues.append(_issue("SPATIAL_STRUCTURE", "error", "bindings debe ser objeto.", "/bindings"))
        else:
            for key in ("equipment", "telemetry", "alarms", "controls", "visual"):
                entries = bindings.get(key)
                if entries is None:
                    continue
                if not isinstance(entries, list):
                    issues.append(_issue("SPATIAL_STRUCTURE", "error", f"bindings.{key} debe ser lista.", f"/bindings/{key}"))
                    continue
                for index, item in enumerate(entries):
                    if not isinstance(item, dict):
                        issues.append(_issue("SPATIAL_STRUCTURE", "error", "Vínculo inválido.", f"/bindings/{key}/{index}"))
                        break
    if catalog is not None:
        if not isinstance(catalog, dict):
            issues.append(_issue("SPATIAL_SYMBOL_SCHEMA", "error", "Catálogo inválido.", "/symbols"))
        elif not isinstance(catalog.get("symbols"), dict):
            issues.append(_issue("SPATIAL_SYMBOL_SCHEMA", "error", "Catálogo sin símbolos válidos.", "/symbols"))
        else:
            for symbol_id, definition in catalog["symbols"].items():
                if not isinstance(definition, dict):
                    issues.append(_issue("SPATIAL_SYMBOL_SCHEMA", "error", f"Símbolo '{symbol_id}' inválido.", f"/symbols/{symbol_id}"))
                    break
    return issues


def validate_document(document: dict[str, Any], catalog: dict[str, Any] | None = None) -> list[dict[str, Any]]:
    issues: list[dict[str, Any]] = []
    if not isinstance(document, dict) or document.get("contract") != SPATIAL_CONTRACT or document.get("schema_version") != 1:
        return [_issue("SPATIAL_SCHEMA_VERSION", "error", "Contrato o versión no soportados.", "/contract")]
    structure = _structure_issues(document, catalog)
    if structure:
        return structure
    if document.get("units") != {"length": "mm", "angle": "deg"}:
        issues.append(_issue("SPATIAL_UNITS", "error", "Unidades distintas de mm/deg.", "/units"))
    if document.get("coordinate_system") != {"x": "right", "y": "up", "rotation": "counterclockwise"}:
        issues.append(_issue("SPATIAL_COORDINATES", "error", "Sistema de coordenadas inválido.", "/coordinate_system"))
    if not document.get("spatial_id") or not isinstance(document.get("revision"), int) or document["revision"] < 0:
        issues.append(_issue("SPATIAL_DOCUMENT", "error", "spatial_id o revisión inválidos.", "/spatial_id"))
    if len(document.get("placements") or []) > MAX_ENTITIES or len(document.get("routes") or []) > MAX_ROUTES:
        issues.append(_issue("SPATIAL_LIMIT_EXCEEDED", "error", "Límite de entidades o rutas excedido.", "/"))
    ids: set[str] = set()

    def unique(value: str, path: str, label: str) -> None:
        if not value or value in ids:
            issues.append(_issue("SPATIAL_DUPLICATE_ID", "error", f"ID repetido o vacío '{value}' ({label}).", path, value))
        ids.add(value)

    frame_by_id = {frame.get("frame_id"): frame for frame in document.get("frames", [])}
    layer_ids = set()
    for index, layer in enumerate(document.get("layers", [])):
        unique(layer.get("layer_id", ""), f"/layers/{index}", "Capa")
        layer_ids.add(layer.get("layer_id"))
        if layer.get("kind") not in {"structure", "equipment", "connection", "annotation", "overlay", "diagnostic"}:
            issues.append(_issue("SPATIAL_LAYER_KIND", "error", "Tipo de capa inválido.", f"/layers/{index}"))
    for kind in ("structure", "equipment"):
        if not any(layer.get("kind") == kind for layer in document.get("layers", [])):
            issues.append(_issue("SPATIAL_LAYER_MISSING", "error", f"Falta la capa '{kind}'.", "/layers"))
    if len({layer.get("order") for layer in document.get("layers", [])}) != len(document.get("layers", [])):
        issues.append(_issue("SPATIAL_DUPLICATE_ORDER", "error", "Orden de capa repetido.", "/layers"))

    roots = [frame for frame in document.get("frames", []) if not frame.get("parent_id")]
    if len(roots) != 1 or roots[0].get("kind") != "site":
        issues.append(_issue("SPATIAL_FRAME_ROOT", "error", "Debe existir un único marco raíz site.", "/frames"))
    for index, frame in enumerate(document.get("frames", [])):
        unique(frame.get("frame_id", ""), f"/frames/{index}", "Marco")
        parent = frame.get("parent_id")
        if parent and parent not in frame_by_id:
            issues.append(_issue("SPATIAL_FRAME_MISSING", "error", f"Marco padre inexistente '{parent}'.", f"/frames/{index}"))
        depth = 0
        current = frame
        chain = set()
        while current.get("parent_id"):
            if current.get("frame_id") in chain:
                issues.append(_issue("SPATIAL_FRAME_CYCLE", "error", "Ciclo de marcos.", f"/frames/{index}"))
                break
            chain.add(current.get("frame_id"))
            current = frame_by_id.get(current.get("parent_id"), {})
            depth += 1
            if depth > 8:
                issues.append(_issue("SPATIAL_FRAME_DEPTH", "error", "Profundidad de marcos > 8.", f"/frames/{index}"))
                break

    placement_ids = set()
    primary: dict[str, str] = {}
    for index, placement in enumerate(document.get("placements", [])):
        placement_id = placement.get("placement_id", "")
        unique(placement_id, f"/placements/{index}", "Colocación")
        placement_ids.add(placement_id)
        if placement.get("frame_id") not in frame_by_id:
            issues.append(_issue("SPATIAL_FRAME_MISSING", "error", "Marco de colocación inexistente.", f"/placements/{index}", placement_id))
        if placement.get("layer_id") not in layer_ids:
            issues.append(_issue("SPATIAL_LAYER_MISSING", "error", "Capa de colocación inexistente.", f"/placements/{index}", placement_id))
        footprint = placement.get("footprint_mm") or {}
        if not (isinstance(footprint.get("width"), (int, float)) and isinstance(footprint.get("height"), (int, float))
                and footprint["width"] > 0 and footprint["height"] > 0):
            issues.append(_issue("SPATIAL_FOOTPRINT", "error", "Huella inválida.", f"/placements/{index}", placement_id))
        symbol_id = placement.get("symbol_id")
        if symbol_id and catalog and symbol_id not in (catalog.get("symbols") or {}):
            issues.append(_issue("SPATIAL_SYMBOL_MISSING", "error", f"Símbolo inexistente '{symbol_id}'.", f"/placements/{index}", placement_id))
        equipment_ref = placement.get("equipment_ref")
        if equipment_ref and not placement.get("alias_of"):
            if equipment_ref in primary:
                issues.append(_issue("SPATIAL_PLACEMENT_DUPLICATE", "error", f"Colocación primaria duplicada '{equipment_ref}'.", f"/placements/{index}", placement_id))
            primary[equipment_ref] = placement_id

    mechanical_edges: list[tuple[str, str, str]] = []
    usage: dict[str, int] = {}
    for index, route in enumerate(document.get("routes", [])):
        route_id = route.get("route_id", "")
        unique(route_id, f"/routes/{index}", "Ruta")
        domain = route.get("domain")
        connection_type = route.get("connection_type")
        if domain not in DOMAINS or connection_type not in DOMAINS.get(domain, set()):
            issues.append(_issue("SPATIAL_PORT_DOMAIN_MISMATCH", "error", "Dominio o tipo de ruta inválido.", f"/routes/{index}", route_id))
        if route.get("layer_id") not in layer_ids:
            issues.append(_issue("SPATIAL_LAYER_MISSING", "error", "Capa de ruta inexistente.", f"/routes/{index}", route_id))
        if len(route.get("waypoints_mm") or []) < 2:
            issues.append(_issue("SPATIAL_ROUTE_DEGENERATE", "error", "Ruta con menos de dos puntos.", f"/routes/{index}", route_id))
        if route.get("bus_ref") and domain != "communication":
            issues.append(_issue("SPATIAL_ROUTE_BUS", "error", "bus_ref fuera de comunicación.", f"/routes/{index}", route_id))
        if domain == "mechanical" and route.get("from", {}).get("kind") == "port" and route.get("to", {}).get("kind") == "port":
            mechanical_edges.append((route_id, route["from"].get("placement_id", ""), route["to"].get("placement_id", "")))
        for endpoint in (route.get("from") or {}, route.get("to") or {}):
            if endpoint.get("kind") == "port":
                placement_id = endpoint.get("placement_id")
                if placement_id not in placement_ids:
                    issues.append(_issue("SPATIAL_ROUTE_ORPHAN", "error", "Extremo sin colocación.", f"/routes/{index}", route_id))
                    continue
                placement = next((entry for entry in document.get("placements", []) if entry.get("placement_id") == placement_id), {})
                ports = _catalog_ports(catalog, placement.get("symbol_id"))
                port = next((entry for entry in ports if entry.get("port_id") == endpoint.get("port_id")), None)
                if catalog is not None and port is None:
                    issues.append(_issue("SPATIAL_PORT_MISSING", "error", "Puerto inexistente.", f"/routes/{index}", route_id))
                elif port is not None:
                    if port.get("domain") != domain or connection_type not in (port.get("connection_types") or []):
                        issues.append(_issue("SPATIAL_PORT_DOMAIN_MISMATCH", "error", "Puerto incompatible con la ruta.", f"/routes/{index}", route_id))
                    key = f"{placement_id}/{endpoint.get('port_id')}"
                    usage[key] = usage.get(key, 0) + 1
                    if usage[key] > int(port.get("max_connections", 1)):
                        issues.append(_issue("SPATIAL_PORT_OVERFLOW", "error", f"Cardinalidad excedida en '{key}'.", f"/routes/{index}", route_id))
            elif endpoint.get("kind") == "anchor":
                if endpoint.get("frame_id") not in frame_by_id:
                    issues.append(_issue("SPATIAL_ROUTE_ORPHAN", "error", "Extremo ancla sin marco.", f"/routes/{index}", route_id))

    if _has_cycle(mechanical_edges):
        issues.append(_issue("SPATIAL_MECHANICAL_CYCLE", "error", "Ciclo mecánico.", "/routes"))

    for index, annotation in enumerate(document.get("annotations", [])):
        unique(annotation.get("annotation_id", ""), f"/annotations/{index}", "Anotación")
        if annotation.get("frame_id") not in frame_by_id:
            issues.append(_issue("SPATIAL_FRAME_MISSING", "error", "Marco de anotación inexistente.", f"/annotations/{index}"))
    for index, group in enumerate(document.get("groups", [])):
        unique(group.get("group_id", ""), f"/groups/{index}", "Grupo")
        for placement_id in group.get("placement_ids") or []:
            if placement_id not in placement_ids:
                issues.append(_issue("SPATIAL_GROUP_ORPHAN", "error", "Grupo con colocación inexistente.", f"/groups/{index}"))

    bindings = document.get("bindings") or {}
    quantities = set()
    for index, binding in enumerate(bindings.get("equipment") or []):
        if binding.get("spatial_id") not in placement_ids:
            issues.append(_issue("SPATIAL_BINDING_ORPHAN", "error", "Vínculo sin colocación.", f"/bindings/equipment/{index}"))
        if binding.get("role") not in ROLES:
            issues.append(_issue("SPATIAL_BINDING_TYPE", "error", "Rol inválido.", f"/bindings/equipment/{index}"))
    for index, binding in enumerate(bindings.get("telemetry") or []):
        if binding.get("spatial_id") not in placement_ids:
            issues.append(_issue("SPATIAL_BINDING_ORPHAN", "error", "Telemetría sin colocación.", f"/bindings/telemetry/{index}"))
        if binding.get("aggregation") not in AGGREGATIONS or not binding.get("unit") or not (binding.get("stale_after_ms", 0) > 0):
            issues.append(_issue("SPATIAL_BINDING_TYPE", "error", "Telemetría inválida.", f"/bindings/telemetry/{index}"))
        key = f"{binding.get('spatial_id')}/{binding.get('quantity')}"
        if key in quantities:
            issues.append(_issue("SPATIAL_BINDING_DUPLICATE", "error", f"Cantidad duplicada '{key}'.", f"/bindings/telemetry/{index}"))
        quantities.add(key)
    for kind in ("alarms", "controls"):
        for index, binding in enumerate(bindings.get(kind) or []):
            if binding.get("spatial_id") not in placement_ids:
                issues.append(_issue("SPATIAL_BINDING_ORPHAN", "error", "Vínculo sin colocación.", f"/bindings/{kind}/{index}"))
    visual_ids: set[str] = set()
    part_lookup: dict[str, set[str]] = {}
    for placement in document.get("placements", []):
        symbol_id = placement.get("symbol_id")
        symbols = (catalog or {}).get("symbols") or {}
        definition = symbols.get(symbol_id) or {}
        part_lookup[placement.get("placement_id", "")] = {
            str(part.get("part_id")) for part in (definition.get("moving_parts") or [])
        }
    for index, binding in enumerate(bindings.get("visual") or []):
        binding_id = binding.get("binding_id", "")
        if not binding_id or binding_id in visual_ids:
            issues.append(_issue("SPATIAL_BINDING_DUPLICATE", "error", "Vínculo visual vacío o repetido.", f"/bindings/visual/{index}"))
        visual_ids.add(binding_id)
        if binding.get("spatial_id") not in placement_ids:
            issues.append(_issue("SPATIAL_BINDING_ORPHAN", "error", "Vínculo visual sin colocación.", f"/bindings/visual/{index}"))
        if binding.get("property") not in VISUAL_PROPERTIES:
            issues.append(_issue("SPATIAL_BINDING_TYPE", "error", "Propiedad visual inválida.", f"/bindings/visual/{index}"))
        quantity = binding.get("quantity")
        if quantity not in VISUAL_QUANTITIES or binding.get("unit") not in VISUAL_QUANTITIES.get(quantity, set()):
            issues.append(_issue("SPATIAL_BINDING_UNIT", "error", "Magnitud o unidad visual inválida.", f"/bindings/visual/{index}"))
        if binding.get("integration") not in ("direct", "integrate"):
            issues.append(_issue("SPATIAL_BINDING_TYPE", "error", "Integración visual inválida.", f"/bindings/visual/{index}"))
        if binding.get("sign") not in (1, -1):
            issues.append(_issue("SPATIAL_BINDING_TYPE", "error", "Signo visual inválido.", f"/bindings/visual/{index}"))
        for key in ("scale", "offset"):
            value = binding.get(key, 0)
            if not isinstance(value, (int, float)) or not math.isfinite(float(value)):
                issues.append(_issue("SPATIAL_BINDING_TYPE", "error", f"'{key}' visual no finito.", f"/bindings/visual/{index}"))
        clamp = binding.get("clamp")
        if clamp is not None:
            low, high = clamp.get("min"), clamp.get("max")
            if not isinstance(low, (int, float)) or not isinstance(high, (int, float)) or not (math.isfinite(float(low)) and math.isfinite(float(high))) or low > high:
                issues.append(_issue("SPATIAL_BINDING_LIMIT", "error", "Límites visuales inválidos.", f"/bindings/visual/{index}"))
        if not isinstance(binding.get("stale_after_ms"), (int, float)) or binding.get("stale_after_ms", 0) <= 0:
            issues.append(_issue("SPATIAL_BINDING_TYPE", "error", "Frescura visual inválida.", f"/bindings/visual/{index}"))
        part_id = binding.get("part_id")
        if part_id and part_id not in part_lookup.get(binding.get("spatial_id"), set()):
            issues.append(_issue("SPATIAL_BINDING_PART", "error", "Parte móvil inexistente.", f"/bindings/visual/{index}"))

    relation_ids: set[str] = set()
    relation_edges: list[tuple[str, str, str]] = []
    for index, relation in enumerate(document.get("relations") or []):
        relation_id = relation.get("relation_id", "")
        if not relation_id or relation_id in relation_ids:
            issues.append(_issue("SPATIAL_RELATION_DUPLICATE", "error", "Relación vacía o repetida.", f"/relations/{index}"))
        relation_ids.add(relation_id)
        if relation.get("kind") not in RELATION_KINDS:
            issues.append(_issue("SPATIAL_RELATION_KIND", "error", "Tipo de relación inválido.", f"/relations/{index}", relation_id))
        source = relation.get("from") or {}
        target = relation.get("to") or {}
        for endpoint in (source, target):
            if endpoint.get("placement_id") not in placement_ids:
                issues.append(_issue("SPATIAL_RELATION_ORPHAN", "error", "Extremo de relación inexistente.", f"/relations/{index}", relation_id))
        if source.get("placement_id") == target.get("placement_id"):
            issues.append(_issue("SPATIAL_RELATION_SELF", "error", "Relación de un componente consigo mismo.", f"/relations/{index}", relation_id))
        ratio = relation.get("ratio")
        if not isinstance(ratio, (int, float)) or not math.isfinite(float(ratio)) or float(ratio) == 0:
            issues.append(_issue("SPATIAL_RELATION_RATIO", "error", "Relación finita distinta de cero requerida.", f"/relations/{index}", relation_id))
        if relation.get("unit") not in ("ratio", "mm/rev"):
            issues.append(_issue("SPATIAL_RELATION_UNIT", "error", "Unidad de relación inválida.", f"/relations/{index}", relation_id))
        if relation.get("kind") == "lead_screw" and relation.get("unit") != "mm/rev":
            issues.append(_issue("SPATIAL_RELATION_UNIT", "error", "Husillo requiere mm/rev.", f"/relations/{index}", relation_id))
        if relation.get("source") != "explicit_model":
            issues.append(_issue("SPATIAL_RELATION_SOURCE", "error", "Una relación exige modelo explícito.", f"/relations/{index}", relation_id))
        relation_edges.append((relation_id, str(source.get("placement_id", "")), str(target.get("placement_id", ""))))
    if _has_cycle(relation_edges):
        issues.append(_issue("SPATIAL_RELATION_CYCLE", "error", "Ciclo de relaciones.", "/relations"))

    if catalog is not None:
        issues.extend(validate_symbols(catalog))
    return issues


def _has_cycle(edges: list[tuple[str, str, str]]) -> bool:
    adjacency: dict[str, list[str]] = {}
    for _, left, right in edges:
        if left == right:
            return True
        adjacency.setdefault(left, []).append(right)
        adjacency.setdefault(right, []).append(left)
    visited: set[str] = set()

    def walk(node: str, parent: str | None) -> bool:
        visited.add(node)
        for neighbor in adjacency.get(node, []):
            if neighbor == parent:
                continue
            if neighbor in visited or walk(neighbor, node):
                return True
        return False

    return any(node not in visited and walk(node, None) for node in adjacency)


def require_valid(document: dict[str, Any], catalog: dict[str, Any] | None = None) -> dict[str, Any]:
    try:
        issues = validate_document(document, catalog)
    except (TypeError, ValueError, KeyError, AttributeError, OverflowError) as error:
        raise SpatialValidationError([_issue("SPATIAL_STRUCTURE", "error", f"Estructura espacial inválida: {error}", "/")]) from error
    errors = [entry for entry in issues if entry.get("severity") == "error"]
    if errors:
        raise SpatialValidationError(issues)
    try:
        return seal_document(document)
    except (TypeError, ValueError, KeyError, AttributeError, OverflowError) as error:
        raise SpatialValidationError([_issue("SPATIAL_STRUCTURE", "error", f"Valor espacial no representable: {error}", "/")]) from error


def export_bundle(document: dict[str, Any], catalog: dict[str, Any] | None, bundle_id: str, created_by: str) -> bytes:
    sealed = require_valid(document, catalog)
    catalog_value = normalize_catalog(catalog) or {"contract": SYMBOLS_CONTRACT, "schema_version": 1, "symbols": {}}
    spatial_bytes = canonical_json(sealed).encode("utf-8")
    symbols_bytes = canonical_json(catalog_value).encode("utf-8")
    entries = [
        {"path": "spatial/scene.json", "media_type": "application/json", "bytes": len(spatial_bytes), "sha256": hashlib.sha256(spatial_bytes).hexdigest()},
        {"path": "symbols/catalog.json", "media_type": "application/json", "bytes": len(symbols_bytes), "sha256": hashlib.sha256(symbols_bytes).hexdigest()},
    ]
    manifest = {
        "contract": BUNDLE_CONTRACT,
        "schema_version": 1,
        "bundle_id": bundle_id,
        "created_at": "2026-12-06T00:00:00Z",
        "created_by": created_by,
        "entries": sorted(entries, key=lambda entry: entry["path"]),
        "spatial": {"path": "spatial/scene.json", "contract": SPATIAL_CONTRACT, "digest": sealed["integrity"]["digest"]},
        "symbols": {"path": "symbols/catalog.json", "catalog_id": catalog_value.get("id", ""), "catalog_version": catalog_value.get("version", ""), "digest": hashlib.sha256(symbols_bytes).hexdigest()},
        "scenarios": [],
        "limits": {"max_entries": MAX_ENTRIES, "max_uncompressed_bytes": MAX_UNCOMPRESSED},
    }
    manifest_bytes = canonical_json(manifest).encode("utf-8")
    sums = "".join(f"{entry['sha256']}  {entry['path']}\n" for entry in entries).encode("utf-8")
    output = io.BytesIO()
    with zipfile.ZipFile(output, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for name, payload in (("manifest.json", manifest_bytes), ("spatial/scene.json", spatial_bytes), ("symbols/catalog.json", symbols_bytes), ("SHA256SUMS", sums)):
            info = zipfile.ZipInfo(name, date_time=(2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            archive.writestr(info, payload)
    return output.getvalue()


def import_bundle(data: bytes) -> tuple[dict[str, Any], dict[str, Any], dict[str, Any]]:
    if len(data) > MAX_BUNDLE:
        raise SpatialValidationError([_issue("SPATIAL_LIMIT_EXCEEDED", "error", "Bundle comprimido excedido.", "/")])
    try:
        archive = zipfile.ZipFile(io.BytesIO(data))
    except zipfile.BadZipFile as error:
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "ZIP inválido.", "/")]) from error
    try:
        infos = archive.infolist()
    except (zipfile.BadZipFile, RuntimeError, OSError) as error:
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "ZIP inválido.", "/")]) from error
    if len(infos) > MAX_ENTRIES:
        raise SpatialValidationError([_issue("SPATIAL_LIMIT_EXCEEDED", "error", "Demasiadas entradas.", "/")])
    total = 0
    names: set[str] = set()
    for info in infos:
        name = info.filename
        if name.startswith("/") or ".." in name.split("/") or name.lower() in names:
            raise SpatialValidationError([_issue("SPATIAL_BUNDLE_PATH", "error", f"Ruta no permitida '{name}'.", "/")])
        if info.external_attr & 0o170000 == 0o120000:
            raise SpatialValidationError([_issue("SPATIAL_BUNDLE_PATH", "error", "Enlace simbólico rechazado.", "/")])
        names.add(name.lower())
        total += info.file_size
        if total > MAX_UNCOMPRESSED:
            raise SpatialValidationError([_issue("SPATIAL_LIMIT_EXCEEDED", "error", "Contenido descomprimido excedido.", "/")])

    def read_json(name: str, path: str) -> Any:
        try:
            raw = archive.read(name)
        except (KeyError, zipfile.BadZipFile, RuntimeError, OSError, ValueError) as error:
            raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", f"Entrada ilegible '{name}'.", path)]) from error
        try:
            return json.loads(raw)
        except (json.JSONDecodeError, UnicodeDecodeError, ValueError) as error:
            raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", f"JSON inválido en '{name}'.", path)]) from error

    if "manifest.json" not in archive.namelist():
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "Falta manifest.json.", "/")])
    manifest = read_json("manifest.json", "/manifest")
    if not isinstance(manifest, dict):
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "Manifiesto inválido.", "/manifest")])
    if manifest.get("contract") != BUNDLE_CONTRACT or manifest.get("schema_version") != 1:
        raise SpatialValidationError([_issue("SPATIAL_SCHEMA_VERSION", "error", "Contrato de bundle no soportado.", "/manifest")])
    entries = manifest.get("entries") or []
    if not isinstance(entries, list) or any(not isinstance(entry, dict) for entry in entries):
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "Entradas de manifiesto inválidas.", "/manifest")])
    by_path = {entry.get("path"): entry for entry in entries}
    for entry in entries:
        path = entry.get("path", "")
        if not isinstance(path, str) or path not in archive.namelist():
            raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", f"Entrada ausente '{path}'.", "/manifest")])
        try:
            payload = archive.read(path)
        except (KeyError, zipfile.BadZipFile, RuntimeError, OSError, ValueError) as error:
            raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", f"Entrada ilegible '{path}'.", "/manifest")]) from error
        if len(payload) != entry.get("bytes") or hashlib.sha256(payload).hexdigest() != entry.get("sha256"):
            raise SpatialValidationError([_issue("SPATIAL_INTEGRITY_MISMATCH", "error", f"Checksum no coincide '{path}'.", "/manifest")])
    spatial_meta = manifest.get("spatial")
    symbols_meta = manifest.get("symbols")
    if not isinstance(spatial_meta, dict) or not isinstance(symbols_meta, dict):
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "Referencias de manifiesto inválidas.", "/manifest")])
    spatial_entry = by_path.get(spatial_meta.get("path"))
    symbols_entry = by_path.get(symbols_meta.get("path"))
    if not spatial_entry or not symbols_entry:
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "Faltan documento o catálogo.", "/manifest")])
    document = read_json(spatial_entry["path"], "/spatial")
    catalog = read_json(symbols_entry["path"], "/symbols")
    if not isinstance(document, dict) or not isinstance(catalog, dict):
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "Documento o catálogo inválidos.", "/manifest")])
    spatial_id = document.get("spatial_id", "")
    if not isinstance(spatial_id, str) or spatial_id.startswith(".."):
        raise SpatialValidationError([_issue("SPATIAL_BUNDLE", "error", "Documento inválido.", "/")])
    integrity = document.get("integrity")
    if not isinstance(integrity, dict) or spatial_meta.get("digest") != integrity.get("digest"):
        raise SpatialValidationError([_issue("SPATIAL_INTEGRITY_MISMATCH", "error", "Digest del documento no coincide.", "/manifest")])
    try:
        valid_integrity = verify_integrity(document)
    except (TypeError, ValueError, KeyError, AttributeError, OverflowError):
        valid_integrity = False
    if not valid_integrity:
        raise SpatialValidationError([_issue("SPATIAL_INTEGRITY_MISMATCH", "error", "Integridad del documento inválida.", "/")])
    sealed = require_valid(document, catalog)
    return sealed, catalog, manifest
