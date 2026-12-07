import { sha256Hex } from "./digest";
import type {
  SpatialAnnotation,
  SpatialBindings,
  SpatialDocument,
  SpatialFrame,
  SpatialGroup,
  SpatialLayer,
  SpatialPlacement,
  SpatialRoute,
  SpatialScene,
  SymbolCatalog,
  SymbolDefinition,
  SymbolPort,
} from "./types";

export const SPATIAL_CONTRACT = "controlcore.spatial/1" as const;
export const SCENE_CONTRACT = "controlcore.scene/1" as const;
export const SYMBOLS_CONTRACT = "controlcore.symbols/1" as const;
export const BUNDLE_CONTRACT = "controlcore.spatial.bundle/1" as const;

export function roundAngle(value: number): number {
  if (!Number.isFinite(value)) throw new Error("Ángulo no finito.");
  const normalized = ((value % 360) + 360) % 360;
  const rounded = Math.round(normalized * 1000) / 1000;
  return Object.is(rounded, -0) ? 0 : rounded;
}

export function roundLength(value: number): number {
  if (!Number.isFinite(value)) throw new Error("Longitud no finita.");
  const rounded = Math.round(value);
  return Object.is(rounded, -0) ? 0 : rounded;
}

type Canonical = null | boolean | number | string | Canonical[] | { [key: string]: Canonical };

function canonicalValue(value: unknown, depth = 0): Canonical {
  if (depth > 64) throw new Error("Profundidad JSON excedida.");
  if (value === null || value === undefined) return null;
  if (typeof value === "boolean") return value;
  if (typeof value === "string") return value.normalize("NFC");
  if (typeof value === "number") {
    if (!Number.isFinite(value)) throw new Error("Número no finito.");
    if (Number.isInteger(value)) return Object.is(value, -0) ? 0 : value;
    return Object.is(value, -0) ? 0 : value;
  }
  if (Array.isArray(value)) return value.map((entry) => canonicalValue(entry, depth + 1));
  if (typeof value === "object") {
    const source = value as Record<string, unknown>;
    const result: Record<string, Canonical> = {};
    for (const key of Object.keys(source).sort()) {
      result[key] = canonicalValue(source[key], depth + 1);
    }
    return result;
  }
  throw new Error(`Tipo no canónico: ${typeof value}.`);
}

export function canonicalJson(value: unknown): string {
  return JSON.stringify(canonicalValue(value));
}

export function digestOf(value: unknown): string {
  return sha256Hex(canonicalJson(value));
}

function byId<T>(key: (entry: T) => string) {
  return (left: T, right: T) => key(left).localeCompare(key(right));
}

function normalizePoint(point: { x: number; y: number }) {
  return { x: roundLength(point.x), y: roundLength(point.y) };
}

export function normalizeFrame(frame: SpatialFrame): SpatialFrame {
  return {
    ...frame,
    origin_mm: normalizePoint(frame.origin_mm),
    rotation_deg: roundAngle(frame.rotation_deg || 0),
    ...(frame.extent_mm ? {
      extent_mm: {
        x: roundLength(frame.extent_mm.x),
        y: roundLength(frame.extent_mm.y),
        width: roundLength(frame.extent_mm.width),
        height: roundLength(frame.extent_mm.height),
      },
    } : {}),
    ...(frame.elevation_mm !== undefined ? { elevation_mm: roundLength(frame.elevation_mm) } : {}),
  };
}

export function normalizePlacement(placement: SpatialPlacement): SpatialPlacement {
  return {
    ...placement,
    anchor_mm: normalizePoint(placement.anchor_mm),
    rotation_deg: roundAngle(placement.rotation_deg || 0),
    footprint_mm: {
      x: roundLength(placement.footprint_mm.x),
      y: roundLength(placement.footprint_mm.y),
      width: roundLength(placement.footprint_mm.width),
      height: roundLength(placement.footprint_mm.height),
    },
    ...(placement.z_index !== undefined ? { z_index: roundLength(placement.z_index) } : {}),
  };
}

export function normalizeRoute(route: SpatialRoute): SpatialRoute {
  return {
    ...route,
    waypoints_mm: route.waypoints_mm.map(normalizePoint),
  };
}

export function normalizeLayer(layer: SpatialLayer): SpatialLayer {
  return {
    ...layer,
    order: roundLength(layer.order),
    ...(layer.opacity !== undefined ? { opacity: Math.max(0, Math.min(1, layer.opacity)) } : {}),
  };
}

function normalizeAnnotation(annotation: SpatialAnnotation): SpatialAnnotation {
  return {
    ...annotation,
    anchor_mm: normalizePoint(annotation.anchor_mm),
    ...(annotation.rotation_deg !== undefined ? { rotation_deg: roundAngle(annotation.rotation_deg) } : {}),
  };
}

