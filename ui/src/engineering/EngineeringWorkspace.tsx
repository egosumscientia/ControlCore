import { useCallback, useEffect, useMemo, useState } from "react";
import { ApiError, api } from "../api";
import { Badge, Banner } from "../components";
import { SizingPanel } from "./SizingPanel";
import { ApplicationPanel } from "./ApplicationPanel";
import { TuningPanel } from "./TuningPanel";
import { SequencePanel } from "./SequencePanel";
import { CommissioningPanel } from "./CommissioningPanel";

type ProjectView = {
  project_id: string;
  revision: number;
  status: string;
  code: string;
  name: string;
  digest?: string;
  document?: Record<string, any>;
  warnings?: string[];
};

type Revision = {
  revision: number;
  digest: string;
  status: string;
  actor: string;
  operation: string;
  created_at: string;
};

type Traceability = {
  coverage: { requirements: number; covered: number; ratio: number | null };
  gaps: Array<{ artifact_ref: { kind: string; id: string }; status: string }>;
  complete: boolean;
};

const EMPTY_FORM = {
  project_id: "prj-001",
  code: "LINEA-01",
  name: "Nueva línea",
  timezone: "America/Bogota",
};

function newProject(form: typeof EMPTY_FORM) {
  return {
    project: {
      project_id: form.project_id,
      code: form.code,
      name: form.name,
      customer_ref: null,
      timezone: form.timezone,
      description: "",
    },
    scope: { installation_ids: ["inst-01"], asset_ids: ["motor-01"], axis_ids: ["axis-01"] },
    installations: [{
      installation_id: "inst-01", name: "Instalación principal", site: null, spatial_id: null,
      timezone: form.timezone, asset_ids: ["motor-01"], status: "activa",
    }],
    assets: [{
      asset_id: "motor-01", name: "Motor principal", asset_kind: "motor",
      family: "dc", variant: "pm",
      catalog_ref: { kind: "catalog_component", id: "b22-motor-dc-gr63x55", revision: "3" },
      configuration_ref: null, axis_ids: ["axis-01"], parent_asset_id: null, status: "activo",
    }],
    configurations: [],
    scenarios: [],
    documents: [],
    permissions: [],
    traceability: [],
  };
}

