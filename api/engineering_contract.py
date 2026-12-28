"""Versioned engineering contracts for Phase IX (B41).

The module is deliberately free of control, persistence and transport logic.
It validates the canonical envelopes and the project model, seals content with
SHA-256 and provides a deterministic project bundle. Numeric values in the
engineering contracts are decimal strings with explicit units.
"""

from __future__ import annotations

import hashlib
import json
import re
import unicodedata
from datetime import datetime, timezone
from decimal import Decimal, InvalidOperation
from typing import Any
from zoneinfo import ZoneInfo, ZoneInfoNotFoundError

SCHEMA_PROJECT = "controlcore.project/1"
SCHEMA_SIZING = "controlcore.sizing/1"
SCHEMA_APPLICATION = "controlcore.application/1"
SCHEMA_TUNING = "controlcore.tuning/1"
SCHEMA_SEQUENCE = "controlcore.sequence/1"
SCHEMA_COMMISSIONING = "controlcore.commissioning/1"
BUNDLE_SCHEMA = "controlcore.project.bundle/1"
COMPILER_VERSION = "controlcore.sfc.compiler/1"

ID_PATTERN = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$")
HASH_PATTERN = re.compile(r"^(?:sha256:)?[0-9a-f]{64}$")
MAX_DOCUMENT_BYTES = 64 * 1024 * 1024

STATUSES = frozenset({"borrador", "en_revision", "aprobado", "obsoleto", "archivado"})
DATA_CLASSES = frozenset({"calculado", "simulado", "estimado", "medido", "declarado", "seleccionado"})
VALIDITY = frozenset({"nominal", "condicional", "fuera_de_dominio", "desconocido"})
CAPABILITIES = frozenset({
    "project.read", "project.write", "project.review", "project.approve", "project.archive",
    "sizing.run", "sizing.approve", "application.write", "application.approve",
    "tuning.run", "tuning.review", "tuning.apply", "sequence.write", "sequence.review",
    "sequence.approve", "sequence.execute", "commissioning.run", "commissioning.approve",
    "audit.read",
})
ASSET_KINDS = frozenset({"motor", "drive", "sensor", "actuator", "load", "controller", "other"})
ASSET_STATUSES = frozenset({"activo", "inactivo", "retirado"})
INSTALLATION_STATUSES = frozenset({"activa", "inactiva", "archivada"})

# Declared catalogue values only. Values not present in the approved B22 record
# are intentionally absent; callers cannot infer them.
B22_CATALOG: dict[str, Any] = {
    "schema_version": "controlcore.catalog.b22/1",
    "catalog_version": "0.3",
    "source": "B22 DEC-B22-001 v0.3, catálogo operativo",
    "components": {
        "b22-motor-dc-gr63x55": {
            "kind": "motor", "family": "dc", "variant": "pm",
            "rated_voltage_v": "24", "rated_current_a": "4.9",
            "rated_speed_rpm": "3350", "rated_torque_nm": "0.27",
            "derated_current_40c_a": "4.4", "torque_constant_nm_per_a": "0.064",
            "rotor_inertia_kg_m2": "0.000075",
            "source_ref": "B22 §7.3 y P-B35-01 GR63x55",
        },
        "b22-drive-vnh5019": {
            "kind": "drive", "family": "dc", "variant": "h_bridge",
            "operating_voltage_v": "24", "absolute_max_voltage_v": "41",
            "source_ref": "B22 §7.4 VNH5019A-E",
        },
        "b22-controller-esp32s3": {
            "kind": "controller", "family": "esp32", "variant": "s3",
            "source_ref": "B22 §3.1 ESP32-S3-WROOM-1-N16R8",
        },
    },
}


