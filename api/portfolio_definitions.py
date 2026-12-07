"""Permanent CC-P01..CC-P08 portfolio definitions.

Parameters and requirements are authored here; all calculations, validation,
simulation, sequences, commissioning and reports are executed by the real
ControlCore engines. No physical result is precomputed.
"""

from __future__ import annotations

import hashlib
from typing import Any

from engineering_contract import canonical_json, sha256_hex

PROJECT_IDS = [f"CC-P{i:02d}" for i in range(1, 9)]


def val(value: str, unit: str, source: str = "portfolio:declared") -> dict[str, Any]:
    return {"value": value, "unit": unit, "data_class": "declarado", "source_ref": source, "validity": "nominal"}


def _hash(value: Any) -> str:
    return "sha256:" + sha256_hex(canonical_json(value))


def scenario(project_id: str, suffix: str, seed: int, data_mode: str = "simulado") -> dict[str, Any]:
    body = {"scenario_id": f"scn-{project_id}-{suffix}", "project_id": project_id, "seed": seed, "data_mode": data_mode}
    return {
        "kind": "scenario", "id": body["scenario_id"], "revision": "1",
        "content_hash": _hash(body), "seed": seed, "data_mode": data_mode, "clock_domain": "simulated",
    }


def _assets(project_id: str, extra: list[dict[str, Any]]) -> list[dict[str, Any]]:
    base = [
        {"asset_id": f"{project_id}-motor", "name": "Motor principal", "asset_kind": "motor", "family": "dc", "variant": "pmdc",
         "catalog_ref": {"kind": "catalog_component", "id": "b22-motor-dc-gr63x55", "revision": "3"},
         "axis_ids": [f"{project_id}-axis"], "parent_asset_id": None, "status": "activo"},
        {"asset_id": f"{project_id}-drive", "name": "Accionamiento", "asset_kind": "drive", "family": "dc", "variant": "h_bridge",
         "catalog_ref": {"kind": "catalog_component", "id": "b22-drive-vnh5019", "revision": "3"},
         "axis_ids": [], "parent_asset_id": None, "status": "activo"},
        {"asset_id": f"{project_id}-controller", "name": "Controlador ESP32-S3", "asset_kind": "controller",
         "catalog_ref": {"kind": "catalog_component", "id": "b22-controller-esp32s3", "revision": "3"},
         "axis_ids": [], "parent_asset_id": None, "status": "activo"},
    ]
    return base + extra


def _sizing_inputs(torque: str = "0.02", inertia: str = "0.0004", speed: str = "100") -> dict[str, Any]:
    return {
        "load": {
            "static_torque_nm": val(torque, "N*m"), "friction_torque_nm": val("0.005", "N*m"),
            "inertia_kg_m2": val(inertia, "kg*m2"), "motor_inertia_kg_m2": val("0.00001", "kg*m2"),
        },
        "transmission": {"ratio": val("2", "1"), "efficiency": val("0.9", "1")},
        "motion": {"initial_speed_rad_s": val("0", "rad/s"), "final_speed_rad_s": val(speed, "rad/s"), "acceleration_time_s": val("0.5", "s")},
        "cycle": {"segments": [
            {"duration_s": val("1", "s"), "speed_rad_s": val(str(float(speed) / 2), "rad/s"), "torque_nm": val(torque, "N*m")},
            {"duration_s": val("2", "s"), "speed_rad_s": val(speed, "rad/s"), "torque_nm": val(torque, "N*m")},
        ]},
        "braking": {"torque_nm": val("0.1", "N*m"), "initial_speed_rad_s": val(speed, "rad/s"), "final_speed_rad_s": val("0", "rad/s")},
        "thermal": {"resistance_k_per_w": val("2", "K/W"), "time_constant_s": val("60", "s"), "motor_efficiency": val("0.8", "1")},
        "environment": {"ambient_temperature_c": val("25", "C"), "altitude_m": val("2600", "m"), "cooling": val("natural", "1")},
        "supply": {"voltage_v": val("24", "V")},
        "limits": {"max_speed_rad_s": val("300", "rad/s"), "max_torque_nm": val("0.25", "N*m"), "max_power_w": val("100", "W"), "max_ambient_temperature_c": val("40", "C")},
    }


