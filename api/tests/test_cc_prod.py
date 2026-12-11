"""Focused CC-PROD production-readiness tests (security, readiness, metrics)."""

from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from main import create_app
from security import access_log, session_store, user_directory
from service import RuntimeService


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


def test_security_headers_hsts_and_api_cache_policy(client):
    response = client.get("/api/v1/health")
    csp = response.headers["Content-Security-Policy"]
    assert "connect-src 'self'" in csp
    assert "connect-src 'self' ws:" not in csp
    assert response.headers["Cross-Origin-Opener-Policy"] == "same-origin"
    assert response.headers["Cross-Origin-Resource-Policy"] == "same-origin"
    assert response.headers["X-Permitted-Cross-Domain-Policies"] == "none"
    assert response.headers["Cache-Control"] == "no-store"
    assert "Strict-Transport-Security" not in response.headers

    forwarded = client.get(
        "/api/v1/health", headers={"X-Forwarded-Proto": "https"}
    )
    assert forwarded.headers["Strict-Transport-Security"] == "max-age=31536000"


def test_static_ui_is_served_without_truncation(client):
    from pathlib import Path

    dist = Path(__file__).resolve().parents[2] / "ui" / "dist" / "index.html"
    if not dist.is_file():
        pytest.skip("compiled UI is not present")
    response = client.get("/")
    assert response.status_code == 200
    declared = int(response.headers["content-length"])
    assert declared > 0
    assert len(response.content) == declared
    assert "<!doctype html>" in response.text.lower()


def test_cross_origin_requests_are_not_authorized(client):
    response = client.options(
        "/api/v1/state",
        headers={
            "Origin": "https://attacker.example",
            "Access-Control-Request-Method": "GET",
        },
    )
    assert "access-control-allow-origin" not in response.headers
    assert "access-control-allow-credentials" not in response.headers


def test_readiness_reports_database_state_without_details(client):
    response = client.get("/api/v1/ready")
    assert response.status_code == 503
    body = response.json()
    assert body == {"ready": False, "api": "online", "postgres": "unavailable"}
    assert "error" not in body


def test_metrics_require_credentials_and_render_low_cardinality(client):
    assert client.get("/api/v1/metrics").status_code == 401
    operator = _login(client, "operator")
    assert client.get(
        "/api/v1/metrics", headers=_headers(operator)
    ).status_code == 401

    admin = _login(client, "admin")
    client.get("/api/v1/health")
    response = client.get("/api/v1/metrics", headers=_headers(admin))
    assert response.status_code == 200
    assert response.headers["content-type"].startswith("text/plain")
    text = response.text
    assert "controlcore_up 1" in text
    assert "controlcore_postgres_up 0" in text
    assert "controlcore_active_requests " in text
    assert "controlcore_process_max_rss_bytes" in text
    assert 'route="/api/v1/health",status="200"' in text

    # A path parameter never becomes a label value.
    client.get("/api/v1/spatial/secret-id", headers=_headers(operator))
    text = client.get("/api/v1/metrics", headers=_headers(admin)).text
    assert "secret-id" not in text
    assert 'route="/api/v1/spatial/{spatial_id}"' in text


def test_metrics_accept_dedicated_scraper_token(client, monkeypatch):
    monkeypatch.setenv("CONTROLCORE_METRICS_TOKEN", "scraper-token")
    response = client.get(
        "/api/v1/metrics", headers=_headers("scraper-token")
    )
    assert response.status_code == 200
    assert client.get(
        "/api/v1/metrics", headers=_headers("wrong-token")
    ).status_code == 401


def test_login_failures_do_not_reveal_account_or_lockout_state(client):
    for _ in range(5):
        response = client.post(
            "/api/v1/auth/login",
            json={"username": "operator", "password": "wrong-password"},
        )
        assert response.status_code == 401
    locked = client.post(
        "/api/v1/auth/login",
        json={"username": "operator", "password": "wrong-password"},
    )
    unknown = client.post(
        "/api/v1/auth/login",
        json={"username": "missing-user", "password": "wrong-password"},
    )
    assert locked.status_code == unknown.status_code == 401
    locked_error = locked.json()["error"]
    unknown_error = unknown.json()["error"]
    assert locked_error["message"] == "invalid credentials"
    assert locked_error["code"] == unknown_error["code"]
    assert locked_error["message"] == unknown_error["message"]
    assert locked_error["details"] == unknown_error["details"] == {}
    assert "locked" not in locked.text.lower()
