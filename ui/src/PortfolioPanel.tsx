import { useCallback, useEffect, useState } from "react";
import { ApiError, api } from "./api";
import { Badge, Banner } from "./components";
import { INDUSTRIAL_CATALOG } from "./spatial/catalog";
import { INDUSTRIAL_PROJECTS } from "./spatial/demo/industrial-projects";
import type { SpatialDocument } from "./spatial/types";
import "./portfolio.css";

export type PortfolioEntry = {
  code: string;
  name: string;
  kind: string;
  project_id: string;
  installed: boolean;
  revision?: number;
  status?: string;
  spatial_id?: string;
  spatial_revision?: number;
  application_id?: string;
  sequence_id?: string;
  commissioning_ids?: string[];
  simulation_run_id?: string;
  reference_revision?: number;
};

export function PortfolioPanel({
  role,
  onOpen,
  onSimulate,
  onStop,
  onFault,
  onOpenReports,
}: {
  role: string;
  onOpen: (entry: PortfolioEntry, document: SpatialDocument) => void;
  onSimulate: (entry: PortfolioEntry, run: Record<string, any>, document: SpatialDocument) => void;
  onStop: () => void;
  onFault: (entry: PortfolioEntry, run: Record<string, any>) => void;
  onOpenReports: (entry: PortfolioEntry) => void;
}) {
  const [entries, setEntries] = useState<PortfolioEntry[]>([]);
  const [message, setMessage] = useState("");
  const [busy, setBusy] = useState("");
  const canWrite = role === "technician" || role === "admin";

  const refresh = useCallback(async () => {
    try {
      setEntries(await api.portfolioList() as PortfolioEntry[]);
    } catch (failure) {
      setMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo consultar la biblioteca.");
    }
  }, []);

  useEffect(() => { void refresh(); }, [refresh]);

  const installLibrary = async () => {
    if (!canWrite) { setMessage("Se requiere rol técnico o administrador."); return; }
    setBusy("install");
    try {
      const projects = INDUSTRIAL_PROJECTS.map((project, index) => ({
        code: `CC-P0${index + 1}`,
        document: project.create(),
        catalog: INDUSTRIAL_CATALOG,
      }));
      const result = await api.portfolioInstall(projects);
      const installed = (result.installed as unknown[] | undefined)?.length ?? 0;
      setMessage(`Biblioteca instalada: ${installed} nuevos, ${projects.length - installed} existentes conservados.`);
      await refresh();
    } catch (failure) {
      setMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo instalar la biblioteca.");
    } finally {
      setBusy("");
    }
  };

  const loadDocument = async (entry: PortfolioEntry): Promise<SpatialDocument | null> => {
    if (!entry.spatial_id) return null;
    const record = await api.spatialGet(entry.spatial_id);
    return record.document;
  };

  const open = async (entry: PortfolioEntry) => {
    setBusy(`open:${entry.code}`);
    try {
      const document = await loadDocument(entry);
      if (!document) { setMessage("El proyecto no tiene plano espacial."); return; }
      onOpen(entry, document);
    } catch (failure) {
      setMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo abrir el proyecto.");
    } finally {
      setBusy("");
    }
  };

  const simulate = async (entry: PortfolioEntry) => {
    setBusy(`simulate:${entry.code}`);
    try {
      const document = await loadDocument(entry);
      if (!document) { setMessage("El proyecto no tiene plano espacial."); return; }
      const run = await api.portfolioSimulate(entry.code);
      onSimulate(entry, run, document);
      setMessage(`${entry.code}: simulación ${run.run_id} · ${String(run.trace_sha256).slice(0, 12)}…`);
    } catch (failure) {
      setMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo simular el proyecto.");
    } finally {
      setBusy("");
    }
  };

  const runProtocol = async (entry: PortfolioEntry, suffix: "acceptance" | "fault") => {
    const protocol = (entry.commissioning_ids || []).find((id) => id.endsWith(`-${suffix}`));
    const label = suffix === "fault" ? "falla" : "puesta en marcha";
    if (!protocol) { setMessage(`El proyecto no tiene protocolo de ${label}.`); return; }
    setBusy(`${suffix}:${entry.code}`);
    try {
      const run = await api.engineeringCommissioningRun(protocol, 7);
      const verdict = run.verdict?.status ?? "sin_veredicto";
      if (suffix === "fault") onFault(entry, run);
      setMessage(`${entry.code}: ${label} ${verdict} · protocolo ${protocol}`);
    } catch (failure) {
      setMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : `No se pudo ejecutar ${label}.`);
    } finally {
      setBusy("");
    }
  };

  const restore = async (entry: PortfolioEntry) => {
    if (!canWrite) { setMessage("Se requiere rol técnico o administrador."); return; }
    if (!window.confirm(`¿Restaurar ${entry.code} a su revisión de referencia?`)) return;
    setBusy(`restore:${entry.code}`);
    try {
      const result = await api.portfolioRestore(entry.code);
      setMessage(`${entry.code}: restaurado a revisión ${result.project_revision}.`);
      await refresh();
    } catch (failure) {
      setMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo restaurar.");
    } finally {
      setBusy("");
    }
  };

  const clone = async (entry: PortfolioEntry) => {
    if (!canWrite) { setMessage("Se requiere rol técnico o administrador."); return; }
    const code = window.prompt("Código del proyecto clonado:", `${entry.code}-COPIA`);
    if (!code) return;
    const name = window.prompt("Nombre del proyecto clonado:", `${entry.name} (copia)`) || `${entry.name} (copia)`;
    setBusy(`clone:${entry.code}`);
    try {
      const result = await api.portfolioClone(entry.code, code, name);
      setMessage(`${entry.code}: clonado como ${result.project_id}.`);
      await refresh();
    } catch (failure) {
      setMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo clonar.");
    } finally {
      setBusy("");
    }
  };

  return (
    <section className="panel portfolio-panel" aria-label="Portafolio industrial">
      <div className="portfolio-head">
        <div>
          <h2>Portafolio industrial permanente</h2>
          <p className="muted">CC-P01–CC-P08 · proyectos virtuales con dimensionamiento, aplicación, secuencia, puesta en marcha y plano 2D reales.</p>
        </div>
        <div className="portfolio-actions">
          <button type="button" onClick={() => void installLibrary()} disabled={!canWrite || busy === "install"}>
            {busy === "install" ? "Instalando…" : "Instalar / reparar biblioteca"}
          </button>
          <button type="button" onClick={() => void refresh()}>Actualizar</button>
          <button type="button" onClick={onStop}>Detener simulación</button>
        </div>
      </div>
      {message ? <Banner tone="info" title="Portafolio" detail={message} /> : null}
      <div className="portfolio-grid">
        {entries.map((entry) => (
          <article className={`portfolio-card ${entry.installed ? "" : "is-missing"}`} key={entry.code}>
            <header>
              <div>
                <strong>{entry.code}</strong>
                <h3>{entry.name}</h3>
              </div>
              <Badge tone={entry.installed ? "good" : "warning"}>{entry.installed ? "instalado" : "no instalado"}</Badge>
            </header>
            {entry.installed ? (
              <>
                <dl>
                  <div><dt>Proyecto</dt><dd>{entry.project_id} · r{entry.revision}</dd></div>
                  <div><dt>Plano</dt><dd>{entry.spatial_id} · r{entry.spatial_revision}</dd></div>
                  <div><dt>Aplicación</dt><dd>{entry.application_id}</dd></div>
                  <div><dt>Secuencia</dt><dd>{entry.sequence_id}</dd></div>
                  <div><dt>Simulación</dt><dd>{entry.simulation_run_id || "—"}</dd></div>
                  <div><dt>Referencia</dt><dd>revisión {entry.reference_revision}</dd></div>
                </dl>
                <div className="portfolio-card-actions">
                  <button type="button" onClick={() => void open(entry)} disabled={busy === `open:${entry.code}`}>Abrir y editar</button>
                  <button type="button" onClick={() => void simulate(entry)} disabled={busy === `simulate:${entry.code}`}>Ejecutar simulación</button>
                  <button type="button" className="ghost" onClick={() => void runProtocol(entry, "acceptance")} disabled={busy === `acceptance:${entry.code}`}>Puesta en marcha</button>
                  <button type="button" className="ghost" onClick={() => void runProtocol(entry, "fault")} disabled={busy === `fault:${entry.code}`}>Perturbación / falla</button>
                  <button type="button" className="ghost" onClick={() => onOpenReports(entry)}>Informes</button>
                  <button type="button" className="ghost" onClick={() => void restore(entry)} disabled={!canWrite}>Restaurar</button>
                  <button type="button" className="ghost" onClick={() => void clone(entry)} disabled={!canWrite}>Clonar</button>
                </div>
              </>
            ) : (
              <p className="muted">Pulse «Instalar / reparar biblioteca» para crear el proyecto con los motores reales de ControlCore.</p>
            )}
          </article>
        ))}
      </div>
    </section>
  );
}
