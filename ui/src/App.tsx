import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import { ApiError, api } from "./api";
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

  const logout = useCallback(async () => {
    try {
      if (token) await api.logout();
    } catch {
      // The local session is cleared even if the API is unreachable.
    }
    sessionStorage.removeItem("cc_token");
    api.setToken(null);
    setToken(null);
    setUser(null);
    setState(null);
    setHealth(null);
    setHistory(EMPTY_HISTORY);
  }, [token]);

  useEffect(() => {
    api.setToken(token);
    if (!token) {
      setUser(null);
      return;
    }
    api.me()
      .then((me) => setUser({ username: me.username, role: me.role }))
      .catch(() => {
        sessionStorage.removeItem("cc_token");
        api.setToken(null);
        setToken(null);
      });
  }, [token]);

  const refresh = useCallback(async () => {
    if (!token) return;
    try {
      const [nextState, nextHealth, nextAlarms] = await Promise.all([
        api.state(),
        api.health(),
        api.alarms(),
      ]);
      applyState(nextState);
      setHealth(nextHealth);
      setAlarms(nextAlarms);
      setError("");
    } catch (failure) {
      setError(
        failure instanceof ApiError
          ? `${failure.code}: ${failure.message}`
          : "API no disponible",
      );
    }
  }, [applyState, token]);

  useEffect(() => {
    if (!token) return;
    void refresh();
    const poll = window.setInterval(() => void refresh(), 1000);
    return () => window.clearInterval(poll);
  }, [refresh, token]);

  useEffect(() => {
    if (!token) return;
    let socket: WebSocket | null = null;
    let retry = 0;
    let stopped = false;
    const connect = () => {
      socket = new WebSocket(api.telemetryUrl());
      socket.onopen = () => setWsOnline(true);
      socket.onmessage = (message) => {
        try {
          applyState(JSON.parse(message.data) as StateSnapshot);
        } catch {
          // A malformed frame is ignored; the polling path remains active.
        }
      };
      socket.onclose = () => {
        setWsOnline(false);
        if (!stopped) retry = window.setTimeout(connect, 2000);
      };
      socket.onerror = () => socket?.close();
    };
    connect();
    return () => {
      stopped = true;
      window.clearTimeout(retry);
      socket?.close();
    };
  }, [applyState, token]);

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
        setError(`Orden rechazada por B16: ${result.reason}`);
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
  const tabs: Array<{ id: Tab; label: string; minimum: number }> = [
    { id: "supervision", label: "Supervisión", minimum: 1 },
    { id: "control", label: "Control", minimum: 1 },
    { id: "trends", label: "Tendencias", minimum: 1 },
    { id: "alarms", label: "Alarmas", minimum: 1 },
    { id: "events", label: "Eventos", minimum: 2 },
    { id: "config", label: "Configuración", minimum: 2 },
    { id: "audit", label: "Auditoría", minimum: 2 },
    { id: "users", label: "Usuarios", minimum: 3 },
    { id: "family", label: "Multifamilia", minimum: 2 },
    { id: "spatial", label: "Estación 2D", minimum: 1 },
    { id: "portfolio", label: "Portafolio", minimum: 1 },
    { id: "reports", label: "Reportes", minimum: 1 },
    { id: "engineering", label: "Ingeniería", minimum: 1 },
    { id: "lab", label: "Laboratorio", minimum: 3 },
  ];
  const visibleTabs = tabs.filter((item) => roleLevel >= item.minimum);

  return (
    <div className="app-shell">
      <header className="topbar">
        <div>
          <div className="brand">ControlCore</div>
          <div className="brand-sub">Supervisión industrial · makeAutomatic</div>
        </div>
        <div className="topbar-status">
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
          <span>{user?.username}</span>
          <span className="muted">{user?.role}</span>
          <button type="button" className="ghost" onClick={() => void logout()}>
            Salir
          </button>
        </div>
      </header>

      {error ? <Banner tone="critical" title="Error de operación" detail={error} /> : null}
      {state && !state.communication_up ? (
        <Banner
          tone="warning"
          title="Pérdida de comunicación B19"
          detail="Órdenes remotas inhibidas. B15 conserva las protecciones."
        />
      ) : null}
      {health && health.postgres !== "online" ? (
        <Banner
          tone="warning"
          title="PostgreSQL no disponible"
          detail="La API opera en modo degradado; B17 bloquea cambios de configuración."
        />
      ) : null}

      {user ? (
        <>
          <nav className="tabs" aria-label="Secciones">
            {visibleTabs.map((item) => (
              <button
                key={item.id}
                type="button"
                className={tab === item.id ? "tab active" : "tab"}
                onClick={() => setTab(item.id)}
              >
                {item.label}
              </button>
            ))}
          </nav>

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
                <h2>Laboratorio B19</h2>
                <p className="muted">
                  El enlace virtual permite verificar la supervisión de comunicaciones,
                  la respuesta segura y la resincronización de B19. No sustituye una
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
                <h3>Inyección de fallas B21</h3>
                <p className="muted">
                  Las fallas se aplican al banco virtual y son respondidas por B15/B16.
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
        </>
      ) : (
        <div className="empty-state">Autenticando…</div>
      )}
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
  const [username, setUsername] = useState("operator");
  const [password, setPassword] = useState("");
  return (
    <main className="login-shell">
      <section className="login-card">
        <div className="brand">ControlCore</div>
        <div className="brand-sub">Acceso local · makeAutomatic</div>
        <p className="muted">
          Usuarios locales: <code>admin</code>, <code>technician</code>,{" "}
          <code>operator</code>. Las contraseñas se configuran en el servidor.
        </p>
        <form
          onSubmit={(event) => {
            event.preventDefault();
            void onSubmit(username, password);
          }}
        >
          <label>
            Usuario
            <input value={username} onChange={(event) => setUsername(event.target.value)} autoComplete="username" />
          </label>
          <label>
            Contraseña
            <input
              type="password"
              value={password}
              onChange={(event) => setPassword(event.target.value)}
              autoComplete="current-password"
            />
          </label>
          <button type="submit">Entrar</button>
        </form>
        {error ? <p className="form-message">{error}</p> : null}
      </section>
    </main>
  );
}
