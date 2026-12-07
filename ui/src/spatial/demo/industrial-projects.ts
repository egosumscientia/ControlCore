import { INDUSTRIAL_CATALOG } from "../catalog";
import { sealSpatialDocument } from "../contracts";
import type { AnimationReading } from "../animation";
import type {
  ConnectionDomain,
  ConnectionType,
  PointMm,
  SpatialBindings,
  SpatialDocument,
  SpatialPlacement,
  SpatialRelation,
  SpatialRoute,
  SymbolCatalog,
  VisualBinding,
} from "../types";

/**
 * B47.6 — ocho proyectos demostrativos virtuales y reproducibles.
 *
 * Las magnitudes proceden de modelos simulados; las referencias analíticas del
 * banco de pruebas son independientes. La animación no sustituye física,
 * seguridad ni validación industrial.
 */

export type IndustrialProject = {
  id: string;
  label: string;
  create: () => SpatialDocument;
  readings: (tMs: number) => AnimationReading[];
  reference: (tMs: number) => Array<{ spatial_id: string; property: string; part_id?: string; value: number }>;
};

type Component = { id: string; symbol: string; kind: string; role: string; x: number; y: number; rotation?: number };
type RouteSpec = { from: string; fromPort: string; to: string; toPort: string };
type VisualSpec = Omit<VisualBinding, "binding_id"> & { id?: string };
type TelemetrySpec = { spatial_id: string; quantity: string; unit: string; stale?: number };

const ROLES: Record<string, string> = {
  motor: "motor", pump: "fluid", tank: "fluid", pipe: "fluid",
  gearmotor: "transmission", conveyor: "conveying", product: "conveying", roller: "conveying",
  fan: "air", duct: "air", damper: "air",
  hoist: "lifting", cable: "lifting", load: "lifting", pulley: "lifting",
  compressor: "pneumatic", air_tank: "pneumatic", pneumatic_valve: "pneumatic",
  winder: "winding", unwinder: "winding", web: "winding",
  lead_screw: "motion", positioning_table: "motion", multi_axis: "motion",
};

const catalog: SymbolCatalog = INDUSTRIAL_CATALOG;

function frames(id: string) {
  return [
    { frame_id: `site:${id}`, kind: "site" as const, parent_id: null, name: "Instalación virtual", origin_mm: { x: 0, y: 0 }, rotation_deg: 0 },
    { frame_id: `building:${id}`, kind: "building" as const, parent_id: `site:${id}`, name: "Edificio", origin_mm: { x: 0, y: 0 }, rotation_deg: 0 },
    { frame_id: `level:${id}`, kind: "level" as const, parent_id: `building:${id}`, name: "Nivel 1", origin_mm: { x: 0, y: 0 }, rotation_deg: 0, extent_mm: { x: 0, y: 0, width: 12000, height: 8000 }, elevation_mm: 0 },
    { frame_id: `area:${id}`, kind: "area" as const, parent_id: `level:${id}`, name: "Área de máquina", origin_mm: { x: 0, y: 0 }, rotation_deg: 0, extent_mm: { x: 500, y: 500, width: 11000, height: 7000 } },
  ];
}

const layers = [
  { layer_id: "structure", name: "Estructura", kind: "structure" as const, order: 10, visible: true, locked: false },
  { layer_id: "equipment", name: "Equipos", kind: "equipment" as const, order: 20, visible: true, locked: false },
  { layer_id: "connection", name: "Conexiones", kind: "connection" as const, order: 30, visible: true, locked: false },
  { layer_id: "annotation", name: "Anotaciones", kind: "annotation" as const, order: 40, visible: true, locked: false },
  { layer_id: "overlay", name: "Estados", kind: "overlay" as const, order: 50, visible: true, locked: false },
  { layer_id: "diagnostic", name: "Diagnóstico", kind: "diagnostic" as const, order: 60, visible: true, locked: false },
];