def _envelope(kind: str) -> dict[str, Any]:
    torque = {"pump": "20", "compressor": "50", "hoist": "50", "fan": "10", "conveyor": "10", "winding": "10", "positioning": "10", "multi_axis": "10"}[kind]
    power = {"pump": "3000", "fan": "1000", "compressor": "10000", "hoist": "2000", "conveyor": "2000", "winding": "2000", "positioning": "2000", "multi_axis": "2000"}[kind]
    return {
        "max_speed_rad_s": val("200", "rad/s"), "max_torque_nm": val(torque, "N*m"), "max_power_w": val(power, "W"),
        "max_acceleration_rad_s2": val("100", "rad/s2"),
        "temperature_range_c": {"min": val("0", "C"), "max": val("40", "C")},
        "duty_cycle": "S1", "interlocks": [],
    }


def _application(project_id: str, kind: str, parameters: dict[str, Any], scenario_ref: dict[str, Any]) -> dict[str, Any]:
    payload = {
        "application": {
            "application_id": f"app-{project_id}", "kind": kind, "project_id": f"prj-{project_id}",
            "installation_id": f"inst-{project_id}", "asset_id": f"{project_id}-motor", "axis_id": f"{project_id}-axis",
            "status": "borrador",
        },
        "parameters": parameters,
        "operating_envelope": _envelope(kind),
        "simulation_binding": {
            "model_ref": {"kind": "b7_model", "id": "dc-pmdc", "revision": "1"},
            "family": "dc", "variant": "pmdc",
            "scenario_ref": scenario_ref, "seed": 12345, "clock_domain": "simulated",
            "time_scale": "1", "data_mode": "simulado",
        },
        "constraints": {"interlocks": []},
    }
    if kind == "compressor":
        payload["application"]["compressor_type"] = "reciprocating"
    if kind == "multi_axis":
        payload["application"]["axes"] = [
            {"axis_id": f"{project_id}-x", "inertia_kg_m2": val("0.01", "kg*m2"), "max_speed_rad_s": val("10", "rad/s"), "max_torque_nm": val("1", "N*m")},
            {"axis_id": f"{project_id}-y", "inertia_kg_m2": val("0.01", "kg*m2"), "max_speed_rad_s": val("10", "rad/s"), "max_torque_nm": val("1", "N*m")},
        ]
    return payload


def _sequence(project_id: str) -> dict[str, Any]:
    return {
        "sequence": {
            "sequence_id": f"seq-{project_id}", "project_id": f"prj-{project_id}", "installation_id": f"inst-{project_id}",
            "language": "sfc", "profile": "controlcore.sfc/1",
            "standard_ref": "IEC 61131-3 SFC; IEC 60848 GRAFCET", "status": "borrador",
        },
        "interface": {
            "inputs": [{"name": "start", "type": "bool", "unit": "1", "source_ref": "B16:start"}],
            "outputs": [{"name": "run", "command_ref": "cmd-run", "type": "bool"}],
            "internal_vars": [], "io_mapping": [], "axis_refs": [f"{project_id}-axis"],
        },
        "steps": [
            {"step_id": "s0", "name": "Inicio", "initial": True, "actions": [], "position": {"x": 40, "y": 40}},
            {"step_id": "s1", "name": "Marcha", "initial": False, "actions": [{"qualifier": "S", "action_ref": "cmd-run", "duration_ms": None}], "position": {"x": 220, "y": 40}},
            {"step_id": "s2", "name": "Parada", "initial": False, "actions": [{"qualifier": "R", "action_ref": "cmd-run", "duration_ms": None}], "position": {"x": 400, "y": 40}},
        ],
        "transitions": [
            {"transition_id": "t0", "source_step_ids": ["s0"], "target_step_ids": ["s1"], "condition": {"expression_ref": "e0", "expression": {"op": "eq", "left": {"var": "start"}, "right": {"const": True}}}},
            {"transition_id": "t1", "source_step_ids": ["s1"], "target_step_ids": ["s2"], "condition": {"expression_ref": "e1", "expression": {"op": "not", "arg": {"op": "eq", "left": {"var": "start"}, "right": {"const": True}}}}},
            {"transition_id": "t2", "source_step_ids": ["s2"], "target_step_ids": ["s0"], "condition": {"expression_ref": "e2", "expression": {"op": "eq", "left": {"const": 1}, "right": {"const": 1}}}},
        ],
        "branches": [],
        "timing": {"scan_period_ms": 1, "time_base_ms": 1, "watchdog_ms": 10},
        "semantics": {"firing_policy": "deterministic_single_scan", "max_transitions_per_scan": 1},
    }


