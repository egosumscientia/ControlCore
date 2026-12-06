import { INDUSTRIAL_CATALOG, portForConnection } from "../catalog";
import { sealSpatialDocument } from "../contracts";
import { buildScene } from "../scene-builder";
import type {
  PointMm,
  SpatialAnnotation,
  SpatialBindings,
  SpatialDocument,
  SpatialFrame,
  SpatialLayer,
  SpatialPlacement,
  SpatialRoute,
  SpatialScene,
  SymbolCatalog,
} from "../types";

export const demoCatalog: SymbolCatalog = INDUSTRIAL_CATALOG;

type Spec = {
  symbol_id: string;
  equipment_kind: string;
  family?: string;
  variant?: string;
  label: string;
  role: "motor" | "drive" | "supply" | "sensor" | "controller" | "load" | "protection" | "connectivity";
};

const MOTORS: Spec[] = [
  ["dc.pm", "DC PM", "dc", "pm"], ["dc.separately_excited", "DC excitada", "dc", "separately_excited"],
  ["dc.shunt", "DC shunt", "dc", "shunt"], ["dc.series", "DC serie", "dc", "series"],
  ["bldc.trapezoidal", "BLDC", "bldc", "trapezoidal"], ["pmsm.spm", "PMSM SPM", "pmsm", "spm"],
  ["pmsm.ipm", "PMSM IPM", "pmsm", "ipm"], ["induction.squirrel_cage", "Inducción jaula", "induction", "squirrel_cage"],
  ["induction.wound_rotor", "Inducción bobinado", "induction", "wound_rotor"],
  ["synchronous.salient", "Síncrono saliente", "synchronous", "salient"],
  ["synchronous.cylindrical", "Síncrono cilíndrico", "synchronous", "cylindrical"],
  ["stepper.pm", "Paso a paso PM", "stepper", "pm"], ["stepper.vr", "Paso a paso VR", "stepper", "vr"],
  ["stepper.hybrid", "Paso a paso híbrido", "stepper", "hybrid"], ["srm.analytic", "SRM analítico", "srm", "analytic"],
  ["srm.tabulated", "SRM tabulado", "srm", "tabulated"],
].map(([id, label, family, variant]) => ({
  symbol_id: `cc.motor.${id}`,
  equipment_kind: "motor",
  family,
  variant,
  label: label as string,
  role: "motor" as const,
}));

const DRIVES: Spec[] = [
  ["h_bridge_dc", "Puente H"], ["inverter_lv", "Inversor LV"], ["inverter_hv", "Inversor HV"],
  ["srm_bridge", "Puente SRM"], ["stepper", "Driver paso a paso"], ["servo", "Servo drive"], ["vfd", "Variador"],
].map(([id, label]) => ({ symbol_id: `cc.drive.${id}`, equipment_kind: "drive", label: label as string, role: "drive" as const }));

const SUPPLIES: Spec[] = [
  ["acdc_24", "Fuente 24 V"], ["acdc_48", "Fuente 48 V"], ["dc_bus", "Bus DC"], ["field", "Fuente de campo"],
  ["precharge", "Precarga"], ["brake_chopper", "Chopper"], ["transformer", "Transformador"],
].map(([id, label]) => ({ symbol_id: `cc.supply.${id}`, equipment_kind: "supply", label: label as string, role: "supply" as const }));

const SENSORS: Spec[] = [
  ["encoder_incremental", "Encoder"], ["resolver", "Resolver"], ["hall", "Hall"], ["current", "Corriente"],
  ["voltage", "Tensión"], ["pt1000", "Temperatura"], ["torque", "Par"],
].map(([id, label]) => ({ symbol_id: `cc.sensor.${id}`, equipment_kind: "sensor", label: label as string, role: "sensor" as const }));

