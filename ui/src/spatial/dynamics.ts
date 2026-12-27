import { canonicalJson, digestOf } from "./contracts";
import type { SpatialDocument, SpatialSelection, SceneItem } from "./types";

export type MeasurementStatus = "valid" | "stale" | "invalid" | "unknown";

export type TelemetryValue = {
  functional_id?: string;
  spatial_id?: string;
  quantity: string;
  value: number | null;
  unit?: string;
  status?: MeasurementStatus;
  timestamp_ms?: number;
};

export type TelemetryFrame = {
  sequence: number;
  timestamp_ms: number;
  values: TelemetryValue[];
};

export type TelemetryReading = {
  spatial_id: string;
  quantity: string;
  value: number | null;
  unit: string;
  status: MeasurementStatus;
  stale_after_ms: number;
  received_ms: number | null;
  timestamp_ms: number | null;
  sequence: number;
};

export type SpatialAlarm = {
  alarm_id: string;
  source: string;
  state: "active" | "acknowledged" | "resolved";
  severity?: "info" | "warning" | "trip" | "critical";
  protection?: boolean;
};

/**
 * Adaptador de telemetría: mantiene valores fuera de la escena, descarta
 * frames fuera de secuencia, aplica frescura y produce parches por entidad.
 */
export class SpatialTelemetryAdapter {
  private readonly bindings: Array<{ spatial_id: string; functional_id: string | null; quantity: string; unit: string; stale_after_ms: number }>;
  private readonly readings = new Map<string, TelemetryReading>();
  private readonly alarmsBySpatial = new Map<string, SpatialAlarm[]>();
  private lastSequence = -1;
  private frameCount = 0;
  private rejectedFrames = 0;

  constructor(document: SpatialDocument) {
    const functional = new Map(document.bindings.equipment.map((entry) => [entry.spatial_id, entry.functional_id]));
    this.bindings = document.bindings.telemetry.map((binding) => ({
      spatial_id: binding.spatial_id,
      functional_id: functional.get(binding.spatial_id) || null,
      quantity: binding.quantity,
      unit: binding.unit,
      stale_after_ms: binding.stale_after_ms,
    }));
  }

  get bindingsCount(): number { return this.bindings.length; }
  get stats() { return { frames: this.frameCount, rejected: this.rejectedFrames, last_sequence: this.lastSequence }; }

  ingest(frame: TelemetryFrame, now = Date.now()): string[] {
    if (!Number.isFinite(frame.sequence) || frame.sequence <= this.lastSequence) {
      this.rejectedFrames += 1;
      return [];
    }
    this.lastSequence = frame.sequence;
    this.frameCount += 1;
    const changed = new Set<string>();
    for (const value of frame.values) {
      const spatialId = value.spatial_id
        || this.bindings.find((binding) => binding.functional_id === value.functional_id && binding.quantity === value.quantity)?.spatial_id;
      if (!spatialId) continue;
      const binding = this.bindings.find((entry) => entry.spatial_id === spatialId && entry.quantity === value.quantity);
      if (!binding) continue;
      const status: MeasurementStatus = value.status || (value.value === null || value.value === undefined ? "unknown" : "valid");
      this.readings.set(`${spatialId}/${value.quantity}`, {
        spatial_id: spatialId,
        quantity: value.quantity,
        value: typeof value.value === "number" && Number.isFinite(value.value) ? value.value : null,
        unit: value.unit || binding.unit,
        status,
        stale_after_ms: binding.stale_after_ms,
        received_ms: now,
        timestamp_ms: value.timestamp_ms ?? frame.timestamp_ms,
        sequence: frame.sequence,
      });
      changed.add(spatialId);
    }
    return [...changed];
  }

  /** Marca como obsoletos los valores cuya edad supera `stale_after_ms`. */
  refresh(now = Date.now()): string[] {
    const changed = new Set<string>();
    for (const reading of this.readings.values()) {
      if (reading.received_ms === null || reading.status !== "valid") continue;
      if (now - reading.received_ms > reading.stale_after_ms) {
        reading.status = "stale";
        changed.add(reading.spatial_id);
      }
    }
    return [...changed];
  }

