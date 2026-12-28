"""B40.2 report contracts: canonical report, templates and validation.

The report is composed by ControlCore from historical facts. It is not a
control command and does not create physical conclusions. Every numeric value
carries unit, coverage, quality, data mode and sources.
"""

from __future__ import annotations

import hashlib
import json
from datetime import datetime, timezone
from typing import Any

from history_contract import (
    DATA_MODES,
    QUALITIES,
    STATUSES,
    HistoryValidationError,
    decimal_text,
    parse_instant,
    validate_period,
)

SCHEMA_VERSION = "controlcore.report/1"
TEMPLATE_SCHEMA_VERSION = "controlcore.report.template/1"
EXPORT_SCHEMA_VERSION = "controlcore.report.export/1"
AGGREGATIONS = frozenset({"sum", "mean", "max", "min", "count", "weighted_mean", "last", "difference"})
FINDING_KINDS = frozenset({"evento", "episodio", "proteccion", "recuperacion", "calidad", "comparacion"})
VALIDATION_LEVELS = frozenset({"sin_validacion", "virtual", "laboratorio", "industrial_declarada"})

FAMILIES: dict[str, dict[str, Any]] = {
    "R-OPE-01": {"title": "Resumen de turno", "audiences": ["operator", "supervisor"], "periods": ["turno", "personalizado"]},
    "R-OPE-02": {"title": "Disponibilidad y marcha", "audiences": ["supervisor", "maintenance"], "periods": ["turno", "diario", "semanal", "mensual"]},
    "R-OPE-03": {"title": "Paradas y arranques", "audiences": ["operator", "supervisor", "maintenance"], "periods": ["turno", "diario", "semanal", "mensual"]},
    "R-OPE-04": {"title": "Ciclos y conteo", "audiences": ["supervisor", "engineering"], "periods": ["diario", "semanal", "mensual"]},
    "R-MAG-01": {"title": "Magnitudes eléctricas", "audiences": ["maintenance", "engineering"], "periods": ["turno", "diario", "semanal", "mensual"]},
    "R-MAG-02": {"title": "Magnitudes mecánicas", "audiences": ["maintenance", "engineering"], "periods": ["turno", "diario", "semanal", "mensual"]},
    "R-MAG-03": {"title": "Temperaturas", "audiences": ["maintenance", "engineering"], "periods": ["turno", "diario", "semanal", "mensual"]},
    "R-MAG-04": {"title": "Potencia y energía", "audiences": ["engineering", "supervisor"], "periods": ["diario", "semanal", "mensual"]},
    "R-ALR-01": {"title": "Alarmas y fallas", "audiences": ["operator", "maintenance"], "periods": ["turno", "diario", "semanal", "mensual"]},
    "R-ALR-02": {"title": "Protecciones y recuperación", "audiences": ["supervisor", "maintenance"], "periods": ["turno", "diario", "semanal", "mensual"]},
    "R-MNT-01": {"title": "Horas de servicio y comportamiento", "audiences": ["maintenance"], "periods": ["mensual", "personalizado"]},
    "R-ACT-01": {"title": "Informe de equipo", "audiences": ["operator", "technician", "maintenance", "engineering"], "periods": ["cualquiera"]},
    "R-ACT-02": {"title": "Informe de eje", "audiences": ["maintenance", "engineering"], "periods": ["cualquiera"]},
    "R-ACT-03": {"title": "Informe consolidado de instalación", "audiences": ["supervisor", "engineering"], "periods": ["diario", "semanal", "mensual"]},
    "R-SIM-01": {"title": "Escenario reproducible", "audiences": ["engineering"], "periods": ["personalizado"]},
    "R-SIM-02": {"title": "Comparación de escenarios", "audiences": ["engineering"], "periods": ["personalizado"]},
    "R-ING-01": {"title": "Ingeniería de proyecto", "audiences": ["engineering"], "periods": ["personalizado"]},
    "R-ESP-01": {"title": "Evidencia espacial 2D de máquina", "audiences": ["engineering", "technician"], "periods": ["personalizado"]},
}

