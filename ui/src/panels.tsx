import { useCallback, useEffect, useMemo, useState } from "react";
import {
  Badge,
  Banner,
  CommandStages,
  EmptyState,
  Icon,
  MeasurementCard,
  MiniSparkline,
  Sparkline,
  toneForSeverity,
  type Tone,
  type TrendPoint,
} from "./components";
import { api } from "./api";
import { formatDecimal, formatMeasurement, formatTimeMs, parseFiniteInput, stateTone, timeLabel } from "./format";
import type {
  AccessEntry,
  Alarm,
  AuditRecord,
  CommandResult,
  ConfigurationView,
  EventRecord,
  FamilyCatalogEntry,
  FamilySnapshot,
  Measurement,
  Parameter,
  StateSnapshot,
  User,
} from "./types";

const CONFIG_GROUPS: Record<string, { label: string; detail: string }> = {
  C1: {
    label: "C1 · Protección y seguridad",
    detail: "Límites asociados a protecciones, parada segura y temperatura.",
  },
  C2: {
    label: "C2 · Operación y límites",
    detail: "Referencias, familias y rangos operativos permitidos.",
  },
  C3: {
    label: "C3 · Control y lazos",
    detail: "Ganancias, integradores y filtros del lazo de control.",
  },
};

const PARAMETER_NAMES: Record<string, string> = {
  oc_preventive_a: "Corriente preventiva de sobrecorriente",
  oc_timed_a: "Sobrecorriente temporizada",
  oc_instantaneous_a: "Sobrecorriente instantánea",
  overvoltage_v: "Tensión de sobretensión",
  undervoltage_v: "Tensión de subtensión",
  motor_warning_c: "Temperatura de aviso del motor",
  motor_stop_c: "Temperatura de parada del motor",
  power_warning_c: "Temperatura de aviso de potencia",
  power_stop_c: "Temperatura de parada de potencia",
  max_reference_rpm: "Velocidad de referencia máxima",
  default_ramp_rpm_s: "Rampa de velocidad por defecto",
  speed_kp: "Ganancia proporcional de velocidad",
  speed_ki: "Ganancia integral de velocidad",
  antiwindup_s: "Constante antiwindup",
  filter_cutoff_hz: "Frecuencia de corte del filtro",
  family_motor: "Código de motor de familia",
  family_variant: "Código de variante de familia",
  family_mode: "Código de modo de familia",
  family_max_current_a: "Corriente máxima de familia",
  family_max_speed_rpm: "Velocidad máxima de familia",
  family_speed_kp: "Ganancia proporcional de velocidad de familia",
  family_speed_ki: "Ganancia integral de velocidad de familia",
  family_position_gain: "Ganancia de posición",
  family_position_max_speed: "Velocidad máxima de posición",
  family_position_accel: "Aceleración máxima de posición",
  family_current_kp: "Ganancia proporcional de corriente",
  family_current_ki: "Ganancia integral de corriente",
  family_field_current_a: "Corriente de campo",
  family_vf_boost: "Refuerzo V/f",
  family_vf_nominal_hz: "Frecuencia nominal V/f",
  family_slip_gain: "Ganancia de deslizamiento",
  family_stepper_amplitude: "Amplitud del motor paso a paso",
  family_srm_turn_on_deg: "Ángulo de encendido SRM",
  family_srm_turn_off_deg: "Ángulo de apagado SRM",
  family_srm_hysteresis_a: "Histéresis de corriente SRM",
};

function parameterName(key: string): string {
  return PARAMETER_NAMES[key] ?? key.replaceAll("_", " ");
}

function StatusPanel({ state }: { state: StateSnapshot }) {
  return (
    <article className="panel supervision-status ops-status">
      <header className="panel-header">
        <div>
          <h2><Icon name="gauge" /> Estado operativo</h2>
          <p className="muted">Estado y condiciones reportados por el núcleo de control.</p>
        </div>
        <span className={`state-pill state-pill-lg tone-${stateTone(state.state)}`}>
          {state.state}
        </span>
      </header>
      <div className="state-row">
        <Badge tone={state.protections_clear ? "good" : "critical"}>
          {state.protections_clear ? "Protecciones sin falla" : "Protección activa"}
        </Badge>
        <Badge tone={state.supervision_valid ? "good" : "critical"}>
          {state.supervision_valid ? "Supervisión válida" : "Supervisión inválida"}
        </Badge>
        <Badge tone={state.enable_permitted ? "good" : "warning"}>
          {state.enable_permitted ? "Potencia permitida" : "Potencia inhibida"}
        </Badge>
      </div>
      <dl className="detail-grid">
        <div>
          <dt>Falla</dt>
          <dd>{state.fault_code}</dd>
        </div>
        <div>
          <dt>Enclavamiento</dt>
          <dd>{state.latched_id}</dd>
        </div>
        <div>
          <dt>Configuración</dt>
          <dd>
            v{state.configuration_version} · {state.configuration_valid ? "válida" : "inválida"}
          </dd>
        </div>
        <div>
          <dt>Secuencia de comando</dt>
          <dd>{state.command_sequence}</dd>
        </div>
        <div>
          <dt>Parada confirmada</dt>
          <dd>{state.stop_confirmed ? "sí" : state.stop_not_confirmed ? "no confirmada" : "—"}</dd>
        </div>
        <div>
          <dt>Hash de configuración</dt>
          <dd className="mono">{state.configuration_hash || "—"}</dd>
        </div>
      </dl>
    </article>
  );
}

