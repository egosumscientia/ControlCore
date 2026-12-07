"""Focused regression tests for the Fundamento VI corrections (2026-12-07)."""

from __future__ import annotations

import asyncio
import socket
import stat
import threading
from pathlib import Path

import pytest
from fastapi.testclient import TestClient

from history_store import PostgresHistoryStore
from main import create_app
from opcua_secure import (
    CLIENT_APP_URI,
    SecureOpcUaServer,
    generate_application_certificate,
)
from security import (
    MAX_TRACKED_AUTH_KEYS,
    PersistenceError,
    SessionStore,
    UserDirectory,
    access_log,
    session_store,
    user_directory,
)
from service import RuntimeService

ROOT = Path(__file__).resolve().parents[2]


def _login(client: TestClient, username: str = "operator") -> str:
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": f"{username}-local"},
    )
    assert response.status_code == 200, response.text
    return response.json()["token"]


def _headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


@pytest.fixture()
def app():
    user_directory.reset()
    session_store.clear()
    access_log.clear()
    return create_app(RuntimeService(autostep=False))


@pytest.fixture()
def client(app):
    with TestClient(app) as test_client:
        yield test_client


def test_no_default_credentials_without_explicit_secrets(monkeypatch):
    for variable in (
        "CONTROLCORE_ADMIN_PASSWORD",
        "CONTROLCORE_TECHNICIAN_PASSWORD",
        "CONTROLCORE_OPERATOR_PASSWORD",
    ):
        monkeypatch.delenv(variable, raising=False)
    directory = UserDirectory()
    assert directory.list() == []
    with pytest.raises(PermissionError):
        directory.authenticate("admin", "admin-local")


def test_explicit_admin_password_is_the_only_seeded_account(monkeypatch):
    for variable in (
        "CONTROLCORE_TECHNICIAN_PASSWORD",
        "CONTROLCORE_OPERATOR_PASSWORD",
    ):
        monkeypatch.delenv(variable, raising=False)
    monkeypatch.setenv("CONTROLCORE_ADMIN_PASSWORD", "strong-local-pass")
    directory = UserDirectory()
    assert [item["username"] for item in directory.list()] == ["admin"]
    assert directory.authenticate("admin", "strong-local-pass").role == "admin"


def test_create_app_fails_without_configured_users(monkeypatch):
    for variable in (
        "CONTROLCORE_ADMIN_PASSWORD",
        "CONTROLCORE_TECHNICIAN_PASSWORD",
        "CONTROLCORE_OPERATOR_PASSWORD",
    ):
        monkeypatch.delenv(variable, raising=False)
    user_directory.reset()
    try:
        with pytest.raises(RuntimeError, match="CONTROLCORE_ADMIN_PASSWORD"):
            create_app(RuntimeService(autostep=False))
    finally:
        monkeypatch.setenv("CONTROLCORE_ADMIN_PASSWORD", "admin-local")
        monkeypatch.setenv("CONTROLCORE_TECHNICIAN_PASSWORD", "technician-local")
        monkeypatch.setenv("CONTROLCORE_OPERATOR_PASSWORD", "operator-local")
        user_directory.reset()


def test_lockout_is_per_client_and_tracking_is_bounded():
    directory = UserDirectory()
    for _ in range(5):
        with pytest.raises(PermissionError):
            directory.authenticate("operator", "wrong", client="ip-a")
    with pytest.raises(PermissionError):
        directory.authenticate("operator", "operator-local", client="ip-a")
    assert directory.authenticate("operator", "operator-local", client="ip-b").username == "operator"

    bounded = UserDirectory()
    for index in range(MAX_TRACKED_AUTH_KEYS + 200):
        with pytest.raises(PermissionError):
            bounded.authenticate(f"unknown-{index}", "wrong", client="ip")
    assert len(bounded._failures) <= MAX_TRACKED_AUTH_KEYS + 1
    assert len(bounded._locked_until) <= MAX_TRACKED_AUTH_KEYS + 1


def test_streamed_body_limit_is_enforced(monkeypatch):
    monkeypatch.setenv("CONTROLCORE_MAX_BODY_BYTES", "1024")
    app = create_app(RuntimeService(autostep=False))
    with TestClient(app) as client:
        def chunks():
            yield b"x" * 700
            yield b"x" * 700
        response = client.post("/api/v1/auth/login", content=chunks())
    assert response.status_code == 413
    assert response.json()["error"]["code"] == "BODY_TOO_LARGE"


def test_login_rate_limit_is_enforced():
    from main import _login_attempt_allowed

    window: dict[tuple[int, str], int] = {}
    lock = threading.Lock()
    assert all(
        _login_attempt_allowed(window, lock, "ip", 100, 10) for _ in range(10)
    )
    assert not _login_attempt_allowed(window, lock, "ip", 100, 10)
    assert _login_attempt_allowed(window, lock, "ip", 101, 10)
    assert _login_attempt_allowed(window, lock, "ip", 104, 10)
    assert len(window) == 1


def test_health_hides_internal_details_and_details_require_role(client):
    public = client.get("/api/v1/health").json()
    assert "postgres_error" not in public
    assert "schema_version" not in public
    assert client.get("/api/v1/health/details").status_code == 401
    operator = _login(client, "operator")
    assert client.get("/api/v1/health/details", headers=_headers(operator)).status_code == 403
    technician = _login(client, "technician")
    assert client.get("/api/v1/health/details", headers=_headers(technician)).status_code == 200