function placementOf(component: Component, frameId: string): SpatialPlacement {
  const symbol = catalog.symbols[component.symbol];
  const width = symbol?.dimensions_mm?.width || 700;
  const height = symbol?.dimensions_mm?.height || 500;
  return {
    placement_id: component.id,
    frame_id: frameId,
    symbol_id: component.symbol,
    catalog_ref: component.symbol,
    equipment_kind: component.kind,
    anchor_mm: { x: component.x, y: component.y },
    rotation_deg: component.rotation || 0,
    footprint_mm: { x: -Math.round(width / 2), y: -Math.round(height / 2), width: Math.round(width), height: Math.round(height) },
    layer_id: "equipment",
    metadata: { label: symbol?.label || component.id },
    provenance: { origin: "generation" },
  };
}

function portOf(placement: SpatialPlacement, portId: string) {
  const symbolId = placement.symbol_id || placement.catalog_ref;
  return catalog.symbols[symbolId || ""]?.ports?.find((port) => port.port_id === portId);
}

function worldPort(placement: SpatialPlacement, portId: string): PointMm {
  const port = portOf(placement, portId);
  const local = port?.position_mm || { x: 0, y: 0 };
  const radians = ((placement.rotation_deg || 0) * Math.PI) / 180;
  return {
    x: Math.round(placement.anchor_mm.x + local.x * Math.cos(radians) - local.y * Math.sin(radians)),
    y: Math.round(placement.anchor_mm.y + local.x * Math.sin(radians) + local.y * Math.cos(radians)),
  };
}

function routeOf(document: SpatialDocument, spec: RouteSpec, index: number): SpatialRoute {
  const from = document.placements.find((entry) => entry.placement_id === spec.from);
  const to = document.placements.find((entry) => entry.placement_id === spec.to);
  if (!from || !to) throw new Error(`Proyecto inválido: ruta ${spec.from}->${spec.to}`);
  const fromPort = portOf(from, spec.fromPort);
  const toPort = portOf(to, spec.toPort);
  if (!fromPort || !toPort) throw new Error(`Proyecto inválido: puerto ${spec.fromPort}/${spec.toPort}`);
  const connectionType = fromPort.connection_types.find((type) => toPort.connection_types.includes(type));
  if (!connectionType) throw new Error(`Proyecto inválido: sin tipo común ${spec.fromPort}/${spec.toPort}`);
  return {
    route_id: `route-${index + 1}`,
    domain: fromPort.domain as ConnectionDomain,
    connection_type: connectionType as ConnectionType,
    layer_id: "connection",
    from: { kind: "port", placement_id: spec.from, port_id: spec.fromPort },
    to: { kind: "port", placement_id: spec.to, port_id: spec.toPort },
    waypoints_mm: [worldPort(from, spec.fromPort), worldPort(to, spec.toPort)],
    provenance: { origin: "generation" },
  };
}

function build(
  id: string,
  title: string,
  components: Component[],
  routes: RouteSpec[],
  telemetry: TelemetrySpec[],
  visuals: VisualSpec[],
  relations: SpatialRelation[],
): SpatialDocument {
  const frameId = `level:${id}`;
  const placements = components.map((component) => placementOf(component, frameId));
  const equipment: SpatialBindings["equipment"] = components.map((component) => ({
    spatial_id: component.id,
    functional_id: `${id}:${component.id}`,
    role: (ROLES[component.kind] || "load") as SpatialBindings["equipment"][number]["role"],
    catalog_ref: component.symbol,
  }));
  const bindings: SpatialBindings = {
    equipment,
    telemetry: telemetry.map((entry) => ({
      binding_id: `tel-${entry.spatial_id}-${entry.quantity}`,
      spatial_id: entry.spatial_id,
      quantity: entry.quantity,
      unit: entry.unit,
      source: "B43:simulated",
      aggregation: "instant" as const,
      stale_after_ms: entry.stale || 1000,
    })),
    visual: visuals.map((visual, index) => ({
      ...visual,
      binding_id: visual.id || `vb-${visual.spatial_id}-${visual.part_id || "all"}-${visual.property}-${index + 1}`,
    })),
    alarms: [],
    controls: [],
  };
  const draft: SpatialDocument = {
    contract: "controlcore.spatial/1",
    schema_version: 1,
    spatial_id: `industrial:${id}`,
    revision: 1,
    title,
    units: { length: "mm", angle: "deg" },
    coordinate_system: { x: "right", y: "up", rotation: "counterclockwise" },
    frames: frames(id),
    placements,
    routes: [],
    layers,
    annotations: [],
    groups: [],
    bindings,
    relations,
    metadata: {
      project_id: id,
      demo: true,
      virtual: true,
      category: "B47.6",
    },
    integrity: { algorithm: "SHA-256", digest: "" },
  };
  draft.routes = routes.map((route, index) => routeOf(draft, route, index));
  return sealSpatialDocument(draft);
}

