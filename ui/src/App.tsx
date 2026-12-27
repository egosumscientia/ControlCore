import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import { ApiError, api } from "./api";
import { useSupervisionRefresh } from "./useSupervisionRefresh";
import { Badge, Banner, BrandMark, Icon } from "./components";
import type { TrendPoint } from "./components";
import { stateTone } from "./format";
import {
  AlarmsPanel,
  AuditPanel,
  ConfigPanel,
  EventsPanel,
  FamilyPanel,
  OperationsCenterPanel,
  TrendsPanel,
  UsersPanel,
  type History,
} from "./panels";
import { EngineeringWorkspace } from "./engineering/EngineeringWorkspace";
import { ReportsPanel, type ReportContext } from "./reports";
import { PortfolioPanel, type PortfolioEntry } from "./PortfolioPanel";
import { SpatialWorkspace } from "./spatial/SpatialWorkspace";
import { usePanelPreferences } from "./usePanelPreferences";
import { INDUSTRIAL_CATALOG } from "./spatial/catalog";
import { createDemoDocument } from "./spatial/demo/scenes";
import { INDUSTRIAL_PROJECT_OPTIONS } from "./spatial/demo/industrial-projects";
import type { SpatialMode, SpatialSelection } from "./spatial/types";
import { SpatialTelemetryAdapter, executeCommandIntent, frameFromState, type CommandIntent } from "./spatial/dynamics";
import type {
  AccessEntry,
  Alarm,
  AuditRecord,
  CommandResult,
  ConfigurationView,
  EventRecord,
  Health,
  StateSnapshot,
  User,
} from "./types";

type Tab =
  | "operations"
  | "trends"
  | "incidents"
  | "station"
  | "portfolio"
  | "engineering"
  | "laboratory"
  | "administration";

const ROLE_LEVEL: Record<string, number> = {
  operator: 1,
  technician: 2,
  admin: 3,
};

const ROLE_LABELS: Record<string, string> = {
  operator: "Operador",
  technician: "Técnico",
  admin: "Administrador",
};

type NavItem = { id: Tab; label: string; minimum: number; icon: string };
type NavGroup = { id: string; label: string; items: NavItem[] };

const NAV_GROUPS: NavGroup[] = [
  {
    id: "operation",
    label: "Operación",
    items: [
      { id: "operations", label: "Centro de operación", minimum: 1, icon: "gauge" },
      { id: "trends", label: "Tendencias", minimum: 1, icon: "trend" },
      { id: "incidents", label: "Alarmas y eventos", minimum: 1, icon: "bell" },
    ],
  },
  {
    id: "assets",
    label: "Activos",
    items: [
      { id: "station", label: "Estación gráfica", minimum: 1, icon: "map" },
      { id: "portfolio", label: "Portafolio industrial", minimum: 1, icon: "grid" },
    ],
  },
  {
    id: "projects",
    label: "Proyectos",
    items: [
      { id: "engineering", label: "Ingeniería", minimum: 1, icon: "code" },
      { id: "laboratory", label: "Laboratorio", minimum: 2, icon: "flask" },
    ],
  },
  {
    id: "management",
    label: "Gestión",
    items: [
      { id: "administration", label: "Administración", minimum: 2, icon: "settings" },
    ],
  },
];

const TAB_MINIMUM: Record<Tab, number> = {
  operations: 1,
  trends: 1,
  incidents: 1,
  station: 1,
  portfolio: 1,
  engineering: 1,
  laboratory: 2,
  administration: 2,
};

const EMPTY_HISTORY: History = {
  speed: [],
  current: [],
  voltage: [],
  motorTemperature: [],
  powerTemperature: [],
};

function appendHistory(history: History, state: StateSnapshot): History {
  const point = (value: number, status: string): TrendPoint => ({
    value: (status === "valid" || status === "stale") && Number.isFinite(value)
      ? value
      : null,
    time: state.time_ns,
  });
  const append = (points: TrendPoint[], value: number, status: string) => {
    if (points.length && points[points.length - 1].time === state.time_ns) return points;
    return [...points.slice(-299), point(value, status)];
  };
  return {
    speed: append(history.speed, state.speed_rpm, state.measurements.speed.status),
    current: append(history.current, state.current_a, state.measurements.current.status),
    voltage: append(history.voltage, state.bus_voltage_v, state.measurements.bus_voltage.status),
    motorTemperature: append(
      history.motorTemperature,
      state.motor_temperature_c,
      state.measurements.motor_temperature.status,
    ),
    powerTemperature: append(
      history.powerTemperature,
      state.power_temperature_c,
      state.measurements.power_temperature.status,
    ),
  };
}

