import { useCallback, useEffect, useState, type CSSProperties } from "react";
import { ApiError, api } from "./api";
import { Badge, Banner, Icon } from "./components";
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

type SchematicKind = "pump" | "conveyor" | "ventilation" | "lifting" | "air" | "winder" | "positioning" | "multiaxis";

type ProjectProfile = {
  domain: string;
  summary: string;
  chain: string[];
  accent: string;
  schematic: SchematicKind;
};

const PROJECT_PROFILES: Record<string, ProjectProfile> = {
  "CC-P01": {
    domain: "Hidráulica · acoplamiento directo",
    summary: "Motor sincrónico de imanes permanentes acoplado a bomba centrífuga con descarga al depósito.",
    chain: ["Motor PMSM SPM", "Bomba centrífuga", "Depósito de fluido"],
    accent: "#4fc9dc",
    schematic: "pump",
  },
  "CC-P02": {
    domain: "Transporte · banda motriz",
    summary: "Motorreductor que arrastra la banda; el producto avanza sobre el rodillo de descarga.",
    chain: ["Motorreductor", "Banda transportadora", "Rodillo", "Producto transportado"],
    accent: "#7bd69b",
    schematic: "conveyor",
  },
  "CC-P03": {
    domain: "Ventilación · flujo de aire",
    summary: "Rotor centrífugo impulsando aire por conducto con compuerta de regulación.",
    chain: ["Ventilador centrífugo", "Conducto de aire", "Compuerta de aire"],
    accent: "#84c8ee",
    schematic: "ventilation",
  },
  "CC-P04": {
    domain: "Elevación · tambor y cable",
    summary: "Tambor de polipasto que enrolla cable y desplaza verticalmente la carga suspendida.",
    chain: ["Polipasto", "Cable de elevación", "Carga suspendida"],
    accent: "#e8c15c",
    schematic: "lifting",
  },
  "CC-P05": {
    domain: "Neumática · aire comprimido",
    summary: "Compresor cargando el depósito de aire y suministro regulado por válvula neumática.",
    chain: ["Compresor", "Depósito de aire", "Válvula neumática"],
    accent: "#a6c4dd",
    schematic: "air",
  },
  "CC-P06": {
    domain: "Enrollado · material continuo",
    summary: "Bobinado y desbobinado sincronizados de banda continua entre ambos tambores.",
    chain: ["Bobinadora", "Material continuo", "Desbobinadora"],
    accent: "#e39ac9",
    schematic: "winder",
  },
  "CC-P07": {
    domain: "Posicionamiento lineal · husillo",
    summary: "Motor de paso a paso híbrido que acciona el husillo de bolas y el carro lineal.",
    chain: ["Motor paso a paso híbrido", "Husillo de bolas", "Mesa de posicionamiento"],
    accent: "#9cc0e0",
    schematic: "positioning",
  },
  "CC-P08": {
    domain: "Coordinación multieje · X/Y",
    summary: "Dos motores coordinados mueven los ejes X e Y del mecanismo multieje.",
    chain: ["Motor PMSM X", "Motor PMSM Y", "Mecanismo multieje"],
    accent: "#b3a6ee",
    schematic: "multiaxis",
  },
};

const FALLBACK_PROFILE: ProjectProfile = {
  domain: "Proyecto industrial",
  summary: "Plano espacial, aplicación y secuencia asociados al proyecto.",
  chain: ["Proyecto", "Plano 2D", "Simulación"],
  accent: "#7cc3ec",
  schematic: "pump",
};