function ProcessMeasuresPanel({ state }: { state: StateSnapshot }) {
  return (
    <article className="panel supervision-measures ops-measures">
      <header className="panel-header">
        <div>
          <h2><Icon name="activity" /> Variables de proceso</h2>
          <p className="muted">Magnitudes medidas, unidad física y calidad de cada lectura.</p>
        </div>
      </header>
      <div className="measurement-grid">
        <MeasurementCard label="Velocidad" measurement={state.measurements.speed} icon="gauge" emphasis="primary" />
        <MeasurementCard label="Referencia" measurement={state.measurements.reference} icon="sliders" />
        <MeasurementCard label="Corriente" measurement={state.measurements.current} icon="bolt" emphasis="primary" />
        <MeasurementCard label="Tensión de bus" measurement={state.measurements.bus_voltage} icon="bolt" emphasis="primary" />
        <MeasurementCard label="Temperatura motor" measurement={state.measurements.motor_temperature} icon="thermometer" />
        <MeasurementCard label="Temperatura potencia" measurement={state.measurements.power_temperature} icon="thermometer" />
      </div>
    </article>
  );
}

function ActiveAlarmsPanel({ alarms }: { alarms: Alarm[] }) {
  const activeAlarms = alarms.filter((alarm) => alarm.state !== "resolved");
  return (
    <article className="panel supervision-alarms ops-alarms">
      <header className="panel-header">
        <div>
          <h2><Icon name="bell" /> Alarmas activas</h2>
          <p className="muted">Condiciones anómalas presentes en este instante.</p>
        </div>
        <Badge tone={activeAlarms.length ? "warning" : "good"}>
          {activeAlarms.length ? `${activeAlarms.length} activas` : "Sin alarmas"}
        </Badge>
      </header>
      {activeAlarms.length === 0 ? (
        <EmptyState
          message="Sin alarmas activas"
          detail="No hay condiciones anómalas señalizadas por el núcleo."
          icon="bell"
        />
      ) : (
        <ul className="alarm-list compact">
          {activeAlarms.map((alarm) => (
            <li key={alarm.id}>
              <Badge tone={toneForSeverity(alarm.severity)}>{alarm.severity}</Badge>
              <span className="mono">{alarm.code}</span>
              <span className="alarm-state">{alarm.state}</span>
            </li>
          ))}
        </ul>
      )}
    </article>
  );
}

function OperationOrdersPanel({
  state,
  role,
  lastResult,
  busy,
  onCommand,
}: {
  state: StateSnapshot;
  role: string;
  lastResult: CommandResult | null;
  busy: boolean;
  onCommand: (type: string, reference: number) => void;
}) {
  const [reference, setReference] = useState("300");
  const parsedReference = parseFiniteInput(reference, { min: -3000, max: 3000 });
  const referenceIssue = reference.trim() === ""
    ? "Indique una referencia de velocidad."
    : parsedReference === null
      ? "La referencia debe ser un número finito entre -3000 y 3000 rpm."
      : "";
  const canCommand = ["operator", "technician", "admin"].includes(role);
  const allowed: Record<string, boolean> = {
    enable: state.state === "READY",
    start: state.state === "ENABLED",
    stop: state.state === "ENABLED" || state.state === "RUNNING",
    disable: ["READY", "ENABLED", "RUNNING", "STOPPING"].includes(state.state),
    reset: state.state === "FAULT",
  };
  const labels: Record<string, string> = {
    enable: "Habilitar",
    start: "Arrancar",
    stop: "Parar",
    disable: "Deshabilitar",
    reset: "Restablecer",
  };
  return (
    <article className="panel control-orders ops-orders">
      <header className="panel-header">
        <div>
          <h2><Icon name="sliders" /> Órdenes de operación</h2>
          <p className="muted">
            La orden se envía al núcleo de control; la interfaz no valida ni ejecuta control por sí misma.
          </p>
        </div>
        <span className={`state-pill tone-${stateTone(state.state)}`}>{state.state}</span>
      </header>

      <div className="reference-panel">
        <label htmlFor="reference">Referencia de velocidad</label>
        <div className="reference-input">
          <input
            id="reference"
            type="number"
            min={-3000}
            max={3000}
            step={10}
            value={reference}
            aria-invalid={referenceIssue ? true : undefined}
            onChange={(event) => setReference(event.target.value)}
          />
          <span className="unit-tag">rpm</span>
          <button
            type="button"
            className="ghost"
            disabled={parsedReference === null}
            onClick={() => {
              if (parsedReference !== null) setReference(String(-parsedReference));
            }}
          >
            <Icon name="refresh" size={15} />
            Invertir sentido
          </button>
        </div>
        {referenceIssue ? (
          <p className="muted reference-issue" role="alert">{referenceIssue}</p>
        ) : null}
      </div>

      <div className="command-groups">
        <div className="command-group">
          <span className="command-group-title"><Icon name="power" size={14} /> Puesta en servicio</span>
          <div className="command-buttons">
            {(["enable", "start"] as const).map((type) => (
              <button
                key={type}
                type="button"
                className={type === "start" ? "command-button is-start" : "command-button is-enable"}
                disabled={!canCommand || busy || !allowed[type] || (type === "start" && parsedReference === null)}
                onClick={() => {
                  if (type === "start") {
                    if (parsedReference === null) return;
                    onCommand("start", parsedReference);
                  } else {
                    onCommand(type, 0);
                  }
                }}
              >
                {labels[type]}
              </button>
            ))}
          </div>
        </div>
        <div className="command-group">
          <span className="command-group-title"><Icon name="shield" size={14} /> Parada y seguridad</span>
          <div className="command-buttons">
            {(["stop", "disable", "reset"] as const).map((type) => (
              <button
                key={type}
                type="button"
                className={type === "reset" ? "ghost command-button" : "danger command-button"}
                disabled={!canCommand || busy || !allowed[type]}
                onClick={() => onCommand(type, 0)}
              >
                {labels[type]}
              </button>
            ))}
          </div>
        </div>
      </div>

      <div className="stage-box">
        <h3>Resultado de la última orden</h3>
        <CommandStages result={lastResult} />
        <p className="muted">
          {lastResult
            ? `${lastResult.type} · secuencia ${lastResult.sequence} · ${lastResult.reason || "sin rechazo"}`
            : "Sin órdenes en esta sesión"}
        </p>
      </div>
    </article>
  );
}