function normalizeVisualBinding(binding: NonNullable<SpatialBindings["visual"]>[number]): NonNullable<SpatialBindings["visual"]>[number] {
  return {
    ...binding,
    scale: Number.isFinite(binding.scale) ? binding.scale : 1,
    offset: Number.isFinite(binding.offset) ? binding.offset : 0,
    ...(binding.clamp ? { clamp: { min: binding.clamp.min, max: binding.clamp.max } } : {}),
  };
}

function normalizeBindings(bindings: SpatialBindings): SpatialBindings {
  const normalized: SpatialBindings = {
    equipment: [...(bindings.equipment || [])].sort(byId((entry) => entry.spatial_id)),
    telemetry: [...(bindings.telemetry || [])].sort(byId((entry) => entry.binding_id)),
    alarms: [...(bindings.alarms || [])].sort(byId((entry) => entry.binding_id)),
    controls: [...(bindings.controls || [])].sort(byId((entry) => entry.spatial_id)),
  };
  if (bindings.visual !== undefined) {
    normalized.visual = [...bindings.visual].map(normalizeVisualBinding).sort(byId((entry) => entry.binding_id));
  }
  return normalized;
}

function normalizeGroup(group: SpatialGroup): SpatialGroup {
  return { ...group, placement_ids: [...group.placement_ids] };
}

/**
 * Normaliza el documento según §2.10: claves ordenadas, IDs ordenados,
 * longitudes enteras, ángulos a 0,001°, `-0` a `0` e `integrity` al final.
 */
export function normalizeSpatialDocument(document: SpatialDocument): SpatialDocument {
  return {
    contract: SPATIAL_CONTRACT,
    schema_version: 1,
    spatial_id: document.spatial_id,
    revision: roundLength(document.revision),
    ...(document.title !== undefined ? { title: document.title } : {}),
    units: { length: "mm", angle: "deg" },
    coordinate_system: { x: "right", y: "up", rotation: "counterclockwise" },
    frames: [...document.frames].map(normalizeFrame).sort(byId((entry) => entry.frame_id)),
    placements: [...document.placements].map(normalizePlacement).sort(byId((entry) => entry.placement_id)),
    routes: [...document.routes].map(normalizeRoute).sort(byId((entry) => entry.route_id)),
    layers: [...document.layers].map(normalizeLayer).sort(byId((entry) => entry.layer_id)),
    annotations: [...(document.annotations || [])].map(normalizeAnnotation).sort(byId((entry) => entry.annotation_id)),
    groups: [...(document.groups || [])].map(normalizeGroup).sort(byId((entry) => entry.group_id)),
    bindings: normalizeBindings(document.bindings || { equipment: [], telemetry: [], alarms: [], controls: [] }),
    ...(document.relations !== undefined ? { relations: [...document.relations].sort(byId((entry) => entry.relation_id)) } : {}),
    metadata: { ...(document.metadata || {}) },
    integrity: { algorithm: "SHA-256", digest: document.integrity?.digest || "" },
  };
}

function payloadOf(document: SpatialDocument): Record<string, unknown> {
  const normalized = normalizeSpatialDocument(document);
  const { integrity: _integrity, ...payload } = normalized;
  return payload;
}

export function documentDigest(document: SpatialDocument): string {
  return digestOf(payloadOf(document));
}

/** Devuelve una copia canónica con el digest recalculado. */
export function sealSpatialDocument(document: SpatialDocument): SpatialDocument {
  const normalized = normalizeSpatialDocument(document);
  return {
    ...normalized,
    integrity: { algorithm: "SHA-256", digest: documentDigest(normalized) },
  };
}

export function verifySpatialIntegrity(document: SpatialDocument): boolean {
  if (document.integrity?.algorithm !== "SHA-256" || !document.integrity.digest) return false;
  return document.integrity.digest === documentDigest(document);
}

export function canonicalSpatialJson(document: SpatialDocument): string {
  return canonicalJson(normalizeSpatialDocument(document));
}

const ALLOWED_PRIMITIVES = new Set(["rect", "circle", "line", "polyline", "polygon", "path", "text"]);
const ALLOWED_CONNECTION_TYPES: Record<SymbolPort["domain"], Set<string>> = {
  electrical: new Set(["power_ac", "power_dc", "control_signal", "field", "earth"]),
  mechanical: new Set(["shaft", "coupling", "linear", "mount", "brake", "belt", "rope", "lead_screw", "rack", "guide"]),
  communication: new Set(["ethernet", "modbus_rtu", "modbus_tcp", "profinet", "opc_ua", "spi", "i2c", "uart"]),
  containment: new Set(["cable_tray", "conduit"]),
  hydraulic: new Set(["hydraulic_pressure", "hydraulic_return", "hydraulic_line"]),
  pneumatic: new Set(["air_supply", "air_exhaust", "vacuum"]),
};

