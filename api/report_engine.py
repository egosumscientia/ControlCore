"""B40.2 deterministic report engine for the 16 ControlCore reports.

The engine only composes historical facts. It does not create control actions,
diagnoses or physical conclusions. Every value carries unit, coverage, quality,
data mode and source. Missing data is ``null`` with a declared status.
"""

from __future__ import annotations

from datetime import datetime, timezone
from decimal import Decimal, InvalidOperation
from typing import Any, Callable

from history_contract import MAGNITUDES, QUALITIES, bucket_end, decimal_text, parse_instant
from report_contract import (
    FAMILIES,
    ReportValidationError,
    canonical_json,
    content_hash,
    normalize_options,
    normalize_period,
    normalize_scope,
    normalize_template,
    report_identity,
    sha256_hex,
    validate_report,
)

ELECTRICAL = ["current_a", "bus_voltage_v"]
MECHANICAL = ["speed_rpm", "position_rad", "torque_reference_nm"]
THERMAL = ["motor_temperature_c", "power_temperature_c"]
ALL_MAGNITUDES = ELECTRICAL + MECHANICAL + THERMAL

MAGNITUDE_LABELS = {
    "current_a": "Corriente",
    "bus_voltage_v": "Tensión de bus",
    "speed_rpm": "Velocidad",
    "position_rad": "Posición",
    "torque_reference_nm": "Par de referencia",
    "motor_temperature_c": "Temperatura del motor",
    "power_temperature_c": "Temperatura de potencia",
    "d_current_a": "Corriente d",
    "q_current_a": "Corriente q",
    "field_current_a": "Corriente de campo",
}

QUALITY_RANK = {quality: index for index, quality in enumerate(("valida", "parcial", "no_valida", "no_calculable"))}


def _dec(value: Any) -> Decimal | None:
    if value is None:
        return None
    try:
        return Decimal(str(value))
    except (InvalidOperation, ValueError):
        return None


def _text(value: Decimal | None) -> str | None:
    return None if value is None else decimal_text(value)


def _seconds(value: str | None) -> Decimal:
    parsed = _dec(value)
    return parsed if parsed is not None else Decimal("0")


def _worst(qualities: list[str]) -> str:
    if not qualities:
        return "no_calculable"
    return max(qualities, key=lambda item: QUALITY_RANK.get(item, 3))