# Manufacturer-declared alternatives used only for comparison. They do not
# alter the approved B22 selection until the owner accepts a catalogue revision.
B22_ALTERNATIVES: dict[str, Any] = {
    "b22-motor-bldc-ec45-70w": {
        "kind": "motor", "family": "bldc", "variant": "ec_flat",
        "manufacturer": "maxon", "model": "EC 45 flat 70 W, Hall sensors, 397172",
        "rated_voltage_v": "24", "rated_current_a": "3.21",
        "rated_speed_rpm": "4860", "rated_torque_nm": "0.128",
        "torque_constant_nm_per_a": "0.0369",
        "rotor_inertia_kg_m2": "0.0000181",
        "source_ref": "https://www.maxongroup.com.tw/maxon/view/product/motor/ecmotor/ecflat/ecflat45/397172",
        "source_revision": "2026-12-06",
        "catalog_page_revision": "página © 2026; catálogo enlazado 2019",
        "lifecycle_status": "NRND (no recomendado para nuevos diseños)",
        "max_speed_rpm": "10000",
        "ambient_temperature_c": "-40...+100",
        "max_coil_temperature_c": "125",
        "catalog_status": "alternativa_verificada_no_aprobada",
        "approval_criteria": [
            "revisión formal B22", "ciclo de vida activo", "compatibilidad de accionamiento",
            "margen térmico y de velocidad en el dominio declarado", "aceptación del responsable",
        ],
    },
}


def canonical_json(value: Any) -> str:
    try:
        return json.dumps(value, ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False)
    except (TypeError, ValueError) as error:
        raise EngineeringError("ENGINEERING_TYPE_INVALID", "Contenido no serializable") from error


def sha256_hex(data: bytes | str) -> str:
    raw = data.encode("utf-8") if isinstance(data, str) else data
    return hashlib.sha256(raw).hexdigest()


def _nfc(value: Any) -> Any:
    if isinstance(value, str):
        return unicodedata.normalize("NFC", value)
    if isinstance(value, list):
        return [_nfc(item) for item in value]
    if isinstance(value, dict):
        return {unicodedata.normalize("NFC", str(key)): _nfc(item) for key, item in value.items()}
    return value


def semantic_content(document: dict[str, Any]) -> dict[str, Any]:
    omitted = {"content_hash", "created_at", "approved_at", "integrity", "revision", "previous_revision"}
    content = {key: value for key, value in _nfc(document).items() if key not in omitted}
    if isinstance(content.get("scope"), dict):
        scope = content["scope"]
        for key in ("installation_ids", "asset_ids", "axis_ids"):
            if isinstance(scope.get(key), list):
                scope[key] = sorted(scope[key])
    return content


def content_hash(document: dict[str, Any]) -> str:
    return "sha256:" + sha256_hex(canonical_json(semantic_content(document)))


def seal_document(document: dict[str, Any]) -> dict[str, Any]:
    sealed = json.loads(json.dumps(_nfc(document), ensure_ascii=False))
    sealed["content_hash"] = content_hash(sealed)
    sealed["integrity"] = {"algorithm": "SHA-256", "digest": sealed["content_hash"][7:]}
    return sealed


def verify_document(document: dict[str, Any]) -> bool:
    integrity = document.get("integrity")
    return (
        isinstance(integrity, dict)
        and integrity.get("algorithm") == "SHA-256"
        and integrity.get("digest") == document.get("content_hash", "")[7:]
        and document.get("content_hash") == content_hash(document)
    )


def now_iso() -> str:
    return datetime.now(timezone.utc).isoformat()


class EngineeringError(ValueError):
    def __init__(self, code: str, message: str, *, path: str = "", status_code: int = 422) -> None:
        super().__init__(message)
        self.code = code
        self.path = path
        self.status_code = status_code

    def as_dict(self) -> dict[str, str]:
        return {"code": self.code, "message": str(self), "path": self.path}


class EngineeringConflict(EngineeringError):
    def __init__(self, code: str, message: str, *, path: str = "") -> None:
        super().__init__(code, message, path=path, status_code=409)


def _fail(code: str, message: str, path: str = "") -> None:
    raise EngineeringError(code, message, path=path)


def require_identifier(value: Any, path: str) -> str:
    if not isinstance(value, str) or ID_PATTERN.fullmatch(value) is None:
        _fail("PROJECT_SCHEMA_INVALID", "Identificador inválido", path)
    return value


def require_text(value: Any, path: str, *, allow_empty: bool = False) -> str:
    if not isinstance(value, str) or (not allow_empty and not value.strip()):
        _fail("PROJECT_SCHEMA_INVALID", "Se requiere texto", path)
    if len(value.encode("utf-8")) > 64 * 1024:
        _fail("PROJECT_SCHEMA_INVALID", "Texto excede el límite", path)
    return value