const CONTROLLERS: Spec[] = [
  ["esp32_s3", "ESP32-S3"], ["s7_1200_g2", "PLC S7-1200 G2"], ["hybrid", "PLC+ESP32"], ["hil", "Adaptador HIL"],
].map(([id, label]) => ({ symbol_id: `cc.controller.${id}`, equipment_kind: "controller", label: label as string, role: "controller" as const }));

const LOADS: Spec[] = [
  ["inertial", "Carga inercial"], ["conveyor", "Transportador"], ["pump_fan", "Bomba"],
  ["dynamometer", "Dinamómetro"], ["linear_actuator", "Actuador lineal"], ["brake", "Freno"],
].map(([id, label]) => ({ symbol_id: `cc.load.${id}`, equipment_kind: "load", label: label as string, role: "load" as const }));

const PROTECTIONS: Spec[] = [
  ["fuse", "Fusible"], ["breaker", "Magnetotérmico"], ["contactor", "Contactor"],
  ["overload", "Relé térmico"], ["safety_relay", "Relé STO"],
].map(([id, label]) => ({ symbol_id: `cc.protection.${id}`, equipment_kind: "protection", label: label as string, role: "protection" as const }));

const CONNECTIVITY: Spec[] = [
  ["terminal", "Bornera"], ["junction", "Caja de unión"], ["tray", "Bandeja"],
].map(([id, label]) => ({ symbol_id: `cc.connectivity.${id}`, equipment_kind: "connectivity", label: label as string, role: "connectivity" as const }));

const ALL_SPECS = [...MOTORS, ...DRIVES, ...SUPPLIES, ...SENSORS, ...CONTROLLERS, ...LOADS, ...PROTECTIONS, ...CONNECTIVITY];
const STATUSES = ["ok", "ok", "ok", "warn", "alarm", "offline", "unknown"];

function layers(): SpatialLayer[] {
  return [
    { layer_id: "structure", name: "Estructura", kind: "structure", order: 10, visible: true, locked: false },
    { layer_id: "equipment", name: "Equipos", kind: "equipment", order: 20, visible: true, locked: false },
    { layer_id: "connection", name: "Conexiones", kind: "connection", order: 30, visible: true, locked: false },
    { layer_id: "annotation", name: "Anotaciones", kind: "annotation", order: 40, visible: true, locked: false },
    { layer_id: "overlay", name: "Estados", kind: "overlay", order: 50, visible: true, locked: false },
    { layer_id: "diagnostic", name: "Diagnóstico", kind: "diagnostic", order: 60, visible: true, locked: false },
  ];
}

function buildFrames(levels: number): SpatialFrame[] {
  const frames: SpatialFrame[] = [
    { frame_id: "site:demo", kind: "site", parent_id: null, name: "Instalación demo", origin_mm: { x: 0, y: 0 }, rotation_deg: 0 },
    { frame_id: "building:main", kind: "building", parent_id: "site:demo", name: "Edificio principal", origin_mm: { x: 0, y: 0 }, rotation_deg: 0 },
  ];
  for (let level = 1; level <= levels; level += 1) {
    const levelId = `level:${level}`;
    frames.push({
      frame_id: levelId,
      kind: "level",
      parent_id: "building:main",
      name: `Nivel ${level}`,
      origin_mm: { x: 0, y: (level - 1) * 20000 },
      rotation_deg: 0,
      extent_mm: { x: 0, y: 0, width: 24000, height: 16000 },
      elevation_mm: (level - 1) * 6000,
    });
    for (const suffix of ["A", "B"]) {
      frames.push({
        frame_id: `area:${level}${suffix}`,
        kind: "area",
        parent_id: levelId,
        name: `Área ${level}${suffix}`,
        origin_mm: suffix === "A" ? { x: 0, y: 0 } : { x: 12000, y: 0 },
        rotation_deg: 0,
        extent_mm: { x: 0, y: 0, width: 12000, height: 16000 },
      });
    }
  }
  return frames;
}