def _case(project_id: str, case_id: str, scenario_ref: dict[str, Any], *, fault: bool = False) -> dict[str, Any]:
    return {
        "case_id": case_id,
        "scenario_ref": scenario_ref,
        "setup": {"initial_output": "0"},
        "steps": [{"at_ms": 0, "input": "1"}],
        "expected": {"metric": "final_output", "value": "0.0" if fault else "1.0", "unit": "1", "tolerance": "0.05"},
        "abort_conditions": [{"op": "gt", "value": "10"}],
        "evidence_required": ["trace"],
        "simulation": {
            "model": "first_order", "gain": "1", "tau_s": "0.5", "initial_output": "0",
            "sample_period_ms": 10, "duration_ms": 4000,
            "inputs": [{"at_ms": 0, "value": "1"}],
            "faults": [{"at_ms": 1000, "fault": "sensor_loss", "active": True}] if fault else [],
            "noise_sigma": "0",
        },
    }


def _protocol(project_id: str, assets: list[dict[str, Any]], case_ref: dict[str, Any], *, suffix: str, fault: bool) -> dict[str, Any]:
    return {
        "protocol": {
            "protocol_id": f"prt-{project_id}-{suffix}", "project_id": f"prj-{project_id}", "installation_id": f"inst-{project_id}",
            "objective": "aceptacion_virtual_falla" if fault else "aceptacion_virtual_nominal",
            "scope": {"asset_ids": [item["asset_id"] for item in assets], "axis_ids": [f"{project_id}-axis"]},
            "mode": "virtual", "safety": "sin_energizacion", "roles": ["tecnico", "administrador"], "status": "borrador",
        },
        "preconditions": [{"kind": "project", "record_id": f"prj-{project_id}"}],
        "cases": [case_ref],
    }


P06_LEAD_MM_REV = 5.0


