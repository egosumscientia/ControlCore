import { useCallback, useEffect, useMemo, useState, type ReactNode } from "react";
import { ApiError, api } from "./api";
import { Badge, Banner, EmptyState, Icon } from "./components";
import { domainFraction, formatTick, niceDomain } from "./format";
import type {
  ReportCatalogEntry,
  ReportDocument,
  ReportMetric,
  ReportRequest,
  ReportSection,
  ReportSeries,
  ReportTable,
  ReportTemplate,
} from "./types";
import "./reports.css";

export type ReportContext = {
  spatialId?: string;
  assetId?: string;
  label?: string;
};

type PeriodPreset = "turno" | "24h" | "7d" | "30d" | "custom";

const PRESETS: Array<{ id: PeriodPreset; label: string }> = [
  { id: "turno", label: "Turno actual" },
  { id: "24h", label: "Últimas 24 horas" },
  { id: "7d", label: "Últimos 7 días" },
  { id: "30d", label: "Últimos 30 días" },
  { id: "custom", label: "Período personalizado" },
];

const STATUS_LABELS: Record<string, string> = {
  completo: "Completo",
  parcial: "Parcial",
  vacio: "Sin datos",
  no_disponible: "No disponible",
  invalido: "Inválido",
};

const QUALITY_LABELS: Record<string, string> = {
  valida: "Válida",
  parcial: "Parcial",
  no_valida: "No válida",
  no_calculable: "No calculable",
};

function statusTone(status: string): "good" | "warning" | "critical" | "neutral" | "info" {
  if (status === "completo") return "good";
  if (status === "parcial") return "warning";
  if (status === "no_disponible" || status === "invalido") return "critical";
  return "neutral";
}

function formatNumber(value: string | null, unit: string): string {
  if (value === null || value === "") return "Sin dato";
  const numeric = Number(value);
  if (Number.isFinite(numeric)) {
    const suffix = unit && unit !== "count" ? ` ${unit}` : "";
    return `${numeric.toLocaleString("es-CO", { maximumFractionDigits: 2 })}${suffix}`;
  }
  return unit ? `${value} ${unit}` : value;
}

function formatCoverage(value: string | null): string {
  if (value === null) return "Sin cobertura";
  const numeric = Number(value);
  if (!Number.isFinite(numeric)) return "Sin cobertura";
  return `${(numeric * 100).toLocaleString("es-CO", { maximumFractionDigits: 1 })} %`;
}

function friendlyAsset(value: string | number | null): string {
  const text = value === null ? "" : String(value);
  if (text === "core-01") return "Accionamiento principal";
  if (text === "axis-1") return "Eje 1";
  if (text === "lab") return "Instalación local";
  return text || "Sin dato";
}

function localZone(): string {
  return Intl.DateTimeFormat().resolvedOptions().timeZone || "UTC";
}

function periodFor(preset: PeriodPreset, customStart: string, customEnd: string) {
  const now = new Date();
  const end = now;
  let start = new Date(now);
  if (preset === "turno") start = new Date(now.getTime() - 8 * 3600_000);
  if (preset === "24h") start = new Date(now.getTime() - 24 * 3600_000);
  if (preset === "7d") start = new Date(now.getTime() - 7 * 24 * 3600_000);
  if (preset === "30d") start = new Date(now.getTime() - 30 * 24 * 3600_000);
  if (preset === "custom") {
    return {
      start: new Date(customStart).toISOString(),
      end: new Date(customEnd).toISOString(),
      timezone: localZone(),
      granularity: "hour",
      dst_fold: null,
    };
  }
  const days = (end.getTime() - start.getTime()) / 86_400_000;
  return {
    start: start.toISOString(),
    end: end.toISOString(),
    timezone: localZone(),
    granularity: days > 10 ? "day" : "hour",
    dst_fold: null,
  };
}

