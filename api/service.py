"""B20 service boundary over the ControlCore pybind11 runtime."""

from __future__ import annotations

import base64
import hashlib
import math
import os
import threading
import time
from typing import Any

import controlcore_core

from auth_store import PostgresAuthStore
from engineering_service import EngineeringService
from extension_build import verify_extension
from history_acquisition import HistoryAcquisition
from history_store import InMemoryHistoryStore, PostgresHistoryStore
from migrations import apply_migrations
from persistence import PostgresStore
from portfolio_service import PortfolioService
from report_contract import ReportValidationError, catalog as report_catalog_contract
from report_contract import templates as report_templates_contract
from report_engine import build_report, build_spatial_report
from report_export import export_bytes, samples_csv
from spatial_contract import (
    SpatialValidationError,
    export_bundle,
    import_bundle,
    require_valid,
    validate_document,
)
from spatial_store import InMemorySpatialStore, PostgresSpatialStore

BOOL_KEYS = {
    "configuration_valid",
    "protections_clear",
    "latched",
    "supervision_valid",
    "enable_permitted",
    "stop_confirmed",
    "stop_not_confirmed",
    "speed_known",
    "speed_valid",
    "current_valid",
    "bus_valid",
    "motor_temperature_valid",
    "power_temperature_valid",
    "communication_available",
    "communication_up",
    "communication_synchronized",
    "central_available",
    "repository_available",
    "degraded",
}
INT_KEYS = {"state_code", "time_ns", "command_sequence", "communication_losses"}
FAMILY_BOOL_KEYS = {
    "enabled",
    "valid",
    "saturated",
    "protection_trip",
    "protection_latched",
    "family_latched",
    "accepted",
}
FAMILY_INT_KEYS = {"state_code", "phase_count"}

EVENT_TYPES = [
    "state_transition",
    "command",
    "protection",
    "fault",
    "alarm_activation",
    "alarm_acknowledged",
    "alarm_resolved",
    "configuration",
    "self_test",
    "recovery",
]
SEVERITIES = ["info", "warning", "trip", "critical"]
EVENT_SOURCES = [
    "core",
    "state_machine",
    "command_arbiter",
    "protection",
    "configuration",
    "diagnostics",
]
EVENT_STATES = ["active", "acknowledged", "resolved", "recorded"]
ALARM_STATES = ["active", "acknowledged", "resolved"]
AUDIT_KINDS = ["change", "commissioning", "recovery", "integrity", "repository"]
AUDIT_ROLES = ["none", "operator", "technician", "admin"]
CRITICALITY = ["?", "C1", "C2", "C3"]
VALIDATION = ["not_performed", "passed", "failed"]
APPLICATION = ["not_attempted", "applied", "verified", "failed", "rolled_back"]
AUDIT_RESULT = ["accepted", "rejected", "recorded"]


def _parse(snapshot: dict[str, str]) -> dict[str, Any]:
    parsed: dict[str, Any] = {}
    for key, value in snapshot.items():
        if key in BOOL_KEYS:
            parsed[key] = value == "true"
        elif key in INT_KEYS:
            parsed[key] = int(value)
        else:
            try:
                parsed[key] = float(value)
            except ValueError:
                parsed[key] = value
    parsed["measurements"] = {
        "speed": {
            "value": parsed.get("speed_rpm"),
            "unit": "rpm",
            "valid": parsed.get("speed_valid", False),
            "status": parsed.get("speed_status", "unknown"),
        },
        "reference": {
            "value": parsed.get("reference_rpm"),
            "unit": "rpm",
            "valid": parsed.get("speed_valid", False),
            "status": parsed.get("speed_status", "unknown"),
        },
        "current": {
            "value": parsed.get("current_a"),
            "unit": "A",
            "valid": parsed.get("current_valid", False),
            "status": parsed.get("current_status", "unknown"),
        },
        "bus_voltage": {
            "value": parsed.get("bus_voltage_v"),
            "unit": "V",
            "valid": parsed.get("bus_valid", False),
            "status": parsed.get("bus_status", "unknown"),
        },
        "motor_temperature": {
            "value": parsed.get("motor_temperature_c"),
            "unit": "°C",
            "valid": parsed.get("motor_temperature_valid", False),
            "status": parsed.get("motor_temperature_status", "unknown"),
        },
        "power_temperature": {
            "value": parsed.get("power_temperature_c"),
            "unit": "°C",
            "valid": parsed.get("power_temperature_valid", False),
            "status": parsed.get("power_temperature_status", "unknown"),
        },
        "duty": {
            "value": parsed.get("duty"),
            "unit": "",
            "valid": parsed.get("speed_valid", False),
            "status": parsed.get("speed_status", "unknown"),
        },
    }
    return parsed