function ProjectSchematic({ variant, label }: { variant: SchematicKind; label: string }) {
  return (
    <svg className="portfolio-schematic" viewBox="0 0 360 150" role="img" aria-label={`Esquema de ${label}`}>
      {variant === "pump" ? (
        <>
          <rect x="26" y="56" width="58" height="46" rx="8" className="sch-line" />
          <path d="M40 66v26M52 64v30M64 64v30" className="sch-thin" />
          <line x1="84" y1="79" x2="112" y2="79" className="sch-line" />
          <circle cx="142" cy="79" r="38" className="sch-line" />
          <circle cx="142" cy="79" r="18" className="sch-thin" />
          <path d="M142 79c16-18 36-15 43 2-12 16-30 19-43-2Z" className="sch-detail" />
          <path d="M176 54h22v-20h116v104h-66" className="sch-line" />
          <rect x="264" y="34" width="70" height="96" rx="8" className="sch-line" />
          <path d="M270 88q16-10 32 0t30 0" className="sch-detail" />
          <path d="M198 60h26m-7-4 7 4-7 4" className="sch-flow" />
        </>
      ) : null}
      {variant === "conveyor" ? (
        <>
          <path d="M92 54h196a24 24 0 0 1 0 48H92a24 24 0 0 1 0-48Z" className="sch-line" />
          <circle cx="92" cy="78" r="14" className="sch-detail" />
          <circle cx="288" cy="78" r="14" className="sch-detail" />
          <rect x="26" y="56" width="46" height="42" rx="6" className="sch-line" />
          <line x1="72" y1="78" x2="90" y2="78" className="sch-line" />
          <rect x="139" y="43" width="30" height="22" rx="2" className="sch-detail" />
          <rect x="185" y="43" width="30" height="22" rx="2" className="sch-detail" />
          <path d="M230 80h38m-8-5 8 5-8 5" className="sch-flow" />
          <path d="M88 112v18M286 112v18M64 132h74M246 132h70" className="sch-thin" />
        </>
      ) : null}
      {variant === "ventilation" ? (
        <>
          <circle cx="104" cy="78" r="40" className="sch-line" />
          <circle cx="104" cy="78" r="13" className="sch-detail" />
          <path d="M104 78q26-22 38-2-4 24-34 18Z" className="sch-detail" />
          <path d="M136 42h26v20h160M136 112h26V96h160" className="sch-line" />
          <line x1="262" y1="62" x2="284" y2="94" className="sch-detail" />
          <circle cx="273" cy="78" r="4" className="sch-detail" />
          <path d="M184 78q14-8 28 0t28 0t28 0" className="sch-flow" />
        </>
      ) : null}
      {variant === "lifting" ? (
        <>
          <line x1="30" y1="24" x2="330" y2="24" className="sch-line" />
          <line x1="56" y1="24" x2="56" y2="134" className="sch-thin" />
          <rect x="94" y="30" width="54" height="30" rx="4" className="sch-line" />
          <circle cx="121" cy="45" r="10" className="sch-detail" />
          <line x1="121" y1="55" x2="121" y2="114" className="sch-line" />
          <line x1="121" y1="78" x2="250" y2="28" className="sch-dash" />
          <circle cx="250" cy="42" r="16" className="sch-line" />
          <line x1="250" y1="26" x2="250" y2="58" className="sch-detail" />
          <rect x="93" y="114" width="56" height="26" rx="3" className="sch-line" />
          <path d="M184 68v48m-5-8 5 8 5-8" className="sch-flow" />
        </>
      ) : null}
      {variant === "air" ? (
        <>
          <circle cx="84" cy="88" r="30" className="sch-line" />
          <path d="M84 58v60M66 88h36" className="sch-detail" />
          <line x1="114" y1="88" x2="196" y2="88" className="sch-line" />
          <rect x="196" y="34" width="66" height="98" rx="20" className="sch-line" />
          <circle cx="229" cy="62" r="17" className="sch-thin" />
          <line x1="229" y1="62" x2="241" y2="52" className="sch-detail" />
          <line x1="262" y1="88" x2="292" y2="88" className="sch-line" />
          <path d="M292 68l30 40M322 68l-30 40" className="sch-line" />
          <path d="M140 88q16-8 30 0" className="sch-flow" />
        </>
      ) : null}
      {variant === "winder" ? (
        <>
          <circle cx="70" cy="78" r="38" className="sch-line" />
          <circle cx="70" cy="78" r="12" className="sch-detail" />
          <circle cx="290" cy="78" r="42" className="sch-line" />
          <circle cx="290" cy="78" r="12" className="sch-detail" />
          <circle cx="176" cy="40" r="11" className="sch-line" />
          <circle cx="212" cy="116" r="11" className="sch-line" />
          <path d="M70 40 H165 L188 32 L290 36" className="sch-line" />
          <path d="M70 116 H200 L224 126 L290 120" className="sch-line" />
          <path d="M112 40h34m-7-4 7 4-7 4" className="sch-flow" />
        </>
      ) : null}
      {variant === "positioning" ? (
        <>
          <rect x="26" y="58" width="48" height="40" rx="5" className="sch-line" />
          <circle cx="50" cy="78" r="9" className="sch-detail" />
          <line x1="74" y1="78" x2="296" y2="78" className="sch-line" />
          <path d="M102 68l10 20M130 68l10 20M158 68l10 20M186 68l10 20M214 68l10 20M242 68l10 20M270 68l10 20" className="sch-thin" />
          <line x1="82" y1="42" x2="306" y2="42" className="sch-thin" />
          <line x1="82" y1="114" x2="306" y2="114" className="sch-thin" />
          <rect x="184" y="52" width="78" height="52" rx="4" className="sch-line" />
          <circle cx="223" cy="78" r="8" className="sch-detail" />
          <path d="M110 28h46m-8-5 8 5-8 5" className="sch-flow" />
        </>
      ) : null}
      {variant === "multiaxis" ? (
        <>
          <line x1="74" y1="28" x2="74" y2="128" className="sch-line" />
          <line x1="286" y1="28" x2="286" y2="128" className="sch-line" />
          <line x1="74" y1="46" x2="286" y2="46" className="sch-line" />
          <line x1="74" y1="116" x2="286" y2="116" className="sch-thin" />
          <rect x="176" y="40" width="14" height="84" rx="3" className="sch-detail" />
          <rect x="158" y="66" width="54" height="40" rx="5" className="sch-line" />
          <circle cx="185" cy="86" r="8" className="sch-detail" />
          <line x1="44" y1="46" x2="74" y2="46" className="sch-line" />
          <circle cx="38" cy="46" r="8" className="sch-thin" />
          <circle cx="38" cy="116" r="8" className="sch-thin" />
          <path d="M104 138h42m-8-5 8 5-8 5" className="sch-flow" />
          <path d="M224 22v30m-5-8 5 8 5-8" className="sch-flow" />
        </>
      ) : null}
    </svg>
  );
}

