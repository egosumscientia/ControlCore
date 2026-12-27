import { useEffect, useMemo, useState } from "react";
import { api } from "../api";
import { Badge, Banner } from "../components";
import { ReportView } from "../reports";
import type { ReportDocument } from "../types";
import "./engineering.css";

type Project = { project_id: string; revision: number; document?: Record<string, any> };

export function ReportsEngineeringPanel({ project }: { project: Project }) {
  const [types, setTypes] = useState<Array<Record<string, any>>>([]);
  const [reportType, setReportType] = useState("consolidated");
  const [assetId, setAssetId] = useState("");
  const [document, setDocument] = useState<ReportDocument | null>(null);
  const [saved, setSaved] = useState<Array<Record<string, any>>>([]);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);

  const assets = useMemo(() => project.document?.assets ?? [], [project.document]);
  const selectedType = types.find((entry) => entry.report_type === reportType);
  // The equipment filter belongs to the active project: a stale selection from
  // another project must not be sent nor shown as "Proyecto completo".
  const effectiveAssetId = assets.some((asset: any) => asset.asset_id === assetId) ? assetId : "";

  const loadSaved = async () => {
    try {
      setSaved(await api.engineeringReports(project.project_id) as Array<Record<string, any>>);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "No fue posible listar informes guardados");
    }
  };

  useEffect(() => {
    setAssetId("");
    setDocument(null);
  }, [project.project_id]);

  useEffect(() => {
    let active = true;
    Promise.all([api.engineeringReportTypes(), api.engineeringReports(project.project_id)])
      .then(([catalog, records]) => {
        if (!active) return;
        setTypes(catalog);
        setSaved(records as Array<Record<string, any>>);
        if (catalog.length && !catalog.some((entry) => entry.report_type === reportType)) {
          setReportType(String(catalog[0].report_type));
        }
      })
      .catch((failure) => {
        if (active) setError(failure instanceof Error ? failure.message : "No fue posible cargar tipos de informe");
      });
    return () => { active = false; };
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [project.project_id]);

  const preview = async () => {
    setBusy(true); setError(""); setMessage("");
    try {
      const result = await api.engineeringReportPreview(project.project_id, reportType, effectiveAssetId || undefined);
      setDocument(result.report as ReportDocument);
      setMessage("Vista previa generada; no almacenada.");
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Vista previa rechazada");
    } finally { setBusy(false); }
  };

  const generate = async () => {
    setBusy(true); setError(""); setMessage("");
    try {
      const result = await api.engineeringReportGenerate(project.project_id, reportType, effectiveAssetId || undefined);
      setDocument(result.report as ReportDocument);
      setMessage(`Informe ${selectedType?.title ?? reportType} generado y almacenado.`);
      await loadSaved();
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Generación rechazada");
    } finally { setBusy(false); }
  };

  const exportDocument = async (format: "csv" | "pdf") => {
    if (!document) { setError("Genere o cargue un informe primero."); return; }
    setBusy(true); setError("");
    try {
      const reportId = document.report_id;
      const revision = Number(document.revision || 1);
      const result = await api.engineeringReportExportStored(project.project_id, reportId, format, revision);
      const url = URL.createObjectURL(result.blob);
      const anchor = window.document.createElement("a");
      anchor.href = url; anchor.download = result.filename; anchor.click();
      URL.revokeObjectURL(url);
      setMessage(`Exportación ${format.toUpperCase()} descargada.`);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Exportación rechazada");
    } finally { setBusy(false); }
  };

  const openSaved = async (record: Record<string, any>) => {
    setBusy(true); setError(""); setMessage("");
    try {
      const stored = await api.engineeringReportGet(project.project_id, String(record.report_id), Number(record.revision || 1));
      setDocument(stored.document as ReportDocument);
      setReportType(String(record.report_type || "consolidated"));
      setMessage(`Informe ${record.report_id} recuperado.`);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Recuperación rechazada");
    } finally { setBusy(false); }
  };

  return (
    <section className="panel" aria-label="Informes de ingeniería" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div>
          <h3>Informes de ingeniería</h3>
          <p className="muted">Nueve informes individuales · vista previa · almacenamiento · CSV/PDF</p>
        </div>
        <Badge tone="info">{types.length} tipos</Badge>
      </header>
      {error ? <Banner tone="critical" title="Informes" detail={error} /> : null}
      {message ? <Banner tone="good" title="Informes" detail={message} /> : null}
      <div className="field-grid" style={{ gridTemplateColumns: "minmax(260px, 2fr) minmax(180px, 1fr)" }}>
        <label className="field">
          <span>Tipo de informe</span>
          <select value={reportType} onChange={(event) => setReportType(event.target.value)}>
            {types.map((entry) => <option key={entry.report_type} value={entry.report_type}>{entry.title}</option>)}
          </select>
        </label>
        <label className="field">
          <span>Equipo (opcional)</span>
          <select value={effectiveAssetId} onChange={(event) => setAssetId(event.target.value)}>
            <option value="">Proyecto completo</option>
            {assets.map((asset: any) => <option key={asset.asset_id} value={asset.asset_id}>{asset.name} ({asset.asset_id})</option>)}
          </select>
        </label>
      </div>
      <p className="inline-hint">
        Revisión del proyecto: {project.revision} · alcance por proyecto y equipo · JSON no requerido.
      </p>
      <div className="action-row">
        <button type="button" disabled={busy || !reportType} onClick={() => void preview()}>Vista previa</button>
        <button type="button" disabled={busy || !reportType} onClick={() => void generate()}>Generar y almacenar</button>
        <button type="button" className="ghost" disabled={busy || !document} onClick={() => void exportDocument("csv")}>Exportar CSV</button>
        <button type="button" className="ghost" disabled={busy || !document} onClick={() => void exportDocument("pdf")}>Exportar PDF</button>
      </div>
      <h4>Informes almacenados</h4>
      <div className="empty-state" hidden={saved.length > 0}>Sin informes almacenados para este proyecto.</div>
      <table className="entity-table">
        <thead><tr><th>Tipo</th><th>Informe</th><th>Revisión</th><th>Generado</th><th /></tr></thead>
        <tbody>
          {saved.map((record) => (
            <tr key={`${record.report_id}-${record.revision}`}>
              <td>{record.report_type ?? "consolidated"}</td>
              <td className="mono">{String(record.report_id).slice(0, 22)}…</td>
              <td>{record.revision}</td>
              <td>{record.generated_at ? new Date(record.generated_at).toLocaleString("es-CO") : "—"}</td>
              <td><button type="button" className="ghost" onClick={() => void openSaved(record)}>Abrir</button></td>
            </tr>
          ))}
        </tbody>
      </table>
      {document ? <ReportView document={document} /> : <p className="muted">Genere una vista previa para consultar el informe.</p>}
    </section>
  );
}
