"""Permanent portfolio installation and execution over real ControlCore engines."""

from __future__ import annotations

import copy
from contextlib import contextmanager, nullcontext
from datetime import datetime, timezone
from typing import Any
from uuid import uuid4

from engineering_contract import EngineeringError, canonical_json, seal_document, sha256_hex
from engineering_service import EngineeringService
from engineering_store import InMemoryEngineeringStore, PostgresEngineeringStore
from memory_transaction import revision_transaction
from portfolio_definitions import (
    PROJECT_IDS,
    SPECS,
    definition,
    project_document,
)
from spatial_contract import SpatialConflict, require_valid
from spatial_store import InMemorySpatialStore, PostgresSpatialStore


CATALOG_DOC = {"kind": "catalog_component"}


class PortfolioService:
    def __init__(self, engineering: EngineeringService, spatial_store: Any, spatial_service: Any) -> None:
        self.engineering = engineering
        self.spatial_store = spatial_store
        self.spatial_service = spatial_service

    @contextmanager
    def _atomic_stores(self):
        store = self.engineering.store
        spatial = self.spatial_store
        if (
            isinstance(store, PostgresEngineeringStore)
            and isinstance(spatial, PostgresSpatialStore)
            and store.uri == spatial.uri
        ):
            with store.transaction() as connection:
                with spatial.bind_connection(connection):
                    yield
        else:
            yield

    # ---- views ----------------------------------------------------------
    def list(self) -> list[dict[str, Any]]:
        store = self.engineering.store
        spatial = self.spatial_store
        if isinstance(store, PostgresEngineeringStore) and isinstance(spatial, PostgresSpatialStore):
            return self._list_batched(store, spatial)
        result = []
        for code in PROJECT_IDS:
            spec = SPECS[code]
            item = definition(code)
            project_id = item["project_id"]
            head = store.get("project", project_id)
            entry: dict[str, Any] = {
                "code": code, "name": spec["name"], "kind": item["kind"], "project_id": project_id,
                "installed": head is not None,
            }
            if head is None:
                result.append(entry)
                continue
            payload = head["payload"]
            installation = next((row for row in payload.get("installations", []) if row.get("installation_id") == item["installation_id"]), {})
            spatial_id = installation.get("spatial_id", "")
            spatial_record = spatial.get(spatial_id) if spatial_id else None
            application = store.get("application", f"app-{code}")
            sequence = store.get("sequence", f"seq-{code}")
            protocols = [row for row in store.list("commissioning") if row["payload"].get("protocol", {}).get("project_id") == project_id]
            runs = [row for row in store.list("simulation_run") if row["payload"].get("project_id") == project_id]
            entry.update({
                "revision": head["revision"],
                "status": head["status"],
                "spatial_id": spatial_id,
                "spatial_revision": spatial_record["revision"] if spatial_record else None,
                "application_id": application["record_id"] if application else None,
                "sequence_id": sequence["record_id"] if sequence else None,
                "commissioning_ids": sorted(row["record_id"] for row in protocols),
                "simulation_run_id": max(runs, key=lambda row: (row["payload"]["created_at"], row["record_id"]))["record_id"] if runs else None,
                "reference_revision": int((payload.get("provenance") or {}).get("reference_revision", 1)),
            })
            result.append(entry)
        return result

    def _list_batched(self, store, spatial) -> list[dict[str, Any]]:
        records = store.portfolio_records()
        by_type: dict[str, dict[str, dict[str, Any]]] = {}
        for row in records:
            by_type.setdefault(row["record_type"], {})[row["record_id"]] = row
        projects = by_type.get("project", {})
        applications = by_type.get("application", {})
        sequences = by_type.get("sequence", {})
        protocols = list(by_type.get("commissioning", {}).values())
        runs = list(by_type.get("simulation_run", {}).values())
        spatial_ids = []
        for item in (definition(code) for code in PROJECT_IDS):
            project = projects.get(item["project_id"])
            if project:
                installation = next((row for row in project["payload"].get("installations", []) if row.get("installation_id") == item["installation_id"]), {})
                if installation.get("spatial_id"):
                    spatial_ids.append(installation["spatial_id"])
        spatial_map = spatial.get_many(spatial_ids) if hasattr(spatial, "get_many") else {
            spatial_id: spatial.get(spatial_id) for spatial_id in spatial_ids
        }
        result = []
        for code in PROJECT_IDS:
            spec = SPECS[code]
            item = definition(code)
            project_id = item["project_id"]
            head = projects.get(project_id)
            entry: dict[str, Any] = {
                "code": code, "name": spec["name"], "kind": item["kind"], "project_id": project_id,
                "installed": head is not None,
            }
            if head is None:
                result.append(entry)
                continue
            payload = head["payload"]
            installation = next((row for row in payload.get("installations", []) if row.get("installation_id") == item["installation_id"]), {})
            spatial_id = installation.get("spatial_id", "")
            spatial_record = spatial_map.get(spatial_id) if spatial_id else None
            application = applications.get(f"app-{code}")
            sequence = sequences.get(f"seq-{code}")
            project_protocols = [row for row in protocols if row["payload"].get("protocol", {}).get("project_id") == project_id]
            project_runs = [row for row in runs if row["payload"].get("project_id") == project_id]
            entry.update({
                "revision": head["revision"],
                "status": head["status"],
                "spatial_id": spatial_id,
                "spatial_revision": spatial_record["revision"] if spatial_record else None,
                "application_id": application["record_id"] if application else None,
                "sequence_id": sequence["record_id"] if sequence else None,
                "commissioning_ids": sorted(row["record_id"] for row in project_protocols),
                "simulation_run_id": max(project_runs, key=lambda row: (row["payload"]["created_at"], row["record_id"]))["record_id"] if project_runs else None,
                "reference_revision": int((payload.get("provenance") or {}).get("reference_revision", 1)),
            })
            result.append(entry)
        return result

    def get(self, code: str) -> dict[str, Any] | None:
        for entry in self.list():
            if entry["code"] == code:
                return entry
        return None

    # ---- installation ---------------------------------------------------
    def install(self, entries: list[dict[str, Any]], *, actor: str, role: str) -> dict[str, Any]:
        if role not in {"technician", "admin"}:
            raise EngineeringError("PROJECT_PERMISSION_DENIED", "Se requiere rol técnico o administrador", status_code=403)
        results = []
        with self._atomic_stores():
            for entry in entries:
                code = str(entry.get("code") or entry.get("id") or "")
                if code not in PROJECT_IDS:
                    raise EngineeringError("PORTFOLIO_CODE_INVALID", f"Proyecto desconocido '{code}'", path="/projects")
                document = entry.get("document") or {}
                catalog = entry.get("catalog") or {}
                if not document.get("spatial_id"):
                    raise EngineeringError("PORTFOLIO_SPATIAL_MISSING", f"Falta documento espacial para {code}", path="/projects")
                existing = self.engineering.store.get("project", f"prj-{code}")
                if existing is not None:
                    results.append({"code": code, "status": "existing", "revision": existing["revision"]})
                    continue
                results.append(self._install_one(code, document, catalog, actor=actor, role=role))
        return {"projects": results, "installed": [item for item in results if item["status"] == "installed"]}

    def _spatial_record(self, document: dict[str, Any], catalog: dict[str, Any], actor: str) -> dict[str, Any]:
        spatial_id = document["spatial_id"]
        existing = self.spatial_store.get(spatial_id)
        if existing is not None:
            return existing
        sealed = require_valid(document, catalog)
        sealed["revision"] = 1
        return self.spatial_store.create(sealed, catalog, actor)

    def _artifact(self, record_type: str, record_id: str, creator, actor: str, role: str) -> dict[str, Any]:
        existing = self.engineering.store.get(record_type, record_id)
        if existing is not None:
            return existing
        return creator()

    def _approve(self, record_type: str, record_id: str, actor: str) -> None:
        head = self.engineering.store.get(record_type, record_id)
        if head is None:
            return
        if head["status"] == "borrador":
            if record_type == "sequence":
                self.engineering.sequence_status(record_id, "en_revision", actor=actor, role="technician")
                self.engineering.sequence_status(record_id, "aprobado", actor=actor, role="admin")
            elif record_type == "commissioning":
                self.engineering.commissioning_status(record_id, "en_revision", actor=actor, role="technician")
                self.engineering.commissioning_status(record_id, "aprobado", actor=actor, role="admin")

    def _install_one(self, code: str, document: dict[str, Any], catalog: dict[str, Any], *, actor: str, role: str) -> dict[str, Any]:
        item = definition(code)
        spatial = self._spatial_record(document, catalog, actor)
        spatial_id = spatial["payload"]["spatial_id"]
        project_document_value = project_document(code, spatial_id, actor=actor)
        references = {
            "spatial_ids": [spatial_id],
            "configuration_ids": [],
            "scenario_ids": [entry["id"] for entry in item["scenarios"]],
            "catalog_ids": ["b22-motor-dc-gr63x55", "b22-drive-vnh5019", "b22-controller-esp32s3"],
        }
        project = self._artifact(
            "project", item["project_id"],
            lambda: self.engineering.create_project(project_document_value, actor=actor, role=role, references=references),
            actor, role,
        )
        sizing = self._artifact(
            "sizing", f"siz-{code}",
            lambda: self.engineering.create_sizing(item["sizing"]["study"], item["sizing"]["inputs"], actor=actor, role=role),
            actor, role,
        )
        application = self._artifact(
            "application", f"app-{code}",
            lambda: self.engineering.create_application(item["application"], actor=actor, role=role),
            actor, role,
        )
        sequence = self._artifact(
            "sequence", f"seq-{code}",
            lambda: self.engineering.create_sequence(item["sequence"], actor=actor, role=role),
            actor, role,
        )
        protocols = []
        for payload in item["protocols"]:
            protocol_id = payload["protocol"]["protocol_id"]
            protocols.append(self._artifact(
                "commissioning", protocol_id,
                lambda payload=payload: self.engineering.create_commissioning(payload, actor=actor, role=role),
                actor, role,
            ))
        self._approve("sequence", f"seq-{code}", actor)
        for payload in item["protocols"]:
            self._approve("commissioning", payload["protocol"]["protocol_id"], actor)

        simulation = self.simulate(code, actor=actor, role=role)
        commissioning_runs = []
        for payload in item["protocols"]:
            protocol_id = payload["protocol"]["protocol_id"]
            head = self.engineering.store.get("commissioning", protocol_id)
            if head is not None and head["status"] == "aprobado":
                existing_runs = [row for row in self.engineering.store.list("commissioning_run") if row["payload"].get("protocol_id") == protocol_id]
                if not existing_runs:
                    commissioning_runs.append(self.engineering.run_commissioning(protocol_id, seed=7, actor=actor, role="admin"))

        project_head = self.engineering.store.get("project", item["project_id"])
        updated = copy.deepcopy(project_head["payload"])
        artifact_refs = [
            {"kind": "sizing", "id": sizing["record_id"], "revision": str(sizing["revision"])},
            {"kind": "application", "id": application["record_id"], "revision": str(application["revision"])},
            {"kind": "sequence", "id": sequence["record_id"], "revision": str(sequence["revision"])},
            {"kind": "simulation_run", "id": simulation["run_id"], "revision": str(simulation["revision"])},
        ]
        artifact_refs.extend(
            {"kind": "commissioning", "id": row["record_id"], "revision": str(row["revision"])}
            for row in protocols
        )
        for index, artifact in enumerate(artifact_refs):
            updated["traceability"].append({
                "requirement_id": f"ART-{code}-{index + 1:02d}",
                "artifact_ref": artifact,
                "status": "cubierto",
            })
        updated["provenance"] = {
            "origin": "generado", "tool": "portfolio.installer/1",
            "source_refs": ["B22", "B41", "B42", "B43", "B45", "B46", "B47"],
            "reference_revision": 2,
        }
        saved = self.engineering.save_project(
            item["project_id"], updated, expected_revision=project_head["revision"],
            actor=actor, role=role, references=references,
        )
        report = None
        try:
            report = self.engineering.engineering_report(
                item["project_id"], actor=actor, role=role, report_type=item["report_type"],
            )
        except Exception:
            report = None
        return {
            "code": code, "status": "installed", "project_id": item["project_id"],
            "revision": saved["revision"], "spatial_id": spatial_id,
            "application_id": application["record_id"], "sequence_id": sequence["record_id"],
            "commissioning_ids": [row["record_id"] for row in protocols],
            "simulation_run_id": simulation["run_id"],
            "commissioning_runs": [row.get("run_id") for row in commissioning_runs],
            "report_id": ((report or {}).get("saved") or {}).get("report_id"),
        }

    # ---- simulation ----------------------------------------------------
    def latest_run(self, code: str) -> dict[str, Any] | None:
        project_id = f"prj-{code}"
        runs = [row["payload"] for row in self.engineering.store.list("simulation_run") if row["payload"].get("project_id") == project_id]
        return sorted(runs, key=lambda row: row.get("created_at", ""))[-1] if runs else None

    def simulate(self, code: str, *, actor: str, role: str, seed: int | None = None) -> dict[str, Any]:
        item = definition(code)
        application = self.engineering.store.get("application", f"app-{code}")
        if application is None:
            raise EngineeringError("PORTFOLIO_APPLICATION_MISSING", "Aplicación del proyecto inexistente", status_code=404)
        scenario = item["scenarios"][0]
        if item["kind"] == "multi_axis":
            result = self.engineering.simulate_application_multiaxis(
                f"app-{code}", master_rpm="100", duration_ms=3000, fault_axis=None, fault="",
                role=role, seed=int(scenario["seed"] if seed is None else seed),
            )
            signals = self._multiaxis_signals(code, result.get("trace") or [])
        else:
            result = self.engineering.simulate_application_core(f"app-{code}", steps=3000, dt_s="0.001", role=role)
            signals = self._single_axis_signals(code, result.get("trace") or [])
        run_id = f"run-{code}-{uuid4().hex}"
        payload = {
            "schema_version": "controlcore.simulation_run/1",
            "record_id": run_id,
            "revision": 1,
            "content_hash": "",
            "previous_revision": None,
            "status": "aprobado",
            "created_at": datetime.now(timezone.utc).isoformat(),
            "created_by": actor,
            "approved_by": actor,
            "approved_at": datetime.now(timezone.utc).isoformat(),
            "project_id": item["project_id"],
            "application_id": f"app-{code}",
            "application_revision": application["revision"],
            "scenario_ref": scenario,
            "seed": int(scenario["seed"] if seed is None else seed),
            "data_class": "simulado",
            "model": result.get("model", "core_family"),
            "family": result.get("family"),
            "variant": result.get("variant"),
            "trace_sha256": result.get("trace_sha256", ""),
            "trace": result.get("trace") or [],
            "signals": signals,
            "state": result.get("state", ""),
            "validity": result.get("validity", "nominal"),
            "provenance": {"origin": "simulacion", "tool": "portfolio.simulate/1", "source_refs": ["B43", "B7", "B9"]},
            "integrity": {"algorithm": "SHA-256", "digest": ""},
        }
        sealed = seal_document(payload)
        record = self.engineering.store.create("simulation_run", sealed, actor)
        return {
            "run_id": sealed["record_id"], "project_id": item["project_id"], "application_id": f"app-{code}",
            "revision": record["revision"], "trace_sha256": sealed["trace_sha256"],
            "trace": sealed["trace"], "signals": sealed["signals"],
            "state": sealed["state"], "validity": sealed["validity"],
            "scenario_ref": scenario, "data_class": "simulado",
        }

    def _single_axis_signals(self, code: str, trace: list[dict[str, Any]]) -> list[dict[str, Any]]:
        mapping = definition(code)["signals"]
        signals = []
        for sample in trace:
            speed = float(sample.get("speed_rpm", 0) or 0)
            values = [
                {"spatial_id": entry["spatial_id"], "quantity": entry["quantity"], "unit": entry["unit"], "value": speed * entry["scale"] + entry["offset"]}
                for entry in mapping
            ]
            signals.append({"t_ms": sample.get("t_ms", 0), "values": values})
        return signals

    def _multiaxis_signals(self, code: str, trace: list[dict[str, Any]]) -> list[dict[str, Any]]:
        signals = []
        for sample in trace:
            speeds = sample.get("axis_speeds") or [0, 0]
            positions = sample.get("axis_positions") or [0, 0]
            signals.append({
                "t_ms": sample.get("t_ms", 0),
                "values": [
                    {"spatial_id": "motor-x", "quantity": "shaft_speed_rpm", "unit": "rpm", "value": float(speeds[0])},
                    {"spatial_id": "motor-y", "quantity": "shaft_speed_rpm", "unit": "rpm", "value": float(speeds[1]) if len(speeds) > 1 else 0.0},
                    {"spatial_id": "multi-1", "quantity": "position_mm", "unit": "mm", "value": float(positions[0]) * 100.0},
                    {"spatial_id": "multi-1", "quantity": "position_y_mm", "unit": "mm", "value": float(positions[1]) * 100.0 if len(positions) > 1 else 0.0},
                ],
            })
        return signals

    # ---- operations ----------------------------------------------------
    @staticmethod
    def _reference_revision(payload: dict[str, Any]) -> int:
        provenance = payload.get("provenance") or {}
        explicit = provenance.get("reference_revision")
        if explicit:
            return int(explicit)
        for ref in provenance.get("source_refs") or []:
            if isinstance(ref, dict) and ref.get("kind") == "project_rollback":
                return int(ref.get("revision", 1))
        return 1

    def restore(self, code: str, *, actor: str, role: str) -> dict[str, Any]:
        project_id = definition(code)["project_id"]
        store = self.engineering.store
        spatial = self.spatial_store
        if isinstance(store, PostgresEngineeringStore) and isinstance(spatial, PostgresSpatialStore) and store.uri == spatial.uri:
            transaction = store.transaction()
        elif isinstance(store, InMemoryEngineeringStore) and isinstance(spatial, InMemorySpatialStore):
            transaction = store.project_transaction(project_id)
        else:
            raise EngineeringError("PORTFOLIO_STORAGE_UNAVAILABLE", "Proyecto y plano requieren un almacén transaccional común", status_code=503)

        with transaction as connection:
            options = {} if connection is None else {"connection": connection}
            head = store.get("project", project_id, **options)
            if head is None:
                raise EngineeringError("PORTFOLIO_NOT_INSTALLED", "Proyecto no instalado", status_code=404)
            reference = self._reference_revision(head["payload"])
            restored = self.engineering.rollback(project_id, reference, actor=actor, role=role, **options)
            installation = next(iter(restored["document"].get("installations", [])), {})
            spatial_id = installation.get("spatial_id")
            spatial_restored = None
            if spatial_id:
                spatial_transaction = (
                    revision_transaction(spatial_id, spatial.documents, spatial.revisions_by_id, audit=spatial.audit)
                    if connection is None else nullcontext()
                )
                with spatial_transaction:
                    current = spatial.get(spatial_id, **options)
                    first = spatial.get_revision(spatial_id, 1, **options)
                    if current is None or first is None:
                        raise EngineeringError("PORTFOLIO_SPATIAL_MISSING", "No se puede recuperar la revisión de referencia del plano", status_code=409)
                    if current["revision"] != 1:
                        try:
                            spatial_restored = spatial.save(first["payload"], first["catalog"], current["revision"], actor, **options)
                        except SpatialConflict as error:
                            raise EngineeringError("PORTFOLIO_SPATIAL_CONFLICT", str(error), status_code=409) from error
            return {"code": code, "project_revision": restored["revision"], "spatial_revision": spatial_restored["revision"] if spatial_restored else None}

    def clone(self, code: str, *, new_code: str, name: str, actor: str, role: str) -> dict[str, Any]:
        item = definition(code)
        head = self.engineering.store.get("project", item["project_id"])
        if head is None:
            raise EngineeringError("PORTFOLIO_NOT_INSTALLED", "Proyecto no instalado", status_code=404)
        project_id_new = f"prj-{new_code}"
        spatial_id_new = f"spatial:{new_code}"
        installation = next((row for row in head["payload"].get("installations", [])), {})
        old_spatial_id = installation.get("spatial_id")
        with self._atomic_stores():
            record = self.spatial_store.get(old_spatial_id) if old_spatial_id else None
            if record is not None:
                clone_doc = copy.deepcopy(record["payload"])
                clone_doc["spatial_id"] = spatial_id_new
                clone_doc["title"] = name
                clone_doc = require_valid(clone_doc, record["catalog"])
                clone_doc["revision"] = 1
                self.spatial_store.create(clone_doc, record["catalog"], actor)
            cloned = self.engineering.clone_project(
                item["project_id"], project_id_new=project_id_new, code=new_code, name=name, actor=actor, role=role,
            )
            cloned_document = copy.deepcopy(cloned["document"])
            cloned_document["project"]["code"] = new_code
            cloned_document["project"]["name"] = name
            for row in cloned_document.get("installations", []):
                if row.get("spatial_id") == old_spatial_id:
                    row["spatial_id"] = spatial_id_new
            references = {"spatial_ids": [spatial_id_new], "configuration_ids": [], "scenario_ids": [entry["id"] for entry in cloned_document.get("scenarios", [])]}
            saved = self.engineering.save_project(
                project_id_new, cloned_document, expected_revision=cloned["revision"],
                actor=actor, role=role, references=references,
            )
        return {"code": new_code, "project_id": project_id_new, "revision": saved["revision"], "spatial_id": spatial_id_new}
