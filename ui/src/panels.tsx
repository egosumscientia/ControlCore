import { useCallback, useEffect, useMemo, useState } from "react";
import {
  Badge,
  Banner,
  CommandStages,
  EmptyState,
  MeasurementCard,
  Sparkline,
  toneForSeverity,
  type TrendPoint,
} from "./components";
import { api } from "./api";
import { formatMeasurement, stateTone, timeLabel } from "./format";
import type {
  AccessEntry,
  Alarm,
  AuditRecord,
  CommandResult,
  ConfigurationView,
  EventRecord,
  Measurement,
  StateSnapshot,
  User,
} from "./types";

export function SupervisionPanel({
  state,
  alarms,
}: {
  state: StateSnapshot;
  alarms: Alarm[];
}) {
  const activeAlarms = alarms.filter((alarm) => alarm.state !== "resolved");
  return (
    <section className="panel-grid">
      <article className="panel">
        <h2>Estado operativo</h2>
        <div className="state-row">
          <span className={`state-pill tone-${stateTone(state.state)}`}>{state.state}</span>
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
            <dd className="mono ellipsis">{state.configuration_hash || "—"}</dd>
          </div>
        </dl>
      </article>

      <article className="panel">
        <h2>Variables de proceso</h2>
        <div className="measurement-grid">
          <MeasurementCard label="Velocidad" measurement={state.measurements.speed} />
          <MeasurementCard label="Referencia" measurement={state.measurements.reference} />
          <MeasurementCard label="Corriente" measurement={state.measurements.current} />
          <MeasurementCard label="Tensión de bus" measurement={state.measurements.bus_voltage} />
          <MeasurementCard label="Temperatura motor" measurement={state.measurements.motor_temperature} />
          <MeasurementCard label="Temperatura potencia" measurement={state.measurements.power_temperature} />
        </div>
      </article>

      <article className="panel">
        <h2>Alarmas activas</h2>
        {activeAlarms.length === 0 ? (
          <EmptyState message="Sin alarmas activas" />
        ) : (
          <ul className="alarm-list compact">
            {activeAlarms.map((alarm) => (
              <li key={alarm.id}>
                <Badge tone={toneForSeverity(alarm.severity)}>{alarm.severity}</Badge>
                <span className="mono">{alarm.code}</span>
                <span className="muted">{alarm.state}</span>
              </li>
            ))}
          </ul>
        )}
      </article>
    </section>
  );
}

