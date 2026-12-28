"""CC-ROB-02: validación focalizada de campos opcionales, unidades y estructuras."""

from __future__ import annotations

import copy

import pytest
from fastapi.testclient import TestClient

import test_engineering_applications as app_fixtures
import test_engineering_commissioning as comm_fixtures
import test_engineering_sequences as seq_fixtures
import test_engineering_sizing as sizing_fixtures
import test_engineering_tuning as tuning_fixtures
from engineering_store import InMemoryEngineeringStore
from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService
from test_engineering_projects import headers, login, project_document, references


@pytest.fixture()
def client():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    service.engineering.store = InMemoryEngineeringStore()
    service.engineering.persistent = False
    app = create_app(service)
    with TestClient(app, raise_server_exceptions=False) as test_client:
        yield test_client


def auth(client) -> dict[str, str]:
    technician = login(client, "technician")
    h = headers(technician)
    created = client.post(
        "/api/v1/engineering/projects",
        json={"document": project_document(), "references": references()},
        headers=h,
    )
    assert created.status_code == 201, created.text
    return h


@pytest.mark.parametrize(
    "mutate",
    [
        lambda p: p["cycle"]["segments"][0].update(duration_s=sizing_fixtures.val("1", "A")),
        lambda p: p["cycle"]["segments"][0].update(speed_rad_s=sizing_fixtures.val("50", "N*m")),
        lambda p: p["cycle"]["segments"][0].update(torque_nm=sizing_fixtures.val("0.1", "V")),
        lambda p: p["braking"].update(torque_nm=sizing_fixtures.val("0.2", "V")),
        lambda p: p["braking"].update(initial_speed_rad_s=sizing_fixtures.val("100", "A")),
        lambda p: p["braking"].update(final_speed_rad_s=sizing_fixtures.val("0", "A")),
        lambda p: p["limits"].update(max_speed_rad_s=sizing_fixtures.val("300", "A")),
        lambda p: p["limits"].update(max_torque_nm=sizing_fixtures.val("0.2", "A")),
        lambda p: p["limits"].update(max_power_w=sizing_fixtures.val("100", "J")),
        lambda p: p["limits"].update(max_ambient_temperature_c=sizing_fixtures.val("40", "K")),
        lambda p: p["environment"].update(ambient_temperature_c=sizing_fixtures.val("30", "K")),
        lambda p: p["environment"].update(altitude_m=sizing_fixtures.val("0", "s")),
        lambda p: p["supply"].update(voltage_v=sizing_fixtures.val("24", "A")),
    ],
)
def test_sizing_optional_units_are_enforced(client, mutate):
    h = auth(client)
    inputs = sizing_fixtures.inputs()
    mutate(inputs)
    response = client.post(
        "/api/v1/engineering/sizing/preview",
        json={"study": sizing_fixtures.study(), "inputs": inputs},
        headers=h,
    )
    assert response.status_code == 422, response.text
    assert response.json()["error"]["code"] == "SIZING_UNIT_INVALID"


def test_sizing_valid_optional_units_remain_accepted(client):
    h = auth(client)
    response = client.post(
        "/api/v1/engineering/sizing/preview",
        json={"study": sizing_fixtures.study(), "inputs": sizing_fixtures.inputs()},
        headers=h,
    )
    assert response.status_code == 200, response.text


def test_application_rejects_unknown_parameters_and_malformed_interface(client):
    h = auth(client)
    valid = client.post("/api/v1/engineering/applications/preview", json=app_fixtures.payload(), headers=h)
    assert valid.status_code == 200, valid.text
    unknown = app_fixtures.payload()
    unknown["parameters"]["thermodynamic_model"] = app_fixtures.val("isentropic", "1")
    response = client.post("/api/v1/engineering/applications/preview", json=unknown, headers=h)
    assert response.status_code == 422, response.text
    assert response.json()["error"]["code"] == "APPLICATION_PARAMETER_INVALID"
    bad_interface = app_fixtures.payload()
    bad_interface["interface"] = {"inputs": "x", "outputs": [], "axis_refs": []}
    response = client.post("/api/v1/engineering/applications/preview", json=bad_interface, headers=h)
    assert response.status_code == 422, response.text
    bad_constraints = app_fixtures.payload()
    bad_constraints["constraints"] = {"interlocks": [{"x": 1}]}
    response = client.post("/api/v1/engineering/applications/preview", json=bad_constraints, headers=h)
    assert response.status_code == 422, response.text