def decimal_text(value: Any, path: str = "") -> str:
    if not isinstance(value, str):
        _fail("PROJECT_SCHEMA_INVALID", "Se requiere cadena decimal", path)
    try:
        number = Decimal(value)
    except InvalidOperation as error:
        raise EngineeringError("PROJECT_SCHEMA_INVALID", "Decimal inválido", path=path) from error
    if not number.is_finite():
        _fail("PROJECT_SCHEMA_INVALID", "Decimal no finito", path)
    return value


def require_hash(value: Any, path: str, *, prefixed: bool = False) -> str:
    if not isinstance(value, str) or HASH_PATTERN.fullmatch(value) is None:
        _fail("PROJECT_SCHEMA_INVALID", "Hash SHA-256 inválido", path)
    if prefixed and not value.startswith("sha256:"):
        _fail("PROJECT_SCHEMA_INVALID", "Hash sin prefijo", path)
    return value


def _envelope(document: dict[str, Any], schema: str) -> None:
    if not isinstance(document, dict):
        _fail("PROJECT_SCHEMA_INVALID", "Se requiere un objeto")
    if document.get("schema_version") != schema:
        _fail("PROJECT_SCHEMA_UNSUPPORTED", f"Contrato no admitido: {document.get('schema_version')}", "/schema_version")
    record_id = require_identifier(document.get("record_id"), "/record_id")
    revision = document.get("revision")
    if not isinstance(revision, int) or isinstance(revision, bool) or revision < 1:
        _fail("PROJECT_SCHEMA_INVALID", "Revisión inválida", "/revision")
    if document.get("status") not in STATUSES:
        _fail("PROJECT_SCHEMA_INVALID", "Estado inválido", "/status")
    require_text(document.get("created_by"), "/created_by")
    if not isinstance(document.get("created_at"), str) or "T" not in document["created_at"]:
        _fail("PROJECT_SCHEMA_INVALID", "created_at requiere RFC 3339", "/created_at")
    if document["status"] == "aprobado":
        require_text(document.get("approved_by"), "/approved_by")
        require_text(document.get("approved_at"), "/approved_at")
    previous = document.get("previous_revision")
    if previous is not None and (not isinstance(previous, int) or previous < 1 or previous >= revision):
        _fail("PROJECT_SCHEMA_INVALID", "previous_revision inválida", "/previous_revision")
    if not isinstance(document.get("provenance"), dict):
        _fail("PROJECT_SCHEMA_INVALID", "Provenance requerido", "/provenance")
    if not verify_document(document):
        _fail("PROJECT_INTEGRITY_MISMATCH", "El hash del documento no coincide", "/content_hash")
    if document["record_id"] != record_id:
        _fail("PROJECT_SCHEMA_INVALID", "record_id inestable", "/record_id")


def _duplicates(values: list[str]) -> list[str]:
    seen: set[str] = set()
    repeated: set[str] = set()
    for item in values:
        if item in seen:
            repeated.add(item)
        seen.add(item)
    return sorted(repeated)


def _cycles(parent: dict[str, str], label: str) -> None:
    for start in parent:
        path: set[str] = set()
        node = start
        while node in parent:
            if node in path:
                _fail("PROJECT_REFERENCE_CYCLE", f"Ciclo en {label}", f"/{node}")
            path.add(node)
            node = parent[node]