class ReportBuilder:
    def __init__(
        self,
        store,
        request: dict[str, Any],
        *,
        actor: str = "api",
        spatial_resolver: Callable[[str], dict[str, Any]] | None = None,
    ) -> None:
        self.store = store
        self.request = request
        self.actor = actor
        self.spatial_resolver = spatial_resolver
        self._series_cache: dict[str, list[dict[str, Any]]] = {}
        self._stats_cache: dict[str, Any] | None = None
        self._power_cache: list[dict[str, Any]] | None = None

    # ---- normalization ---------------------------------------------------
    def _prepare(self) -> None:
        template_input = self.request.get("template")
        self.template = normalize_template(template_input)
        families = self.request.get("families") or []
        if not families:
            families = self.template["families"]
        if families == ["all"] or families == "all":
            families = list(FAMILIES)
        self.families = sorted({str(item) for item in families})
        unknown = [item for item in self.families if item not in FAMILIES]
        if unknown:
            raise ReportValidationError("REPORT_FAMILY_UNKNOWN", "Familia desconocida", path="/families")
        self.scope = normalize_scope(self.request.get("scope"))
        self.period = normalize_period(self.request.get("period"))
        self.options = normalize_options(self.request.get("options"))
        if self.scope.get("spatial_id") and self.spatial_resolver:
            resolved = self.spatial_resolver(self.scope["spatial_id"])
            if resolved:
                installation_id = resolved.get("installation_id")
                if installation_id and not self.scope.get("installation_id"):
                    self.scope["installation_id"] = installation_id
                if resolved.get("asset_ids"):
                    self.scope["asset_ids"] = sorted(
                        set(self.scope.get("asset_ids", [])) | set(resolved["asset_ids"])
                    )
        self.installation_id = self.scope.get("installation_id") or (
            self.scope.get("installation_ids") or ["lab"]
        )[0]
        self.asset_ids = self.scope.get("asset_ids")
        self.start = parse_instant(self.period["start"])
        self.end = parse_instant(self.period["end"])
        self.duration_s = max(Decimal("0"), Decimal(str((self.end - self.start).total_seconds())))
        self.identity_period = {
            key: self.period[key]
            for key in ("start", "end", "timezone", "semi_open", "granularity", "dst_fold")
            if key in self.period
        }
        self.template_ref = f"{self.template['template_id']}@{self.template['version']}"

    # ---- data ------------------------------------------------------------
    @property
    def stats(self) -> dict[str, Any]:
        if self._stats_cache is None:
            self._stats_cache = self.store.sample_statistics(
                installation_id=self.installation_id,
                asset_ids=self.asset_ids,
                magnitudes=ALL_MAGNITUDES,
                start_wall=self.period["start"],
                end_wall=self.period["end"],
            )
        return self._stats_cache

    @property
    def states(self) -> list[dict[str, Any]]:
        page = self.store.query_states(
            installation_id=self.installation_id,
            asset_ids=self.asset_ids,
            start_wall=self.period["start"],
            end_wall=self.period["end"],
            limit=5000,
        )
        return page["records"]

    @property
    def events(self) -> list[dict[str, Any]]:
        page = self.store.query_events(
            installation_id=self.installation_id,
            asset_ids=self.asset_ids,
            start_wall=self.period["start"],
            end_wall=self.period["end"],
            limit=5000,
        )
        return page["records"]

    @property
    def power_pairs(self) -> list[dict[str, Any]]:
        if self._power_cache is None:
            self._power_cache = self.store.paired_power(
                installation_id=self.installation_id,
                asset_ids=self.asset_ids,
                start_wall=self.period["start"],
                end_wall=self.period["end"],
            )
        return self._power_cache

    def _series(self, magnitude: str, method: str = "mean") -> list[dict[str, Any]]:
        key = f"{magnitude}:{method}"
        if key not in self._series_cache:
            granularity = self.period["granularity"]
            if granularity in ("none", "custom") or str(granularity).startswith("custom:"):
                granularity = "day"
            self._series_cache[key] = self.store.sample_series(
                installation_id=self.installation_id,
                asset_ids=self.asset_ids,
                magnitudes=[magnitude],
                start_wall=self.period["start"],
                end_wall=self.period["end"],
                granularity=granularity,
                timezone_name=self.period["timezone"],
                method=method,
            )
        return self._series_cache[key]

    def _summary_from(self, intervals: list[dict[str, Any]], start: datetime, end: datetime) -> dict[str, Any]:
        summary: dict[str, dict[str, Decimal]] = {}
        transitions: list[dict[str, Any]] = []
        ordered = sorted(intervals, key=lambda item: (str(item.get("asset_id")), str(item.get("start_at")), int(item.get("start_ns", 0))))
        previous: dict[str, dict[str, Any]] = {}
        for interval in ordered:
            try:
                left = max(parse_instant(str(interval["start_at"])), start)
                right = min(parse_instant(str(interval["end_at"])), end)
            except Exception:
                continue
            if right <= left:
                continue
            asset = str(interval.get("asset_id", "sin_identidad"))
            seconds = Decimal(str((right - left).total_seconds()))
            bucket = summary.setdefault(asset, {"observed": Decimal("0")})
            bucket["observed"] += seconds
            state = str(interval.get("state", "UNKNOWN"))
            bucket[state] = bucket.get(state, Decimal("0")) + seconds
            prior = previous.get(asset)
            if prior is not None and str(prior.get("state")) != state:
                transitions.append(
                    {
                        "asset_id": asset,
                        "from": str(prior.get("state")),
                        "to": state,
                        "at": str(interval["start_at"]),
                        "duration_s": str(prior.get("duration", "")),
                    }
                )
            previous[asset] = {"state": state, "duration": decimal_text(seconds)}
        return {"by_asset": summary, "transitions": transitions}

    def _state_summary(self) -> dict[str, Any]:
        return self._summary_from(self.states, self.start, self.end)

    def _previous_state_summary(self) -> tuple[dict[str, Any], datetime, datetime]:
        duration = self.end - self.start
        previous_end = self.start
        previous_start = previous_end - duration
        page = self.store.query_states(
            installation_id=self.installation_id,
            asset_ids=self.asset_ids,
            start_wall=previous_start.isoformat(),
            end_wall=previous_end.isoformat(),
            limit=5000,
        )
        return self._summary_from(page["records"], previous_start, previous_end), previous_start, previous_end

    def _asset_names(self) -> dict[str, str]:
        return {asset_id: asset_id for asset_id in (self.asset_ids or [])}

    def _session_sample_count(self, session_id: str) -> int:
        stats = self.store.sample_statistics(
            installation_id=self.installation_id,
            asset_ids=self.asset_ids,
            magnitudes=["current_a"],
            start_wall=self.period["start"],
            end_wall=self.period["end"],
            session_id=session_id,
        )
        return int(stats.get("current_a", {}).get("valid", 0))

    def _session_ids(self) -> list[str]:
        result = []
        for session in self.store.list_sessions(500):
            if str(session.get("installation_id", "")) != self.installation_id:
                continue
            try:
                started = parse_instant(str(session["started_at"]))
                ended = parse_instant(str(session["ended_at"])) if session.get("ended_at") else self.end
            except Exception:
                continue
            if ended > self.start and started < self.end:
                result.append(str(session.get("session_id", "")))
        return sorted(set(result))

    # ---- factories -------------------------------------------------------
    def _metric(
        self,
        metric_id: str,
        label: str,
        magnitude: str,
        unit: str,
        aggregation: str,
        value: Any,
        *,
        coverage: Any = None,
        quality: str | None = None,
        data_mode: str | None = None,
        sources: list[dict[str, Any]] | None = None,
        limitations: list[str] | None = None,
        denominator: Any = None,
        support: dict[str, str] | None = None,
    ) -> dict[str, Any]:
        text = None if value is None else (_text(value) if isinstance(value, Decimal) else str(value))
        if isinstance(coverage, Decimal):
            coverage_text = decimal_text(coverage)
        elif coverage is None:
            coverage_text = None
        else:
            coverage_text = str(coverage)
        if text is None:
            quality = "no_calculable"
        elif quality is None:
            quality = "valida"
        if data_mode is None:
            data_mode = "desconocido"
        if sources is None:
            sources = [{"kind": "history", "ref": f"{self.installation_id}:{magnitude}"}] if text is not None else []
        return {
            "metric_id": metric_id,
            "label": label,
            "magnitude": magnitude,
            "unit": unit,
            "aggregation": aggregation,
            "value": text,
            "coverage": coverage_text,
            "quality": quality,
            "data_mode": data_mode,
            "denominator": None if denominator is None else (_text(denominator) if isinstance(denominator, Decimal) else str(denominator)),
            "uncertainty": {"status": "no_cuantificada", "value": None, "unit": None, "method_ref": None},
            "support": support or {"start": self.period["start"], "end": self.period["end"]},
            "sources": sources,
            "limitations": limitations or [],
        }

    def _stats_metric(self, magnitude: str, field: str, aggregation: str, label: str) -> dict[str, Any]:
        stat = self.stats.get(magnitude)
        if not stat:
            return self._metric(f"{magnitude}.{field}", label, magnitude, MAGNITUDES[magnitude], aggregation, None, limitations=["sin_muestras"])
        return self._metric(
            f"{magnitude}.{field}",
            label,
            magnitude,
            MAGNITUDES[magnitude],
            aggregation,
            stat.get(field) if field != "count" else stat.get("valid"),
            coverage=stat.get("coverage"),
            quality=stat.get("quality"),
            data_mode=stat.get("data_mode"),
            limitations=[] if stat.get("valid") else ["sin_muestras_validas"],
        )

    def _series_object(self, magnitude: str, method: str = "mean") -> dict[str, Any]:
        points = self._series(magnitude, method)
        granularity = self.period["granularity"]
        if granularity in ("none", "custom") or str(granularity).startswith("custom:"):
            granularity = "day"
        output = []
        for point in points:
            try:
                start_value = parse_instant(str(point["bucket_start"]))
                end_value = bucket_end(start_value, granularity, self.period["timezone"])
            except Exception:
                start_value = str(point["bucket_start"])
                end_value = start_value
            output.append(
                {
                    "start": start_value.isoformat() if hasattr(start_value, "isoformat") else str(start_value),
                    "end": end_value.isoformat() if hasattr(end_value, "isoformat") else str(end_value),
                    "value": point.get("value"),
                    "count": point.get("count", 0),
                    "coverage": point.get("coverage"),
                    "quality": point.get("quality", "no_calculable"),
                }
            )
        return {
            "series_id": f"{magnitude}.{method}",
            "metric_id": magnitude,
            "unit": MAGNITUDES[magnitude],
            "granularity": self.period["granularity"],
            "method": method,
            "points": output,
            "truncated": False,
            "cursor": None,
        }

    def _table(self, table_id: str, title: str, columns: list[dict[str, Any]], rows: list[dict[str, Any]]) -> dict[str, Any]:
        return {
            "table_id": table_id,
            "title": title,
            "columns": columns,
            "rows": rows,
            "truncated": False,
            "row_count": len(rows),
        }

    def _section(
        self,
        family: str,
        metrics: list[dict[str, Any]],
        *,
        series: list[dict[str, Any]] | None = None,
        tables: list[dict[str, Any]] | None = None,
        findings: list[dict[str, Any]] | None = None,
        limitations: list[str] | None = None,
        status: str | None = None,
        quality: str | None = None,
    ) -> dict[str, Any]:
        if status is None:
            if all(metric.get("value") is None for metric in metrics):
                status = "vacio"
            elif any(metric.get("value") is None for metric in metrics):
                status = "parcial"
            else:
                coverages = [float(metric["coverage"]) for metric in metrics if metric.get("coverage") is not None]
                qualities = [str(metric.get("quality", "no_calculable")) for metric in metrics]
                if (coverages and min(coverages) < 1.0) or any(quality != "valida" for quality in qualities):
                    status = "parcial"
                else:
                    status = "completo"
        if quality is None:
            quality = _worst([str(metric.get("quality", "no_calculable")) for metric in metrics])
        return {
            "section_id": family.lower(),
            "family": family,
            "title": FAMILIES[family]["title"],
            "status": status,
            "period": self.period,
            "scope": self.scope,
            "metrics": metrics,
            "series": series or [],
            "tables": tables or [],
            "findings": findings or [],
            "quality": {
                "coverage": metrics[0].get("coverage") if metrics else None,
                "gaps": [],
                "excluded": 0,
                "conflicts": 0,
            },
            "limitations": limitations or [],
            "provenance": {
                "sessions": [],
                "sources": [source for metric in metrics for source in metric.get("sources", [])],
            },
        }

    def _alarm_findings(self, limit: int = 30) -> list[dict[str, Any]]:
        findings = []
        for event in self.events:
            event_type = str(event.get("event_type", ""))
            if event_type not in ("alarm_activation", "alarm_acknowledged", "alarm_resolved", "fault", "protection", "recovery"):
                continue
            findings.append(
                {
                    "finding_id": f"event:{event.get('source_event_id', '')}",
                    "kind": "proteccion" if event_type in ("protection", "fault") else ("recuperacion" if event_type == "recovery" else "evento"),
                    "severity": str(event.get("severity", "")) or None,
                    "state": str(event.get("state", "")),
                    "start": str(event.get("wall_time", "")),
                    "end": None,
                    "title": {
                        "alarm_activation": "Alarma activada",
                        "alarm_acknowledged": "Alarma reconocida",
                        "alarm_resolved": "Alarma resuelta",
                        "fault": "Falla registrada",
                        "protection": "Protección registrada",
                        "recovery": "Recuperación registrada",
                    }.get(event_type, event_type),
                    "description": str(event.get("code", "")),
                    "evidence_refs": [str(event.get("source_event_id", ""))],
                    "limitations": ["sin_causa_demostrada"],
                    "human_review": None,
                }
            )
            if len(findings) >= limit:
                break
        return findings

    # ---- families --------------------------------------------------------
    def _section_operations(self, family: str) -> dict[str, Any]:
        if not self.states:
            metrics = [
                self._metric("observed_time", "Tiempo observado", "time", "s", "sum", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("running_time", "Tiempo en marcha", "time", "s", "sum", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("starts", "Arranques", "count", "count", "count", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("stops", "Paradas", "count", "count", "count", None, limitations=["sin_intervalos_de_estado"]),
            ]
            return self._section(family, metrics, status="vacio", limitations=["sin_intervalos_de_estado"])
        summary = self._state_summary()
        by_asset = summary["by_asset"]
        running = sum((bucket.get("RUNNING", Decimal("0")) for bucket in by_asset.values()), Decimal("0"))
        stopped = sum((bucket.get("STOPPING", Decimal("0")) + bucket.get("FAULT", Decimal("0")) + bucket.get("RECOVERY", Decimal("0")) for bucket in by_asset.values()), Decimal("0"))
        off = sum((bucket.get("DISABLED", Decimal("0")) + bucket.get("BOOT", Decimal("0")) + bucket.get("SELF_TEST", Decimal("0")) for bucket in by_asset.values()), Decimal("0"))
        observed = sum((bucket.get("observed", Decimal("0")) for bucket in by_asset.values()), Decimal("0"))
        starts = sum(1 for item in summary["transitions"] if item["to"] == "RUNNING" and item["from"] in ("READY", "ENABLED"))
        stops = sum(1 for item in summary["transitions"] if item["from"] == "RUNNING" and item["to"] in ("STOPPING", "FAULT"))
        alarm_activations = sum(1 for event in self.events if event.get("event_type") == "alarm_activation")
        alarm_resolved = sum(1 for event in self.events if event.get("event_type") == "alarm_resolved")
        coverage = min(Decimal("1"), observed / self.duration_s) if self.duration_s > 0 else None
        source = [{"kind": "history", "ref": "state_intervals"}]
        metrics = [
            self._metric("observed_time", "Tiempo observado", "time", "s", "sum", observed, coverage=coverage, sources=source),
            self._metric("running_time", "Tiempo en marcha", "time", "s", "sum", running, coverage=coverage, sources=source),
            self._metric("stopped_time", "Tiempo detenido", "time", "s", "sum", stopped, coverage=coverage, sources=source),
            self._metric("off_time", "Fuera de servicio", "time", "s", "sum", off, coverage=coverage, sources=source),
            self._metric("starts", "Arranques", "count", "count", "count", str(starts), coverage=coverage, sources=source),
            self._metric("stops", "Paradas", "count", "count", "count", str(stops), coverage=coverage, sources=source),
            self._metric("alarm_activations", "Alarmas activadas", "count", "count", "count", str(alarm_activations), coverage=coverage, sources=[{"kind": "event_log", "ref": "alarm_activation"}]),
            self._metric("alarm_resolved", "Alarmas resueltas", "count", "count", "count", str(alarm_resolved), coverage=coverage, sources=[{"kind": "event_log", "ref": "alarm_resolved"}]),
        ]
        rows = []
        for asset, bucket in sorted(by_asset.items()):
            rows.append(
                {
                    "asset_id": asset,
                    "running_s": decimal_text(bucket.get("RUNNING", Decimal("0"))),
                    "stopped_s": decimal_text(bucket.get("STOPPING", Decimal("0")) + bucket.get("FAULT", Decimal("0")) + bucket.get("RECOVERY", Decimal("0"))),
                    "off_s": decimal_text(bucket.get("DISABLED", Decimal("0")) + bucket.get("BOOT", Decimal("0")) + bucket.get("SELF_TEST", Decimal("0"))),
                    "observed_s": decimal_text(bucket.get("observed", Decimal("0"))),
                }
            )
        tables = [self._table("assets_operational", "Resumen por equipo", [
            {"key": "asset_id", "label": "Equipo", "type": "string", "unit": None},
            {"key": "running_s", "label": "Marcha", "type": "decimal", "unit": "s"},
            {"key": "stopped_s", "label": "Detenido", "type": "decimal", "unit": "s"},
            {"key": "off_s", "label": "Fuera de servicio", "type": "decimal", "unit": "s"},
            {"key": "observed_s", "label": "Observado", "type": "decimal", "unit": "s"},
        ], rows)]
        return self._section(family, metrics, tables=tables, findings=self._alarm_findings(20), limitations=["sin_interpretacion_de_causa"])

    def _section_availability(self) -> dict[str, Any]:
        if not self.states:
            metrics = [
                self._metric("availability", "Disponibilidad operativa", "ratio", "%", "mean", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("state_coverage", "Cobertura de estado", "ratio", "%", "mean", None, limitations=["sin_intervalos_de_estado"]),
            ]
            return self._section("R-OPE-02", metrics, status="vacio", limitations=["sin_intervalos_de_estado"])
        summary = self._state_summary()
        by_asset = summary["by_asset"]
        running = sum((bucket.get("RUNNING", Decimal("0")) for bucket in by_asset.values()), Decimal("0"))
        stopped = sum((bucket.get("STOPPING", Decimal("0")) + bucket.get("FAULT", Decimal("0")) + bucket.get("RECOVERY", Decimal("0")) for bucket in by_asset.values()), Decimal("0"))
        observed = sum((bucket.get("observed", Decimal("0")) for bucket in by_asset.values()), Decimal("0"))
        denominator = running + stopped
        availability = None if denominator == 0 else running / denominator * Decimal("100")
        coverage = min(Decimal("1"), observed / self.duration_s) if self.duration_s > 0 else None
        unclassified = max(Decimal("0"), self.duration_s - observed)
        faults = sum(1 for event in self.events if event.get("event_type") == "fault")
        mtbf = None if faults == 0 or running == 0 else (running / Decimal("3600")) / Decimal(faults)
        previous_summary, previous_start, previous_end = self._previous_state_summary()
        previous_by_asset = previous_summary["by_asset"]
        previous_running = sum((bucket.get("RUNNING", Decimal("0")) for bucket in previous_by_asset.values()), Decimal("0"))
        previous_stopped = sum((bucket.get("STOPPING", Decimal("0")) + bucket.get("FAULT", Decimal("0")) + bucket.get("RECOVERY", Decimal("0")) for bucket in previous_by_asset.values()), Decimal("0"))
        previous_denominator = previous_running + previous_stopped
        previous_availability = None if previous_denominator == 0 else previous_running / previous_denominator * Decimal("100")
        difference = None if availability is None or previous_availability is None else availability - previous_availability
        metrics = [
            self._metric("availability", "Disponibilidad operativa", "ratio", "%", "mean", availability, coverage=coverage, denominator=denominator, sources=[{"kind": "history", "ref": "state_intervals"}], limitations=["no_es_produccion_ni_oee"]),
            self._metric("previous_availability", "Disponibilidad del período anterior", "ratio", "%", "mean", previous_availability, coverage=None, sources=[{"kind": "history", "ref": "state_intervals"}], support={"start": previous_start.isoformat(), "end": previous_end.isoformat()}, limitations=[] if previous_availability is not None else ["sin_periodo_anterior"]),
            self._metric("availability_difference", "Diferencia de disponibilidad", "ratio", "%", "difference", difference, coverage=None, sources=[{"kind": "history", "ref": "state_intervals"}], limitations=["comparacion_descriptiva_sin_causalidad"]),
            self._metric("state_coverage", "Cobertura de estado", "ratio", "%", "mean", (coverage * Decimal("100")) if coverage is not None else None, coverage=coverage, sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("unclassified_time", "Tiempo no clasificado", "time", "s", "sum", unclassified, coverage=coverage, sources=[{"kind": "history", "ref": "state_intervals"}], limitations=["hueco_no_es_parada"]),
            self._metric("mtbf", "Tiempo medio entre fallas", "time", "h", "mean", mtbf, coverage=coverage, sources=[{"kind": "event_log", "ref": "fault"}], limitations=["solo_fallas_registradas"]),
            self._metric("mttr", "Tiempo medio de reparación", "time", "h", "mean", None, limitations=["sin_duracion_de_reparacion_verificable"]),
        ]
        rows = []
        for asset, bucket in sorted(by_asset.items()):
            asset_running = bucket.get("RUNNING", Decimal("0"))
            asset_stopped = bucket.get("STOPPING", Decimal("0")) + bucket.get("FAULT", Decimal("0")) + bucket.get("RECOVERY", Decimal("0"))
            asset_den = asset_running + asset_stopped
            rows.append({
                "asset_id": asset,
                "availability_pct": decimal_text(asset_running / asset_den * Decimal("100")) if asset_den else None,
                "running_s": decimal_text(asset_running),
                "stopped_s": decimal_text(asset_stopped),
            })
        tables = [self._table("availability_by_asset", "Disponibilidad por equipo", [
            {"key": "asset_id", "label": "Equipo", "type": "string", "unit": None},
            {"key": "availability_pct", "label": "Disponibilidad", "type": "decimal", "unit": "%"},
            {"key": "running_s", "label": "Marcha", "type": "decimal", "unit": "s"},
            {"key": "stopped_s", "label": "Detenido", "type": "decimal", "unit": "s"},
        ], rows)]
        return self._section("R-OPE-02", metrics, tables=tables, limitations=["no_es_produccion_ni_oee", "sin_causa_de_parada"])

    def _section_starts_stops(self) -> dict[str, Any]:
        if not self.states:
            metrics = [
                self._metric("starts", "Arranques", "count", "count", "count", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("stops", "Paradas", "count", "count", "count", None, limitations=["sin_intervalos_de_estado"]),
            ]
            return self._section("R-OPE-03", metrics, status="vacio", limitations=["sin_intervalos_de_estado"])
        summary = self._state_summary()
        transitions = summary["transitions"]
        rows = [
            {
                "asset_id": item["asset_id"],
                "at": item["at"],
                "from_state": item["from"],
                "to_state": item["to"],
            }
            for item in transitions[:200]
        ]
        starts = sum(1 for item in transitions if item["to"] == "RUNNING" and item["from"] in ("READY", "ENABLED"))
        stops = sum(1 for item in transitions if item["from"] == "RUNNING" and item["to"] in ("STOPPING", "FAULT"))
        metrics = [
            self._metric("starts", "Arranques", "count", "count", "count", str(starts), sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("stops", "Paradas", "count", "count", "count", str(stops), sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("transitions", "Transiciones registradas", "count", "count", "count", str(len(transitions)), sources=[{"kind": "history", "ref": "state_intervals"}]),
        ]
        tables = [self._table("transitions", "Arranques y paradas", [
            {"key": "asset_id", "label": "Equipo", "type": "string", "unit": None},
            {"key": "at", "label": "Fecha y hora", "type": "timestamp", "unit": None},
            {"key": "from_state", "label": "Estado anterior", "type": "string", "unit": None},
            {"key": "to_state", "label": "Estado nuevo", "type": "string", "unit": None},
        ], rows)]
        status = "vacio" if not transitions else "completo"
        return self._section("R-OPE-03", metrics, tables=tables, status=status, limitations=["sin_causa_de_parada"])

    def _section_cycles(self) -> dict[str, Any]:
        cycles = [event for event in self.events if event.get("event_type") == "cycle"]
        metrics = [
            self._metric("cycles", "Ciclos", "count", "count", "count", str(len(cycles)) if cycles else None, sources=[{"kind": "event_log", "ref": "cycle"}] if cycles else [], limitations=[] if cycles else ["fuente_de_ciclos_no_disponible"]),
        ]
        status = "completo" if cycles else "no_disponible"
        return self._section("R-OPE-04", metrics, status=status, limitations=["no_se_infiere_ciclo_desde_arranques"] if not cycles else [])

    def _section_magnitudes(self, family: str, magnitudes: list[str]) -> dict[str, Any]:
        metrics = []
        for magnitude in magnitudes:
            label = MAGNITUDE_LABELS.get(magnitude, magnitude)
            metrics.extend([
                self._stats_metric(magnitude, "mean", "mean", f"{label} media"),
                self._stats_metric(magnitude, "minimum", "min", f"{label} mínima"),
                self._stats_metric(magnitude, "maximum", "max", f"{label} máxima"),
                self._stats_metric(magnitude, "p95", "max", f"{label} p95"),
            ])
        series = [self._series_object(magnitude) for magnitude in magnitudes]
        rows = []
        for magnitude in magnitudes:
            stat = self.stats.get(magnitude, {})
            rows.append({
                "magnitude": magnitude,
                "unit": MAGNITUDES[magnitude],
                "count": str(stat.get("valid", 0)),
                "min": stat.get("minimum"),
                "max": stat.get("maximum"),
                "mean": stat.get("mean"),
                "p95": stat.get("p95"),
                "coverage": stat.get("coverage"),
                "quality": stat.get("quality", "no_calculable"),
            })
        tables = [self._table("magnitude_summary", "Resumen de magnitudes", [
            {"key": "magnitude", "label": "Magnitud", "type": "string", "unit": None},
            {"key": "unit", "label": "Unidad", "type": "string", "unit": None},
            {"key": "count", "label": "Muestras válidas", "type": "integer", "unit": None},
            {"key": "min", "label": "Mínimo", "type": "decimal", "unit": None},
            {"key": "max", "label": "Máximo", "type": "decimal", "unit": None},
            {"key": "mean", "label": "Media", "type": "decimal", "unit": None},
            {"key": "p95", "label": "p95", "type": "decimal", "unit": None},
            {"key": "coverage", "label": "Cobertura", "type": "decimal", "unit": None},
            {"key": "quality", "label": "Calidad", "type": "string", "unit": None},
        ], rows)]
        return self._section(family, metrics, series=series, tables=tables, limitations=["sin_causa_ni_diagnostico"])

    def _section_power(self) -> dict[str, Any]:
        pairs = self.power_pairs
        if not pairs:
            metrics = [
                self._metric("power_mean", "Potencia media", "power", "W", "mean", None, limitations=["sin_pares_tension_corriente_validos"]),
                self._metric("energy", "Energía", "energy", "Wh", "sum", None, limitations=["sin_integracion_valida"]),
            ]
            return self._section("R-MAG-04", metrics, status="no_disponible", limitations=["sin_pares_tension_corriente_validos", "sin_factor_de_potencia_inventado"])
        powers = [Decimal(str(item["power_w"])) for item in pairs if item.get("power_w") is not None]
        stats = self._stats_values(powers)
        energy = Decimal("0")
        valid_intervals = 0
        ordered = sorted(pairs, key=lambda item: int(item["time_ns"]))
        for previous, current in zip(ordered, ordered[1:]):
            delta_s = Decimal(str((int(current["time_ns"]) - int(previous["time_ns"])) / 1_000_000_000))
            if delta_s <= 0 or delta_s > 5:
                continue
            energy += Decimal(str(previous["power_w"])) * delta_s / Decimal("3600")
            valid_intervals += 1
        coverage = Decimal(valid_intervals) / Decimal(max(1, len(ordered) - 1))
        source = [{"kind": "history", "ref": "current_a:bus_voltage_v"}]
        metrics = [
            self._metric("power_mean", "Potencia media", "power", "W", "mean", stats.get("mean"), coverage=coverage, sources=source, limitations=["estimacion_v_i"]),
            self._metric("power_max", "Potencia máxima", "power", "W", "max", stats.get("maximum"), coverage=coverage, sources=source, limitations=["estimacion_v_i"]),
            self._metric("energy", "Energía", "energy", "Wh", "sum", energy, coverage=coverage, sources=source, limitations=["integracion_sobre_intervalos_validos", "sin_extrapolacion"]),
        ]
        rows = [{"metric": "Potencia media", "value": stats.get("mean"), "unit": "W"}, {"metric": "Energía", "value": decimal_text(energy), "unit": "Wh"}]
        tables = [self._table("power_summary", "Potencia y energía", [
            {"key": "metric", "label": "Indicador", "type": "string", "unit": None},
            {"key": "value", "label": "Valor", "type": "decimal", "unit": None},
            {"key": "unit", "label": "Unidad", "type": "string", "unit": None},
        ], rows)]
        return self._section("R-MAG-04", metrics, tables=tables, limitations=["estimacion_v_i", "sin_factor_de_potencia_inventado"])

    @staticmethod
    def _stats_values(values: list[Decimal]) -> dict[str, str | None]:
        if not values:
            return {"mean": None, "minimum": None, "maximum": None}
        return {
            "mean": decimal_text(sum(values, Decimal("0")) / Decimal(len(values))),
            "minimum": decimal_text(min(values)),
            "maximum": decimal_text(max(values)),
        }

    def _section_alarms(self, family: str, kinds: tuple[str, ...]) -> dict[str, Any]:
        selected = [event for event in self.events if event.get("event_type") in kinds]
        activations = sum(1 for event in selected if event.get("event_type") == "alarm_activation")
        acknowledgements = sum(1 for event in selected if event.get("event_type") == "alarm_acknowledged")
        resolutions = sum(1 for event in selected if event.get("event_type") == "alarm_resolved")
        metrics = [
            self._metric("alarm_activations", "Activaciones", "count", "count", "count", str(activations), sources=[{"kind": "event_log", "ref": "alarm_activation"}]),
            self._metric("alarm_acknowledged", "Reconocimientos", "count", "count", "count", str(acknowledgements), sources=[{"kind": "event_log", "ref": "alarm_acknowledged"}]),
            self._metric("alarm_resolved", "Resoluciones", "count", "count", "count", str(resolutions), sources=[{"kind": "event_log", "ref": "alarm_resolved"}]),
        ]
        rows = [
            {
                "at": str(event.get("wall_time", "")),
                "type": str(event.get("event_type", "")),
                "severity": str(event.get("severity", "")),
                "code": str(event.get("code", "")),
                "state": str(event.get("state", "")),
            }
            for event in selected[:200]
        ]
        tables = [self._table("events", "Eventos registrados", [
            {"key": "at", "label": "Fecha y hora", "type": "timestamp", "unit": None},
            {"key": "type", "label": "Tipo", "type": "string", "unit": None},
            {"key": "severity", "label": "Severidad", "type": "string", "unit": None},
            {"key": "code", "label": "Código", "type": "string", "unit": None},
            {"key": "state", "label": "Estado", "type": "string", "unit": None},
        ], rows)]
        status = "vacio" if not selected else "completo"
        return self._section(family, metrics, tables=tables, findings=self._alarm_findings(30), status=status, limitations=["sin_causa_demostrada", "reconocida_no_es_resuelta"])

    def _section_equipment(self) -> dict[str, Any]:
        operations = self._section_operations("R-ACT-01")
        metrics = list(operations["metrics"])
        for magnitude in ("current_a", "speed_rpm", "motor_temperature_c"):
            metrics.append(self._stats_metric(magnitude, "mean", "mean", f"{MAGNITUDE_LABELS[magnitude]} media"))
        series = [self._series_object(magnitude) for magnitude in ("speed_rpm", "current_a", "motor_temperature_c")]
        tables = operations["tables"]
        return self._section("R-ACT-01", metrics, series=series, tables=tables, findings=operations["findings"], limitations=["sin_diagnostico_fisico"])

    def _section_axis(self) -> dict[str, Any]:
        metrics = []
        for magnitude in ("speed_rpm", "position_rad", "torque_reference_nm"):
            metrics.extend([
                self._stats_metric(magnitude, "mean", "mean", f"{MAGNITUDE_LABELS[magnitude]} media"),
                self._stats_metric(magnitude, "maximum", "max", f"{MAGNITUDE_LABELS[magnitude]} máxima"),
            ])
        series = [self._series_object("speed_rpm"), self._series_object("position_rad")]
        status = "vacio" if all(metric.get("value") is None for metric in metrics) else "parcial"
        return self._section("R-ACT-02", metrics, series=series, status=status, limitations=["sin_metrica_de_sincronizacion_si_no_existe"])

    def _section_installation(self) -> dict[str, Any]:
        if not self.states:
            metrics = [self._metric("assets", "Equipos con datos", "count", "count", "count", None, limitations=["sin_intervalos_de_estado"])]
            return self._section("R-ACT-03", metrics, status="vacio", limitations=["sin_intervalos_de_estado"])
        summary = self._state_summary()
        rows = []
        for asset, bucket in sorted(summary["by_asset"].items()):
            running = bucket.get("RUNNING", Decimal("0"))
            stopped = bucket.get("STOPPING", Decimal("0")) + bucket.get("FAULT", Decimal("0")) + bucket.get("RECOVERY", Decimal("0"))
            denominator = running + stopped
            rows.append({
                "asset_id": asset,
                "running_s": decimal_text(running),
                "stopped_s": decimal_text(stopped),
                "availability_pct": decimal_text(running / denominator * Decimal("100")) if denominator else None,
            })
        metrics = [
            self._metric("assets", "Equipos con datos", "count", "count", "count", str(len(summary["by_asset"])), sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("running_time", "Tiempo en marcha agregado", "time", "s", "sum", sum((bucket.get("RUNNING", Decimal("0")) for bucket in summary["by_asset"].values()), Decimal("0")), sources=[{"kind": "history", "ref": "state_intervals"}], limitations=["agregado_por_tiempo_maquina"]),
        ]
        tables = [self._table("installation_assets", "Equipos de la instalación", [
            {"key": "asset_id", "label": "Equipo", "type": "string", "unit": None},
            {"key": "running_s", "label": "Marcha", "type": "decimal", "unit": "s"},
            {"key": "stopped_s", "label": "Detenido", "type": "decimal", "unit": "s"},
            {"key": "availability_pct", "label": "Disponibilidad", "type": "decimal", "unit": "%"},
        ], rows)]
        return self._section("R-ACT-03", metrics, tables=tables, limitations=["no_se_suman_disponibilidades_como_una_maquina", "equipos_sin_datos_no_se_ocultan"])

    def _section_maintenance(self) -> dict[str, Any]:
        if not self.states:
            metrics = [
                self._metric("service_hours", "Horas de marcha", "time", "h", "sum", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("alarms", "Alarmas activadas", "count", "count", "count", str(sum(1 for event in self.events if event.get("event_type") == "alarm_activation")), sources=[{"kind": "event_log", "ref": "alarm_activation"}]),
            ]
            return self._section("R-MNT-01", metrics, status="vacio", limitations=["sin_intervalos_de_estado"])
        summary = self._state_summary()
        running = sum((bucket.get("RUNNING", Decimal("0")) for bucket in summary["by_asset"].values()), Decimal("0"))
        starts = sum(1 for item in summary["transitions"] if item["to"] == "RUNNING" and item["from"] in ("READY", "ENABLED"))
        stops = sum(1 for item in summary["transitions"] if item["from"] == "RUNNING" and item["to"] in ("STOPPING", "FAULT"))
        alarms = sum(1 for event in self.events if event.get("event_type") == "alarm_activation")
        metrics = [
            self._metric("service_hours", "Horas de marcha", "time", "h", "sum", running / Decimal("3600"), sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("starts", "Arranques", "count", "count", "count", str(starts), sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("stops", "Paradas", "count", "count", "count", str(stops), sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("alarms", "Alarmas activadas", "count", "count", "count", str(alarms), sources=[{"kind": "event_log", "ref": "alarm_activation"}]),
            self._stats_metric("motor_temperature_c", "maximum", "max", "Temperatura máxima del motor"),
        ]
        series = [self._series_object("motor_temperature_c"), self._series_object("current_a")]
        return self._section("R-MNT-01", metrics, series=series, limitations=["sin_vida_util_ni_prediccion", "tendencia_descriptiva"])

    def _section_scenario(self, family: str) -> dict[str, Any]:
        sessions = self.store.list_sessions(500)
        scenario_ref = self.scope.get("scenario_ref") or self.options.get("reference_scenario_ref")
        matching = [session for session in sessions if scenario_ref and session.get("scenario_ref") == scenario_ref]
        if not matching:
            metrics = [self._metric("scenario_duration", "Duración del escenario", "time", "s", "sum", None, limitations=["escenario_no_disponible"])]
            return self._section(family, metrics, status="no_disponible", limitations=["escenario_no_disponible"])
        session = matching[0]
        started_ns = int(session.get("started_ns", 0) or 0)
        ended_ns = int(session.get("ended_ns", 0) or 0)
        duration_s = Decimal(str(max(0, ended_ns - started_ns) / 1_000_000_000))
        metrics = [
            self._metric("scenario_duration", "Duración del escenario", "time", "s", "sum", duration_s, sources=[{"kind": "history", "ref": str(session.get("session_id", ""))}]),
            self._metric("scenario_samples", "Muestras registradas", "count", "count", "count", str(self._session_sample_count(str(session.get("session_id", "")))), sources=[{"kind": "history", "ref": str(session.get("session_id", ""))}]),
        ]
        rows = [{"field": key, "value": str(session.get(key, ""))} for key in ("session_id", "clock_domain", "time_scale", "seed", "origin", "family", "variant", "scenario_ref")]
        tables = [self._table("scenario_conditions", "Condiciones del escenario", [
            {"key": "field", "label": "Campo", "type": "string", "unit": None},
            {"key": "value", "label": "Valor", "type": "string", "unit": None},
        ], rows)]
        return self._section(family, metrics, tables=tables, limitations=["datos_simulados", "sin_validacion_fisica"])

    def _section_compare(self) -> dict[str, Any]:
        reference_ref = self.options.get("reference_scenario_ref") or self.scope.get("scenario_ref")
        evaluation_ref = self.options.get("evaluation_scenario_ref")
        sessions = self.store.list_sessions(500)
        reference = next((item for item in sessions if item.get("scenario_ref") == reference_ref), None) if reference_ref else None
        evaluation = next((item for item in sessions if item.get("scenario_ref") == evaluation_ref), None) if evaluation_ref else None
        if reference is None or evaluation is None:
            metrics = [self._metric("scenario_difference", "Diferencia de escenarios", "count", "count", "difference", None, limitations=["escenarios_incompletos"])]
            return self._section("R-SIM-02", metrics, status="no_disponible", limitations=["escenarios_incompletos", "sin_causalidad"])
        metrics = [
            self._metric("reference_samples", "Muestras de referencia", "count", "count", "count", str(self._session_sample_count(str(reference.get("session_id", "")))), sources=[{"kind": "history", "ref": str(reference.get("session_id", ""))}]),
            self._metric("evaluation_samples", "Muestras de evaluación", "count", "count", "count", str(self._session_sample_count(str(evaluation.get("session_id", "")))), sources=[{"kind": "history", "ref": str(evaluation.get("session_id", ""))}]),
        ]
        rows = [
            {"field": "reference", "value": str(reference.get("scenario_ref", ""))},
            {"field": "evaluation", "value": str(evaluation.get("scenario_ref", ""))},
            {"field": "condition", "value": "misma_metricametodo_y_soporte_declarado"},
        ]
        tables = [self._table("scenario_comparison", "Comparación de escenarios", [
            {"key": "field", "label": "Campo", "type": "string", "unit": None},
            {"key": "value", "label": "Valor", "type": "string", "unit": None},
        ], rows)]
        return self._section("R-SIM-02", metrics, tables=tables, limitations=["sin_causalidad", "sin_ahorro_declarado"])

    def _dispatch(self, family: str) -> dict[str, Any]:
        if family == "R-OPE-01":
            return self._section_operations(family)
        if family == "R-OPE-02":
            return self._section_availability()
        if family == "R-OPE-03":
            return self._section_starts_stops()
        if family == "R-OPE-04":
            return self._section_cycles()
        if family == "R-MAG-01":
            return self._section_magnitudes(family, ELECTRICAL)
        if family == "R-MAG-02":
            return self._section_magnitudes(family, MECHANICAL)
        if family == "R-MAG-03":
            return self._section_magnitudes(family, THERMAL)
        if family == "R-MAG-04":
            return self._section_power()
        if family == "R-ALR-01":
            return self._section_alarms(family, ("alarm_activation", "alarm_acknowledged", "alarm_resolved", "fault"))
        if family == "R-ALR-02":
            return self._section_alarms(family, ("protection", "fault", "recovery"))
        if family == "R-MNT-01":
            return self._section_maintenance()
        if family == "R-ACT-01":
            return self._section_equipment()
        if family == "R-ACT-02":
            return self._section_axis()
        if family == "R-ACT-03":
            return self._section_installation()
        if family == "R-SIM-01":
            return self._section_scenario(family)
        if family == "R-SIM-02":
            return self._section_compare()
        if family == "R-ING-01":
            return self._section(
                family, [], status="no_disponible", quality="no_calculable",
                limitations=["El expediente de ingeniería se genera desde /api/v1/engineering/projects/{id}/report"],
            )
        raise ReportValidationError("REPORT_FAMILY_UNKNOWN", "Familia desconocida", path="/families")

    # ---- build -----------------------------------------------------------
    def build(self) -> dict[str, Any]:
        self._prepare()
        sections = [self._dispatch(family) for family in self.families]
        metrics = [metric for section in sections for metric in section["metrics"]]
        qualities = [str(metric.get("quality", "no_calculable")) for metric in metrics]
        overall_quality = _worst(qualities)
        if all(metric.get("value") is None for metric in metrics):
            status = "vacio"
        elif any(metric.get("value") is None for metric in metrics):
            status = "parcial"
        elif any(section["status"] in ("parcial", "vacio", "no_disponible", "invalido") for section in sections):
            status = "parcial"
        else:
            status = "completo"
        coverages = [float(metric["coverage"]) for metric in metrics if metric.get("coverage") is not None]
        coverage = decimal_text(Decimal(str(sum(coverages) / len(coverages)))) if coverages else None
        data_modes = {"fisico": 0, "simulado": 0, "desconocido": 0}
        for metric in metrics:
            mode = str(metric.get("data_mode", "desconocido"))
            data_modes[mode if mode in data_modes else "desconocido"] += 1
        limitations = sorted({item for section in sections for item in section.get("limitations", [])})
        document: dict[str, Any] = {
            "schema_version": "controlcore.report/1",
            "report_id": report_identity(
                families=self.families,
                scope=self.scope,
                period=self.identity_period,
                options=self.options,
                template_ref=self.template_ref,
            ),
            "revision": 1,
            "content_hash": "",
            "previous_revision": None,
            "generated_at": datetime.now(timezone.utc).isoformat(),
            "generator": {"name": "ControlCore", "version": "0.46.0"},
            "template": {
                "template_id": self.template["template_id"],
                "version": self.template["version"],
                "locale": self.template["locale"],
                "branding": self.template["branding"],
            },
            "families": self.families,
            "scope": self.scope,
            "period": self.period,
            "options": self.options,
            "summary": {
                "status": status,
                "metrics": [
                    {
                        "metric_id": metric["metric_id"],
                        "label": metric["label"],
                        "value": metric["value"],
                        "unit": metric["unit"],
                        "coverage": metric["coverage"],
                        "quality": metric["quality"],
                    }
                    for metric in metrics[:8]
                ],
                "findings_count": sum(len(section.get("findings", [])) for section in sections),
                "coverage": coverage,
                "data_modes": data_modes,
            },
            "sections": sections,
            "data_quality": {
                "population": sum(int(self.stats.get(magnitude, {}).get("total", 0)) for magnitude in ALL_MAGNITUDES),
                "included": sum(int(self.stats.get(magnitude, {}).get("valid", 0)) for magnitude in ALL_MAGNITUDES),
                "excluded": sum(int(self.stats.get(magnitude, {}).get("stale", 0)) + int(self.stats.get(magnitude, {}).get("invalid", 0)) + int(self.stats.get(magnitude, {}).get("absent", 0)) for magnitude in ALL_MAGNITUDES),
                "coverage": coverage,
                "gaps": [],
                "stale": sum(int(self.stats.get(magnitude, {}).get("stale", 0)) for magnitude in ALL_MAGNITUDES),
                "invalid": sum(int(self.stats.get(magnitude, {}).get("invalid", 0)) for magnitude in ALL_MAGNITUDES),
                "absent": sum(int(self.stats.get(magnitude, {}).get("absent", 0)) for magnitude in ALL_MAGNITUDES),
                "duplicates": 0,
                "conflicts": 0,
                "data_modes": data_modes,
            },
            "provenance": {
                "input_revision_set": "sha256:" + sha256_hex(
                    canonical_json(
                        {
                            "installation_id": self.installation_id,
                            "period": self.identity_period,
                            "stats": self.stats,
                        }
                    )
                ),
                "sessions": self._session_ids(),
                "configuration_versions": [],
                "scenarios": [self.scope["scenario_ref"]] if self.scope.get("scenario_ref") else [],
                "spatial_revisions": [self.scope["spatial_id"]] if self.scope.get("spatial_id") else [],
                "validation_level": "virtual" if self.options.get("include_simulated") or data_modes["simulado"] else "sin_validacion",
            },
            "limitations": limitations,
            "artifacts": [],
        }
        document["content_hash"] = content_hash(document)
        validate_report(document)
        return document


def build_report(
    store,
    request: dict[str, Any],
    *,
    actor: str = "api",
    spatial_resolver: Callable[[str], dict[str, Any]] | None = None,
) -> dict[str, Any]:
    return ReportBuilder(store, request, actor=actor, spatial_resolver=spatial_resolver).build()