function InterlocksPanel({ state }: { state: StateSnapshot }) {
  const conditions = [
    { label: "Estado READY", ok: state.state === "READY" },
    { label: "Configuración válida", ok: state.configuration_valid },
    { label: "Sensores válidos", ok: state.supervision_valid },
    { label: "Protecciones sin falla", ok: state.protections_clear },
    { label: "Cadena verificada", ok: !state.latched && state.protections_clear },
    { label: "Potencia permitida", ok: state.enable_permitted },
    { label: "Sin discrepancia de parada", ok: !state.stop_not_confirmed },
  ];
  const metConditions = conditions.filter((condition) => condition.ok).length;
  return (
    <article className="panel control-interlocks ops-interlocks">
      <header className="panel-header">
        <div>
          <h2><Icon name="shield" /> Condiciones de habilitación</h2>
          <p className="muted">Requisitos verificados antes de permitir potencia.</p>
        </div>
        <Badge tone={metConditions === conditions.length ? "good" : "warning"}>
          {metConditions}/{conditions.length} cumplidas
        </Badge>
      </header>
      <ul className="check-list">
        {conditions.map((condition) => (
          <Check key={condition.label} label={condition.label} ok={condition.ok} />
        ))}
      </ul>
      <dl className="detail-grid">
        <div>
          <dt>Velocidad conocida</dt>
          <dd>{state.speed_known ? "sí" : "no"}</dd>
        </div>
        <div>
          <dt>Duty</dt>
          <dd>{state.measurements.duty ? formatMeasurement(state.measurements.duty) : "—"}</dd>
        </div>
        <div>
          <dt>Referencia aplicada</dt>
          <dd>{state.reference_rpm.toFixed(0)} rpm</dd>
        </div>
        <div>
          <dt>Objetivo</dt>
          <dd>{state.target_rpm.toFixed(0)} rpm</dd>
        </div>
      </dl>
    </article>
  );
}

function InstantTrendsPanel({
  history,
  statuses,
}: {
  history: History;
  statuses: Record<string, Measurement["status"]>;
}) {
  const recent = (points: TrendPoint[]) => points.slice(-60);
  const series = [
    { key: "speed", title: "Velocidad", unit: "rpm", color: "var(--series-1)", points: recent(history.speed) },
    { key: "current", title: "Corriente", unit: "A", color: "var(--series-2)", points: recent(history.current) },
    { key: "voltage", title: "Tensión de bus", unit: "V", color: "var(--series-3)", points: recent(history.voltage) },
    { key: "motorTemperature", title: "Temperatura motor", unit: "°C", color: "var(--series-4)", points: recent(history.motorTemperature) },
    { key: "powerTemperature", title: "Temperatura potencia", unit: "°C", color: "var(--series-5)", points: recent(history.powerTemperature) },
  ];
  return (
    <article className="panel ops-trends">
      <header className="panel-header">
        <div>
          <h2><Icon name="trend" /> Tendencias instantáneas</h2>
          <p className="muted">Últimas muestras adquiridas, sin suavizado.</p>
        </div>
      </header>
      <div className="mini-trend-grid">
        {series.map((item) => (
          <MiniSparkline
            key={item.key}
            title={item.title}
            unit={item.unit}
            points={item.points}
            color={item.color}
            status={statuses[item.key] ?? "unknown"}
          />
        ))}
      </div>
    </article>
  );
}

export function OperationsCenterPanel({
  state,
  alarms,
  role,
  lastResult,
  busy,
  onCommand,
  history,
}: {
  state: StateSnapshot;
  alarms: Alarm[];
  role: string;
  lastResult: CommandResult | null;
  busy: boolean;
  onCommand: (type: string, reference: number) => void;
  history: History;
}) {
  const statuses: Record<string, Measurement["status"]> = {
    speed: state.measurements.speed.status,
    current: state.measurements.current.status,
    voltage: state.measurements.bus_voltage.status,
    motorTemperature: state.measurements.motor_temperature.status,
    powerTemperature: state.measurements.power_temperature.status,
  };
  return (
    <section className="ops-layout" aria-label="Centro de operación">
      <StatusPanel state={state} />
      <ProcessMeasuresPanel state={state} />
      <OperationOrdersPanel
        state={state}
        role={role}
        lastResult={lastResult}
        busy={busy}
        onCommand={onCommand}
      />
      <InterlocksPanel state={state} />
      <ActiveAlarmsPanel alarms={alarms} />
      <InstantTrendsPanel history={history} statuses={statuses} />
    </section>
  );
}

function Check({ label, ok }: { label: string; ok: boolean }) {
  return (
    <li className={ok ? "check-item is-ok" : "check-item is-missing"}>
      <span className={ok ? "check-ok" : "check-no"} aria-hidden="true">
        <Icon name={ok ? "check" : "x"} size={14} />
      </span>
      <span>{label}</span>
      <span className={ok ? "muted check-verdict" : "check-no check-verdict"}>{ok ? "cumple" : "no cumple"}</span>
    </li>
  );
}

export type History = {
  speed: TrendPoint[];
  current: TrendPoint[];
  voltage: TrendPoint[];
  motorTemperature: TrendPoint[];
  powerTemperature: TrendPoint[];
};

const TREND_WINDOWS = [
  { id: "30s", label: "30 s", spanMs: 30_000 },
  { id: "2m", label: "2 min", spanMs: 120_000 },
  { id: "10m", label: "10 min", spanMs: 600_000 },
  { id: "all", label: "Todo", spanMs: null },
] as const;

type TrendWindow = typeof TREND_WINDOWS[number]["id"];

