import { useCallback, useEffect, useMemo, useState } from "react";
import { ApiError, api } from "../api";
import { Badge, Banner, Icon } from "../components";
import { SizingPanel } from "./SizingPanel";
import { ApplicationPanel } from "./ApplicationPanel";
import { TuningPanel } from "./TuningPanel";
import { SequencePanel } from "./SequencePanel";
import { CommissioningPanel } from "./CommissioningPanel";
import { ReportsEngineeringPanel } from "./ReportsEngineeringPanel";
import {
  AssetsEditor,
  DocumentIntegrityBanner,
  DocumentsEditor,
  InstallationsEditor,
  PermissionsEditor,
  ProjectMetaEditor,
  ProjectScopeEditor,
  ScenariosEditor,
  TraceabilityEditor,
} from "./ProjectEditors";
import { ActionRow, FieldGrid, TextField } from "./fields";
import "./engineering.css";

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
  installation_id: "inst-01",
  installation_name: "Instalación principal",
  asset_id: "motor-01",
  asset_name: "Motor principal",
  family: "dc",
  variant: "pmdc",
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
    scope: {
      installation_ids: [form.installation_id],
      asset_ids: [form.asset_id],
      axis_ids: [],
    },
    installations: [{
      installation_id: form.installation_id, name: form.installation_name, site: null,
      spatial_id: null, timezone: form.timezone, asset_ids: [form.asset_id], status: "activa",
    }],
    assets: [{
      asset_id: form.asset_id, name: form.asset_name, asset_kind: "motor",
      family: form.family, variant: form.variant,
      catalog_ref: null, configuration_ref: null, axis_ids: [],
      parent_asset_id: null, status: "activo",
    }],
    configurations: [],
    scenarios: [],
    documents: [],
    permissions: [],
    traceability: [],
  };
}

