import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import { ApiError, api } from "./api";
import { useSupervisionRefresh } from "./useSupervisionRefresh";
import { Badge, Banner } from "./components";
import type { TrendPoint } from "./components";
import { stateTone } from "./format";
import {
  AlarmsPanel,
  AuditPanel,
  ConfigPanel,
  ControlPanel,
  EventsPanel,
  FamilyPanel,
  SupervisionPanel,
  TrendsPanel,
  UsersPanel,
  type History,
} from "./panels";
import { EngineeringWorkspace } from "./engineering/EngineeringWorkspace";
import { ReportsPanel, type ReportContext } from "./reports";
import { PortfolioPanel, type PortfolioEntry } from "./PortfolioPanel";
import { SpatialWorkspace } from "./spatial/SpatialWorkspace";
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
  | "supervision"
  | "control"
  | "trends"
  | "alarms"
  | "events"
  | "config"
  | "audit"
  | "users"
  | "family"
  | "lab"
  | "spatial"
  | "portfolio"
  | "reports"
  | "engineering";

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
      { id: "supervision", label: "Supervisión", minimum: 1, icon: "gauge" },
      { id: "control", label: "Control", minimum: 1, icon: "sliders" },
      { id: "trends", label: "Tendencias", minimum: 1, icon: "trend" },
      { id: "alarms", label: "Alarmas", minimum: 1, icon: "bell" },
      { id: "events", label: "Eventos", minimum: 2, icon: "list" },
    ],
  },
  {
    id: "assets",
    label: "Activos",
    items: [
      { id: "spatial", label: "Estación 2D", minimum: 1, icon: "map" },
      { id: "portfolio", label: "Portafolio", minimum: 1, icon: "grid" },
      { id: "reports", label: "Reportes", minimum: 1, icon: "report" },
    ],
  },
  {
    id: "engineering",
    label: "Proyectos",
    items: [
      { id: "engineering", label: "Ingeniería", minimum: 1, icon: "code" },
      { id: "family", label: "Multifamilia", minimum: 2, icon: "layers" },
    ],
  },
  {
    id: "admin",
    label: "Administración",
    items: [
      { id: "config", label: "Configuración", minimum: 2, icon: "settings" },
      { id: "audit", label: "Auditoría", minimum: 2, icon: "shield" },
      { id: "users", label: "Usuarios", minimum: 3, icon: "users" },
      { id: "lab", label: "Laboratorio", minimum: 3, icon: "flask" },
    ],
  },
];

const NAV_PATHS: Record<string, string> = {
  gauge: "M4 18a8 8 0 1 1 16 0M12 14l4-4M5 18h14",
  sliders: "M4 7h10M18 7h2M4 17h2M10 17h10M14 4v6M8 14v6",
  trend: "M3 17l6-6 4 4 8-9M15 6h6v6",
  bell: "M6 9a6 6 0 0 1 12 0c0 7 3 7 3 9H3c0-2 3-2 3-9M10 21h4",
  list: "M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01",
  map: "M3 6l6-2 6 2 6-2v14l-6 2-6-2-6 2V6M9 4v14M15 6v14",
  grid: "M4 4h7v7H4zM13 4h7v7h-7zM4 13h7v7H4zM13 13h7v7h-7z",
  report: "M6 3h9l4 4v14H6zM15 3v4h4M9 12h6M9 16h6",
  code: "M8 8l-4 4 4 4M16 8l4 4-4 4M13 5l-2 14",
  layers: "M12 3l9 5-9 5-9-5 9-5zM3 12l9 5 9-5M3 16l9 5 9-5",
  settings: "M12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8M12 2v3M12 19v3M4.9 4.9L7 7M17 17l2.1 2.1M2 12h3M19 12h3M4.9 19.1L7 17M17 7l2.1-2.1",
  shield: "M12 3l8 3v6c0 4.5-3 7.5-8 9-5-1.5-8-4.5-8-9V6l8-3zM9 12l2 2 4-4",
  users: "M16 21v-2a4 4 0 0 0-4-4H6a4 4 0 0 0-4 4v2M9 11a4 4 0 1 0 0-8 4 4 0 0 0 0 8M22 21v-2a4 4 0 0 0-3-3.87M16 3.13a4 4 0 0 1 0 7.75",
  flask: "M9 3h6M10 3v6L4 19a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2l-6-10V3M7.5 14h9",
  menu: "M4 6h16M4 12h16M4 18h16",
  logout: "M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4M16 17l5-5-5-5M21 12H9",
};

