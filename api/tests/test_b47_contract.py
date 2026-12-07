"""B47 contract tests: additive visual bindings and explicit relations."""

from __future__ import annotations

import copy
import hashlib

import pytest

from spatial_contract import (
    SpatialValidationError,
    normalize_document,
    require_valid,
    seal_document,
    validate_document,
)


def base_document() -> dict:
    return {
        "contract": "controlcore.spatial/1",
        "schema_version": 1,
        "spatial_id": "industrial:test",
        "revision": 1,
        "title": "Prueba B47",
        "units": {"length": "mm", "angle": "deg"},
        "coordinate_system": {"x": "right", "y": "up", "rotation": "counterclockwise"},
        "frames": [
            {"frame_id": "site:test", "kind": "site", "parent_id": None, "origin_mm": {"x": 0, "y": 0}, "rotation_deg": 0},
            {"frame_id": "level:test", "kind": "level", "parent_id": "site:test", "origin_mm": {"x": 0, "y": 0}, "rotation_deg": 0,
             "extent_mm": {"x": 0, "y": 0, "width": 4000, "height": 3000}},
        ],
        "placements": [
            {"placement_id": "pump-1", "frame_id": "level:test", "symbol_id": "cc.fluid.pump.centrifugal",
             "anchor_mm": {"x": 1000, "y": 1000}, "rotation_deg": 0,
             "footprint_mm": {"x": -350, "y": -250, "width": 700, "height": 500}, "layer_id": "equipment"},
            {"placement_id": "tank-1", "frame_id": "level:test", "symbol_id": "cc.fluid.tank",
             "anchor_mm": {"x": 2500, "y": 1000}, "rotation_deg": 0,
             "footprint_mm": {"x": -300, "y": -350, "width": 600, "height": 700}, "layer_id": "equipment"},
        ],
        "routes": [
            {"route_id": "r-1", "domain": "hydraulic", "connection_type": "hydraulic_line", "layer_id": "connection",
             "from": {"kind": "port", "placement_id": "pump-1", "port_id": "discharge"},
             "to": {"kind": "port", "placement_id": "tank-1", "port_id": "suction"},
             "waypoints_mm": [{"x": 1350, "y": 1000}, {"x": 2200, "y": 1000}]},
        ],
        "layers": [
            {"layer_id": "structure", "name": "Estructura", "kind": "structure", "order": 10, "visible": True, "locked": False},
            {"layer_id": "equipment", "name": "Equipos", "kind": "equipment", "order": 20, "visible": True, "locked": False},
            {"layer_id": "connection", "name": "Conexiones", "kind": "connection", "order": 30, "visible": True, "locked": False},
        ],
        "annotations": [],
        "groups": [],
        "bindings": {
            "equipment": [
                {"spatial_id": "pump-1", "functional_id": "test:pump", "role": "fluid"},
                {"spatial_id": "tank-1", "functional_id": "test:tank", "role": "fluid"},
            ],
            "telemetry": [
                {"binding_id": "tel-pump-angle", "spatial_id": "pump-1", "quantity": "shaft_angle_deg", "unit": "deg",
                 "source": "B43:simulated", "aggregation": "instant", "stale_after_ms": 1000},
            ],
            "alarms": [],
            "controls": [],
            "visual": [
                {"binding_id": "vb-pump", "spatial_id": "pump-1", "property": "rotation", "part_id": "impeller",
                 "quantity": "shaft_angle_deg", "unit": "deg", "integration": "direct", "sign": 1,
                 "scale": 1, "offset": 0, "stale_after_ms": 1000},
            ],
        },
        "relations": [
            {"relation_id": "rel-1", "kind": "coupling", "from": {"placement_id": "pump-1"},
             "to": {"placement_id": "tank-1"}, "ratio": 1, "unit": "ratio", "sign": 1, "source": "explicit_model"},
        ],
        "metadata": {},
        "integrity": {"algorithm": "SHA-256", "digest": ""},
    }


def catalog() -> dict:
    return {
        "contract": "controlcore.symbols/1",
        "symbols": {
            "cc.fluid.pump.centrifugal": {
                "id": "cc.fluid.pump.centrifugal",
                "ports": [
                    {"port_id": "shaft", "domain": "mechanical", "connection_types": ["shaft"], "max_connections": 1},
                    {"port_id": "discharge", "domain": "hydraulic", "connection_types": ["hydraulic_line"], "max_connections": 2},
                ],
                "moving_parts": [{"part_id": "impeller", "pivot_mm": {"x": 0, "y": 0}}],
            },
            "cc.fluid.tank": {
                "id": "cc.fluid.tank",
                "ports": [
                    {"port_id": "suction", "domain": "hydraulic", "connection_types": ["hydraulic_line"], "max_connections": 2},
                ],
                "moving_parts": [{"part_id": "level", "pivot_mm": {"x": 0, "y": 0}}],
            },
        },
        "fallback_id": "cc.fluid.pump.centrifugal",
    }


def test_b47_document_is_valid_and_deterministic():
    document = base_document()
    sealed = require_valid(document, catalog())
    assert sealed["integrity"]["digest"] == seal_document(document)["integrity"]["digest"]
    assert validate_document(sealed, catalog()) == []
    assert sealed["bindings"]["visual"][0]["binding_id"] == "vb-pump"
    assert sealed["relations"][0]["relation_id"] == "rel-1"


def test_b47_absent_extensions_are_not_added():
    document = base_document()
    del document["bindings"]["visual"]
    del document["relations"]
    normalized = normalize_document(document)
    assert "visual" not in normalized["bindings"]
    assert "relations" not in normalized


def test_b47_rejects_bad_visual_unit_and_missing_part():
    document = base_document()
    visual = document["bindings"]["visual"][0]
    visual["unit"] = "rpm"
    visual["part_id"] = "missing"
    codes = {issue["code"] for issue in validate_document(document, catalog())}
    assert "SPATIAL_BINDING_UNIT" in codes
    assert "SPATIAL_BINDING_PART" in codes


def test_b47_rejects_bad_relation_and_cycle():
    document = base_document()
    document["relations"][0]["ratio"] = 0
    document["relations"][0]["source"] = "graphical"
    codes = {issue["code"] for issue in validate_document(document, catalog())}
    assert "SPATIAL_RELATION_RATIO" in codes
    assert "SPATIAL_RELATION_SOURCE" in codes
    document = base_document()
    document["relations"].append(copy.deepcopy(document["relations"][0]) | {
        "relation_id": "rel-2", "from": {"placement_id": "tank-1"}, "to": {"placement_id": "pump-1"},
    })
    codes = {issue["code"] for issue in validate_document(document, catalog())}
    assert "SPATIAL_RELATION_CYCLE" in codes


def test_b47_require_valid_rejects_partial_document():
    document = base_document()
    document["bindings"]["visual"][0]["property"] = "teleport"
    with pytest.raises(SpatialValidationError):
        require_valid(document, catalog())