function filterWindow(points: TrendPoint[], window: TrendWindow): TrendPoint[] {
  const definition = TREND_WINDOWS.find((entry) => entry.id === window);
  if (!definition?.spanMs || points.length < 2) return points;
  const times = points.map((point) => point.time).filter(Number.isFinite);
  if (!times.length) return points;
  const latest = Math.max(...times);
  const cutoff = latest - definition.spanMs * 1_000_000;
  return points.filter((point) => point.time >= cutoff);
}

export function TrendsPanel({
  history,
  statuses,
}: {
  history: History;
  statuses: Record<string, Measurement["status"]>;
}) {
  const [window, setWindow] = useState<TrendWindow>("2m");
  const [paused, setPaused] = useState<History | null>(null);
  const visible = paused ?? history;
  const filtered: History = {
    speed: filterWindow(visible.speed, window),
    current: filterWindow(visible.current, window),
    voltage: filterWindow(visible.voltage, window),
    motorTemperature: filterWindow(visible.motorTemperature, window),
    powerTemperature: filterWindow(visible.powerTemperature, window),
  };
  return (
    <section className="trends-panel">
      <div className="panel trend-toolbar" role="group" aria-label="Controles de visualización temporal">
        <div className="trend-toolbar-group">
          <span className="toolbar-label"><Icon name="clock" size={14} /> Ventana temporal</span>
          <div className="segmented-control">
            {TREND_WINDOWS.map((entry) => (
              <button
                key={entry.id}
                type="button"
                className={window === entry.id ? "is-active" : ""}
                aria-pressed={window === entry.id}
                onClick={() => setWindow(entry.id)}
              >
                {entry.label}
              </button>
            ))}
          </div>
        </div>
        <button
          type="button"
          className="ghost"
          aria-pressed={paused !== null}
          onClick={() => setPaused(paused ? null : history)}
        >
          <Icon name={paused ? "play" : "pause"} size={14} />
          {paused ? "Reanudar" : "Pausar"}
        </button>
        <span className="muted trend-toolbar-note">
          {paused
            ? "Visualización pausada; la adquisición continúa."
            : "Series sin suavizado; los huecos indican lecturas no válidas."}
        </span>
      </div>
      <div className="panel-grid two">
        <article className="panel">
          <h2><Icon name="trend" /> Tendencias de proceso</h2>
          <Sparkline title="Velocidad" unit="rpm" points={filtered.speed} color="var(--series-1)" status={statuses.speed ?? "unknown"} />
          <Sparkline title="Corriente" unit="A" points={filtered.current} color="var(--series-2)" status={statuses.current ?? "unknown"} />
          <Sparkline title="Tensión de bus" unit="V" points={filtered.voltage} color="var(--series-3)" status={statuses.voltage ?? "unknown"} />
        </article>
        <article className="panel">
          <h2><Icon name="thermometer" /> Tendencias térmicas</h2>
          <Sparkline
            title="Temperatura motor"
            unit="°C"
            points={filtered.motorTemperature}
            color="var(--series-4)"
            status={statuses.motorTemperature ?? "unknown"}
          />
          <Sparkline
            title="Temperatura potencia"
            unit="°C"
            points={filtered.powerTemperature}
            color="var(--series-5)"
            status={statuses.powerTemperature ?? "unknown"}
          />
        </article>
      </div>
    </section>
  );
}

