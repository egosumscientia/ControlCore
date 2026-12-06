from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService


@pytest.fixture()
def app():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    return create_app(service)


@pytest.fixture()
def client(app):
    with TestClient(app) as test_client:
        yield test_client


def login(client: TestClient, username: str) -> str:
    password = f"{username}-local"
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": password},
    )
    assert response.status_code == 200, response.text
    return response.json()["token"]


def headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def test_health_is_degraded_without_postgres_and_state_requires_token(client):
    health = client.get("/api/v1/health")
    assert health.status_code == 200
    assert health.json()["status"] == "degraded"
    assert health.json()["postgres"] == "unavailable"
    assert health.json()["control"] == "online"
    assert client.get("/api/v1/state").status_code == 401


def test_login_roles_and_session_revocation(client):
    operator = login(client, "operator")
    assert client.get("/api/v1/state", headers=headers(operator)).status_code == 200
    assert (
        client.get("/api/v1/events", headers=headers(operator)).status_code
        == 403
    )
    technician = login(client, "technician")
    assert (
        client.get("/api/v1/events", headers=headers(technician)).status_code
        == 200
    )
    assert (
        client.get("/api/v1/users", headers=headers(technician)).status_code
        == 403
    )
    admin = login(client, "admin")
    assert client.get("/api/v1/users", headers=headers(admin)).status_code == 200
    assert client.post("/api/v1/auth/logout", headers=headers(operator)).status_code == 200
    assert client.get("/api/v1/state", headers=headers(operator)).status_code == 401


def test_login_lockout_after_repeated_failures(client):
    for _ in range(5):
        response = client.post(
            "/api/v1/auth/login",
            json={"username": "operator", "password": "wrong-password"},
        )
        assert response.status_code == 401
    blocked = client.post(
        "/api/v1/auth/login",
        json={"username": "operator", "password": "operator-local"},
    )
    assert blocked.status_code == 401
    assert blocked.json()["error"]["code"] == "INVALID_CREDENTIALS"


def test_command_stages_and_state_transitions(client, app):
    token = login(client, "operator")
    service = app.state.service

    enable = client.post(
        "/api/v1/commands",
        headers=headers(token),
        json={"type": "enable", "reference_rpm": 0},
    )
    assert enable.status_code == 200
    assert enable.json() == {
        "type": "enable",
        "requested": True,
        "validated": True,
        "accepted": True,
        "executed": True,
        "verified": True,
        "reason": "",
        "sequence": 1,
    }
    start = client.post(
        "/api/v1/commands",
        headers=headers(token),
        json={"type": "start", "reference_rpm": 300},
    ).json()
    assert start["executed"] and start["verified"]
    service.advance(600)
    state = client.get("/api/v1/state", headers=headers(token)).json()
    assert state["state"] == "RUNNING"
    assert state["measurements"]["speed"]["status"] == "valid"
    assert state["measurements"]["speed"]["value"] > 100

    stop = client.post(
        "/api/v1/commands",
        headers=headers(token),
        json={"type": "stop", "reference_rpm": 0},
    ).json()
    assert stop["executed"]
    service.advance(900)
    state = client.get("/api/v1/state", headers=headers(token)).json()
    assert state["state"] == "READY"
    assert state["fault_code"] == "none"


def test_measurement_validity_labels_never_fabricate_values(client, app):
    token = login(client, "operator")
    service = app.state.service
    state = client.get("/api/v1/state", headers=headers(token)).json()
    assert state["measurements"]["speed"]["status"] in {
        "valid",
        "stale",
        "invalid",
        "unknown",
    }
    assert state["measurements"]["current"]["status"] == "valid"
    assert state["measurements"]["bus_voltage"]["status"] == "valid"
    client.post(
        "/api/v1/commands",
        headers=headers(token),
        json={"type": "enable", "reference_rpm": 0},
    )
    client.post(
        "/api/v1/commands",
        headers=headers(token),
        json={"type": "start", "reference_rpm": 300},
    )
    service.advance(200)
    state = client.get("/api/v1/state", headers=headers(token)).json()
    for key in ("speed", "reference", "current", "bus_voltage"):
        assert state["measurements"][key]["status"] in {
            "valid",
            "stale",
            "invalid",
            "unknown",
        }