export function PortfolioPanel({
  role,
  onOpen,
  onSimulate,
  onPresent,
  onStop,
  onFault,
  onOpenReports,
}: {
  role: string;
  onOpen: (entry: PortfolioEntry, document: SpatialDocument) => void;
  onSimulate: (entry: PortfolioEntry, run: Record<string, any>, document: SpatialDocument) => void;
  onPresent: (entry: PortfolioEntry, run: Record<string, any>, document: SpatialDocument) => void;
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

  const present = async (entry: PortfolioEntry) => {
    setBusy(`present:${entry.code}`);
    try {
      const document = await loadDocument(entry);
      if (!document) { setMessage("El proyecto no tiene plano espacial."); return; }
      const run = await api.portfolioSimulate(entry.code);
      onPresent(entry, run, document);
      setMessage(`${entry.code}: presentación ${run.run_id} · ${String(run.trace_sha256).slice(0, 12)}…`);
    } catch (failure) {
      setMessage(failure instanceof ApiError ? `${failure.code}: ${failure.message}` : "No se pudo preparar la presentación.");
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
      <header className="portfolio-head">
        <div>
          <h2><Icon name="grid" /> Portafolio industrial permanente</h2>
          <p className="muted">
            Ocho demostraciones de ingeniería con plano 2D, aplicación, secuencia, puesta en marcha y simulación trazables.
          </p>
        </div>
        <div className="portfolio-actions">
          <button type="button" onClick={() => void installLibrary()} disabled={!canWrite || busy === "install"}>
            {busy === "install" ? "Instalando…" : "Instalar / reparar biblioteca"}
          </button>
          <button type="button" onClick={() => void refresh()}>Actualizar</button>
          <button type="button" onClick={onStop}>Detener simulación</button>
        </div>
      </header>
      {message ? <Banner tone="info" title="Portafolio" detail={message} /> : null}
      <div className="portfolio-grid">
        {entries.map((entry) => {
          const profile = PROJECT_PROFILES[entry.code] || FALLBACK_PROFILE;
          return (
            <article
              className={`portfolio-card ${entry.installed ? "" : "is-missing"}`}
              key={entry.code}
              style={{ "--plate-accent": profile.accent } as CSSProperties}
            >
              <div className="portfolio-visual">
                <ProjectSchematic variant={profile.schematic} label={entry.name} />
                <div className="portfolio-visual-top">
                  <span className="portfolio-code">{entry.code}</span>
                  <Badge tone={entry.installed ? "good" : "warning"}>{entry.installed ? "instalado" : "no instalado"}</Badge>
                </div>
              </div>
              <div className="portfolio-card-body">
                <div className="portfolio-title-row">
                  <h3>{entry.name}</h3>
                  <span className="portfolio-domain">{profile.domain}</span>
                </div>
                <p className="portfolio-summary">{profile.summary}</p>
                {entry.installed ? (
                  <>
                    <ol className="portfolio-chain" aria-label="Cadena funcional del proyecto">
                      {profile.chain.map((step) => <li key={step}>{step}</li>)}
                    </ol>
                    <dl className="portfolio-meta">
                      <div>
                        <dt>Proyecto</dt>
                        <dd>{entry.project_id} · r{entry.revision}</dd>
                      </div>
                      <div>
                        <dt>Plano</dt>
                        <dd>{entry.spatial_id} · r{entry.spatial_revision}</dd>
                      </div>
                      <div>
                        <dt>Simulación</dt>
                        <dd title={entry.simulation_run_id || ""}>
                          {entry.simulation_run_id ? `${entry.simulation_run_id.slice(0, 17)}…` : "—"}
                        </dd>
                      </div>
                    </dl>
                    <div className="portfolio-card-actions">
                      <button
                        type="button"
                        className="portfolio-primary"
                        onClick={() => void present(entry)}
                        disabled={busy === `present:${entry.code}`}
                      >
                        <Icon name="play" size={14} />
                        Presentar
                      </button>
                      <button type="button" onClick={() => void simulate(entry)} disabled={busy === `simulate:${entry.code}`}>
                        Ejecutar simulación
                      </button>
                      <button type="button" className="ghost" onClick={() => void open(entry)} disabled={busy === `open:${entry.code}`}>
                        Abrir y editar
                      </button>
                      <button type="button" className="ghost" onClick={() => void runProtocol(entry, "acceptance")} disabled={busy === `acceptance:${entry.code}`}>
                        Puesta en marcha
                      </button>
                      <button type="button" className="ghost" onClick={() => void runProtocol(entry, "fault")} disabled={busy === `fault:${entry.code}`}>
                        Perturbación / falla
                      </button>
                      <button type="button" className="ghost" onClick={() => onOpenReports(entry)}>Informes</button>
                      <button type="button" className="ghost" onClick={() => void restore(entry)} disabled={!canWrite}>Restaurar</button>
                      <button type="button" className="ghost" onClick={() => void clone(entry)} disabled={!canWrite}>Clonar</button>
                    </div>
                  </>
                ) : (
                  <p className="muted">Pulse «Instalar / reparar biblioteca» para crear el proyecto con los motores reales de ControlCore.</p>
                )}
              </div>
            </article>
          );
        })}
      </div>
    </section>
  );
}

export default PortfolioPanel;
