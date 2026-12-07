"""B21 system check: controller autonomy and PostgreSQL outage/recovery.

Requires the B20 lab API and the isolated B21 PostgreSQL instance. The check
stops PostgreSQL, proves that control and command handling continue, proves
that B17 blocks configuration changes while degraded, restarts PostgreSQL and
proves recovery.
"""

from __future__ import annotations

import os
import subprocess
import sys
import time

import httpx

BASE = os.environ.get("CONTROLCORE_LAB_URL", "http://127.0.0.1:8000")
PG_DATA = "/tmp/controlcore-b20-lab/data"
PG_SOCKET = "/tmp/controlcore-b20-lab/socket"
PG_PORT = "55432"
PG_LOG = "/tmp/controlcore-b20-lab/postgres.log"


def login(client: httpx.Client, username: str) -> str:
    password = os.environ.get(
        f"CONTROLCORE_{username.upper()}_PASSWORD", f"{username}-local"
    )
    response = client.post(
        "/api/v1/auth/login",
        json={"username": username, "password": password},
    )
    response.raise_for_status()
    return response.json()["token"]


def headers(token: str) -> dict[str, str]:
    return {"Authorization": f"Bearer {token}"}


def wait_postgres(client: httpx.Client, online: bool, timeout: float = 15.0) -> dict:
    deadline = time.time() + timeout
    last = {}
    while time.time() < deadline:
        last = client.get("/api/v1/health").json()
        current = last.get("postgres") == "online"
        if current == online:
            return last
        time.sleep(0.4)
    raise RuntimeError(f"PostgreSQL did not become {'online' if online else 'offline'}: {last}")


def run_pg(command: list[str]) -> None:
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode != 0:
        raise RuntimeError(f"{command} failed: {result.stderr}")


def main() -> int:
    with httpx.Client(base_url=BASE, timeout=10.0) as client:
        admin = login(client, "admin")
        operator = login(client, "operator")
        technician = login(client, "technician")
        health = wait_postgres(client, True)
        assert health["status"] == "ok", health
        current = client.get("/api/v1/config", headers=headers(technician)).json()
        value = next(
            float(parameter["value"])
            for parameter in current["parameters"]
            if parameter["key"] == "speed_kp"
        )
        outage_value = 0.018 if abs(value - 0.018) > 1e-12 else 0.019
        print("[PASS] PostgreSQL online")

        run_pg(["pg_ctl", "-D", PG_DATA, "-m", "fast", "stop"])
        degraded = wait_postgres(client, False)
        assert degraded["status"] == "degraded", degraded
        assert degraded["postgres"] == "unavailable"
        print("[PASS] PostgreSQL outage detected; API degraded")

        command = client.post(
            "/api/v1/commands",
            headers=headers(operator),
            json={"type": "disable", "reference_rpm": 0},
        )
        assert command.status_code == 200, command.text
        result = command.json()
        assert "requested" in result and "verified" in result
        print("[PASS] controller commands continue without PostgreSQL")

        blocked = client.put(
            "/api/v1/config",
            headers=headers(technician),
            json={
                "updates": {"speed_kp": outage_value},
                "reason": "B21 outage check",
                "authorization_id": "AUTH-B21-OUTAGE",
            },
        )
        assert blocked.status_code == 409, blocked.text
        assert "repository" in blocked.json()["error"]["message"].lower()
        print("[PASS] B17 blocks configuration changes while degraded")

        run_pg(
            [
                "pg_ctl",
                "-D",
                PG_DATA,
                "-o",
                f"-p {PG_PORT} -k {PG_SOCKET}",
                "-l",
                PG_LOG,
                "-w",
                "start",
            ]
        )
        recovered = wait_postgres(client, True)
        assert recovered["status"] == "ok", recovered
        print("[PASS] PostgreSQL recovery observed")

        current = client.get("/api/v1/config", headers=headers(technician)).json()
        value = next(
            float(parameter["value"])
            for parameter in current["parameters"]
            if parameter["key"] == "speed_kp"
        )
        next_value = 0.017 if abs(value - 0.017) > 1e-12 else 0.016
        accepted = client.put(
            "/api/v1/config",
            headers=headers(technician),
            json={
                "updates": {"speed_kp": next_value},
                "reason": "B21 recovery check",
                "authorization_id": "AUTH-B21-RECOVERY",
            },
        )
        assert accepted.status_code == 200, accepted.text
        assert accepted.json()["accepted"] is True
        print("[PASS] B17 configuration change accepted after recovery")

        client.post(
            "/api/v1/lab/communication",
            headers=headers(admin),
            json={"available": True},
        )
    return 0


if __name__ == "__main__":
    try:
        code = main()
    except Exception as error:  # pragma: no cover - integration environment
        print(f"[FAIL] {error}", file=sys.stderr)
        code = 1
    finally:
        subprocess.run(
            [
                "pg_ctl",
                "-D",
                PG_DATA,
                "-o",
                f"-p {PG_PORT} -k {PG_SOCKET}",
                "-l",
                PG_LOG,
                "-w",
                "start",
            ],
            capture_output=True,
        )
    sys.exit(code)
