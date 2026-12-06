"""Engineering service boundary (Phase IX).

The service owns validation, authorization, revisioning, bundles and evidence.
It does not write commands or controller configuration: artifacts are published
and consumed by the authorized B17/B45 paths.
"""

from __future__ import annotations

import json
import time
from typing import Any

from engineering_contract import (
    B22_CATALOG,
    EngineeringConflict,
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


class EngineeringService:
    def __init__(self, runtime_service: Any | None = None) -> None:
        self.runtime = runtime_service
        self.store = InMemoryEngineeringStore()
        self.persistent = False
        self.last_error = ""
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

    def rollback(self, project_id: str, target_revision: int, *, actor: str, role: str) -> dict[str, Any]:
        head = self._require(project_id)
        self._authorize(role, "project.write", head["payload"], actor)
        if head["status"] in {"en_revision", "archivado"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "No se revierte una revisión congelada o archivada")
        target = self.store.get_revision("project", project_id, target_revision)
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
        record = self.store.branch("project", project_id, payload, actor)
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
        return {"valid": self.store.verify_audit(), "entries": len(self.store.audit_entries(limit=1000))}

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
        for artifact in artifacts:
            record_type = artifact.get("record_type", "")
            payload = artifact.get("payload")
            if record_type and isinstance(payload, dict) and self.store.get(record_type, payload.get("record_id", "")) is None:
                self.store.create(record_type, payload, actor)
        return self._view(record)

    def add_document(self, project_id: str, document: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        head = self._require(project_id)
        self._authorize(role, "project.write", head["payload"], actor)
        payload = json.loads(json.dumps(head["payload"], ensure_ascii=False))
        docs = [item for item in payload.get("documents", []) if item.get("document_id") != document.get("document_id")]
        docs.append(document)
        payload["documents"] = docs
        return self.save_project(project_id, payload, expected_revision=head["revision"], actor=actor, role=role)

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
        updated["revision"] = expected_revision + 1
        updated["previous_revision"] = expected_revision
        updated["status"] = head["status"]
        updated["study"]["status"] = head["status"]
        updated["created_at"] = head["payload"].get("created_at", updated["created_at"])
        updated["created_by"] = head["payload"].get("created_by", actor)
        updated["approved_by"] = None
        updated["approved_at"] = None
        updated = seal_document(updated)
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

    def simulate_application(self, application_id: str, *, steps: int, dt_s: str, motor_torque_nm: str | None, role: str) -> dict[str, Any]:
        record = self.store.get("application", application_id)
        if record is None:
            raise EngineeringError("APPLICATION_REFERENCE_MISSING", "Aplicación inexistente", status_code=404)
        self._authorize(role, "project.read")
        return application_simulate(record["payload"], steps=steps, dt_s=dt_s, motor_torque_nm=motor_torque_nm)

    def _project_artifacts(self, project_id: str) -> list[dict[str, Any]]:
        result = []
        for record_type in ("sizing", "application", "tuning", "sequence", "commissioning"):
            for record in self.store.list(record_type):
                payload = record.get("payload", {})
                block = payload.get("study") or payload.get("application") or payload.get("protocol") or {}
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