def validate_project(
    document: dict[str, Any],
    *,
    reference_index: dict[str, Any] | None = None,
    validate_integrity: bool = True,
) -> dict[str, Any]:
    if isinstance(document, dict) and document.get("schema_version") != SCHEMA_PROJECT:
        _fail("PROJECT_SCHEMA_UNSUPPORTED", "Contrato de proyecto no admitido", "/schema_version")
    if validate_integrity:
        _envelope(document, SCHEMA_PROJECT)
    project = document.get("project")
    if not isinstance(project, dict):
        _fail("PROJECT_SCHEMA_INVALID", "Bloque project requerido", "/project")
    project_id = require_identifier(project.get("project_id"), "/project/project_id")
    if project_id != document["record_id"]:
        _fail("PROJECT_SCHEMA_INVALID", "project_id debe coincidir con record_id", "/project/project_id")
    require_text(project.get("code"), "/project/code")
    require_text(project.get("name"), "/project/name")
    timezone_name = project.get("timezone")
    try:
        ZoneInfo(str(timezone_name))
    except (ZoneInfoNotFoundError, ValueError, TypeError):
        _fail("PROJECT_SCHEMA_INVALID", "Zona IANA inválida", "/project/timezone")
    scope = document.get("scope")
    if not isinstance(scope, dict):
        _fail("PROJECT_SCHEMA_INVALID", "Alcance requerido", "/scope")

    installations = document.get("installations")
    assets = document.get("assets")
    if not isinstance(installations, list) or not isinstance(assets, list):
        _fail("PROJECT_SCHEMA_INVALID", "Instalaciones y equipos deben ser listas")
    if any(not isinstance(item, dict) for item in installations):
        _fail("PROJECT_SCHEMA_INVALID", "Cada instalación debe ser objeto", "/installations")
    if any(not isinstance(item, dict) for item in assets):
        _fail("PROJECT_SCHEMA_INVALID", "Cada equipo debe ser objeto", "/assets")
    installation_ids = [require_identifier(item.get("installation_id"), f"/installations/{i}/installation_id") for i, item in enumerate(installations)]
    asset_ids = [require_identifier(item.get("asset_id"), f"/assets/{i}/asset_id") for i, item in enumerate(assets)]
    if repeated := _duplicates(installation_ids):
        _fail("PROJECT_REFERENCE_DUPLICATE", f"Instalación duplicada: {repeated[0]}", "/installations")
    if repeated := _duplicates(asset_ids):
        _fail("PROJECT_REFERENCE_DUPLICATE", f"Equipo duplicado: {repeated[0]}", "/assets")
    asset_set = set(asset_ids)
    parent_by_asset: dict[str, str] = {}
    for index, asset in enumerate(assets):
        require_text(asset.get("name"), f"/assets/{index}/name")
        if asset.get("asset_kind") not in ASSET_KINDS:
            _fail("PROJECT_SCHEMA_INVALID", "asset_kind inválido", f"/assets/{index}/asset_kind")
        if asset.get("status") not in ASSET_STATUSES:
            _fail("PROJECT_SCHEMA_INVALID", "Estado de equipo inválido", f"/assets/{index}/status")
        parent = asset.get("parent_asset_id")
        if parent is not None:
            if parent not in asset_set:
                _fail("PROJECT_REFERENCE_MISSING", "Equipo padre inexistente", f"/assets/{index}/parent_asset_id")
            parent_by_asset[asset["asset_id"]] = parent
        axis_ids = asset.get("axis_ids", [])
        if not isinstance(axis_ids, list):
            _fail("PROJECT_SCHEMA_INVALID", "axis_ids debe ser lista", f"/assets/{index}/axis_ids")
        for axis_id in axis_ids:
            require_identifier(axis_id, f"/assets/{index}/axis_ids")
        catalog_ref = asset.get("catalog_ref")
        if catalog_ref is not None:
            _validate_ref(catalog_ref, f"/assets/{index}/catalog_ref")
            if catalog_ref["id"] not in B22_CATALOG["components"]:
                _fail("PROJECT_REFERENCE_MISSING", "Referencia B22 inexistente", f"/assets/{index}/catalog_ref/id")
        configuration_ref = asset.get("configuration_ref")
        if configuration_ref is not None:
            _validate_ref(configuration_ref, f"/assets/{index}/configuration_ref")
    _cycles(parent_by_asset, "jerarquía de equipos")

    for index, installation in enumerate(installations):
        require_text(installation.get("name"), f"/installations/{index}/name")
        if installation.get("status") not in INSTALLATION_STATUSES:
            _fail("PROJECT_SCHEMA_INVALID", "Estado de instalación inválido", f"/installations/{index}/status")
        try:
            ZoneInfo(str(installation.get("timezone")))
        except (ZoneInfoNotFoundError, ValueError, TypeError):
            _fail("PROJECT_SCHEMA_INVALID", "Zona IANA inválida", f"/installations/{index}/timezone")
        members = installation.get("asset_ids")
        if not isinstance(members, list) or not members or any(not isinstance(item, str) for item in members):
            _fail("PROJECT_SCHEMA_INVALID", "La instalación requiere equipos", f"/installations/{index}/asset_ids")
        for asset_id in members:
            if asset_id not in asset_set:
                _fail("PROJECT_REFERENCE_MISSING", "Equipo de instalación inexistente", f"/installations/{index}/asset_ids")
        forbidden = {"geometry", "placements", "routes", "symbols", "ports", "coordinates", "topology"}
        if forbidden.intersection(installation):
            _fail("PROJECT_SCHEMA_INVALID", "La instalación no duplica geometría B39", f"/installations/{index}")
        spatial_id = installation.get("spatial_id")
        if spatial_id is not None:
            require_identifier(spatial_id, f"/installations/{index}/spatial_id")

    declared_scope_assets = scope.get("asset_ids", [])
    declared_scope_installations = scope.get("installation_ids", [])
    if not isinstance(declared_scope_assets, list) or not isinstance(declared_scope_installations, list):
        _fail("PROJECT_SCHEMA_INVALID", "Alcance inválido", "/scope")
    if any(not isinstance(item, str) for item in declared_scope_assets + declared_scope_installations):
        _fail("PROJECT_SCHEMA_INVALID", "Alcance inválido", "/scope")
    if "axis_ids" in scope and (
        not isinstance(scope["axis_ids"], list)
        or any(not isinstance(item, str) for item in scope["axis_ids"])
    ):
        _fail("PROJECT_SCHEMA_INVALID", "Alcance inválido", "/scope/axis_ids")
    if not set(declared_scope_assets).issubset(asset_set):
        _fail("PROJECT_REFERENCE_MISSING", "Alcance con equipo inexistente", "/scope/asset_ids")
    if not set(declared_scope_installations).issubset(set(installation_ids)):
        _fail("PROJECT_REFERENCE_MISSING", "Alcance con instalación inexistente", "/scope/installation_ids")

    configurations = document.get("configurations", [])
    scenarios = document.get("scenarios", [])
    documents = document.get("documents", [])
    permissions = document.get("permissions", [])
    traceability = document.get("traceability", [])
    for collection, path in ((configurations, "configurations"), (scenarios, "scenarios"), (documents, "documents"), (permissions, "permissions"), (traceability, "traceability")):
        if not isinstance(collection, list):
            _fail("PROJECT_SCHEMA_INVALID", f"{path} debe ser lista", f"/{path}")
        if any(not isinstance(item, dict) for item in collection):
            _fail("PROJECT_SCHEMA_INVALID", f"{path} debe ser lista de objetos", f"/{path}")
    for index, item in enumerate(configurations):
        _validate_ref(item, f"/configurations/{index}")
    for index, item in enumerate(scenarios):
        _validate_ref(item, f"/scenarios/{index}")
        if not item.get("revision") or not item.get("content_hash"):
            _fail("PROJECT_SCHEMA_INVALID", "El escenario requiere revisión y hash", f"/scenarios/{index}")
        if item.get("data_mode") == "simulado":
            seed = item.get("seed")
            if not isinstance(seed, int) or isinstance(seed, bool) or seed < 0:
                _fail("PROJECT_SCHEMA_INVALID", "Escenario simulado sin semilla", f"/scenarios/{index}/seed")
        if item.get("clock_domain") not in {None, "simulated", "real", "accelerated", "paused"}:
            _fail("PROJECT_SCHEMA_INVALID", "Dominio de reloj inválido", f"/scenarios/{index}/clock_domain")
    for index, item in enumerate(documents):
        require_identifier(item.get("document_id"), f"/documents/{index}/document_id")
        require_hash(item.get("sha256"), f"/documents/{index}/sha256")
        if not isinstance(item.get("bytes"), int) or item["bytes"] < 0:
            _fail("PROJECT_SCHEMA_INVALID", "Tamaño inválido", f"/documents/{index}/bytes")
    for index, item in enumerate(permissions):
        require_text(item.get("subject"), f"/permissions/{index}/subject")
        capabilities = item.get("capabilities", [])
        if not isinstance(capabilities, list) or any(not isinstance(entry, str) for entry in capabilities):
            _fail("PROJECT_SCHEMA_INVALID", "Capacidades inválidas", f"/permissions/{index}/capabilities")
        unknown = set(capabilities) - CAPABILITIES
        if unknown:
            _fail("PROJECT_SCHEMA_INVALID", f"Capacidad desconocida: {sorted(unknown)[0]}", f"/permissions/{index}")
    for index, item in enumerate(traceability):
        require_identifier(item.get("requirement_id"), f"/traceability/{index}/requirement_id")
        if not isinstance(item.get("artifact_ref"), dict):
            _fail("PROJECT_SCHEMA_INVALID", "Trazabilidad sin artefacto", f"/traceability/{index}/artifact_ref")

    if reference_index is not None:
        _check_external_references(document, reference_index)

    return {
        "project_id": project_id,
        "warnings": _reference_warnings(document, reference_index),
    }