export function ControlPanel({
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
  const [reference, setReference] = useState(300);
  const canCommand = ["operator", "technician", "admin"].includes(role);
  const allowed: Record<string, boolean> = {
    enable: state.state === "READY",
    start: state.state === "ENABLED",
    stop: state.state === "ENABLED" || state.state === "RUNNING",
    disable: ["READY", "ENABLED", "RUNNING", "STOPPING"].includes(state.state),
    reset: state.state === "FAULT",
  };
  return (
    <section className="panel-grid two">
      <article className="panel">
        <h2>Órdenes de operación</h2>
        <p className="muted">
          La orden se envía al núcleo de control; la interfaz no valida ni ejecuta control por sí misma.
        </p>
        <div className="reference-row">
          <label htmlFor="reference">Referencia</label>
          <input
            id="reference"
            type="number"
            min={-3000}
            max={3000}
            step={10}
            value={reference}
            onChange={(event) => setReference(Number(event.target.value))}
          />
          <span>rpm</span>
          <button type="button" className="ghost" onClick={() => setReference(-reference)}>
            Invertir sentido
          </button>
        </div>
        <div className="command-buttons">
          {(["enable", "start", "stop", "disable", "reset"] as const).map((type) => (
            <button
              key={type}
              type="button"
              className={type === "stop" || type === "disable" ? "danger" : ""}
              disabled={!canCommand || busy || !allowed[type]}
              onClick={() => onCommand(type, type === "start" ? reference : 0)}
            >
              {type === "enable"
                ? "Habilitar"
                : type === "start"
                  ? "Arrancar"
                  : type === "stop"
                    ? "Parar"
                    : type === "disable"
                      ? "Deshabilitar"
                      : "Restablecer"}
            </button>
          ))}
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

      <article className="panel">
        <h2>Condiciones de habilitación</h2>
        <ul className="check-list">
          <Check label="Estado READY" ok={state.state === "READY"} />
          <Check label="Configuración válida" ok={state.configuration_valid} />
          <Check label="Sensores válidos" ok={state.supervision_valid} />
          <Check label="Protecciones sin falla" ok={state.protections_clear} />
          <Check label="Cadena verificada" ok={!state.latched && state.protections_clear} />
          <Check label="Potencia permitida" ok={state.enable_permitted} />
          <Check label="Sin discrepancia de parada" ok={!state.stop_not_confirmed} />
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
    </section>
  );
}

function Check({ label, ok }: { label: string; ok: boolean }) {
  return (
    <li>
      <span className={ok ? "check-ok" : "check-no"} aria-hidden="true">
        {ok ? "✓" : "✕"}
      </span>{" "}
      {label} <span className="muted">{ok ? "cumple" : "no cumple"}</span>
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

export function TrendsPanel({
  history,
  statuses,
}: {
  history: History;
  statuses: Record<string, Measurement["status"]>;
}) {
  return (
    <section className="panel-grid two">
      <article className="panel">
        <h2>Tendencias de proceso</h2>
        <Sparkline title="Velocidad" unit="rpm" points={history.speed} color="var(--series-1)" status={statuses.speed ?? "unknown"} />
        <Sparkline title="Corriente" unit="A" points={history.current} color="var(--series-2)" status={statuses.current ?? "unknown"} />
        <Sparkline title="Tensión de bus" unit="V" points={history.voltage} color="var(--series-3)" status={statuses.voltage ?? "unknown"} />
      </article>
      <article className="panel">
        <h2>Tendencias térmicas</h2>
        <Sparkline
          title="Temperatura motor"
          unit="°C"
          points={history.motorTemperature}
          color="var(--series-4)"
          status={statuses.motorTemperature ?? "unknown"}
        />
        <Sparkline
          title="Temperatura potencia"
          unit="°C"
          points={history.powerTemperature}
          color="var(--series-5)"
          status={statuses.powerTemperature ?? "unknown"}
        />
      </article>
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
  return (
    <section className="panel">
      <h2>Alarmas</h2>
      {alarms.length === 0 ? (
        <EmptyState message="Sin alarmas registradas" />
      ) : (
        <div className="table-wrap">
          <table>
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
                <tr key={alarm.id}>
                  <td className="mono">{alarm.id}</td>
                  <td>
                    <Badge tone={toneForSeverity(alarm.severity)}>{alarm.severity}</Badge>
                  </td>
                  <td className="mono">{alarm.code}</td>
                  <td>{alarm.source}</td>
                  <td>{alarm.state}</td>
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
      if (raw === undefined) continue;
      const value = Number(raw);
      if (Number.isFinite(value) && value !== Number(parameter.value)) {
        result[parameter.key] = value;
      }
    }
    return result;
  }, [configuration, edits]);

  if (!configuration) return <EmptyState message="Configuración no disponible" />;

  const submit = async () => {
    setMessage("");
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
      <h2>Configuración por criticidad</h2>
      {!configuration.repository_available || configuration.degraded ? (
        <Banner
          tone="warning"
          title="Persistencia central no disponible"
          detail="Los cambios de configuración están bloqueados; la operación validada continúa."
        />
      ) : null}
      <div className="config-meta">
        <span>Versión {configuration.version}</span>
        <span className="mono ellipsis">{configuration.hash}</span>
      </div>
      <div className="table-wrap">
        <table>
          <thead>
            <tr>
              <th>Parámetro</th>
              <th>Criticidad</th>
              <th>Unidad</th>
              <th>Rango</th>
              <th>Actual</th>
              <th>Nuevo</th>
            </tr>
          </thead>
          <tbody>
            {configuration.parameters.map((parameter) => {
              const requiresAdmin = parameter.criticality === "C1";
              const disabled =
                !canEdit ||
                configuration.degraded ||
                (requiresAdmin && role !== "admin");
              return (
                <tr key={parameter.key}>
                  <td className="mono">{parameter.key}</td>
                  <td>
                    <Badge tone={parameter.criticality === "C1" ? "critical" : parameter.criticality === "C2" ? "warning" : "info"}>
                      {parameter.criticality}
                    </Badge>
                  </td>
                  <td>{parameter.unit}</td>
                  <td>
                    {parameter.minimum} … {parameter.maximum}
                  </td>
                  <td>{parameter.value}</td>
                  <td>
                    <input
                      aria-label={`Nuevo valor de ${parameter.key}`}
                      type="number"
                      step="any"
                      disabled={disabled}
                      value={edits[parameter.key] ?? parameter.value}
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
        <p className="muted">
          La criticidad, el rol, el estado y la auditoría se aplican en el núcleo.
        </p>
        {message ? <p className="form-message">{message}</p> : null}
      </div>
    </section>
  );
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
    <section className="panel-grid two">
      <article className="panel">
        <h2>Auditoría de configuración</h2>
        {audit.length === 0 ? (
          <EmptyState message="Sin registros de auditoría" />
        ) : (
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Secuencia</th>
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
                    <td>{record.sequence}</td>
                    <td>{record.actor}</td>
                    <td>{record.role}</td>
                    <td className="mono">{record.parameter}</td>
                    <td>{record.criticality}</td>
                    <td>{record.result}</td>
                    <td>{record.reason}</td>
                  </tr>
                ))}
              </tbody>
            </table>
          </div>
        )}
      </article>
      <article className="panel">
        <h2>Accesos</h2>
        {role !== "admin" ? (
          <EmptyState message="Disponible para Administrador técnico" />
        ) : access.length === 0 ? (
          <EmptyState message="Sin accesos registrados" />
        ) : (
          <div className="table-wrap">
            <table>
              <thead>
                <tr>
                  <th>Usuario</th>
                  <th>Acción</th>
                  <th>Resultado</th>
                  <th>Correlación</th>
                </tr>
              </thead>
              <tbody>
                {access.slice(0, 100).map((entry, index) => (
                  <tr key={`${entry.timestamp}-${index}`}>
                    <td>{entry.username}</td>
                    <td>{entry.action}</td>
                    <td>{entry.result}</td>
                    <td className="mono">{entry.correlation_id}</td>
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
  return (
    <section className="panel">
      <h2>Eventos y fallas</h2>
      {events.length === 0 ? (
        <EmptyState message="Sin eventos registrados" />
      ) : (
        <div className="table-wrap">
          <table>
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
                  <td>{event.id}</td>
                  <td>{timeLabel(event.timestamp_ns)}</td>
                  <td>{event.type}</td>
                  <td>
                    <Badge tone={toneForSeverity(event.severity)}>{event.severity}</Badge>
                  </td>
                  <td className="mono">{event.code}</td>
                  <td>{event.cause}</td>
                  <td className="mono ellipsis">{event.context}</td>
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
  return (
    <section className="panel">
      <h2>Gestión de usuarios</h2>
      <div className="table-wrap">
        <table>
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
                <td>{user.username}</td>
                <td>{user.role_label}</td>
                <td>{user.active ? "activo" : "inactivo"}</td>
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
      <div className="config-form">
        <label>
          Usuario
          <input value={username} onChange={(event) => setUsername(event.target.value)} />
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
        {message ? <p className="form-message">{message}</p> : null}
      </div>
    </section>
  );
}

export function FamilyPanel() {
  const [catalog, setCatalog] = useState<import("./types").FamilyCatalogEntry[]>([]);
  const [family, setFamily] = useState<import("./types").FamilySnapshot | null>(null);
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

  const run = async (action: () => Promise<import("./types").FamilySnapshot>) => {
    try {
      setFamily(await action());
      setError("");
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Error de comando");
    }
  };

  const send = async (type: string) => {
    try {
      await api.familyCommand(
        type,
        type === "start" ? Number(reference) || 0 : 0,
      );
      await refresh();
      setError("");
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Error de comando");
    }
  };

  return (
    <section className="panel">
      <h2>Banco multifamilia B7/B8/B14–B16</h2>
      <p className="muted">
        Siete familias y dieciséis variantes sobre planta y etapa de potencia simuladas.
        Ninguna lectura de este panel sustituye una validación física.
      </p>
      {error ? <Banner tone="warning" title="Banco multifamilia" detail={error} /> : null}
      <div className="control-row">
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
          <input
            value={reference}
            onChange={(event) => setReference(event.target.value)}
            inputMode="decimal"
          />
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
          <div className="command-buttons">
            <button type="button" onClick={() => send("enable")}>Habilitar</button>
            <button type="button" onClick={() => send("start")}>Arrancar</button>
            <button type="button" onClick={() => send("stop")}>Parar</button>
            <button type="button" onClick={() => send("reset")}>Restablecer</button>
            <button type="button" onClick={() => run(() => api.familyAdvance(500))}>
              Avanzar 500 ms
            </button>
            <button
              type="button"
              onClick={() => run(() => api.familyFault("phase_loss", !family.family_latched))}
            >
              Alternar pérdida de fase
            </button>
          </div>
          <div className="measurement-grid">
            <article className="measurement-card">
              <div className="measurement-label">Estado</div>
              <div className="measurement-value">{family.state}</div>
              <div className="measurement-status">{family.mode}</div>
            </article>
            <article className="measurement-card">
              <div className="measurement-label">Velocidad</div>
              <div className="measurement-value">
                {family.speed_rpm.toFixed(1)}
                <span className="measurement-unit">rpm</span>
              </div>
              <div className="measurement-status">{family.valid ? "válida" : "inválida"}</div>
            </article>
            <article className="measurement-card">
              <div className="measurement-label">Corriente</div>
              <div className="measurement-value">
                {family.current_a.toFixed(2)}
                <span className="measurement-unit">A</span>
              </div>
              <div className="measurement-status">
                {family.phase_count} fases
              </div>
            </article>
            <article className="measurement-card">
              <div className="measurement-label">Bus DC</div>
              <div className="measurement-value">
                {family.bus_voltage_v.toFixed(1)}
                <span className="measurement-unit">V</span>
              </div>
              <div className="measurement-status">{family.label}</div>
            </article>
          </div>
          <p className="muted">
            Protección: {family.protection_latched ? "enclavada" : "sin enclavamiento"} ·
            Guarda de familia: {family.family_latched ? family.family_fault : "sin falla"}
          </p>
        </>
      ) : (
        <EmptyState message="Sin banco seleccionado: seleccione una variante para comenzar." />
      )}
    </section>
  );
}