def _history_json(value: Any) -> Any:
    """Convert store rows (including timestamps) into JSON-safe values."""
    if isinstance(value, bytes):
        return value.decode("utf-8", errors="replace")
    if isinstance(value, dict):
        return {key: _history_json(item) for key, item in value.items()}
    if isinstance(value, (list, tuple)):
        return [_history_json(item) for item in value]
    if hasattr(value, "isoformat"):
        return value.isoformat()
    return value


def _parse_family(raw: dict[str, str]) -> dict[str, Any]:
    parsed: dict[str, Any] = {}
    for key, value in raw.items():
        if key in FAMILY_BOOL_KEYS:
            parsed[key] = value == "true"
        elif key in FAMILY_INT_KEYS:
            parsed[key] = int(value)
        else:
            try:
                parsed[key] = float(value)
            except ValueError:
                parsed[key] = value
    return parsed


class RuntimeService:
    def __init__(self, autostep: bool | None = None) -> None:
        verify_extension(controlcore_core)
        self.runtime = controlcore_core.Runtime()
        self.lock = threading.RLock()
        self.store = PostgresStore()
        self.schema_sql = controlcore_core.schema_sql()
        self.autostep = (
            os.environ.get("CONTROLCORE_API_AUTOSTEP", "1") != "0"
            if autostep is None
            else autostep
        )
        self.last_pump = time.monotonic()
        self.db_available = self.store.initialize(self.schema_sql)
        self._health_probe_at = 0.0
        self.restore_error = ""
        with self.lock:
            self.runtime.set_central_available(self.db_available)
            if self.db_available:
                frame = self.store.latest_configuration_frame()
                if frame:
                    try:
                        self.runtime.import_configuration(frame)
                    except Exception as error:  # pragma: no cover - migration
                        self.restore_error = str(error)
        if self.db_available:
            spatial_store = PostgresSpatialStore(self.store.uri)
            self.spatial_store = spatial_store if spatial_store.initialize() else InMemorySpatialStore()
        else:
            self.spatial_store = InMemorySpatialStore()
        self.spatial_available = bool(self.db_available)

        # B40.1: historical acquisition and persistence. The store is owned by
        # the API and is independent from the control core.
        self.history_store = InMemoryHistoryStore()
        self.history_persistent = False
        if self.db_available:
            history_store = PostgresHistoryStore(self.store.uri)
            if history_store.initialize():
                self.history_store = history_store
                self.history_persistent = True
            else:
                self.history_store = InMemoryHistoryStore()
        self.history = HistoryAcquisition(self, self.history_store)
        self.engineering = EngineeringService(self)
        if self.db_available:
            # Auth tables are part of the schema and must exist before the
            # domain-constraint migration; main() reuses this idempotent init.
            PostgresAuthStore(self.store.uri).initialize()
            apply_migrations(self.store.uri)
        self.portfolio = PortfolioService(self.engineering, self.spatial_store, self)
        self.history_autostart = os.environ.get("CONTROLCORE_HISTORY_AUTOSTART", "1") != "0"
        self.last_sync_error = ""
        self._synced_events = 0
        self._synced_audit = 0
        self._synced_config = 0
        self._alarm_signature: tuple[tuple[str, str, str], ...] = ()
        if self.db_available:
            self.sync_persistence()

    def pump(self) -> None:
        if not self.autostep:
            return
        now = time.monotonic()
        elapsed_ms = int((now - self.last_pump) * 1000.0)
        self.last_pump = now
        if elapsed_ms <= 0:
            return
        self.runtime.advance_ms(min(elapsed_ms, 250))

    def advance(self, milliseconds: int) -> None:
        with self.lock:
            self.runtime.advance_ms(milliseconds)

    def state(self) -> dict[str, Any]:
        with self.lock:
            self.pump()
            parsed = _parse(self.runtime.snapshot())
            parsed["runtime"] = {
                "api": "online",
                "postgres": "online" if self.db_available else "degraded",
                "communication": (
                    "online" if parsed.get("communication_up") else "lost"
                ),
                "central": "online" if self.db_available else "unavailable",
            }
            parsed["authz"] = {
                "state": parsed.get("state"),
                "protections_clear": parsed.get("protections_clear"),
                "supervision_valid": parsed.get("supervision_valid"),
                "enable_permitted": parsed.get("enable_permitted"),
                "stop_confirmed": parsed.get("stop_confirmed"),
                "stop_not_confirmed": parsed.get("stop_not_confirmed"),
            }
            return parsed

    def health(self) -> dict[str, Any]:
        now = time.monotonic()
        if now - self._health_probe_at >= 5.0:
            previous = self.db_available
            self.db_available = self.store.available()
            self._health_probe_at = now
            with self.lock:
                if self.db_available != previous:
                    self.runtime.set_central_available(self.db_available)
        with self.lock:
            snapshot = _parse(self.runtime.snapshot())
        return {
            "status": "ok" if self.db_available else "degraded",
            "api": "online",
            "postgres": "online" if self.db_available else "unavailable",
            "control": "online",
            "communication": (
                "online" if snapshot.get("communication_up") else "lost"
            ),
            "configuration_valid": snapshot.get("configuration_valid"),
            "degraded": not self.db_available or snapshot.get("degraded", False),
        }

    def health_details(self) -> dict[str, Any]:
        details = self.health()
        details.update(
            {
                "postgres_error": self.store.last_error,
                "schema_version": 2,
                "server": "18.7",
            }
        )
        return details

    # ---- B39.6: persistencia espacial -------------------------------------
    def _spatial_store(self):
        if not getattr(self, "spatial_available", False):
            raise RuntimeError("persistencia espacial no disponible")
        return self.spatial_store

    def spatial_list(self) -> list[dict[str, Any]]:
        return self._spatial_store().list()

    def spatial_get(self, spatial_id: str) -> dict[str, Any] | None:
        record = self._spatial_store().get(spatial_id)
        if record is None:
            return None
        return {
            "spatial_id": spatial_id,
            "revision": record["revision"],
            "digest": record["digest"],
            "document": record["payload"],
            "catalog": record["catalog"],
            "actor": record.get("actor", ""),
            "operation": record.get("operation", ""),
        }

    def spatial_create(self, document: dict[str, Any], catalog: dict[str, Any], actor: str) -> dict[str, Any]:
        sealed = require_valid(document, catalog)
        sealed["revision"] = 1
        record = self._spatial_store().create(sealed, catalog, actor)
        return {"spatial_id": sealed["spatial_id"], "revision": record["revision"], "digest": record["digest"], "document": record["payload"]}

    def spatial_save(self, spatial_id: str, document: dict[str, Any], catalog: dict[str, Any], expected_revision: int, actor: str) -> dict[str, Any]:
        if document.get("spatial_id") != spatial_id:
            raise SpatialValidationError([{"code": "SPATIAL_DOCUMENT", "severity": "error", "message": "spatial_id no coincide con la ruta.", "path": "/spatial_id"}])
        sealed = require_valid(document, catalog)
        record = self._spatial_store().save(sealed, catalog, expected_revision, actor)
        return {"spatial_id": spatial_id, "revision": record["revision"], "digest": record["digest"], "document": record["payload"]}

    def spatial_revisions(self, spatial_id: str, limit: int = 50) -> list[dict[str, Any]]:
        return self._spatial_store().revisions(spatial_id, max(1, min(limit, 1000)))

    def spatial_revision(self, spatial_id: str, revision: int) -> dict[str, Any] | None:
        record = self._spatial_store().get_revision(spatial_id, revision)
        if record is None:
            return None
        return {"spatial_id": spatial_id, "revision": record["revision"], "digest": record["digest"], "document": record["payload"], "catalog": record["catalog"], "actor": record.get("actor", ""), "operation": record.get("operation", "")}

    def spatial_import(self, bundle_b64: str, actor: str) -> dict[str, Any]:
        try:
            data = base64.b64decode(bundle_b64.encode("ascii"), validate=True)
        except Exception as error:
            raise SpatialValidationError([{"code": "SPATIAL_BUNDLE", "severity": "error", "message": "base64 inválido.", "path": "/bundle"}]) from error
        document, catalog, manifest = import_bundle(data)
        record = self._spatial_store().import_revision(document, catalog, actor, {"bundle_id": manifest.get("bundle_id", ""), "entries": len(manifest.get("entries", []))})
        return {"spatial_id": document["spatial_id"], "revision": record["revision"], "digest": record["digest"], "document": record["payload"], "bundle_id": manifest.get("bundle_id", "")}

    def spatial_export(self, spatial_id: str, actor: str = "api") -> dict[str, Any]:
        record = self._spatial_store().get(spatial_id)
        if record is None:
            raise KeyError(spatial_id)
        data = export_bundle(record["payload"], record["catalog"], f"bnd-{spatial_id}-{record['revision']}", actor)
        return {"spatial_id": spatial_id, "revision": record["revision"], "bundle_base64": base64.b64encode(data).decode("ascii"), "sha256": hashlib.sha256(data).hexdigest(), "bytes": len(data)}

    def spatial_audit(self, spatial_id: str | None = None, limit: int = 100) -> list[dict[str, Any]]:
        return self._spatial_store().audit_entries(spatial_id, max(1, min(limit, 1000)))

    def spatial_validate(self, document: dict[str, Any], catalog: dict[str, Any]) -> list[dict[str, Any]]:
        return validate_document(document, catalog)

    # ---- B47 consolidation: permanent portfolio ---------------------------
    def portfolio_list(self) -> list[dict[str, Any]]:
        return self.portfolio.list()

    def portfolio_install(self, projects: list[dict[str, Any]], actor: str, role: str) -> dict[str, Any]:
        return self.portfolio.install(projects, actor=actor, role=role)

    def portfolio_simulate(self, code: str, actor: str, role: str, seed: int | None = None) -> dict[str, Any]:
        return self.portfolio.simulate(code, actor=actor, role=role, seed=seed)

    def portfolio_latest_run(self, code: str) -> dict[str, Any] | None:
        return self.portfolio.latest_run(code)

    def portfolio_restore(self, code: str, actor: str, role: str) -> dict[str, Any]:
        return self.portfolio.restore(code, actor=actor, role=role)

    def portfolio_clone(self, code: str, new_code: str, name: str, actor: str, role: str) -> dict[str, Any]:
        return self.portfolio.clone(code, new_code=new_code, name=name, actor=actor, role=role)

    def _project_for_spatial(self, spatial_id: str) -> dict[str, Any] | None:
        for record in self.engineering.store.list("project"):
            for installation in record["payload"].get("installations", []):
                if installation.get("spatial_id") == spatial_id:
                    return record["payload"]
        return None

    def _spatial_evidence(self, spatial_id: str, document: dict[str, Any]) -> dict[str, Any]:
        references = (document.get("metadata") or {}).get("references") or {}
        project_id = str(references.get("project_id") or (document.get("metadata") or {}).get("project_id") or "")
        if not project_id:
            project = self._project_for_spatial(spatial_id)
            project_id = str((project or {}).get("record_id", ""))
        if not project_id:
            return {}
        runs = [
            row["payload"] for row in self.engineering.store.list("simulation_run")
            if row["payload"].get("project_id") == project_id
        ]
        runs.sort(key=lambda row: row.get("created_at", ""))
        latest = runs[-1] if runs else None
        motion_series = []
        states = []
        if latest:
            grouped: dict[tuple[str, str, str], list[dict[str, Any]]] = {}
            for sample in latest.get("signals") or []:
                for value in sample.get("values") or []:
                    key = (str(value.get("spatial_id", "")), str(value.get("quantity", "")), str(value.get("unit", "")))
                    grouped.setdefault(key, []).append({"t_ms": sample.get("t_ms", 0), "value": value.get("value")})
            for (spatial, quantity, unit), points in sorted(grouped.items()):
                motion_series.append({
                    "series_id": f"{spatial}.{quantity}", "metric_id": f"{spatial}.{quantity}", "unit": unit,
                    "points": [{"start": f"{point['t_ms']} ms", "value": str(point["value"])} for point in points],
                })
            final = (latest.get("signals") or [{}])[-1]
            for value in final.get("values") or []:
                states.append({
                    "asset_id": str(value.get("spatial_id", "")),
                    "state": f"{value.get('quantity', '')}={value.get('value', '')} {value.get('unit', '')}".strip(),
                    "time": f"{final.get('t_ms', 0)} ms",
                    "quality": "valida",
                })
        protocols = {
            row["payload"].get("protocol", {}).get("protocol_id")
            for row in self.engineering.store.list("commissioning")
            if row["payload"].get("protocol", {}).get("project_id") == project_id
        }
        events = []
        for row in self.engineering.store.list("commissioning_run"):
            payload = row["payload"]
            if payload.get("protocol_id") not in protocols:
                continue
            verdict = payload.get("verdict") or {}
            status = str(verdict.get("status", "inconclusive"))
            events.append({
                "id": payload.get("run_id", row["record_id"]),
                "kind": "Puesta en marcha con falla" if "fault" in str(payload.get("protocol_id", "")) else "Puesta en marcha nominal",
                "description": f"protocolo {payload.get('protocol_id', '')}: {status}",
                "time": str(payload.get("created_at", "")),
                "severity": "warning" if status != "pass" else "info",
                "state": status,
            })
        return {
            "motion_series": motion_series,
            "states": states,
            "events": events,
            "evidence": {
                "simulation_run_id": latest.get("record_id") if latest else None,
                "simulation_trace_sha256": latest.get("trace_sha256") if latest else None,
                "project_id": project_id,
            },
        }

    def spatial_report(self, spatial_id: str, options: dict[str, Any] | None = None, actor: str = "api") -> dict[str, Any] | None:
        record = self._spatial_store().get(spatial_id)
        if record is None:
            return None
        merged = dict(options or {})
        if not merged.get("motion_series"):
            merged.update(self._spatial_evidence(spatial_id, record["payload"]))
        return build_spatial_report(record["payload"], record.get("catalog"), options=merged, actor=actor)

    def spatial_report_export(self, spatial_id: str, fmt: str, options: dict[str, Any] | None = None, actor: str = "api") -> tuple[bytes, str, str, dict[str, Any]] | None:
        document = self.spatial_report(spatial_id, options, actor)
        if document is None:
            return None
        self.history_store.save_report(document, actor=actor, reason="export")
        data, media, filename, manifest = export_bytes(document, fmt)
        self.history_store.save_export(manifest, actor=actor)
        return data, media, filename, manifest

    # ---- B40.1: adquisición y persistencia histórica ----------------------
    def history_start(self) -> None:
        if getattr(self, "history_autostart", False):
            self.history.start()

    def history_stop(self) -> None:
        self.history.stop()

    def history_capture(self) -> dict[str, Any]:
        result = self.history.capture_once()
        self.history.flush_once()
        return result

    def history_status(self) -> dict[str, Any]:
        status = self.history.status()
        status["retention"] = self.history_store.retention_status()
        status["available"] = True
        status["persistent"] = self.history_persistent
        return status

    def history_sessions(self, limit: int = 50) -> list[dict[str, Any]]:
        records = self.history_store.list_sessions(max(1, min(limit, 500)))
        return [_history_json(record) for record in records]

    def history_samples(
        self,
        *,
        installation_id: str | None = None,
        asset_ids: list[str] | None = None,
        axis_ids: list[str] | None = None,
        magnitudes: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        statuses: list[str] | None = None,
        limit: int = 500,
        cursor: str | None = None,
    ) -> dict[str, Any]:
        scope = installation_id or self.history.installation_id
        page = self.history_store.query_samples(
            installation_id=scope,
            asset_ids=asset_ids,
            axis_ids=axis_ids,
            magnitudes=magnitudes,
            session_id=session_id,
            start_ns=start_ns,
            end_ns=end_ns,
            start_wall=start_wall,
            end_wall=end_wall,
            statuses=statuses,
            limit=max(1, min(limit, 5000)),
            cursor=cursor,
        )
        page["records"] = [_history_json(record) for record in page["records"]]
        return page

    def history_states(
        self,
        *,
        installation_id: str | None = None,
        asset_ids: list[str] | None = None,
        axis_ids: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        limit: int = 500,
    ) -> dict[str, Any]:
        scope = installation_id or self.history.installation_id
        page = self.history_store.query_states(
            installation_id=scope,
            asset_ids=asset_ids,
            axis_ids=axis_ids,
            session_id=session_id,
            start_ns=start_ns,
            end_ns=end_ns,
            start_wall=start_wall,
            end_wall=end_wall,
            limit=max(1, min(limit, 5000)),
        )
        page["records"] = [_history_json(record) for record in page["records"]]
        return page

    def history_events(
        self,
        *,
        installation_id: str | None = None,
        asset_ids: list[str] | None = None,
        session_id: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        start_wall: str | None = None,
        end_wall: str | None = None,
        event_type: str | None = None,
        severity: str | None = None,
        limit: int = 500,
    ) -> dict[str, Any]:
        scope = installation_id or self.history.installation_id
        page = self.history_store.query_events(
            installation_id=scope,
            asset_ids=asset_ids,
            session_id=session_id,
            start_ns=start_ns,
            end_ns=end_ns,
            start_wall=start_wall,
            end_wall=end_wall,
            event_type=event_type,
            severity=severity,
            limit=max(1, min(limit, 5000)),
        )
        page["records"] = [_history_json(record) for record in page["records"]]
        return page

    def history_coverage(
        self,
        *,
        installation_id: str | None = None,
        asset_ids: list[str] | None = None,
        start_ns: int,
        end_ns: int,
    ) -> dict[str, Any]:
        scope = installation_id or self.history.installation_id
        return self.history_store.coverage(
            installation_id=scope,
            asset_ids=asset_ids,
            start_ns=int(start_ns),
            end_ns=int(end_ns),
        )

    def history_retention(self) -> dict[str, Any]:
        return self.history_store.retention_status()

    def history_archive(self, *, before_ns: int, actor: str, reason: str) -> dict[str, Any]:
        archive_dir = os.environ.get(
            "CONTROLCORE_HISTORY_ARCHIVE_DIR",
            os.path.join(os.getcwd(), "validation", "history-archive"),
        )
        return self.history_store.archive_and_purge(
            before_ns=int(before_ns),
            actor=actor,
            reason=reason,
            archive_dir=archive_dir,
            installation_id=self.history.installation_id,
        )

    # ---- B40.2: informes y consultas -------------------------------------
    def report_catalog(self) -> list[dict[str, Any]]:
        return report_catalog_contract()

    def report_templates(self) -> list[dict[str, Any]]:
        return report_templates_contract()

    def resolve_spatial_scope(self, spatial_id: str) -> dict[str, Any]:
        try:
            record = self.spatial_store.get(spatial_id)
        except Exception:
            return {}
        if not record:
            return {}
        document = record.get("payload", record.get("document", {}))
        assets: set[str] = set()
        for binding in document.get("bindings", {}).get("equipment", []):
            role = str(binding.get("role", ""))
            functional_id = str(binding.get("functional_id", ""))
            if role in ("motor", "drive"):
                assets.add(self.history.asset_id)
            elif functional_id:
                assets.add(functional_id)
        return {
            "installation_id": self.history.installation_id,
            "asset_ids": sorted(assets),
        }

    def report_preview(self, request: dict[str, Any], actor: str = "api") -> dict[str, Any]:
        families = {str(item) for item in (request.get("families") or [])}
        template = request.get("template")
        if "R-ESP-01" in families or template == "espacial" or (isinstance(template, dict) and template.get("template_id") == "espacial"):
            extra = families - {"R-ESP-01"}
            if extra:
                raise ReportValidationError("REPORT_FAMILY_INVALID", "R-ESP-01 no se combina con otras familias", path="/families")
            scope = request.get("scope") or {}
            options = dict(request.get("options") or {})
            spatial_id = str(scope.get("spatial_id") or options.get("spatial_id") or "")
            if not spatial_id:
                raise ReportValidationError("REPORT_SCOPE_INVALID", "spatial_id requerido para R-ESP-01", path="/scope/spatial_id")
            record = self._spatial_store().get(spatial_id)
            if record is None:
                raise ReportValidationError("REPORT_SCOPE_INVALID", "Escena espacial inexistente", path="/scope/spatial_id")
            options["period"] = request.get("period")
            options["installation_id"] = scope.get("installation_id") or "spatial"
            options.update(self._spatial_evidence(spatial_id, record["payload"]))
            return build_spatial_report(record["payload"], record.get("catalog"), options=options, actor=actor)
        return build_report(
            self.history_store,
            request,
            actor=actor,
            spatial_resolver=self.resolve_spatial_scope,
        )

    def report_archive(self, document: dict[str, Any], actor: str, reason: str = "") -> dict[str, Any]:
        return self.history_store.save_report(document, actor=actor, reason=reason)

    def report_list(self, installation_id: str | None = None, limit: int = 50) -> list[dict[str, Any]]:
        scope = installation_id or self.history.installation_id
        return [_history_json(item) for item in self.history_store.list_reports(scope, max(1, min(limit, 500)))]

    def report_get(self, report_id: str, revision: int) -> dict[str, Any] | None:
        record = self.history_store.get_report(report_id, revision)
        if record is None:
            return None
        payload = record.get("payload", record.get("document"))
        if isinstance(payload, (bytes, str)):
            import json

            payload = json.loads(payload)
        return _history_json({"report_id": report_id, "revision": revision, "content_hash": record.get("content_hash", ""), "document": payload})

    def report_export(self, request: dict[str, Any], fmt: str, actor: str) -> tuple[bytes, str, str, dict[str, Any]]:
        document = self.report_preview(request, actor)
        return self.report_export_document(document, fmt, actor)

    def report_export_document(self, document: dict[str, Any], fmt: str, actor: str) -> tuple[bytes, str, str, dict[str, Any]]:
        # Every export references a persisted report revision (report_export
        # has a foreign key to report_document). Archiving is idempotent, so a
        # preview exported twice does not create duplicate revisions.
        self.history_store.save_report(document, actor=actor, reason="export")
        data, media, filename, manifest = export_bytes(document, fmt)
        self.history_store.save_export(manifest, actor=actor)
        return data, media, filename, manifest

    def history_samples_csv(
        self,
        *,
        installation_id: str | None = None,
        asset_ids: list[str] | None = None,
        magnitudes: list[str] | None = None,
        start: str | None = None,
        end: str | None = None,
        timezone_name: str = "UTC",
        limit: int = 100000,
    ) -> bytes:
        records: list[dict[str, Any]] = []
        cursor = None
        while True:
            page = self.history_samples(
                installation_id=installation_id,
                asset_ids=asset_ids,
                magnitudes=magnitudes,
                start_wall=start,
                end_wall=end,
                limit=min(5000, max(1, limit - len(records))),
                cursor=cursor,
            )
            records.extend(page["records"])
            if not page.get("truncated"):
                break
            cursor = page.get("cursor")
            if cursor is None or len(records) >= limit:
                raise ValueError("history export exceeds the row limit")
        return samples_csv(records, timezone_name)

    def family_catalog(self) -> list[dict[str, Any]]:
        with self.lock:
            return self.runtime.families()

    def family_state(self) -> dict[str, Any]:
        with self.lock:
            raw = self.runtime.family_snapshot()
            return _parse_family(raw)

    def family_select(
        self,
        family: str,
        variant: str,
        identity: str,
        role: int,
        reason: str,
        authorization_id: str,
    ) -> dict[str, Any]:
        with self.lock:
            result = self.runtime.family_select(
                family, variant, identity, role, reason, authorization_id
            )
            if result.get("accepted") != "true":
                return {
                    "accepted": False,
                    "rejection": result.get("rejection", "rejected"),
                }
            self.sync_persistence()
            parsed = _parse_family(result)
            parsed["accepted"] = True
            return parsed

    def family_command(self, command_type: str, reference_rpm: float) -> dict[str, Any]:
        with self.lock:
            result = self.runtime.family_command(command_type, reference_rpm)
            self.sync_persistence()
            return {
                "type": result["type"],
                "received": result["received"] == "true",
                "validated": result["validated"] == "true",
                "accepted": result["accepted"] == "true",
                "executed": result["executed"] == "true",
                "verified": result["verified"] == "true",
                "reason": result["reason"],
                "state": result["state"],
            }

    def family_advance(self, milliseconds: int) -> dict[str, Any]:
        with self.lock:
            self.runtime.family_advance_ms(milliseconds)
            self.sync_persistence()
            return _parse_family(self.runtime.family_snapshot())

    def family_set_speed(self, rpm: float) -> dict[str, Any]:
        if not math.isfinite(rpm):
            raise ValueError("invalid speed reference")
        with self.lock:
            self.runtime.family_set_speed(rpm)
            return _parse_family(self.runtime.family_snapshot())

    def family_set_position(self, position_rad: float) -> dict[str, Any]:
        if not math.isfinite(position_rad):
            raise ValueError("invalid position reference")
        with self.lock:
            self.runtime.family_set_position(position_rad)
            return _parse_family(self.runtime.family_snapshot())

    def family_set_torque(self, torque_nm: float) -> dict[str, Any]:
        if not math.isfinite(torque_nm):
            raise ValueError("invalid torque reference")
        with self.lock:
            self.runtime.family_set_torque(torque_nm)
            return _parse_family(self.runtime.family_snapshot())

    def family_inject_fault(self, fault: str, active: bool) -> dict[str, Any]:
        with self.lock:
            self.runtime.family_inject_fault(fault, active)
            self.sync_persistence()
            return _parse_family(self.runtime.family_snapshot())

    def family_clear_faults(self) -> dict[str, Any]:
        with self.lock:
            self.runtime.family_clear_faults()
            self.sync_persistence()
            return _parse_family(self.runtime.family_snapshot())

    def command(self, command_type: str, reference_rpm: float) -> dict[str, Any]:
        with self.lock:
            self.pump()
            result = self.runtime.command(command_type, reference_rpm)
            self.sync_persistence()
            return {
                "type": result["type"],
                "requested": result["requested"] == "true",
                "validated": result["validated"] == "true",
                "accepted": result["accepted"] == "true",
                "executed": result["executed"] == "true",
                "verified": result["verified"] == "true",
                "reason": result["reason"],
                "sequence": int(result["sequence"]),
            }

    def parameters(self) -> dict[str, Any]:
        with self.lock:
            snapshot = _parse(self.runtime.snapshot())
            return {
                "version": snapshot.get("configuration_version"),
                "hash": snapshot.get("configuration_hash"),
                "valid": snapshot.get("configuration_valid"),
                "degraded": snapshot.get("degraded"),
                "repository_available": snapshot.get("repository_available"),
                "parameters": self.runtime.parameters(),
            }

    def configuration_versions(self) -> list[dict[str, Any]]:
        with self.lock:
            if self.db_available:
                versions = self.store.configuration_versions()
                if versions:
                    return versions
            snapshot = _parse(self.runtime.snapshot())
            return [
                {
                    "version": int(snapshot.get("configuration_version", 0)),
                    "sha256": snapshot.get("configuration_hash", ""),
                    "created_ns": int(snapshot.get("time_ns", 0)),
                    "recorded_at": None,
                }
            ]

    def validate_configuration(
        self, updates: dict[str, float]
    ) -> dict[str, Any]:
        with self.lock:
            result = self.runtime.validate_configuration(updates)
            return {
                "valid": result["valid"] == "true",
                "issues": result["issues"],
            }

    def change_configuration(
        self,
        updates: dict[str, float],
        identity: str,
        role: int,
        reason: str,
        authorization_id: str,
        operational: bool,
    ) -> dict[str, Any]:
        with self.lock:
            self.pump()
            result = self.runtime.change_configuration(
                updates, identity, role, reason, authorization_id, operational
            )
            self.sync_persistence()
            return {
                "accepted": result["accepted"] == "true",
                "rejection": result["rejection"],
                "version": int(result["version"]),
                "hash": result["hash"],
                "audit_entries": int(result["audit_entries"]),
            }

    def alarms(self) -> list[dict[str, Any]]:
        with self.lock:
            result = []
            for alarm in self.runtime.alarms() + self.runtime.family_alarms():
                item = dict(alarm)
                item["id"] = alarm["id"]
                item["severity"] = SEVERITIES[int(alarm["severity"])]
                item["source"] = EVENT_SOURCES[int(alarm["source"])]
                item["state"] = ALARM_STATES[int(alarm["state"])]
                item["activated_ns"] = int(alarm["activated_ns"])
                item["acknowledged_ns"] = int(alarm["acknowledged_ns"])
                item["resolved_ns"] = int(alarm["resolved_ns"])
                result.append(item)
            return result

    def acknowledge_alarm(self, alarm_id: str, identity: str, role: int) -> bool:
        with self.lock:
            self.pump()
            if alarm_id.startswith("family-"):
                ok = self.runtime.family_acknowledge_alarm(
                    alarm_id, identity, role
                )
            else:
                ok = self.runtime.acknowledge_alarm(alarm_id, identity, role)
            self.sync_persistence()
            return ok

    def events(self, limit: int = 200) -> list[dict[str, Any]]:
        with self.lock:
            result = []
            combined = self.runtime.events() + self.runtime.family_events()
            combined.sort(key=lambda event: int(event["id"]))
            for event in combined[-limit:]:
                item = dict(event)
                item["id"] = int(event["id"])
                item["timestamp_ns"] = int(event["timestamp_ns"])
                item["type"] = EVENT_TYPES[int(event["type"])]
                item["severity"] = SEVERITIES[int(event["severity"])]
                item["source"] = EVENT_SOURCES[int(event["source"])]
                item["state"] = EVENT_STATES[int(event["state"])]
                result.append(item)
            return result

    def audit(self, limit: int = 200) -> list[dict[str, Any]]:
        with self.lock:
            result = []
            for record in self.runtime.audit()[-limit:]:
                item = dict(record)
                item["sequence"] = int(record["sequence"])
                item["kind"] = AUDIT_KINDS[int(record["kind"])]
                item["timestamp_ns"] = int(record["timestamp_ns"])
                item["change_id"] = int(record.get("change_id", 0))
                item["role"] = AUDIT_ROLES[int(record["role"])]
                item["criticality"] = CRITICALITY[int(record["criticality"])]
                item["previous_value"] = float(record["previous_value"])
                item["new_value"] = float(record["new_value"])
                item["previous_version"] = int(record["previous_version"])
                item["new_version"] = int(record["new_version"])
                item["validation"] = VALIDATION[int(record["validation"])]
                item["application"] = APPLICATION[int(record["application"])]
                item["result"] = AUDIT_RESULT[int(record["result"])]
                result.append(item)
            return result

    def set_communication(self, available: bool) -> None:
        with self.lock:
            self.pump()
            self.runtime.set_communication_available(available)
            # The communication alarm/event is raised or cleared here; persist
            # it immediately so a healthy database never lags the live state.
            self.sync_persistence()

    def inject_fault(self, fault: str, active: bool) -> dict[str, Any]:
        with self.lock:
            self.pump()
            self.runtime.inject_fault(fault, active)
            self.sync_persistence()
            return self.state()

    def sync_persistence(self) -> None:
        if not self.db_available:
            return
        try:
            data = self.runtime.persistence_data()
        except Exception as error:  # pragma: no cover - defensive
            self.last_sync_error = str(error)
            return
        configurations = [
            item
            for item in data.get("configurations", [])
            if int(item["version"]) > self._synced_config
        ]
        audit = [
            item
            for item in data.get("audit", [])
            if int(item["sequence"]) > self._synced_audit
        ]
        events = [
            item
            for item in data.get("events", [])
            if int(item["id"]) > self._synced_events
        ]
        alarms = data.get("alarms", [])
        signature = tuple(
            (item["id"], item["state"], item["acknowledged_ns"], item["resolved_ns"])
            for item in alarms
        )
        if (
            not configurations
            and not audit
            and not events
            and signature == self._alarm_signature
        ):
            return
        payload = {
            "configurations": configurations,
            "audit": audit,
            "events": events,
            "alarms": alarms if signature != self._alarm_signature else [],
        }
        if not self.store.sync(payload):
            self.last_sync_error = self.store.last_error
            return
        if configurations:
            self._synced_config = max(int(item["version"]) for item in configurations)
        if audit:
            self._synced_audit = max(int(item["sequence"]) for item in audit)
        if events:
            self._synced_events = max(int(item["id"]) for item in events)
        if signature != self._alarm_signature:
            self._alarm_signature = signature
        self.last_sync_error = ""