const SHAFT_ANGLE = (rpm: number, tMs: number) => 6 * rpm * (tMs / 1000);

export function createPumpingProject(): SpatialDocument {
  return build("pumping", "Sistema de bombeo",
    [
      { id: "motor-1", symbol: "cc.motor.pmsm.spm", kind: "motor", role: "motor", x: 1000, y: 2000 },
      { id: "pump-1", symbol: "cc.fluid.pump.centrifugal", kind: "pump", role: "fluid", x: 2800, y: 2000 },
      { id: "tank-1", symbol: "cc.fluid.tank", kind: "tank", role: "fluid", x: 4600, y: 2000 },
    ],
    [
      { from: "motor-1", fromPort: "shaft", to: "pump-1", toPort: "shaft" },
      { from: "pump-1", fromPort: "discharge", to: "tank-1", toPort: "suction" },
    ],
    [
      { spatial_id: "motor-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "pump-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "pump-1", quantity: "flow_l_min", unit: "L/min" },
    ],
    [
      { spatial_id: "motor-1", property: "rotation", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "pump-1", property: "rotation", part_id: "impeller", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "pump-1", property: "flow", quantity: "flow_l_min", unit: "L/min", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
    ],
    [{ relation_id: "rel-motor-pump", kind: "coupling", from: { placement_id: "motor-1" }, to: { placement_id: "pump-1" }, ratio: 1, unit: "ratio", sign: 1, source: "explicit_model", model_ref: "B43:shaft-coupling" }],
  );
}

export function createConveyorProject(): SpatialDocument {
  return build("conveyor", "Transportadora industrial",
    [
      { id: "gearmotor-1", symbol: "cc.transmission.gearmotor", kind: "gearmotor", role: "transmission", x: 1000, y: 2000 },
      { id: "conveyor-1", symbol: "cc.conveying.belt", kind: "conveyor", role: "conveying", x: 3000, y: 2000 },
      { id: "roller-1", symbol: "cc.conveying.roller", kind: "roller", role: "conveying", x: 5000, y: 2000 },
      { id: "product-1", symbol: "cc.conveying.product", kind: "product", role: "conveying", x: 3800, y: 2600 },
    ],
    [
      { from: "gearmotor-1", fromPort: "output", to: "conveyor-1", toPort: "infeed" },
      { from: "conveyor-1", fromPort: "outfeed", to: "roller-1", toPort: "infeed" },
    ],
    [
      { spatial_id: "gearmotor-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "conveyor-1", quantity: "position_mm", unit: "mm" },
      { spatial_id: "product-1", quantity: "position_mm", unit: "mm" },
      { spatial_id: "roller-1", quantity: "shaft_angle_deg", unit: "deg" },
    ],
    [
      { spatial_id: "gearmotor-1", property: "rotation", part_id: "output", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "conveyor-1", property: "translation_x", part_id: "belt", quantity: "position_mm", unit: "mm", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "product-1", property: "translation_x", part_id: "product", quantity: "position_mm", unit: "mm", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "roller-1", property: "rotation", part_id: "roller", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
    ],
    [{ relation_id: "rel-gear-conveyor", kind: "belt", from: { placement_id: "gearmotor-1" }, to: { placement_id: "conveyor-1" }, ratio: 1, unit: "ratio", sign: 1, source: "explicit_model", model_ref: "B43:belt-drive" }],
  );
}

export function createVentilationProject(): SpatialDocument {
  return build("ventilation", "Sistema de ventilación",
    [
      { id: "fan-1", symbol: "cc.air.fan.centrifugal", kind: "fan", role: "air", x: 1000, y: 2000 },
      { id: "duct-1", symbol: "cc.air.duct", kind: "duct", role: "air", x: 3000, y: 2000 },
      { id: "damper-1", symbol: "cc.air.damper", kind: "damper", role: "air", x: 5000, y: 2000 },
    ],
    [
      { from: "fan-1", fromPort: "air_out", to: "duct-1", toPort: "air_in" },
      { from: "duct-1", fromPort: "air_out", to: "damper-1", toPort: "air_in" },
    ],
    [
      { spatial_id: "fan-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "duct-1", quantity: "flow_l_min", unit: "L/min" },
      { spatial_id: "damper-1", quantity: "shaft_angle_deg", unit: "deg" },
    ],
    [
      { spatial_id: "fan-1", property: "rotation", part_id: "fan", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "duct-1", property: "flow", part_id: "flow", quantity: "flow_l_min", unit: "L/min", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "damper-1", property: "rotation", part_id: "blade", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
    ],
    [{ relation_id: "rel-fan-duct", kind: "belt", from: { placement_id: "fan-1" }, to: { placement_id: "duct-1" }, ratio: 1, unit: "ratio", sign: 1, source: "explicit_model", model_ref: "B43:air-flow" }],
  );
}

export function createLiftingProject(): SpatialDocument {
  return build("lifting", "Sistema de elevación",
    [
      { id: "hoist-1", symbol: "cc.lifting.hoist", kind: "hoist", role: "lifting", x: 1200, y: 4000 },
      { id: "cable-1", symbol: "cc.lifting.cable", kind: "cable", role: "lifting", x: 1200, y: 2800 },
      { id: "load-1", symbol: "cc.lifting.load", kind: "load", role: "lifting", x: 1200, y: 1800 },
      { id: "pulley-1", symbol: "cc.lifting.pulley", kind: "pulley", role: "lifting", x: 2600, y: 4000 },
    ],
    [
      { from: "hoist-1", fromPort: "rope", to: "cable-1", toPort: "rope" },
      { from: "cable-1", fromPort: "load", to: "load-1", toPort: "load" },
    ],
    [
      { spatial_id: "hoist-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "pulley-1", quantity: "shaft_angle_deg", unit: "deg" },
    ],
    [
      { spatial_id: "hoist-1", property: "rotation", part_id: "drum", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "pulley-1", property: "rotation", part_id: "pulley", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
    ],
    [{ relation_id: "rel-hoist-load", kind: "hoist", from: { placement_id: "hoist-1" }, to: { placement_id: "load-1" }, ratio: 1256.637, unit: "mm/rev", sign: -1, source: "explicit_model", model_ref: "B43:hoist-drum" }],
  );
}

export function createCompressedAirProject(): SpatialDocument {
  return build("compressed-air", "Sistema de aire comprimido",
    [
      { id: "compressor-1", symbol: "cc.pneumatic.compressor", kind: "compressor", role: "pneumatic", x: 1000, y: 2000 },
      { id: "air-tank-1", symbol: "cc.pneumatic.tank", kind: "air_tank", role: "pneumatic", x: 3000, y: 2000 },
      { id: "air-valve-1", symbol: "cc.pneumatic.valve", kind: "pneumatic_valve", role: "pneumatic", x: 5000, y: 2000 },
    ],
    [
      { from: "compressor-1", fromPort: "air_out", to: "air-tank-1", toPort: "air_in" },
      { from: "air-tank-1", fromPort: "air_out", to: "air-valve-1", toPort: "air_in" },
    ],
    [
      { spatial_id: "compressor-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "air-tank-1", quantity: "pressure_bar", unit: "bar" },
      { spatial_id: "air-valve-1", quantity: "position_mm", unit: "mm" },
    ],
    [
      { spatial_id: "compressor-1", property: "rotation", part_id: "rotor", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "air-tank-1", property: "scale_y", part_id: "level", quantity: "pressure_bar", unit: "bar", integration: "direct", sign: 1, scale: 0.05, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "air-valve-1", property: "translation_x", part_id: "spool", quantity: "position_mm", unit: "mm", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
    ],
    [{ relation_id: "rel-compressor-tank", kind: "coupling", from: { placement_id: "compressor-1" }, to: { placement_id: "air-tank-1" }, ratio: 1, unit: "ratio", sign: 1, source: "explicit_model", model_ref: "B43:compressor" }],
  );
}

export function createWinderProject(): SpatialDocument {
  return build("winder", "Bobinadora industrial",
    [
      { id: "winder-1", symbol: "cc.winding.winder", kind: "winder", role: "winding", x: 1200, y: 2000 },
      { id: "web-1", symbol: "cc.winding.web", kind: "web", role: "winding", x: 3200, y: 2000 },
      { id: "unwinder-1", symbol: "cc.winding.unwinder", kind: "unwinder", role: "winding", x: 5200, y: 2000 },
    ],
    [
      { from: "winder-1", fromPort: "web", to: "web-1", toPort: "web" },
      { from: "web-1", fromPort: "web", to: "unwinder-1", toPort: "web" },
    ],
    [
      { spatial_id: "winder-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "winder-1", quantity: "diameter_mm", unit: "mm" },
      { spatial_id: "unwinder-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "web-1", quantity: "position_mm", unit: "mm" },
    ],
    [
      { spatial_id: "winder-1", property: "rotation", part_id: "drum", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "winder-1", property: "scale_x", part_id: "drum", quantity: "diameter_mm", unit: "mm", integration: "direct", sign: 1, scale: 0.005, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "winder-1", property: "scale_y", part_id: "drum", quantity: "diameter_mm", unit: "mm", integration: "direct", sign: 1, scale: 0.005, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "unwinder-1", property: "rotation", part_id: "drum", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "web-1", property: "translation_x", part_id: "web", quantity: "position_mm", unit: "mm", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
    ],
    [{ relation_id: "rel-winder-web", kind: "belt", from: { placement_id: "winder-1" }, to: { placement_id: "web-1" }, ratio: 1, unit: "ratio", sign: 1, source: "explicit_model", model_ref: "B43:web-line" }],
  );
}

export function createPositioningProject(): SpatialDocument {
  return build("positioning", "Mesa de posicionamiento",
    [
      { id: "motor-p", symbol: "cc.motor.stepper.hybrid", kind: "motor", role: "motor", x: 800, y: 2000 },
      { id: "screw-1", symbol: "cc.motion.lead_screw", kind: "lead_screw", role: "motion", x: 2600, y: 2000 },
      { id: "table-1", symbol: "cc.motion.table", kind: "positioning_table", role: "motion", x: 4400, y: 2000 },
    ],
    [
      { from: "motor-p", fromPort: "shaft", to: "screw-1", toPort: "input" },
      { from: "screw-1", fromPort: "output", to: "table-1", toPort: "input" },
    ],
    [
      { spatial_id: "screw-1", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "table-1", quantity: "position_mm", unit: "mm" },
      { spatial_id: "motor-p", quantity: "shaft_angle_deg", unit: "deg" },
    ],
    [
      { spatial_id: "screw-1", property: "rotation", part_id: "screw", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "table-1", property: "translation_x", part_id: "table", quantity: "position_mm", unit: "mm", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "motor-p", property: "rotation", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
    ],
    [{ relation_id: "rel-screw-table", kind: "lead_screw", from: { placement_id: "screw-1" }, to: { placement_id: "table-1" }, ratio: 5, unit: "mm/rev", sign: 1, source: "explicit_model", model_ref: "B43:lead-screw-5mm" }],
  );
}

export function createMultiAxisProject(): SpatialDocument {
  return build("multiaxis", "Máquina multieje coordinada",
    [
      { id: "motor-x", symbol: "cc.motor.pmsm.spm", kind: "motor", role: "motor", x: 800, y: 1600 },
      { id: "motor-y", symbol: "cc.motor.pmsm.spm", kind: "motor", role: "motor", x: 800, y: 2800 },
      { id: "multi-1", symbol: "cc.motion.multi_axis", kind: "multi_axis", role: "motion", x: 3200, y: 2200 },
    ],
    [
      { from: "motor-x", fromPort: "shaft", to: "multi-1", toPort: "input" },
      { from: "motor-y", fromPort: "shaft", to: "multi-1", toPort: "input" },
    ],
    [
      { spatial_id: "multi-1", quantity: "position_mm", unit: "mm" },
      { spatial_id: "motor-x", quantity: "shaft_angle_deg", unit: "deg" },
      { spatial_id: "motor-y", quantity: "shaft_angle_deg", unit: "deg" },
    ],
    [
      { spatial_id: "multi-1", property: "translation_x", part_id: "x_axis", quantity: "position_mm", unit: "mm", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "multi-1", property: "translation_y", part_id: "y_axis", quantity: "position_y_mm", unit: "mm", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "motor-x", property: "rotation", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
      { spatial_id: "motor-y", property: "rotation", quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000 },
    ],
    [{ relation_id: "rel-x-multi", kind: "coupling", from: { placement_id: "motor-x" }, to: { placement_id: "multi-1" }, ratio: 1, unit: "ratio", sign: 1, source: "explicit_model", model_ref: "B43:multiaxis-x" }],
  );
}

function reading(spatial_id: string, quantity: string, value: number): AnimationReading {
  return { spatial_id, quantity, value, status: "valid" };
}

const PUMP_RPM = 1450;
const FAN_RPM = 900;
const HOIST_RPM = 30;
const HOIST_RADIUS_MM = 200;
const COMPRESSOR_RPM = 980;
const WINDER_LINE_MM_S = 2000;
const WINDER_GROWTH_MM_S = 10;
const WINDER_D0_MM = 200;
const SCREW_RPM = 300;
const SCREW_PITCH_MM = 5;

function winderAngleDeg(tMs: number): number {
  // Modelo simulado: integración numérica del diámetro creciente.
  const t = tMs / 1000;
  const steps = Math.max(1, Math.ceil(t / 0.01));
  const dt = t / steps;
  let angle = 0;
  for (let index = 0; index < steps; index += 1) {
    const diameter = WINDER_D0_MM + WINDER_GROWTH_MM_S * dt * (index + 0.5);
    angle += (2 * WINDER_LINE_MM_S / diameter) * dt;
  }
  return (angle * 180) / Math.PI;
}

export const INDUSTRIAL_PROJECTS: IndustrialProject[] = [
  {
    id: "pumping", label: "Sistema de bombeo", create: createPumpingProject,
    readings: (tMs) => [
      reading("motor-1", "shaft_angle_deg", SHAFT_ANGLE(PUMP_RPM, tMs)),
      reading("pump-1", "shaft_angle_deg", SHAFT_ANGLE(PUMP_RPM, tMs)),
      reading("pump-1", "flow_l_min", 120),
    ],
    reference: (tMs) => [
      { spatial_id: "motor-1", property: "rotation", value: SHAFT_ANGLE(PUMP_RPM, tMs) },
      { spatial_id: "pump-1", property: "rotation", part_id: "impeller", value: SHAFT_ANGLE(PUMP_RPM, tMs) },
    ],
  },
  {
    id: "conveyor", label: "Transportadora industrial", create: createConveyorProject,
    readings: (tMs) => [
      reading("gearmotor-1", "shaft_angle_deg", SHAFT_ANGLE(60, tMs)),
      reading("conveyor-1", "position_mm", 500 * (tMs / 1000)),
      reading("product-1", "position_mm", 500 * (tMs / 1000)),
      reading("roller-1", "shaft_angle_deg", ((500 * (tMs / 1000)) / 100) * (180 / Math.PI)),
    ],
    reference: (tMs) => [
      { spatial_id: "product-1", property: "translation_x", part_id: "product", value: 500 * (tMs / 1000) },
      { spatial_id: "roller-1", property: "rotation", part_id: "roller", value: ((500 * (tMs / 1000)) / 100) * (180 / Math.PI) },
    ],
  },
  {
    id: "ventilation", label: "Sistema de ventilación", create: createVentilationProject,
    readings: (tMs) => [
      reading("fan-1", "shaft_angle_deg", SHAFT_ANGLE(FAN_RPM, tMs)),
      reading("duct-1", "flow_l_min", 800),
      reading("damper-1", "shaft_angle_deg", 45),
    ],
    reference: (tMs) => [
      { spatial_id: "fan-1", property: "rotation", part_id: "fan", value: SHAFT_ANGLE(FAN_RPM, tMs) },
      { spatial_id: "damper-1", property: "rotation", part_id: "blade", value: 45 },
    ],
  },
  {
    id: "lifting", label: "Sistema de elevación", create: createLiftingProject,
    readings: (tMs) => [
      reading("hoist-1", "shaft_angle_deg", SHAFT_ANGLE(HOIST_RPM, tMs)),
      reading("pulley-1", "shaft_angle_deg", SHAFT_ANGLE(HOIST_RPM, tMs)),
    ],
    reference: (tMs) => [
      { spatial_id: "hoist-1", property: "rotation", part_id: "drum", value: SHAFT_ANGLE(HOIST_RPM, tMs) },
      { spatial_id: "load-1", property: "translation_y", value: -(2 * Math.PI * HOIST_RADIUS_MM * HOIST_RPM / 60) * (tMs / 1000) },
    ],
  },
  {
    id: "compressed-air", label: "Sistema de aire comprimido", create: createCompressedAirProject,
    readings: (tMs) => [
      reading("compressor-1", "shaft_angle_deg", SHAFT_ANGLE(COMPRESSOR_RPM, tMs)),
      reading("air-tank-1", "pressure_bar", 8),
      reading("air-valve-1", "position_mm", 20),
    ],
    reference: (tMs) => [
      { spatial_id: "compressor-1", property: "rotation", part_id: "rotor", value: SHAFT_ANGLE(COMPRESSOR_RPM, tMs) },
      { spatial_id: "air-tank-1", property: "scale_y", part_id: "level", value: 8 * 0.05 },
    ],
  },
  {
    id: "winder", label: "Bobinadora industrial", create: createWinderProject,
    readings: (tMs) => [
      reading("winder-1", "shaft_angle_deg", winderAngleDeg(tMs)),
      reading("winder-1", "diameter_mm", WINDER_D0_MM + WINDER_GROWTH_MM_S * (tMs / 1000)),
      reading("unwinder-1", "shaft_angle_deg", winderAngleDeg(tMs)),
      reading("web-1", "position_mm", WINDER_LINE_MM_S * (tMs / 1000)),
    ],
    reference: (tMs) => {
      const diameter = WINDER_D0_MM + WINDER_GROWTH_MM_S * (tMs / 1000);
      const angleRad = (2 * WINDER_LINE_MM_S / WINDER_GROWTH_MM_S) * Math.log(diameter / WINDER_D0_MM);
      return [
        { spatial_id: "winder-1", property: "rotation", part_id: "drum", value: (angleRad * 180) / Math.PI },
        { spatial_id: "winder-1", property: "scale_x", part_id: "drum", value: diameter * 0.005 },
      ];
    },
  },
  {
    id: "positioning", label: "Mesa de posicionamiento", create: createPositioningProject,
    readings: (tMs) => {
      const angle = SHAFT_ANGLE(SCREW_RPM, tMs);
      return [
        reading("screw-1", "shaft_angle_deg", angle),
        reading("table-1", "position_mm", (angle / 360) * SCREW_PITCH_MM),
        reading("motor-p", "shaft_angle_deg", angle),
      ];
    },
    reference: (tMs) => [
      { spatial_id: "table-1", property: "translation_x", part_id: "table", value: (SHAFT_ANGLE(SCREW_RPM, tMs) / 360) * SCREW_PITCH_MM },
      { spatial_id: "screw-1", property: "rotation", part_id: "screw", value: SHAFT_ANGLE(SCREW_RPM, tMs) },
    ],
  },
  {
    id: "multiaxis", label: "Máquina multieje coordinada", create: createMultiAxisProject,
    readings: (tMs) => {
      const x = 200 * (tMs / 1000);
      const y = 100 * (tMs / 1000);
      return [
        reading("multi-1", "position_mm", x),
        reading("multi-1", "position_y_mm", y),
        reading("motor-x", "shaft_angle_deg", x * 3),
        reading("motor-y", "shaft_angle_deg", y * 3),
      ];
    },
    reference: (tMs) => [
      { spatial_id: "multi-1", property: "translation_x", part_id: "x_axis", value: 200 * (tMs / 1000) },
      { spatial_id: "multi-1", property: "translation_y", part_id: "y_axis", value: 100 * (tMs / 1000) },
    ],
  },
];

export const INDUSTRIAL_PROJECT_OPTIONS = INDUSTRIAL_PROJECTS.map((project) => ({ id: project.id, label: project.label, create: project.create }));

export function projectById(id: string): IndustrialProject | undefined {
  return INDUSTRIAL_PROJECTS.find((project) => project.id === id);
}