  setAlarms(alarms: SpatialAlarm[]): string[] {
    this.alarmsBySpatial.clear();
    for (const alarm of alarms) {
      if (alarm.state === "resolved") continue;
      for (const binding of this.bindings) {
        if (binding.spatial_id === alarm.source || binding.functional_id === alarm.source) {
          const list = this.alarmsBySpatial.get(binding.spatial_id) || [];
          list.push(alarm);
          this.alarmsBySpatial.set(binding.spatial_id, list);
        }
      }
    }
    return [...this.alarmsBySpatial.keys()];
  }

  get(spatialId: string, quantity?: string, now = Date.now()): TelemetryReading | TelemetryReading[] | null {
    this.refresh(now);
    const readingFor = (binding: { spatial_id: string; quantity: string; unit: string; stale_after_ms: number }): TelemetryReading => {
      return this.readings.get(`${binding.spatial_id}/${binding.quantity}`) || {
        spatial_id: binding.spatial_id, quantity: binding.quantity, value: null, unit: binding.unit,
        status: "unknown", stale_after_ms: binding.stale_after_ms, received_ms: null, timestamp_ms: null, sequence: -1,
      };
    };
    if (quantity) {
      const binding = this.bindings.find((entry) => entry.spatial_id === spatialId && entry.quantity === quantity);
      return binding ? readingFor(binding) : null;
    }
    return this.bindings.filter((binding) => binding.spatial_id === spatialId).map(readingFor);
  }

  snapshot(now = Date.now()): TelemetryReading[] {
    this.refresh(now);
    return this.bindings.map((binding) => {
      const reading = this.readings.get(`${binding.spatial_id}/${binding.quantity}`);
      if (reading) return { ...reading };
      return {
        spatial_id: binding.spatial_id,
        quantity: binding.quantity,
        value: null,
        unit: binding.unit,
        status: "unknown" as const,
        stale_after_ms: binding.stale_after_ms,
        received_ms: null,
        timestamp_ms: null,
        sequence: -1,
      };
    });
  }

  visualStatus(spatialId: string, now = Date.now()): string {
    const alarms = this.alarmsBySpatial.get(spatialId) || [];
    if (alarms.length) return "alarm";
    const readings = this.snapshot(now).filter((entry) => entry.spatial_id === spatialId);
    if (!readings.length) return "unknown";
    if (readings.some((entry) => entry.status === "invalid")) return "alarm";
    if (readings.some((entry) => entry.status === "stale")) return "warn";
    if (readings.some((entry) => entry.status === "valid")) return "ok";
    return "unknown";
  }

  dynamicLabel(spatialId: string, now = Date.now()): string {
    const readings = this.snapshot(now).filter((entry) => entry.spatial_id === spatialId);
    if (!readings.length) return "";
    const first = readings[0];
    if (first.status === "unknown" || first.value === null) return "— sin datos";
    if (first.status === "stale") return `obsoleto · ${formatReadingValue(first)}`;
    if (first.status === "invalid") return `inválido · —`;
    return formatReadingValue(first);
  }

  patches(now = Date.now()): Array<{ id: string; patch: Partial<SceneItem> }> {
    this.refresh(now);
    const grouped = new Map<string, TelemetryReading[]>();
    for (const binding of this.bindings) {
      const reading = this.readings.get(`${binding.spatial_id}/${binding.quantity}`) || {
        spatial_id: binding.spatial_id, quantity: binding.quantity, value: null, unit: binding.unit,
        status: "unknown" as const, stale_after_ms: binding.stale_after_ms, received_ms: null, timestamp_ms: null, sequence: -1,
      };
      const list = grouped.get(binding.spatial_id) || [];
      list.push(reading);
      grouped.set(binding.spatial_id, list);
    }
    return [...grouped.entries()].map(([id, readings]) => {
      const alarms = this.alarmsBySpatial.get(id) || [];
      let status = "unknown";
      if (alarms.length) status = "alarm";
      else if (readings.some((entry) => entry.status === "invalid")) status = "alarm";
      else if (readings.some((entry) => entry.status === "stale")) status = "warn";
      else if (readings.some((entry) => entry.status === "valid")) status = "ok";
      const first = readings[0];
      const label = first.status === "unknown" || first.value === null ? "— sin datos"
        : first.status === "stale" ? `obsoleto · ${formatReadingValue(first)}`
        : first.status === "invalid" ? "inválido · —" : formatReadingValue(first);
      return { id, patch: { status, dynamic_label: label, dynamic_state: status } };
    });
  }