TEMPLATES: dict[str, dict[str, Any]] = {
    "operativo-turno": {"title": "Operativo de turno", "families": ["R-OPE-01", "R-ALR-01"], "audience": "operator"},
    "supervision-diaria": {"title": "Supervisión diaria", "families": ["R-OPE-01", "R-OPE-02", "R-OPE-03", "R-ALR-01"], "audience": "supervisor"},
    "mantenimiento-mensual": {"title": "Mantenimiento mensual", "families": ["R-MNT-01", "R-MAG-01", "R-MAG-02", "R-MAG-03", "R-ALR-01", "R-ALR-02"], "audience": "maintenance"},
    "equipo": {"title": "Equipo", "families": ["R-ACT-01"], "audience": "all"},
    "instalacion": {"title": "Instalación", "families": ["R-ACT-03"], "audience": "supervisor"},
    "escenario": {"title": "Escenario", "families": ["R-SIM-01", "R-SIM-02"], "audience": "engineering"},
    "ingenieria": {"title": "Expediente de ingeniería", "families": ["R-ING-01"], "audience": "engineering"},
    "espacial": {"title": "Evidencia espacial 2D", "families": ["R-ESP-01"], "audience": "engineering"},
}


class ReportValidationError(ValueError):
    def __init__(self, code: str, message: str, *, path: str = "") -> None:
        super().__init__(message)
        self.code = code
        self.path = path

    def as_dict(self) -> dict[str, str]:
        return {"code": self.code, "message": str(self), "path": self.path}


def _normalize_zero(value: Any) -> Any:
    if isinstance(value, float):
        if value == 0.0:
            return 0
        if value.is_integer():
            return int(value)
    if isinstance(value, dict):
        return {key: _normalize_zero(item) for key, item in value.items()}
    if isinstance(value, (list, tuple)):
        return [_normalize_zero(item) for item in value]
    return value


def canonical_json(value: Any) -> str:
    return json.dumps(_normalize_zero(value), ensure_ascii=False, sort_keys=True, separators=(",", ":"), allow_nan=False)


def sha256_hex(text: str) -> str:
    return hashlib.sha256(text.encode("utf-8")).hexdigest()


def semantic_content(document: dict[str, Any]) -> dict[str, Any]:
    omitted = {"content_hash", "generated_at", "revision", "previous_revision", "artifacts"}
    return {key: value for key, value in document.items() if key not in omitted}


def content_hash(document: dict[str, Any]) -> str:
    return "sha256:" + sha256_hex(canonical_json(semantic_content(document)))


def report_identity(
    *,
    families: list[str],
    scope: dict[str, Any],
    period: dict[str, Any],
    options: dict[str, Any],
    template_ref: str,
) -> str:
    identity = {
        "schema_version": SCHEMA_VERSION,
        "families": sorted(set(families)),
        "scope": scope,
        "period": period,
        "options": options,
        "template_ref": template_ref,
    }
    return "sha256:" + sha256_hex(canonical_json(identity))


def normalize_scope(scope: dict[str, Any] | None) -> dict[str, Any]:
    if not isinstance(scope, dict):
        raise ReportValidationError("REPORT_SCOPE_INVALID", "Alcance requerido", path="/scope")
    result: dict[str, Any] = {}
    if scope.get("installation_ids"):
        raw_ids = scope["installation_ids"]
        if not isinstance(raw_ids, list) or any(not isinstance(item, str) or not item for item in raw_ids):
            raise ReportValidationError("REPORT_SCOPE_INVALID", "installation_ids debe ser lista de textos", path="/scope/installation_ids")
        ids = sorted(set(raw_ids))
        if len(ids) < 2:
            raise ReportValidationError("REPORT_SCOPE_INVALID", "Se requieren al menos dos instalaciones", path="/scope/installation_ids")
        if not scope.get("authorization_ref"):
            raise ReportValidationError("REPORT_AUTHORIZATION_REQUIRED", "Comparación multiinstalación sin autorización", path="/scope/authorization_ref")
        result["installation_ids"] = ids
        result["authorization_ref"] = str(scope["authorization_ref"])
    else:
        installation_id = str(scope.get("installation_id", ""))
        if not installation_id:
            raise ReportValidationError("REPORT_SCOPE_INVALID", "installation_id requerido", path="/scope/installation_id")
        result["installation_id"] = installation_id
    for key in ("asset_ids", "axis_ids", "boundary_ids", "circuit_ids"):
        if scope.get(key):
            raw = scope[key]
            if not isinstance(raw, list) or any(not isinstance(item, str) for item in raw):
                raise ReportValidationError("REPORT_SCOPE_INVALID", f"{key} debe ser lista de textos", path=f"/scope/{key}")
            result[key] = sorted(set(raw))
    for key in ("spatial_id", "scenario_ref"):
        if scope.get(key):
            result[key] = str(scope[key])
    return result


def normalize_period(period: dict[str, Any]) -> dict[str, Any]:
    try:
        validated = validate_period(period)
    except HistoryValidationError as error:
        raise ReportValidationError(error.code, str(error), path=error.path) from error
    return {
        "start": validated["start"],
        "end": validated["end"],
        "timezone": validated["timezone"],
        "semi_open": True,
        "granularity": validated["granularity"],
        "dst_fold": validated["dst_fold"],
        **({"shift_id": period["shift_id"]} if period.get("shift_id") else {}),
    }


