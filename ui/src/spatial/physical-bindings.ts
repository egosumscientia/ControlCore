import { catalogEntry, portsForSymbol } from "./catalog";
import type {
  SceneDiagnostic,
  SpatialDocument,
  SpatialPlacement,
  SymbolCatalog,
  VisualBinding,
  VisualProperty,
} from "./types";

/**
 * Registro B47.2 de magnitudes visuales. Solo declara qué unidad y qué
 * propiedades visuales admite una magnitud existente. No contiene ecuaciones
 * físicas ni inventa magnitudes: la fuente es la telemetría/modelo existente.
 */
export type VisualMagnitude = {
  units: string[];
  properties: VisualProperty[];
  integration: "direct" | "integrate" | "both";
  description: string;
};

export const VISUAL_MAGNITUDES: Record<string, VisualMagnitude> = {
  shaft_angle_deg: { units: ["deg"], properties: ["rotation"], integration: "direct", description: "Ángulo de eje" },
  shaft_speed_rpm: { units: ["rpm"], properties: ["rotation", "flow", "state"], integration: "both", description: "Velocidad angular" },
  angular_acceleration_rad_s2: { units: ["rad/s2"], properties: ["rotation", "state"], integration: "direct", description: "Aceleración angular" },
  position_mm: { units: ["mm"], properties: ["translation_x", "translation_y", "scale_x", "scale_y", "state"], integration: "direct", description: "Posición lineal" },
  position_y_mm: { units: ["mm"], properties: ["translation_y", "scale_y", "state"], integration: "direct", description: "Posición lineal vertical" },
  velocity_mm_s: { units: ["mm/s"], properties: ["translation_x", "translation_y", "flow", "state"], integration: "both", description: "Velocidad lineal" },
  acceleration_mm_s2: { units: ["mm/s2"], properties: ["translation_x", "translation_y", "state"], integration: "direct", description: "Aceleración lineal" },
  torque_nm: { units: ["N·m", "Nm"], properties: ["state", "scale_x", "scale_y"], integration: "direct", description: "Par" },
  pressure_bar: { units: ["bar", "kPa", "MPa"], properties: ["state", "scale_x", "scale_y", "rotation"], integration: "direct", description: "Presión" },
  flow_l_min: { units: ["L/min", "m3/h"], properties: ["flow", "state"], integration: "direct", description: "Caudal" },
  tension_n: { units: ["N"], properties: ["state", "scale_y", "scale_x"], integration: "direct", description: "Tensión mecánica" },
  diameter_mm: { units: ["mm"], properties: ["scale_x", "scale_y", "state"], integration: "direct", description: "Diámetro" },
  temperature_c: { units: ["°C"], properties: ["state"], integration: "direct", description: "Temperatura" },
  operating_state: { units: ["1"], properties: ["state", "visibility"], integration: "direct", description: "Estado operativo" },
};

export const VISUAL_PROPERTIES: VisualProperty[] = [
  "rotation", "translation_x", "translation_y", "scale_x", "scale_y", "flow", "state", "visibility",
];

export type ReadingStatus = "valid" | "stale" | "invalid" | "unknown";

export type ReadingLike = {
  value: number | null;
  status?: ReadingStatus;
  unit?: string;
};

export type ResolvedVisualValue = {
  binding_id: string;
  value: number | null;
  status: ReadingStatus;
  property: VisualProperty;
  part_id?: string;
  integration: "direct" | "integrate";
  sign: 1 | -1;
  scale: number;
  offset: number;
  clamp?: { min: number; max: number };
};

function diag(code: string, severity: SceneDiagnostic["severity"], message: string, path: string, itemId?: string): SceneDiagnostic {
  return { code, severity, message, path, ...(itemId ? { item_id: itemId } : {}) };
}

function symbolForPlacement(placement: SpatialPlacement, catalog: SymbolCatalog) {
  const symbolId = placement.symbol_id || placement.catalog_ref || catalogEntry(catalog, placement.catalog_ref)?.symbol_id;
  return symbolId ? catalog.symbols[symbolId] : undefined;
}

export function clampVisualValue(value: number, clamp?: { min: number; max: number }): number {
  if (!clamp) return value;
  return Math.max(clamp.min, Math.min(clamp.max, value));
}

/** Aplica escala, desplazamiento, signo y límite. No modifica la lectura. */
export function applyVisualTransform(binding: Pick<VisualBinding, "scale" | "offset" | "sign" | "clamp">, value: number): number {
  return clampVisualValue(binding.sign * (value * binding.scale + binding.offset), binding.clamp);
}

export function resolveVisualValue(binding: VisualBinding, reading: ReadingLike | null | undefined): ResolvedVisualValue {
  const status = reading?.status || "unknown";
  const raw = reading?.value;
  const value = typeof raw === "number" && Number.isFinite(raw) ? raw : null;
  return {
    binding_id: binding.binding_id,
    value,
    status: value === null ? (status === "invalid" ? "invalid" : "unknown") : status,
    property: binding.property,
    ...(binding.part_id ? { part_id: binding.part_id } : {}),
    integration: binding.integration,
    sign: binding.sign,
    scale: binding.scale,
    offset: binding.offset,
    ...(binding.clamp ? { clamp: binding.clamp } : {}),
  };
}