def _validate_ref(ref: Any, path: str) -> None:
    if not isinstance(ref, dict):
        _fail("PROJECT_SCHEMA_INVALID", "Referencia inválida", path)
    require_identifier(ref.get("id"), f"{path}/id")
    if "content_hash" in ref:
        require_hash(ref["content_hash"], f"{path}/content_hash")


def _reference_warnings(document: dict[str, Any], reference_index: dict[str, Any] | None) -> list[str]:
    warnings: list[str] = []
    if reference_index is None:
        for installation in document.get("installations", []):
            if installation.get("spatial_id"):
                warnings.append(f"spatial_id no verificado: {installation['spatial_id']}")
        for asset in document.get("assets", []):
            if asset.get("configuration_ref"):
                warnings.append(f"configuration_ref no verificado: {asset['configuration_ref']['id']}")
    return sorted(set(warnings))


def _check_external_references(document: dict[str, Any], index: dict[str, Any]) -> None:
    spatial_ids = set(index.get("spatial_ids", []))
    configuration_ids = set(index.get("configuration_ids", []))
    scenario_ids = set(index.get("scenario_ids", []))
    catalog_ids = set(index.get("catalog_ids", B22_CATALOG["components"]))
    for installation in document.get("installations", []):
        spatial_id = installation.get("spatial_id")
        if spatial_id and spatial_id not in spatial_ids:
            _fail("PROJECT_REFERENCE_MISSING", "Escena B39 inexistente", f"/installations/{installation['installation_id']}/spatial_id")
    for asset in document.get("assets", []):
        configuration = asset.get("configuration_ref")
        if configuration and configuration["id"] not in configuration_ids:
            _fail("PROJECT_REFERENCE_MISSING", "Configuración B17 inexistente", f"/assets/{asset['asset_id']}/configuration_ref")
        catalog = asset.get("catalog_ref")
        if catalog and catalog["id"] not in catalog_ids:
            _fail("PROJECT_REFERENCE_MISSING", "Componente B22 inexistente", f"/assets/{asset['asset_id']}/catalog_ref")
    for scenario in document.get("scenarios", []):
        if scenario["id"] not in scenario_ids:
            _fail("PROJECT_REFERENCE_MISSING", "Escenario B12/B21 inexistente", f"/scenarios/{scenario['id']}")


