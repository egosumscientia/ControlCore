"""Engineering service boundary (Phase IX).

The service owns validation, authorization, revisioning, bundles and evidence.
It does not write commands or controller configuration: artifacts are published
and consumed by the authorized B17/B45 paths.
"""

from __future__ import annotations

import hashlib
import json
import time
from contextlib import nullcontext
from decimal import Decimal
from functools import wraps
from typing import Any

from engineering_contract import (
    B22_CATALOG,
    EngineeringConflict,
    canonical_json,
    EngineeringError,
    apply_status,
    clone_project,
    compare_projects,
    import_project_bundle,
    now_iso,
    project_bundle,
    seal_document,
    validate_project,
)
from engineering_store import InMemoryEngineeringStore, PostgresEngineeringStore
from application_engine import (
    evaluate as application_evaluate,
    new_application_document,
    recompute as application_recompute,
    simulate as application_simulate,
    validate_application,
)
from commissioning_engine import (
    execute_protocol,
    new_protocol_document,
    validate_protocol,
)
from sequence_engine import (
    SequenceRuntime,
    build_native_plan,
    compile_sequence,
    new_sequence_document,
    validate_sequence,
)
from tuning_engine import (
    identify as tuning_identify,
    new_tuning_document,
    recompute as tuning_recompute,
    validate_tuning,
)
from sizing_engine import (
    calculate as sizing_calculate,
    new_sizing_document,
    recompute as sizing_recompute,
    sensitivity as sizing_sensitivity,
    validate_sizing,
)

ROLE_CAPABILITIES: dict[str, frozenset[str]] = {
    "operator": frozenset({"project.read", "sequence.execute"}),
    "technician": frozenset({
        "project.read", "project.write", "project.review",
        "sizing.run", "application.write", "tuning.run", "tuning.review",
        "sequence.write", "sequence.review", "sequence.execute", "commissioning.run",
    }),
    "admin": frozenset({
        "project.read", "project.write", "project.review", "project.approve", "project.archive",
        "sizing.run", "sizing.approve", "application.write", "application.approve",
        "tuning.run", "tuning.review", "tuning.apply", "sequence.write", "sequence.review",
        "sequence.approve", "sequence.execute", "commissioning.run", "commissioning.approve",
        "audit.read",
    }),
}


def capabilities(role: str) -> list[str]:
    return sorted(ROLE_CAPABILITIES.get(role, frozenset()))


def _prepare_study_revision(
    updated: dict[str, Any], head: dict[str, Any], expected_revision: int, actor: str
) -> dict[str, Any]:
    updated["revision"] = expected_revision + 1
    updated["previous_revision"] = expected_revision
    updated["status"] = head["status"]
    updated["study"]["status"] = head["status"]
    updated["created_at"] = head["payload"].get("created_at", updated["created_at"])
    updated["created_by"] = head["payload"].get("created_by", actor)
    updated["approved_by"] = None
    updated["approved_at"] = None
    return seal_document(updated)


def _transactional(method):
    @wraps(method)
    def wrapped(self, *args, **kwargs):
        atomic = (
            self.store.transaction()
            if isinstance(self.store, PostgresEngineeringStore)
            else nullcontext()
        )
        with atomic:
            return method(self, *args, **kwargs)
    return wrapped