def normalize_options(options: dict[str, Any] | None) -> dict[str, Any]:
    if options is not None and not isinstance(options, dict):
        raise ReportValidationError("REPORT_OPTION_INVALID", "options debe ser objeto", path="/options")
    data = options or {}
    correction = str(data.get("correction_state", "vigente"))
    if correction not in ("vigente", "historica", "todas"):
        raise ReportValidationError("REPORT_OPTION_INVALID", "correction_state inválido", path="/options/correction_state")
    result = {
        "include_simulated": bool(data.get("include_simulated", False)),
        "correction_state": correction,
        "detail": bool(data.get("detail", True)),
    }
    if data.get("reference_scenario_ref"):
        result["reference_scenario_ref"] = str(data["reference_scenario_ref"])
    if data.get("evaluation_scenario_ref"):
        result["evaluation_scenario_ref"] = str(data["evaluation_scenario_ref"])
    return result


def normalize_template(template: str | dict[str, Any] | None) -> dict[str, Any]:
    template_id = "operativo-turno"
    version = "1"
    if isinstance(template, str) and template:
        template_id = template
    elif isinstance(template, dict):
        template_id = str(template.get("template_id", template_id))
        version = str(template.get("version", version))
    definition = TEMPLATES.get(template_id)
    if definition is None:
        raise ReportValidationError("REPORT_TEMPLATE_INVALID", "Plantilla desconocida", path="/template")
    return {
        "template_id": template_id,
        "version": version,
        "locale": "es-CO",
        "branding": {"name": "ControlCore", "logo_ref": "local:controlcore.svg"},
        "title": definition["title"],
        "families": list(definition["families"]),
    }


def catalog() -> list[dict[str, Any]]:
    return [
        {
            "family": family,
            "title": definition["title"],
            "audiences": definition["audiences"],
            "periods": definition["periods"],
            "status": "disponible",
            "limitations": ["R-OPE-04 requiere una fuente de ciclos", "R-MAG-04 requiere tensión y corriente válidas"] if family in ("R-OPE-04", "R-MAG-04") else [],
        }
        for family, definition in FAMILIES.items()
        if definition.get("catalog_visible", True)
    ]


def templates() -> list[dict[str, Any]]:
    return [
        {
            "template_id": template_id,
            "title": definition["title"],
            "version": "1",
            "families": definition["families"],
            "audience": definition["audience"],
        }
        for template_id, definition in TEMPLATES.items()
        if definition.get("catalog_visible", True)
    ]


def _string(value: Any, path: str) -> str:
    if not isinstance(value, str):
        raise ReportValidationError("REPORT_SCHEMA_INVALID", "Se esperaba texto", path=path)
    return value


def _metric(metric: dict[str, Any], path: str) -> None:
    for key in ("metric_id", "label", "magnitude", "aggregation", "coverage", "quality", "data_mode", "sources"):
        if key not in metric:
            raise ReportValidationError("REPORT_SCHEMA_INVALID", f"Campo requerido: {key}", path=f"{path}/{key}")
    if metric["aggregation"] not in AGGREGATIONS:
        raise ReportValidationError("REPORT_AGGREGATION_INVALID", "Agregación inválida", path=f"{path}/aggregation")
    if metric["quality"] not in QUALITIES:
        raise ReportValidationError("REPORT_QUALITY_INVALID", "Calidad inválida", path=f"{path}/quality")
    if metric["data_mode"] not in DATA_MODES:
        raise ReportValidationError("REPORT_DATA_MODE_INVALID", "Modo de datos inválido", path=f"{path}/data_mode")
    value = metric.get("value")
    if value is not None:
        if not isinstance(value, str):
            raise ReportValidationError("REPORT_DECIMAL_INVALID", "El valor debe ser cadena decimal", path=f"{path}/value")
        try:
            decimal_text(value)
        except HistoryValidationError as error:
            raise ReportValidationError("REPORT_DECIMAL_INVALID", str(error), path=f"{path}/value") from error
        if not metric.get("unit"):
            raise ReportValidationError("REPORT_UNIT_MISSING", "Valor sin unidad", path=f"{path}/unit")
        if not metric.get("sources"):
            raise ReportValidationError("REPORT_SOURCE_MISSING", "Valor sin fuente", path=f"{path}/sources")
    coverage = metric.get("coverage")
    if coverage is not None:
        try:
            number = float(coverage)
        except (TypeError, ValueError) as error:
            raise ReportValidationError("REPORT_COVERAGE_INVALID", "Cobertura inválida", path=f"{path}/coverage") from error
        if not 0 <= number <= 1:
            raise ReportValidationError("REPORT_COVERAGE_INVALID", "Cobertura fuera de rango", path=f"{path}/coverage")