  alarmList(): SpatialAlarm[] {
    return [...this.alarmsBySpatial.values()].flat();
  }
}

/** Formato discreto y uniforme de una lectura; no altera el valor almacenado. */
export function formatReadingValue(reading: TelemetryReading): string {
  if (reading.value === null) return "—";
  const rounded = Math.abs(reading.value) >= 100 ? Math.round(reading.value) : Math.round(reading.value * 10) / 10;
  const unit = reading.unit && reading.unit !== "1" ? ` ${reading.unit}` : "";
  return `${rounded}${unit}`.trim();
}

export type CommandRole = "operator" | "technician" | "admin" | "none";
export type CommandIntent = {
  spatial_id: string;
  functional_id: string;
  command: string;
  surface: string;
  reference?: number;
  correlation: string;
  requested_at: string;
};

export class CommandRejected extends Error {
  code: string;
  constructor(code: string, message: string) {
    super(message);
    this.code = code;
    this.name = "CommandRejected";
  }
}

export function buildCommandIntent(
  document: SpatialDocument,
  selection: SpatialSelection,
  command: string,
  mode: "view" | "operate" | "edit" | "simulate",
  role: CommandRole,
  options: { reference?: number; correlation?: string; now?: string } = {},
): CommandIntent {
  if (mode === "edit") throw new CommandRejected("SPATIAL_COMMAND_EDIT", "Los mandos están deshabilitados en modo edición.");
  if (mode === "view") throw new CommandRejected("SPATIAL_COMMAND_VIEW", "Los mandos requieren modo operación o simulación.");
  if (role === "none") throw new CommandRejected("SPATIAL_COMMAND_ROLE", "Se requiere un rol autorizado.");
  const binding = document.bindings.equipment.find((entry) => entry.spatial_id === selection.item_id);
  if (!binding) throw new CommandRejected("SPATIAL_COMMAND_BINDING", "El elemento no tiene vínculo funcional.");
  const control = document.bindings.controls.find((entry) => entry.spatial_id === selection.item_id);
  if (!control || !control.commands.includes(command)) {
    throw new CommandRejected("SPATIAL_COMMAND_SURFACE", `El comando '${command}' no está declarado para el equipo.`);
  }
  return {
    spatial_id: selection.item_id,
    functional_id: binding.functional_id,
    command,
    surface: control.surface,
    reference: options.reference,
    correlation: options.correlation || `spatial-${selection.item_id}-${command}-${Date.now()}`,
    requested_at: options.now || new Date().toISOString(),
  };
}

export type CommandStage = "requested" | "validated" | "accepted" | "executed" | "verified" | "rejected";

export type CommandExecution = {
  intent: CommandIntent;
  accepted: boolean;
  reason: string;
  stages: CommandStage[];
};

/**
 * Envía la intención por la API existente. No reintenta, no simula éxito y
 * no conoce el núcleo: el host inyecta la llamada autorizada.
 */
export async function executeCommandIntent(
  intent: CommandIntent,
  execute: (type: string, reference: number) => Promise<{ accepted: boolean; reason: string; state?: string }>,
): Promise<CommandExecution> {
  const stages: CommandStage[] = ["requested"];
  try {
    const result = await execute(intent.command, intent.reference ?? 0);
    stages.push("validated");
    if (!result.accepted) {
      stages.push("rejected");
      return { intent, accepted: false, reason: result.reason || "Orden rechazada.", stages };
    }
    stages.push("accepted");
    return { intent, accepted: true, reason: result.reason || "", stages: [...stages, "executed", "verified"] };
  } catch (error) {
    stages.push("rejected");
    return { intent, accepted: false, reason: error instanceof Error ? error.message : "Comunicación no disponible.", stages };
  }
}

export type ScenarioDefinition = {
  scenario_id: string;
  scene_id: string;
  scene_revision: number;
  scene_digest: string;
  seed: number;
  time_base_ns: number;
  parameters: Record<string, number | string | boolean>;
};

export type ScenarioRun = ScenarioDefinition & { run_digest: string };

export function scenarioDigest(scenario: ScenarioDefinition): string {
  return digestOf(canonicalJson(scenario));
}