def test_config_validation_roles_and_degraded_repository(client):
    operator = login(client, "operator")
    technician = login(client, "technician")
    assert (
        client.post(
            "/api/v1/config/validate",
            headers=headers(operator),
            json={"updates": {"speed_kp": 0.02}},
        ).status_code
        == 403
    )
    validation = client.post(
        "/api/v1/config/validate",
        headers=headers(technician),
        json={"updates": {"speed_kp": 0.02}},
    )
    assert validation.status_code == 200
    assert validation.json()["valid"] is True

    rejected = client.put(
        "/api/v1/config",
        headers=headers(technician),
        json={
            "updates": {"speed_kp": 0.02},
            "reason": "tuning",
            "authorization_id": "AUTH-1",
        },
    )
    assert rejected.status_code == 409
    assert "repository" in rejected.json()["error"]["message"]


def test_communication_loss_is_visible_and_blocks_nothing_local(client, app):
    admin = login(client, "admin")
    assert client.post(
        "/api/v1/lab/communication",
        headers=headers(admin),
        json={"available": True},
    ).status_code == 200
    state = client.get("/api/v1/state", headers=headers(admin)).json()
    assert state["communication_up"] is True
    assert state["communication_synchronized"] is True

    client.post(
        "/api/v1/lab/communication",
        headers=headers(admin),
        json={"available": False},
    )
    state = client.get("/api/v1/state", headers=headers(admin)).json()
    assert state["communication_up"] is False
    assert state["runtime"]["communication"] == "lost"
    alarms = client.get("/api/v1/alarms", headers=headers(admin)).json()
    assert any(alarm["code"] == "communication_loss" for alarm in alarms)

    operator = login(client, "operator")
    enable = client.post(
        "/api/v1/commands",
        headers=headers(operator),
        json={"type": "enable", "reference_rpm": 0},
    )
    assert enable.status_code == 200
    assert enable.json()["executed"] is True


def test_alarm_acknowledgement_and_event_trail(client):
    admin = login(client, "admin")
    client.post(
        "/api/v1/lab/communication",
        headers=headers(admin),
        json={"available": True},
    )
    client.post(
        "/api/v1/lab/communication",
        headers=headers(admin),
        json={"available": False},
    )
    alarms = client.get("/api/v1/alarms", headers=headers(admin)).json()
    alarm = next(item for item in alarms if item["code"] == "communication_loss")
    ack = client.post(
        f"/api/v1/alarms/{alarm['id']}/ack", headers=headers(admin)
    )
    assert ack.status_code == 200
    alarms = client.get("/api/v1/alarms", headers=headers(admin)).json()
    updated = next(item for item in alarms if item["id"] == alarm["id"])
    assert updated["state"] == "acknowledged"
    events = client.get("/api/v1/events", headers=headers(admin)).json()
    assert any(event["code"] == "communication_loss" for event in events)
    audit = client.get("/api/v1/audit", headers=headers(admin)).json()
    assert isinstance(audit, list)


def test_user_management_and_access_log(client):
    admin = login(client, "admin")
    created = client.post(
        "/api/v1/users",
        headers=headers(admin),
        json={
            "username": "line-1",
            "role": "operator",
            "password": "line-one-local",
        },
    )
    assert created.status_code == 200
    new_token = client.post(
        "/api/v1/auth/login",
        json={"username": "line-1", "password": "line-one-local"},
    ).json()["token"]
    assert client.get("/api/v1/state", headers=headers(new_token)).status_code == 200
    deactivated = client.delete(
        "/api/v1/users/line-1", headers=headers(admin)
    )
    assert deactivated.status_code == 200
    assert (
        client.post(
            "/api/v1/auth/login",
            json={"username": "line-1", "password": "line-one-local"},
        ).status_code
        == 401
    )
    access = client.get("/api/v1/access", headers=headers(admin)).json()
    assert any(entry["action"] == "login" for entry in access)