function downloadJson(value: unknown, filename: string) {
  const blob = new Blob([JSON.stringify(value, null, 2)], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  const anchor = document.createElement("a");
  anchor.href = url;
  anchor.download = filename;
  anchor.click();
  URL.revokeObjectURL(url);
}

export function EngineeringWorkspace() {
  const [projects, setProjects] = useState<ProjectView[]>([]);
  const [selected, setSelected] = useState<ProjectView | null>(null);
  const [revisions, setRevisions] = useState<Revision[]>([]);
  const [traceability, setTraceability] = useState<Traceability | null>(null);
  const [form, setForm] = useState(EMPTY_FORM);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);

  const refresh = useCallback(async () => {
    try {
      const list = await api.engineeringProjects() as ProjectView[];
      setProjects(list);
      if (selected) {
        const current = await api.engineeringProject(selected.project_id) as ProjectView;
        setSelected(current);
      }
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "No fue posible cargar proyectos");
    }
  }, [selected]);

  useEffect(() => {
    void refresh();
    // Load once; subsequent refreshes are explicit after mutations.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const open = async (projectId: string) => {
    setBusy(true);
    setError("");
    try {
      const project = await api.engineeringProject(projectId) as ProjectView;
      setSelected(project);
      setForm({
        project_id: project.project_id,
        code: project.document?.project?.code ?? project.code,
        name: project.document?.project?.name ?? project.name,
        timezone: project.document?.project?.timezone ?? "America/Bogota",
      });
      const [history, trace] = await Promise.all([
        api.engineeringRevisions(projectId) as Promise<Revision[]>,
        api.engineeringTraceability(projectId) as Promise<Traceability>,
      ]);
      setRevisions(history);
      setTraceability(trace);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Proyecto no disponible");
    } finally {
      setBusy(false);
    }
  };

  const create = async () => {
    setBusy(true);
    setError("");
    try {
      const project = await api.engineeringCreate(newProject(form), {}) as ProjectView;
      setMessage(`Proyecto ${project.project_id} creado en revisión ${project.revision}.`);
      await refresh();
      await open(project.project_id);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "No fue posible crear el proyecto");
    } finally {
      setBusy(false);
    }
  };

  const save = async () => {
    if (!selected?.document) return;
    setBusy(true);
    setError("");
    try {
      const document = JSON.parse(JSON.stringify(selected.document));
      document.project.code = form.code;
      document.project.name = form.name;
      document.project.timezone = form.timezone;
      const saved = await api.engineeringSave(selected.project_id, document, selected.revision) as ProjectView;
      setSelected(saved);
      setMessage(`Guardado: revisión ${saved.revision}.`);
      await open(selected.project_id);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "No fue posible guardar");
    } finally {
      setBusy(false);
    }
  };

  const transition = async (status: string) => {
    if (!selected) return;
    setBusy(true);
    setError("");
    try {
      const updated = await api.engineeringStatus(selected.project_id, status) as ProjectView;
      setSelected(updated);
      setMessage(`Estado: ${updated.status}.`);
      await open(selected.project_id);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Transición rechazada");
    } finally {
      setBusy(false);
    }
  };

  const engineeringReport = async () => {
    if (!selected) return;
    setBusy(true); setError("");
    try {
      const result = await api.engineeringReport(selected.project_id) as Record<string, any>;
      downloadJson(result, `${selected.project_id}-engineering-report.json`);
      setMessage(`Informe B40 ${result.report.report_id.slice(0, 20)}… generado.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Informe rechazado"); }
    finally { setBusy(false); }
  };

  const exportEngineeringReport = async (format: "csv" | "pdf") => {
    if (!selected) return;
    setBusy(true); setError("");
    try {
      const result = await api.engineeringReportExport(selected.project_id, format);
      const url = URL.createObjectURL(result.blob);
      const anchor = document.createElement("a");
      anchor.href = url; anchor.download = result.filename; anchor.click();
      URL.revokeObjectURL(url);
      setMessage(`Informe ${format.toUpperCase()} descargado.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Exportación rechazada"); }
    finally { setBusy(false); }
  };

  const exportBundle = async () => {
    if (!selected) return;
    try {
      const bundle = await api.engineeringExport(selected.project_id);
      downloadJson(bundle, `${selected.project_id}.bundle.json`);
      setMessage(`Bundle ${bundle.sha256.slice(0, 16)}… · ${bundle.bytes} bytes.`);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Exportación rechazada");
    }
  };

  const importBundle = async (file: File) => {
    setBusy(true);
    setError("");
    try {
      const bytes = new Uint8Array(await file.arrayBuffer());
      let binary = "";
      for (const byte of bytes) binary += String.fromCharCode(byte);
      const result = await api.engineeringImport(btoa(binary)) as ProjectView;
      setMessage(`Importado ${result.project_id}.`);
      await refresh();
      await open(result.project_id);
    } catch (failure) {
      setError(
        failure instanceof ApiError
          ? `${failure.code}: ${failure.message}`
          : "Bundle rechazado",
      );
    } finally {
      setBusy(false);
    }
  };

  const capabilities = useMemo(
    () => new Set(selected?.document?.permissions?.find((item: any) => item.subject)?.capabilities ?? []),
    [selected],
  );

  return (
    <section className="engineering-workspace" aria-label="Ingeniería de proyectos">
      <header className="panel-header">
        <div>
          <h2>Ingeniería de proyectos</h2>
          <p className="muted">B41 · identidad, revisiones, permisos, trazabilidad y bundles</p>
        </div>
        <Badge tone={selected?.status === "aprobado" ? "good" : "neutral"}>
          {selected?.status ?? "sin selección"}
        </Badge>
      </header>
      {error ? <Banner tone="critical" title="Operación rechazada" detail={error} /> : null}
      {message ? <Banner tone="good" title="Ingeniería" detail={message} /> : null}
      <div style={{ display: "grid", gridTemplateColumns: "minmax(220px, 1fr) minmax(320px, 2fr)", gap: 16 }}>
        <aside className="panel">
          <h3>Proyectos</h3>
          <div className="empty-state" hidden={projects.length > 0}>Sin proyectos.</div>
          <ul style={{ listStyle: "none", padding: 0, margin: 0 }}>
            {projects.map((project) => (
              <li key={project.project_id}>
                <button
                  type="button"
                  className={selected?.project_id === project.project_id ? "tab active" : "tab"}
                  onClick={() => void open(project.project_id)}
                  style={{ width: "100%", textAlign: "left" }}
                >
                  <strong>{project.code}</strong> · {project.name}
                  <span className="muted"> r{project.revision} · {project.status}</span>
                </button>
              </li>
            ))}
          </ul>
          <hr />
          <h3>Nuevo proyecto</h3>
          <label>Identificador<input value={form.project_id} onChange={(event) => setForm({ ...form, project_id: event.target.value })} /></label>
          <label>Código<input value={form.code} onChange={(event) => setForm({ ...form, code: event.target.value })} /></label>
          <label>Nombre<input value={form.name} onChange={(event) => setForm({ ...form, name: event.target.value })} /></label>
          <label>Zona IANA<input value={form.timezone} onChange={(event) => setForm({ ...form, timezone: event.target.value })} /></label>
          <button type="button" disabled={busy} onClick={() => void create()}>Crear</button>
          <label style={{ marginTop: 12 }}>
            Importar bundle
            <input type="file" accept="application/json,.json" onChange={(event) => {
              const file = event.target.files?.[0];
              if (file) void importBundle(file);
            }} />
          </label>
        </aside>

        <article className="panel">
          {!selected ? (
            <div className="empty-state">Seleccione un proyecto para abrir su revisión vigente.</div>
          ) : (
            <>
              <h3>{selected.document?.project?.name ?? selected.name}</h3>
              <p className="muted">
                {selected.project_id} · revisión {selected.revision} · {selected.digest?.slice(0, 16)}…
              </p>
              {selected.warnings?.length ? (
                <Banner tone="warning" title="Referencias no verificadas" detail={selected.warnings.join(" · ")} />
              ) : null}
              <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 8 }}>
                <label>Código<input value={form.code} onChange={(event) => setForm({ ...form, code: event.target.value })} /></label>
                <label>Nombre<input value={form.name} onChange={(event) => setForm({ ...form, name: event.target.value })} /></label>
                <label>Zona IANA<input value={form.timezone} onChange={(event) => setForm({ ...form, timezone: event.target.value })} /></label>
              </div>
              <div style={{ display: "flex", flexWrap: "wrap", gap: 8, marginTop: 12 }}>
                <button type="button" disabled={busy || ["aprobado", "archivado", "en_revision"].includes(selected.status)} onClick={() => void save()}>Guardar revisión</button>
                <button type="button" disabled={busy || selected.status !== "borrador"} onClick={() => void transition("en_revision")}>Enviar a revisión</button>
                <button type="button" disabled={busy || selected.status !== "en_revision"} onClick={() => void transition("aprobado")}>Aprobar</button>
                <button type="button" disabled={busy || !["aprobado", "obsoleto"].includes(selected.status)} onClick={() => void api.engineeringBranch(selected.project_id).then(() => open(selected.project_id))}>Rama de trabajo</button>
                <button type="button" className="ghost" onClick={() => void exportBundle()}>Exportar bundle</button>
                <button type="button" className="ghost" disabled={busy} onClick={() => void engineeringReport()}>Informe de ingeniería</button>
                <button type="button" className="ghost" disabled={busy} onClick={() => void exportEngineeringReport("csv")}>Informe CSV</button>
                <button type="button" className="ghost" disabled={busy} onClick={() => void exportEngineeringReport("pdf")}>Informe PDF</button>
                <button type="button" className="ghost" disabled={busy || selected.status === "archivado"} onClick={() => void api.engineeringArchive(selected.project_id).then(() => open(selected.project_id))}>Archivar</button>
              </div>
              <h4>Revisiones</h4>
              <table>
                <thead><tr><th>Rev.</th><th>Estado</th><th>Actor</th><th>Operación</th><th>SHA-256</th></tr></thead>
                <tbody>
                  {revisions.map((revision) => (
                    <tr key={revision.revision}>
                      <td>{revision.revision}</td>
                      <td>{revision.status}</td>
                      <td>{revision.actor}</td>
                      <td>{revision.operation}</td>
                      <td className="mono">{revision.digest.slice(0, 12)}…</td>
                    </tr>
                  ))}
                </tbody>
              </table>
              <h4>Trazabilidad</h4>
              {traceability ? (
                <p>
                  Requisitos: {traceability.coverage.covered}/{traceability.coverage.requirements} ·{" "}
                  Brechas: {traceability.gaps.length} · {traceability.complete ? "completa" : "incompleta"}
                </p>
              ) : <p className="muted">Sin datos.</p>}
              {capabilities.size ? <p className="muted">Capacidades delegadas: {[...capabilities].join(", ")}</p> : null}
            </>
          )}
        </article>
      </div>
      {selected ? <SizingPanel project={selected} /> : null}
      {selected ? <ApplicationPanel project={selected} /> : null}
      {selected ? <TuningPanel project={selected} /> : null}
      {selected ? <SequencePanel project={selected} /> : null}
      {selected ? <CommissioningPanel project={selected} /> : null}
    </section>
  );
}