@pytest.mark.parametrize(
    "mutate",
    [
        lambda p, e, a: a.update(constraints=[]),
        lambda p, e, a: a["convergence"].update(tolerance="abc"),
        lambda p, e, a: a.pop("convergence"),
        lambda p, e, a: a["convergence"].update(max_iterations="100"),
        lambda p, e, a: e["safety_limits"].update(max_speed_rad_s={"value": "100"}),
        lambda p, e, a: e.update(seed=True),
        lambda p, e, a: e.update(excitation="bogus"),
        lambda p, e, a: p.update(order="1"),
        lambda p, e, a: p["parameters"]["gain"].update(unit="s"),
        lambda p, e, a: a.update(version=1),
    ],
)
def test_tuning_rejects_malformed_declared_fields(client, mutate):
    h = auth(client)
    plant = tuning_fixtures.plant()
    experiment = tuning_fixtures.experiment()
    algorithm = tuning_fixtures.algorithm()
    mutate(plant, experiment, algorithm)
    response = client.post(
        "/api/v1/engineering/tuning/preview",
        json={"study": tuning_fixtures.study(), "plant_model": plant, "experiment": experiment, "algorithm": algorithm},
        headers=h,
    )
    assert response.status_code == 422, response.text


def test_tuning_valid_declared_fields_remain_accepted(client):
    h = auth(client)
    response = client.post(
        "/api/v1/engineering/tuning/preview",
        json={
            "study": tuning_fixtures.study(),
            "plant_model": tuning_fixtures.plant(),
            "experiment": tuning_fixtures.experiment(),
            "algorithm": tuning_fixtures.algorithm(),
        },
        headers=h,
    )
    assert response.status_code == 200, response.text


@pytest.mark.parametrize(
    "mutate",
    [
        lambda p: p["protocol"].update(scope={"asset_ids": "asset-0000"}),
        lambda p: p["cases"][0].update(setup="x"),
        lambda p: p["cases"][0].update(steps="x"),
        lambda p: p["cases"][0].update(steps=[1]),
    ],
)
def test_commissioning_rejects_malformed_case_fields(client, mutate):
    h = auth(client)
    payload = {"protocol": comm_fixtures.protocol(), "preconditions": [], "cases": [comm_fixtures.case()]}
    mutate(payload)
    response = client.post("/api/v1/engineering/commissioning/preview", json=payload, headers=h)
    assert response.status_code == 422, response.text
    assert response.json()["error"]["code"] == "COMMISSIONING_CASE_INVALID"


def test_commissioning_rejects_unknown_core_family_and_accepts_valid(client):
    h = auth(client)
    valid = client.post(
        "/api/v1/engineering/commissioning/preview",
        json={"protocol": comm_fixtures.protocol(), "preconditions": [], "cases": [comm_fixtures.core_case()]},
        headers=h,
    )
    assert valid.status_code == 200, valid.text
    core = comm_fixtures.core_case()
    core["simulation"]["family"] = "nope"
    response = client.post(
        "/api/v1/engineering/commissioning/preview",
        json={"protocol": comm_fixtures.protocol(), "preconditions": [], "cases": [core]},
        headers=h,
    )
    assert response.status_code == 422, response.text
    assert response.json()["error"]["code"] == "COMMISSIONING_CASE_INVALID"


@pytest.mark.parametrize(
    "mutate",
    [
        lambda p: p["interface"].update(io_mapping="x"),
        lambda p: p["interface"].update(axis_refs="x"),
        lambda p: p["steps"][0].update(position="x"),
        lambda p: p["timing"].pop("time_base_ms"),
        lambda p: p["timing"].update(time_base_ms=0),
    ],
)
def test_sequence_rejects_malformed_optional_fields(client, mutate):
    h = auth(client)
    payload = seq_fixtures.payload()
    mutate(payload)
    response = client.post("/api/v1/engineering/sequences/preview", json=payload, headers=h)
    assert response.status_code == 422, response.text
    assert response.json()["error"]["code"] == "SEQUENCE_INVALID"