def test_history_limits_and_invalid_instants_are_rejected(client):
    operator = _login(client, "operator")
    headers = _headers(operator)
    assert client.get("/api/v1/history/samples?limit=100000000", headers=headers).status_code == 422
    assert client.get("/api/v1/history/samples?limit=0", headers=headers).status_code == 422
    invalid = client.get("/api/v1/history/samples?start=no-es-fecha", headers=headers)
    assert invalid.status_code == 422
    assert invalid.json()["error"]["code"] == "HISTORY_INSTANT_INVALID"
    negative = client.get("/api/v1/history/samples?start_ns=-1", headers=headers)
    assert negative.status_code == 422
    assert negative.json()["error"]["code"] == "HISTORY_RANGE_INVALID"


def test_corrupt_spool_is_preserved_and_reported(tmp_path, monkeypatch):
    spool = tmp_path / "gaps.jsonl"
    spool.write_text("not-json\n", encoding="utf-8")
    monkeypatch.setenv("CONTROLCORE_HISTORY_GAP_SPOOL", str(spool))
    service = RuntimeService(autostep=False)
    acquisition = service.history
    assert acquisition.spool_pending == 0
    assert acquisition.spool_quarantined == 1
    assert "preserved" in acquisition.last_error
    quarantined = list(tmp_path.glob("gaps.jsonl.corrupt-*"))
    assert len(quarantined) == 1
    assert quarantined[0].read_text(encoding="utf-8") == "not-json\n"


def test_spool_refuses_symlink_and_uses_private_permissions(tmp_path, monkeypatch):
    target = tmp_path / "target.txt"
    target.write_text("do-not-touch", encoding="utf-8")
    spool = tmp_path / "gaps.jsonl"
    spool.symlink_to(target)
    monkeypatch.setenv("CONTROLCORE_HISTORY_GAP_SPOOL", str(spool))
    service = RuntimeService(autostep=False)
    acquisition = service.history
    assert acquisition.spool_quarantined == 1
    assert target.read_text(encoding="utf-8") == "do-not-touch"
    acquisition._write_spool()
    assert stat.S_IMODE(spool.stat().st_mode) == 0o600


def test_session_persistence_failure_is_not_hidden():
    class FailingStore:
        uri = "postgresql://unused"
        last_error = "write failed"

        def available(self):
            return True

        def save_session(self, token, username, role, expires_epoch):
            return False

    user = user_directory.authenticate("operator", "operator-local")
    store = SessionStore(FailingStore())
    with pytest.raises(PersistenceError, match="write failed"):
        store.create(user)


def test_opcua_certificate_survives_restart_and_key_is_private(tmp_path):
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as probe:
        probe.bind(("127.0.0.1", 0))
        port = int(probe.getsockname()[1])

    async def exercise():
        await generate_application_certificate(
            tmp_path / "client.pem",
            tmp_path / "trusted" / "client.der",
            CLIENT_APP_URI,
            "127.0.0.1",
            client=True,
        )
        server = SecureOpcUaServer(
            f"opc.tcp://127.0.0.1:{port}",
            {},
            tmp_path / "certs",
            tmp_path / "trusted",
        )
        await server.start()
        first = server.certificate_file.read_bytes()
        mode = stat.S_IMODE(server.key_file.stat().st_mode)
        await server.stop()
        await server.start()
        second = server.certificate_file.read_bytes()
        await server.stop()
        return first, second, mode

    first, second, mode = asyncio.run(exercise())
    assert first == second
    assert mode == 0o600


def test_websocket_token_is_not_accepted_in_query_string(client):
    operator = _login(client, "operator")
    with client.websocket_connect(
        "/ws/v1/telemetry", subprotocols=["controlcore", operator]
    ) as socket:
        payload = socket.receive_json()
        assert "state" in payload
    with pytest.raises(Exception):
        with client.websocket_connect(f"/ws/v1/telemetry?token={operator}") as socket:
            socket.receive_json()


def test_security_headers_are_present(client):
    response = client.get("/api/v1/health")
    assert response.headers["X-Content-Type-Options"] == "nosniff"
    assert response.headers["X-Frame-Options"] == "DENY"
    assert "frame-ancestors 'none'" in response.headers["Content-Security-Policy"]


def test_restore_column_allowlist_rejects_unknown_identifiers():
    PostgresHistoryStore._validate_restore_columns(
        "history_sample", ["sample_id", "value"], {"sample_id", "value", "id"}
    )
    with pytest.raises(ValueError, match="not allowed"):
        PostgresHistoryStore._validate_restore_columns(
            "history_sample", ["sample_id) ; DROP TABLE history_sample; --"], {"sample_id"}
        )


def test_firmware_production_profile_is_documented_but_not_default():
    defaults = (ROOT / "firmware/esp32s3/sdkconfig.defaults").read_text(encoding="utf-8")
    production = (ROOT / "firmware/esp32s3/sdkconfig.production.defaults").read_text(encoding="utf-8")
    assert "CONFIG_SECURE_BOOT=y" not in defaults
    assert "CONFIG_SECURE_FLASH_ENC_ENABLED=y" not in defaults
    assert "CONFIG_SECURE_BOOT=y" in production
    assert "CONFIG_SECURE_FLASH_ENC_ENABLED=y" in production
    assert "CONFIG_NVS_ENCRYPTION=y" in production