export function EngineeringWorkspace({
  role = "technician",
  onMultiaxisFrame,
  onProjectSelect,
}: {
  role?: string;
  onMultiaxisFrame?: (axes: Array<Record<string, any>>, meta: Record<string, any>) => void;
  onProjectSelect?: (context: { spatialId?: string; assetId?: string; label?: string } | null) => void;
}) {
  const [creating, setCreating] = useState(false);
  const [projects, setProjects] = useState<ProjectView[]>([]);
  const [selected, setSelected] = useState<ProjectView | null>(null);
  const [draft, setDraft] = useState<Record<string, any> | null>(null);
  const [revisions, setRevisions] = useState<Revision[]>([]);
  const [traceability, setTraceability] = useState<Traceability | null>(null);
  const [options, setOptions] = useState<{ capabilities: string[]; catalog: Record<string, any> }>({ capabilities: [], catalog: {} });
  const [form, setForm] = useState(EMPTY_FORM);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);

  const canWrite = role === "technician" || role === "admin";
  const canApprove = role === "admin";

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
    api.engineeringOptions()
      .then((result) => setOptions({
        capabilities: result.capabilities ?? [],
        catalog: result.catalog ?? {},
      }))
      .catch(() => setError("No fue posible cargar el catálogo de ingeniería"));
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  const updateDraft = useCallback((mutator: (next: Record<string, any>) => void) => {
    setDraft((current) => {
      if (!current) return current;
      const next = structuredClone(current);
      mutator(next);
      return next;
    });
  }, []);

  const open = async (projectId: string) => {
    setBusy(true);
    setError("");
    try {
      const project = await api.engineeringProject(projectId) as ProjectView;
      setCreating(false);
      setSelected(project);
      setDraft(structuredClone(project.document ?? {}));
      const installation = Array.isArray(project.document?.installations) ? project.document.installations[0] : null;
      const asset = Array.isArray(project.document?.assets) ? project.document.assets[0] : null;
      onProjectSelect?.({
        spatialId: typeof installation?.spatial_id === "string" && installation.spatial_id ? installation.spatial_id : undefined,
        assetId: typeof asset?.asset_id === "string" && asset.asset_id ? asset.asset_id : undefined,
        label: `${project.code} · ${project.name}`,
      });
      setForm({
        project_id: project.project_id,
        code: project.document?.project?.code ?? project.code,
        name: project.document?.project?.name ?? project.name,
        timezone: project.document?.project?.timezone ?? "America/Bogota",
        installation_id: project.document?.installations?.[0]?.installation_id ?? "inst-01",
        installation_name: project.document?.installations?.[0]?.name ?? "Instalación principal",
        asset_id: project.document?.assets?.[0]?.asset_id ?? "motor-01",
        asset_name: project.document?.assets?.[0]?.name ?? "Motor principal",
        family: project.document?.assets?.[0]?.family ?? "dc",
        variant: project.document?.assets?.[0]?.variant ?? "pmdc",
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
    if (!form.project_id.trim() || !form.installation_id.trim() || !form.asset_id.trim()) {
      setError("Identificador de proyecto, instalación y equipo son obligatorios.");
      return;
    }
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
    if (!selected || !draft) return;
    setBusy(true);
    setError("");
    try {
      const saved = await api.engineeringSave(selected.project_id, draft, selected.revision) as ProjectView;
      setSelected(saved);
      setDraft(structuredClone(saved.document ?? {}));
      setMessage(`Guardado: revisión ${saved.revision}.`);
      const [history, trace] = await Promise.all([
        api.engineeringRevisions(selected.project_id) as Promise<Revision[]>,
        api.engineeringTraceability(selected.project_id) as Promise<Traceability>,
      ]);
      setRevisions(history);
      setTraceability(trace);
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
      setDraft(structuredClone(updated.document ?? {}));
      setMessage(`Estado: ${updated.status}.`);
      await open(selected.project_id);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Transición rechazada");
    } finally {
      setBusy(false);
    }
  };

  const clone = async () => {
    if (!selected) return;
    setBusy(true);
    setError("");
    try {
      const suffix = String(Date.now()).slice(-5);
      const cloned = await api.engineeringClone(selected.project_id, {
        project_id: `${selected.project_id}-copy-${suffix}`,
        code: `${selected.code}-COPY-${suffix}`,
        name: `${selected.name} (copia)`,
      }) as ProjectView;
      setMessage(`Proyecto duplicado como ${cloned.project_id}.`);
      await refresh();
      await open(cloned.project_id);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Duplicación rechazada");
    } finally {
      setBusy(false);
    }
  };

  const exportBundle = async () => {
    if (!selected) return;
    setBusy(true);
    try {
      const bundle = await api.engineeringExport(selected.project_id);
      const blob = new Blob([JSON.stringify(bundle, null, 2)], { type: "application/json" });
      const url = URL.createObjectURL(blob);
      const anchor = document.createElement("a");
      anchor.href = url;
      anchor.download = `${selected.project_id}.bundle.json`;
      anchor.click();
      URL.revokeObjectURL(url);
      setMessage(`Bundle ${bundle.sha256.slice(0, 16)}… · ${bundle.bytes} bytes.`);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Exportación rechazada");
    } finally {
      setBusy(false);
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

  const editorProps = {
    projectId: selected?.project_id ?? "",
    document: draft ?? {},
    update: updateDraft,
    catalog: options.catalog,
    capabilities: options.capabilities,
    role,
    onSaved: (value: string) => { setMessage(value); void open(selected?.project_id ?? ""); },
    onError: setError,
  };

  return (
    <section className="engineering-workspace" aria-label="Ingeniería de proyectos">
      <header className="panel-header">
        <div>
          <h2>Ingeniería de proyectos</h2>
          <p className="muted">Formularios estructurados, revisiones, permisos, trazabilidad y bundles.</p>
        </div>
        <Badge tone={selected?.status === "aprobado" ? "good" : "neutral"}>
          {selected?.status ?? "sin selección"}
        </Badge>
      </header>
      {error ? <Banner tone="critical" title="Operación rechazada" detail={error} /> : null}
      {message ? <Banner tone="good" title="Ingeniería" detail={message} /> : null}
      <div className="engineering-project-bar" role="group" aria-label="Selección de proyectos">
        <div className="engineering-project-scroll">
          {projects.length === 0 ? <span className="muted engineering-project-empty">Sin proyectos.</span> : null}
          <ul className="engineering-project-list">
            {projects.map((project) => (
              <li key={project.project_id}>
                <button
                  type="button"
                  className={`engineering-project-item${selected?.project_id === project.project_id ? " active" : ""}`}
                  aria-current={selected?.project_id === project.project_id ? "true" : undefined}
                  title={`${project.code} · ${project.name} · r${project.revision} · ${project.status}`}
                  onClick={() => void open(project.project_id)}
                >
                  <strong>{project.code}</strong>
                  <span className="engineering-project-name">{project.name}</span>
                  <span className="engineering-project-meta">r{project.revision} · {project.status}</span>
                </button>
              </li>
            ))}
          </ul>
        </div>
        <button
          type="button"
          className={`engineering-new-button${creating ? " is-open" : ""}`}
          aria-expanded={creating}
          aria-controls="engineering-create-panel"
          onClick={() => setCreating((current) => !current)}
        >
          <Icon name="plus" size={15} />
          <span>Nuevo proyecto</span>
        </button>
      </div>

      {creating ? (
        <section id="engineering-create-panel" className="panel engineering-create-panel" aria-label="Nuevo proyecto">
          <header className="engineering-panel-head">
            <div>
              <h3>Nuevo proyecto</h3>
              <p className="muted">Defina la identidad y la instalación/equipo inicial del proyecto.</p>
            </div>
            <button
              type="button"
              className="panel-control-button"
              onClick={() => setCreating(false)}
              aria-label="Cerrar formulario"
              title="Cerrar formulario"
            >
              <Icon name="x" size={14} />
            </button>
          </header>
          <p className="engineering-form-label">Identidad del proyecto</p>
          <FieldGrid columns={4}>
            <TextField label="Identificador" value={form.project_id} onChange={(value) => setForm({ ...form, project_id: value })} />
            <TextField label="Código" value={form.code} onChange={(value) => setForm({ ...form, code: value })} />
            <TextField label="Nombre" value={form.name} onChange={(value) => setForm({ ...form, name: value })} />
            <TextField label="Zona IANA" value={form.timezone} onChange={(value) => setForm({ ...form, timezone: value })} />
          </FieldGrid>
          <p className="engineering-form-label">Instalación y equipo inicial</p>
          <FieldGrid columns={4}>
            <TextField label="Instalación (ID)" value={form.installation_id} onChange={(value) => setForm({ ...form, installation_id: value })} />
            <TextField label="Instalación (nombre)" value={form.installation_name} onChange={(value) => setForm({ ...form, installation_name: value })} />
            <TextField label="Equipo (ID)" value={form.asset_id} onChange={(value) => setForm({ ...form, asset_id: value })} />
            <TextField label="Equipo (nombre)" value={form.asset_name} onChange={(value) => setForm({ ...form, asset_name: value })} />
            <TextField label="Familia" value={form.family} onChange={(value) => setForm({ ...form, family: value })} />
            <TextField label="Variante" value={form.variant} onChange={(value) => setForm({ ...form, variant: value })} />
          </FieldGrid>
          <div className="action-row engineering-create-actions">
            <button type="button" disabled={busy || !canWrite} onClick={() => void create()}>Crear proyecto</button>
            <label className="engineering-import">
              Importar bundle
              <input type="file" accept="application/json,.json" onChange={(event) => {
                const file = event.target.files?.[0];
                if (file) void importBundle(file);
              }} />
            </label>
          </div>
        </section>
      ) : null}

        <article className="panel engineering-editor-panel">
          {!selected || !draft ? (
            <div className="empty-state">Seleccione un proyecto para abrir su revisión vigente.</div>
          ) : (
            <>
              <h3>{draft.project?.name ?? selected.name}</h3>
              <p className="muted">
                {selected.project_id} · revisión {selected.revision} · {selected.digest?.slice(0, 16)}…
              </p>
              {selected.warnings?.length ? (
                <Banner tone="warning" title="Referencias no verificadas" detail={selected.warnings.join(" · ")} />
              ) : null}
              <DocumentIntegrityBanner document={draft} />
              <ProjectMetaEditor {...editorProps} />
              <ProjectScopeEditor {...editorProps} />
              <InstallationsEditor {...editorProps} />
              <AssetsEditor {...editorProps} />
              <ScenariosEditor {...editorProps} />
              <DocumentsEditor {...editorProps} />
              <PermissionsEditor {...editorProps} />
              <TraceabilityEditor {...editorProps} />
              <ActionRow>
                <button type="button" disabled={busy || !canWrite || ["aprobado", "archivado", "en_revision"].includes(selected.status)} onClick={() => void save()}>Guardar revisión</button>
                <button type="button" disabled={busy || !canWrite || selected.status !== "borrador"} onClick={() => void transition("en_revision")}>Enviar a revisión</button>
                <button type="button" disabled={busy || !canApprove || selected.status !== "en_revision"} onClick={() => void transition("aprobado")}>Aprobar</button>
                <button type="button" disabled={busy || !canWrite || !["aprobado", "obsoleto"].includes(selected.status)} onClick={() => void api.engineeringBranch(selected.project_id).then(() => open(selected.project_id))}>Rama de trabajo</button>
                <button type="button" className="ghost" disabled={busy || !canWrite} onClick={() => void clone()}>Duplicar proyecto</button>
                <button type="button" className="ghost" onClick={() => void exportBundle()}>Exportar bundle</button>
                <button type="button" className="ghost" disabled={busy || !canWrite || selected.status === "archivado"} onClick={() => void api.engineeringArchive(selected.project_id).then(() => open(selected.project_id))}>Archivar</button>
              </ActionRow>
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
      {selected ? <SizingPanel project={selected} role={role} /> : null}
      {selected ? <ApplicationPanel project={selected} role={role} onMultiaxisFrame={onMultiaxisFrame} /> : null}
      {selected ? <TuningPanel project={selected} role={role} /> : null}
      {selected ? <SequencePanel project={selected} role={role} /> : null}
      {selected ? <CommissioningPanel project={selected} role={role} /> : null}
      {selected ? <ReportsEngineeringPanel project={selected} /> : null}
    </section>
  );
}