class EngineeringService:
    def __init__(self, runtime_service: Any | None = None) -> None:
        self.runtime = runtime_service
        self.store = InMemoryEngineeringStore()
        self.persistent = False
        self.last_error = ""
        self._sequence_alarms: dict[str, list[str]] = {}
        self._l2_run: dict[str, Any] | None = None
        self._l3_sequence_ids: dict[str, str] = {}
        if runtime_service is not None:
            postgres = PostgresEngineeringStore(runtime_service.store.uri)
            if postgres.initialize():
                self.store = postgres
                self.persistent = True
            else:
                self.last_error = postgres.last_error

    def _authorize(self, role: str, capability: str, project: dict[str, Any] | None = None, subject: str = "") -> None:
        if capability in ROLE_CAPABILITIES.get(role, frozenset()):
            return
        if project is not None and subject:
            for entry in project.get("permissions", []):
                if entry.get("subject") == subject and capability in entry.get("capabilities", []):
                    return
        raise EngineeringError("PROJECT_PERMISSION_DENIED", f"Capacidad requerida: {capability}", status_code=403)

    def _reference_index(self, references: dict[str, Any] | None) -> dict[str, Any]:
        index = {
            "spatial_ids": set((references or {}).get("spatial_ids", [])),
            "configuration_ids": {str(item) for item in (references or {}).get("configuration_ids", [])},
            "scenario_ids": set((references or {}).get("scenario_ids", [])),
            "catalog_ids": set(B22_CATALOG["components"]),
        }
        if self.runtime is not None and getattr(self.runtime, "spatial_available", False):
            try:
                index["spatial_ids"].update(item["spatial_id"] for item in self.runtime.spatial_list())
            except Exception:
                pass
        return index

    def _prepare_new(self, document: dict[str, Any], actor: str) -> dict[str, Any]:
        prepared = json.loads(json.dumps(document, ensure_ascii=False))
        project = prepared.get("project")
        if not isinstance(project, dict) or not project.get("project_id"):
            raise EngineeringError("PROJECT_SCHEMA_INVALID", "project.project_id requerido", path="/project/project_id")
        prepared["schema_version"] = "controlcore.project/1"
        prepared["record_id"] = project["project_id"]
        prepared["revision"] = 1
        prepared["previous_revision"] = None
        prepared["status"] = prepared.get("status", "borrador")
        if prepared["status"] != "borrador":
            raise EngineeringError("PROJECT_SCHEMA_INVALID", "Un proyecto nuevo inicia en borrador", path="/status")
        prepared["created_at"] = now_iso()
        prepared["created_by"] = actor
        prepared["approved_by"] = None
        prepared["approved_at"] = None
        prepared.setdefault("scope", {"installation_ids": [], "asset_ids": [], "axis_ids": []})
        for key in ("installations", "assets", "configurations", "scenarios", "documents", "permissions", "traceability"):
            prepared.setdefault(key, [])
        prepared.setdefault("provenance", {"origin": "humano", "tool": None, "source_refs": []})
        prepared["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        prepared = seal_document(prepared)
        return prepared

    @_transactional
    def create_project(self, document: dict[str, Any], *, actor: str, role: str, references: dict[str, Any] | None = None) -> dict[str, Any]:
        self._authorize(role, "project.write")
        prepared = self._prepare_new(document, actor)
        validate_project(prepared, reference_index=self._reference_index(references))
        record = self.store.create("project", prepared, actor)
        self._persist_project_children(prepared, actor)
        return self._view(record)

    def _persist_project_children(self, document: dict[str, Any], actor: str) -> None:
        for item in document.get("documents", []):
            self.store.add_document(document["record_id"], item)
        if document.get("permissions"):
            self.store.set_permissions(document["record_id"], document["permissions"], actor)

    def list_projects(self, *, role: str, status: str | None = None) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        return [self._view(record, include_payload=False) for record in self.store.list("project", status=status)]

    def get_project(self, project_id: str, *, role: str, subject: str = "") -> dict[str, Any]:
        record = self._require(project_id)
        self._authorize(role, "project.read", record["payload"], subject)
        return self._view(record)

    def _require(self, project_id: str) -> dict[str, Any]:
        record = self.store.get("project", project_id)
        if record is None:
            raise EngineeringError("PROJECT_REFERENCE_MISSING", f"Proyecto '{project_id}' inexistente", status_code=404)
        return record

    @_transactional
    def save_project(
        self, project_id: str, document: dict[str, Any], *, expected_revision: int, actor: str, role: str,
        references: dict[str, Any] | None = None,
    ) -> dict[str, Any]:
        head = self._require(project_id)
        self._authorize(role, "project.write", head["payload"], actor)
        if head["status"] in {"aprobado", "archivado", "en_revision"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "La revisión aprobada, archivada o en revisión es inmutable")
        if document.get("record_id") not in {None, project_id} or document.get("project", {}).get("project_id") not in {None, project_id}:
            raise EngineeringError("PROJECT_SCHEMA_INVALID", "La identidad del proyecto no puede cambiar", path="/record_id")
        prepared = json.loads(json.dumps(document, ensure_ascii=False))
        prepared["record_id"] = project_id
        prepared["project"]["project_id"] = project_id
        prepared["revision"] = expected_revision + 1
        prepared["previous_revision"] = expected_revision
        prepared.setdefault("created_at", head["payload"]["created_at"])
        prepared.setdefault("created_by", head["payload"]["created_by"])
        prepared["approved_by"] = None
        prepared["approved_at"] = None
        prepared["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        prepared = seal_document(prepared)
        validate_project(
            prepared,
            reference_index=self._reference_index(references) if references is not None else None,
        )
        record = self.store.save("project", prepared, expected_revision, actor)
        self._persist_project_children(prepared, actor)
        return self._view(record)

    def branch_project(self, project_id: str, *, actor: str, role: str) -> dict[str, Any]:
        head = self._require(project_id)
        self._authorize(role, "project.write", head["payload"], actor)
        if head["status"] not in {"aprobado", "obsoleto"}:
            raise EngineeringConflict("PROJECT_STATUS_TRANSITION", "Solo una revisión aprobada u obsoleta se ramifica")
        draft = json.loads(json.dumps(head["payload"], ensure_ascii=False))
        draft["status"] = "borrador"
        draft["approved_by"] = None
        draft["approved_at"] = None
        draft["created_at"] = now_iso()
        draft["created_by"] = actor
        draft["provenance"] = {"origin": "humano", "tool": None, "source_refs": [{"kind": "project_revision", "id": project_id, "revision": str(head["revision"])}]}
        draft["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        draft = seal_document(draft)
        validate_project(draft)
        record = self.store.branch("project", project_id, draft, actor)
        return self._view(record)

    def rollback(self, project_id: str, target_revision: int, *, actor: str, role: str, connection=None) -> dict[str, Any]:
        options = {} if connection is None else {"connection": connection}
        head = self.store.get("project", project_id, **options)
        if head is None:
            raise EngineeringError("PROJECT_REFERENCE_MISSING", f"Proyecto '{project_id}' inexistente", status_code=404)
        self._authorize(role, "project.write", head["payload"], actor)
        if head["status"] in {"en_revision", "archivado"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "No se revierte una revisión congelada o archivada")
        target = self.store.get_revision("project", project_id, target_revision, **options)
        if target is None:
            raise EngineeringError("PROJECT_REFERENCE_MISSING", "Revisión destino inexistente", status_code=404)
        payload = json.loads(json.dumps(target["payload"], ensure_ascii=False))
        payload["status"] = "borrador"
        payload["approved_by"] = None
        payload["approved_at"] = None
        payload["created_by"] = actor
        payload["created_at"] = now_iso()
        payload["provenance"] = {"origin": "humano", "tool": None, "source_refs": [{"kind": "project_rollback", "id": project_id, "revision": str(target_revision)}]}
        payload["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        payload = seal_document(payload)
        validate_project(payload)
        record = self.store.branch("project", project_id, payload, actor, **options)
        return self._view(record)

    def change_status(self, project_id: str, target: str, *, actor: str, role: str) -> dict[str, Any]:
        head = self._require(project_id)
        required = "project.approve" if target == "aprobado" else "project.archive" if target in {"archivado", "obsoleto"} else "project.review"
        self._authorize(role, required, head["payload"], actor)
        updated = apply_status(head["payload"], target, actor)
        updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        updated = seal_document(updated)
        record = self.store.status("project", project_id, updated, actor, f"status:{target}")
        return self._view(record)

    @_transactional
    def clone_project(self, project_id: str, *, project_id_new: str, code: str, name: str, actor: str, role: str) -> dict[str, Any]:
        head = self._require(project_id)
        self._authorize(role, "project.write", head["payload"], actor)
        clone = clone_project(head["payload"], project_id=project_id_new, code=code, name=name, actor=actor)
        validate_project(clone)
        record = self.store.create("project", clone, actor)
        self._persist_project_children(clone, actor)
        return self._view(record)

    def archive_project(self, project_id: str, *, actor: str, role: str) -> dict[str, Any]:
        return self.change_status(project_id, "archivado", actor=actor, role=role)

    def revisions(self, project_id: str, *, role: str, limit: int = 50) -> list[dict[str, Any]]:
        self._require(project_id)
        self._authorize(role, "project.read")
        return self.store.revisions("project", project_id, max(1, min(limit, 500)))

    def revision(self, project_id: str, revision: int, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        record = self.store.get_revision("project", project_id, revision)
        if record is None:
            raise EngineeringError("PROJECT_REFERENCE_MISSING", "Revisión inexistente", status_code=404)
        return self._view(record)

    def compare(self, project_id: str, from_revision: int, to_revision: int, *, role: str) -> dict[str, Any]:
        left = self.store.get_revision("project", project_id, from_revision)
        right = self.store.get_revision("project", project_id, to_revision)
        if left is None or right is None:
            raise EngineeringError("PROJECT_REFERENCE_MISSING", "Revisión inexistente", status_code=404)
        self._authorize(role, "project.read")
        return compare_projects(left["payload"], right["payload"])

    def audit(self, project_id: str | None, *, role: str, limit: int = 100) -> list[dict[str, Any]]:
        self._authorize(role, "audit.read")
        return self.store.audit_entries(project_id, max(1, min(limit, 1000)))

    def verify_audit(self, *, role: str) -> dict[str, Any]:
        self._authorize(role, "audit.read")
        valid = self.store.verify_audit()
        count = (self.store.audit_count()
                 if hasattr(self.store, "audit_count")
                 else len(self.store.audit_entries(limit=1000)))
        return {"valid": valid, "entries": count}

    def export_bundle(self, project_id: str, *, role: str, subject: str = "") -> dict[str, Any]:
        head = self._require(project_id)
        self._authorize(role, "project.read", head["payload"], subject)
        artifacts = self._project_artifacts(project_id)
        data = project_bundle(head["payload"], artifacts)
        from engineering_contract import sha256_hex
        return {
            "bundle_base64": __import__("base64").b64encode(data).decode("ascii"),
            "sha256": sha256_hex(data),
            "bytes": len(data),
            "artifacts": len(artifacts),
            "revision": head["revision"],
        }

    @_transactional
    def import_bundle(self, data: bytes, *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "project.write")
        project, artifacts = import_project_bundle(data)
        if self.store.get("project", project["record_id"]) is not None:
            raise EngineeringConflict("PROJECT_REFERENCE_DUPLICATE", "El proyecto importado ya existe")
        project["created_by"] = actor
        project["created_at"] = now_iso()
        project["status"] = "borrador"
        project["approved_by"] = None
        project["approved_at"] = None
        project["revision"] = 1
        project["previous_revision"] = None
        project = seal_document(project)
        validate_project(project)
        record = self.store.create("project", project, actor)
        allowed = {"sizing", "application", "tuning", "sequence", "commissioning"}
        for artifact in artifacts:
            record_type = artifact.get("record_type", "")
            payload = artifact.get("payload")
            if record_type not in allowed or not isinstance(payload, dict):
                raise EngineeringError("PROJECT_BUNDLE_INVALID", "Tipo de artefacto no admitido", status_code=422)
            if self.store.get(record_type, payload.get("record_id", "")) is not None:
                raise EngineeringConflict("PROJECT_REFERENCE_DUPLICATE", "Artefacto importado ya existente")
            block = payload.get("study") or payload.get("application") or payload.get("sequence") or payload.get("protocol") or {}
            if block.get("project_id") != project["record_id"]:
                raise EngineeringError("PROJECT_BUNDLE_INVALID", "Artefacto de otro proyecto", status_code=422)
            if record_type == "sizing":
                validate_sizing(payload, project=project)
            elif record_type == "application":
                validate_application(payload, project=project)
            elif record_type == "tuning":
                validate_tuning(payload, project=project)
            elif record_type == "sequence":
                validate_sequence(payload)
            else:
                validate_protocol(payload)
            self.store.create(record_type, payload, actor)
        return self._view(record)

    @_transactional
    def add_document(self, project_id: str, document: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        import base64
        import hashlib
        head = self._require(project_id)
        self._authorize(role, "project.write", head["payload"], actor)
        metadata = json.loads(json.dumps(document, ensure_ascii=False))
        content_base64 = metadata.pop("content_base64", None)
        content: bytes | None = None
        if content_base64 is not None:
            try:
                content = base64.b64decode(content_base64, validate=True)
            except Exception as error:
                raise EngineeringError("PROJECT_DOCUMENT_INTEGRITY", "Contenido base64 inválido", status_code=422) from error
            if len(content) > 16 * 1024 * 1024:
                raise EngineeringError("PROJECT_DOCUMENT_TOO_LARGE", "Documento excede 16 MiB", status_code=413)
            digest = "sha256:" + hashlib.sha256(content).hexdigest()
            if metadata.get("sha256") != digest or int(metadata.get("bytes", -1)) != len(content):
                raise EngineeringError("PROJECT_DOCUMENT_INTEGRITY", "Hash o tamaño no coincide con el contenido", status_code=422)
            metadata["content_available"] = True
        else:
            metadata["content_available"] = bool((self.store.get_document(project_id, metadata.get("document_id", "")) or {}).get("content"))
        payload = json.loads(json.dumps(head["payload"], ensure_ascii=False))
        docs = [item for item in payload.get("documents", []) if item.get("document_id") != metadata.get("document_id")]
        docs.append(metadata)
        payload["documents"] = docs
        result = self.save_project(project_id, payload, expected_revision=head["revision"], actor=actor, role=role)
        self.store.add_document(project_id, metadata, content)
        return result

    def get_document(self, project_id: str, document_id: str, *, role: str, subject: str = "") -> dict[str, Any]:
        head = self._require(project_id)
        self._authorize(role, "project.read", head["payload"], subject)
        record = self.store.get_document(project_id, document_id)
        if record is None:
            raise EngineeringError("PROJECT_REFERENCE_MISSING", "Documento inexistente", status_code=404)
        content = record.get("content")
        return {
            "document_id": record["document_id"], "revision": record["revision"],
            "sha256": record["sha256"], "bytes": record["bytes"], "media_type": record["media_type"],
            "name": record["name"], "content_available": content is not None,
            "content_base64": __import__("base64").b64encode(content).decode("ascii") if content else None,
        }

    @_transactional
    def set_permissions(self, project_id: str, permissions: list[dict[str, Any]], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "project.approve")
        head = self._require(project_id)
        payload = json.loads(json.dumps(head["payload"], ensure_ascii=False))
        payload["permissions"] = permissions
        return self.save_project(project_id, payload, expected_revision=head["revision"], actor=actor, role=role)

    def traceability(self, project_id: str, *, role: str) -> dict[str, Any]:
        head = self._require(project_id)
        self._authorize(role, "project.read", head["payload"])
        project = head["payload"]
        artifacts = self._project_artifacts(project_id)
        covered = {(item.get("requirement_id"), item.get("artifact_ref", {}).get("id")) for item in project.get("traceability", [])}
        gaps = []
        for artifact in artifacts:
            artifact_id = artifact["record_id"]
            if not any(artifact_id == item[1] for item in covered):
                gaps.append({"artifact_ref": {"kind": artifact["record_type"], "id": artifact_id}, "status": "sin_requisito"})
        requirements = project.get("traceability", [])
        covered_count = sum(1 for item in requirements if item.get("status") == "cubierto")
        return {
            "project_id": project_id,
            "revision": head["revision"],
            "requirements": requirements,
            "artifacts": [{"kind": item["record_type"], "id": item["record_id"], "revision": item["revision"], "status": item["status"]} for item in artifacts],
            "coverage": {
                "requirements": len(requirements),
                "covered": covered_count,
                "ratio": (covered_count / len(requirements)) if requirements else None,
            },
            "gaps": gaps,
            "complete": not gaps and covered_count == len(requirements),
        }

    # ---- B42: dimensionamiento -------------------------------------------
    def _project_document(self, project_id: str) -> dict[str, Any]:
        record = self.store.get("project", project_id)
        if record is None:
            raise EngineeringError("SIZING_PROJECT_MISMATCH", "Proyecto inexistente", status_code=404)
        return record["payload"]

    def preview_sizing(self, study: dict[str, Any], inputs: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "sizing.run")
        project = self._project_document(study.get("project_id", ""))
        document = new_sizing_document(study=study, inputs=inputs, actor=actor)
        validate_sizing(document, project=project)
        return self._artifact_view({"record_id": document["record_id"], "revision": 1, "digest": document["integrity"]["digest"], "content_hash": document["content_hash"], "status": document["status"], "actor": actor, "created_at": document["created_at"], "payload": document})

    def create_sizing(self, study: dict[str, Any], inputs: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "sizing.run")
        project = self._project_document(study.get("project_id", ""))
        document = new_sizing_document(study=study, inputs=inputs, actor=actor)
        validate_sizing(document, project=project)
        if self.store.get("sizing", document["record_id"]) is not None:
            raise EngineeringConflict("SIZING_REFERENCE_DUPLICATE", "El estudio ya existe")
        record = self.store.create("sizing", document, actor)
        return self._artifact_view(record)

    def list_sizing(self, *, role: str, project_id: str | None = None) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        return [self._artifact_view(record, include_payload=False) for record in self.store.list("sizing") if project_id is None or record["payload"].get("study", {}).get("project_id") == project_id]

    def get_sizing(self, sizing_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        record = self.store.get("sizing", sizing_id)
        if record is None:
            raise EngineeringError("SIZING_REFERENCE_MISSING", "Estudio inexistente", status_code=404)
        return self._artifact_view(record)

    def save_sizing(self, sizing_id: str, document: dict[str, Any], *, expected_revision: int, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("sizing", sizing_id)
        if head is None:
            raise EngineeringError("SIZING_REFERENCE_MISSING", "Estudio inexistente", status_code=404)
        self._authorize(role, "sizing.run")
        if head["status"] in {"aprobado", "archivado", "en_revision"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "El estudio está congelado o aprobado")
        project = self._project_document(document.get("study", {}).get("project_id", ""))
        updated = sizing_recompute({**document, "record_id": sizing_id})
        updated = _prepare_study_revision(updated, head, expected_revision, actor)
        validate_sizing(updated, project=project)
        record = self.store.save("sizing", updated, expected_revision, actor)
        return self._artifact_view(record)

    def sizing_status(self, sizing_id: str, target: str, *, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("sizing", sizing_id)
        if head is None:
            raise EngineeringError("SIZING_REFERENCE_MISSING", "Estudio inexistente", status_code=404)
        required = "sizing.approve" if target in {"aprobado", "archivado", "obsoleto"} else "sizing.run"
        self._authorize(role, required)
        updated = apply_status(head["payload"], target, actor)
        updated["study"]["status"] = target
        updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        updated = seal_document(updated)
        record = self.store.status("sizing", sizing_id, updated, actor, f"status:{target}")
        return self._artifact_view(record)

    def compare_sizing(self, left_id: str, right_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        left = self.store.get("sizing", left_id)
        right = self.store.get("sizing", right_id)
        if left is None or right is None:
            raise EngineeringError("SIZING_REFERENCE_MISSING", "Estudio inexistente", status_code=404)
        left_results = left["payload"].get("results", {})
        right_results = right["payload"].get("results", {})
        differences = []
        for key in sorted(set(left_results) | set(right_results)):
            left_value = left_results.get(key, {}).get("value")
            right_value = right_results.get(key, {}).get("value")
            if left_value != right_value:
                differences.append({
                    "field": key,
                    "left": left_value,
                    "right": right_value,
                    "unit": left_results.get(key, {}).get("unit") or right_results.get(key, {}).get("unit", ""),
                })
        return {
            "left": {"study_id": left_id, "status": left["payload"].get("selection", {}).get("status"), "results": left_results},
            "right": {"study_id": right_id, "status": right["payload"].get("selection", {}).get("status"), "results": right_results},
            "differences": differences,
            "same_inputs": left["payload"].get("inputs") == right["payload"].get("inputs"),
        }

    def sizing_sensitivity(self, sizing_id: str, *, role: str) -> dict[str, Any]:
        record = self.store.get("sizing", sizing_id)
        if record is None:
            raise EngineeringError("SIZING_REFERENCE_MISSING", "Estudio inexistente", status_code=404)
        self._authorize(role, "project.read")
        return sizing_sensitivity(record["payload"]["inputs"])

    def _artifact_view(self, record: dict[str, Any], *, include_payload: bool = True) -> dict[str, Any]:
        view = {
            "record_id": record["record_id"],
            "revision": record["revision"],
            "digest": record["digest"],
            "content_hash": record.get("content_hash", ""),
            "status": record["status"],
            "actor": record["actor"],
            "created_at": record["created_at"],
        }
        if include_payload:
            view["document"] = record["payload"]
        return view

    # ---- B43: aplicaciones industriales ---------------------------------
    def preview_application(self, payload: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "application.write")
        project = self._project_document(payload.get("application", {}).get("project_id", ""))
        document = new_application_document(
            application=payload.get("application", {}), parameters=payload.get("parameters", {}),
            envelope=payload.get("operating_envelope", {}), simulation_binding=payload.get("simulation_binding", {}),
            constraints=payload.get("constraints"), axes=payload.get("application", {}).get("axes"),
            interface=payload.get("interface"), actor=actor,
        )
        validate_application(document, project=project)
        return self._artifact_view({"record_id": document["record_id"], "revision": 1, "digest": document["integrity"]["digest"], "content_hash": document["content_hash"], "status": document["status"], "actor": actor, "created_at": document["created_at"], "payload": document})

    def create_application(self, payload: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "application.write")
        project = self._project_document(payload.get("application", {}).get("project_id", ""))
        document = new_application_document(
            application=payload.get("application", {}), parameters=payload.get("parameters", {}),
            envelope=payload.get("operating_envelope", {}), simulation_binding=payload.get("simulation_binding", {}),
            constraints=payload.get("constraints"), axes=payload.get("application", {}).get("axes"),
            interface=payload.get("interface"), actor=actor,
        )
        validate_application(document, project=project)
        if self.store.get("application", document["record_id"]) is not None:
            raise EngineeringConflict("APPLICATION_REFERENCE_DUPLICATE", "La aplicación ya existe")
        return self._artifact_view(self.store.create("application", document, actor))

    def list_applications(self, *, role: str, project_id: str | None = None) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        return [self._artifact_view(record, include_payload=False) for record in self.store.list("application") if project_id is None or record["payload"].get("application", {}).get("project_id") == project_id]

    def get_application(self, application_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        record = self.store.get("application", application_id)
        if record is None:
            raise EngineeringError("APPLICATION_REFERENCE_MISSING", "Aplicación inexistente", status_code=404)
        return self._artifact_view(record)

    def save_application(self, application_id: str, payload: dict[str, Any], *, expected_revision: int, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("application", application_id)
        if head is None:
            raise EngineeringError("APPLICATION_REFERENCE_MISSING", "Aplicación inexistente", status_code=404)
        self._authorize(role, "application.write")
        if head["status"] in {"aprobado", "archivado", "en_revision"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "La aplicación está congelada o aprobada")
        project = self._project_document(payload.get("application", {}).get("project_id", ""))
        document = json.loads(json.dumps(payload, ensure_ascii=False))
        document["record_id"] = application_id
        document["application"]["application_id"] = application_id
        document["application"]["model_version"] = f"controlcore.application.{document['application']['kind']}/1"
        document = application_recompute(document)
        document["revision"] = expected_revision + 1
        document["previous_revision"] = expected_revision
        document["status"] = head["status"]
        document["application"]["status"] = head["status"]
        document["created_at"] = head["payload"].get("created_at", document["created_at"])
        document["created_by"] = head["payload"].get("created_by", actor)
        document["approved_by"] = None
        document["approved_at"] = None
        document = seal_document(document)
        validate_application(document, project=project)
        return self._artifact_view(self.store.save("application", document, expected_revision, actor))

    def application_status(self, application_id: str, target: str, *, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("application", application_id)
        if head is None:
            raise EngineeringError("APPLICATION_REFERENCE_MISSING", "Aplicación inexistente", status_code=404)
        required = "application.approve" if target in {"aprobado", "archivado", "obsoleto"} else "application.write"
        self._authorize(role, required)
        updated = apply_status(head["payload"], target, actor)
        updated["application"]["status"] = target
        updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        updated = seal_document(updated)
        return self._artifact_view(self.store.status("application", application_id, updated, actor, f"status:{target}"))

    def evaluate_application(self, application_id: str, speed_rad_s: str, *, role: str) -> dict[str, Any]:
        record = self.store.get("application", application_id)
        if record is None:
            raise EngineeringError("APPLICATION_REFERENCE_MISSING", "Aplicación inexistente", status_code=404)
        self._authorize(role, "project.read")
        return application_evaluate(record["payload"], speed_rad_s)

    def simulate_application_multiaxis(
        self, application_id: str, *, master_rpm: str, duration_ms: int,
        fault_axis: int | None, fault: str, role: str,
        master_position_rad: str | None = None, disturbance_axis: int | None = None,
        disturbance_torque_nm: str | None = None, coupling: bool = True, seed: int = 0,
    ) -> dict[str, Any]:
        record = self.store.get("application", application_id)
        if record is None:
            raise EngineeringError("APPLICATION_REFERENCE_MISSING", "Aplicación inexistente", status_code=404)
        self._authorize(role, "project.read")
        from application_engine import simulate_multiaxis_core
        result = simulate_multiaxis_core(
            record["payload"], master_rpm=master_rpm, duration_ms=duration_ms,
            fault_axis=fault_axis, fault=fault, master_position_rad=master_position_rad,
            disturbance_axis=disturbance_axis, disturbance_torque_nm=disturbance_torque_nm,
            coupling=coupling, seed=seed,
        )
        result["application_id"] = application_id
        result["application_revision"] = record["revision"]
        return result

    def simulate_application_core(self, application_id: str, *, steps: int, dt_s: str, role: str) -> dict[str, Any]:
        record = self.store.get("application", application_id)
        if record is None:
            raise EngineeringError("APPLICATION_REFERENCE_MISSING", "Aplicación inexistente", status_code=404)
        self._authorize(role, "project.read")
        from application_engine import simulate_core
        return simulate_core(record["payload"], steps=steps, dt_s=dt_s)

    def simulate_application(self, application_id: str, *, steps: int, dt_s: str, speed_rad_s: str = "0", motor_torque_nm: str | None, role: str) -> dict[str, Any]:
        record = self.store.get("application", application_id)
        if record is None:
            raise EngineeringError("APPLICATION_REFERENCE_MISSING", "Aplicación inexistente", status_code=404)
        self._authorize(role, "project.read")
        return application_simulate(record["payload"], speed_rad_s=speed_rad_s, steps=steps, dt_s=dt_s, motor_torque_nm=motor_torque_nm)

    # ---- B44: sintonización ----------------------------------------------
    def identify_model(self, samples: list[dict[str, Any]], *, sample_period_s: str, seed: int | None, role: str) -> dict[str, Any]:
        self._authorize(role, "tuning.run")
        return tuning_identify(samples, sample_period_s=sample_period_s, seed=seed)

    def _tuning_application_check(self, study: dict[str, Any], experiment: dict[str, Any]) -> None:
        application_id = study.get("application_id")
        if not application_id:
            return
        application = self.store.get("application", application_id)
        if application is None:
            raise EngineeringError("TUNING_REFERENCE_MISSING", "Aplicación industrial inexistente", status_code=404)
        envelope = application["payload"].get("operating_envelope", {})
        limits = experiment.get("safety_limits", {})
        from decimal import Decimal
        app_speed = Decimal(envelope.get("max_speed_rad_s", {}).get("value", "0"))
        limit_speed = Decimal(limits.get("max_speed_rad_s", {}).get("value", "0"))
        if app_speed > 0 and limit_speed > app_speed:
            raise EngineeringError("TUNING_UNSAFE_MODE", "La excitación excede la velocidad de la aplicación", status_code=422)
        app_torque = Decimal(envelope.get("max_torque_nm", {}).get("value", "0"))
        limit_torque = limits.get("max_torque_nm", {}).get("value")
        if limit_torque is not None and app_torque > 0 and Decimal(limit_torque) > app_torque:
            raise EngineeringError("TUNING_UNSAFE_MODE", "La excitación excede el par de la aplicación", status_code=422)
        if self.runtime is not None:
            for item in self.runtime.parameters().get("parameters", []):
                if item.get("key") == "max_reference_rpm":
                    if limit_speed * Decimal("9.549296585513721") > Decimal(item["value"]):
                        raise EngineeringError("TUNING_UNSAFE_MODE", "La excitación excede el límite B15 de referencia", status_code=422)

    def preview_tuning(self, payload: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "tuning.run")
        study = payload.get("study", {})
        project = self._project_document(study.get("project_id", ""))
        self._tuning_application_check(study, payload.get("experiment", {}))
        document = new_tuning_document(
            study=study, plant_model=payload.get("plant_model", {}), experiment=payload.get("experiment", {}),
            algorithm=payload.get("algorithm", {}), controller=study.get("controller", "pi_speed"), actor=actor,
        )
        validate_tuning(document, project=project)
        return self._artifact_view({"record_id": document["record_id"], "revision": 1, "digest": document["integrity"]["digest"], "content_hash": document["content_hash"], "status": document["status"], "actor": actor, "created_at": document["created_at"], "payload": document})

    def create_tuning(self, payload: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "tuning.run")
        study = payload.get("study", {})
        project = self._project_document(study.get("project_id", ""))
        self._tuning_application_check(study, payload.get("experiment", {}))
        document = new_tuning_document(
            study=study, plant_model=payload.get("plant_model", {}), experiment=payload.get("experiment", {}),
            algorithm=payload.get("algorithm", {}), controller=study.get("controller", "pi_speed"), actor=actor,
        )
        validate_tuning(document, project=project)
        if self.store.get("tuning", document["record_id"]) is not None:
            raise EngineeringConflict("TUNING_REFERENCE_DUPLICATE", "El estudio de sintonización ya existe")
        return self._artifact_view(self.store.create("tuning", document, actor))

    def list_tuning(self, *, role: str, project_id: str | None = None) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        return [self._artifact_view(record, include_payload=False) for record in self.store.list("tuning") if project_id is None or record["payload"].get("study", {}).get("project_id") == project_id]

    def get_tuning(self, tuning_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        record = self.store.get("tuning", tuning_id)
        if record is None:
            raise EngineeringError("TUNING_REFERENCE_MISSING", "Estudio de sintonización inexistente", status_code=404)
        return self._artifact_view(record)

    def save_tuning(self, tuning_id: str, document: dict[str, Any], *, expected_revision: int, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("tuning", tuning_id)
        if head is None:
            raise EngineeringError("TUNING_REFERENCE_MISSING", "Estudio de sintonización inexistente", status_code=404)
        self._authorize(role, "tuning.run")
        if head["status"] in {"aprobado", "archivado", "en_revision"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "El estudio está congelado o aprobado")
        project = self._project_document(document.get("study", {}).get("project_id", ""))
        updated = tuning_recompute({**document, "record_id": tuning_id})
        updated = _prepare_study_revision(updated, head, expected_revision, actor)
        validate_tuning(updated, project=project)
        return self._artifact_view(self.store.save("tuning", updated, expected_revision, actor))

    def tuning_status(self, tuning_id: str, target: str, *, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("tuning", tuning_id)
        if head is None:
            raise EngineeringError("TUNING_REFERENCE_MISSING", "Estudio de sintonización inexistente", status_code=404)
        required = "tuning.apply" if target in {"aprobado", "archivado", "obsoleto"} else "tuning.review"
        self._authorize(role, required)
        updated = apply_status(head["payload"], target, actor)
        updated["study"]["status"] = target
        updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        updated = seal_document(updated)
        return self._artifact_view(self.store.status("tuning", tuning_id, updated, actor, f"status:{target}"))

    def compare_tuning(self, left_id: str, right_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        left = self.store.get("tuning", left_id)
        right = self.store.get("tuning", right_id)
        if left is None or right is None:
            raise EngineeringError("TUNING_REFERENCE_MISSING", "Estudio de sintonización inexistente", status_code=404)
        left_result = left["payload"].get("results", {})
        right_result = right["payload"].get("results", {})
        return {
            "left": {"tuning_id": left_id, "gains": left_result.get("gains"), "margins": left_result.get("margins"), "transient": left_result.get("transient")},
            "right": {"tuning_id": right_id, "gains": right_result.get("gains"), "margins": right_result.get("margins"), "transient": right_result.get("transient")},
            "same_conditions": left["payload"].get("plant_model") == right["payload"].get("plant_model") and left["payload"].get("experiment") == right["payload"].get("experiment"),
        }

    def apply_tuning(self, tuning_id: str, *, authorization_id: str, actor: str, role: str) -> dict[str, Any]:
        record = self.store.get("tuning", tuning_id)
        if record is None:
            raise EngineeringError("TUNING_REFERENCE_MISSING", "Estudio de sintonización inexistente", status_code=404)
        self._authorize(role, "tuning.apply")
        if record["status"] != "aprobado":
            raise EngineeringError("TUNING_APPLY_DENIED", "La sintonización debe estar aprobada", status_code=409)
        if not authorization_id:
            raise EngineeringError("TUNING_APPLY_DENIED", "Se requiere autorización B17", status_code=403)
        document = record["payload"]
        controller = document["study"]["controller"]
        if controller not in {"pi_speed", "pid_speed"}:
            raise EngineeringError("TUNING_APPLY_DENIED", "Controlador no aplicable por B17 en este alcance", status_code=409)
        kd = Decimal(document["results"]["gains"]["kd"]["value"])
        if kd != 0:
            raise EngineeringError("TUNING_APPLY_DENIED", "B17 no admite kd en este alcance", status_code=409)
        updates = {
            "speed_kp": float(document["results"]["gains"]["kp"]["value"]),
            "speed_ki": float(document["results"]["gains"]["ki"]["value"]),
        }
        if self.runtime is None:
            raise EngineeringError("TUNING_APPLY_DENIED", "Runtime B17 no disponible", status_code=503)
        previous = {}
        for item in self.runtime.parameters().get("parameters", []):
            if item.get("key") in updates:
                previous[item["key"]] = float(item["value"])
        role_level = {"operator": 1, "technician": 2, "admin": 3}.get(role, 1)
        result = self.runtime.change_configuration(
            updates, actor, role_level, "B44 tuning application", authorization_id, False,
        )
        accepted = bool(result.get("accepted"))
        if not accepted:
            raise EngineeringError("TUNING_APPLY_DENIED", f"B17 rechazó la aplicación: {result.get('rejection', '')}", status_code=409)
        return {
            "tuning_id": tuning_id,
            "accepted": True,
            "configuration_version": result.get("version"),
            "configuration_hash": result.get("hash"),
            "previous": previous,
            "applied": updates,
            "verification": {"status": "verificado", "method": "B17_response", "evidence_ref": f"b17:{result.get('version')}"},
        }

    def rollback_tuning(self, tuning_id: str, previous: dict[str, float], *, authorization_id: str, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "tuning.apply")
        if not previous:
            raise EngineeringError("TUNING_APPLY_DENIED", "No hay valores previos para revertir", status_code=409)
        if not authorization_id:
            raise EngineeringError("TUNING_APPLY_DENIED", "Se requiere autorización B17", status_code=403)
        if self.runtime is None:
            raise EngineeringError("TUNING_APPLY_DENIED", "Runtime B17 no disponible", status_code=503)
        role_level = {"operator": 1, "technician": 2, "admin": 3}.get(role, 1)
        result = self.runtime.change_configuration(
            previous, actor, role_level, "B44 tuning rollback", authorization_id, False,
        )
        if not result.get("accepted"):
            raise EngineeringError("TUNING_APPLY_DENIED", f"B17 rechazó la reversión: {result.get('rejection', '')}", status_code=409)
        return {"tuning_id": tuning_id, "rolled_back": True, "configuration_version": result.get("version"), "configuration_hash": result.get("hash")}

    # ---- B45: secuencias SFC/GRAFCET -------------------------------------
    def _runtimes(self) -> dict[str, SequenceRuntime]:
        if not hasattr(self, "_sequence_runtimes"):
            self._sequence_runtimes: dict[str, SequenceRuntime] = {}
        return self._sequence_runtimes

    def preview_sequence(self, payload: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "sequence.write")
        project = self._project_document(payload.get("sequence", {}).get("project_id", ""))
        document = new_sequence_document(
            sequence=payload.get("sequence", {}), interface=payload.get("interface", {}),
            steps=payload.get("steps", []), transitions=payload.get("transitions", []),
            timing=payload.get("timing", {}), semantics=payload.get("semantics", {}),
            branches=payload.get("branches"), actor=actor,
        )
        validate_sequence(document)
        if document["sequence"]["project_id"] != project.get("record_id"):
            raise EngineeringError("SEQUENCE_PROJECT_MISMATCH", "La secuencia no pertenece al proyecto", path="/sequence/project_id")
        return self._artifact_view({"record_id": document["record_id"], "revision": 1, "digest": document["integrity"]["digest"], "content_hash": document["content_hash"], "status": document["status"], "actor": actor, "created_at": document["created_at"], "payload": document})

    def create_sequence(self, payload: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "sequence.write")
        project = self._project_document(payload.get("sequence", {}).get("project_id", ""))
        document = new_sequence_document(
            sequence=payload.get("sequence", {}), interface=payload.get("interface", {}),
            steps=payload.get("steps", []), transitions=payload.get("transitions", []),
            timing=payload.get("timing", {}), semantics=payload.get("semantics", {}),
            branches=payload.get("branches"), actor=actor,
        )
        validate_sequence(document)
        if document["sequence"]["project_id"] != project.get("record_id"):
            raise EngineeringError("SEQUENCE_PROJECT_MISMATCH", "La secuencia no pertenece al proyecto", path="/sequence/project_id")
        if self.store.get("sequence", document["record_id"]) is not None:
            raise EngineeringConflict("SEQUENCE_REFERENCE_DUPLICATE", "La secuencia ya existe")
        return self._artifact_view(self.store.create("sequence", document, actor))

    def list_sequences(self, *, role: str, project_id: str | None = None) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        return [self._artifact_view(record, include_payload=False) for record in self.store.list("sequence") if project_id is None or record["payload"].get("sequence", {}).get("project_id") == project_id]

    def get_sequence(self, sequence_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        record = self.store.get("sequence", sequence_id)
        if record is None:
            raise EngineeringError("SEQUENCE_REFERENCE_MISSING", "Secuencia inexistente", status_code=404)
        return self._artifact_view(record)

    def save_sequence(self, sequence_id: str, document: dict[str, Any], *, expected_revision: int, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("sequence", sequence_id)
        if head is None:
            raise EngineeringError("SEQUENCE_REFERENCE_MISSING", "Secuencia inexistente", status_code=404)
        self._authorize(role, "sequence.write")
        if head["status"] in {"aprobado", "archivado", "en_revision"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "La secuencia está congelada o aprobada")
        project = self._project_document(document.get("sequence", {}).get("project_id", ""))
        updated = json.loads(json.dumps(document, ensure_ascii=False))
        updated["record_id"] = sequence_id
        updated["sequence"]["sequence_id"] = sequence_id
        updated["revision"] = expected_revision + 1
        updated["previous_revision"] = expected_revision
        updated["status"] = head["status"]
        updated["sequence"]["status"] = head["status"]
        updated["created_at"] = head["payload"].get("created_at", updated["created_at"])
        updated["created_by"] = head["payload"].get("created_by", actor)
        updated["approved_by"] = None
        updated["approved_at"] = None
        updated["compiled"] = {}
        updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        updated = seal_document(updated)
        validate_sequence(updated)
        if updated["sequence"]["project_id"] != project.get("record_id"):
            raise EngineeringError("SEQUENCE_PROJECT_MISMATCH", "La secuencia no pertenece al proyecto", path="/sequence/project_id")
        return self._artifact_view(self.store.save("sequence", updated, expected_revision, actor))

    def sequence_status(self, sequence_id: str, target: str, *, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("sequence", sequence_id)
        if head is None:
            raise EngineeringError("SEQUENCE_REFERENCE_MISSING", "Secuencia inexistente", status_code=404)
        required = "sequence.approve" if target in {"aprobado", "archivado", "obsoleto"} else "sequence.review"
        self._authorize(role, required)
        updated = apply_status(head["payload"], target, actor)
        updated["sequence"]["status"] = target
        updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        updated = seal_document(updated)
        record = self.store.status("sequence", sequence_id, updated, actor, f"status:{target}")
        if target == "aprobado":
            self.compile_sequence_document(sequence_id, role=role, actor=actor)
        return self._artifact_view(record)

    def compile_sequence_document(self, sequence_id: str, *, role: str, actor: str) -> dict[str, Any]:
        record = self.store.get("sequence", sequence_id)
        if record is None:
            raise EngineeringError("SEQUENCE_REFERENCE_MISSING", "Secuencia inexistente", status_code=404)
        self._authorize(role, "sequence.write")
        compiled, artifact = compile_sequence(record["payload"])
        revision = record["revision"]
        record_id = f"{sequence_id}:r{revision}"
        stored = {
            "record_id": record_id,
            "sequence_id": sequence_id,
            "sequence_revision": revision,
            "compiled": compiled,
            "artifact": artifact,
            "sha256": compiled["sha256"],
        }
        if self.store.get("sequence_compiled", record_id) is None:
            self.store.create("sequence_compiled", {**stored, "revision": 1, "status": "validado", "created_at": now_iso(), "created_by": actor, "provenance": {}}, actor)
        return {"sequence_id": sequence_id, "revision": revision, "compiled": compiled, "artifact": artifact}

    def _compiled_for(self, sequence_id: str, revision: int) -> dict[str, Any]:
        record = self.store.get("sequence_compiled", f"{sequence_id}:r{revision}")
        if record is None:
            raise EngineeringError("SEQUENCE_ARTIFACT_MISMATCH", "Artefacto compilado inexistente", status_code=409)
        payload = record["payload"]
        artifact = payload.get("artifact", {})
        digest = hashlib.sha256(canonical_json({key: value for key, value in artifact.items() if key != "sha256"}).encode()).hexdigest()
        if f"sha256:{digest}" != payload.get("compiled", {}).get("sha256"):
            raise EngineeringError("SEQUENCE_ARTIFACT_MISMATCH", "El artefacto no coincide con su hash", status_code=409)
        return payload

    def start_sequence(self, sequence_id: str, *, actor: str, role: str) -> dict[str, Any]:
        record = self.store.get("sequence", sequence_id)
        if record is None:
            raise EngineeringError("SEQUENCE_REFERENCE_MISSING", "Secuencia inexistente", status_code=404)
        self._authorize(role, "sequence.execute")
        if record["status"] != "aprobado":
            raise EngineeringError("SEQUENCE_NOT_APPROVED", "La secuencia debe estar aprobada", status_code=409)
        core = self._core_runtime()
        if core is not None and getattr(core, "sfc_running", lambda: False)():
            raise EngineeringError("SEQUENCE_L2_ACTIVE", "El runtime L2 está ejecutando; deténgalo antes de usar L3", status_code=409)
        if self.runtime is not None:
            state = self.runtime.state()
            if state.get("protections_clear") is False:
                raise EngineeringError("SEQUENCE_PROTECTION_BYPASS", "B15 no está libre; no se inicia la secuencia", status_code=409)
        payload = self._compiled_for(sequence_id, record["revision"])
        run_id = f"run-{sequence_id}-{len(self._runtimes()) + 1}"
        runtime = SequenceRuntime(payload["artifact"], run_id=run_id)
        self._runtimes()[run_id] = runtime
        self._l3_sequence_ids[run_id] = sequence_id
        return {"run_id": run_id, "status": "listo", "active_steps": sorted(runtime.active), "artifact_sha256": payload["compiled"]["sha256"], "scan_period_ms": runtime.timing["scan_period_ms"], "watchdog_ms": runtime.timing["watchdog_ms"]}

    def scan_sequence(self, run_id: str, payload: dict[str, Any], *, role: str) -> dict[str, Any]:
        runtime = self._runtimes().get(run_id)
        if runtime is None:
            raise EngineeringError("SEQUENCE_RUN_MISSING", "Ejecución inexistente", status_code=404)
        self._authorize(role, "sequence.execute")
        protection_trip = bool(payload.get("protection_trip", False))
        protection_source = "caller"
        if self.runtime is not None:
            state = self.runtime.state()
            actual_trip = (
                state.get("protections_clear") is False
                or state.get("state") in {"FAULT", "ESTOP", "EMERGENCY_STOP"}
            )
            if actual_trip:
                protection_trip = True
                protection_source = "B15"
        result = runtime.scan(
            payload.get("inputs", {}), int(payload.get("now_ms", 0)),
            protection_trip=protection_trip,
            command_channel_enabled=bool(payload.get("command_channel_enabled", True)),
        )
        result["protection_source"] = protection_source
        self._forward_sequence_diagnostics(run_id, result)
        return result

    def _core_runtime(self) -> Any | None:
        if self.runtime is None:
            return None
        return getattr(self.runtime, "runtime", None)

    def _forward_sequence_diagnostics(self, run_id: str, result: dict[str, Any]) -> None:
        """Decoupled B45 -> B18 transfer.

        B45 only publishes events and alarms; B18 owns lifecycle,
        acknowledgment and persistence. No control or protection state is
        written by this bridge.
        """
        core = self._core_runtime()
        if core is None or not hasattr(core, "record_external_alarm"):
            result["b18"] = {"status": "no_disponible", "alarms": [], "events": []}
            return
        correlation = f"b45:{run_id}"
        event_ids: list[str] = []
        for transition in result.get("transitions", []):
            event_ids.append(core.record_external_event(
                "B45_TRANSITION", str(transition), correlation, f"run={run_id}"
            ))
        alarm_ids = self._sequence_alarms.setdefault(run_id, [])
        for reason in result.get("alarms", []):
            alarm_id = core.record_external_alarm(
                f"B45_{str(reason).upper()}", f"sequence {reason}", correlation, "trip"
            )
            if alarm_id and alarm_id not in alarm_ids:
                alarm_ids.append(alarm_id)
        result["b18"] = {
            "status": "registrado",
            "correlation": correlation,
            "alarms": list(alarm_ids),
            "events": event_ids,
        }

    # ---- B45 L2: native SFC runtime -------------------------------------
    def start_sequence_l2(self, sequence_id: str, *, actor: str, role: str) -> dict[str, Any]:
        record = self.store.get("sequence", sequence_id)
        if record is None:
            raise EngineeringError("SEQUENCE_REFERENCE_MISSING", "Secuencia inexistente", status_code=404)
        self._authorize(role, "sequence.execute")
        if record["status"] != "aprobado":
            raise EngineeringError("SEQUENCE_NOT_APPROVED", "La secuencia debe estar aprobada", status_code=409)
        if any(runtime.status not in {"detenido", "seguro"} for runtime in self._runtimes().values()):
            raise EngineeringError("SEQUENCE_L3_ACTIVE", "El runtime L3 está ejecutando; deténgalo antes de usar L2", status_code=409)
        core = self._core_runtime()
        if core is None or not hasattr(core, "sfc_load"):
            raise EngineeringError("SEQUENCE_L2_UNAVAILABLE", "Runtime L2 no disponible", status_code=503)
        if getattr(core, "sfc_running", lambda: False)():
            raise EngineeringError("SEQUENCE_L2_ACTIVE", "Ya existe una secuencia L2 en ejecución", status_code=409)
        if self._l2_run is not None:
            raise EngineeringError("SEQUENCE_L2_ACTIVE", "Ya existe una secuencia L2 en ejecución", status_code=409)
        payload = self._compiled_for(sequence_id, record["revision"])
        artifact = payload.get("artifact", {})
        run_id = f"l2-{sequence_id}-{len(self.store.list('sequence_execution')) + 1}"
        try:
            plan = build_native_plan(artifact, run_id=run_id, sequence_id=sequence_id)
        except EngineeringError:
            raise
        if self.runtime is not None:
            state = self.runtime.state()
            if state.get("protections_clear") is False:
                raise EngineeringError("SEQUENCE_L2_START_BLOCKED", "B15 no está libre; no se inicia L2", status_code=409)
        with self.runtime.lock:
            if core.sfc_loaded() and not core.sfc_running():
                core.sfc_unload()
            if not core.sfc_load(plan):
                raise EngineeringError("SEQUENCE_L2_LOAD_FAILED", "El núcleo rechazó el plan SFC nativo", status_code=422)
            if not core.sfc_start():
                core.sfc_unload()
                raise EngineeringError("SEQUENCE_L2_START_BLOCKED", "El núcleo no habilitó la ejecución L2", status_code=409)
            snapshot = core.sfc_snapshot()
        self._l2_run = {
            "run_id": run_id, "sequence_id": sequence_id,
            "artifact_sha256": artifact.get("sha256", ""),
            "sequence_revision": record["revision"],
            "actor": actor, "started_at": now_iso(), "engine": "l2",
        }
        return {
            "run_id": run_id, "sequence_id": sequence_id, "engine": "l2",
            "artifact_sha256": artifact.get("sha256", ""),
            "snapshot": snapshot,
            "plan": {
                "steps": len(plan["steps"]), "transitions": len(plan["transitions"]),
                "actions": len(plan["actions"]), "nodes": len(plan["nodes"]),
            },
        }

    def _require_l2_run(self, run_id: str) -> dict[str, Any]:
        if self._l2_run is None or self._l2_run.get("run_id") != run_id:
            raise EngineeringError("SEQUENCE_L2_RUN_MISSING", "Ejecución L2 inexistente", status_code=404)
        return self._l2_run

    def _apply_l2_inputs(self, core: Any, inputs: dict[str, Any]) -> None:
        for name, item in inputs.items():
            if isinstance(item, dict):
                value = item.get("value")
                valid = bool(item.get("valid", True))
            else:
                value = item
                valid = True
            if not valid:
                core.sfc_set_input_invalid(name)
            elif isinstance(value, bool):
                core.sfc_set_input_bool(name, value)
            elif isinstance(value, (int, float)):
                core.sfc_set_input_number(name, float(value))
            elif isinstance(value, str):
                core.sfc_set_input_text(name, value)
            else:
                core.sfc_set_input_invalid(name)

    def advance_sequence_l2(self, run_id: str, payload: dict[str, Any], *, role: str) -> dict[str, Any]:
        self._authorize(role, "sequence.execute")
        self._require_l2_run(run_id)
        core = self._core_runtime()
        if core is None:
            raise EngineeringError("SEQUENCE_L2_UNAVAILABLE", "Runtime L2 no disponible", status_code=503)
        milliseconds = int(payload.get("milliseconds", 1))
        if milliseconds < 1 or milliseconds > 10_000:
            raise EngineeringError("SEQUENCE_L2_ADVANCE_INVALID", "Avance L2 fuera de rango", status_code=422)
        with self.runtime.lock:
            self._apply_l2_inputs(core, payload.get("inputs", {}))
            self.runtime.advance(milliseconds)
            snapshot = core.sfc_snapshot()
        return {"run_id": run_id, "engine": "l2", "snapshot": snapshot}

    def sequence_l2_status(self, run_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "sequence.execute")
        self._require_l2_run(run_id)
        core = self._core_runtime()
        if core is None:
            raise EngineeringError("SEQUENCE_L2_UNAVAILABLE", "Runtime L2 no disponible", status_code=503)
        with self.runtime.lock:
            snapshot = core.sfc_snapshot()
            history = core.sfc_history(256)
        return {"run_id": run_id, "engine": "l2", "snapshot": snapshot, "history": history}

    def sequence_l2_history(self, run_id: str, *, role: str, limit: int = 256) -> dict[str, Any]:
        self._authorize(role, "sequence.execute")
        if self._l2_run is None or self._l2_run.get("run_id") != run_id:
            stored = self.store.get("sequence_execution", run_id)
            if stored is None or stored["payload"].get("engine") != "l2":
                raise EngineeringError("SEQUENCE_L2_RUN_MISSING", "Ejecución L2 inexistente", status_code=404)
            return {"run_id": run_id, "engine": "l2", "history": stored["payload"].get("history", [])[-limit:]}
        core = self._core_runtime()
        with self.runtime.lock:
            history = core.sfc_history(limit)
        return {"run_id": run_id, "engine": "l2", "history": history}

    def _persist_l2_execution(self, run_id: str, *, status: str, actor: str) -> dict[str, Any]:
        core = self._core_runtime()
        with self.runtime.lock:
            snapshot = core.sfc_snapshot()
            history = core.sfc_history(256)
        metadata = dict(self._l2_run or {})
        metadata.update({
            "run_id": run_id, "engine": "l2", "status": status,
            "scans": snapshot.get("scan_count", 0),
            "transitions": snapshot.get("transitions_total", 0),
            "safe_reason": snapshot.get("safe_reason", ""),
            "outputs": snapshot.get("outputs", []),
            "artifact_sha256": snapshot.get("artifact_sha256", ""),
            "history": history,
            "closed_at": now_iso(), "closed_by": actor,
        })
        record = {
            "record_id": run_id, "revision": 1, "status": status,
            "created_at": metadata.get("started_at", now_iso()), "created_by": actor,
            "provenance": {"engine": "l2", "origin": "l2-core"},
            "engine": "l2", "sequence_id": metadata.get("sequence_id", ""),
            "artifact_sha256": metadata.get("artifact_sha256", ""),
            "scans": metadata["scans"], "transitions": metadata["transitions"],
            "history": history, "snapshot": snapshot,
        }
        existing = self.store.get("sequence_execution", run_id)
        if existing is None:
            self.store.create("sequence_execution", record, actor)
        else:
            record["revision"] = existing["revision"] + 1
            self.store.save("sequence_execution", record, existing["revision"], actor)
        self._l2_run = None
        return {"run_id": run_id, "engine": "l2", "status": status,
                "snapshot": snapshot, "history_count": len(history)}

    def stop_sequence_l2(self, run_id: str, *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "sequence.execute")
        self._require_l2_run(run_id)
        core = self._core_runtime()
        with self.runtime.lock:
            stopped = bool(core.sfc_stop()) if core is not None else False
        result = self._persist_l2_execution(run_id, status="detenido", actor=actor)
        result["stopped"] = stopped
        return result

    def abort_sequence_l2(self, run_id: str, *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "sequence.execute")
        self._require_l2_run(run_id)
        core = self._core_runtime()
        with self.runtime.lock:
            aborted = bool(core.sfc_abort()) if core is not None else False
        result = self._persist_l2_execution(run_id, status="abortado", actor=actor)
        result["aborted"] = aborted
        return result

    def stop_sequence(self, run_id: str, *, actor: str, role: str) -> dict[str, Any]:
        runtime = self._runtimes().get(run_id)
        if runtime is None:
            raise EngineeringError("SEQUENCE_RUN_MISSING", "Ejecución inexistente", status_code=404)
        self._authorize(role, "sequence.execute")
        result = runtime.stop()
        core = self._core_runtime()
        resolved: list[str] = []
        if core is not None and hasattr(core, "resolve_external_alarm"):
            for alarm_id in self._sequence_alarms.pop(run_id, []):
                if core.resolve_external_alarm(alarm_id, "sequence stopped"):
                    resolved.append(alarm_id)
        result["b18"] = {"resolved": resolved}
        execution = {
            "record_id": run_id,
            "revision": 1,
            "status": "detenido",
            "created_at": now_iso(),
            "created_by": actor,
            "provenance": {},
            "sequence_id": self._l3_sequence_ids.get(run_id, runtime.artifact.get("source_hash", "")),
            "artifact_sha256": runtime.artifact.get("sha256", ""),
            "engine": "l3",
            "scans": len(runtime.history),
            "trace": runtime.history[-1000:],
        }
        if self.store.get("sequence_execution", run_id) is None:
            self.store.create("sequence_execution", execution, actor)
        return {**result, "scans": len(runtime.history), "execution_id": run_id}

    def sequence_executions(self, sequence_id: str | None = None, *, role: str, limit: int = 50) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        rows = self.store.list("sequence_execution")
        result = []
        for row in rows:
            payload = row["payload"]
            if sequence_id is not None and payload.get("sequence_id") != sequence_id:
                continue
            result.append({
                "run_id": row["record_id"], "status": row["status"],
                "scans": payload.get("scans", 0), "engine": payload.get("engine", "l3"),
                "sequence_id": payload.get("sequence_id", ""),
                "artifact_sha256": payload.get("artifact_sha256", ""),
                "created_at": row["created_at"],
            })
        return result[:limit]

    # ---- B46: puesta en marcha virtual ----------------------------------
    def preview_commissioning(self, payload: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "commissioning.run")
        project = self._project_document(payload.get("protocol", {}).get("project_id", ""))
        document = new_protocol_document(
            protocol=payload.get("protocol", {}), preconditions=payload.get("preconditions", []),
            cases=payload.get("cases", []), actor=actor,
        )
        validate_protocol(document)
        if document["protocol"]["project_id"] != project.get("record_id"):
            raise EngineeringError("COMMISSIONING_CASE_INVALID", "El protocolo no pertenece al proyecto", path="/protocol/project_id")
        return self._artifact_view({"record_id": document["record_id"], "revision": 1, "digest": document["integrity"]["digest"], "content_hash": document["content_hash"], "status": document["status"], "actor": actor, "created_at": document["created_at"], "payload": document})

    def create_commissioning(self, payload: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "commissioning.run")
        project = self._project_document(payload.get("protocol", {}).get("project_id", ""))
        document = new_protocol_document(
            protocol=payload.get("protocol", {}), preconditions=payload.get("preconditions", []),
            cases=payload.get("cases", []), actor=actor,
        )
        validate_protocol(document)
        if document["protocol"]["project_id"] != project.get("record_id"):
            raise EngineeringError("COMMISSIONING_CASE_INVALID", "El protocolo no pertenece al proyecto", path="/protocol/project_id")
        if self.store.get("commissioning", document["record_id"]) is not None:
            raise EngineeringConflict("COMMISSIONING_REFERENCE_DUPLICATE", "El protocolo ya existe")
        return self._artifact_view(self.store.create("commissioning", document, actor))

    def list_commissioning(self, *, role: str, project_id: str | None = None) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        return [self._artifact_view(record, include_payload=False) for record in self.store.list("commissioning") if project_id is None or record["payload"].get("protocol", {}).get("project_id") == project_id]

    def get_commissioning(self, protocol_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        record = self.store.get("commissioning", protocol_id)
        if record is None:
            raise EngineeringError("COMMISSIONING_REFERENCE_MISSING", "Protocolo inexistente", status_code=404)
        return self._artifact_view(record)

    def save_commissioning(self, protocol_id: str, document: dict[str, Any], *, expected_revision: int, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("commissioning", protocol_id)
        if head is None:
            raise EngineeringError("COMMISSIONING_REFERENCE_MISSING", "Protocolo inexistente", status_code=404)
        self._authorize(role, "commissioning.run")
        if head["status"] in {"aprobado", "archivado", "en_revision"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "El protocolo está congelado o aprobado")
        project = self._project_document(document.get("protocol", {}).get("project_id", ""))
        updated = json.loads(json.dumps(document, ensure_ascii=False))
        updated["record_id"] = protocol_id
        updated["protocol"]["protocol_id"] = protocol_id
        updated["protocol"]["mode"] = "virtual"
        updated["protocol"]["safety"] = "sin_energizacion"
        updated["revision"] = expected_revision + 1
        updated["previous_revision"] = expected_revision
        updated["status"] = head["status"]
        updated["protocol"]["status"] = head["status"]
        updated["created_at"] = head["payload"].get("created_at", updated["created_at"])
        updated["created_by"] = head["payload"].get("created_by", actor)
        updated["approved_by"] = None
        updated["approved_at"] = None
        updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        updated = seal_document(updated)
        validate_protocol(updated)
        if updated["protocol"]["project_id"] != project.get("record_id"):
            raise EngineeringError("COMMISSIONING_CASE_INVALID", "El protocolo no pertenece al proyecto", path="/protocol/project_id")
        return self._artifact_view(self.store.save("commissioning", updated, expected_revision, actor))

    def commissioning_status(self, protocol_id: str, target: str, *, actor: str, role: str) -> dict[str, Any]:
        head = self.store.get("commissioning", protocol_id)
        if head is None:
            raise EngineeringError("COMMISSIONING_REFERENCE_MISSING", "Protocolo inexistente", status_code=404)
        required = "commissioning.approve" if target in {"aprobado", "archivado", "obsoleto"} else "commissioning.run"
        self._authorize(role, required)
        updated = apply_status(head["payload"], target, actor)
        updated["protocol"]["status"] = target
        updated["integrity"] = {"algorithm": "SHA-256", "digest": ""}
        updated = seal_document(updated)
        return self._artifact_view(self.store.status("commissioning", protocol_id, updated, actor, f"status:{target}"))

    def _preconditions(self, document: dict[str, Any]) -> dict[str, bool]:
        result: dict[str, bool] = {}
        for index, item in enumerate(document.get("preconditions", [])):
            if item.get("kind") == "project":
                result[f"precondition-{index}"] = self.store.get("project", item.get("record_id", document["protocol"]["project_id"])) is not None
            else:
                record = self.store.get(item.get("record_type", ""), item.get("record_id", ""))
                result[f"precondition-{index}"] = record is not None and record.get("status") == "aprobado"
        return result

    def run_commissioning(self, protocol_id: str, *, seed: int, actor: str, role: str) -> dict[str, Any]:
        record = self.store.get("commissioning", protocol_id)
        if record is None:
            raise EngineeringError("COMMISSIONING_REFERENCE_MISSING", "Protocolo inexistente", status_code=404)
        self._authorize(role, "commissioning.run")
        if record["status"] != "aprobado":
            raise EngineeringError("COMMISSIONING_CASE_INVALID", "El protocolo debe estar aprobado", status_code=409)
        if record["payload"]["protocol"]["mode"] != "virtual":
            raise EngineeringError("COMMISSIONING_PHYSICAL_UNAUTHORIZED", "Ejecución física no autorizada", status_code=403)
        run_id = f"run-{protocol_id}-{len(self.store.list('commissioning_run')) + 1}"
        preconditions = self._preconditions(record["payload"])
        execution = execute_protocol(record["payload"], seed=seed, precondition_status=preconditions, run_id=run_id)
        execution["created_at"] = now_iso()
        execution["created_by"] = actor
        execution["provenance"] = {"origin": "virtual", "tool": "controlcore.b46/1", "source_refs": []}
        execution["record_id"] = run_id
        execution["revision"] = 1
        execution["status"] = execution["verdict"]["status"]
        self.store.create("commissioning_run", execution, actor)
        for evidence in execution.get("evidence", []):
            if self.store.get("commissioning_evidence", evidence["evidence_id"]) is None:
                self.store.create("commissioning_evidence", {
                    "record_id": evidence["evidence_id"], "revision": 1, "status": "inmutable",
                    "created_at": evidence["captured_at"], "created_by": actor, "provenance": {},
                    "evidence": evidence, "run_id": run_id,
                }, actor)
        return execution

    def list_commissioning_runs(self, protocol_id: str | None = None, *, role: str, limit: int = 50) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        rows = self.store.list("commissioning_run")[:limit]
        return [{"run_id": row["record_id"], "status": row["status"], "seed": row["payload"].get("seed"), "coverage": row["payload"].get("coverage"), "created_at": row["created_at"]} for row in rows if protocol_id is None or row["payload"].get("protocol_id") == protocol_id]

    def get_commissioning_run(self, run_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        row = self.store.get("commissioning_run", run_id)
        if row is None:
            raise EngineeringError("COMMISSIONING_REFERENCE_MISSING", "Ejecución inexistente", status_code=404)
        return row["payload"]

    def commissioning_traceability(self, protocol_id: str, *, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        protocol = self.store.get("commissioning", protocol_id)
        if protocol is None:
            raise EngineeringError("COMMISSIONING_REFERENCE_MISSING", "Protocolo inexistente", status_code=404)
        runs = self.list_commissioning_runs(protocol_id, role=role, limit=100)
        return {
            "protocol_id": protocol_id,
            "revision": protocol["revision"],
            "cases": [case["case_id"] for case in protocol["payload"].get("cases", [])],
            "runs": runs,
            "latest_verdict": runs[0]["status"] if runs else None,
        }

    def commissioning_report(self, run_id: str, *, actor: str, role: str) -> dict[str, Any]:
        self._authorize(role, "project.read")
        row = self.store.get("commissioning_run", run_id)
        if row is None:
            raise EngineeringError("COMMISSIONING_REFERENCE_MISSING", "Ejecución inexistente", status_code=404)
        run = row["payload"]
        from report_contract import (
            content_hash as report_hash,
            normalize_template,
            report_identity,
            validate_report,
        )
        from datetime import datetime, timezone
        now = datetime.now(timezone.utc).isoformat()
        start = run.get("started_at", now)
        end = run.get("ended_at", now)
        template = normalize_template("ingenieria")
        scope = {"installation_id": run.get("installation_id", "virtual")}
        period = {"start": start, "end": end, "timezone": "UTC", "semi_open": True, "granularity": "none", "dst_fold": None}
        options = {"include_simulated": True}
        metrics = [
            {"metric_id": "commissioning_cases", "label": "Casos", "magnitude": "count", "value": str(run["coverage"]["total"]), "unit": "1", "aggregation": "count", "coverage": "1", "quality": "valida", "data_mode": "simulado", "sources": [{"kind": "commissioning", "ref": "B46"}]},
            {"metric_id": "commissioning_pass", "label": "Casos conformes", "magnitude": "count", "value": str(run["coverage"]["pass"]), "unit": "1", "aggregation": "count", "coverage": "1", "quality": "valida", "data_mode": "simulado", "sources": [{"kind": "commissioning", "ref": "B46"}]},
        ]
        section = {
            "section_id": "b46-commissioning", "family": "R-SIM-01", "title": "Puesta en marcha virtual",
            "status": "completo" if run["verdict"]["status"] == "pass" else "parcial",
            "period": period, "scope": scope, "metrics": metrics,
            "quality": "valida", "provenance": {"sources": ["B46"], "data_modes": ["simulado"]},
        }
        document = {
            "schema_version": "controlcore.report/1", "report_id": "", "revision": 1,
            "content_hash": "", "generated_at": now,
            "generator": {"name": "ControlCore", "version": "0.46.0"},
            "template": template, "families": ["R-SIM-01"], "scope": scope, "period": period, "options": options,
            "summary": {
                "status": section["status"], "metrics": metrics, "findings_count": 0,
                "coverage": "1", "data_modes": {"fisico": 0, "simulado": 1, "desconocido": 0},
            },
            "sections": [section], "data_quality": {"status": "valida"},
            "provenance": {"run_id": run_id, "seed": run.get("seed"), "evidence": len(run.get("evidence", []))},
            "limitations": ["Resultados de simulación; no acreditan aptitud industrial ni validación física."],
        }
        document["report_id"] = report_identity(
            families=document["families"], scope=scope,
            period={key: period[key] for key in ("start", "end", "timezone", "semi_open", "granularity", "dst_fold")},
            options=options, template_ref=f"{template['template_id']}@{template['version']}",
        )
        document["content_hash"] = report_hash(document)
        validate_report(document)
        saved = None
        if self.runtime is not None and getattr(self.runtime, "history_store", None) is not None:
            saved = self.runtime.history_store.save_report(document, actor=actor, reason="B46 commissioning")
        return {"report": document, "saved": saved}

    def engineering_report_types(self) -> list[dict[str, Any]]:
        from report_engine import engineering_report_catalog
        return engineering_report_catalog()

    def _engineering_commissioning_runs(self, artifacts: list[dict[str, Any]]) -> list[dict[str, Any]]:
        protocol_ids = {item["record_id"] for item in artifacts if item.get("record_type") == "commissioning"}
        return [
            row["payload"] for row in self.store.list("commissioning_run")
            if row["payload"].get("protocol_id") in protocol_ids
        ]

    def _build_engineering_report(
        self, project_id: str, *, report_type: str, asset_id: str | None, actor: str, role: str
    ) -> dict[str, Any]:
        self._authorize(role, "project.read")
        head = self._require(project_id)
        artifacts = self._project_artifacts(project_id)
        spatial_document = None
        spatial_catalog = None
        for installation in head["payload"].get("installations", []):
            spatial_id = installation.get("spatial_id")
            if spatial_id and self.runtime is not None and getattr(self.runtime, "spatial_available", False):
                try:
                    record = self.runtime.spatial_get(spatial_id)
                except Exception:
                    record = None
                if record:
                    spatial_document = record.get("document")
                    spatial_catalog = record.get("catalog")
                    break
        from report_engine import build_engineering_report
        document = build_engineering_report(
            project=head["payload"], artifacts=artifacts, report_type=report_type,
            commissioning_runs=self._engineering_commissioning_runs(artifacts),
            asset_id=asset_id, spatial_document=spatial_document, spatial_catalog=spatial_catalog, actor=actor,
        )
        return {"report": document, "saved": None}

    def engineering_report_preview(
        self, project_id: str, *, report_type: str = "consolidated", asset_id: str | None = None,
        actor: str, role: str,
    ) -> dict[str, Any]:
        return self._build_engineering_report(
            project_id, report_type=report_type, asset_id=asset_id, actor=actor, role=role
        )

    def engineering_report(
        self, project_id: str, *, actor: str, role: str, report_type: str = "consolidated",
        asset_id: str | None = None,
    ) -> dict[str, Any]:
        result = self._build_engineering_report(
            project_id, report_type=report_type, asset_id=asset_id, actor=actor, role=role
        )
        document = result["report"]
        saved = None
        if self.runtime is not None and getattr(self.runtime, "history_store", None) is not None:
            saved = self.runtime.history_store.save_report(
                document, actor=actor, reason=f"B41–B46 engineering report {report_type}"
            )
        return {"report": document, "saved": saved, "report_type": report_type}

    def engineering_reports_list(
        self, project_id: str, *, role: str, report_type: str | None = None, limit: int = 50
    ) -> list[dict[str, Any]]:
        self._authorize(role, "project.read")
        head = self._require(project_id)
        installations = head["payload"].get("installations") or []
        if self.runtime is None or getattr(self.runtime, "history_store", None) is None:
            return []
        result: list[dict[str, Any]] = []
        for installation in installations:
            for item in self.runtime.history_store.list_reports(installation["installation_id"], limit=limit):
                document = item.get("document") or item.get("payload") or {}
                provenance = document.get("provenance", {})
                selected_type = document.get("options", {}).get("engineering_report_type")
                if provenance.get("project_id") != project_id:
                    continue
                if report_type and selected_type != report_type:
                    continue
                result.append({
                    "report_id": item.get("report_id"),
                    "revision": int(item.get("revision", 1)),
                    "report_type": selected_type,
                    "title": document.get("summary", {}).get("metrics", [{}])[0].get("label", "Informe"),
                    "generated_at": document.get("generated_at"),
                    "content_hash": item.get("content_hash") or document.get("content_hash"),
                    "saved_at": item.get("saved_at") or item.get("created_at"),
                })
        result.sort(key=lambda item: str(item.get("saved_at") or ""), reverse=True)
        return result[:limit]

    def engineering_report_get(
        self, project_id: str, report_id: str, *, revision: int = 1, role: str
    ) -> dict[str, Any]:
        self._authorize(role, "project.read")
        self._require(project_id)
        record = None
        if self.runtime is not None and getattr(self.runtime, "history_store", None) is not None:
            record = self.runtime.history_store.get_report(report_id, revision)
        if record is None:
            raise EngineeringError("REPORT_NOT_FOUND", "Informe inexistente", status_code=404)
        record = dict(record)
        record["document"] = record.get("document") or record.get("payload") or {}
        document = record["document"]
        if document.get("provenance", {}).get("project_id") != project_id:
            raise EngineeringError("REPORT_NOT_FOUND", "El informe no pertenece al proyecto", status_code=404)
        return record

    def engineering_report_export(
        self, project_id: str, fmt: str, *, actor: str, role: str, report_type: str = "consolidated",
        asset_id: str | None = None,
    ) -> tuple[bytes, str, str, dict[str, Any]]:
        report = self.engineering_report(
            project_id, actor=actor, role=role, report_type=report_type, asset_id=asset_id
        )["report"]
        return self._export_report_document(report, fmt, actor=actor)

    def engineering_report_export_stored(
        self, project_id: str, report_id: str, fmt: str, *, revision: int = 1, actor: str, role: str
    ) -> tuple[bytes, str, str, dict[str, Any]]:
        record = self.engineering_report_get(project_id, report_id, revision=revision, role=role)
        return self._export_report_document(record["document"], fmt, actor=actor)

    def _export_report_document(
        self, report: dict[str, Any], fmt: str, *, actor: str
    ) -> tuple[bytes, str, str, dict[str, Any]]:
        from report_export import export_bytes
        data, media, filename, manifest = export_bytes(report, fmt)
        if self.runtime is not None and getattr(self.runtime, "history_store", None) is not None:
            self.runtime.history_store.save_export(manifest, actor=actor)
        return data, media, filename, manifest

    def _project_artifacts(self, project_id: str) -> list[dict[str, Any]]:
        result = []
        for record_type in ("sizing", "application", "tuning", "sequence", "commissioning"):
            for record in self.store.list(record_type):
                payload = record.get("payload", {})
                block = payload.get("study") or payload.get("application") or payload.get("sequence") or payload.get("protocol") or {}
                if block.get("project_id") == project_id:
                    result.append(record)
        return result

    def _view(self, record: dict[str, Any], *, include_payload: bool = True) -> dict[str, Any]:
        payload = record["payload"]
        view = {
            "project_id": record["record_id"],
            "revision": record["revision"],
            "digest": record["digest"],
            "content_hash": record["content_hash"],
            "status": record["status"],
            "code": payload.get("project", {}).get("code", ""),
            "name": payload.get("project", {}).get("name", ""),
            "created_by": record["actor"],
            "created_at": record["created_at"],
            "updated_at": record["created_at"],
        }
        if include_payload:
            view["document"] = payload
            try:
                view["warnings"] = validate_project(payload)["warnings"]
            except EngineeringError:
                view["warnings"] = ["validación no disponible"]
        return view

    def project_options(self) -> dict[str, Any]:
        return {"capabilities": sorted(ROLE_CAPABILITIES["admin"]), "catalog": B22_CATALOG}


def timed(operation):
    start = time.perf_counter()
    value = operation()
    return value, time.perf_counter() - start
