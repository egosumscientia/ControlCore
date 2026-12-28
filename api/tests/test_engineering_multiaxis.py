from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_applications import payload, val
from test_engineering_projects import headers, login, project_document, references

APP_ID = "app-multi-coupled"


@pytest.fixture()
def client():
    user_directory.reset(); session_store.clear(); access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    app = create_app(service)
    with TestClient(app) as test_client:
        yield test_client


def multi_payload(*, sync: str = "3", stiffness: str = "0.02", offset: str = "0", following: str = "10") -> dict:
    item = payload("multi_axis")
    item["application"]["application_id"] = APP_ID
    item["parameters"]["sync_tolerance_rad"] = val(sync, "rad")
    item["parameters"]["coupling_stiffness_nm_rad"] = val(stiffness, "N*m/rad")
    item["application"]["axes"][0]["following_error_limit_rad"] = val(following, "rad")
    item["application"]["axes"][1]["ratio"] = val("2", "1")
    item["application"]["axes"][1]["offset_rad"] = val(offset, "rad")
    item["application"]["axes"][1]["following_error_limit_rad"] = val(following, "rad")
    item["application"]["kinematic_relations"] = [{
        "relation_id": "rel-master-y", "kind": "flexible_coupling",
        "master_axis": "axis-x", "follower_axis": "axis-y",
        "ratio": val("2", "1"), "offset_rad": val(offset, "rad"),
        "stiffness_nm_rad": val(stiffness, "N*m/rad"),
        "damping_nms_rad": val("0.02", "N*m*s/rad"),
    }]
    return item


def seed(client, **kwargs) -> str:
    technician = login(client, "technician")
    h = headers(technician)
    assert client.post("/api/v1/engineering/projects", json={"document": project_document(), "references": references()}, headers=h).status_code == 201
    created = client.post("/api/v1/engineering/applications", json=multi_payload(**kwargs), headers=h)
    assert created.status_code == 201, created.text
    return technician


def simulate(client, h, **body):
    response = client.post(
        f"/api/v1/engineering/applications/{APP_ID}/simulate-multiaxis",
        json={"master_rpm": "100", "duration_ms": 500, "coupling": True, "seed": 3, **body},
        headers=h,
    )
    assert response.status_code == 200, response.text
    return response.json()


def test_ratio_synchronization_is_analytical_and_deterministic(client):
    technician = seed(client)
    h = headers(technician)
    first = simulate(client, h)
    second = simulate(client, h)
    assert first["faulted"] is False
    assert first["validity"] == "nominal"
    assert first["coupling"]["enabled"] is True
    assert first["trace_sha256"] == second["trace_sha256"]
    assert first["axis_count"] == 2
    by_axis = {row["axis_id"]: row for row in first["analytical"]}
    assert by_axis["axis-x"]["ratio"] == "1"
    assert by_axis["axis-y"]["ratio"] == "2"
    observed_y = float(by_axis["axis-y"]["observed_speed_rpm"])
    expected_y = float(by_axis["axis-y"]["expected_speed_rpm"])
    assert abs(observed_y - expected_y) / expected_y < 0.15
    assert float(first["maximum_relation_error_rad"]) <= float(first["sync_tolerance_rad"])


def test_flexible_coupling_propagates_a_disturbance_between_axes(client):
    """Escenario A: perturbación 0,1 N·m dentro del margen transitorio del arranque.

    Base independiente: F02/A10 (ME-LYNCH-PARK §5.2/§8.9.1 vía matriz IV) define
    e = θ_f - r·θ_m - o y T = k·e + c·ė, aplicando +T al seguidor y -r·T al
    maestro. Una carga positiva en el maestro reduce su avance relativo; la
    reacción acoplada frena al seguidor respecto del caso desacoplado (mismo
    signo y umbral original >1 rpm conservado, sin derivarlo de lo observado).
    La perturbación de 0,1 N·m se mantiene por debajo del disparo de Reversal
    B15 (docs/04-modulos/proteccion-B15.md: |ref|>50 rpm, |ω|>1 rpm, 100 ms).
    """
    technician = seed(client)
    h = headers(technician)
    coupled = simulate(client, h, disturbance_axis=0, disturbance_torque_nm="0.1")
    decoupled = simulate(client, h, disturbance_axis=0, disturbance_torque_nm="0.1", coupling=False)
    assert coupled["faulted"] is False
    assert decoupled["faulted"] is False
    assert coupled["validity"] == "nominal"
    assert decoupled["validity"] == "nominal"
    assert coupled["coupling"]["enabled"] is True
    assert decoupled["coupling"]["enabled"] is False
    assert float(coupled["maximum_relation_error_rad"]) > 0.1
    assert float(decoupled["maximum_relation_error_rad"]) == 0.0
    coupled_y = next(row for row in coupled["analytical"] if row["axis_id"] == "axis-y")
    decoupled_y = next(row for row in decoupled["analytical"] if row["axis_id"] == "axis-y")
    assert float(coupled_y["observed_speed_rpm"]) < float(decoupled_y["observed_speed_rpm"])
    assert abs(float(coupled_y["observed_speed_rpm"]) - float(decoupled_y["observed_speed_rpm"])) > 1.0


