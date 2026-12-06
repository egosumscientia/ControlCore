import { INDUSTRIAL_CATALOG, catalogEntry, portForConnection } from "./catalog";
import { sealSpatialDocument } from "./contracts";
import type {
  ConnectionDomain,
  ConnectionType,
  PointMm,
  SpatialBindings,
  SpatialDocument,
  SpatialFrame,
  SpatialLayer,
  SpatialPlacement,
  SpatialRoute,
  SymbolCatalog,
} from "./types";

export type LayoutTemplate = "site" | "building" | "level" | "electrical_room" | "bench";

export type GenerationEquipment = {
  functional_id: string;
  equipment_kind: string;
  catalog_ref?: string;
  family?: string;
  variant?: string;
  label?: string;
  role?: SpatialBindings["equipment"][number]["role"];
};

export type GenerationConnection = {
  functional_connection_ref: string;
  from_functional_id: string;
  to_functional_id: string;
  domain: ConnectionDomain;
  connection_type: ConnectionType;
};

export type GenerationInput = {
  spatial_id: string;
  title?: string;
  template: LayoutTemplate;
  equipment: GenerationEquipment[];
  connections?: GenerationConnection[];
  catalog?: SymbolCatalog;
  seed?: number;
  levels?: number;
};

export type UnplacedReason = "no_catalog" | "no_space";

export type GenerationReport = {
  digest: string;
  placed: number;
  unplaced: Array<{ functional_id: string; reason: UnplacedReason }>;
  omitted_connections: string[];
  frames: number;
};

export type GenerationResult = { document: SpatialDocument; report: GenerationReport };

const TEMPLATE_LEVELS: Record<LayoutTemplate, number> = {
  site: 1,
  building: 2,
  level: 1,
  electrical_room: 1,
  bench: 1,
};

const TEMPLATE_EXTENT = {
  site: { width: 40000, height: 30000 },
  building: { width: 24000, height: 16000 },
  level: { width: 24000, height: 16000 },
  electrical_room: { width: 8000, height: 6000 },
  bench: { width: 4000, height: 3000 },
};

const LAYERS: SpatialLayer[] = [
  { layer_id: "structure", name: "Estructura", kind: "structure", order: 10, visible: true, locked: false },
  { layer_id: "equipment", name: "Equipos", kind: "equipment", order: 20, visible: true, locked: false },
  { layer_id: "connection", name: "Conexiones", kind: "connection", order: 30, visible: true, locked: false },
  { layer_id: "annotation", name: "Anotaciones", kind: "annotation", order: 40, visible: true, locked: false },
];

function slug(value: string): string {
  return value.normalize("NFD").replace(/[̀-ͯ]/g, "").replace(/[^A-Za-z0-9_.:-]+/g, "-").replace(/^-+|-+$/g, "").slice(0, 96) || "item";
}

function framesFor(input: GenerationInput): SpatialFrame[] {
  const levels = Math.max(1, Math.min(16, input.levels ?? TEMPLATE_LEVELS[input.template]));
  const extent = TEMPLATE_EXTENT[input.template];
  const frames: SpatialFrame[] = [
    { frame_id: "gen:site", kind: "site", parent_id: null, name: input.title || "Instalación generada", origin_mm: { x: 0, y: 0 }, rotation_deg: 0 },
    { frame_id: "gen:building", kind: "building", parent_id: "gen:site", name: "Edificio generado", origin_mm: { x: 0, y: 0 }, rotation_deg: 0 },
  ];
  for (let index = 1; index <= levels; index += 1) {
    frames.push({
      frame_id: `gen:level:${index}`,
      kind: "level",
      parent_id: "gen:building",
      name: `Nivel ${index}`,
      origin_mm: { x: 0, y: (index - 1) * (extent.height + 2000) },
      rotation_deg: 0,
      extent_mm: { x: 0, y: 0, width: extent.width, height: extent.height },
      elevation_mm: (index - 1) * 3500,
    });
  }
  return frames;
}

function resolveEquipmentEntry(catalog: SymbolCatalog, equipment: GenerationEquipment) {
  if (equipment.catalog_ref) {
    const direct = catalogEntry(catalog, equipment.catalog_ref);
    if (direct) return direct;
    if (catalog.symbols[equipment.catalog_ref]) {
      return (catalog.entries || []).find((entry) => entry.symbol_id === equipment.catalog_ref);
    }
  }
  if (equipment.family && equipment.variant) {
    return (catalog.entries || []).find((entry) => entry.family === equipment.family && entry.variant === equipment.variant);
  }
  return (catalog.entries || []).find((entry) => entry.equipment_kind === equipment.equipment_kind && !entry.family);
}