def test_body_size_limit(client):
    response = client.post(
        "/api/v1/auth/login",
        content=b"x" * 1_000_001,
        headers={"Content-Type": "application/json"},
    )
    assert response.status_code == 413
    assert response.json()["error"]["code"] == "BODY_TOO_LARGE"


def test_correlation_id_is_returned_in_errors(client):
    response = client.get(
        "/api/v1/state", headers={"X-Correlation-ID": "corr-b20"}
    )
    assert response.status_code == 401
    assert response.json()["error"]["correlation_id"] == "corr-b20"
    assert response.headers["X-Correlation-ID"] == "corr-b20"


def test_websocket_telemetry_requires_token_and_streams_state(client):
    operator = login(client, "operator")
    with client.websocket_connect(f"/ws/v1/telemetry?token={operator}") as socket:
        payload = socket.receive_json()
        assert "state" in payload
        assert "measurements" in payload
    with pytest.raises(Exception):
        with client.websocket_connect("/ws/v1/telemetry?token=invalid") as socket:
            socket.receive_json()


def test_family_catalog_and_pmsm_speed_chain(client):
    token = login(client, "admin")
    catalog = client.get("/api/v1/lab/families", headers=headers(token))
    assert catalog.status_code == 200
    assert len(catalog.json()) == 16
    selected = client.post(
        "/api/v1/lab/family/select",
        json={"family": "pmsm", "variant": "spm"},
        headers=headers(token),
    )
    assert selected.status_code == 200, selected.text
    assert selected.json()["family"] == "pmsm"
    enable = client.post(
        "/api/v1/lab/family/command",
        json={"type": "enable", "reference_rpm": 0.0},
        headers=headers(token),
    )
    assert enable.json()["accepted"] is True
    start = client.post(
        "/api/v1/lab/family/command",
        json={"type": "start", "reference_rpm": 500.0},
        headers=headers(token),
    )
    assert start.json()["accepted"] is True
    advanced = client.post(
        "/api/v1/lab/family/advance",
        json={"milliseconds": 1200},
        headers=headers(token),
    )
    assert advanced.status_code == 200
    state = client.get("/api/v1/lab/family", headers=headers(token)).json()
    assert state["state"] == "RUNNING"
    assert abs(state["speed_rpm"] - 500.0) < 25.0
    assert state["protection_latched"] is False


def test_family_phase_loss_protection_and_unknown_selection(client):
    token = login(client, "admin")
    assert (
        client.post(
            "/api/v1/lab/family/select",
            json={"family": "unknown", "variant": "none"},
            headers=headers(token),
        ).status_code
        == 400
    )
    selection = client.post(
        "/api/v1/lab/family/select",
        json={"family": "induction", "variant": "squirrel_cage"},
        headers=headers(token),
    )
    assert selection.status_code == 200
    client.post(
        "/api/v1/lab/family/command",
        json={"type": "enable", "reference_rpm": 0.0},
        headers=headers(token),
    )
    client.post(
        "/api/v1/lab/family/command",
        json={"type": "start", "reference_rpm": 500.0},
        headers=headers(token),
    )
    client.post(
        "/api/v1/lab/family/advance",
        json={"milliseconds": 1000},
        headers=headers(token),
    )
    injected = client.post(
        "/api/v1/lab/family/fault",
        json={"fault": "phase_loss", "active": True},
        headers=headers(token),
    )
    assert injected.status_code == 200
    final = client.post(
        "/api/v1/lab/family/advance",
        json={"milliseconds": 300},
        headers=headers(token),
    ).json()
    assert final["state"] == "FAULT"
    assert final["family_fault"] == "PhaseLoss"
    assert final["family_latched"] is True