function Icon({ name, size = 18 }: { name: string; size?: number }) {
  return (
    <svg
      className="icon"
      viewBox="0 0 24 24"
      width={size}
      height={size}
      fill="none"
      stroke="currentColor"
      strokeWidth="1.7"
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
      focusable="false"
    >
      <path d={NAV_PATHS[name] ?? NAV_PATHS.grid} />
    </svg>
  );
}

function BrandMark() {
  return (
    <span className="brand-mark" aria-hidden="true">
      <svg viewBox="0 0 32 32" width="28" height="28" fill="none">
        <path d="M16 2.8 27.4 9.4v13.2L16 29.2 4.6 22.6V9.4L16 2.8Z" stroke="currentColor" strokeWidth="1.6" />
        <path d="M11.2 16.4a5 5 0 1 1 8.6 3.4" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" />
        <circle cx="19.8" cy="19.8" r="1.8" fill="currentColor" />
      </svg>
    </span>
  );
}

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
  const [tab, setTab] = useState<Tab>("supervision");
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
  const [reportsContext, setReportsContext] = useState<ReportContext | null>(null);
  const [portfolioSim, setPortfolioSim] = useState<{ entry: PortfolioEntry; run: Record<string, any> } | null>(null);
  const [portfolioAlarm, setPortfolioAlarm] = useState<{ alarm_id: string; source: string; state: "active"; severity: "warning" | "info" | "trip" | "critical"; protection: boolean } | null>(null);
  const portfolioTimer = useRef<number | null>(null);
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
      setSpatialPersist("Multieje calculado; no hay motores vinculados en la Estación 2D.");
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
    setSpatialPersist(`Multieje ${meta.applicationId ?? ""} · ${ingested} tramas publicadas en Estación 2D · ${String(meta.trace_sha256 ?? "").slice(0, 12)}…`);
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
    setTab("spatial");
  }, [stopPortfolioSimulation]);

  const startPortfolioSimulation = useCallback((entry: PortfolioEntry, run: Record<string, any>, document: Parameters<typeof setSpatialDocument>[0]) => {
    stopPortfolioSimulation();
    setSpatialDocument(document);
    setSpatialRevision(entry.spatial_revision || 1);
    setSpatialMode("simulate");
    setPortfolioAlarm(null);
    setTab("spatial");
    setSpatialPersist(`${entry.code}: simulación ${run.run_id} · ${String(run.trace_sha256 || "").slice(0, 12)}…`);
    setPortfolioSim({ entry, run });
  }, [stopPortfolioSimulation]);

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
    setTab("reports");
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
    if (!token || !user) return;
    const load = async () => {
      try {
        if (tab === "config") setConfiguration(await api.configuration());
        if (tab === "events") setEvents(await api.events(250));
        if (tab === "audit") {
          setAudit(await api.audit(250));
          if (user.role === "admin") setAccess(await api.access());
        }
        if (tab === "users" && user.role === "admin") setUsers(await api.users());
        if (tab === "alarms") setAlarms(await api.alarms());
      } catch (failure) {
        setError(failure instanceof Error ? failure.message : "Error de carga");
      }
    };
    void load();
    const poll = window.setInterval(() => void load(), 3000);
    return () => window.clearInterval(poll);
  }, [tab, token, user]);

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

  const roleLevel = user ? ROLE_LEVEL[user.role] ?? 0 : 0;
  const visibleGroups = NAV_GROUPS.map((group) => ({
    ...group,
    items: group.items.filter((item) => roleLevel >= item.minimum),
  })).filter((group) => group.items.length > 0);
  const activeItem = NAV_GROUPS
    .flatMap((group) => group.items.map((item) => ({ ...item, group: group.label })))
    .find((item) => item.id === tab);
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
          <div className="brand-text">
            <span className="brand">ControlCore</span>
            <span className="brand-sub">makeAutomatic</span>
          </div>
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
                        className={tab === item.id ? "nav-item active" : "nav-item"}
                        aria-label={item.label}
                        aria-current={tab === item.id ? "page" : undefined}
                        title={item.label}
                        onClick={() => selectTab(item.id)}
                      >
                        <span className="nav-icon"><Icon name={item.icon} /></span>
                        <span className="nav-label">{item.label}</span>
                        {item.id === "alarms" && activeAlarmCount > 0 ? (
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
              title="Pérdida de comunicación B19"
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
            {state && tab === "supervision" ? (
              <SupervisionPanel state={state} alarms={alarms} />
            ) : null}
            {state && tab === "control" ? (
              <ControlPanel
                state={state}
                role={user.role}
                lastResult={lastResult}
                busy={busy}
                onCommand={(type, reference) => void runCommand(type, reference)}
              />
            ) : null}
            {tab === "trends" ? (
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
            {tab === "alarms" ? (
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
            ) : null}
            {tab === "events" ? <EventsPanel events={events} /> : null}
            {tab === "config" ? (
              <ConfigPanel
                configuration={configuration}
                role={user.role}
                onValidate={(updates) => api.validateConfiguration(updates).then((result) => ({
                  valid: result.valid,
                  issues: result.issues,
                }))}
                onApply={async (updates, reason, authorizationId, operational) => {
                  await api.changeConfiguration(updates, reason, authorizationId, operational);
                  setConfiguration(await api.configuration());
                  await refresh();
                }}
              />
            ) : null}
            {tab === "audit" ? (
              <AuditPanel audit={audit} access={access} role={user.role} />
            ) : null}
            {tab === "users" ? (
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
            {tab === "family" ? <FamilyPanel /> : null}
            {tab === "portfolio" ? (
              <PortfolioPanel
                role={user?.role || "operator"}
                onOpen={openPortfolioProject}
                onSimulate={startPortfolioSimulation}
                onStop={stopPortfolioSimulation}
                onFault={runPortfolioFault}
                onOpenReports={openPortfolioReports}
              />
            ) : null}
            {tab === "spatial" ? (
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
                    setTab("reports");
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
                height={640}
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
              />
              </>
            ) : null}
            {tab === "engineering" ? <EngineeringWorkspace role={user.role} onMultiaxisFrame={onMultiaxisFrame} /> : null}
            {tab === "reports" ? (
              <ReportsPanel role={user.role} context={reportsContext} />
            ) : null}
            {tab === "lab" ? (
              <section className="panel">
                <h2>Laboratorio de comunicaciones</h2>
                <p className="muted">
                  El enlace virtual permite verificar la supervisión de comunicaciones,
                  la respuesta segura y la resincronización. No sustituye una
                  prueba física.
                </p>
                <button
                  type="button"
                  onClick={async () => {
                    try {
                      const next = await api.labCommunication(!state?.communication_available);
                      applyState(next);
                    } catch (failure) {
                      setError(failure instanceof Error ? failure.message : "Error de enlace");
                    }
                  }}
                >
                  {state?.communication_available ? "Simular pérdida de enlace" : "Reactivar enlace"}
                </button>
                <h3>Inyección de fallas virtuales</h3>
                <p className="muted">
                  Las fallas se aplican al banco virtual y son respondidas por las
                  protecciones y el control del núcleo.
                </p>
                <div className="command-buttons">
                  {[
                    ["overcurrent", "Sobrecorriente"],
                    ["overvoltage", "Sobretensión"],
                    ["undervoltage", "Subtensión"],
                    ["motor_overtemperature", "Sobre temperatura motor"],
                    ["encoder_loss", "Pérdida de encoder"],
                  ].map(([fault, label]) => (
                    <button
                      key={fault}
                      type="button"
                      onClick={async () => {
                        try {
                          applyState(await api.labFault(fault, true));
                        } catch (failure) {
                          setError(failure instanceof Error ? failure.message : "Error de falla");
                        }
                      }}
                    >
                      {label}
                    </button>
                  ))}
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
                    Limpiar fallas
                  </button>
                </div>
                <dl className="detail-grid">
                  <div>
                    <dt>Falla inyectada</dt>
                    <dd>{state?.bench_fault || "ninguna"}</dd>
                  </div>
                  <div>
                    <dt>Enlace</dt>
                    <dd>{state?.communication_up ? "UP" : "DOWN"}</dd>
                  </div>
                  <div>
                    <dt>Sincronizado</dt>
                    <dd>{state?.communication_synchronized ? "sí" : "no"}</dd>
                  </div>
                  <div>
                    <dt>Pérdidas</dt>
                    <dd>{state?.communication_losses ?? 0}</dd>
                  </div>
                  <div>
                    <dt>PostgreSQL</dt>
                    <dd>{health?.postgres ?? "desconocido"}</dd>
                  </div>
                </dl>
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
        <div className="login-brand">
          <BrandMark />
          <div>
            <div className="brand">ControlCore</div>
            <div className="brand-sub">Supervisión industrial · makeAutomatic</div>
          </div>
        </div>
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
