"""Secure OPC UA verification using the mature asyncua stack.

Covers Basic256Sha256 SignAndEncrypt, application certificates, server trust
store, secure read/write and rejection of untrusted or unencrypted clients.
"""

from __future__ import annotations

import asyncio
import shutil
import socket

import pytest
from asyncua import Client, ua
from asyncua.crypto.security_policies import SecurityPolicyBasic256Sha256

from api.opcua_secure import (
    CLIENT_APP_URI,
    SecureOpcUaServer,
    generate_application_certificate,
)


def _free_port() -> int:
    with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
        sock.bind(("127.0.0.1", 0))
        return int(sock.getsockname()[1])


async def _secure_session(tmp_path) -> None:
    trusted = tmp_path / "trusted"
    trusted.mkdir()
    client_dir = tmp_path / "client"
    intruder_dir = tmp_path / "intruder"
    server_dir = tmp_path / "server"

    client_cert, client_key = await generate_application_certificate(
        client_dir / "client.pem",
        client_dir / "client.der",
        CLIENT_APP_URI,
        client=True,
    )
    shutil.copyfile(client_cert, trusted / client_cert.name)
    intruder_cert, intruder_key = await generate_application_certificate(
        intruder_dir / "intruder.pem",
        intruder_dir / "intruder.der",
        "urn:controlcore:opcua:unauthorized",
        client=True,
    )

    port = _free_port()
    endpoint = f"opc.tcp://127.0.0.1:{port}/controlcore/"
    server = SecureOpcUaServer(
        endpoint, {"Speed": 12.5, "Setpoint": 0.0}, server_dir, trusted
    )
    await server.start()
    try:
        assert server.certificate_file.exists()
        assert server.key_file.exists()
        assert server.certificate_file.read_bytes()[:1] == b"\x30"

        client = Client(endpoint)
        client.application_uri = CLIENT_APP_URI
        await client.set_security(
            SecurityPolicyBasic256Sha256,
            client_cert,
            client_key,
            server_certificate=server.certificate_file,
        )
        await asyncio.wait_for(client.connect(), timeout=15)
        assert (
            client.uaclient.security_policy.URI
            == SecurityPolicyBasic256Sha256.URI
        )
        assert (
            client.uaclient.security_policy.Mode
            == ua.MessageSecurityMode.SignAndEncrypt
        )
        speed = client.get_node(server.node_id("Speed"))
        setpoint = client.get_node(server.node_id("Setpoint"))
        assert await speed.read_value() == pytest.approx(12.5)
        await setpoint.write_value(20.0)
        assert await setpoint.read_value() == pytest.approx(20.0)
        assert await server.read_tag("Setpoint") == pytest.approx(20.0)
        await client.disconnect()

        intruder = Client(endpoint)
        intruder.application_uri = "urn:controlcore:opcua:unauthorized"
        await intruder.set_security(
            SecurityPolicyBasic256Sha256,
            intruder_cert,
            intruder_key,
            server_certificate=server.certificate_file,
        )
        with pytest.raises(Exception) as rejected:
            await asyncio.wait_for(intruder.connect(), timeout=15)
        assert (
            "Untrusted" in repr(rejected.value)
            or "BadCertificate" in repr(rejected.value)
            or "BadSecurityChecksFailed" in repr(rejected.value)
        ), repr(rejected.value)

        plain = Client(endpoint)
        with pytest.raises(Exception):
            await asyncio.wait_for(plain.connect(), timeout=15)
    finally:
        await server.stop()


def test_secure_connection_and_rejection(tmp_path):
    asyncio.run(_secure_session(tmp_path))