export function generateSpatialDocument(input: GenerationInput): GenerationResult {
  const catalog = input.catalog || INDUSTRIAL_CATALOG;
  const frames = framesFor(input);
  const levelFrames = frames.filter((frame) => frame.kind === "level");
  const extent = TEMPLATE_EXTENT[input.template];
  const ordered = [...input.equipment].sort((left, right) => left.functional_id.localeCompare(right.functional_id));
  const columns = Math.max(1, Math.floor((extent.width - 1200) / 1400));
  const rows = Math.max(1, Math.floor((extent.height - 1200) / 1000));
  const capacityPerLevel = columns * rows;
  const placements: SpatialPlacement[] = [];
  const placedByFunctional = new Map<string, SpatialPlacement>();
  const unplaced: GenerationReport["unplaced"] = [];
  const bindings: SpatialBindings = { equipment: [], telemetry: [], alarms: [], controls: [] };

  for (const [index, equipment] of ordered.entries()) {
    const entry = resolveEquipmentEntry(catalog, equipment);
    if (!entry || !catalog.symbols[entry.symbol_id]) {
      unplaced.push({ functional_id: equipment.functional_id, reason: "no_catalog" });
      continue;
    }
    const levelIndex = Math.floor(index / capacityPerLevel);
    if (levelIndex >= levelFrames.length) {
      unplaced.push({ functional_id: equipment.functional_id, reason: "no_space" });
      continue;
    }
    const slot = index % capacityPerLevel;
    const col = slot % columns;
    const row = Math.floor(slot / columns);
    const placementId = `gen:placement:${slug(equipment.functional_id)}`;
    const placement: SpatialPlacement = {
      placement_id: placementId,
      frame_id: levelFrames[levelIndex].frame_id,
      equipment_ref: equipment.functional_id,
      symbol_id: entry.symbol_id,
      catalog_ref: entry.catalog_id,
      equipment_kind: entry.equipment_kind,
      ...(entry.family ? { family: entry.family } : {}),
      ...(entry.variant ? { variant: entry.variant } : {}),
      anchor_mm: { x: 900 + col * 1400, y: 900 + row * 1000 },
      rotation_deg: 0,
      footprint_mm: { x: -350, y: -250, width: 700, height: 500 },
      layer_id: "equipment",
      z_index: 100,
      provenance: { origin: "generation", source_ref: `template:${input.template}` },
      metadata: { label: equipment.label || entry.label, status: "unknown", generated: true },
    };
    placements.push(placement);
    placedByFunctional.set(equipment.functional_id, placement);
    bindings.equipment.push({
      spatial_id: placementId,
      functional_id: equipment.functional_id,
      role: equipment.role || (entry.equipment_kind as SpatialBindings["equipment"][number]["role"]),
      catalog_ref: entry.catalog_id,
    });
  }

  const routes: SpatialRoute[] = [];
  const omittedConnections: string[] = [];
  for (const connection of input.connections || []) {
    const from = placedByFunctional.get(connection.from_functional_id);
    const to = placedByFunctional.get(connection.to_functional_id);
    if (!from || !to) {
      omittedConnections.push(connection.functional_connection_ref);
      continue;
    }
    const fromPort = portForConnection(catalog, from.symbol_id, connection.domain, connection.connection_type);
    const toPort = portForConnection(catalog, to.symbol_id, connection.domain, connection.connection_type);
    if (!fromPort || !toPort) {
      omittedConnections.push(connection.functional_connection_ref);
      continue;
    }
    const start: PointMm = { x: from.anchor_mm.x, y: from.anchor_mm.y };
    const end: PointMm = { x: to.anchor_mm.x, y: to.anchor_mm.y };
    routes.push({
      route_id: `gen:route:${slug(connection.functional_connection_ref)}`,
      domain: connection.domain,
      connection_type: connection.connection_type,
      layer_id: "connection",
      from: { kind: "port", placement_id: from.placement_id, port_id: fromPort.port_id },
      to: { kind: "port", placement_id: to.placement_id, port_id: toPort.port_id },
      waypoints_mm: [start, { x: start.x, y: end.y }, end],
      functional_connection_ref: connection.functional_connection_ref,
      provenance: { origin: "generation", source_ref: `template:${input.template}` },
    });
  }

  const document = sealSpatialDocument({
    contract: "controlcore.spatial/1",
    schema_version: 1,
    spatial_id: input.spatial_id,
    revision: 1,
    title: input.title || "Instalación generada",
    units: { length: "mm", angle: "deg" },
    coordinate_system: { x: "right", y: "up", rotation: "counterclockwise" },
    frames,
    placements,
    routes,
    layers: LAYERS,
    annotations: [],
    groups: [],
    bindings,
    metadata: {
      author: "generation",
      seed: input.seed ?? 0,
      template: input.template,
      generated_at: "2026-12-06T00:00:00Z",
      unplaced: unplaced.map((entry) => entry.functional_id),
    },
    integrity: { algorithm: "SHA-256", digest: "" },
  });

  return {
    document,
    report: {
      digest: document.integrity.digest,
      placed: placements.length,
      unplaced,
      omitted_connections: omittedConnections,
      frames: frames.length,
    },
  };
}