export function connectionTypesFor(domain: SymbolPort["domain"]): string[] {
  return [...ALLOWED_CONNECTION_TYPES[domain]];
}

export function isValidConnectionType(domain: SymbolPort["domain"], type: string): boolean {
  return ALLOWED_CONNECTION_TYPES[domain]?.has(type) ?? false;
}

export function validateSymbolCatalog(catalog: SymbolCatalog): Array<{ code: string; severity: "error" | "warning" | "info"; message: string; path?: string }> {
  const diagnostics: Array<{ code: string; severity: "error" | "warning" | "info"; message: string; path?: string }> = [];
  if (catalog.contract !== SYMBOLS_CONTRACT) {
    diagnostics.push({ code: "SYMBOL_SCHEMA_VERSION", severity: "error", message: "Contrato de catálogo no soportado.", path: "/contract" });
  }
  if (!catalog.symbols || typeof catalog.symbols !== "object") {
    diagnostics.push({ code: "SYMBOL_SCHEMA", severity: "error", message: "Catálogo sin colección de símbolos.", path: "/symbols" });
    return diagnostics;
  }
  const ids = new Set<string>();
  for (const [id, definition] of Object.entries(catalog.symbols) as Array<[string, SymbolDefinition]>) {
    if (ids.has(id)) diagnostics.push({ code: "SYMBOL_DUPLICATE_ID", severity: "error", message: `Símbolo repetido '${id}'.`, path: "/symbols" });
    ids.add(id);
    if (!definition || typeof definition !== "object") {
      diagnostics.push({ code: "SYMBOL_SCHEMA", severity: "error", message: `Símbolo inválido '${id}'.`, path: "/symbols" });
      continue;
    }
    if (definition.id !== id) {
      diagnostics.push({ code: "SYMBOL_ID_MISMATCH", severity: "error", message: `El símbolo '${id}' declara otro id.`, path: `/symbols/${id}` });
    }
    if (!Number.isFinite(definition.size) || definition.size <= 0) {
      diagnostics.push({ code: "SYMBOL_GEOMETRY", severity: "error", message: `Tamaño inválido en '${id}'.`, path: `/symbols/${id}` });
    }
    for (const [index, primitive] of (definition.primitives || []).entries()) {
      if (!ALLOWED_PRIMITIVES.has(primitive.type)) {
        diagnostics.push({ code: "SYMBOL_PRIMITIVE", severity: "error", message: `Primitiva '${primitive.type}' no permitida en '${id}'.`, path: `/symbols/${id}/primitives/${index}` });
      }
      if (primitive.type === "path" && /(?:href|url\s*\(|script|foreignObject)/i.test(primitive.d)) {
        diagnostics.push({ code: "SYMBOL_UNSAFE", severity: "error", message: `Contenido no permitido en '${id}'.`, path: `/symbols/${id}/primitives/${index}` });
      }
    }
    const portIds = new Set<string>();
    for (const [index, port] of (definition.ports || []).entries()) {
      if (portIds.has(port.port_id)) {
        diagnostics.push({ code: "SYMBOL_PORT_DUPLICATE", severity: "error", message: `Puerto repetido '${port.port_id}' en '${id}'.`, path: `/symbols/${id}/ports/${index}` });
      }
      portIds.add(port.port_id);
      if (!ALLOWED_CONNECTION_TYPES[port.domain]) {
        diagnostics.push({ code: "SYMBOL_PORT_DOMAIN", severity: "error", message: `Dominio inválido en '${id}/${port.port_id}'.`, path: `/symbols/${id}/ports/${index}` });
      } else if (!port.connection_types.every((type) => isValidConnectionType(port.domain, type))) {
        diagnostics.push({ code: "SYMBOL_PORT_DOMAIN", severity: "error", message: `Tipo de conexión incompatible en '${id}/${port.port_id}'.`, path: `/symbols/${id}/ports/${index}` });
      }
      if (!Number.isInteger(port.max_connections) || port.max_connections < 1) {
        diagnostics.push({ code: "SYMBOL_PORT_CARDINALITY", severity: "error", message: `max_connections inválido en '${id}/${port.port_id}'.`, path: `/symbols/${id}/ports/${index}` });
      }
      if (!Number.isFinite(port.position_mm?.x) || !Number.isFinite(port.position_mm?.y)) {
        diagnostics.push({ code: "SYMBOL_PORT_POSITION", severity: "error", message: `Posición de puerto inválida en '${id}/${port.port_id}'.`, path: `/symbols/${id}/ports/${index}` });
      }
    }
    const partIds = new Set<string>();
    for (const [index, part] of (definition.moving_parts || []).entries()) {
      if (!part.part_id || partIds.has(part.part_id)) {
        diagnostics.push({ code: "SYMBOL_PART_DUPLICATE", severity: "error", message: `Parte móvil repetida o vacía en '${id}'.`, path: `/symbols/${id}/moving_parts/${index}` });
      }
      partIds.add(part.part_id);
      if (!Number.isFinite(part.pivot_mm?.x) || !Number.isFinite(part.pivot_mm?.y) || !Number.isFinite(part.default_ratio)) {
        diagnostics.push({ code: "SYMBOL_PART_GEOMETRY", severity: "error", message: `Pivote o relación inválidos en '${id}/${part.part_id}'.`, path: `/symbols/${id}/moving_parts/${index}` });
      }
      for (const [primitiveIndex, primitive] of (part.primitives || []).entries()) {
        if (!ALLOWED_PRIMITIVES.has(primitive.type)) {
          diagnostics.push({ code: "SYMBOL_PRIMITIVE", severity: "error", message: `Primitiva '${primitive.type}' no permitida en '${id}/${part.part_id}'.`, path: `/symbols/${id}/moving_parts/${index}/primitives/${primitiveIndex}` });
        }
        if (primitive.type === "path" && /(?:href|url\s*\(|script|foreignObject)/i.test(primitive.d)) {
          diagnostics.push({ code: "SYMBOL_UNSAFE", severity: "error", message: `Contenido no permitido en '${id}/${part.part_id}'.`, path: `/symbols/${id}/moving_parts/${index}/primitives/${primitiveIndex}` });
        }
      }
    }
  }
  if (!catalog.symbols[catalog.fallback_id]) {
    diagnostics.push({ code: "SPATIAL_SYMBOL_MISSING", severity: "error", message: "Falta el símbolo de reserva.", path: "/fallback_id" });
  }
  return diagnostics;
}

export function validateSceneContract(scene: SpatialScene): Array<{ code: string; severity: "error" | "warning" | "info"; message: string; path?: string; item_id?: string }> {
  const diagnostics: Array<{ code: string; severity: "error" | "warning" | "info"; message: string; path?: string; item_id?: string }> = [];
  if (scene.contract !== SCENE_CONTRACT || scene.schema_version !== 1) {
    diagnostics.push({ code: "SPATIAL_SCHEMA_VERSION", severity: "error", message: "Contrato de escena no soportado.", path: "/contract" });
  }
  const ids = new Set<string>();
  const frameIds = new Set(scene.frames.map((frame) => frame.id));
  for (const [index, item] of scene.items.entries()) {
    if (ids.has(item.id)) diagnostics.push({ code: "SPATIAL_DUPLICATE_ID", severity: "error", message: `Elemento repetido '${item.id}'.`, path: `/items/${index}`, item_id: item.id });
    ids.add(item.id);
    if (item.frame_id && !frameIds.has(item.frame_id)) {
      diagnostics.push({ code: "SPATIAL_FRAME_MISSING", severity: "error", message: `Marco de elemento inexistente '${item.frame_id}'.`, path: `/items/${index}`, item_id: item.id });
    }
    for (const value of [item.bounds.x, item.bounds.y, item.bounds.width, item.bounds.height]) {
      if (!Number.isFinite(value)) diagnostics.push({ code: "SPATIAL_SCENE_BOUNDS", severity: "error", message: `Caja no finita en '${item.id}'.`, path: `/items/${index}`, item_id: item.id });
    }
    if (item.bounds.width < 0 || item.bounds.height < 0) {
      diagnostics.push({ code: "SPATIAL_SCENE_BOUNDS", severity: "error", message: `Caja negativa en '${item.id}'.`, path: `/items/${index}`, item_id: item.id });
    }
  }
  if (!Number.isInteger(scene.lod.level) || scene.lod.level < 0 || scene.lod.level > 3) {
    diagnostics.push({ code: "SPATIAL_SCENE_LOD", severity: "error", message: "Nivel LOD fuera de 0–3.", path: "/lod/level" });
  }
  if ("bindings" in (scene as unknown as Record<string, unknown>)) {
    diagnostics.push({ code: "SPATIAL_SCENE_BINDINGS", severity: "error", message: "La escena resuelta no contiene bindings.", path: "/bindings" });
  }
  return diagnostics;
}
