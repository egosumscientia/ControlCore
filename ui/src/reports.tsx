import { useCallback, useEffect, useMemo, useState } from "react";
import { ApiError, api } from "./api";
import { Badge, Banner } from "./components";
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
}: {
  role: string;
  context: ReportContext | null;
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
          <h2>Reportes e históricos</h2>
          <p className="muted">
            Consulte qué ocurrió en un turno, equipo o instalación. Los valores sin datos se muestran como «Sin dato»; no se estiman.
          </p>
        </div>
        {context?.spatialId ? (
          <Badge tone="info">Contexto: {context.label || "equipo de la estación"}</Badge>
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
            <input value={scenario} onChange={(event) => setScenario(event.target.value)} placeholder="Identificador declarado" />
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
        <div className="empty-state">
          Seleccione un informe y pulse «Generar informe». Si no hay datos en el período, se mostrará «Sin datos» sin inventar valores.
        </div>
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
          <div className="muted">ControlCore · makeAutomatic</div>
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
  const points = series.points
    .map((point) => ({
      ...point,
      numeric: point.value === null ? null : Number(point.value),
    }))
    .filter((point): point is typeof point & { numeric: number } => point.numeric !== null && Number.isFinite(point.numeric));
  if (!points.length) {
    return <p className="muted report-note">Sin datos para graficar {series.metric_id}.</p>;
  }
  const width = 680;
  const height = 190;
  const pad = 30;
  const minimum = Math.min(...points.map((point) => point.numeric));
  const maximum = Math.max(...points.map((point) => point.numeric));
  const range = maximum - minimum || 1;
  const x = (index: number) => pad + (points.length <= 1 ? 0 : (index / (points.length - 1)) * (width - pad * 2));
  const y = (value: number) => height - pad - ((value - minimum) / range) * (height - pad * 2);
  const path = points.map((point, index) => `${index === 0 ? "M" : "L"}${x(index).toFixed(1)},${y(point.numeric).toFixed(1)}`).join(" ");
  return (
    <figure className="report-chart">
      <figcaption>
        {series.metric_id} ({series.unit}) · {series.method}
      </figcaption>
      <svg
        viewBox={`0 0 ${width} ${height}`}
        role="img"
        aria-label={`Serie de ${series.metric_id} en ${series.unit}, ${points.length} puntos, mínimo ${minimum}, máximo ${maximum}`}
      >
        <line x1={pad} y1={height - pad} x2={width - pad} y2={height - pad} className="report-chart-axis" />
        <line x1={pad} y1={pad} x2={pad} y2={height - pad} className="report-chart-axis" />
        <text x={pad} y={pad - 8} className="report-chart-label">{maximum.toLocaleString("es-CO", { maximumFractionDigits: 2 })}</text>
        <text x={pad} y={height - pad + 16} className="report-chart-label">{minimum.toLocaleString("es-CO", { maximumFractionDigits: 2 })}</text>
        <path d={path} className="report-chart-line" fill="none" />
      </svg>
    </figure>
  );
}