def apply_status(document: dict[str, Any], target: str, actor: str) -> dict[str, Any]:
    if target not in STATUSES:
        _fail("PROJECT_SCHEMA_INVALID", "Estado destino inválido", "/status")
    current = document.get("status")
    allowed = {
        "borrador": {"en_revision", "archivado"},
        "en_revision": {"borrador", "aprobado", "archivado"},
        "aprobado": {"obsoleto", "archivado"},
        "obsoleto": {"archivado"},
        "archivado": set(),
    }
    if target not in allowed.get(current, set()):
        raise EngineeringConflict("PROJECT_STATUS_TRANSITION", f"Transición {current} → {target} no permitida", path="/status")
    updated = json.loads(json.dumps(document, ensure_ascii=False))
    updated["status"] = target
    if target == "aprobado":
        updated["approved_by"] = actor
        updated["approved_at"] = now_iso()
    return updated


def project_bundle(document: dict[str, Any], artifacts: list[dict[str, Any]] | None = None) -> bytes:
    payload = {
        "schema_version": BUNDLE_SCHEMA,
        "project": document,
        "artifacts": sorted(artifacts or [], key=lambda item: (item.get("record_type", ""), item.get("record_id", ""), item.get("revision", 0))),
        "created_by": document.get("created_by", ""),
    }
    digest = sha256_hex(canonical_json(payload))
    bundle = {**payload, "sha256": digest}
    return canonical_json(bundle).encode("utf-8")