export function createScenarioRun(scenario: ScenarioDefinition): ScenarioRun {
  return { ...scenario, run_digest: scenarioDigest(scenario) };
}

export function isReproducible(left: ScenarioRun, right: ScenarioRun): boolean {
  return left.run_digest === right.run_digest
    && left.seed === right.seed
    && left.time_base_ns === right.time_base_ns
    && left.scene_digest === right.scene_digest
    && left.scene_revision === right.scene_revision;
}

export type AxisRepresentation = {
  axis_id: string;
  group_id: string | null;
  motor_spatial_id: string | null;
  drive_spatial_id: string | null;
  load_spatial_id: string | null;
};

export type ArchitectureRepresentation = {
  architecture: "A" | "B" | "C" | "unknown";
  controllers: string[];
  communication_links: number;
  mechanical_links: number;
  axes: AxisRepresentation[];
};

/**
 * Deriva una representación de solo lectura de ejes y arquitectura a partir
 * de los vínculos existentes. No crea lógica de control ni de plataforma.
 */
export function representPlant(document: SpatialDocument): ArchitectureRepresentation {
  const roleOf = new Map(document.bindings.equipment.map((entry) => [entry.spatial_id, entry.role]));
  const controllers = document.bindings.equipment
    .filter((entry) => entry.role === "controller")
    .map((entry) => entry.spatial_id);
  const controllerKinds = controllers
    .map((id) => document.placements.find((placement) => placement.placement_id === id)?.symbol_id || "")
    .join(" ");
  const architecture: ArchitectureRepresentation["architecture"] = /esp32/.test(controllerKinds) && /s7|plc/.test(controllerKinds)
    ? "C" : /esp32/.test(controllerKinds) ? "A" : /s7|plc/.test(controllerKinds) ? "B" : "unknown";
  const mechanical = document.routes.filter((route) => route.domain === "mechanical");
  const communication = document.routes.filter((route) => route.domain === "communication");
  const axes: AxisRepresentation[] = [];
  for (const route of mechanical) {
    if (route.from.kind !== "port" || route.to.kind !== "port") continue;
    const fromRole = roleOf.get(route.from.placement_id);
    const toRole = roleOf.get(route.to.placement_id);
    const motor = fromRole === "motor" ? route.from.placement_id : toRole === "motor" ? route.to.placement_id : null;
    const load = fromRole === "load" ? route.from.placement_id : toRole === "load" ? route.to.placement_id : null;
    if (!motor && !load) continue;
    const drive = document.bindings.equipment.find((entry) => entry.role === "drive")?.spatial_id || null;
    axes.push({ axis_id: route.functional_connection_ref || route.route_id, group_id: null, motor_spatial_id: motor, drive_spatial_id: drive, load_spatial_id: load });
  }
  return { architecture, controllers, communication_links: communication.length, mechanical_links: mechanical.length, axes };
}

/** Construye un frame de telemetría desde el snapshot existente de la API. */
export function frameFromState(
  state: {
    time_ns?: number;
    speed_rpm?: number;
    current_a?: number;
    bus_voltage_v?: number;
    motor_temperature_c?: number;
    power_temperature_c?: number;
    measurements?: Record<string, { status?: string }>;
  },
  functionalId: string,
  sequence: number,
  now = Date.now(),
): TelemetryFrame {
  const status = (key: string): MeasurementStatus => {
    const value = state.measurements?.[key]?.status;
    if (value === "valid" || value === "stale" || value === "invalid") return value;
    return "unknown";
  };
  const values: TelemetryValue[] = [];
  const add = (quantity: string, value: number | undefined, unit: string, key: string) => {
    if (value === undefined) return;
    values.push({ functional_id: functionalId, quantity, value: Number.isFinite(value) ? value : null, unit, status: status(key), timestamp_ms: Math.round((state.time_ns || now * 1e6) / 1e6) });
  };
  add("speed_rpm", state.speed_rpm, "rpm", "speed");
  add("current_a", state.current_a, "A", "current");
  add("bus_voltage_v", state.bus_voltage_v, "V", "bus_voltage");
  add("motor_temperature_c", state.motor_temperature_c, "°C", "motor_temperature");
  add("power_temperature_c", state.power_temperature_c, "°C", "power_temperature");
  return { sequence, timestamp_ms: Math.round((state.time_ns || now * 1e6) / 1e6), values };
}