def validate_report(document: dict[str, Any]) -> dict[str, Any]:
    if not isinstance(document, dict):
        raise ReportValidationError("REPORT_SCHEMA_INVALID", "Informe debe ser objeto", path="/")
    for key in (
        "schema_version", "report_id", "revision", "content_hash", "generated_at",
        "generator", "template", "families", "scope", "period", "options",
        "summary", "sections", "data_quality", "provenance", "limitations",
    ):
        if key not in document:
            raise ReportValidationError("REPORT_SCHEMA_INVALID", f"Campo requerido: {key}", path=f"/{key}")
    if document["schema_version"] != SCHEMA_VERSION:
        raise ReportValidationError("REPORT_SCHEMA_UNSUPPORTED", "Versión de contrato no admitida", path="/schema_version")
    if not isinstance(document["families"], list) or not document["families"]:
        raise ReportValidationError("REPORT_FAMILIES_EMPTY", "Se requiere al menos una familia", path="/families")
    for family in document["families"]:
        if not isinstance(family, str) or family not in FAMILIES:
            raise ReportValidationError("REPORT_FAMILY_UNKNOWN", "Familia desconocida", path="/families")
    if not isinstance(document["period"], dict):
        raise ReportValidationError("REPORT_PERIOD_INVALID", "Período requerido", path="/period")
    try:
        validate_period(document["period"])
    except HistoryValidationError as error:
        raise ReportValidationError(error.code, str(error), path=error.path or "/period") from error
    if not isinstance(document["scope"], dict) or not isinstance(document["options"], dict):
        raise ReportValidationError("REPORT_SCHEMA_INVALID", "scope y options deben ser objetos", path="/")
    template = document["template"]
    if not isinstance(template, dict) or not isinstance(template.get("template_id"), str) or not isinstance(template.get("version"), str):
        raise ReportValidationError("REPORT_SCHEMA_INVALID", "template inválido", path="/template")
    if not isinstance(document["sections"], list) or not document["sections"]:
        raise ReportValidationError("REPORT_SECTIONS_EMPTY", "Se requiere al menos una sección", path="/sections")
    for index, section in enumerate(document["sections"]):
        if not isinstance(section, dict):
            raise ReportValidationError("REPORT_SCHEMA_INVALID", "Sección inválida", path=f"/sections/{index}")
        for key in ("section_id", "family", "title", "status", "metrics", "quality", "provenance"):
            if key not in section:
                raise ReportValidationError("REPORT_SCHEMA_INVALID", f"Campo requerido: {key}", path=f"/sections/{index}/{key}")
        if section["status"] not in STATUSES:
            raise ReportValidationError("REPORT_STATUS_INVALID", "Estado inválido", path=f"/sections/{index}/status")
        if not isinstance(section.get("metrics"), list):
            raise ReportValidationError("REPORT_SCHEMA_INVALID", "metrics debe ser lista", path=f"/sections/{index}/metrics")
        for metric_index, metric in enumerate(section.get("metrics", [])):
            if not isinstance(metric, dict):
                raise ReportValidationError("REPORT_SCHEMA_INVALID", "Métrica inválida", path=f"/sections/{index}/metrics/{metric_index}")
            _metric(metric, f"/sections/{index}/metrics/{metric_index}")
    try:
        expected = content_hash(document)
    except (TypeError, ValueError, KeyError, AttributeError) as error:
        raise ReportValidationError("REPORT_SCHEMA_INVALID", "Contenido no canonicalizable", path="/") from error
    if document["content_hash"] != expected:
        raise ReportValidationError("REPORT_HASH_MISMATCH", "content_hash no recalculable", path="/content_hash")
    try:
        expected_id = report_identity(
            families=document["families"],
            scope=document["scope"],
            period={key: document["period"][key] for key in ("start", "end", "timezone", "semi_open", "granularity", "dst_fold") if key in document["period"]},
            options=document["options"],
            template_ref=f"{template['template_id']}@{template['version']}",
        )
    except (TypeError, ValueError, KeyError, AttributeError) as error:
        raise ReportValidationError("REPORT_SCHEMA_INVALID", "Identidad no recalculable", path="/") from error
    if document["report_id"] != expected_id:
        raise ReportValidationError("REPORT_ID_MISMATCH", "report_id no recalculable", path="/report_id")
    return document


def generated_at_now() -> str:
    return datetime.now(timezone.utc).isoformat()