def import_project_bundle(data: bytes) -> tuple[dict[str, Any], list[dict[str, Any]]]:
    if len(data) > MAX_DOCUMENT_BYTES:
        _fail("PROJECT_BUNDLE_TOO_LARGE", "Bundle excede 64 MiB")
    try:
        bundle = json.loads(data.decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise EngineeringError("PROJECT_BUNDLE_INVALID", "Bundle no es JSON UTF-8") from error
    if not isinstance(bundle, dict) or bundle.get("schema_version") != BUNDLE_SCHEMA:
        _fail("PROJECT_BUNDLE_INVALID", "Contrato de bundle no admitido")
    digest = bundle.pop("sha256", "")
    if digest != sha256_hex(canonical_json(bundle)):
        _fail("PROJECT_BUNDLE_INTEGRITY", "El bundle no coincide con su hash")
    project = bundle.get("project")
    if not isinstance(project, dict):
        _fail("PROJECT_BUNDLE_INVALID", "Bundle sin proyecto")
    validate_project(project)
    artifacts = bundle.get("artifacts", [])
    if not isinstance(artifacts, list):
        _fail("PROJECT_BUNDLE_INVALID", "Artefactos inválidos")
    return project, artifacts


def clone_project(document: dict[str, Any], *, project_id: str, code: str, name: str, actor: str) -> dict[str, Any]:
    require_identifier(project_id, "/project_id")
    require_text(code, "/project/code")
    require_text(name, "/project/name")
    clone = json.loads(json.dumps(document, ensure_ascii=False))
    clone["record_id"] = project_id
    clone["project"]["project_id"] = project_id
    clone["project"]["code"] = code
    clone["project"]["name"] = name
    clone["revision"] = 1
    clone["previous_revision"] = None
    clone["status"] = "borrador"
    clone["created_by"] = actor
    clone["created_at"] = now_iso()
    clone["approved_by"] = None
    clone["approved_at"] = None
    clone["provenance"] = {"origin": "humano", "tool": None, "source_refs": [{"kind": "project_clone", "id": document["record_id"], "revision": str(document["revision"])}]}
    return seal_document(clone)


def compare_projects(left: dict[str, Any], right: dict[str, Any]) -> dict[str, Any]:
    left_content = semantic_content(left)
    right_content = semantic_content(right)
    changed = sorted(
        key for key in set(left_content) | set(right_content)
        if left_content.get(key) != right_content.get(key)
    )
    summary = []
    for key in changed:
        if key in {"installations", "assets", "documents", "traceability"}:
            before = {item.get("installation_id") or item.get("asset_id") or item.get("document_id") or item.get("requirement_id"): item for item in left_content.get(key, [])}
            after = {item.get("installation_id") or item.get("asset_id") or item.get("document_id") or item.get("requirement_id"): item for item in right_content.get(key, [])}
            summary.append({
                "field": key,
                "added": sorted(set(after) - set(before)),
                "removed": sorted(set(before) - set(after)),
                "modified": sorted(identifier for identifier in set(before) & set(after) if before[identifier] != after[identifier]),
            })
        else:
            summary.append({"field": key, "before": left_content.get(key), "after": right_content.get(key)})
    return {"from_revision": left.get("revision"), "to_revision": right.get("revision"), "changes": summary}


def referenced_catalog(catalog_ref: dict[str, Any]) -> dict[str, Any] | None:
    return B22_CATALOG["components"].get(catalog_ref.get("id", ""))