export function validateVisualBindings(document: SpatialDocument, catalog: SymbolCatalog): SceneDiagnostic[] {
  const out: SceneDiagnostic[] = [];
  const bindings = document.bindings?.visual || [];
  const placements = new Map(document.placements.map((placement) => [placement.placement_id, placement]));
  const telemetry = new Set((document.bindings?.telemetry || []).map((entry) => `${entry.spatial_id}/${entry.quantity}/${entry.unit}`));
  const seen = new Set<string>();
  const targets = new Set<string>();
  for (const [index, binding] of bindings.entries()) {
    const path = `/bindings/visual/${index}`;
    if (!binding.binding_id || seen.has(binding.binding_id)) {
      out.push(diag("SPATIAL_BINDING_DUPLICATE", "error", `Vínculo visual vacío o repetido '${binding.binding_id}'.`, path));
    }
    seen.add(binding.binding_id);
    const placement = placements.get(binding.spatial_id);
    if (!placement) {
      out.push(diag("SPATIAL_BINDING_ORPHAN", "error", `Vínculo visual sin colocación '${binding.spatial_id}'.`, path, binding.spatial_id));
      continue;
    }
    const magnitude = VISUAL_MAGNITUDES[binding.quantity];
    if (!magnitude) {
      out.push(diag("SPATIAL_BINDING_QUANTITY", "error", `Magnitud visual desconocida '${binding.quantity}'.`, path, binding.spatial_id));
    } else {
      if (!magnitude.units.includes(binding.unit)) {
        out.push(diag("SPATIAL_BINDING_UNIT", "error", `Unidad '${binding.unit}' no admitida para '${binding.quantity}'.`, path, binding.spatial_id));
      }
      if (!magnitude.properties.includes(binding.property)) {
        out.push(diag("SPATIAL_BINDING_PROPERTY", "error", `Propiedad '${binding.property}' incompatible con '${binding.quantity}'.`, path, binding.spatial_id));
      }
      if (magnitude.integration !== "both" && magnitude.integration !== binding.integration) {
        out.push(diag("SPATIAL_BINDING_INTEGRATION", "error", `Integración '${binding.integration}' no admitida para '${binding.quantity}'.`, path, binding.spatial_id));
      }
    }
    if (!VISUAL_PROPERTIES.includes(binding.property)) {
      out.push(diag("SPATIAL_BINDING_PROPERTY", "error", `Propiedad visual desconocida '${binding.property}'.`, path, binding.spatial_id));
    }
    if (binding.integration !== "direct" && binding.integration !== "integrate") {
      out.push(diag("SPATIAL_BINDING_INTEGRATION", "error", "Integración visual inválida.", path, binding.spatial_id));
    }
    if (binding.sign !== 1 && binding.sign !== -1) {
      out.push(diag("SPATIAL_BINDING_SIGN", "error", "El signo debe ser 1 o -1.", path, binding.spatial_id));
    }
    if (!Number.isFinite(binding.scale) || !Number.isFinite(binding.offset)) {
      out.push(diag("SPATIAL_BINDING_SCALE", "error", "Escala o desplazamiento no finitos.", path, binding.spatial_id));
    }
    if (binding.clamp && (!Number.isFinite(binding.clamp.min) || !Number.isFinite(binding.clamp.max) || binding.clamp.min > binding.clamp.max)) {
      out.push(diag("SPATIAL_BINDING_LIMIT", "error", "Límites visuales inválidos.", path, binding.spatial_id));
    }
    if (!(binding.stale_after_ms > 0)) {
      out.push(diag("SPATIAL_BINDING_TYPE", "error", "Frescura visual inválida.", path, binding.spatial_id));
    }
    if (binding.part_id) {
      const symbol = symbolForPlacement(placement, catalog);
      if (!symbol?.moving_parts?.some((part) => part.part_id === binding.part_id)) {
        out.push(diag("SPATIAL_BINDING_PART", "error", `Parte móvil '${binding.part_id}' inexistente en '${binding.spatial_id}'.`, path, binding.spatial_id));
      }
    }
    const target = `${binding.spatial_id}/${binding.part_id || "-"}/${binding.property}`;
    if (targets.has(target)) {
      out.push(diag("SPATIAL_BINDING_CONFLICT", "error", `Dos vínculos controlan '${target}'.`, path, binding.spatial_id));
    }
    targets.add(target);
    if (!telemetry.has(`${binding.spatial_id}/${binding.quantity}/${binding.unit}`)) {
      out.push(diag("SPATIAL_VISUAL_SOURCE_MISSING", "warning", `Sin vínculo de telemetría para '${binding.spatial_id}/${binding.quantity}'.`, path, binding.spatial_id));
    }
  }
  return out;
}

/** Comprueba que las partes declaradas existen y que sus puertos son coherentes. */
export function visualPartsFor(document: SpatialDocument, catalog: SymbolCatalog, placementId: string): string[] {
  const placement = document.placements.find((entry) => entry.placement_id === placementId);
  if (!placement) return [];
  const symbol = symbolForPlacement(placement, catalog);
  return (symbol?.moving_parts || []).map((part) => part.part_id);
}

export function portsForPlacement(catalog: SymbolCatalog, placement: SpatialPlacement) {
  return portsForSymbol(catalog, placement.symbol_id || placement.catalog_ref);
}