function worldOrigin(frameId: string, frames: SpatialFrame[]): PointMm {
  const byId = new Map(frames.map((frame) => [frame.frame_id, frame]));
  let origin = { x: 0, y: 0 };
  let frame = byId.get(frameId);
  while (frame) {
    origin = { x: origin.x + frame.origin_mm.x, y: origin.y + frame.origin_mm.y };
    frame = frame.parent_id ? byId.get(frame.parent_id) : undefined;
  }
  return origin;
}

export function createDemoDocument(options: { equipment?: number; routes?: number; levels?: number; title?: string } = {}): SpatialDocument {
  const equipmentCount = Math.max(12, options.equipment ?? 48);
  const routeCount = Math.max(8, options.routes ?? 36);
  const levels = Math.max(1, options.levels ?? 2);
  const frames = buildFrames(levels);
  const areas = frames.filter((frame) => frame.kind === "area");
  const placements: SpatialPlacement[] = [];
  const placementWorld = new Map<string, PointMm>();

  for (let index = 0; index < equipmentCount; index += 1) {
    const area = areas[index % areas.length];
    const spec = ALL_SPECS[index % ALL_SPECS.length];
    const slot = Math.floor(index / areas.length);
    const columns = Math.max(2, Math.ceil(Math.sqrt(Math.max(4, Math.ceil(equipmentCount / areas.length)))));
    const col = slot % columns;
    const row = Math.floor(slot / columns);
    const id = `eq-${String(index + 1).padStart(4, "0")}`;
    const anchor = { x: 900 + col * Math.floor(11000 / columns), y: 900 + row * Math.floor(14000 / Math.max(1, Math.ceil(Math.ceil(equipmentCount / areas.length) / columns))) };
    const status = STATUSES[index % STATUSES.length];
    placements.push({
      placement_id: id,
      frame_id: area.frame_id,
      equipment_ref: `functional:${spec.role}:${index + 1}`,
      symbol_id: spec.symbol_id,
      equipment_kind: spec.equipment_kind,
      family: spec.family,
      variant: spec.variant,
      anchor_mm: anchor,
      rotation_deg: index % 4 === 0 ? 90 : 0,
      footprint_mm: { x: -350, y: -250, width: 700, height: 500 },
      layer_id: "equipment",
      z_index: 100 + (index % 10),
      provenance: { origin: "generation", source_ref: "demo" },
      metadata: { label: `${spec.label} ${index + 1}`, status, category: spec.role },
    });
    const origin = worldOrigin(area.frame_id, frames);
    placementWorld.set(id, { x: origin.x + anchor.x, y: origin.y + anchor.y });
  }

  const motors = placements.filter((placement) => placement.equipment_kind === "motor");
  const drives = placements.filter((placement) => placement.equipment_kind === "drive");
  const controllers = placements.filter((placement) => placement.equipment_kind === "controller");
  const loads = placements.filter((placement) => placement.equipment_kind === "load");
  const sensors = placements.filter((placement) => placement.equipment_kind === "sensor");
  const routes: SpatialRoute[] = [];
  const mechanicalPairs = new Set<string>();
  for (let index = 0; index < routeCount; index += 1) {
    const mode = index % 4;
    let from = motors[index % motors.length];
    let to = drives[index % drives.length];
    let domain: SpatialRoute["domain"] = "electrical";
    let connection_type: SpatialRoute["connection_type"] = "power_dc";
    if (mode === 1) {
      from = controllers[index % controllers.length];
      to = drives[index % drives.length];
      domain = "communication";
      connection_type = index % 3 === 0 ? "profinet" : "ethernet";
    } else if (mode === 2) {
      const motorIndex = index % motors.length;
      from = motors[motorIndex];
      to = loads[motorIndex % loads.length];
      domain = "mechanical";
      if (!from || !to) continue;
      const pair = `${from.placement_id}->${to.placement_id}`;
      if (mechanicalPairs.has(pair)) continue;
      mechanicalPairs.add(pair);
      connection_type = "coupling";
    } else if (mode === 3) {
      from = sensors[index % sensors.length];
      to = controllers[index % controllers.length];
      domain = "communication";
      connection_type = "modbus_rtu";
    }
    if (!from || !to) continue;
    const fromPort = portForConnection(demoCatalog, from.symbol_id, domain, connection_type);
    const toPort = portForConnection(demoCatalog, to.symbol_id, domain, connection_type);
    if (!fromPort || !toPort) continue;
    const start = placementWorld.get(from.placement_id) || { x: 0, y: 0 };
    const end = placementWorld.get(to.placement_id) || { x: 1000, y: 1000 };
    const elbow = { x: start.x, y: end.y };
    routes.push({
      route_id: `route-${String(index + 1).padStart(4, "0")}`,
      domain,
      connection_type,
      layer_id: "connection",
      from: { kind: "port", placement_id: from.placement_id, port_id: fromPort.port_id },
      to: { kind: "port", placement_id: to.placement_id, port_id: toPort.port_id },
      waypoints_mm: [start, elbow, end],
      functional_connection_ref: `connection:${index + 1}`,
      provenance: { origin: "generation", source_ref: "demo" },
    });
  }

  const annotations: SpatialAnnotation[] = [
    {
      annotation_id: "note:zone-a",
      layer_id: "annotation",
      frame_id: "area:1A",
      anchor_mm: { x: 500, y: 15000 },
      kind: "text",
      text: "Zona de ensayo — nivel 1",
      rotation_deg: 0,
    },
    {
      annotation_id: "note:zone-b",
      layer_id: "annotation",
      frame_id: "area:1B",
      anchor_mm: { x: 500, y: 15000 },
      kind: "note",
      text: "Acceso restringido",
      rotation_deg: 0,
    },
  ];

  const bindings: SpatialBindings = { equipment: [], telemetry: [], alarms: [], controls: [] };
  for (const [index, placement] of placements.entries()) {
    const spec = ALL_SPECS[index % ALL_SPECS.length];
    bindings.equipment.push({
      spatial_id: placement.placement_id,
      functional_id: placement.equipment_ref || placement.placement_id,
      role: spec.role,
      catalog_ref: spec.symbol_id,
    });
    if (spec.role === "motor") {
      bindings.telemetry.push({
        binding_id: `telemetry:${placement.placement_id}:speed`,
        spatial_id: placement.placement_id,
        quantity: "speed_rpm",
        unit: "rpm",
        source: "runtime",
        aggregation: "instant",
        stale_after_ms: 1000,
      });
      bindings.alarms.push({
        binding_id: `alarm:${placement.placement_id}`,
        spatial_id: placement.placement_id,
        source: placement.equipment_ref || placement.placement_id,
      });
    }
    if (spec.role === "drive") {
      bindings.controls.push({
        spatial_id: placement.placement_id,
        surface: "family",
        commands: ["start", "stop", "reset"],
      });
    }
  }

  return sealSpatialDocument({
    contract: "controlcore.spatial/1",
    schema_version: 1,
    spatial_id: "spatial:demo",
    revision: 1,
    title: options.title || "Instalación industrial de demostración",
    units: { length: "mm", angle: "deg" },
    coordinate_system: { x: "right", y: "up", rotation: "counterclockwise" },
    frames,
    placements,
    routes,
    layers: layers(),
    annotations,
    groups: areas.map((area) => ({
      group_id: `group:${area.frame_id}`,
      name: area.name || area.frame_id,
      placement_ids: placements.filter((placement) => placement.frame_id === area.frame_id).map((placement) => placement.placement_id),
      layer_id: "equipment",
    })).filter((group) => group.placement_ids.length > 0),
    bindings,
    metadata: { author: "ControlCore", tags: ["demo", `level-${levels}`] },
    integrity: { algorithm: "SHA-256", digest: "" },
  });
}

export function buildDemoScene(options: { equipment?: number; routes?: number; levels?: number; title?: string } = {}): SpatialScene {
  return buildScene(createDemoDocument(options), demoCatalog);
}