export function AlarmsPanel({
  alarms,
  onAcknowledge,
  busy,
}: {
  alarms: Alarm[];
  onAcknowledge: (id: string) => void;
  busy: boolean;
}) {
  const active = alarms.filter((alarm) => alarm.state === "active").length;
  const acknowledged = alarms.filter((alarm) => alarm.state === "acknowledged").length;
  const resolved = alarms.filter((alarm) => alarm.state === "resolved").length;
  return (
    <section className="panel">
      <header className="panel-header">
        <div>
          <h2><Icon name="bell" /> Alarmas</h2>
          <p className="muted">Anuncios del núcleo con severidad, estado y acción de reconocimiento.</p>
        </div>
        <div className="panel-summary">
          <Badge tone={active ? "critical" : "good"}>{active} activas</Badge>
          <Badge tone={acknowledged ? "info" : "neutral"}>{acknowledged} reconocidas</Badge>
          <Badge tone="neutral">{resolved} resueltas</Badge>
        </div>
      </header>
      {alarms.length === 0 ? (
        <EmptyState
          message="Sin alarmas registradas"
          detail="No se han anunciado condiciones de alarma en el período observado."
          icon="bell"
        />
      ) : (
        <div className="table-wrap">
          <table className="data-table">
            <thead>
              <tr>
                <th>ID</th>
                <th>Severidad</th>
                <th>Código</th>
                <th>Origen</th>
                <th>Estado</th>
                <th>Activación</th>
                <th>Acción</th>
              </tr>
            </thead>
            <tbody>
              {alarms.map((alarm) => (
                <tr key={alarm.id} className={`alarm-row is-${alarm.state}`}>
                  <td className="mono">{alarm.id}</td>
                  <td>
                    <Badge tone={toneForSeverity(alarm.severity)}>{alarm.severity}</Badge>
                  </td>
                  <td className="mono">{alarm.code}</td>
                  <td>{alarm.source}</td>
                  <td><span className={`alarm-state is-${alarm.state}`}>{alarm.state}</span></td>
                  <td>{timeLabel(alarm.activated_ns)}</td>
                  <td>
                    <button
                      type="button"
                      className="ghost"
                      disabled={busy || alarm.state !== "active"}
                      onClick={() => onAcknowledge(alarm.id)}
                    >
                      Reconocer
                    </button>
                  </td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </section>
  );
}

export function ConfigPanel({
  configuration,
  role,
  onValidate,
  onApply,
}: {
  configuration: ConfigurationView | null;
  role: string;
  onValidate: (
    updates: Record<string, number>,
  ) => Promise<{ valid: boolean; issues: string }>;
  onApply: (
    updates: Record<string, number>,
    reason: string,
    authorizationId: string,
    operational: boolean,
  ) => Promise<void>;
}) {
  const [edits, setEdits] = useState<Record<string, string>>({});
  const [reason, setReason] = useState("");
  const [authorizationId, setAuthorizationId] = useState("");
  const [operational, setOperational] = useState(false);
  const [message, setMessage] = useState("");
  const [busy, setBusy] = useState(false);

  useEffect(() => {
    setEdits({});
  }, [configuration?.version]);

  const canEdit = role === "technician" || role === "admin";
  const updates = useMemo(() => {
    const result: Record<string, number> = {};
    for (const parameter of configuration?.parameters ?? []) {
      const raw = edits[parameter.key];
      if (raw === undefined || raw.trim() === "") continue;
      const value = Number(raw);
      if (Number.isFinite(value) && value !== Number(parameter.value)) {
        result[parameter.key] = value;
      }
    }
    return result;
  }, [configuration, edits]);
  const invalidKeys = useMemo(
    () => Object.entries(edits)
      .filter(([, raw]) => raw.trim() !== "" && !Number.isFinite(Number(raw)))
      .map(([key]) => key),
    [edits],
  );

  const groups = useMemo(() => {
    const parameters = configuration?.parameters ?? [];
    const order = ["C1", "C2", "C3"];
    const keys = Array.from(new Set([...order, ...parameters.map((parameter) => parameter.criticality)]));
    return keys
      .map((key) => ({
        key,
        meta: CONFIG_GROUPS[key] ?? { label: key, detail: "Parámetros de configuración." },
        items: parameters.filter((parameter) => parameter.criticality === key),
      }))
      .filter((group) => group.items.length > 0);
  }, [configuration]);

  if (!configuration) return <EmptyState message="Configuración no disponible" detail="Sin respuesta del repositorio de configuración." icon="settings" />;

  const submit = async () => {
    setMessage("");
    if (invalidKeys.length) {
      setMessage("Corrija los valores numéricos no válidos antes de aplicar.");
      return;
    }
    if (Object.keys(updates).length === 0) {
      setMessage("Sin cambios para aplicar.");
      return;
    }
    if (!reason.trim() || !authorizationId.trim()) {
      setMessage("Motivo y autorización son obligatorios.");
      return;
    }
    setBusy(true);
    try {
      const validation = await onValidate(updates);
      if (!validation.valid) {
        setMessage(`Validación rechazada: ${validation.issues}`);
        return;
      }
      await onApply(updates, reason, authorizationId, operational);
      setMessage("Cambio aceptado y auditado.");
      setEdits({});
    } catch (error) {
      setMessage(error instanceof Error ? error.message : "Cambio rechazado");
    } finally {
      setBusy(false);
    }
  };

  return (
    <section className="panel">
      <header className="panel-header">
        <div>
          <h2><Icon name="settings" /> Configuración por criticidad</h2>
          <p className="muted">Parámetros validados por el núcleo; los cambios requieren motivo y autorización.</p>
        </div>
        <div className="config-meta">
          <Badge tone={configuration.valid ? "good" : "critical"}>
            {configuration.valid ? "Válida" : "Inválida"}
          </Badge>
          <span>Versión {configuration.version}</span>
          <span className="mono config-hash" title={configuration.hash}>{configuration.hash}</span>
        </div>
      </header>
      {!configuration.repository_available || configuration.degraded ? (
        <Banner
          tone="warning"
          title="Persistencia central no disponible"
          detail="Los cambios de configuración están bloqueados; la operación validada continúa."
        />
      ) : null}
      <div className="config-groups">
        {groups.map((group) => (
          <section className={`config-group is-${group.key}`} key={group.key}>
            <header className="config-group-head">
              <div>
                <h3>{group.meta.label}</h3>
                <p className="muted">{group.meta.detail}</p>
              </div>
              <div className="config-group-meta">
                <Badge tone={group.key === "C1" ? "critical" : group.key === "C2" ? "warning" : "info"}>
                  {group.key}
                </Badge>
                <span className="muted">{group.items.length} parámetros</span>
              </div>
            </header>
            <div className="table-wrap">
              <table className="data-table config-table">
                <thead>
                  <tr>
                    <th>Parámetro</th>
                    <th>Unidad</th>
                    <th>Rango</th>
                    <th>Actual</th>
                    <th>Nuevo</th>
                  </tr>
                </thead>
                <tbody>
                  {group.items.map((parameter: Parameter) => {
                    const requiresAdmin = parameter.criticality === "C1";
                    const disabled =
                      !canEdit ||
                      configuration.degraded ||
                      (requiresAdmin && role !== "admin");
                    const rawEdit = edits[parameter.key];
                    const isDirty =
                      rawEdit !== undefined &&
                      rawEdit.trim() !== "" &&
                      Number.isFinite(Number(rawEdit)) &&
                      Number(rawEdit) !== Number(parameter.value);
                    return (
                      <tr key={parameter.key} className={isDirty ? "is-dirty" : ""}>
                        <td>
                          <span className="config-param">
                            <span className="config-param-name">{parameterName(parameter.key)}</span>
                            <span className="config-param-key mono" title={parameter.key}>{parameter.key}</span>
                          </span>
                        </td>
                        <td>{parameter.unit}</td>
                        <td className="numeric">
                          {formatDecimal(parameter.minimum)} … {formatDecimal(parameter.maximum)}
                        </td>
                        <td className="numeric">{formatDecimal(parameter.value)}</td>
                        <td>
                          <input
                            aria-label={`Nuevo valor de ${parameter.key}`}
                            type="number"
                            step="any"
                            disabled={disabled}
                            value={rawEdit ?? formatDecimal(parameter.value)}
                            onChange={(event) =>
                              setEdits((current) => ({ ...current, [parameter.key]: event.target.value }))
                            }
                          />
                        </td>
                      </tr>
                    );
                  })}
                </tbody>
              </table>
            </div>
          </section>
        ))}
      </div>
      <div className="config-change">
        <h3><Icon name="file" size={15} /> Solicitud de cambio</h3>
        <div className="config-form">
          <label>
            Motivo
            <input value={reason} onChange={(event) => setReason(event.target.value)} />
          </label>
          <label>
            Autorización
            <input
              value={authorizationId}
              onChange={(event) => setAuthorizationId(event.target.value)}
            />
          </label>
          <label className="inline">
            <input
              type="checkbox"
              checked={operational}
              onChange={(event) => setOperational(event.target.checked)}
            />
            Autorización operativa C3
          </label>
          <button type="button" onClick={submit} disabled={!canEdit || busy || configuration.degraded}>
            Validar y aplicar
          </button>
          <p className="muted config-hint">
            La criticidad, el rol, el estado y la auditoría se aplican en el núcleo.
          </p>
          {message ? <p className="form-message">{message}</p> : null}
        </div>
      </div>
    </section>
  );
}

function auditTone(result: string): Tone {
  const normalized = result.toLowerCase();
  if (normalized.includes("reject") || normalized.includes("error") || normalized.includes("fail")) return "critical";
  if (normalized.includes("accept") || normalized.includes("apply") || normalized.includes("ok") || normalized.includes("success")) return "good";
  return "neutral";
}

export function AuditPanel({
  audit,
  access,
  role,
}: {
  audit: AuditRecord[];
  access: AccessEntry[];
  role: string;
}) {
  return (
    <section className="audit-layout">
      <article className="panel">
        <header className="panel-header">
          <div>
            <h2><Icon name="shield" /> Auditoría de configuración</h2>
            <p className="muted">Cadena append-only de cambios y rechazos de configuración.</p>
          </div>
          <Badge tone="neutral">{audit.length} registros</Badge>
        </header>
        {audit.length === 0 ? (
          <EmptyState
            message="Sin registros de auditoría"
            detail="No se han registrado cambios de configuración."
            icon="shield"
          />
        ) : (
          <div className="table-wrap">
            <table className="data-table">
              <thead>
                <tr>
                  <th>Secuencia</th>
                  <th>Hora</th>
                  <th>Actor</th>
                  <th>Rol</th>
                  <th>Parámetro</th>
                  <th>Criticidad</th>
                  <th>Resultado</th>
                  <th>Motivo</th>
                </tr>
              </thead>
              <tbody>
                {audit.map((record) => (
                  <tr key={record.sequence}>
                    <td className="numeric">{record.sequence}</td>
                    <td>{timeLabel(record.timestamp_ns)}</td>
                    <td>{record.actor}</td>
                    <td>{record.role}</td>
                    <td className="mono">{record.parameter}</td>
                    <td>{record.criticality}</td>
                    <td><Badge tone={auditTone(record.result)}>{record.result}</Badge></td>
                    <td>{record.reason}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}
      </article>
      <article className="panel">
        <header className="panel-header">
          <div>
            <h2><Icon name="users" /> Accesos</h2>
            <p className="muted">Inicios y cierres de sesión registrados por la API.</p>
          </div>
          {role === "admin" && access.length ? <Badge tone="neutral">{access.length} eventos</Badge> : null}
        </header>
        {role !== "admin" ? (
          <EmptyState message="Disponible para Administrador técnico" icon="lock" />
        ) : access.length === 0 ? (
          <EmptyState message="Sin accesos registrados" icon="users" />
        ) : (
          <div className="table-wrap access-table-wrap">
            <table className="data-table access-table">
              <thead>
                <tr>
                  <th>Hora</th>
                  <th>Usuario</th>
                  <th>Acción</th>
                  <th>Resultado</th>
                  <th>Correlación</th>
                </tr>
              </thead>
              <tbody>
                {access.slice(0, 100).map((entry, index) => (
                  <tr key={`${entry.timestamp}-${index}`}>
                    <td>{formatTimeMs(entry.timestamp * 1000)}</td>
                    <td>{entry.username}</td>
                    <td>{entry.action}</td>
                    <td>{entry.result}</td>
                    <td className="mono ellipsis" title={entry.correlation_id}>{entry.correlation_id}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}
      </article>
    </section>
  );
}

export function EventsPanel({ events }: { events: EventRecord[] }) {
  const counts = events.reduce<Record<string, number>>((acc, event) => {
    const key = event.severity || "info";
    acc[key] = (acc[key] ?? 0) + 1;
    return acc;
  }, {});
  return (
    <section className="panel">
      <header className="panel-header">
        <div>
          <h2><Icon name="list" /> Eventos y fallas</h2>
          <p className="muted">Registro cronológico de transiciones, fallas y condiciones del banco.</p>
        </div>
        <div className="panel-summary">
          {Object.entries(counts).map(([severity, count]) => (
            <Badge key={severity} tone={toneForSeverity(severity)}>{count} {severity}</Badge>
          ))}
          <Badge tone="neutral">{events.length} total</Badge>
        </div>
      </header>
      {events.length === 0 ? (
        <EmptyState
          message="Sin eventos registrados"
          detail="Aún no se han registrado transiciones ni fallas del sistema."
          icon="list"
        />
      ) : (
        <div className="table-wrap">
          <table className="data-table">
            <thead>
              <tr>
                <th>ID</th>
                <th>Hora</th>
                <th>Tipo</th>
                <th>Severidad</th>
                <th>Código</th>
                <th>Causa</th>
                <th>Contexto</th>
                <th>Correlación</th>
              </tr>
            </thead>
            <tbody>
              {events.slice(-150).reverse().map((event) => (
                <tr key={event.id}>
                  <td className="numeric">{event.id}</td>
                  <td>{timeLabel(event.timestamp_ns)}</td>
                  <td>{event.type}</td>
                  <td>
                    <Badge tone={toneForSeverity(event.severity)}>{event.severity}</Badge>
                  </td>
                  <td className="mono">{event.code}</td>
                  <td>{event.cause}</td>
                  <td className="mono ellipsis" title={event.context}>{event.context}</td>
                  <td className="mono">{event.correlation}</td>
                </tr>
              ))}
            </tbody>
          </table>
        </div>
      )}
    </section>
  );
}

export function UsersPanel({
  users,
  onCreate,
  onDeactivate,
  busy,
}: {
  users: User[];
  onCreate: (username: string, role: string, password: string) => Promise<void>;
  onDeactivate: (username: string) => Promise<void>;
  busy: boolean;
}) {
  const [username, setUsername] = useState("");
  const [role, setRole] = useState("operator");
  const [password, setPassword] = useState("");
  const [message, setMessage] = useState("");
  const activeCount = users.filter((user) => user.active).length;
  return (
    <section className="users-layout">
      <article className="panel">
        <header className="panel-header">
          <div>
            <h2><Icon name="users" /> Gestión de usuarios</h2>
            <p className="muted">Cuentas locales y roles de acceso a la API.</p>
          </div>
          <Badge tone="neutral">{activeCount} activos · {users.length} total</Badge>
        </header>
        {users.length === 0 ? (
          <EmptyState message="Sin usuarios" detail="Cree una cuenta para habilitar el acceso." icon="users" />
        ) : (
          <div className="table-wrap">
            <table className="data-table">
              <thead>
                <tr>
                  <th>Usuario</th>
                  <th>Rol</th>
                  <th>Estado</th>
                  <th>Acción</th>
                </tr>
              </thead>
              <tbody>
                {users.map((user) => (
                  <tr key={user.username}>
                    <td><strong>{user.username}</strong></td>
                    <td>{user.role_label}</td>
                    <td>
                      <Badge tone={user.active ? "good" : "neutral"}>
                        {user.active ? "activo" : "inactivo"}
                      </Badge>
                    </td>
                    <td>
                      <button
                        type="button"
                        className="ghost"
                        disabled={busy || !user.active}
                        onClick={() => onDeactivate(user.username)}
                      >
                        Desactivar
                      </button>
                    </td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}
      </article>
      <article className="panel users-create">
        <h2><Icon name="users" /> Nuevo usuario</h2>
        <div className="config-form">
          <label>
            Usuario
            <input value={username} onChange={(event) => setUsername(event.target.value)} autoComplete="off" />
          </label>
          <label>
            Rol
            <select value={role} onChange={(event) => setRole(event.target.value)}>
              <option value="operator">Operador</option>
              <option value="technician">Técnico</option>
              <option value="admin">Administrador técnico</option>
            </select>
          </label>
          <label>
            Contraseña
            <input
              type="password"
              value={password}
              onChange={(event) => setPassword(event.target.value)}
              autoComplete="new-password"
            />
          </label>
          <button
            type="button"
            disabled={busy}
            onClick={async () => {
              try {
                await onCreate(username, role, password);
                setUsername("");
                setPassword("");
                setMessage("Usuario creado.");
              } catch (error) {
                setMessage(error instanceof Error ? error.message : "Error al crear usuario");
              }
            }}
          >
            Crear usuario
          </button>
          <p className="muted config-hint">La contraseña debe contener al menos 8 caracteres.</p>
          {message ? <p className="form-message">{message}</p> : null}
        </div>
      </article>
    </section>
  );
}

export function FamilyPanel() {
  const [catalog, setCatalog] = useState<FamilyCatalogEntry[]>([]);
  const [family, setFamily] = useState<FamilySnapshot | null>(null);
  const [selection, setSelection] = useState("dc:pmdc");
  const [reference, setReference] = useState("500");
  const [reason, setReason] = useState("Selección de variante");
  const [authorization, setAuthorization] = useState("AUTH-FAMILY");
  const [error, setError] = useState("");

  const refresh = useCallback(async () => {
    try {
      setFamily(await api.family());
      setError("");
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Error de banco");
    }
  }, []);

  useEffect(() => {
    let active = true;
    api
      .families()
      .then((entries) => {
        if (active) setCatalog(entries);
      })
      .catch((failure) => {
        if (active) setError(failure instanceof Error ? failure.message : "Error de catálogo");
      });
    refresh();
    return () => {
      active = false;
    };
  }, [refresh]);

  const run = async (action: () => Promise<FamilySnapshot>) => {
    try {
      setFamily(await action());
      setError("");
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Error de comando");
    }
  };

  const parsedReference = parseFiniteInput(reference, { min: -3000, max: 3000 });
  const referenceIssue = reference.trim() === ""
    ? "Indique una referencia en rpm."
    : parsedReference === null
      ? "La referencia debe ser un número finito entre -3000 y 3000 rpm."
      : "";

  const send = async (type: string) => {
    if (type === "start" && parsedReference === null) {
      setError(referenceIssue);
      return;
    }
    try {
      const result = await api.familyCommand(
        type,
        type === "start" && parsedReference !== null ? parsedReference : 0,
      );
      await refresh();
      if (result && result.accepted === false) {
        setError(`Orden rechazada: ${result.reason || "sin detalle"}`);
      } else {
        setError("");
      }
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Error de comando");
    }
  };

  return (
    <section className="family-layout">
      <section className="panel">
        <header className="panel-header">
          <div>
            <h2><Icon name="layers" /> Banco multifamilia virtual</h2>
            <p className="muted">
              Siete familias y dieciséis variantes sobre planta y etapa de potencia simuladas.
              Ninguna lectura de este panel sustituye una validación física.
            </p>
          </div>
          {family ? <Badge tone={family.protection_latched || family.family_latched ? "critical" : family.valid ? "good" : "warning"}>{family.protection_latched ? "protección enclavada" : family.valid ? "lectura válida" : "lectura inválida"}</Badge> : null}
        </header>
        {error ? <Banner tone="warning" title="Banco multifamilia" detail={error} /> : null}
        <div className="control-row family-controls">
          <label>
            Variante
            <select
              value={selection}
              onChange={async (event) => {
                const value = event.target.value;
                setSelection(value);
                const [familyName, variant] = value.split(":");
                await run(() =>
                  api.selectFamily(familyName, variant, reason, authorization),
                );
              }}
            >
              {catalog.map((entry) => (
                <option key={`${entry.family}:${entry.variant}`} value={`${entry.family}:${entry.variant}`}>
                  {entry.label}
                </option>
              ))}
            </select>
          </label>
          <label>
            Referencia (rpm)
            <span className="field-row">
              <input
                value={reference}
                onChange={(event) => setReference(event.target.value)}
                inputMode="decimal"
                aria-invalid={referenceIssue ? true : undefined}
              />
              <span className="unit">rpm</span>
            </span>
            {referenceIssue ? <small className="muted" role="alert">{referenceIssue}</small> : null}
          </label>
          <label>
            Motivo
            <input value={reason} onChange={(event) => setReason(event.target.value)} />
          </label>
          <label>
            Autorización
            <input
              value={authorization}
              onChange={(event) => setAuthorization(event.target.value)}
            />
          </label>
        </div>
        {family ? (
          <>
            <div className="command-groups">
              <div className="command-group">
                <span className="command-group-title"><Icon name="power" size={14} /> Control</span>
                <div className="command-buttons">
                  <button type="button" className="command-button is-enable" onClick={() => send("enable")}>Habilitar</button>
                  <button
                    type="button"
                    className="command-button is-start"
                    disabled={parsedReference === null}
                    onClick={() => send("start")}
                  >Arrancar</button>
                  <button type="button" className="danger command-button" onClick={() => send("stop")}>Parar</button>
                  <button type="button" className="ghost command-button" onClick={() => send("reset")}>Restablecer</button>
                </div>
              </div>
              <div className="command-group">
                <span className="command-group-title"><Icon name="activity" size={14} /> Simulación</span>
                <div className="command-buttons">
                  <button type="button" className="ghost" onClick={() => run(() => api.familyAdvance(500))}>
                    Avanzar 500 ms
                  </button>
                  <button
                    type="button"
                    className="ghost"
                    onClick={() => run(() => api.familyFault("phase_loss", !family.family_latched))}
                  >
                    Alternar pérdida de fase
                  </button>
                </div>
              </div>
            </div>
            <div className="measurement-grid">
              <article className="measurement-card is-primary">
                <div className="measurement-head"><span className="measurement-icon"><Icon name="gauge" size={15} /></span><span className="measurement-label">Estado</span></div>
                <div className="measurement-value">{family.state}</div>
                <div className="measurement-status status-neutral">{family.mode}</div>
              </article>
              <article className="measurement-card is-primary">
                <div className="measurement-head"><span className="measurement-icon"><Icon name="gauge" size={15} /></span><span className="measurement-label">Velocidad</span></div>
                <div className="measurement-value">
                  {family.speed_rpm.toFixed(1)}
                  <span className="measurement-unit">rpm</span>
                </div>
                <div className={`measurement-status status-${family.valid ? "valid" : "invalid"}`}>{family.valid ? "válida" : "inválida"}</div>
              </article>
              <article className="measurement-card">
                <div className="measurement-head"><span className="measurement-icon"><Icon name="bolt" size={15} /></span><span className="measurement-label">Corriente</span></div>
                <div className="measurement-value">
                  {family.current_a.toFixed(2)}
                  <span className="measurement-unit">A</span>
                </div>
                <div className="measurement-status status-neutral">{family.phase_count} fases · máx {formatDecimal(family.maximum_current_a)} A</div>
              </article>
              <article className="measurement-card">
                <div className="measurement-head"><span className="measurement-icon"><Icon name="bolt" size={15} /></span><span className="measurement-label">Bus DC</span></div>
                <div className="measurement-value">
                  {family.bus_voltage_v.toFixed(1)}
                  <span className="measurement-unit">V</span>
                </div>
                <div className="measurement-status status-neutral">{family.label}</div>
              </article>
            </div>
            <dl className="detail-grid family-details">
              <div><dt>Referencia</dt><dd>{formatDecimal(family.reference_rpm)} rpm</dd></div>
              <div><dt>Par de referencia</dt><dd>{formatDecimal(family.torque_reference_nm, 4)} N·m</dd></div>
              <div><dt>Posición</dt><dd>{formatDecimal(family.position_rad, 4)} rad</dd></div>
              <div><dt>Temperatura motor</dt><dd>{formatDecimal(family.motor_temperature_c, 4)} °C</dd></div>
              <div><dt>Corrientes d/q</dt><dd>{formatDecimal(family.d_current_a, 4)} / {formatDecimal(family.q_current_a, 4)} A</dd></div>
              <div><dt>Excitación</dt><dd>{formatDecimal(family.field_current_a, 4)} A</dd></div>
            </dl>
            <p className="muted family-protection">
              Protección: {family.protection_latched ? "enclavada" : "sin enclavamiento"} ·
              Guarda de familia: {family.family_latched ? family.family_fault : "sin falla"}
            </p>
          </>
        ) : (
          <EmptyState message="Sin banco seleccionado: seleccione una variante para comenzar." icon="layers" />
        )}
      </section>
    </section>
  );
}
