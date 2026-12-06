from __future__ import annotations

from fastapi.testclient import TestClient

from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService


def login(client: TestClient, username: str) -> str:
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": f"{username}-local"},
    )
    assert response.status_code == 200, response.text
    return response.json()["token"]


def headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def make_app():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    service = RuntimeService(autostep=False)
    return service, create_app(service)


def test_protection_priority_confirmation_and_no_automatic_resumption():
    service, app = make_app()
    with TestClient(app) as client:
        admin = login(client, "admin")
        operator = login(client, "operator")
        assert (
            client.post(
                "/api/v1/commands",
                headers=headers(operator),
                json={"type": "enable", "reference_rpm": 0},
            ).json()["verified"]
        )
        assert (
            client.post(
                "/api/v1/commands",
                headers=headers(operator),
                json={"type": "start", "reference_rpm": 300},
            ).json()["executed"]
        )
        service.advance(300)

        injected = client.post(
            "/api/v1/lab/fault",
            headers=headers(admin),
            json={"fault": "overcurrent", "active": True},
        )
        assert injected.status_code == 200
        service.advance(30)
        state = client.get("/api/v1/state", headers=headers(operator)).json()
        assert state["state"] == "FAULT"
        assert state["latched"] is True
        assert state["fault_code"] != "none"
        assert state["bench_fault"] == "overcurrent"

        rejected = client.post(
            "/api/v1/commands",
            headers=headers(operator),
            json={"type": "start", "reference_rpm": 300},
        ).json()
        assert rejected["executed"] is False
        assert rejected["verified"] is False

        assert (
            client.post(
                "/api/v1/lab/clear-faults", headers=headers(admin)
            ).status_code
            == 200
        )
        service.advance(700)
        reset = client.post(
            "/api/v1/commands",
            headers=headers(operator),
            json={"type": "reset", "reference_rpm": 0},
        ).json()
        assert reset["executed"] is True
        service.advance(1000)
        recovered = client.get("/api/v1/state", headers=headers(operator)).json()
        assert recovered["state"] in {"DISABLED", "READY", "RECOVERY"}
        assert recovered["state"] != "RUNNING"
        assert recovered["state"] != "ENABLED"


def test_encoder_loss_is_detected_and_stops_without_fabricated_speed():
    service, app = make_app()
    with TestClient(app) as client:
        admin = login(client, "admin")
        operator = login(client, "operator")
        client.post(
            "/api/v1/commands",
            headers=headers(operator),
            json={"type": "enable", "reference_rpm": 0},
        )
        client.post(
            "/api/v1/commands",
            headers=headers(operator),
            json={"type": "start", "reference_rpm": 300},
        )
        service.advance(300)
        client.post(
            "/api/v1/lab/fault",
            headers=headers(admin),
            json={"fault": "encoder_loss", "active": True},
        )
        service.advance(100)
        state = client.get("/api/v1/state", headers=headers(operator)).json()
        assert state["state"] in {"FAULT", "STOPPING"}
        assert state["measurements"]["speed"]["status"] in {"invalid", "stale", "unknown"}
        assert state["speed_known"] is False


def test_virtual_bench_is_deterministic():
    def run():
        service, app = make_app()
        with TestClient(app) as client:
            operator = login(client, "operator")
            admin = login(client, "admin")
            technician = login(client, "technician")
            client.post(
                "/api/v1/commands",
                headers=headers(operator),
                json={"type": "enable", "reference_rpm": 0},
            )
            client.post(
                "/api/v1/commands",
                headers=headers(operator),
                json={"type": "start", "reference_rpm": 300},
            )
            service.advance(500)
            client.post(
                "/api/v1/lab/fault",
                headers=headers(admin),
                json={"fault": "overvoltage", "active": True},
            )
            service.advance(50)
            snapshot = client.get("/api/v1/state", headers=headers(operator)).json()
            events = client.get("/api/v1/events", headers=headers(technician)).json()
            return snapshot, [event["entry_hash"] for event in events]

    first_snapshot, first_events = run()
    second_snapshot, second_events = run()
    assert first_snapshot == second_snapshot
    assert first_events == second_events