export default function App() {
  const [token, setToken] = useState<string | null>(() => sessionStorage.getItem("cc_token"));
  const [user, setUser] = useState<{ username: string; role: string } | null>(null);
  const [state, setState] = useState<StateSnapshot | null>(null);
  const [health, setHealth] = useState<Health | null>(null);
  const [alarms, setAlarms] = useState<Alarm[]>([]);
  const [events, setEvents] = useState<EventRecord[]>([]);
  const [audit, setAudit] = useState<AuditRecord[]>([]);
  const [access, setAccess] = useState<AccessEntry[]>([]);
  const [configuration, setConfiguration] = useState<ConfigurationView | null>(null);
  const [users, setUsers] = useState<User[]>([]);
  const [history, setHistory] = useState<History>(EMPTY_HISTORY);
  const [lastResult, setLastResult] = useState<CommandResult | null>(null);
  const [tab, setTab] = useState<Tab>("operations");
  const [navOpen, setNavOpen] = useState(() =>
    typeof window.matchMedia === "function"
      ? window.matchMedia("(min-width: 1101px)").matches
      : true,
  );
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);
  const [loginError, setLoginError] = useState("");
  const [wsOnline, setWsOnline] = useState(false);
  const [spatialMode, setSpatialMode] = useState<SpatialMode>("view");
  const [spatialDocument, setSpatialDocument] = useState(() => createDemoDocument({ equipment: 48, routes: 36, levels: 2 }));
  const spatialCatalog = useMemo(() => INDUSTRIAL_CATALOG, []);
  const telemetryRef = useRef<SpatialTelemetryAdapter | null>(null);
  const telemetrySeq = useRef(0);
  const [telemetryTick, setTelemetryTick] = useState(0);
  const [spatialCommand, setSpatialCommand] = useState<string>("");
  const [spatialRevision, setSpatialRevision] = useState(1);
  const [spatialPersist, setSpatialPersist] = useState("");
  const [spatialSelection, setSpatialSelection] = useState<SpatialSelection[]>([]);
  const [spatialPresentation, setSpatialPresentation] = useState(false);
  const [reportsContext, setReportsContext] = useState<ReportContext | null>(null);
  const [reportsContextExternal, setReportsContextExternal] = useState(false);
  const [engineeringPanels, setEngineeringPanels] = usePanelPreferences(user ? `engineering:${user.username}` : undefined);
  const [reportsHasDocument, setReportsHasDocument] = useState(false);
  const [portfolioSim, setPortfolioSim] = useState<{ entry: PortfolioEntry; run: Record<string, any> } | null>(null);
  const [portfolioAlarm, setPortfolioAlarm] = useState<{ alarm_id: string; source: string; state: "active"; severity: "warning" | "info" | "trip" | "critical"; protection: boolean } | null>(null);
  const portfolioTimer = useRef<number | null>(null);
  const roleLevel = user ? ROLE_LEVEL[user.role] ?? 0 : 0;
  const spatialAdapter = useMemo(() => {
    const adapter = new SpatialTelemetryAdapter(spatialDocument);
    telemetryRef.current = adapter;
    return adapter;
  }, [spatialDocument.spatial_id]);
  useEffect(() => {
    if (portfolioSim || !state || !telemetryRef.current) return;
    const motor = spatialDocument.bindings.equipment.find((entry) => entry.role === "motor");
    if (!motor) return;
    telemetrySeq.current += 1;
    telemetryRef.current.ingest(frameFromState(state, motor.functional_id, telemetrySeq.current));
    setTelemetryTick((value) => value + 1);
  }, [state, spatialDocument, portfolioSim]);
  const saveSpatial = useCallback(async () => {
    if (!user || ROLE_LEVEL[user.role] < 2) { setSpatialPersist("Se requiere rol técnico para guardar."); return; }
    try {
      const result = await api.spatialSave(spatialDocument.spatial_id, spatialDocument, spatialCatalog, spatialRevision);
      setSpatialRevision(result.revision);
      setSpatialDocument(result.document);
      setSpatialPersist(`Guardado: revisión ${result.revision} · ${result.digest.slice(0, 12)}…`);
    } catch (failure) {
      if (failure instanceof ApiError && failure.status === 404) {
        try {
          const created = await api.spatialCreate(spatialDocument, spatialCatalog);
          setSpatialRevision(created.revision);
          setSpatialPersist(`Creado: revisión ${created.revision}`);
          return;
        } catch (creation) {
          setSpatialPersist(creation instanceof Error ? creation.message : "No se pudo crear.");
          return;
        }
      }
      setSpatialPersist(failure instanceof Error ? failure.message : "No se pudo guardar.");
    }
  }, [spatialCatalog, spatialDocument, spatialRevision, user]);

  const loadSpatial = useCallback(async () => {
    try {
      const record = await api.spatialGet(spatialDocument.spatial_id);
      setSpatialDocument(record.document);
      setSpatialRevision(record.revision);
      setSpatialPersist(`Cargado: revisión ${record.revision} · ${record.digest.slice(0, 12)}…`);
    } catch (failure) {
      setSpatialPersist(failure instanceof Error ? failure.message : "No se pudo cargar.");
    }
  }, [spatialDocument.spatial_id]);

  const exportSpatial = useCallback(async () => {
    try {
      const bundle = await api.spatialExport(spatialDocument.spatial_id);
      const bytes = Uint8Array.from(atob(bundle.bundle_base64), (char) => char.charCodeAt(0));
      const url = URL.createObjectURL(new Blob([bytes], { type: "application/zip" }));
      const link = window.document.createElement("a");
      link.href = url;
      link.download = `${spatialDocument.spatial_id}.ccspatial.zip`;
      link.click();
      URL.revokeObjectURL(url);
      setSpatialPersist(`Exportado: ${bundle.bytes} B · SHA-256 ${bundle.sha256.slice(0, 12)}…`);
    } catch (failure) {
      setSpatialPersist(failure instanceof Error ? failure.message : "No se pudo exportar.");
    }
  }, [spatialDocument.spatial_id]);

  const exportSpatialReport = useCallback(async (format: "csv" | "pdf") => {
    try {
      const response = await api.spatialReportDownload(spatialDocument.spatial_id, format);
      if (!response.ok) throw new Error(`Informe espacial no disponible (${response.status}).`);
      const blob = await response.blob();
      const url = URL.createObjectURL(blob);
      const link = window.document.createElement("a");
      link.href = url;
      link.download = `${spatialDocument.spatial_id}.${format}`;
      link.click();
      URL.revokeObjectURL(url);
      setSpatialPersist(`Evidencia 2D exportada en ${format.toUpperCase()}.`);
    } catch (failure) {
      setSpatialPersist(failure instanceof Error ? failure.message : "No se pudo generar la evidencia.");
    }
  }, [spatialDocument.spatial_id]);

  const onMultiaxisFrame = useCallback((axes: Array<Record<string, any>>, meta: Record<string, any>) => {
    if (!telemetryRef.current) return;
    const motors = spatialDocument.bindings.equipment.filter((entry) => entry.role === "motor");
    if (!motors.length) {
      setSpatialPersist("Multieje calculado; no hay motores vinculados en la Estación gráfica.");
      return;
    }
    const trace = Array.isArray(meta.trace) && meta.trace.length
      ? meta.trace
      : [{ axis_speeds: axes.map((axis) => axis.speed_rpm) }];
    let ingested = 0;
    for (const row of trace) {
      const speeds = row.axis_speeds ?? axes.map((axis) => axis.speed_rpm);
      const values = speeds.map((speed: string | number, index: number) => {
        const motor = motors[index % motors.length];
        const numeric = Number(speed);
        return {
          functional_id: motor.functional_id,
          quantity: "speed_rpm",
          value: Number.isFinite(numeric) ? numeric : null,
          unit: "rpm",
          status: Number.isFinite(numeric) ? ("valid" as const) : ("invalid" as const),
          timestamp_ms: Date.now(),
        };
      });
      telemetrySeq.current += 1;
      telemetryRef.current.ingest({ sequence: telemetrySeq.current, timestamp_ms: Date.now(), values });
      ingested += 1;
    }
    setTelemetryTick((value) => value + 1);
    setSpatialPersist(`Multieje ${meta.applicationId ?? ""} · ${ingested} tramas publicadas en Estación gráfica · ${String(meta.trace_sha256 ?? "").slice(0, 12)}…`);
  }, [spatialDocument]);

  const stopPortfolioSimulation = useCallback(() => {
    if (portfolioTimer.current !== null) {
      window.clearInterval(portfolioTimer.current);
      portfolioTimer.current = null;
    }
    setPortfolioSim(null);
  }, []);

  const openPortfolioProject = useCallback((entry: PortfolioEntry, document: Parameters<typeof setSpatialDocument>[0]) => {
    stopPortfolioSimulation();
    setSpatialDocument(document);
    setSpatialRevision(entry.spatial_revision || 1);
    setSpatialMode("edit");
    setPortfolioAlarm(null);
    setSpatialPresentation(false);
    setTab("station");
  }, [stopPortfolioSimulation]);

  const applyPortfolioRun = useCallback((
    entry: PortfolioEntry,
    run: Record<string, any>,
    document: Parameters<typeof setSpatialDocument>[0],
    present: boolean,
  ) => {
    stopPortfolioSimulation();
    setSpatialDocument(document);
    setSpatialRevision(entry.spatial_revision || 1);
    setSpatialMode("simulate");
    setPortfolioAlarm(null);
    setSpatialPersist(`${entry.code}: simulación ${run.run_id} · ${String(run.trace_sha256 || "").slice(0, 12)}…`);
    setPortfolioSim({ entry, run });
    setSpatialPresentation(present);
    setTab("station");
  }, [stopPortfolioSimulation]);

  const startPortfolioSimulation = useCallback((entry: PortfolioEntry, run: Record<string, any>, document: Parameters<typeof setSpatialDocument>[0]) => {
    applyPortfolioRun(entry, run, document, false);
  }, [applyPortfolioRun]);

  const startPortfolioPresentation = useCallback((entry: PortfolioEntry, run: Record<string, any>, document: Parameters<typeof setSpatialDocument>[0]) => {
    applyPortfolioRun(entry, run, document, true);
  }, [applyPortfolioRun]);

  useEffect(() => {
    if (tab !== "station" && spatialPresentation) setSpatialPresentation(false);
  }, [spatialPresentation, tab]);

  const runPortfolioFault = useCallback((entry: PortfolioEntry, run: Record<string, any>) => {
    stopPortfolioSimulation();
    const verdict = run.verdict?.status ?? "sin_veredicto";
    setPortfolioAlarm(verdict === "pass" ? null : {
      alarm_id: String(run.run_id || `fault-${entry.code}`),
      source: entry.project_id,
      state: "active",
      severity: "trip",
      protection: true,
    });
    setSpatialPersist(`${entry.code}: perturbación/falla ${verdict} · ${String(run.run_id || "").slice(0, 20)}`);
  }, [stopPortfolioSimulation]);

  const openPortfolioReports = useCallback((entry: PortfolioEntry) => {
    setReportsContext({ spatialId: entry.spatial_id, assetId: entry.project_id, label: `${entry.code} · ${entry.name}` });
    setReportsContextExternal(true);
    setTab("engineering");
  }, []);

  const syncEngineeringReportsContext = useCallback((context: { spatialId?: string; assetId?: string; label?: string } | null) => {
    if (context) {
      setReportsContext(context);
      setReportsContextExternal(false);
    }
  }, []);

  useEffect(() => {
    if (!portfolioSim || !spatialAdapter) return;
    const signals = (portfolioSim.run.signals as Array<{ t_ms: number; values: Array<Record<string, any>> }> | undefined) || [];
    if (!signals.length) return;
    const duration = Math.max(1, signals[signals.length - 1].t_ms || 1);
    const started = performance.now();
    let index = -1;
    const tick = () => {
      const elapsed = performance.now() - started;
      if (elapsed > duration) {
        stopPortfolioSimulation();
        setSpatialPersist(`${portfolioSim.entry.code}: simulación finalizada en ${(duration / 1000).toFixed(1)} s de simulación.`);
        return;
      }
      while (index + 1 < signals.length && signals[index + 1].t_ms <= elapsed) index += 1;
      if (index < 0) return;
      const sample = signals[index];
      telemetrySeq.current += 1;
      telemetryRef.current?.ingest({
        sequence: telemetrySeq.current,
        timestamp_ms: elapsed,
        values: (sample.values || []).map((value) => ({
          spatial_id: String(value.spatial_id || ""),
          quantity: String(value.quantity || ""),
          value: typeof value.value === "number" ? value.value : null,
          unit: String(value.unit || ""),
          status: "valid" as const,
          timestamp_ms: elapsed,
        })),
      });
      setTelemetryTick((value) => value + 1);
    };
    portfolioTimer.current = window.setInterval(tick, 50);
    tick();
    return () => {
      if (portfolioTimer.current !== null) {
        window.clearInterval(portfolioTimer.current);
        portfolioTimer.current = null;
      }
    };
  }, [portfolioSim, spatialAdapter, stopPortfolioSimulation]);


  const onSpatialCommand = useCallback(async (intent: CommandIntent) => {
    const result = await executeCommandIntent(intent, (type, reference) => api.command(type, reference));
    setSpatialCommand(result.accepted ? `${intent.command}: ${result.stages.join(" → ")}` : `Rechazado: ${result.reason}`);
    if (!result.accepted) setError(`Orden espacial rechazada: ${result.reason}`);
  }, []);

  const applyState = useCallback((next: StateSnapshot) => {
    setState(next);
    setHistory((current) => appendHistory(current, next));
  }, []);

  useEffect(() => {
    api.setToken(token);
  }, [token]);

  useEffect(() => {
    if (typeof window.matchMedia !== "function") return;
    const media = window.matchMedia("(min-width: 1101px)");
    const onChange = (event: MediaQueryListEvent) => setNavOpen(event.matches);
    media.addEventListener("change", onChange);
    return () => media.removeEventListener("change", onChange);
  }, []);

  const { refresh, stop: stopRefresh } = useSupervisionRefresh(
    token, applyState, setHealth, setAlarms, setError, setWsOnline,
  );

  const logout = useCallback(async () => {
    stopRefresh();
    const revoke = token ? api.logout() : undefined;
    sessionStorage.removeItem("cc_token");
    api.setToken(null);
    setToken(null);
    setUser(null);
    setState(null);
    setHealth(null);
    setAlarms([]);
    setEvents([]);
    setAudit([]);
    setAccess([]);
    setConfiguration(null);
    setUsers([]);
    setLastResult(null);
    setReportsContext(null);
    setReportsContextExternal(false);
    setSpatialPresentation(false);
    setTab("operations");
    setWsOnline(false);
    setHistory(EMPTY_HISTORY);
    try {
      await revoke;
    } catch {
      // The local session is cleared even if the API is unreachable.
    }
  }, [stopRefresh, token]);

  useEffect(() => {
    if (!token) {
      setUser(null);
      return;
    }
    let active = true;
    api.me()
      .then((me) => {
        if (active && api.getToken() === token) setUser({ username: me.username, role: me.role });
      })
      .catch(() => {
        if (!active || api.getToken() !== token) return;
        stopRefresh();
        sessionStorage.removeItem("cc_token");
        api.setToken(null);
        setToken(null);
      });
    return () => { active = false; };
  }, [stopRefresh, token]);

  useEffect(() => {
    if (!token || !user) return undefined;
    const activeTab: Tab = roleLevel >= (TAB_MINIMUM[tab] ?? 1) ? tab : "operations";
    const loadsEvents = activeTab === "incidents" && roleLevel >= 2;
    const loadsAdministration = activeTab === "administration" && roleLevel >= 2;
    if (!loadsEvents && !loadsAdministration) return undefined;
    const load = async () => {
      try {
        if (loadsEvents) setEvents(await api.events(250));
        if (loadsAdministration) {
          const [nextConfiguration, nextAudit] = await Promise.all([
            api.configuration(),
            api.audit(250),
          ]);
          setConfiguration(nextConfiguration);
          setAudit(nextAudit);
          if (user.role === "admin") {
            const [nextAccess, nextUsers] = await Promise.all([api.access(), api.users()]);
            setAccess(nextAccess);
            setUsers(nextUsers);
          }
        }
      } catch (failure) {
        setError(failure instanceof Error ? failure.message : "Error de carga");
      }
    };
    void load();
    const poll = window.setInterval(() => void load(), 3000);
    return () => window.clearInterval(poll);
  }, [roleLevel, tab, token, user]);

  useEffect(() => {
    if (user && roleLevel < (TAB_MINIMUM[tab] ?? 1)) {
      setTab("operations");
    }
  }, [roleLevel, tab, user]);

  const runCommand = async (type: string, reference: number) => {
    setBusy(true);
    try {
      const result = await api.command(type, reference);
      setLastResult(result);
      await refresh();
      if (!result.accepted) {
        setError(`Orden rechazada: ${result.reason}`);
      } else {
        setError("");
      }
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Orden no enviada");
    } finally {
      setBusy(false);
    }
  };

  const login = async (username: string, password: string) => {
    setLoginError("");
    try {
      const result = await api.login(username, password);
      sessionStorage.setItem("cc_token", result.token);
      api.setToken(result.token);
      setToken(result.token);
      setUser({ username: result.user.username, role: result.user.role });
    } catch (failure) {
      setLoginError(failure instanceof Error ? failure.message : "Acceso rechazado");
    }
  };

  if (!token) {
    return <LoginScreen onSubmit={login} error={loginError} />;
  }

  const effectiveTab: Tab = roleLevel >= (TAB_MINIMUM[tab] ?? 1) ? tab : "operations";
  const visibleGroups = NAV_GROUPS.map((group) => ({
    ...group,
    items: group.items.filter((item) => roleLevel >= item.minimum),
  })).filter((group) => group.items.length > 0);
  const activeItem = NAV_GROUPS
    .flatMap((group) => group.items.map((item) => ({ ...item, group: group.label })))
    .find((item) => item.id === effectiveTab);
  const activeGroup = activeItem?.group ?? "";
  const activeLabel = activeItem?.label ?? "";
  const activeAlarmCount = alarms.filter((alarm) => alarm.state !== "resolved").length;
  const roleLabel = user ? ROLE_LABELS[user.role] ?? user.role : "";
  const userInitials = user ? user.username.slice(0, 2).toUpperCase() : "—";
  const selectTab = (next: Tab) => {
    setTab(next);
    if (typeof window.matchMedia === "function" && !window.matchMedia("(min-width: 1101px)").matches) {
      setNavOpen(false);
    }
  };

  return (
    <div className={navOpen ? "app-shell" : "app-shell nav-collapsed"}>
      <aside id="app-navigation" className="sidebar" aria-label="Navegación principal">
        <div className="sidebar-brand">
          <BrandMark />
        </div>
        {user ? (
          <nav className="sidebar-nav" aria-label="Secciones">
            {visibleGroups.map((group) => (
              <div className="nav-group" key={group.id}>
                <div className="nav-group-title">{group.label}</div>
                <ul>
                  {group.items.map((item) => (
                    <li key={item.id}>
                      <button
                        type="button"
                        className={effectiveTab === item.id ? "nav-item active" : "nav-item"}
                        aria-label={item.label}
                        aria-current={effectiveTab === item.id ? "page" : undefined}
                        title={item.label}
                        onClick={() => selectTab(item.id)}
                      >
                        <span className="nav-icon"><Icon name={item.icon} /></span>
                        <span className="nav-label">{item.label}</span>
                        {item.id === "incidents" && activeAlarmCount > 0 ? (
                          <span className="nav-count" aria-hidden="true">{activeAlarmCount}</span>
                        ) : null}
                      </button>
                    </li>
                  ))}
                </ul>
              </div>
            ))}
          </nav>
        ) : null}
        <div className="sidebar-foot">
          <span className="sidebar-foot-dot" aria-hidden="true" />
          <span className="nav-label">Sistema local</span>
        </div>
      </aside>

      {navOpen ? (
        <button
          type="button"
          className="nav-backdrop"
          aria-label="Cerrar navegación"
          onClick={() => setNavOpen(false)}
        />
      ) : null}

      <div className="workspace">
        <header className="topbar">
          <div className="topbar-title">
            <button
              type="button"
              className="icon-button nav-toggle"
              onClick={() => setNavOpen((open) => !open)}
              aria-label={navOpen ? "Plegar navegación" : "Expandir navegación"}
              aria-controls="app-navigation"
              aria-expanded={navOpen}
            >
              <Icon name="menu" />
            </button>
            <div className="page-title" aria-live="polite">
              {activeGroup ? `${activeGroup} / ${activeLabel}` : "ControlCore"}
            </div>
          </div>
          <div className="topbar-status" aria-label="Indicadores globales">
            <Badge tone={state ? stateTone(state.state) : "neutral"}>
              {state?.state ?? "SIN ESTADO"}
            </Badge>
            <Badge tone={wsOnline ? "good" : "warning"}>
              {wsOnline ? "Telemetría WS" : "Telemetría polling"}
            </Badge>
            <Badge tone={state?.communication_up ? "good" : "critical"}>
              {state?.communication_up ? "Comunicación en línea" : "Comunicación perdida"}
            </Badge>
            <Badge tone={health?.postgres === "online" ? "good" : "warning"}>
              PostgreSQL {health?.postgres ?? "desconocido"}
            </Badge>
          </div>
          <div className="user-box">
            <span className="user-avatar" aria-hidden="true">{userInitials}</span>
            <span className="user-meta">
              <span className="user-name">{user?.username ?? "—"}</span>
              <span className="user-role">{roleLabel}</span>
            </span>
            <button
              type="button"
              className="ghost icon-button logout-button"
              title="Cerrar sesión"
              onClick={() => void logout()}
            >
              <Icon name="logout" />
              <span>Salir</span>
            </button>
          </div>
        </header>

        <div className="workspace-body">
          {error ? <Banner tone="critical" title="Error de operación" detail={error} /> : null}
          {state && !state.communication_up ? (
            <Banner
              tone="warning"
              title="Pérdida de comunicación"
              detail="Órdenes remotas inhibidas. Las protecciones locales permanecen activas."
            />
          ) : null}
          {health && health.postgres !== "online" ? (
            <Banner
              tone="warning"
              title="PostgreSQL no disponible"
              detail="La API opera en modo degradado; los cambios de configuración están bloqueados."
            />
          ) : null}

          {user ? (
            <main>
            {!state ? (
              <div className="empty-state">Esperando estado del núcleo…</div>
            ) : null}
            {state && effectiveTab === "operations" ? (
              <OperationsCenterPanel
                state={state}
                alarms={alarms}
                role={user.role}
                lastResult={lastResult}
                busy={busy}
                onCommand={(type, reference) => void runCommand(type, reference)}
                history={history}
              />
            ) : null}
            {effectiveTab === "trends" ? (
              <TrendsPanel
                history={history}
                statuses={{
                  speed: state?.measurements.speed.status ?? "unknown",
                  current: state?.measurements.current.status ?? "unknown",
                  voltage: state?.measurements.bus_voltage.status ?? "unknown",
                  motorTemperature: state?.measurements.motor_temperature.status ?? "unknown",
                  powerTemperature: state?.measurements.power_temperature.status ?? "unknown",
                }}
              />
            ) : null}
            {effectiveTab === "incidents" ? (
              <section
                className={`incidents-layout${roleLevel >= 2 ? " has-events" : ""}`}
                aria-label="Alarmas y eventos"
              >
                <AlarmsPanel
                  alarms={alarms}
                  busy={busy}
                  onAcknowledge={async (id) => {
                    setBusy(true);
                    try {
                      await api.acknowledgeAlarm(id);
                      await refresh();
                    } catch (failure) {
                      setError(failure instanceof Error ? failure.message : "Error al reconocer");
                    } finally {
                      setBusy(false);
                    }
                  }}
                />
                {roleLevel >= 2 ? <EventsPanel events={events} /> : null}
              </section>
            ) : null}
            {effectiveTab === "administration" ? (
              <section className="admin-hub" aria-label="Administración">
                <ConfigPanel
                  configuration={configuration}
                  role={user.role}
                  onValidate={(updates) => api.validateConfiguration(updates).then((result) => ({
                    valid: result.valid,
                    issues: result.issues,
                  }))}
                  onApply={async (updates, reason, authorizationId, operational) => {
                    await api.changeConfiguration(updates, reason, authorizationId, operational);
                    const [nextConfiguration, nextAudit] = await Promise.all([
                      api.configuration(),
                      api.audit(250),
                    ]);
                    setConfiguration(nextConfiguration);
                    setAudit(nextAudit);
                    if (user.role === "admin") {
                      const [nextAccess, nextUsers] = await Promise.all([api.access(), api.users()]);
                      setAccess(nextAccess);
                      setUsers(nextUsers);
                    }
                    await refresh();
                  }}
                />
                <div className={`admin-secondary${user.role === "admin" ? " has-users" : ""}`}>
                  <AuditPanel audit={audit} access={access} role={user.role} />
                  {user.role === "admin" ? (
                    <UsersPanel
                      users={users}
                      busy={busy}
                      onCreate={async (username, role, password) => {
                        await api.createUser(username, role, password);
                        setUsers(await api.users());
                      }}
                      onDeactivate={async (username) => {
                        await api.deactivateUser(username);
                        setUsers(await api.users());
                      }}
                    />
                  ) : null}
                </div>
              </section>
            ) : null}
            {effectiveTab === "portfolio" ? (
              <PortfolioPanel
                role={user?.role || "operator"}
                onOpen={openPortfolioProject}
                onSimulate={startPortfolioSimulation}
                onPresent={startPortfolioPresentation}
                onStop={stopPortfolioSimulation}
                onFault={runPortfolioFault}
                onOpenReports={openPortfolioReports}
              />
            ) : null}
            {effectiveTab === "station" ? (
              <>
              <div className="row-actions" style={{ marginBottom: 8 }}>
                <button type="button" onClick={() => void saveSpatial()} disabled={!user || ROLE_LEVEL[user.role] < 2}>Guardar revisión</button>
                <button type="button" onClick={() => void loadSpatial()}>Cargar</button>
                <button type="button" onClick={() => void exportSpatial()}>Exportar bundle</button>
                <button type="button" onClick={() => void exportSpatialReport("pdf")}>Evidencia 2D PDF</button>
                <button type="button" onClick={() => void exportSpatialReport("csv")}>Evidencia 2D CSV</button>
                <button
                  type="button"
                  disabled={!spatialSelection.some((item) => item.kind === "equipment")}
                  onClick={() => {
                    const selectedEquipment = spatialSelection.find((item) => item.kind === "equipment");
                    const binding = spatialDocument.bindings.equipment.find((item) => item.spatial_id === selectedEquipment?.item_id);
                    setReportsContext({
                      spatialId: spatialDocument.spatial_id,
                      assetId: binding?.functional_id,
                      label: selectedEquipment?.label,
                    });
                    setReportsContextExternal(true);
                    setTab("engineering");
                  }}
                >
                  Ver históricos del equipo
                </button>
                <span className="muted">{spatialPersist}</span>
              </div>
              {spatialCommand ? <div className="empty-state">{spatialCommand}</div> : null}
              <SpatialWorkspace
                document={spatialDocument}
                catalog={spatialCatalog}
                mode={spatialMode}
                height="clamp(540px, calc(100vh - 230px), 820px)"
                presentation={spatialPresentation}
                onPresentationChange={setSpatialPresentation}
                autoPlay={Boolean(portfolioSim)}
                onChange={(next) => setSpatialDocument(next)}
                onModeChange={setSpatialMode}
                telemetry={spatialAdapter}
                telemetryTick={telemetryTick}
                alarms={[
                  ...alarms.map((alarm) => ({ alarm_id: alarm.id, source: alarm.source, state: alarm.state, severity: alarm.severity })),
                  ...(portfolioAlarm ? [portfolioAlarm] : []),
                ]}
                role={(user?.role as "operator" | "technician" | "admin") || "none"}
                onCommandIntent={(intent) => void onSpatialCommand(intent)}
                onSelectionChange={setSpatialSelection}
                allowedModes={roleLevel >= 2 ? ["view", "edit", "operate", "simulate"] : ["view", "operate"]}
                projects={INDUSTRIAL_PROJECT_OPTIONS}
                panelPreferencesScope={user ? `spatial:${user.username}` : undefined}
              />
              </>
            ) : null}
            {effectiveTab === "engineering" ? (
              <section className="engineering-view" aria-label="Ingeniería y documentación">
                <div className="engineering-toolbar" role="toolbar" aria-label="Paneles laterales de ingeniería">
                  <span className="engineering-toolbar-label">Paneles</span>
                  <button
                    type="button"
                    className={engineeringPanels.left ? "is-active" : ""}
                    aria-pressed={engineeringPanels.left}
                    onClick={() => setEngineeringPanels((current) => ({ ...current, left: !current.left }))}
                    title={engineeringPanels.left ? "Ocultar panel de proyectos" : "Mostrar panel de proyectos"}
                  >
                    <Icon name="code" size={14} />
                    <span>Proyectos</span>
                  </button>
                  <button
                    type="button"
                    className={engineeringPanels.right === "expanded" ? "is-active" : ""}
                    aria-pressed={engineeringPanels.right !== "hidden"}
                    onClick={() => setEngineeringPanels((current) => ({ ...current, right: current.right === "expanded" ? "hidden" : "expanded" }))}
                    title={engineeringPanels.right === "hidden" ? "Mostrar panel de informes" : "Ocultar panel de informes"}
                  >
                    <Icon name="report" size={14} />
                    <span>Informes e históricos</span>
                  </button>
                  <div className="engineering-toolbar-states" role="group" aria-label="Estado del panel de informes">
                    <button
                      type="button"
                      className={`panel-control-button${engineeringPanels.right === "collapsed" ? " is-active" : ""}`}
                      aria-pressed={engineeringPanels.right === "collapsed"}
                      onClick={() => setEngineeringPanels((current) => ({ ...current, right: "collapsed" }))}
                      aria-label="Plegar informes"
                      title="Plegar panel de informes"
                    >
                      <Icon name="chevronRight" size={14} />
                    </button>
                    <button
                      type="button"
                      className={`panel-control-button${engineeringPanels.right === "hidden" ? " is-active" : ""}`}
                      aria-pressed={engineeringPanels.right === "hidden"}
                      onClick={() => setEngineeringPanels((current) => ({ ...current, right: "hidden" }))}
                      aria-label="Ocultar informes"
                      title="Ocultar panel de informes"
                    >
                      <Icon name="x" size={14} />
                    </button>
                  </div>
                </div>
                <div className={`engineering-hub${reportsContextExternal ? " is-contextual" : ""} is-right-${engineeringPanels.right}${reportsHasDocument ? "" : " is-reports-empty"}`}>
                  <EngineeringWorkspace
                    role={user.role}
                    onMultiaxisFrame={onMultiaxisFrame}
                    onProjectSelect={syncEngineeringReportsContext}
                    leftPanelVisible={engineeringPanels.left}
                    onHideLeft={() => setEngineeringPanels((current) => ({ ...current, left: false }))}
                  />
                  <div className={`engineering-hub-reports is-${engineeringPanels.right}${reportsHasDocument ? "" : " is-empty"}`}>
                    <div className="engineering-reports-content">
                      <ReportsPanel
                        role={user.role}
                        context={reportsContext}
                        onDocumentStateChange={setReportsHasDocument}
                        onClearContext={() => {
                          setReportsContext(null);
                          setReportsContextExternal(false);
                        }}
                        headerActions={engineeringPanels.right === "expanded" ? (
                          <>
                            <button
                              type="button"
                              className="panel-control-button"
                              onClick={() => setEngineeringPanels((current) => ({ ...current, right: "collapsed" }))}
                              aria-label="Plegar panel de informes"
                              title="Plegar panel de informes"
                            >
                              <Icon name="chevronRight" size={14} />
                            </button>
                            <button
                              type="button"
                              className="panel-control-button"
                              onClick={() => setEngineeringPanels((current) => ({ ...current, right: "hidden" }))}
                              aria-label="Ocultar panel de informes"
                              title="Ocultar panel de informes"
                            >
                              <Icon name="x" size={14} />
                            </button>
                          </>
                        ) : undefined}
                      />
                    </div>
                    {engineeringPanels.right === "collapsed" ? (
                      <button
                        type="button"
                        className="engineering-panel-rail"
                        onClick={() => setEngineeringPanels((current) => ({ ...current, right: "expanded" }))}
                        aria-label="Expandir panel de informes e históricos"
                        title="Expandir panel de informes e históricos"
                      >
                        <Icon name="report" size={16} />
                        <span>Informes e históricos</span>
                      </button>
                    ) : null}
                  </div>
                </div>
              </section>
            ) : null}
            {effectiveTab === "laboratory" ? (
              <section className="laboratory-hub" aria-label="Laboratorio virtual">
                <FamilyPanel />
                {roleLevel >= 3 ? (
                <section className="lab-layout laboratory-link" aria-label="Pruebas de enlace y fallas virtuales">
                <header className="panel-header lab-head">
                  <div>
                    <h2><Icon name="flask" /> Laboratorio de pruebas virtuales</h2>
                    <p className="muted">
                      Verificación del enlace de comunicaciones y de la respuesta ante fallas sobre el banco virtual.
                      No sustituye una prueba física.
                    </p>
                  </div>
                  <Badge tone={state?.communication_up ? "good" : "critical"}>
                    {state?.communication_up ? "Enlace activo" : "Enlace simulado caído"}
                  </Badge>
                </header>
                <div className="lab-grid">
                  <article className="panel">
                    <header className="panel-header">
                      <div>
                        <h3><Icon name="activity" size={16} /> Enlace de comunicaciones</h3>
                        <p className="muted">
                          Conmuta el enlace virtual para observar supervisión, respuesta segura y resincronización.
                        </p>
                      </div>
                    </header>
                    <dl className="detail-grid">
                      <div>
                        <dt>Enlace</dt>
                        <dd><span className={state?.communication_up ? "check-ok" : "check-no"}>{state?.communication_up ? "UP" : "DOWN"}</span></dd>
                      </div>
                      <div>
                        <dt>Sincronizado</dt>
                        <dd>{state?.communication_synchronized ? "sí" : "no"}</dd>
                      </div>
                      <div>
                        <dt>Pérdidas</dt>
                        <dd className="mono">{state?.communication_losses ?? 0}</dd>
                      </div>
                      <div>
                        <dt>PostgreSQL</dt>
                        <dd>
                          <Badge tone={health?.postgres === "online" ? "good" : "warning"}>
                            {health?.postgres ?? "desconocido"}
                          </Badge>
                        </dd>
                      </div>
                      <div>
                        <dt>Falla inyectada</dt>
                        <dd className="mono">{state?.bench_fault || "ninguna"}</dd>
                      </div>
                      <div>
                        <dt>Estado actual</dt>
                        <dd>
                          <span className={`state-pill tone-${state ? stateTone(state.state) : "neutral"}`}>
                            {state?.state ?? "SIN ESTADO"}
                          </span>
                        </dd>
                      </div>
                    </dl>
                    <div className="action-row lab-actions">
                      <button
                        type="button"
                        className={state?.communication_available ? "danger" : ""}
                        onClick={async () => {
                          try {
                            const next = await api.labCommunication(!state?.communication_available);
                            applyState(next);
                          } catch (failure) {
                            setError(failure instanceof Error ? failure.message : "Error de enlace");
                          }
                        }}
                      >
                        <Icon name="activity" size={15} />
                        {state?.communication_available ? "Simular pérdida de enlace" : "Reactivar enlace"}
                      </button>
                    </div>
                  </article>
                  <article className="panel">
                    <header className="panel-header">
                      <div>
                        <h3><Icon name="alert" size={16} /> Inyección de fallas virtuales</h3>
                        <p className="muted">
                          Las fallas se aplican al banco virtual y son respondidas por las protecciones
                          y el control del núcleo.
                        </p>
                      </div>
                    </header>
                    <div className="fault-grid">
                      {[
                        ["overcurrent", "Sobrecorriente", "bolt"],
                        ["overvoltage", "Sobretensión", "bolt"],
                        ["undervoltage", "Subtensión", "bolt"],
                        ["motor_overtemperature", "Sobre temperatura motor", "thermometer"],
                        ["encoder_loss", "Pérdida de encoder", "activity"],
                      ].map(([fault, label, icon]) => (
                        <button
                          key={fault}
                          type="button"
                          className="fault-button"
                          onClick={async () => {
                            try {
                              applyState(await api.labFault(fault, true));
                            } catch (failure) {
                              setError(failure instanceof Error ? failure.message : "Error de falla");
                            }
                          }}
                        >
                          <span className="fault-icon"><Icon name={icon} size={16} /></span>
                          <span>{label}</span>
                        </button>
                      ))}
                    </div>
                    <div className="action-row">
                      <button
                        type="button"
                        className="ghost"
                        onClick={async () => {
                          try {
                            applyState(await api.clearLabFaults());
                          } catch (failure) {
                            setError(failure instanceof Error ? failure.message : "Error al limpiar");
                          }
                        }}
                      >
                        <Icon name="refresh" size={15} />
                        Limpiar fallas
                      </button>
                    </div>
                  </article>
                </div>
                </section>
                ) : null}
              </section>
            ) : null}
            </main>
          ) : (
            <div className="empty-state">Autenticando…</div>
          )}
        </div>
      </div>
    </div>
  );
}

function LoginScreen({
  onSubmit,
  error,
}: {
  onSubmit: (username: string, password: string) => Promise<void>;
  error: string;
}) {
  const [username, setUsername] = useState("");
  const [password, setPassword] = useState("");
  return (
    <main className="login-shell">
      <section className="login-card">
        <BrandMark />
        <h1>Acceso al sistema</h1>
        <p className="muted">Acceso restringido a personal autorizado.</p>
        <form
          onSubmit={(event) => {
            event.preventDefault();
            void onSubmit(username, password);
          }}
        >
          <label>
            Usuario
            <input
              value={username}
              onChange={(event) => setUsername(event.target.value)}
              autoComplete="username"
              placeholder="Nombre de usuario"
              autoFocus
            />
          </label>
          <label>
            Contraseña
            <input
              type="password"
              value={password}
              onChange={(event) => setPassword(event.target.value)}
              autoComplete="current-password"
              placeholder="Contraseña"
            />
          </label>
          <button type="submit">Entrar</button>
        </form>
        {error ? <p className="form-message">{error}</p> : null}
      </section>
    </main>
  );
}