def test_sequence_valid_optional_fields_remain_accepted(client):
    h = auth(client)
    response = client.post("/api/v1/engineering/sequences/preview", json=seq_fixtures.payload(), headers=h)
    assert response.status_code == 200, response.text


@pytest.mark.parametrize(
    "collection",
    ["installations", "assets", "documents", "permissions", "traceability"],
)
def test_project_rejects_non_object_collection_items_without_500(client, collection):
    h = auth(client)
    document = project_document()
    document["record_id"] = "prj-invalid"
    document["project"]["project_id"] = "prj-invalid"
    document[collection] = [1]
    response = client.post(
        "/api/v1/engineering/projects",
        json={"document": document, "references": {}},
        headers=h,
    )
    assert response.status_code == 422, response.text
    assert response.json()["error"]["code"] == "PROJECT_SCHEMA_INVALID"


def test_project_rejects_malformed_scope_and_permissions(client):
    h = auth(client)
    document = project_document()
    document["record_id"] = "prj-2"
    document["project"]["project_id"] = "prj-2"
    document["scope"]["asset_ids"] = [{"x": 1}]
    response = client.post(
        "/api/v1/engineering/projects",
        json={"document": document, "references": {}},
        headers=h,
    )
    assert response.status_code == 422, response.text
    permissions = project_document()
    permissions["record_id"] = "prj-3"
    permissions["project"]["project_id"] = "prj-3"
    permissions["permissions"] = [{"subject": "user", "capabilities": "project.read"}]
    response = client.post(
        "/api/v1/engineering/projects",
        json={"document": permissions, "references": {}},
        headers=h,
    )
    assert response.status_code == 422, response.text


def test_l2_l3_declared_capacity_difference_is_observable(client):
    """Diferencia documentada: L3 admite max_transitions_per_scan>64; L2 rechaza."""
    h = auth(client)
    admin = headers(login(client, "admin"))
    payload = seq_fixtures.payload()
    payload["sequence"]["sequence_id"] = "seq-capacity"
    payload["semantics"]["max_transitions_per_scan"] = 65
    created = client.post("/api/v1/engineering/sequences", json=payload, headers=h)
    assert created.status_code == 201, created.text
    assert client.post("/api/v1/engineering/sequences/seq-capacity/compile", headers=h).status_code == 200
    assert client.post("/api/v1/engineering/sequences/seq-capacity/status", json={"status": "en_revision"}, headers=h).status_code == 200
    assert client.post("/api/v1/engineering/sequences/seq-capacity/status", json={"status": "aprobado"}, headers=admin).status_code == 200
    l2 = client.post("/api/v1/engineering/sequences/seq-capacity/runtime/l2/start", headers=h)
    assert l2.status_code == 422, l2.text
    assert l2.json()["error"]["code"] == "SEQUENCE_L2_LOAD_FAILED"
    l3 = client.post("/api/v1/engineering/sequences/seq-capacity/runtime/start", headers=h)
    assert l3.status_code == 200, l3.text


def test_decimal_six_places_and_nonzero_subresolution_preservation():
    """Seis lugares de presentación; un valor no nulo <5e-7 no se colapsa a cero."""
    from decimal import Decimal

    from decimal_guard import ensure_representable, format_decimal
    from engineering_contract import EngineeringError

    assert format_decimal(Decimal("0.123456789"), code="TEST") == "0.123457"
    assert format_decimal(Decimal("0.0000004"), code="TEST") == "0.0000004"
    assert format_decimal(Decimal("-0.0000004"), code="TEST") == "-0.0000004"
    ensure_representable(Decimal("0.0000004"), code="TEST")
    ensure_representable(Decimal("10000000000000000000"), code="TEST")
    with pytest.raises(EngineeringError):
        ensure_representable(Decimal("1e30"), code="TEST")
    with pytest.raises(EngineeringError):
        format_decimal(Decimal("1e30"), code="TEST")