export function ReportsPanel({
  role,
  context,
  onClearContext,
  headerActions,
  onDocumentStateChange,
}: {
  role: string;
  context: ReportContext | null;
  onClearContext?: () => void;
  headerActions?: ReactNode;
  onDocumentStateChange?: (hasDocument: boolean) => void;
}) {
  const [catalog, setCatalog] = useState<ReportCatalogEntry[]>([]);
  const [templates, setTemplates] = useState<ReportTemplate[]>([]);
  const [family, setFamily] = useState("R-OPE-01");
  const [template, setTemplate] = useState("operativo-turno");
  const [preset, setPreset] = useState<PeriodPreset>("turno");
  const [customStart, setCustomStart] = useState(() => new Date(Date.now() - 24 * 3600_000).toISOString().slice(0, 16));
  const [customEnd, setCustomEnd] = useState(() => new Date().toISOString().slice(0, 16));
  const [installationId, setInstallationId] = useState("lab");
  const [scenario, setScenario] = useState("");
  const [referenceScenario, setReferenceScenario] = useState("");
  const [evaluationScenario, setEvaluationScenario] = useState("");
  const [includeSimulated, setIncludeSimulated] = useState(true);
  const [document, setDocument] = useState<ReportDocument | null>(null);
  const [lastRequest, setLastRequest] = useState<ReportRequest | null>(null);
  const [loading, setLoading] = useState(false);
  const [exporting, setExporting] = useState("");
  const [exportMessage, setExportMessage] = useState("");
  const [archiveMessage, setArchiveMessage] = useState("");
  const [error, setError] = useState("");
  const [loadError, setLoadError] = useState("");

  useEffect(() => {
    let active = true;
    Promise.all([api.reportCatalog(), api.reportTemplates()])
      .then(([nextCatalog, nextTemplates]) => {
        if (!active) return;
        setCatalog(nextCatalog);
        setTemplates(nextTemplates);
        if (nextCatalog.length && !nextCatalog.some((entry) => entry.family === family)) {
          setFamily(nextCatalog[0].family);
        }
      })
      .catch((failure) => {
        if (!active) return;
        setLoadError(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo cargar el catálogo de informes.");
      });
    return () => {
      active = false;
    };
  }, [family]);

  useEffect(() => {
    if (context?.spatialId) {
      setDocument(null);
      setError("");
    }
  }, [context?.spatialId]);

  useEffect(() => {
    onDocumentStateChange?.(Boolean(document));
  }, [document, onDocumentStateChange]);

  const selected = useMemo(
    () => catalog.find((entry) => entry.family === family),
    [catalog, family],
  );

  const makeRequest = useCallback((): ReportRequest => {
    const period = periodFor(preset, customStart, customEnd);
    return {
      families: [family],
      scope: {
        installation_id: installationId || "lab",
        spatial_id: context?.spatialId,
        asset_ids: context?.assetId ? [context.assetId] : undefined,
        scenario_ref: family === "R-SIM-02" ? undefined : scenario || undefined,
      },
      period,
      options: {
        include_simulated: includeSimulated,
        detail: true,
        reference_scenario_ref: family === "R-SIM-02" ? referenceScenario || undefined : undefined,
        evaluation_scenario_ref: family === "R-SIM-02" ? evaluationScenario || undefined : undefined,
      },
      template,
    };
  }, [context?.assetId, context?.spatialId, customEnd, customStart, evaluationScenario, family, includeSimulated, installationId, preset, referenceScenario, scenario, template]);

  const generate = useCallback(async () => {
    setLoading(true);
    setError("");
    setExportMessage("");
    try {
      const request = makeRequest();
      const result = await api.reportPreview(request);
      setDocument(result);
      setLastRequest(request);
    } catch (failure) {
      setError(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo generar el informe.");
      setDocument(null);
    } finally {
      setLoading(false);
    }
  }, [makeRequest]);

  const download = useCallback(async (format: "report-csv" | "report-pdf" | "samples") => {
    if (!lastRequest) return;
    setExporting(format);
    setError("");
    setExportMessage("");
    try {
      const result =
        format === "samples"
          ? await api.historyExportCsv({
              installation_id: String(lastRequest.scope.installation_id ?? "lab"),
              asset_id: lastRequest.scope.asset_ids,
              start: lastRequest.period.start,
              end: lastRequest.period.end,
              timezone: lastRequest.period.timezone,
            })
          : await api.reportExport(lastRequest, format === "report-pdf" ? "pdf" : "csv");
      const url = URL.createObjectURL(result.blob);
      const link = window.document.createElement("a");
      link.href = url;
      link.download = result.filename;
      link.click();
      URL.revokeObjectURL(url);
      setExportMessage("Exportación descargada.");
    } catch (failure) {
      setError(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo exportar el informe.");
    } finally {
      setExporting("");
    }
  }, [lastRequest]);

  if (role !== "operator" && role !== "technician" && role !== "admin") {
    return <div className="empty-state">No tiene permiso para consultar informes.</div>;
  }

  return (
    <section className="reports-panel" aria-label="Reportes e históricos">
      <header className="reports-heading">
        <div>
          <h2><Icon name="report" /> Reportes e históricos</h2>
          <p className="muted">
            Consulte qué ocurrió en un turno, equipo o instalación. Los valores sin datos se muestran como «Sin dato»; no se estiman.
          </p>
        </div>
        {context && (context.spatialId || context.assetId) || headerActions ? (
          <div className="reports-heading-actions">
            {context && (context.spatialId || context.assetId) ? (
              <div className="report-context">
                <Badge tone="info">Contexto: {context.label || "equipo de la estación"}</Badge>
                {onClearContext ? (
                  <button type="button" className="ghost" onClick={onClearContext}>
                    Quitar contexto
                  </button>
                ) : null}
              </div>
            ) : null}
            {headerActions ? <div className="reports-heading-controls">{headerActions}</div> : null}
          </div>
        ) : null}
      </header>

      {loadError ? <Banner tone="critical" title="Catálogo no disponible" detail={loadError} /> : null}

      <div className="report-filters" role="group" aria-label="Filtros del informe">
        <label>
          Informe
          <select value={family} onChange={(event) => setFamily(event.target.value)}>
            {catalog.map((entry) => (
              <option key={entry.family} value={entry.family}>
                {entry.title}
              </option>
            ))}
          </select>
        </label>
        <label>
          Plantilla
          <select value={template} onChange={(event) => setTemplate(event.target.value)}>
            {templates.map((entry) => (
              <option key={entry.template_id} value={entry.template_id}>
                {entry.title}
              </option>
            ))}
          </select>
        </label>
        <label>
          Instalación
          <select value={installationId} onChange={(event) => setInstallationId(event.target.value)}>
            <option value="lab">Instalación local</option>
          </select>
        </label>
        <label>
          Período
          <select value={preset} onChange={(event) => setPreset(event.target.value as PeriodPreset)}>
            {PRESETS.map((entry) => (
              <option key={entry.id} value={entry.id}>
                {entry.label}
              </option>
            ))}
          </select>
        </label>
        {preset === "custom" ? (
          <>
            <label>
              Desde
              <input type="datetime-local" value={customStart} onChange={(event) => setCustomStart(event.target.value)} />
            </label>
            <label>
              Hasta
              <input type="datetime-local" value={customEnd} onChange={(event) => setCustomEnd(event.target.value)} />
            </label>
          </>
        ) : null}
        {family === "R-SIM-02" ? (
          <>
            <label>
              Escenario de referencia
              <input value={referenceScenario} onChange={(event) => setReferenceScenario(event.target.value)} placeholder="Escenario declarado" />
            </label>
            <label>
              Escenario de evaluación
              <input value={evaluationScenario} onChange={(event) => setEvaluationScenario(event.target.value)} placeholder="Escenario declarado" />
            </label>
          </>
        ) : (
          <label>
            Escenario (opcional)
            <input value={scenario} onChange={(event) => setScenario(event.target.value)} placeholder="Escenario declarado" />
          </label>
        )}
        <label className="report-check">
          <input type="checkbox" checked={includeSimulated} onChange={(event) => setIncludeSimulated(event.target.checked)} />
          Incluir datos de simulación
        </label>
        <button type="button" onClick={() => void generate()} disabled={loading || !family}>
          {loading ? "Generando…" : "Generar informe"}
        </button>
      </div>

      {selected?.limitations.length ? (
        <p className="muted report-note">Nota del catálogo: {selected.limitations.join(" · ")}</p>
      ) : null}

      <div className="report-actions" role="group" aria-label="Exportaciones">
        <button type="button" disabled={!lastRequest || Boolean(exporting)} onClick={() => void download("report-csv")}>
          {exporting === "report-csv" ? "Exportando…" : "Exportar CSV"}
        </button>
        <button type="button" disabled={!lastRequest || Boolean(exporting)} onClick={() => void download("report-pdf")}>
          {exporting === "report-pdf" ? "Exportando…" : "Exportar PDF"}
        </button>
        <button type="button" disabled={!lastRequest || Boolean(exporting)} onClick={() => void download("samples")}>
          {exporting === "samples" ? "Exportando…" : "Exportar muestras CSV"}
        </button>
        {role === "admin" ? (
          <button type="button" disabled={!document} onClick={async () => {
            if (!document) return;
            try {
              const result = await api.reportArchive(document, "Informe desde la interfaz");
              setArchiveMessage(`Almacenado: ${result.report_id ?? result.record_id ?? "ok"} · revisión ${result.revision ?? 1}`);
            } catch (failure) {
              setArchiveMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo almacenar.");
            }
          }}>Almacenar informe</button>
        ) : null}
        <button type="button" onClick={async () => {
          try {
            const list = await api.reportArchivedList(installationId, 1);
            if (!list.length) { setArchiveMessage("No hay informes almacenados."); return; }
            const record = await api.reportArchivedGet(String(list[0].report_id ?? list[0].record_id), Number(list[0].revision ?? 1));
            setDocument(record.document);
            setArchiveMessage(`Recuperado: ${list[0].report_id ?? list[0].record_id}`);
          } catch (failure) {
            setArchiveMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo recuperar.");
          }
        }}>Recuperar almacenado</button>
        {exportMessage ? <span className="muted" role="status">{exportMessage}</span> : null}
        {archiveMessage ? <span className="muted" role="status">{archiveMessage}</span> : null}
      </div>

      {error ? <Banner tone="critical" title="No se pudo generar el informe" detail={error} /> : null}

      {!document && !loading && !error ? (
        <EmptyState
          message="Sin informe generado"
          detail="Seleccione un informe y pulse «Generar informe». Si no hay datos en el período, se mostrará «Sin datos» sin inventar valores."
          icon="report"
        />
      ) : null}

      {document ? <ReportView document={document} /> : null}
    </section>
  );
}

export function ReportView({ document }: { document: ReportDocument }) {
  const simulated = Number(document.summary.data_modes?.simulado || 0) > 0;
  return (
    <article className="report-document" aria-label="Informe generado">
      <div className="report-document-head">
        <div>
          <div className="muted report-signature">ControlCore by makeAutomatic</div>
          <h3>{document.sections[0]?.title || "Informe"}</h3>
          <p className="muted">
            {new Date(document.period.start).toLocaleString("es-CO")} — {new Date(document.period.end).toLocaleString("es-CO")} · {document.period.timezone}
          </p>
        </div>
        <Badge tone={statusTone(document.summary.status)}>{STATUS_LABELS[document.summary.status] || document.summary.status}</Badge>
      </div>

      {simulated ? (
        <Banner
          tone="info"
          title="Datos de simulación"
          detail="Este informe contiene datos simulados. No corresponde a una medición física ni a una validación industrial."
        />
      ) : null}

      {document.limitations.length ? (
        <div className="report-limitations" role="note">
          <strong>Limitaciones</strong>
          <ul>
            {document.limitations.map((item) => (
              <li key={item}>{humanize(item)}</li>
            ))}
          </ul>
        </div>
      ) : null}

      <div className="report-kpis">
        {document.summary.metrics.map((metric) => (
          <div className="report-kpi" key={metric.metric_id}>
            <span className="muted">{metric.label}</span>
            <strong>{formatNumber(metric.value, metric.unit)}</strong>
            <span className={`report-kpi-quality quality-${metric.quality}`}>
              {QUALITY_LABELS[metric.quality] || metric.quality} · {formatCoverage(metric.coverage)}
            </span>
          </div>
        ))}
      </div>

      {document.sections.map((section) => (
        <ReportSectionView section={section} key={section.section_id} />
      ))}
    </article>
  );
}

function ReportSectionView({ section }: { section: ReportSection }) {
  return (
    <section className="report-section" aria-label={section.title}>
      <header className="report-section-head">
        <h4>{section.title}</h4>
        <Badge tone={statusTone(section.status)}>{STATUS_LABELS[section.status] || section.status}</Badge>
      </header>

      <ReportMetricTable metrics={section.metrics} />
      {section.series.map((series) => (
        <ReportChart series={series} key={series.series_id} />
      ))}
      {section.tables.map((table) => (
        <ReportTableView table={table} key={table.table_id} />
      ))}
      {section.findings.length ? (
        <div className="report-findings">
          <h5>Hallazgos</h5>
          <ul>
            {section.findings.map((finding) => (
              <li key={finding.finding_id}>
                <strong>{finding.title}</strong>
                {finding.description ? <span> · {finding.description}</span> : null}
                <span className="muted"> · {finding.state}</span>
              </li>
            ))}
          </ul>
        </div>
      ) : null}
      {section.limitations.length ? (
        <p className="muted report-note">Limitaciones: {section.limitations.map(humanize).join(" · ")}</p>
      ) : null}
    </section>
  );
}

function ReportMetricTable({ metrics }: { metrics: ReportMetric[] }) {
  if (!metrics.length) return null;
  return (
    <div className="report-table-wrap">
      <table className="report-table">
        <caption>Indicadores</caption>
        <thead>
          <tr>
            <th scope="col">Indicador</th>
            <th scope="col">Valor</th>
            <th scope="col">Cobertura</th>
            <th scope="col">Calidad</th>
          </tr>
        </thead>
        <tbody>
          {metrics.map((metric) => (
            <tr key={metric.metric_id}>
              <th scope="row">{metric.label}</th>
              <td>{formatNumber(metric.value, metric.unit)}</td>
              <td>{formatCoverage(metric.coverage)}</td>
              <td>{QUALITY_LABELS[metric.quality] || metric.quality}</td>
            </tr>
          ))}
        </tbody>
      </table>
    </div>
  );
}

function ReportTableView({ table }: { table: ReportTable }) {
  return (
    <div className="report-table-wrap">
      <table className="report-table">
        <caption>{table.title}</caption>
        <thead>
          <tr>
            {table.columns.map((column) => (
              <th key={column.key} scope="col">
                {column.label}
                {column.unit ? ` (${column.unit})` : ""}
              </th>
            ))}
          </tr>
        </thead>
        <tbody>
          {table.rows.slice(0, 50).map((row, index) => (
            <tr key={`${table.table_id}-${index}`}>
              {table.columns.map((column) => (
                <td key={column.key}>
                  {column.key === "asset_id" || column.key === "axis_id"
                    ? friendlyAsset(row[column.key] ?? null)
                    : renderCell(row[column.key] ?? null, column.type)}
                </td>
              ))}
            </tr>
          ))}
        </tbody>
      </table>
      {table.rows.length > 50 ? (
        <p className="muted report-note">Se muestran 50 de {table.rows.length} filas. La exportación contendrá el conjunto completo.</p>
      ) : null}
    </div>
  );
}

function renderCell(value: string | number | null, type: string): string {
  if (value === null || value === "") return "Sin dato";
  if (type === "timestamp") {
    const parsed = new Date(String(value));
    if (!Number.isNaN(parsed.getTime())) return parsed.toLocaleString("es-CO");
  }
  if (type === "decimal" || type === "integer") {
    const numeric = Number(value);
    if (Number.isFinite(numeric)) return numeric.toLocaleString("es-CO", { maximumFractionDigits: 2 });
  }
  return String(value);
}

function humanize(value: string): string {
  return value.replaceAll("_", " ");
}

export function ReportChart({ series }: { series: ReportSeries }) {
  const points = series.points.map((point) => {
    const timestamp = Date.parse(point.end || point.start);
    const numeric = point.value === null ? null : Number(point.value);
    return {
      ...point,
      timestamp: Number.isFinite(timestamp) ? timestamp : null,
      numeric: numeric !== null && Number.isFinite(numeric) ? numeric : null,
    };
  });
  const values = points
    .map((point) => point.numeric)
    .filter((value): value is number => value !== null);
  if (!values.length) {
    return <EmptyState message={`Sin datos para graficar ${series.metric_id}`} detail="El período no contiene valores numéricos para esta serie." icon="trend" />;
  }
  const width = 680;
  const height = 210;
  const padLeft = 56;
  const padRight = 18;
  const padTop = 22;
  const padBottom = 30;
  const plotWidth = width - padLeft - padRight;
  const plotHeight = height - padTop - padBottom;
  const timestamps = points
    .map((point) => point.timestamp)
    .filter((value): value is number => value !== null);
  const tMin = timestamps.length ? Math.min(...timestamps) : 0;
  const tMax = timestamps.length ? Math.max(...timestamps) : 1;
  const tRange = tMax - tMin;
  const domain = niceDomain(values, 4);
  const x = (timestamp: number) =>
    padLeft + (tRange > 0 ? ((timestamp - tMin) / tRange) * plotWidth : plotWidth / 2);
  const y = (value: number) =>
    padTop + plotHeight - domainFraction(value, domain.min, domain.max) * plotHeight;
  const segments: string[] = [];
  let current = "";
  points.forEach((point) => {
    if (point.numeric === null || point.timestamp === null) {
      if (current) {
        segments.push(current);
        current = "";
      }
      return;
    }
    current += `${current ? " " : ""}${current ? "L" : "M"}${x(point.timestamp).toFixed(1)},${y(point.numeric).toFixed(1)}`;
  });
  if (current) segments.push(current);
  const labelTime = (timestamp: number) =>
    series.granularity === "day"
      ? new Date(timestamp).toLocaleDateString("es-CO", { day: "2-digit", month: "2-digit" })
      : new Date(timestamp).toLocaleTimeString("es-ES", { hour12: false, hour: "2-digit", minute: "2-digit" });
  const xTicks = tRange > 0 ? Array.from(new Set([tMin, tMin + tRange / 2, tMax])) : [tMin];
  const minimum = Math.min(...values);
  const maximum = Math.max(...values);
  const latest = [...points].reverse().find((point) => point.numeric !== null && point.timestamp !== null);
  return (
    <figure className="report-chart">
      <figcaption>
        <span className="chart-series-swatch" aria-hidden="true" />
        <span>{series.metric_id} <span className="muted">({series.unit}) · {series.method}</span></span>
        <span className="report-chart-range">
          {minimum.toLocaleString("es-CO", { maximumFractionDigits: 3 })} … {maximum.toLocaleString("es-CO", { maximumFractionDigits: 3 })} {series.unit}
        </span>
      </figcaption>
      <svg
        viewBox={`0 0 ${width} ${height}`}
        role="img"
        aria-label={`Serie de ${series.metric_id} en ${series.unit}, ${values.length} puntos, mínimo ${minimum}, máximo ${maximum}`}
      >
        <text x={padLeft} y={12} className="chart-unit">{series.unit}</text>
        {domain.ticks.map((tick) => (
          <g key={tick}>
            <line
              x1={padLeft}
              x2={width - padRight}
              y1={y(tick)}
              y2={y(tick)}
              className="chart-grid-line"
            />
            <text x={padLeft - 8} y={y(tick) + 3.5} textAnchor="end" className="chart-tick">
              {formatTick(tick, domain.step)}
            </text>
          </g>
        ))}
        {xTicks.map((timestamp, index) => {
          const anchor = xTicks.length === 1 ? "middle" : index === 0 ? "start" : index === xTicks.length - 1 ? "end" : "middle";
          return (
            <g key={timestamp}>
              <line
                x1={x(timestamp)}
                x2={x(timestamp)}
                y1={padTop}
                y2={padTop + plotHeight}
                className="chart-grid-line chart-grid-vertical"
              />
              <text x={x(timestamp)} y={height - 10} textAnchor={anchor} className="chart-tick">
                {labelTime(timestamp)}
              </text>
            </g>
          );
        })}
        <line x1={padLeft} y1={padTop + plotHeight} x2={width - padRight} y2={padTop + plotHeight} className="chart-axis" />
        <line x1={padLeft} y1={padTop} x2={padLeft} y2={padTop + plotHeight} className="chart-axis" />
        {segments.map((segment, index) => (
          <path
            key={index}
            d={segment}
            className="report-chart-line"
            fill="none"
            strokeLinejoin="round"
            strokeLinecap="round"
          />
        ))}
        {latest && latest.numeric !== null && latest.timestamp !== null ? (
          <circle
            cx={x(latest.timestamp)}
            cy={y(latest.numeric)}
            r="3.5"
            className="report-chart-point"
          />
        ) : null}
      </svg>
    </figure>
  );
}
