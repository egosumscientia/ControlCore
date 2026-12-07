"""Secure OPC UA endpoint backed by asyncua.

The ControlCore C++ OPC UA profile remains a functional, non-encrypted
subset. Cryptographic security is delegated to asyncua (Mature OPC UA stack,
built on cryptography): Basic256Sha256 SignAndEncrypt, X.509 application
certificates, server-side trust store and certificate validation. No
cryptographic primitive or OPC UA security protocol is implemented here.
"""

from __future__ import annotations

import os
import socket
from pathlib import Path
from typing import Mapping

from asyncua import Server, ua
from asyncua.crypto.cert_gen import setup_self_signed_certificate
from asyncua.crypto.truststore import TrustStore
from asyncua.crypto.validator import (
    CertificateValidator,
    CertificateValidatorOptions,
)
from cryptography.hazmat.primitives.serialization import Encoding
from cryptography import x509

SERVER_APP_URI = "urn:controlcore:opcua:server"
CLIENT_APP_URI = "urn:controlcore:opcua:client"


async def generate_application_certificate(
    key_file: Path,
    cert_file: Path,
    app_uri: str,
    host_name: str | None = None,
    *,
    client: bool,
) -> tuple[Path, Path]:
    """Generate a self-signed application certificate with the correct EKU.

    The key is PEM and the certificate DER, as expected by OPC UA peers.
    The caller decides which certificates enter the trusted directory.
    """
    key_file = Path(key_file)
    cert_file = Path(cert_file)
    key_file.parent.mkdir(parents=True, exist_ok=True)
    cert_file.parent.mkdir(parents=True, exist_ok=True)
    extended = [
        x509.oid.ExtendedKeyUsageOID.CLIENT_AUTH
        if client
        else x509.oid.ExtendedKeyUsageOID.SERVER_AUTH
    ]
    await setup_self_signed_certificate(
        key_file,
        cert_file,
        app_uri,
        host_name or socket.gethostname(),
        extended,
        {"organizationName": "makeAutomatic", "commonName": "ControlCore"},
    )
    return cert_file, key_file


class SecureOpcUaServer:
    """Basic256Sha256 SignAndEncrypt endpoint with a certificate trust store."""

    def __init__(
        self,
        endpoint: str,
        tags: Mapping[str, float],
        certificate_dir: Path | str,
        trusted_directory: Path | str,
        *,
        app_uri: str = SERVER_APP_URI,
        host_name: str = "127.0.0.1",
    ) -> None:
        self.endpoint = endpoint
        self.tags = {name: float(value) for name, value in tags.items()}
        self.certificate_dir = Path(certificate_dir)
        self.trusted_directory = Path(trusted_directory)
        self.app_uri = app_uri
        self.host_name = host_name
        self.server: Server | None = None
        self.namespace_index: int | None = None
        self.certificate_file = self.certificate_dir / "server.der"
        self.key_file = self.certificate_dir / "server.pem"
        self._nodes: dict[str, ua.Node] = {}

    async def start(self) -> None:
        self.trusted_directory.mkdir(parents=True, exist_ok=True)
        if not self.key_file.exists() or not self.certificate_file.exists():
            await generate_application_certificate(
                self.key_file,
                self.certificate_file,
                self.app_uri,
                self.host_name,
                client=False,
            )
        try:
            os.chmod(self.key_file, 0o600)
        except OSError:
            pass
        server = Server()
        await server.init()
        server.set_endpoint(self.endpoint)
        server.set_server_name("ControlCore secure OPC UA")
        server.set_security_policy(
            [ua.SecurityPolicyType.Basic256Sha256_SignAndEncrypt]
        )
        server.set_identity_tokens([ua.AnonymousIdentityToken])
        await server.load_certificate(str(self.certificate_file))
        await server.load_private_key(str(self.key_file))

        trust_store = TrustStore([self.trusted_directory], [])
        await trust_store.load()
        # TRUSTED_VALIDATION is required: BASIC_VALIDATION only checks time
        # and URI and would accept a self-signed intruder certificate.
        server.set_certificate_validator(
            CertificateValidator(
                options=CertificateValidatorOptions.TRUSTED_VALIDATION
                | CertificateValidatorOptions.PEER_CLIENT,
                trust_store=trust_store,
            )
        )

        self.namespace_index = await server.register_namespace(
            "urn:controlcore:tags"
        )
        for name, value in self.tags.items():
            node = await server.nodes.objects.add_variable(
                ua.NodeId(name, self.namespace_index), name, value
            )
            await node.set_writable()
            self._nodes[name] = node
        await server.start()
        self.server = server

    async def stop(self) -> None:
        if self.server is not None:
            await self.server.stop()
            self.server = None

    def node_id(self, name: str) -> ua.NodeId:
        if self.namespace_index is None:
            raise RuntimeError("secure OPC UA server is not started")
        return ua.NodeId(name, self.namespace_index)

    async def read_tag(self, name: str) -> float:
        node = self._nodes[name]
        return float(await node.read_value())

    async def write_tag(self, name: str, value: float) -> None:
        await self._nodes[name].write_value(float(value))


__all__ = [
    "SERVER_APP_URI",
    "CLIENT_APP_URI",
    "SecureOpcUaServer",
    "generate_application_certificate",
]