def _signals(kind: str, project_id: str) -> list[dict[str, Any]]:
    """Declared kinematic mapping from simulated motor speed to station signals."""
    speed_rad_s = 2 * 3.141592653589793 / 60
    rows: dict[str, list[tuple[str, str, float, float]]] = {
        "pump": [
            ("pump-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("motor-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("pump-1", "flow_l_min", "L/min", 0.0, 12.0),
        ],
        "conveyor": [
            ("gearmotor-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("product-1", "velocity_mm_s", "mm/s", speed_rad_s / 2 * 0.1 * 1000, 0.0),
            ("conveyor-1", "velocity_mm_s", "mm/s", speed_rad_s / 2 * 0.1 * 1000, 0.0),
            ("roller-1", "shaft_speed_rpm", "rpm", 0.5, 0.0),
        ],
        "fan": [
            ("fan-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("duct-1", "flow_l_min", "L/min", 0.0, 3000.0),
            ("damper-1", "operating_state", "1", 0.0, 1.0),
        ],
        "hoist": [
            ("hoist-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("pulley-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("load-1", "velocity_mm_s", "mm/s", -speed_rad_s * 0.1 * 1000, 0.0),
        ],
        "compressor": [
            ("compressor-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("air-tank-1", "pressure_bar", "bar", 0.0, 2.0),
            ("air-valve-1", "operating_state", "1", 0.0, 1.0),
        ],
        "winding": [
            ("winder-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("unwinder-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("web-1", "velocity_mm_s", "mm/s", 1000.0, 0.0),
        ],
        "positioning": [
            ("screw-1", "shaft_speed_rpm", "rpm", 1.0, 0.0),
            ("table-1", "velocity_mm_s", "mm/s", P06_LEAD_MM_REV / 60, 0.0),
            ("motor-p", "shaft_speed_rpm", "rpm", 1.0, 0.0),
        ],
        "multi_axis": [],
    }[kind]
    return [
        {"spatial_id": spatial_id, "quantity": quantity, "unit": unit, "scale": scale, "offset": offset}
        for spatial_id, quantity, unit, scale, offset in rows
    ]


def _application_parameters(kind: str) -> dict[str, Any]:
    return {
        "conveyor": {
            "mass_kg": val("50", "kg"), "belt_speed_m_s": val("0.5", "m/s"), "friction_coefficient": val("0.05", "1"),
            "incline_deg": val("0", "deg"), "pulley_radius_m": val("0.1", "m"), "gear_ratio": val("2", "1"), "gear_efficiency": val("0.9", "1"),
        },
        "pump": {
            "flow_m3_s": val("0.0002", "m3/s"), "head_m": val("3", "m"), "density_kg_m3": val("1000", "kg/m3"),
            "efficiency": val("0.65", "1"), "static_head_m": val("1", "m"), "rated_speed_rad_s": val("100", "rad/s"),
        },
        "fan": {
            "flow_m3_s": val("0.05", "m3/s"), "pressure_pa": val("300", "Pa"), "density_kg_m3": val("1.2", "kg/m3"),
            "efficiency": val("0.6", "1"), "rated_speed_rad_s": val("100", "rad/s"),
        },
        "compressor": {
            "flow_m3_s": val("0.001", "m3/s"), "suction_pressure_pa": val("100000", "Pa"), "discharge_pressure_pa": val("200000", "Pa"),
            "efficiency": val("0.7", "1"), "rated_speed_rad_s": val("100", "rad/s"),
        },
        "hoist": {
            "mass_kg": val("20", "kg"), "gravity_m_s2": val("9.80665", "m/s2"), "radius_m": val("0.1", "m"),
            "counterweight_kg": val("5", "kg"), "brake_torque_nm": val("20", "N*m"), "speed_m_s": val("0.5", "m/s"),
        },
        "positioning": {
            "mass_kg": val("5", "kg"), "inertia_kg_m2": val("0.005", "kg*m2"), "stroke_m": val("0.3", "m"),
            "acceleration_m_s2": val("2", "m/s2"), "drive_radius_m": val("0.05", "m"),
            "deceleration_m_s2": val("2", "m/s2"), "dwell_s": val("0.1", "s"),
            "precision_m": val("0.0001", "m"), "friction_nm": val("0.1", "N*m"),
        },
        "winding": {
            "tension_n": val("10", "N"), "radius_min_m": val("0.05", "m"), "radius_max_m": val("0.2", "m"),
            "width_m": val("0.3", "m"), "line_speed_m_s": val("1", "m/s"), "inertia_kg_m2": val("0.005", "kg*m2"), "taper": val("0.1", "1"),
        },
        "multi_axis": {
            "sync_tolerance_rad": val("0.001", "rad"), "coupling_stiffness_nm_rad": val("100", "N*m/rad"), "max_speed_rad_s": val("10", "rad/s"),
        },
    }[kind]


def _extra_assets(project_id: str, kind: str) -> list[dict[str, Any]]:
    load_kind = {"pump": "load", "conveyor": "load", "fan": "load", "hoist": "load", "compressor": "load", "winding": "load", "positioning": "actuator", "multi_axis": "actuator"}[kind]
    extras = [
        {"asset_id": f"{project_id}-load", "name": "Carga de máquina", "asset_kind": load_kind, "axis_ids": [], "parent_asset_id": None, "status": "activo"},
        {"asset_id": f"{project_id}-sensor", "name": "Sensor de posición", "asset_kind": "sensor", "axis_ids": [], "parent_asset_id": None, "status": "activo"},
    ]
    if kind == "multi_axis":
        extras.append({"asset_id": f"{project_id}-controller-x", "name": "Controlador de eje X", "asset_kind": "controller", "axis_ids": [f"{project_id}-x"], "parent_asset_id": None, "status": "activo"})
    return extras


SPECS: dict[str, dict[str, Any]] = {
    "CC-P01": {"code": "CC-P01", "name": "Sistema de bombeo", "kind": "pump", "report": "project_dossier"},
    "CC-P02": {"code": "CC-P02", "name": "Transportadora industrial", "kind": "conveyor", "report": "project_dossier"},
    "CC-P03": {"code": "CC-P03", "name": "Sistema de ventilación", "kind": "fan", "report": "project_dossier"},
    "CC-P04": {"code": "CC-P04", "name": "Sistema de elevación", "kind": "hoist", "report": "project_dossier"},
    "CC-P05": {"code": "CC-P05", "name": "Sistema de aire comprimido", "kind": "compressor", "report": "project_dossier"},
    "CC-P06": {"code": "CC-P06", "name": "Bobinadora industrial", "kind": "winding", "report": "project_dossier"},
    "CC-P07": {"code": "CC-P07", "name": "Mesa de posicionamiento", "kind": "positioning", "report": "project_dossier"},
    "CC-P08": {"code": "CC-P08", "name": "Máquina multieje coordinada", "kind": "multi_axis", "report": "application_characterization"},
}


def definition(code: str) -> dict[str, Any]:
    spec = SPECS[code]
    project_id = f"prj-{code}"
    kind = spec["kind"]
    assets = _assets(code, _extra_assets(code, kind))
    nominal = scenario(code, "nominal", 12345)
    fault = scenario(code, "fault", 12346)
    sequence = _sequence(code)
    acceptance = _protocol(code, assets, _case(code, "nominal", nominal), suffix="acceptance", fault=False)
    fault_protocol = _protocol(code, assets, _case(code, "fault", fault, fault=True), suffix="fault", fault=True)
    sizing = {
        "study": {
            "study_id": f"siz-{code}", "project_id": project_id, "installation_id": f"inst-{code}",
            "asset_id": f"{code}-motor", "axis_id": f"{code}-axis", "purpose": "seleccion_motor",
            "method_version": "controlcore.sizing.method/1", "status": "borrador",
        },
        "inputs": _sizing_inputs(),
    }
    application = _application(code, kind, _application_parameters(kind), nominal)
    return {
        "code": code, "project_id": project_id, "name": spec["name"], "kind": kind,
        "installation_id": f"inst-{code}", "spatial_id": f"spatial:{code}",
        "assets": assets, "axis_ids": [f"{code}-axis"], "scenarios": [nominal, fault],
        "sizing": sizing, "application": application, "sequence": sequence,
        "protocols": [acceptance, fault_protocol], "report_type": spec["report"],
        "signals": _signals(kind, code),
        "requirements": [f"REQ-{code}-001", f"REQ-{code}-002", f"REQ-{code}-003"],
    }


def project_document(code: str, spatial_id: str, actor: str = "portfolio") -> dict[str, Any]:
    item = definition(code)
    assets = item["assets"]
    scenarios = item["scenarios"]
    return {
        "project": {
            "project_id": item["project_id"], "code": code, "name": item["name"],
            "customer_ref": "makeAutomatic-portfolio", "timezone": "America/Bogota",
            "description": f"Proyecto demostrativo permanente {code}",
        },
        "scope": {
            "installation_ids": [item["installation_id"]],
            "asset_ids": [asset["asset_id"] for asset in assets],
            "axis_ids": item["axis_ids"],
        },
        "installations": [{
            "installation_id": item["installation_id"], "name": item["name"], "site": "Demostración virtual",
            "spatial_id": spatial_id, "timezone": "America/Bogota",
            "asset_ids": [asset["asset_id"] for asset in assets], "status": "activa",
        }],
        "assets": assets,
        "configurations": [],
        "scenarios": scenarios,
        "documents": [],
        "permissions": [],
        "traceability": [
            {"requirement_id": req, "artifact_ref": {"kind": "project", "id": item["project_id"], "revision": "1"}, "status": "cubierto"}
            for req in item["requirements"]
        ],
        "provenance": {"origin": "generado", "tool": "portfolio.installer/1", "source_refs": ["B22", "B41", "B42", "B43", "B45", "B46", "B47"]},
    }


def references(code: str) -> dict[str, Any]:
    item = definition(code)
    return {
        "spatial_ids": [item["spatial_id"]],
        "configuration_ids": [],
        "scenario_ids": [entry["id"] for entry in item["scenarios"]],
        "catalog_ids": ["b22-motor-dc-gr63x55", "b22-drive-vnh5019", "b22-controller-esp32s3"],
    }