def test_reversal_protection_blocks_disturbance_propagation_at_0_3_nm(client):
    """Escenario B: 0,3 N·m en arranque activa B15 Reversal y enclava el grupo.

    Criterio aprobado (RF-018; HZ-006; docs/04-modulos/proteccion-B15.md):
    inversión = signo de velocidad opuesto a la referencia, |ref| > 50 rpm y
    |ω| > 1 rpm durante 100 ms; respuesta: parada controlada con enclavamiento
    sin reanudación automática. La carga transitoria supera la capacidad de
    seguimiento durante la rampa y la protección debe interrumpir la
    propagación, sin recuperación no autorizada dentro del horizonte.
    """
    technician = seed(client)
    h = headers(technician)
    coupled = simulate(client, h, disturbance_axis=0, disturbance_torque_nm="0.3", duration_ms=800)
    decoupled = simulate(client, h, disturbance_axis=0, disturbance_torque_nm="0.3", coupling=False, duration_ms=800)
    for result in (coupled, decoupled):
        assert result["faulted"] is True
        assert result["fault_axis"] == "axis_fault:0"
        assert result["validity"] == "fuera_de_dominio"
        axis0 = next(row for row in result["axes"] if row["axis"] == "0")
        axis1 = next(row for row in result["axes"] if row["axis"] == "1")
        assert axis0["faulted"] == "true"
        assert axis0["running"] == "false"
        assert float(axis0["speed_rpm"]) < -1.0
        assert axis1["running"] == "false"
        assert abs(float(axis1["speed_rpm"])) <= 1.0
    coupled_y = next(row for row in coupled["analytical"] if row["axis_id"] == "axis-y")
    decoupled_y = next(row for row in decoupled["analytical"] if row["axis_id"] == "axis-y")
    assert abs(float(coupled_y["observed_speed_rpm"]) - float(decoupled_y["observed_speed_rpm"])) <= 1.0


def test_offset_relation_and_synchronization_limit(client):
    technician = seed(client, offset="0.5")
    h = headers(technician)
    moved = simulate(client, h, master_position_rad="1.0", duration_ms=1500)
    assert moved["faulted"] is False
    assert moved["coupling"]["final_relation_errors"]
    assert abs(float(moved["coupling"]["final_relation_errors"][0]["error_rad"])) <= float(moved["sync_tolerance_rad"])


def test_synchronization_limit_marks_result_out_of_domain(client):
    technician = seed(client, sync="0.01", stiffness="0", following="0.01")
    result = simulate(client, headers(technician), coupling=False)
    assert result["sync_violation"] != ""
    assert result["validity"] == "fuera_de_dominio"


def test_axis_fault_trips_the_coordinated_group(client):
    technician = seed(client)
    result = simulate(client, headers(technician), fault_axis=1, fault="bus_undervoltage")
    assert result["faulted"] is True
    assert result["validity"] == "fuera_de_dominio"
    assert result["fault_axis"]


def test_multiaxis_configuration_and_results_are_persisted(client):
    technician = seed(client)
    h = headers(technician)
    result = simulate(client, h)
    record = client.get(f"/api/v1/engineering/applications/{APP_ID}", headers=h).json()
    document = record["document"]
    document["multiaxis_result"] = result
    document["application"]["kinematic_relations"][0]["relation_id"] = "rel-persisted"
    saved = client.put(
        f"/api/v1/engineering/applications/{APP_ID}",
        json={"document": document, "expected_revision": record["revision"]},
        headers=h,
    )
    assert saved.status_code == 200, saved.text
    stored = client.get(f"/api/v1/engineering/applications/{APP_ID}", headers=h).json()
    assert stored["document"]["multiaxis_result"]["trace_sha256"] == result["trace_sha256"]
    assert stored["document"]["application"]["kinematic_relations"][0]["relation_id"] == "rel-persisted"
    assert stored["document"]["application"]["axes"][1]["ratio"]["value"] == "2"
