"""B40.2 deterministic report engine for the 16 ControlCore reports.

The engine only composes historical facts. It does not create control actions,
diagnoses or physical conclusions. Every value carries unit, coverage, quality,
data mode and source. Missing data is ``null`` with a declared status.
"""

from __future__ import annotations

from datetime import datetime, timedelta, timezone
from decimal import Decimal, InvalidOperation
from typing import Any, Callable

from history_contract import MAGNITUDES, QUALITIES, bucket_end, decimal_text, parse_instant, union_duration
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
        self._power_cache: dict[str, Any] | None = None
        self._exclusions: dict[str, int] = {
            "state_interval": 0,
            "session": 0,
            "series_point": 0,
        }

    def _exclude(self, kind: str) -> None:
        self._exclusions[kind] = self._exclusions.get(kind, 0) + 1

    # ---- normalization ---------------------------------------------------
    def _prepare(self) -> None:
        self.template = normalize_template(self.request.get("template"))
        self._exclusions = {"state_interval": 0, "session": 0, "series_point": 0}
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
    def power_page(self) -> dict[str, Any]:
        if self._power_cache is None:
            self._power_cache = self.store.paired_power(
                installation_id=self.installation_id,
                asset_ids=self.asset_ids,
                start_wall=self.period["start"],
                end_wall=self.period["end"],
            )
        return self._power_cache

    @property
    def power_pairs(self) -> list[dict[str, Any]]:
        return self.power_page.get("records", [])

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
                self._exclude("state_interval")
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

    def _wall_intervals(self, intervals: list[dict[str, Any]], start: datetime, end: datetime) -> list[tuple[dict[str, Any], dict[str, int]]]:
        """Clip intervals by their declared wall timestamps and express them in ns.

        Historical rows carry both ``time_ns`` and wall timestamps. Reports are
        defined over wall time, so the union must use the clipped wall bounds;
        trusting an inconsistent ``start_ns`` would silently drop valid data.
        """
        epoch = datetime(1970, 1, 1, tzinfo=timezone.utc)
        clipped: list[tuple[dict[str, Any], dict[str, int]]] = []
        for interval in intervals:
            try:
                left = max(parse_instant(str(interval["start_at"])), start)
                right = min(parse_instant(str(interval["end_at"])), end)
            except Exception:
                self._exclude("state_interval")
                continue
            if right <= left:
                continue
            clipped.append((interval, {
                "start_ns": int((left - epoch).total_seconds() * 1_000_000_000),
                "end_ns": int((right - epoch).total_seconds() * 1_000_000_000),
            }))
        return clipped

    def _coverage_basis(self) -> dict[str, Any]:
        """Exposure and chronological coverage over an explicit population.

        Exposure coverage is ``observed asset-time / (window × population)``;
        chronological coverage is ``union of intervals / window``. Overlapping
        intervals for one asset are counted once through ``union_duration``.
        All state durations use the same union per asset+state so overlapping
        slices are not added twice.
        """
        states = self.states
        clipped = self._wall_intervals(states, self.start, self.end)
        observed_assets = sorted({str(item.get("asset_id", "")) for item, _clipped in clipped})
        population = sorted(self.asset_ids) if self.asset_ids else observed_assets
        asset_groups: dict[str, list[dict[str, Any]]] = {}
        state_groups: dict[tuple[str, str], list[dict[str, Any]]] = {}
        for interval, clipped_interval in clipped:
            asset = str(interval.get("asset_id", ""))
            asset_groups.setdefault(asset, []).append(clipped_interval)
            state_groups.setdefault((asset, str(interval.get("state", "UNKNOWN"))), []).append(clipped_interval)
        asset_seconds = {
            asset: Decimal(union_duration(items, 0, 10 ** 20)) / Decimal(1_000_000_000)
            for asset, items in asset_groups.items()
        }
        state_seconds = {
            key: Decimal(union_duration(items, 0, 10 ** 20)) / Decimal(1_000_000_000)
            for key, items in state_groups.items()
        }
        observed = sum(asset_seconds.values(), Decimal("0"))
        chronological = Decimal(union_duration([item for _interval, item in clipped], 0, 10 ** 20)) / Decimal(1_000_000_000)
        denominator = self.duration_s * Decimal(len(population)) if population else Decimal("0")
        exposure = observed / denominator if denominator > 0 else None
        chronological_coverage = chronological / self.duration_s if self.duration_s > 0 else None
        return {
            "population": population,
            "population_size": len(population),
            "observed_s": observed,
            "chronological_s": chronological,
            "exposure_coverage": exposure,
            "chronological_coverage": chronological_coverage,
            "asset_seconds": asset_seconds,
            "state_seconds": state_seconds,
            "unclassified_s": max(Decimal("0"), denominator - observed),
        }

    def _state_seconds(self, state_seconds: dict[tuple[str, str], Decimal], states: tuple[str, ...]) -> Decimal:
        return sum((seconds for (_asset, state), seconds in state_seconds.items() if state in states), Decimal("0"))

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
                self._exclude("session")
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
                self._exclude("series_point")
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
                self._metric("exposure_coverage", "Cobertura de exposición", "ratio", "%", "mean", None, limitations=["sin_poblacion_observada"]),
                self._metric("chronological_coverage", "Cobertura cronológica", "ratio", "%", "mean", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("starts", "Arranques", "count", "count", "count", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("stops", "Paradas", "count", "count", "count", None, limitations=["sin_intervalos_de_estado"]),
            ]
            return self._section(family, metrics, status="vacio", limitations=["sin_intervalos_de_estado"])
        summary = self._state_summary()
        basis = self._coverage_basis()
        state_seconds = basis["state_seconds"]
        running = self._state_seconds(state_seconds, ("RUNNING",))
        stopped = self._state_seconds(state_seconds, ("STOPPING", "FAULT", "RECOVERY"))
        off = self._state_seconds(state_seconds, ("DISABLED", "BOOT", "SELF_TEST"))
        observed = basis["observed_s"]
        unknown = max(Decimal("0"), observed - running - stopped - off)
        starts = sum(1 for item in summary["transitions"] if item["to"] == "RUNNING" and item["from"] in ("READY", "ENABLED"))
        stops = sum(1 for item in summary["transitions"] if item["from"] == "RUNNING" and item["to"] in ("STOPPING", "FAULT"))
        alarm_activations = sum(1 for event in self.events if event.get("event_type") == "alarm_activation")
        alarm_resolved = sum(1 for event in self.events if event.get("event_type") == "alarm_resolved")
        exposure = basis["exposure_coverage"]
        chronological = basis["chronological_coverage"]
        source = [{"kind": "history", "ref": "state_intervals"}]
        metrics = [
            self._metric("observed_time", "Tiempo observado de activo", "time", "s", "sum", observed, coverage=exposure, denominator=self.duration_s * Decimal(basis["population_size"]), sources=source),
            self._metric("running_time", "Tiempo en marcha", "time", "s", "sum", running, coverage=exposure, sources=source),
            self._metric("stopped_time", "Tiempo detenido", "time", "s", "sum", stopped, coverage=exposure, sources=source),
            self._metric("off_time", "Fuera de servicio", "time", "s", "sum", off, coverage=exposure, sources=source),
            self._metric("unknown_state_time", "Tiempo en estado desconocido", "time", "s", "sum", unknown, coverage=exposure, sources=source, limitations=["estado_no_clasificado"]),
            self._metric("exposure_coverage", "Cobertura de exposición de la población", "ratio", "%", "mean", (exposure * Decimal("100")) if exposure is not None else None, coverage=exposure, denominator=self.duration_s * Decimal(basis["population_size"]), sources=source, limitations=["poblacion_declarada_o_observada"]),
            self._metric("chronological_coverage", "Cobertura cronológica por unión", "ratio", "%", "mean", (chronological * Decimal("100")) if chronological is not None else None, coverage=chronological, sources=source),
            self._metric("unclassified_time", "Tiempo de activo no observado", "time", "s", "sum", basis["unclassified_s"], coverage=exposure, sources=source, limitations=["hueco_no_es_parada"]),
            self._metric("starts", "Arranques", "count", "count", "count", str(starts), coverage=exposure, sources=source),
            self._metric("stops", "Paradas", "count", "count", "count", str(stops), coverage=exposure, sources=source),
            self._metric("alarm_activations", "Alarmas activadas", "count", "count", "count", str(alarm_activations), coverage=exposure, sources=[{"kind": "event_log", "ref": "alarm_activation"}]),
            self._metric("alarm_resolved", "Alarmas resueltas", "count", "count", "count", str(alarm_resolved), coverage=exposure, sources=[{"kind": "event_log", "ref": "alarm_resolved"}]),
        ]
        rows = []
        for asset in basis["population"]:
            asset_observed = basis["asset_seconds"].get(asset, Decimal("0"))
            rows.append(
                {
                    "asset_id": asset,
                    "running_s": decimal_text(sum((seconds for (owner, state), seconds in state_seconds.items() if owner == asset and state == "RUNNING"), Decimal("0"))),
                    "stopped_s": decimal_text(sum((seconds for (owner, state), seconds in state_seconds.items() if owner == asset and state in ("STOPPING", "FAULT", "RECOVERY")), Decimal("0"))),
                    "off_s": decimal_text(sum((seconds for (owner, state), seconds in state_seconds.items() if owner == asset and state in ("DISABLED", "BOOT", "SELF_TEST")), Decimal("0"))),
                    "observed_s": decimal_text(asset_observed),
                    "coverage_pct": decimal_text(asset_observed / self.duration_s * Decimal("100")) if self.duration_s > 0 else None,
                }
            )
        tables = [self._table("assets_operational", "Resumen por equipo", [
            {"key": "asset_id", "label": "Equipo", "type": "string", "unit": None},
            {"key": "running_s", "label": "Marcha", "type": "decimal", "unit": "s"},
            {"key": "stopped_s", "label": "Detenido", "type": "decimal", "unit": "s"},
            {"key": "off_s", "label": "Fuera de servicio", "type": "decimal", "unit": "s"},
            {"key": "observed_s", "label": "Observado", "type": "decimal", "unit": "s"},
            {"key": "coverage_pct", "label": "Cobertura", "type": "decimal", "unit": "%"},
        ], rows)]
        return self._section(family, metrics, tables=tables, findings=self._alarm_findings(20), limitations=["sin_interpretacion_de_causa", "cobertura_por_poblacion_y_union"])

    def _section_availability(self) -> dict[str, Any]:
        if not self.states:
            metrics = [
                self._metric("availability", "Disponibilidad operativa", "ratio", "%", "mean", None, limitations=["sin_intervalos_de_estado"]),
                self._metric("state_coverage", "Cobertura de estado", "ratio", "%", "mean", None, limitations=["sin_intervalos_de_estado"]),
            ]
            return self._section("R-OPE-02", metrics, status="vacio", limitations=["sin_intervalos_de_estado"])
        basis = self._coverage_basis()
        state_seconds = basis["state_seconds"]
        running = self._state_seconds(state_seconds, ("RUNNING",))
        stopped = self._state_seconds(state_seconds, ("STOPPING", "FAULT", "RECOVERY"))
        denominator = running + stopped
        availability = None if denominator == 0 else running / denominator * Decimal("100")
        exposure = basis["exposure_coverage"]
        chronological = basis["chronological_coverage"]
        exposure_denominator = self.duration_s * Decimal(basis["population_size"])
        faults = sum(1 for event in self.events if event.get("event_type") == "fault")
        mtbf = None if faults == 0 or running == 0 else (running / Decimal("3600")) / Decimal(faults)
        mtbf_limitations = ["solo_fallas_registradas", "indicador_descriptivo_no_estimacion_poblacional"]
        if exposure is None or exposure < 1:
            mtbf_limitations.append("censura_temporal_cobertura_incompleta")
        if faults == 0:
            mtbf_limitations.append("sin_fallas_observadas")
        _previous_summary, previous_start, previous_end = self._previous_state_summary()
        previous_items = self.store.query_states(
            installation_id=self.installation_id,
            asset_ids=self.asset_ids,
            start_wall=previous_start.isoformat(),
            end_wall=previous_end.isoformat(),
            limit=5000,
        )["records"]
        grouped_previous: dict[tuple[str, str], list[dict[str, Any]]] = {}
        for interval, clipped_interval in self._wall_intervals(previous_items, previous_start, previous_end):
            grouped_previous.setdefault(
                (str(interval.get("asset_id", "")), str(interval.get("state", "UNKNOWN"))), []
            ).append(clipped_interval)
        previous_state_seconds = {
            key: Decimal(union_duration(items, 0, 10 ** 20)) / Decimal(1_000_000_000)
            for key, items in grouped_previous.items()
        }
        previous_running = self._state_seconds(previous_state_seconds, ("RUNNING",))
        previous_stopped = self._state_seconds(previous_state_seconds, ("STOPPING", "FAULT", "RECOVERY"))
        previous_denominator = previous_running + previous_stopped
        previous_availability = None if previous_denominator == 0 else previous_running / previous_denominator * Decimal("100")
        difference = None if availability is None or previous_availability is None else availability - previous_availability
        metrics = [
            self._metric("availability", "Disponibilidad operativa", "ratio", "%", "mean", availability, coverage=exposure, denominator=denominator, sources=[{"kind": "history", "ref": "state_intervals"}], limitations=["no_es_produccion_ni_oee", "condicionada_a_estados_clasificados"]),
            self._metric("previous_availability", "Disponibilidad del período anterior", "ratio", "%", "mean", previous_availability, coverage=None, sources=[{"kind": "history", "ref": "state_intervals"}], support={"start": previous_start.isoformat(), "end": previous_end.isoformat()}, limitations=[] if previous_availability is not None else ["sin_periodo_anterior"]),
            self._metric("availability_difference", "Diferencia de disponibilidad", "ratio", "%", "difference", difference, coverage=None, sources=[{"kind": "history", "ref": "state_intervals"}], limitations=["comparacion_descriptiva_sin_causalidad"]),
            self._metric("state_coverage", "Cobertura de exposición de estado", "ratio", "%", "mean", (exposure * Decimal("100")) if exposure is not None else None, coverage=exposure, denominator=exposure_denominator, sources=[{"kind": "history", "ref": "state_intervals"}], limitations=["por_activo_tiempo"]),
            self._metric("exposure_coverage", "Cobertura de exposición de la población", "ratio", "%", "mean", (exposure * Decimal("100")) if exposure is not None else None, coverage=exposure, denominator=exposure_denominator, sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("chronological_coverage", "Cobertura cronológica por unión", "ratio", "%", "mean", (chronological * Decimal("100")) if chronological is not None else None, coverage=chronological, sources=[{"kind": "history", "ref": "state_intervals"}]),
            self._metric("unclassified_time", "Tiempo de activo no observado", "time", "s", "sum", basis["unclassified_s"], coverage=exposure, sources=[{"kind": "history", "ref": "state_intervals"}], limitations=["hueco_no_es_parada"]),
            self._metric("mtbf", "Tiempo medio entre fallas", "time", "h", "mean", mtbf, coverage=exposure, sources=[{"kind": "event_log", "ref": "fault"}], limitations=mtbf_limitations),
            self._metric("mttr", "Tiempo medio de reparación", "time", "h", "mean", None, limitations=["sin_duracion_de_reparacion_verificable"]),
        ]
        rows = []
        for asset in basis["population"]:
            asset_running = sum((seconds for (owner, state), seconds in state_seconds.items() if owner == asset and state == "RUNNING"), Decimal("0"))
            asset_stopped = sum((seconds for (owner, state), seconds in state_seconds.items() if owner == asset and state in ("STOPPING", "FAULT", "RECOVERY")), Decimal("0"))
            asset_den = asset_running + asset_stopped
            asset_observed = basis["asset_seconds"].get(asset, Decimal("0"))
            rows.append({
                "asset_id": asset,
                "availability_pct": decimal_text(asset_running / asset_den * Decimal("100")) if asset_den else None,
                "running_s": decimal_text(asset_running),
                "stopped_s": decimal_text(asset_stopped),
                "coverage_pct": decimal_text(asset_observed / self.duration_s * Decimal("100")) if self.duration_s > 0 else None,
            })
        tables = [self._table("availability_by_asset", "Disponibilidad por equipo", [
            {"key": "asset_id", "label": "Equipo", "type": "string", "unit": None},
            {"key": "availability_pct", "label": "Disponibilidad", "type": "decimal", "unit": "%"},
            {"key": "running_s", "label": "Marcha", "type": "decimal", "unit": "s"},
            {"key": "stopped_s", "label": "Detenido", "type": "decimal", "unit": "s"},
            {"key": "coverage_pct", "label": "Cobertura", "type": "decimal", "unit": "%"},
        ], rows)]
        return self._section("R-OPE-02", metrics, tables=tables, limitations=["no_es_produccion_ni_oee", "sin_causa_de_parada", "disponibilidad_condicionada_a_estados_clasificados"])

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
        return self._section(family, metrics, series=series, tables=tables, limitations=[
            "sin_causa_ni_diagnostico",
            "percentil_sobre_muestras_validas",
            "no_es_percentil_ponderado_temporal",
        ])

    def _section_power(self) -> dict[str, Any]:
        page = self.power_page
        pairs = page.get("records", [])
        truncated = bool(page.get("truncated"))
        if not pairs:
            metrics = [
                self._metric("power_mean", "Potencia media", "power", "W", "mean", None, limitations=["sin_pares_tension_corriente_validos"]),
                self._metric("energy", "Energía", "energy", "Wh", "sum", None, limitations=["sin_integracion_valida", "energia_indeterminada_por_ausencia_de_intervalos"]),
            ]
            return self._section("R-MAG-04", metrics, status="no_disponible", limitations=["sin_pares_tension_corriente_validos", "sin_factor_de_potencia_inventado"])
        powers = [Decimal(str(item["power_w"])) for item in pairs if item.get("power_w") is not None]
        stats = self._stats_values(powers)
        groups: dict[tuple[str, str, str], list[dict[str, Any]]] = {}
        for item in pairs:
            key = (
                str(item.get("session_id", "")),
                str(item.get("asset_id", "")),
                str(item.get("axis_id", "")),
            )
            groups.setdefault(key, []).append(item)
        series_rows = []
        energies: list[Decimal] = []
        valid_intervals = 0
        possible_intervals = 0
        omitted_intervals = 0
        undetermined_series = 0
        for (session_id, asset_id, axis_id), items in sorted(groups.items()):
            ordered = sorted(items, key=lambda item: int(item["time_ns"]))
            energy = Decimal("0")
            series_valid = 0
            for previous, current in zip(ordered, ordered[1:]):
                possible_intervals += 1
                delta_s = Decimal(str((int(current["time_ns"]) - int(previous["time_ns"])) / 1_000_000_000))
                if delta_s <= 0 or delta_s > 5:
                    omitted_intervals += 1
                    continue
                energy += Decimal(str(previous["power_w"])) * delta_s / Decimal("3600")
                series_valid += 1
                valid_intervals += 1
            determined = series_valid > 0
            if determined:
                energies.append(energy)
            else:
                undetermined_series += 1
            series_rows.append({
                "session_id": session_id,
                "asset_id": asset_id,
                "axis_id": axis_id,
                "samples": str(len(ordered)),
                "intervals": str(series_valid),
                "energy_wh": decimal_text(energy) if determined else None,
                "status": "determinada" if determined else "indeterminada",
            })
        energy_value = sum(energies, Decimal("0")) if energies else None
        if not energies:
            energy_status = "indeterminada"
        elif undetermined_series:
            energy_status = "parcial"
        else:
            energy_status = "determinada"
        coverage = Decimal(valid_intervals) / Decimal(possible_intervals) if possible_intervals else None
        source = [{"kind": "history", "ref": "current_a:bus_voltage_v; identidad sesión+equipo+eje"}]
        limitations = ["estimacion_v_i", "integracion_por_serie", "sin_extrapolacion"]
        if energy_status != "determinada":
            limitations.append("energia_indeterminada_en_series_sin_intervalos")
        if omitted_intervals:
            limitations.append("intervalos_mayores_de_5_s_omitidos")
        if truncated:
            limitations.append("truncamiento_50000_pares")
        metrics = [
            self._metric("power_mean", "Potencia media", "power", "W", "mean", stats.get("mean"), coverage=coverage, sources=source, limitations=["estimacion_v_i"]),
            self._metric("power_max", "Potencia máxima", "power", "W", "max", stats.get("maximum"), coverage=coverage, sources=source, limitations=["estimacion_v_i"]),
            self._metric("energy", "Energía", "energy", "Wh", "sum", energy_value, coverage=coverage, sources=source, limitations=limitations),
        ]
        summary_rows = [
            {"metric": "Potencia media", "value": stats.get("mean"), "unit": "W"},
            {"metric": "Energía", "value": decimal_text(energy_value) if energy_value is not None else None, "unit": "Wh"},
            {"metric": "Estado de energía", "value": energy_status, "unit": "1"},
            {"metric": "Intervalos válidos", "value": str(valid_intervals), "unit": "count"},
            {"metric": "Intervalos omitidos", "value": str(omitted_intervals), "unit": "count"},
        ]
        tables = [
            self._table("power_summary", "Potencia y energía", [
                {"key": "metric", "label": "Indicador", "type": "string", "unit": None},
                {"key": "value", "label": "Valor", "type": "string", "unit": None},
                {"key": "unit", "label": "Unidad", "type": "string", "unit": None},
            ], summary_rows),
            self._table("power_series", "Energía por identidad eléctrica", [
                {"key": "session_id", "label": "Sesión", "type": "string", "unit": None},
                {"key": "asset_id", "label": "Equipo", "type": "string", "unit": None},
                {"key": "axis_id", "label": "Eje", "type": "string", "unit": None},
                {"key": "samples", "label": "Muestras", "type": "integer", "unit": None},
                {"key": "intervals", "label": "Intervalos válidos", "type": "integer", "unit": None},
                {"key": "energy_wh", "label": "Energía", "type": "decimal", "unit": "Wh"},
                {"key": "status", "label": "Estado", "type": "string", "unit": None},
            ], series_rows),
        ]
        return self._section("R-MAG-04", metrics, tables=tables, limitations=limitations + ["sin_factor_de_potencia_inventado"])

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
        if family == "R-ESP-01":
            return self._section(
                family, [], status="no_disponible", quality="no_calculable",
                limitations=["La evidencia espacial se genera desde /api/v1/spatial/{id}/report"],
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
        excluded_invalid_time = sum(self._exclusions.values())
        if excluded_invalid_time and status == "completo":
            status = "parcial"
        coverages = [float(metric["coverage"]) for metric in metrics if metric.get("coverage") is not None]
        coverage = decimal_text(Decimal(str(sum(coverages) / len(coverages)))) if coverages else None
        data_modes = {"fisico": 0, "simulado": 0, "desconocido": 0}
        for metric in metrics:
            mode = str(metric.get("data_mode", "desconocido"))
            data_modes[mode if mode in data_modes else "desconocido"] += 1
        limitations = sorted({item for section in sections for item in section.get("limitations", [])})
        if excluded_invalid_time:
            limitations = sorted({*limitations, "datos_con_tiempo_invalido_omitidos"})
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
                "excluded_invalid_time": excluded_invalid_time,
                "exclusion_reasons": dict(self._exclusions),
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


# ---------------------------------------------------------------------------
# B40 engineering report family (R-ING-01)
#
# Nine individually selectable report types are built from verified B41-B46
# artifacts. All documents use the canonical B40 envelope, hashes and
# validation; no second report engine is introduced.
# ---------------------------------------------------------------------------

ENGINEERING_REPORT_TYPES: dict[str, str] = {
    "project_dossier": "Expediente técnico del proyecto",
    "electromechanical": "Memoria de cálculo electromecánico",
    "component_selection": "Selección y comparación de componentes",
    "application_characterization": "Caracterización de aplicaciones industriales",
    "dynamic_models": "Identificación de modelos dinámicos",
    "controller_tuning": "Sintonización, estabilidad y respuesta de controladores",
    "sequence_validation": "Validación de secuencias SFC/GRAFCET",
    "commissioning": "Protocolo e informe de puesta en marcha virtual",
    "consolidated": "Informe consolidado de ingeniería",
}


def engineering_report_catalog() -> list[dict[str, Any]]:
    return [
        {"report_type": key, "title": title, "family": "R-ING-01", "status": "disponible"}
        for key, title in ENGINEERING_REPORT_TYPES.items()
    ]


def _eng_metric(
    metric_id: str,
    label: str,
    value: Any,
    unit: str = "1",
    *,
    source: str = "B41-B46",
    data_mode: str = "simulado",
    quality: str = "valida",
    coverage: str = "1",
) -> dict[str, Any]:
    if value is None:
        return {
            "metric_id": metric_id, "label": label, "magnitude": "count",
            "value": None, "aggregation": "count", "coverage": "0",
            "quality": "no_calculable", "data_mode": data_mode,
            "sources": [{"kind": "engineering", "ref": source}],
        }
    if isinstance(value, bool):
        value = 1 if value else 0
    return {
        "metric_id": metric_id, "label": label, "magnitude": "count",
        "value": str(value), "unit": unit, "aggregation": "count",
        "coverage": coverage, "quality": quality, "data_mode": data_mode,
        "sources": [{"kind": "engineering", "ref": source}],
    }


def _eng_table(table_id: str, title: str, columns: list[tuple[str, str, str]], rows: list[dict[str, Any]]) -> dict[str, Any]:
    return {
        "table_id": table_id,
        "title": title,
        "columns": [{"key": key, "label": label, "type": kind, "unit": None} for key, label, kind in columns],
        "rows": rows,
        "truncated": False,
        "row_count": len(rows),
    }


def _eng_section(
    section_id: str,
    title: str,
    metrics: list[dict[str, Any]],
    period: dict[str, Any],
    scope: dict[str, Any],
    *,
    tables: list[dict[str, Any]] | None = None,
    series: list[dict[str, Any]] | None = None,
    findings: list[dict[str, Any]] | None = None,
    limitations: list[str] | None = None,
    status: str | None = None,
) -> dict[str, Any]:
    if status is None:
        if not metrics or all(item.get("value") is None for item in metrics):
            status = "vacio"
        elif any(item.get("value") is None for item in metrics):
            status = "parcial"
        else:
            status = "completo"
    return {
        "section_id": section_id,
        "family": "R-ING-01",
        "title": title,
        "status": status,
        "period": period,
        "scope": scope,
        "metrics": metrics,
        "series": series or [],
        "tables": tables or [],
        "findings": findings or [],
        "quality": {
            "coverage": next((item.get("coverage") for item in metrics if item.get("value") is not None), "0"),
            "gaps": [],
            "excluded": 0,
            "conflicts": 0,
        },
        "limitations": limitations or [],
        "provenance": {
            "sessions": [],
            "sources": [{"kind": "engineering", "ref": "B41-B46"}],
            "data_modes": sorted({item.get("data_mode", "simulado") for item in metrics}),
        },
    }


def _block(record: dict[str, Any]) -> dict[str, Any]:
    payload = record.get("payload", {})
    for key in ("study", "application", "sequence", "protocol"):
        value = payload.get(key)
        if isinstance(value, dict):
            return value
    return {}


def _value_pair(value: Any) -> tuple[Any, str]:
    if isinstance(value, dict):
        return value.get("value"), str(value.get("unit", ""))
    return value, ""


def _percent(value: Any) -> str | None:
    if isinstance(value, dict):
        raw = value.get("value")
    else:
        raw = value
    if raw is None:
        return None
    try:
        return str(Decimal(str(raw)).quantize(Decimal("0.01")))
    except (InvalidOperation, ValueError):
        return None


def _artifact_blocks(artifacts: list[dict[str, Any]], record_type: str) -> list[dict[str, Any]]:
    return [item for item in artifacts if item.get("record_type") == record_type]


def _filter_asset(artifacts: list[dict[str, Any]], asset_id: str | None) -> list[dict[str, Any]]:
    if not asset_id:
        return artifacts
    selected: list[dict[str, Any]] = []
    for record in artifacts:
        block = _block(record)
        if record.get("record_type") in {"sizing", "application", "tuning"} and block.get("asset_id") not in {asset_id, None}:
            continue
        if record.get("record_type") == "commissioning":
            scope = block.get("scope", {})
            if asset_id not in scope.get("asset_ids", []):
                continue
        selected.append(record)
    return selected


def build_engineering_report(
    *,
    project: dict[str, Any],
    artifacts: list[dict[str, Any]],
    report_type: str,
    commissioning_runs: list[dict[str, Any]] | None = None,
    asset_id: str | None = None,
    spatial_document: dict[str, Any] | None = None,
    spatial_catalog: dict[str, Any] | None = None,
    actor: str = "api",
) -> dict[str, Any]:
    if report_type not in ENGINEERING_REPORT_TYPES:
        raise ReportValidationError("REPORT_OPTION_INVALID", "Tipo de informe de ingeniería desconocido", path="/options/engineering_report_type")
    project_id = project["record_id"]
    installations = project.get("installations") or []
    if not installations:
        raise ReportValidationError("REPORT_SCOPE_INVALID", "El proyecto no contiene instalaciones", path="/scope/installation_id")
    installation_id = installations[0]["installation_id"]
    if asset_id and asset_id not in {item.get("asset_id") for item in project.get("assets", [])}:
        raise ReportValidationError("REPORT_SCOPE_INVALID", "Equipo del alcance inexistente", path="/scope/asset_ids")
    scope: dict[str, Any] = {"installation_id": installation_id}
    if asset_id:
        scope["asset_ids"] = [asset_id]
    records = _filter_asset(artifacts, asset_id)
    now = datetime.now(timezone.utc).isoformat()
    start = project.get("created_at", now)
    if start >= now:
        start = now
    period = {"start": start, "end": now, "timezone": "UTC", "semi_open": True, "granularity": "none", "dst_fold": None}
    template = normalize_template("ingenieria")
    options = {
        "include_simulated": True,
        "correction_state": "vigente",
        "detail": True,
        "project_id": project_id,
        "project_revision": int(project.get("revision", 1)),
        "engineering_report_type": report_type,
    }
    if asset_id:
        options["asset_id"] = asset_id

    sizing = _artifact_blocks(records, "sizing")
    applications = _artifact_blocks(records, "application")
    tuning = _artifact_blocks(records, "tuning")
    sequences = _artifact_blocks(records, "sequence")
    commissioning = _artifact_blocks(records, "commissioning")

    def sizing_section(index: int, record: dict[str, Any]) -> dict[str, Any]:
        payload = record.get("payload", {})
        results = payload.get("results", {})
        validity = payload.get("validity", {})
        metrics = [
            _eng_metric(f"sizing_{index}_torque", "Par requerido", _value_pair(results.get("required_torque_nm"))[0], "N*m"),
            _eng_metric(f"sizing_{index}_power", "Potencia requerida", _value_pair(results.get("required_power_w"))[0], "W"),
            _eng_metric(f"sizing_{index}_rms", "Par eficaz", _value_pair(results.get("rms_torque_nm"))[0], "N*m"),
            _eng_metric(f"sizing_{index}_braking", "Energía de frenado", _value_pair(results.get("braking_energy_j"))[0], "J"),
            _eng_metric(f"sizing_{index}_thermal", "Elevación térmica", _value_pair(results.get("thermal_rise_k"))[0], "K"),
        ]
        calc_rows = []
        for calc in payload.get("calculations", []):
            calc_rows.append({
                "calculation_id": calc.get("calc_id") or calc.get("calculation_id", ""),
                "formula": calc.get("formula_ref", ""),
                "value": _value_pair(calc.get("value"))[0],
                "unit": _value_pair(calc.get("value"))[1],
                "inputs": ", ".join(sorted((calc.get("inputs") or {}).keys())),
            })
        tables = []
        if calc_rows:
            tables.append(_eng_table("calculations", "Fórmulas y resultados", [
                ("calculation_id", "Cálculo", "string"), ("formula", "Fórmula", "string"),
                ("value", "Resultado", "decimal"), ("unit", "Unidad", "string"), ("inputs", "Entradas", "string"),
            ], calc_rows))
        return _eng_section(
            f"r-ing-electromechanical-{index}", f"Memoria de cálculo {record.get('record_id')}",
            metrics, period, scope, tables=tables,
            limitations=list(validity.get("warnings", [])),
            status="parcial" if validity.get("domain") != "nominal" else None,
        )

    def selection_sections() -> list[dict[str, Any]]:
        sections = []
        for index, record in enumerate(sizing):
            selection = record.get("payload", {}).get("selection", {})
            metrics = [
                _eng_metric(f"selection_{index}_status", "Estado de selección", None if not selection else (1 if selection.get("status") == "propuesta" else 0), "1",
                            quality="valida" if selection.get("status") == "propuesta" else "parcial"),
                _eng_metric(f"selection_{index}_alternatives", "Alternativas comparadas", len(selection.get("alternatives", []))),
            ]
            rows = []
            for component in selection.get("components", []):
                for check in component.get("checks", []):
                    rows.append({
                        "component": component.get("catalog_ref", {}).get("id", ""),
                        "check": check.get("check_id", ""), "required": check.get("required"),
                        "offered": check.get("offered"), "unit": check.get("unit"),
                        "margin": check.get("margin"), "verdict": check.get("verdict"),
                    })
            tables = []
            if rows:
                tables.append(_eng_table("selection-checks", "Comprobaciones de selección", [
                    ("component", "Componente", "string"), ("check", "Comprobación", "string"),
                    ("required", "Requerido", "decimal"), ("offered", "Ofrecido", "decimal"),
                    ("unit", "Unidad", "string"), ("margin", "Margen", "decimal"), ("verdict", "Veredicto", "string"),
                ], rows))
            sections.append(_eng_section(
                f"r-ing-selection-{index}", f"Selección de componentes {record.get('record_id')}",
                metrics, period, scope, tables=tables,
                limitations=["Alternativa B22 verificada no aprobada; no constituye compra ni certificación."] if selection.get("alternatives") else [],
            ))
        if not sections:
            sections.append(_eng_section("r-ing-selection", "Selección y comparación de componentes", [
                _eng_metric("selection_artifacts", "Estudios de dimensionamiento", 0),
            ], period, scope, status="vacio"))
        return sections

    def application_sections() -> list[dict[str, Any]]:
        sections = []
        for index, record in enumerate(applications):
            payload = record.get("payload", {})
            block = _block(record)
            parameters = payload.get("parameters", {})
            rows = []
            for name, item in sorted(parameters.items()):
                value, unit = _value_pair(item)
                rows.append({"parameter": name, "value": value, "unit": unit, "data_class": item.get("data_class", "") if isinstance(item, dict) else ""})
            envelope = payload.get("operating_envelope", {})
            metrics = [
                _eng_metric(f"application_{index}_parameters", "Parámetros declarados", len(parameters)),
                _eng_metric(f"application_{index}_max_speed", "Velocidad máxima", _value_pair(envelope.get("max_speed_rad_s"))[0], "rad/s"),
                _eng_metric(f"application_{index}_max_torque", "Par máximo", _value_pair(envelope.get("max_torque_nm"))[0], "N*m"),
            ]
            sections.append(_eng_section(
                f"r-ing-application-{index}", f"Caracterización {block.get('kind', 'aplicación')} {record.get('record_id')}",
                metrics, period, scope,
                tables=[_eng_table("parameters", "Parámetros", [
                    ("parameter", "Parámetro", "string"), ("value", "Valor", "decimal"),
                    ("unit", "Unidad", "string"), ("data_class", "Clase", "string"),
                ], rows)],
                limitations=[str(item) for item in payload.get("validity", {}).get("warnings", [])],
            ))
        if not sections:
            sections.append(_eng_section("r-ing-application", "Caracterización de aplicaciones industriales", [
                _eng_metric("application_artifacts", "Aplicaciones", 0),
            ], period, scope, status="vacio"))
        return sections

    def dynamic_model_sections() -> list[dict[str, Any]]:
        sections = []
        for index, record in enumerate(tuning):
            payload = record.get("payload", {})
            plant = payload.get("plant_model", {})
            rows = []
            for name, item in sorted((plant.get("parameters") or {}).items()):
                value, unit = _value_pair(item)
                rows.append({"parameter": name, "value": value, "unit": unit})
            metrics = [
                _eng_metric(f"model_{index}_order", "Orden", plant.get("order")),
                _eng_metric(f"model_{index}_parameters", "Parámetros", len(rows)),
            ]
            sections.append(_eng_section(
                f"r-ing-dynamic-model-{index}", f"Modelo dinámico {record.get('record_id')}",
                metrics, period, scope,
                tables=[_eng_table("model-parameters", "Parámetros identificados", [
                    ("parameter", "Parámetro", "string"), ("value", "Valor", "decimal"), ("unit", "Unidad", "string"),
                ], rows)],
                limitations=[f"Estructura {plant.get('structure', 'no declarada')}; validez {plant.get('validity', {}).get('domain', 'desconocida')}."],
            ))
        if not sections:
            sections.append(_eng_section("r-ing-dynamic-model", "Identificación de modelos dinámicos", [
                _eng_metric("model_artifacts", "Modelos identificados", 0),
            ], period, scope, status="vacio"))
        return sections

    def tuning_sections() -> list[dict[str, Any]]:
        sections = []
        for index, record in enumerate(tuning):
            results = record.get("payload", {}).get("results", {})
            gains = results.get("gains", {})
            margins = results.get("margins", {})
            transient = results.get("transient", {})
            convergence = results.get("convergence", {})
            metrics = [
                _eng_metric(f"tuning_{index}_kp", "Kp", _value_pair(gains.get("kp"))[0], "1"),
                _eng_metric(f"tuning_{index}_ki", "Ki", _value_pair(gains.get("ki"))[0], "1/s"),
                _eng_metric(f"tuning_{index}_pm", "Margen de fase", _value_pair(margins.get("phase_margin_deg"))[0], "deg"),
                _eng_metric(f"tuning_{index}_overshoot", "Sobreimpulso", _value_pair(transient.get("overshoot_pct"))[0], "%"),
                _eng_metric(f"tuning_{index}_settling", "Asentamiento", _value_pair(transient.get("settling_s"))[0], "s"),
                _eng_metric(f"tuning_{index}_iterations", "Iteraciones", convergence.get("iterations")),
            ]
            sections.append(_eng_section(
                f"r-ing-tuning-{index}", f"Sintonización {record.get('record_id')}",
                metrics, period, scope,
                limitations=["Resultado simulado; requiere aplicación autorizada por B17 y verificación posterior."],
                status="parcial" if convergence.get("converged") is not True else None,
            ))
        if not sections:
            sections.append(_eng_section("r-ing-tuning", "Sintonización, estabilidad y respuesta", [
                _eng_metric("tuning_artifacts", "Estudios de sintonización", 0),
            ], period, scope, status="vacio"))
        return sections

    def sequence_sections() -> list[dict[str, Any]]:
        sections = []
        for index, record in enumerate(sequences):
            payload = record.get("payload", {})
            compiled = payload.get("compiled", {})
            metrics = [
                _eng_metric(f"sequence_{index}_steps", "Etapas", len(payload.get("steps", []))),
                _eng_metric(f"sequence_{index}_transitions", "Transiciones", len(payload.get("transitions", []))),
                _eng_metric(f"sequence_{index}_scan", "Período de scan", (payload.get("timing") or {}).get("scan_period_ms"), "ms"),
                _eng_metric(f"sequence_{index}_watchdog", "Watchdog", (payload.get("timing") or {}).get("watchdog_ms"), "ms"),
            ]
            rows = [{"step_id": step.get("step_id"), "name": step.get("name", ""), "initial": str(step.get("initial", False)), "actions": len(step.get("actions", []))} for step in payload.get("steps", [])]
            findings = []
            if not compiled:
                findings.append({"finding_id": f"sequence-{index}-uncompiled", "title": "Sin artefacto compilado", "description": "La secuencia no se ha compilado.", "state": "abierto"})
            sections.append(_eng_section(
                f"r-ing-sequence-{index}", f"Secuencia {record.get('record_id')}",
                metrics, period, scope,
                tables=[_eng_table("steps", "Etapas", [
                    ("step_id", "Etapa", "string"), ("name", "Nombre", "string"),
                    ("initial", "Inicial", "string"), ("actions", "Acciones", "integer"),
                ], rows)],
                findings=findings,
                limitations=["Validación estructural y runtime L3; el runtime L2 del núcleo no está integrado."],
                status="completo" if compiled else "parcial",
            ))
        if not sections:
            sections.append(_eng_section("r-ing-sequence", "Validación de secuencias SFC/GRAFCET", [
                _eng_metric("sequence_artifacts", "Secuencias", 0),
            ], period, scope, status="vacio"))
        return sections

    def commissioning_sections() -> list[dict[str, Any]]:
        runs_by_protocol: dict[str | None, list[dict[str, Any]]] = {}
        if commissioning:
            for run in commissioning_runs or ():
                runs_by_protocol.setdefault(run.get("protocol_id"), []).append(run)
        sections = []
        for index, record in enumerate(commissioning):
            block = _block(record)
            cases = record.get("payload", {}).get("cases", [])
            related = runs_by_protocol.get(record.get("record_id"), [])
            latest = related[-1] if related else None
            metrics = [
                _eng_metric(f"commissioning_{index}_cases", "Casos", len(cases)),
                _eng_metric(f"commissioning_{index}_runs", "Ejecuciones", len(related)),
                _eng_metric(f"commissioning_{index}_pass", "Casos conformes", (latest or {}).get("coverage", {}).get("pass")),
            ]
            rows = [{"case_id": case.get("case_id"), "expected": str((case.get("expected") or {}).get("value", "")), "tolerance": str((case.get("expected") or {}).get("tolerance", "")), "scenario": str((case.get("scenario_ref") or {}).get("id", ""))} for case in cases]
            findings = []
            if latest:
                for result in latest.get("results", []):
                    if result.get("status") != "pass":
                        findings.append({"finding_id": f"{latest.get('run_id')}-{result.get('case_id')}", "title": f"Caso {result.get('case_id')} no conforme", "description": f"Desviación {result.get('deviation')}", "state": "abierto"})
            sections.append(_eng_section(
                f"r-ing-commissioning-{index}", f"Puesta en marcha virtual {record.get('record_id')}",
                metrics, period, scope,
                tables=[_eng_table("cases", "Casos del protocolo", [
                    ("case_id", "Caso", "string"), ("scenario", "Escenario", "string"),
                    ("expected", "Esperado", "decimal"), ("tolerance", "Tolerancia", "decimal"),
                ], rows)],
                findings=findings,
                limitations=["Ejecución virtual; no acredita puesta en marcha física ni aptitud industrial."],
                status="completo" if latest and latest.get("verdict", {}).get("status") == "pass" else "parcial",
            ))
        if not sections:
            sections.append(_eng_section("r-ing-commissioning", "Protocolo e informe de puesta en marcha virtual", [
                _eng_metric("commissioning_artifacts", "Protocolos", 0),
            ], period, scope, status="vacio"))
        return sections

    if report_type == "project_dossier":
        requirements = project.get("traceability", [])
        covered = sum(1 for item in requirements if item.get("status") == "cubierto")
        assets = project.get("assets", [])
        sections = [
            _eng_section("r-ing-project", "Expediente técnico del proyecto", [
                _eng_metric("project_assets", "Equipos", len(assets)),
                _eng_metric("project_installations", "Instalaciones", len(installations)),
                _eng_metric("project_requirements", "Requisitos", len(requirements)),
                _eng_metric("project_requirements_covered", "Requisitos cubiertos", covered),
                _eng_metric("project_artifacts", "Artefactos", len(records)),
            ], period, scope,
                tables=[_eng_table("assets", "Equipos", [
                    ("asset_id", "Equipo", "string"), ("name", "Nombre", "string"),
                    ("asset_kind", "Tipo", "string"), ("family", "Familia", "string"),
                    ("variant", "Variante", "string"), ("status", "Estado", "string"),
                ], [{"asset_id": item.get("asset_id"), "name": item.get("name"), "asset_kind": item.get("asset_kind"), "family": item.get("family"), "variant": item.get("variant"), "status": item.get("status")} for item in assets])],
                limitations=["Expediente virtual; no acredita conformidad ni aptitud industrial."],
            ),
            _eng_section("r-ing-traceability", "Trazabilidad requisito-artefacto-evidencia", [
                _eng_metric("requirements_total", "Requisitos registrados", len(requirements)),
                _eng_metric("requirements_covered", "Requisitos cubiertos", covered),
            ], period, scope, status="completo" if requirements and covered == len(requirements) else "parcial"),
        ]
    elif report_type == "electromechanical":
        sections = [sizing_section(index, record) for index, record in enumerate(sizing)]
        if not sections:
            sections = [_eng_section("r-ing-electromechanical", "Memoria de cálculo electromecánico", [
                _eng_metric("sizing_artifacts", "Estudios de dimensionamiento", 0),
            ], period, scope, status="vacio")]
    elif report_type == "component_selection":
        sections = selection_sections()
    elif report_type == "application_characterization":
        sections = application_sections()
    elif report_type == "dynamic_models":
        sections = dynamic_model_sections()
    elif report_type == "controller_tuning":
        sections = tuning_sections()
    elif report_type == "sequence_validation":
        sections = sequence_sections()
    elif report_type == "commissioning":
        sections = commissioning_sections()
    else:  # consolidated
        approved_total = sum(1 for record in records if record.get("status") == "aprobado")
        requirements = project.get("traceability", [])
        covered = sum(1 for item in requirements if item.get("status") == "cubierto")
        sections = [
            _eng_section("r-ing-consolidated", "Informe consolidado de ingeniería", [
                _eng_metric("engineering_artifacts", "Artefactos de ingeniería", len(records)),
                _eng_metric("engineering_approved", "Artefactos aprobados", approved_total),
                _eng_metric("engineering_sizing", "Dimensionamientos", len(sizing)),
                _eng_metric("engineering_applications", "Aplicaciones", len(applications)),
                _eng_metric("engineering_tuning", "Sintonizaciones", len(tuning)),
                _eng_metric("engineering_sequences", "Secuencias", len(sequences)),
                _eng_metric("engineering_commissioning", "Protocolos", len(commissioning)),
                _eng_metric("engineering_traceability", "Requisitos cubiertos", covered),
            ], period, scope,
                limitations=["Informe consolidado virtual; no acredita aptitud industrial ni aceptación formal."],
            ),
            *selection_sections(),
            *tuning_sections(),
            *sequence_sections(),
            *commissioning_sections(),
        ]

    if spatial_document:
        plan = _plan_figure(spatial_document, spatial_catalog, None)
        spatial_placements = spatial_document.get("placements") or []
        spatial_routes = spatial_document.get("routes") or []
        spatial_bindings = (spatial_document.get("bindings") or {}).get("visual") or []
        inventory = [
            {
                "placement_id": placement.get("placement_id", ""),
                "symbol_id": placement.get("symbol_id", ""),
                "width_mm": (placement.get("footprint_mm") or {}).get("width", 0),
                "height_mm": (placement.get("footprint_mm") or {}).get("height", 0),
                "rotation_deg": placement.get("rotation_deg", 0),
            }
            for placement in spatial_placements
        ]
        connection_rows = [
            {
                "route_id": route.get("route_id", ""),
                "domain": route.get("domain", ""),
                "connection_type": route.get("connection_type", ""),
            }
            for route in spatial_routes
        ]
        sections.append({
            "section_id": "spatial-evidence",
            "family": "R-ING-01",
            "title": "Evidencia espacial 2D",
            "status": "completo",
            "period": period,
            "scope": scope,
            "metrics": [
                _eng_metric("spatial_components", "Componentes del plano", len(spatial_placements)),
                _eng_metric("spatial_connections", "Conexiones del plano", len(spatial_routes)),
                _eng_metric("spatial_bindings", "Vinculaciones físicas", len(spatial_bindings)),
            ],
            "series": [],
            "tables": [
                _eng_table("spatial_components", "Componentes y dimensiones", [
                    ("placement_id", "Componente", "string"), ("symbol_id", "Símbolo", "string"),
                    ("width_mm", "Ancho", "decimal"), ("height_mm", "Alto", "decimal"),
                    ("rotation_deg", "Rotación", "decimal"),
                ], inventory),
                _eng_table("spatial_connections", "Conexiones", [
                    ("route_id", "Ruta", "string"), ("domain", "Dominio", "string"),
                    ("connection_type", "Tipo", "string"),
                ], connection_rows),
            ],
            "figures": [plan],
            "findings": [],
            "quality": {"coverage": "1", "gaps": [], "excluded": 0, "conflicts": 0},
            "limitations": ["plano_de_representacion", "sin_validacion_fisica"],
            "provenance": {"sessions": [], "sources": [{"kind": "spatial", "ref": spatial_document.get("spatial_id", "")}], "data_modes": ["simulado"]},
        })

    counts = {key: len(_artifact_blocks(records, key)) for key in ("sizing", "application", "tuning", "sequence", "commissioning")}
    all_metrics = [metric for section in sections for metric in section["metrics"]]
    present = sum(1 for metric in all_metrics if metric.get("value") is not None)
    summary_status = "completo" if all_metrics and present == len(all_metrics) else ("parcial" if present else "vacio")
    document: dict[str, Any] = {
        "schema_version": "controlcore.report/1",
        "report_id": "",
        "revision": 1,
        "content_hash": "",
        "generated_at": now,
        "generator": {"name": "ControlCore", "version": "0.51.0"},
        "template": template,
        "families": ["R-ING-01"],
        "scope": scope,
        "period": period,
        "options": options,
        "summary": {
            "status": summary_status,
            "metrics": [
                _eng_metric("engineering_artifacts", "Artefactos de ingeniería", len(records)),
                _eng_metric("engineering_approved", "Artefactos aprobados", sum(1 for record in records if record.get("status") == "aprobado")),
            ],
            "findings_count": sum(len(section["findings"]) for section in sections),
            "coverage": "1" if records else "0",
            "data_modes": {"fisico": 0, "simulado": 1, "desconocido": 0},
        },
        "sections": sections,
        "data_quality": {"status": "valida"},
        "provenance": {
            "project_id": project_id,
            "revision": int(project.get("revision", 1)),
            "artifacts": len(records),
            "artifact_counts": counts,
            "report_type": report_type,
            "actor": actor,
        },
        "limitations": [
            "Informe de ingeniería virtual; no acredita aptitud industrial, conformidad normativa ni validación física.",
            "Los resultados simulados requieren verificación independiente y aceptación formal.",
        ],
    }
    document["report_id"] = report_identity(
        families=document["families"], scope=scope,
        period={key: period[key] for key in ("start", "end", "timezone", "semi_open", "granularity", "dst_fold")},
        options=options, template_ref=f"{template['template_id']}@{template['version']}",
    )
    document["content_hash"] = content_hash(document)
    validate_report(document)
    return document


# ---------------------------------------------------------------------------
# B47.7 — evidencia espacial 2D (familia R-ESP-01)
# ---------------------------------------------------------------------------

SPATIAL_REPORT_TYPES: dict[str, str] = {
    "spatial_evidence": "Evidencia espacial 2D de máquina",
}


def _spatial_metric(
    metric_id: str,
    label: str,
    value: Any,
    unit: str = "count",
    *,
    coverage: str = "1",
    quality: str = "valida",
    source: str = "spatial",
) -> dict[str, Any]:
    if value is None:
        return {
            "metric_id": metric_id, "label": label, "magnitude": "count",
            "value": None, "aggregation": "count", "coverage": "0",
            "quality": "no_calculable", "data_mode": "simulado",
            "sources": [{"kind": "spatial", "ref": source}],
        }
    if isinstance(value, bool):
        value = 1 if value else 0
    return {
        "metric_id": metric_id, "label": label, "magnitude": "count",
        "value": str(value), "unit": unit, "aggregation": "count",
        "coverage": coverage, "quality": quality, "data_mode": "simulado",
        "sources": [{"kind": "spatial", "ref": source}],
    }


def _spatial_table(table_id: str, title: str, columns: list[tuple[str, str, str]], rows: list[dict[str, Any]]) -> dict[str, Any]:
    return {
        "table_id": table_id,
        "title": title,
        "columns": [{"key": key, "label": label, "type": kind, "unit": None} for key, label, kind in columns],
        "rows": rows,
        "truncated": False,
        "row_count": len(rows),
    }


PLAN_CATEGORY_COLORS = {
    "motor": "#1f5f8b", "drive": "#6b4a1f", "supply": "#7a2f2f", "sensor": "#315a7a",
    "controller": "#4a4a6b", "load": "#166b63", "protection": "#6a3d00", "connectivity": "#4d5865",
    "transmission": "#5b4a8a", "fluid": "#1f6f7a", "conveying": "#3f6b3a", "air": "#2b5f8f",
    "lifting": "#7a5a00", "pneumatic": "#3f5a78", "winding": "#7a3f5f", "motion": "#4a5f6b",
}
PLAN_DOMAIN_COLORS = {
    "electrical": "#b45309", "mechanical": "#334155", "communication": "#0f766e",
    "containment": "#6b7280", "hydraulic": "#1d4ed8", "pneumatic": "#7c3aed",
}
PLAN_STATUS_COLORS = {"ok": "#1b5e20", "warn": "#8a4b00", "alarm": "#a01818", "unknown": "#4a5560"}


def _plan_color(value: str | None, body: str, contrast: str = "#ffffff") -> str:
    if not value or value in ("body",):
        return body
    if value == "stroke":
        return "#243242"
    if value == "contrast":
        return contrast
    if value in ("none", "transparent"):
        return "none"
    return value


def _path_points(d: str) -> list[tuple[float, float]]:
    import re
    tokens = re.findall(r"[MLQZmlqz]|[-+]?\d*\.?\d+", d)
    points: list[tuple[float, float]] = []
    index = 0
    command = "M"
    current = (0.0, 0.0)
    while index < len(tokens):
        token = tokens[index]
        if token.upper() in {"M", "L", "Q", "Z"}:
            command = token.upper()
            index += 1
            if command == "Z":
                if points:
                    points.append(points[0])
                continue
        try:
            if command in {"M", "L"}:
                x, y = float(tokens[index]), float(tokens[index + 1])
                index += 2
                current = (x, y)
                points.append(current)
                command = "L"
            elif command == "Q":
                x1, y1, x, y = (float(tokens[index + offset]) for offset in range(4))
                index += 4
                start = current
                for step in range(1, 9):
                    t = step / 8
                    px = (1 - t) ** 2 * start[0] + 2 * (1 - t) * t * x1 + t ** 2 * x
                    py = (1 - t) ** 2 * start[1] + 2 * (1 - t) * t * y1 + t ** 2 * y
                    points.append((px, py))
                current = (x, y)
            else:
                index += 1
        except (IndexError, ValueError):
            break
    return points


def _plan_figure(document: dict[str, Any], catalog: dict[str, Any] | None = None, states: list[dict[str, Any]] | None = None) -> dict[str, Any]:
    placements = document.get("placements") or []
    routes = document.get("routes") or []
    symbols = (catalog or {}).get("symbols") or {}
    points: list[tuple[float, float]] = []
    for placement in placements:
        anchor = placement.get("anchor_mm") or {}
        footprint = placement.get("footprint_mm") or {}
        x = float(anchor.get("x", 0)) + float(footprint.get("x", 0))
        y = float(anchor.get("y", 0)) + float(footprint.get("y", 0))
        points.extend([(x, y), (x + float(footprint.get("width", 1)), y + float(footprint.get("height", 1)))])
    for route in routes:
        for point in route.get("waypoints_mm") or []:
            points.append((float(point.get("x", 0)), float(point.get("y", 0))))
    if not points:
        points = [(0.0, 0.0), (1000.0, 1000.0)]
    min_x = min(point[0] for point in points)
    min_y = min(point[1] for point in points)
    max_x = max(point[0] for point in points)
    max_y = max(point[1] for point in points)
    width = max(1.0, max_x - min_x)
    height = max(1.0, max_y - min_y)
    margin = max(width, height) * 0.04
    view_w = width + margin * 2
    view_h = height + margin * 2

    def screen(x: float, y: float) -> tuple[float, float]:
        return (x - min_x + margin, max_y - y + margin)

    status_by_spatial: dict[str, str] = {}
    for row in states or []:
        asset = str(row.get("asset_id", ""))
        state = str(row.get("state", ""))
        if asset and state.startswith("operating_state="):
            status_by_spatial[asset] = "alarm" if "0" in state else "ok"

    shapes: list[dict[str, Any]] = []
    plan_placements = []
    for placement in placements:
        placement_id = str(placement.get("placement_id", ""))
        anchor = placement.get("anchor_mm") or {}
        footprint = placement.get("footprint_mm") or {}
        ax, ay = float(anchor.get("x", 0)), float(anchor.get("y", 0))
        rotation = float(placement.get("rotation_deg", 0) or 0)
        radians = rotation * 3.141592653589793 / 180.0
        cos_r, sin_r = __import__("math").cos(radians), __import__("math").sin(radians)

        def transform(local_x: float, local_y: float) -> tuple[float, float]:
            world_x = ax + local_x * cos_r - local_y * sin_r
            world_y = ay + local_x * sin_r + local_y * cos_r
            return screen(world_x, world_y)

        symbol_id = str(placement.get("symbol_id", ""))
        definition = symbols.get(symbol_id) or {}
        category = str(definition.get("category") or definition.get("equipment_kind") or "load")
        body = PLAN_CATEGORY_COLORS.get(category, PLAN_CATEGORY_COLORS.get(str(definition.get("equipment_kind", "")), "#4d5865"))
        primitives = list(definition.get("primitives") or [])
        for part in definition.get("moving_parts") or []:
            primitives.extend(part.get("primitives") or [])
        for primitive in primitives:
            if primitive.get("part_id"):
                continue
            kind = primitive.get("type")
            fill = _plan_color(primitive.get("fill"), body)
            stroke = _plan_color(primitive.get("stroke"), body)
            stroke_width = float(primitive.get("strokeWidth", 8) or 8)
            if kind == "rect":
                x, y = float(primitive.get("x", 0)), float(primitive.get("y", 0))
                w, h = float(primitive.get("width", 1)), float(primitive.get("height", 1))
                corners = [transform(x, y), transform(x + w, y), transform(x + w, y + h), transform(x, y + h)]
                shapes.append({"type": "polygon", "points": corners, "fill": fill, "stroke": stroke, "width": stroke_width})
            elif kind == "circle":
                cx, cy = transform(float(primitive.get("cx", 0)), float(primitive.get("cy", 0)))
                shapes.append({"type": "circle", "cx": cx, "cy": cy, "r": float(primitive.get("r", 1)), "fill": fill, "stroke": stroke, "width": stroke_width})
            elif kind == "line":
                shapes.append({"type": "line", "points": [transform(float(primitive.get("x1", 0)), float(primitive.get("y1", 0))), transform(float(primitive.get("x2", 0)), float(primitive.get("y2", 0)))], "stroke": stroke, "width": stroke_width})
            elif kind in ("polyline", "polygon"):
                local = [(float(p[0]), float(p[1])) for p in primitive.get("points") or []]
                shapes.append({"type": kind, "points": [transform(x, y) for x, y in local], "fill": fill if kind == "polygon" else "none", "stroke": stroke, "width": stroke_width})
            elif kind == "path":
                local = _path_points(str(primitive.get("d", "")))
                if local:
                    shapes.append({"type": "polyline", "points": [transform(x, y) for x, y in local], "fill": "none", "stroke": stroke, "width": stroke_width})
            elif kind == "text":
                tx, ty = transform(float(primitive.get("x", 0)), float(primitive.get("y", 0)))
                shapes.append({"type": "text", "x": tx, "y": ty, "text": str(primitive.get("text", "")), "size": float(primitive.get("size", 120)), "anchor": str(primitive.get("anchor", "middle")), "fill": _plan_color(primitive.get("fill"), body, "#243242")})
        # footprint outline
        fx, fy = float(footprint.get("x", 0)), float(footprint.get("y", 0))
        fw, fh = float(footprint.get("width", 1)), float(footprint.get("height", 1))
        outline = [transform(fx, fy), transform(fx + fw, fy), transform(fx + fw, fy + fh), transform(fx, fy + fh)]
        shapes.append({"type": "polygon", "points": outline, "fill": "none", "stroke": "#94a3b8", "width": 3})
        anchor_screen = screen(ax, ay)
        status = status_by_spatial.get(placement_id, "unknown")
        shapes.append({"type": "circle", "cx": anchor_screen[0], "cy": anchor_screen[1], "r": 28, "fill": "none", "stroke": PLAN_STATUS_COLORS[status], "width": 6})
        label = str(placement.get("metadata", {}).get("label") or definition.get("label") or placement_id)
        plan_placements.append({
            "id": placement_id, "label": label,
            "x": transform(fx, fy + fh)[0], "y": transform(fx, fy + fh)[1],
            "width": fw, "height": fh, "rotation_deg": rotation, "status": status,
        })

    plan_routes = []
    for route in routes:
        route_points = [screen(float(point.get("x", 0)), float(point.get("y", 0))) for point in route.get("waypoints_mm") or []]
        domain = str(route.get("domain", ""))
        plan_routes.append({"id": route.get("route_id", ""), "domain": domain, "points": route_points})
        if len(route_points) > 1:
            shapes.append({"type": "polyline", "points": route_points, "fill": "none", "stroke": PLAN_DOMAIN_COLORS.get(domain, "#5f6f7e"), "width": 8})

    svg_parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {view_w:.2f} {view_h:.2f}" role="img" aria-label="Plano 2D de máquina">',
        f'<rect x="0" y="0" width="{view_w:.2f}" height="{view_h:.2f}" fill="#f7fafc"/>',
    ]
    for shape in shapes:
        kind = shape["type"]
        if kind == "polygon":
            svg_parts.append(f'<polygon points="{" ".join(f"{x:.2f},{y:.2f}" for x, y in shape["points"])}" fill="{shape.get("fill", "none")}" stroke="{shape.get("stroke", "none")}" stroke-width="{shape.get("width", 2):.2f}"/>')
        elif kind == "polyline":
            svg_parts.append(f'<polyline points="{" ".join(f"{x:.2f},{y:.2f}" for x, y in shape["points"])}" fill="none" stroke="{shape.get("stroke", "none")}" stroke-width="{shape.get("width", 2):.2f}"/>')
        elif kind == "line":
            (x1, y1), (x2, y2) = shape["points"]
            svg_parts.append(f'<line x1="{x1:.2f}" y1="{y1:.2f}" x2="{x2:.2f}" y2="{y2:.2f}" stroke="{shape.get("stroke", "none")}" stroke-width="{shape.get("width", 2):.2f}"/>')
        elif kind == "circle":
            svg_parts.append(f'<circle cx="{shape["cx"]:.2f}" cy="{shape["cy"]:.2f}" r="{shape["r"]:.2f}" fill="{shape.get("fill", "none")}" stroke="{shape.get("stroke", "none")}" stroke-width="{shape.get("width", 2):.2f}"/>')
        elif kind == "text":
            svg_parts.append(f'<text x="{shape["x"]:.2f}" y="{shape["y"]:.2f}" text-anchor="{shape.get("anchor", "middle")}" dominant-baseline="middle" font-size="{shape.get("size", 120):.2f}" fill="{shape.get("fill", "#243242")}">{_svg_text(shape.get("text", ""))}</text>')
    svg_parts.append("</svg>")
    return {
        "figure_id": "spatial-plan",
        "title": "Plano 2D de máquina",
        "kind": "plan",
        "svg": "".join(svg_parts),
        "plan": {
            "bounds": {"min_x": min_x, "min_y": min_y, "width": width, "height": height, "margin": margin},
            "placements": plan_placements,
            "routes": plan_routes,
            "shapes": shapes,
        },
    }


def _svg_text(value: str) -> str:
    return (
        value.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
        .replace('"', "&quot;").replace("'", "&#39;")
    )


def _spatial_section(
    section_id: str,
    title: str,
    metrics: list[dict[str, Any]],
    period: dict[str, Any],
    scope: dict[str, Any],
    *,
    tables: list[dict[str, Any]] | None = None,
    series: list[dict[str, Any]] | None = None,
    figures: list[dict[str, Any]] | None = None,
    findings: list[dict[str, Any]] | None = None,
    limitations: list[str] | None = None,
    status: str | None = None,
) -> dict[str, Any]:
    if status is None:
        if not metrics or all(item.get("value") is None for item in metrics):
            status = "vacio"
        elif any(item.get("value") is None for item in metrics):
            status = "parcial"
        else:
            status = "completo"
    return {
        "section_id": section_id,
        "family": "R-ESP-01",
        "title": title,
        "status": status,
        "period": period,
        "scope": scope,
        "metrics": metrics,
        "series": series or [],
        "tables": tables or [],
        "figures": figures or [],
        "findings": findings or [],
        "quality": {
            "coverage": next((item.get("coverage") for item in metrics if item.get("value") is not None), "0"),
            "gaps": [],
            "excluded": 0,
            "conflicts": 0,
        },
        "limitations": limitations or [],
        "provenance": {
            "sessions": [],
            "sources": [{"kind": "spatial", "ref": "B39+B47"}],
            "data_modes": ["simulado"],
        },
    }


def build_spatial_report(
    document: dict[str, Any],
    catalog: dict[str, Any] | None = None,
    *,
    options: dict[str, Any] | None = None,
    actor: str = "api",
) -> dict[str, Any]:
    from spatial_contract import validate_document as validate_spatial_document

    request_options = options or {}
    family = "R-ESP-01"
    template = normalize_template("espacial")
    installation_id = str(request_options.get("installation_id") or "spatial")
    scope = normalize_scope({"installation_id": installation_id, "spatial_id": document.get("spatial_id", "")})
    now_dt = datetime.now(timezone.utc)
    now = now_dt.isoformat()
    period_input = request_options.get("period") or {
        "start": (now_dt - timedelta(hours=1)).isoformat(), "end": now,
        "timezone": "UTC", "granularity": "none",
    }
    period = normalize_period(period_input)
    revision = int(document.get("revision", 1))
    digest = str((document.get("integrity") or {}).get("digest", ""))
    report_options = {
        "include_simulated": True,
        "correction_state": "vigente",
        "detail": True,
        "spatial_report_type": "spatial_evidence",
        "spatial_revision": revision,
        "spatial_digest": digest,
    }
    identity_period = {key: period[key] for key in ("start", "end", "timezone", "semi_open", "granularity", "dst_fold") if key in period}
    template_ref = f"{template['template_id']}@{template['version']}"

    placements = document.get("placements") or []
    routes = document.get("routes") or []
    bindings = document.get("bindings") or {}
    relations = document.get("relations") or []
    visual = bindings.get("visual") or []
    issues = validate_spatial_document(document, catalog)
    errors = [issue for issue in issues if issue.get("severity") == "error"]
    warnings = [issue for issue in issues if issue.get("severity") == "warning"]
    connected = set()
    for route in routes:
        for endpoint in (route.get("from") or {}, route.get("to") or {}):
            if endpoint.get("kind") == "port":
                connected.add(endpoint.get("placement_id"))
    for relation in relations:
        connected.add((relation.get("from") or {}).get("placement_id"))
        connected.add((relation.get("to") or {}).get("placement_id"))
    disconnected = [placement.get("placement_id") for placement in placements if placement.get("placement_id") not in connected]
    domain_counts: dict[str, int] = {}
    for route in routes:
        domain = str(route.get("domain", ""))
        domain_counts[domain] = domain_counts.get(domain, 0) + 1

    plan = _plan_figure(document, catalog, request_options.get("states"))
    inventory_rows = []
    for placement in placements:
        anchor = placement.get("anchor_mm") or {}
        footprint = placement.get("footprint_mm") or {}
        symbol_id = str(placement.get("symbol_id", ""))
        definition = ((catalog or {}).get("symbols") or {}).get(symbol_id) or {}
        inventory_rows.append({
            "placement_id": placement.get("placement_id", ""),
            "label": str(placement.get("metadata", {}).get("label") or definition.get("label") or placement.get("placement_id", "")),
            "symbol_id": symbol_id,
            "equipment_kind": str(placement.get("equipment_kind", "")),
            "x_mm": anchor.get("x", 0),
            "y_mm": anchor.get("y", 0),
            "width_mm": footprint.get("width", 0),
            "height_mm": footprint.get("height", 0),
            "rotation_deg": placement.get("rotation_deg", 0),
        })
    connection_rows = []
    for route in routes:
        connection_rows.append({
            "route_id": route.get("route_id", ""),
            "domain": route.get("domain", ""),
            "connection_type": route.get("connection_type", ""),
            "from": (route.get("from") or {}).get("placement_id", ""),
            "to": (route.get("to") or {}).get("placement_id", ""),
            "functional_connection_ref": route.get("functional_connection_ref", ""),
        })
    binding_rows = []
    for binding in visual:
        binding_rows.append({
            "binding_id": binding.get("binding_id", ""),
            "spatial_id": binding.get("spatial_id", ""),
            "property": binding.get("property", ""),
            "part_id": binding.get("part_id", ""),
            "quantity": binding.get("quantity", ""),
            "unit": binding.get("unit", ""),
            "integration": binding.get("integration", ""),
            "sign": binding.get("sign", ""),
            "scale": binding.get("scale", ""),
            "offset": binding.get("offset", ""),
            "stale_after_ms": binding.get("stale_after_ms", ""),
        })
    relation_rows = []
    for relation in relations:
        relation_rows.append({
            "relation_id": relation.get("relation_id", ""),
            "kind": relation.get("kind", ""),
            "from": (relation.get("from") or {}).get("placement_id", ""),
            "to": (relation.get("to") or {}).get("placement_id", ""),
            "ratio": relation.get("ratio", ""),
            "unit": relation.get("unit", ""),
            "sign": relation.get("sign", ""),
            "model_ref": relation.get("model_ref", ""),
        })
    references = (document.get("metadata") or {}).get("references") or {}
    trace_rows = [
        {"key": "spatial_id", "value": document.get("spatial_id", "")},
        {"key": "revision", "value": revision},
        {"key": "digest", "value": digest},
        {"key": "project_id", "value": references.get("project_id", "")},
        {"key": "sequence_id", "value": references.get("sequence_id", "")},
        {"key": "scenario_id", "value": references.get("scenario_id", "")},
        {"key": "models", "value": ", ".join(sorted({str(row["model_ref"]) for row in relation_rows if row["model_ref"]}))},
    ]
    motion_series = request_options.get("motion_series") or []
    state_rows = request_options.get("states") or []
    event_rows = request_options.get("events") or []
    findings = [
        {
            "finding_id": f"spatial-event-{index + 1}",
            "kind": "evento",
            "severity": str(event.get("severity", "")) or None,
            "state": str(event.get("state", "")),
            "start": str(event.get("time", "")),
            "end": None,
            "title": str(event.get("kind", "Evento")),
            "description": str(event.get("description", "")),
            "evidence_refs": [str(event.get("id", ""))],
            "limitations": ["sin_causa_demostrada"],
            "human_review": None,
        }
        for index, event in enumerate(event_rows)
    ]

    sections = [
        _spatial_section(
            "spatial-plan", "Plano 2D y estructura",
            [
                _spatial_metric("components", "Componentes", len(placements)),
                _spatial_metric("routes", "Conexiones", len(routes)),
                _spatial_metric("visual_bindings", "Vinculaciones físicas", len(visual)),
                _spatial_metric("relations", "Relaciones explícitas", len(relations)),
                _spatial_metric("errors", "Errores de vinculación", len(errors), quality="valida" if not errors else "no_valida"),
                _spatial_metric("disconnected", "Componentes sin conexión", len(disconnected), quality="valida" if not disconnected else "parcial"),
            ],
            period, scope,
            figures=[plan],
            limitations=["plano_de_representacion", "no_es_plano_electrico_ni_mecanico_aprobado"],
        ),
        _spatial_section(
            "spatial-inventory", "Inventario de componentes",
            [
                _spatial_metric("inventory_count", "Componentes inventariados", len(inventory_rows)),
                _spatial_metric("routes_count", "Conexiones inventariadas", len(connection_rows)),
            ],
            period, scope,
            tables=[
                _spatial_table("components", "Componentes", [
                    ("placement_id", "Componente", "string"), ("label", "Etiqueta", "string"),
                    ("symbol_id", "Símbolo", "string"), ("equipment_kind", "Tipo", "string"),
                    ("x_mm", "X", "decimal"), ("y_mm", "Y", "decimal"),
                    ("width_mm", "Ancho", "decimal"), ("height_mm", "Alto", "decimal"),
                ], inventory_rows),
                _spatial_table("connections", "Conexiones", [
                    ("route_id", "Ruta", "string"), ("domain", "Dominio", "string"),
                    ("connection_type", "Tipo", "string"), ("from", "Desde", "string"),
                    ("to", "Hasta", "string"), ("functional_connection_ref", "Referencia funcional", "string"),
                ], connection_rows),
            ],
            limitations=["inventario_derivado_del_documento_espacial"],
        ),
        _spatial_section(
            "spatial-bindings", "Dimensiones y vinculaciones",
            [
                _spatial_metric("dimensions", "Componentes con dimensiones", sum(1 for row in inventory_rows if row["width_mm"] and row["height_mm"])),
                _spatial_metric("bindings", "Vínculos visuales", len(binding_rows)),
                _spatial_metric("binding_warnings", "Avisos de vinculación", len(warnings), quality="valida" if not warnings else "parcial"),
            ],
            period, scope,
            tables=[
                _spatial_table("visual_bindings", "Vinculaciones físicas", [
                    ("binding_id", "Vínculo", "string"), ("spatial_id", "Componente", "string"),
                    ("property", "Propiedad", "string"), ("part_id", "Parte", "string"),
                    ("quantity", "Magnitud", "string"), ("unit", "Unidad", "string"),
                    ("integration", "Integración", "string"), ("sign", "Signo", "string"),
                    ("scale", "Escala", "decimal"), ("offset", "Desplazamiento", "decimal"),
                    ("stale_after_ms", "Frescura", "decimal"),
                ], binding_rows),
            ],
            limitations=["magnitudes_provienen_de_modelos_existentes", "sin_ecuaciones_fisicas_duplicadas"],
        ),
        _spatial_section(
            "spatial-motion", "Movimiento y sincronización",
            [
                _spatial_metric("motion_series", "Series de movimiento", len(motion_series), quality="valida" if motion_series else "no_calculable"),
                _spatial_metric("relations", "Relaciones cinemáticas", len(relation_rows)),
            ],
            period, scope,
            series=motion_series,
            tables=[
                _spatial_table("relations", "Relaciones explícitas", [
                    ("relation_id", "Relación", "string"), ("kind", "Tipo", "string"),
                    ("from", "Desde", "string"), ("to", "Hasta", "string"),
                    ("ratio", "Relación", "decimal"), ("unit", "Unidad", "string"),
                    ("sign", "Signo", "string"), ("model_ref", "Modelo", "string"),
                ], relation_rows),
            ],
            limitations=[] if motion_series else ["sin_muestras_de_movimiento"],
            status="completo" if motion_series else "parcial",
        ),
        _spatial_section(
            "spatial-states", "Estados, perturbaciones y fallas",
            [
                _spatial_metric("states", "Estados registrados", len(state_rows), quality="valida" if state_rows else "no_calculable"),
                _spatial_metric("events", "Eventos registrados", len(event_rows)),
            ],
            period, scope,
            tables=[
                _spatial_table("states", "Estados visuales reproducibles", [
                    ("asset_id", "Componente", "string"), ("state", "Estado", "string"),
                    ("time", "Instante", "string"), ("quality", "Calidad", "string"),
                ], state_rows),
            ],
            findings=findings,
            limitations=[] if state_rows else ["sin_estados_registrados"],
            status="completo" if state_rows else "parcial",
        ),
        _spatial_section(
            "spatial-traceability", "Trazabilidad",
            [
                _spatial_metric("revision", "Revisión espacial", revision),
                _spatial_metric("models", "Modelos referenciados", len({row["model_ref"] for row in relation_rows if row["model_ref"]})),
            ],
            period, scope,
            tables=[
                _spatial_table("traceability", "Trazabilidad", [
                    ("key", "Campo", "string"), ("value", "Valor", "string"),
                ], trace_rows),
            ],
            limitations=["trazabilidad_declarada_en_el_documento"],
        ),
    ]

    metrics = [metric for section in sections for metric in section["metrics"]]
    if all(metric.get("value") is None for metric in metrics):
        status = "vacio"
    elif any(section["status"] in ("parcial", "vacio", "no_disponible", "invalido") for section in sections):
        status = "parcial"
    else:
        status = "completo"
    coverages = [float(metric["coverage"]) for metric in metrics if metric.get("coverage") is not None]
    coverage = decimal_text(Decimal(str(sum(coverages) / len(coverages)))) if coverages else None
    document_out: dict[str, Any] = {
        "schema_version": "controlcore.report/1",
        "report_id": report_identity(
            families=[family],
            scope=scope,
            period=identity_period,
            options=report_options,
            template_ref=template_ref,
        ),
        "revision": 1,
        "content_hash": "",
        "previous_revision": None,
        "generated_at": now,
        "generator": {"name": "ControlCore", "version": "0.55.0"},
        "template": {
            "template_id": template["template_id"],
            "version": template["version"],
            "locale": template["locale"],
            "branding": template["branding"],
        },
        "families": [family],
        "scope": scope,
        "period": period,
        "options": report_options,
        "summary": {
            "status": status,
            "metrics": [
                {
                    "metric_id": metric["metric_id"], "label": metric["label"], "value": metric["value"],
                    "unit": metric["unit"], "coverage": metric["coverage"], "quality": metric["quality"],
                }
                for metric in metrics[:8]
            ],
            "findings_count": sum(len(section.get("findings", [])) for section in sections),
            "coverage": coverage,
            "data_modes": {"fisico": 0, "simulado": len(metrics), "desconocido": 0},
        },
        "sections": sections,
        "data_quality": {
            "population": len(placements), "included": len(placements), "excluded": 0,
            "coverage": coverage, "gaps": [], "stale": 0, "invalid": len(errors), "absent": len(disconnected),
            "duplicates": 0, "conflicts": 0, "data_modes": {"fisico": 0, "simulado": len(metrics), "desconocido": 0},
        },
        "provenance": {
            "input_revision_set": "sha256:" + sha256_hex(canonical_json({"spatial_id": document.get("spatial_id", ""), "revision": revision, "digest": digest})),
            "sessions": [],
            "configuration_versions": [],
            "scenarios": [str(references.get("scenario_id"))] if references.get("scenario_id") else [],
            "spatial_revisions": [f"{document.get('spatial_id', '')}@{revision}"],
            "validation_level": "virtual",
        },
        "limitations": sorted({
            "representacion_2d_no_es_plano_aprobado",
            "sin_validacion_fisica_ni_industrial",
            "sin_declaraciones_pl_sil",
            *[item for section in sections for item in section.get("limitations", [])],
        }),
        "artifacts": [{"kind": "spatial_evidence", "ref": f"{document.get('spatial_id', '')}@{revision}"}],
    }
    document_out["content_hash"] = content_hash(document_out)
    validate_report(document_out)
    return document_out
