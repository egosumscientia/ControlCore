import { isValidConnectionType, validateSceneContract, validateSymbolCatalog } from "./contracts";
import { portsForSymbol } from "./catalog";
import type {
  SceneDiagnostic,
  SpatialDocument,
  SpatialFrame,
  SpatialPlacement,
  SymbolCatalog,
  SymbolDefinition,
} from "./types";

const ID_PATTERN = /^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$/;
const FRAME_KINDS = new Set(["site", "building", "level", "area", "station"]);
const LAYER_KINDS = new Set(["structure", "equipment", "connection", "annotation", "overlay", "diagnostic"]);
const DOMAINS = new Set(["electrical", "mechanical", "communication", "containment"]);
const ROLES = new Set(["motor", "drive", "supply", "sensor", "controller", "load", "protection", "connectivity"]);
const AGGREGATIONS = new Set(["instant", "mean", "max", "min", "sum"]);
const ROOT_FIELDS = new Set([
  "contract", "schema_version", "spatial_id", "revision", "title", "units", "coordinate_system",
  "frames", "placements", "routes", "layers", "annotations", "groups", "bindings", "metadata", "integrity",
]);

function diag(code: string, severity: SceneDiagnostic["severity"], message: string, path?: string, itemId?: string): SceneDiagnostic {
  return { code, severity, message, path, ...(itemId ? { item_id: itemId } : {}) };
}

function uniqueId(seen: Set<string>, id: string, path: string, out: SceneDiagnostic[], label = "ID"): void {
  if (typeof id !== "string" || !ID_PATTERN.test(id)) {
    out.push(diag("SPATIAL_INVALID_ID", "error", `${label} inválido '${String(id)}'.`, path));
  }
  if (seen.has(id)) out.push(diag("SPATIAL_DUPLICATE_ID", "error", `ID repetido '${id}' (${label}).`, path, id));
  seen.add(id);
}

function finite(value: unknown): boolean {
  return typeof value === "number" && Number.isFinite(value);
}

export function resolveSymbol(placement: SpatialPlacement, catalog: SymbolCatalog): { definition: SymbolDefinition; fallback: boolean; explicitMissing: boolean } {
  if (placement.symbol_id) {
    const explicit = catalog.symbols[placement.symbol_id];
    if (explicit) return { definition: explicit, fallback: false, explicitMissing: false };
    return { definition: catalog.symbols[catalog.fallback_id], fallback: true, explicitMissing: true };
  }
  const candidates = [
    placement.catalog_ref,
    placement.family && placement.variant ? `cc.motor.${placement.family}.${placement.variant}` : null,
    placement.family ? `cc.motor.${placement.family}` : null,
    placement.equipment_kind ? `cc.${placement.equipment_kind}.generic` : null,
    catalog.fallback_id,
  ].filter(Boolean) as string[];
  for (const candidate of candidates) {
    if (catalog.symbols[candidate]) return { definition: catalog.symbols[candidate], fallback: candidate === catalog.fallback_id, explicitMissing: false };
  }
  return { definition: catalog.symbols[catalog.fallback_id], fallback: true, explicitMissing: false };
}

function validateFrames(frames: SpatialFrame[], byId: Map<string, SpatialFrame>, ids: Set<string>, out: SceneDiagnostic[]): void {
  const roots = frames.filter((frame) => !frame.parent_id);
  if (roots.length !== 1 || roots[0]?.kind !== "site") {
    out.push(diag("SPATIAL_FRAME_ROOT", "error", "Debe existir exactamente un marco raíz de tipo site.", "/frames"));
  }
  for (const [index, frame] of frames.entries()) {
    uniqueId(ids, frame.frame_id, `/frames/${index}`, out, "Marco");
    if (!FRAME_KINDS.has(frame.kind)) out.push(diag("SPATIAL_FRAME_KIND", "error", `Tipo de marco inválido '${frame.kind}'.`, `/frames/${index}`, frame.frame_id));
    if (!finite(frame.origin_mm?.x) || !finite(frame.origin_mm?.y) || !finite(frame.rotation_deg)) {
      out.push(diag("SPATIAL_FRAME_TRANSFORM", "error", `Transformación inválida en '${frame.frame_id}'.`, `/frames/${index}`, frame.frame_id));
    }
    if (frame.extent_mm && (!finite(frame.extent_mm.width) || !finite(frame.extent_mm.height) || frame.extent_mm.width < 0 || frame.extent_mm.height < 0)) {
      out.push(diag("SPATIAL_FRAME_EXTENT", "error", `Extensión inválida en '${frame.frame_id}'.`, `/frames/${index}`, frame.frame_id));
    }
  }
  for (const [index, frame] of frames.entries()) {
    if (frame.parent_id && !byId.has(frame.parent_id)) {
      out.push(diag("SPATIAL_FRAME_MISSING", "error", `Marco padre inexistente '${frame.parent_id}'.`, `/frames/${index}`, frame.frame_id));
    }
    if (frame.parent_id === frame.frame_id) {
      out.push(diag("SPATIAL_FRAME_CYCLE", "error", `Marco cíclico '${frame.frame_id}'.`, `/frames/${index}`, frame.frame_id));
    }
    let depth = 0;
    let current: SpatialFrame | undefined = frame;
    const chain = new Set<string>();
    while (current?.parent_id) {
      if (chain.has(current.frame_id)) {
        out.push(diag("SPATIAL_FRAME_CYCLE", "error", `Ciclo de marcos en '${frame.frame_id}'.`, `/frames/${index}`, frame.frame_id));
        break;
      }
      chain.add(current.frame_id);
      current = byId.get(current.parent_id);
      depth += 1;
      if (depth > 8) {
        out.push(diag("SPATIAL_FRAME_DEPTH", "error", `Profundidad de marcos mayor que 8 en '${frame.frame_id}'.`, `/frames/${index}`, frame.frame_id));
        break;
      }
    }
  }
}

function validatePlacements(
  document: SpatialDocument,
  catalog: SymbolCatalog,
  frameById: Map<string, SpatialFrame>,
  layerIds: Set<string>,
  placementIds: Set<string>,
  ids: Set<string>,
  out: SceneDiagnostic[],
): void {
  const primaryRefs = new Map<string, string>();
  for (const [index, placement] of (document.placements || []).entries()) {
    uniqueId(ids, placement.placement_id, `/placements/${index}`, out, "Colocación");
    placementIds.add(placement.placement_id);
    if (!frameById.has(placement.frame_id)) {
      out.push(diag("SPATIAL_FRAME_MISSING", "error", `Marco inexistente '${placement.frame_id}'.`, `/placements/${index}`, placement.placement_id));
    }
    if (!layerIds.has(placement.layer_id)) {
      out.push(diag("SPATIAL_LAYER_MISSING", "error", `Capa inexistente '${placement.layer_id}'.`, `/placements/${index}`, placement.placement_id));
    }
    const footprint = placement.footprint_mm;
    if (!footprint || !finite(footprint.x) || !finite(footprint.y) || !(footprint.width > 0) || !(footprint.height > 0)) {
      out.push(diag("SPATIAL_FOOTPRINT", "error", `Huella inválida en '${placement.placement_id}'.`, `/placements/${index}`, placement.placement_id));
    }
    if (!finite(placement.anchor_mm?.x) || !finite(placement.anchor_mm?.y) || !finite(placement.rotation_deg || 0)) {
      out.push(diag("SPATIAL_PLACEMENT_TRANSFORM", "error", `Ancla o rotación inválida en '${placement.placement_id}'.`, `/placements/${index}`, placement.placement_id));
    }
    if (placement.equipment_ref && !placement.alias_of) {
      const previous = primaryRefs.get(placement.equipment_ref);
      if (previous) {
        out.push(diag("SPATIAL_PLACEMENT_DUPLICATE", "error", `Colocación primaria duplicada para '${placement.equipment_ref}'.`, `/placements/${index}`, placement.placement_id));
      }
      primaryRefs.set(placement.equipment_ref, placement.placement_id);
    }
    if (placement.alias_of && !placementIds.has(placement.alias_of) && !document.placements.some((entry) => entry.placement_id === placement.alias_of)) {
      out.push(diag("SPATIAL_PLACEMENT_ALIAS", "error", `Alias inexistente '${placement.alias_of}'.`, `/placements/${index}`, placement.placement_id));
    }
    const symbol = resolveSymbol(placement, catalog);
    if (symbol.explicitMissing) {
      out.push(diag("SPATIAL_SYMBOL_MISSING", "error", `Símbolo inexistente '${placement.symbol_id}'.`, `/placements/${index}`, placement.placement_id));
      out.push(diag("SPATIAL_SYMBOL_FALLBACK", "warning", `Símbolo de reserva aplicado a '${placement.placement_id}'.`, `/placements/${index}`, placement.placement_id));
    } else if (symbol.fallback) {
      out.push(diag("SPATIAL_SYMBOL_FALLBACK", "warning", `Símbolo de reserva aplicado a '${placement.placement_id}'.`, `/placements/${index}`, placement.placement_id));
    }
  }
}

function portFor(document: SpatialDocument, catalog: SymbolCatalog, placementId: string, portId: string) {
  const placement = document.placements.find((entry) => entry.placement_id === placementId);
  if (!placement) return undefined;
  const symbol = resolveSymbol(placement, catalog).definition;
  return (symbol.ports || portsForSymbol(catalog, symbol.id)).find((entry) => entry.port_id === portId);
}

function validateRoutes(
  document: SpatialDocument,
  catalog: SymbolCatalog,
  frameById: Map<string, SpatialFrame>,
  layerIds: Set<string>,
  placementIds: Set<string>,
  ids: Set<string>,
  out: SceneDiagnostic[],
): void {
  const portUsage = new Map<string, number>();
  const mechanicalEdges: Array<[string, string, string]> = [];
  for (const [index, route] of (document.routes || []).entries()) {
    uniqueId(ids, route.route_id, `/routes/${index}`, out, "Ruta");
    if (!DOMAINS.has(route.domain)) {
      out.push(diag("SPATIAL_ROUTE_DOMAIN", "error", `Dominio inválido '${route.domain}'.`, `/routes/${index}`, route.route_id));
    } else if (!isValidConnectionType(route.domain, route.connection_type)) {
      out.push(diag("SPATIAL_PORT_DOMAIN_MISMATCH", "error", `Tipo '${route.connection_type}' incompatible con '${route.domain}'.`, `/routes/${index}`, route.route_id));
    }
    if (!layerIds.has(route.layer_id)) {
      out.push(diag("SPATIAL_LAYER_MISSING", "error", `Capa inexistente '${route.layer_id}'.`, `/routes/${index}`, route.route_id));
    }
    if (!Array.isArray(route.waypoints_mm) || route.waypoints_mm.length < 2) {
      out.push(diag("SPATIAL_ROUTE_DEGENERATE", "error", `Ruta '${route.route_id}' con menos de 2 puntos.`, `/routes/${index}`, route.route_id));
    } else if (route.waypoints_mm.some((point) => !finite(point.x) || !finite(point.y))) {
      out.push(diag("SPATIAL_ROUTE_DEGENERATE", "error", `Punto no finito en '${route.route_id}'.`, `/routes/${index}`, route.route_id));
    }
    if (route.bus_ref && route.domain !== "communication") {
      out.push(diag("SPATIAL_ROUTE_BUS", "error", `bus_ref solo se admite en comunicación ('${route.route_id}').`, `/routes/${index}`, route.route_id));
    }
    if (route.domain === "mechanical" && route.from.kind === "port" && route.to.kind === "port") {
      mechanicalEdges.push([route.route_id, route.from.placement_id, route.to.placement_id]);
    }
    for (const [endpointIndex, endpoint] of [route.from, route.to].entries()) {
      if (endpoint.kind === "port") {
        if (!placementIds.has(endpoint.placement_id)) {
          out.push(diag("SPATIAL_ROUTE_ORPHAN", "error", `Extremo de ruta '${route.route_id}' sin colocación.`, `/routes/${index}/${endpointIndex}`, route.route_id));
          continue;
        }
        const port = portFor(document, catalog, endpoint.placement_id, endpoint.port_id);
        if (!port) {
          out.push(diag("SPATIAL_PORT_MISSING", "error", `Puerto inexistente '${endpoint.placement_id}/${endpoint.port_id}'.`, `/routes/${index}/${endpointIndex}`, route.route_id));
          continue;
        }
        if (port.domain !== route.domain || !port.connection_types.includes(route.connection_type)) {
          out.push(diag("SPATIAL_PORT_DOMAIN_MISMATCH", "error", `Dominio o tipo incompatible en '${route.route_id}'.`, `/routes/${index}/${endpointIndex}`, route.route_id));
        }
        const key = `${endpoint.placement_id}/${endpoint.port_id}`;
        portUsage.set(key, (portUsage.get(key) || 0) + 1);
        if ((portUsage.get(key) || 0) > port.max_connections) {
          out.push(diag("SPATIAL_PORT_OVERFLOW", "error", `Cardinalidad excedida en '${key}'.`, `/routes/${index}/${endpointIndex}`, route.route_id));
        }
      } else if (endpoint.kind === "anchor") {
        if (!frameById.has(endpoint.frame_id) || !finite(endpoint.point_mm?.x) || !finite(endpoint.point_mm?.y)) {
          out.push(diag("SPATIAL_ROUTE_ORPHAN", "error", `Extremo de ruta '${route.route_id}' sin marco o punto válido.`, `/routes/${index}/${endpointIndex}`, route.route_id));
        }
      } else if (endpoint.kind !== "unconnected") {
        out.push(diag("SPATIAL_ROUTE_ORPHAN", "error", `Extremo no resoluble en '${route.route_id}'.`, `/routes/${index}/${endpointIndex}`, route.route_id));
      }
    }
  }
  detectMechanicalCycle(mechanicalEdges, out);
}

function detectMechanicalCycle(edges: Array<[string, string, string]>, out: SceneDiagnostic[]): void {
  const adjacency = new Map<string, Array<{ node: string; route: string }>>();
  for (const [routeId, from, to] of edges) {
    if (from === to) {
      out.push(diag("SPATIAL_MECHANICAL_CYCLE", "error", `Acoplamiento mecánico degenerado en '${routeId}'.`, "/routes", routeId));
      continue;
    }
    (adjacency.get(from) || adjacency.set(from, []).get(from)!).push({ node: to, route: routeId });
    (adjacency.get(to) || adjacency.set(to, []).get(to)!).push({ node: from, route: routeId });
  }
  const visited = new Set<string>();
  const walk = (node: string, parent: string | null): boolean => {
    visited.add(node);
    for (const edge of adjacency.get(node) || []) {
      if (edge.node === parent) continue;
      if (visited.has(edge.node)) return true;
      if (walk(edge.node, node)) return true;
    }
    return false;
  };
  for (const node of adjacency.keys()) {
    if (!visited.has(node) && walk(node, null)) {
      out.push(diag("SPATIAL_MECHANICAL_CYCLE", "error", "Ciclo mecánico detectado en un mismo eje.", "/routes"));
      return;
    }
  }
}

function validateAuxiliary(
  document: SpatialDocument,
  frameById: Map<string, SpatialFrame>,
  layerIds: Set<string>,
  placementIds: Set<string>,
  ids: Set<string>,
  out: SceneDiagnostic[],
): void {
  for (const [index, annotation] of (document.annotations || []).entries()) {
    uniqueId(ids, annotation.annotation_id, `/annotations/${index}`, out, "Anotación");
    if (!frameById.has(annotation.frame_id)) out.push(diag("SPATIAL_FRAME_MISSING", "error", `Marco de anotación inexistente '${annotation.frame_id}'.`, `/annotations/${index}`, annotation.annotation_id));
    if (!layerIds.has(annotation.layer_id)) out.push(diag("SPATIAL_LAYER_MISSING", "error", `Capa de anotación inexistente '${annotation.layer_id}'.`, `/annotations/${index}`, annotation.annotation_id));
    if (!["text", "callout", "dimension", "note"].includes(annotation.kind) || typeof annotation.text !== "string") {
      out.push(diag("SPATIAL_ANNOTATION", "error", `Anotación inválida '${annotation.annotation_id}'.`, `/annotations/${index}`, annotation.annotation_id));
    }
  }
  for (const [index, group] of (document.groups || []).entries()) {
    uniqueId(ids, group.group_id, `/groups/${index}`, out, "Grupo");
    if (!layerIds.has(group.layer_id)) out.push(diag("SPATIAL_LAYER_MISSING", "error", `Capa de grupo inexistente '${group.layer_id}'.`, `/groups/${index}`, group.group_id));
    for (const id of group.placement_ids) {
      if (!placementIds.has(id)) out.push(diag("SPATIAL_GROUP_ORPHAN", "error", `Grupo '${group.group_id}' referencia '${id}' inexistente.`, `/groups/${index}`, group.group_id));
    }
  }

  const bindings = document.bindings || { equipment: [], telemetry: [], alarms: [], controls: [] };
  const equipmentSeen = new Set<string>();
  for (const [index, binding] of (bindings.equipment || []).entries()) {
    if (!placementIds.has(binding.spatial_id)) out.push(diag("SPATIAL_BINDING_ORPHAN", "error", `Vínculo funcional sin colocación '${binding.spatial_id}'.`, `/bindings/equipment/${index}`));
    if (!ROLES.has(binding.role)) out.push(diag("SPATIAL_BINDING_TYPE", "error", `Rol inválido '${binding.role}'.`, `/bindings/equipment/${index}`));
    if (equipmentSeen.has(binding.spatial_id)) out.push(diag("SPATIAL_BINDING_DUPLICATE", "error", `Vínculo de equipo duplicado '${binding.spatial_id}'.`, `/bindings/equipment/${index}`));
    equipmentSeen.add(binding.spatial_id);
  }
  const quantities = new Set<string>();
  for (const [index, binding] of (bindings.telemetry || []).entries()) {
    if (!placementIds.has(binding.spatial_id)) out.push(diag("SPATIAL_BINDING_ORPHAN", "error", `Telemetría sin colocación '${binding.spatial_id}'.`, `/bindings/telemetry/${index}`));
    if (!AGGREGATIONS.has(binding.aggregation) || !binding.unit) out.push(diag("SPATIAL_BINDING_TYPE", "error", `Telemetría inválida '${binding.binding_id}'.`, `/bindings/telemetry/${index}`));
    if (!(binding.stale_after_ms > 0)) out.push(diag("SPATIAL_BINDING_TYPE", "error", `stale_after_ms inválido en '${binding.binding_id}'.`, `/bindings/telemetry/${index}`));
    const key = `${binding.spatial_id}/${binding.quantity}`;
    if (quantities.has(key)) out.push(diag("SPATIAL_BINDING_DUPLICATE", "error", `Cantidad duplicada '${key}'.`, `/bindings/telemetry/${index}`));
    quantities.add(key);
  }
  for (const [kind, list] of [["alarms", bindings.alarms || []], ["controls", bindings.controls || []]] as const) {
    for (const [index, binding] of list.entries()) {
      if (!placementIds.has(binding.spatial_id)) out.push(diag("SPATIAL_BINDING_ORPHAN", "error", `Vínculo '${kind}' sin colocación '${binding.spatial_id}'.`, `/bindings/${kind}/${index}`));
    }
  }
}

/**
 * Valida el documento completo contra `controlcore.spatial/1`.
 * Devuelve diagnósticos; los de severidad `error` impiden construir la escena.
 */
export function validateSpatialDocument(document: SpatialDocument, catalog: SymbolCatalog): SceneDiagnostic[] {
  const out: SceneDiagnostic[] = [];
  if (!document || document.contract !== "controlcore.spatial/1" || document.schema_version !== 1) {
    return [diag("SPATIAL_SCHEMA_VERSION", "error", "Contrato o versión de esquema no soportados.", "/contract")];
  }
  if (document.units?.length !== "mm" || document.units?.angle !== "deg") {
    out.push(diag("SPATIAL_UNITS", "error", "Las unidades deben ser mm y deg.", "/units"));
  }
  if (document.coordinate_system?.x !== "right" || document.coordinate_system?.y !== "up" || document.coordinate_system?.rotation !== "counterclockwise") {
    out.push(diag("SPATIAL_COORDINATES", "error", "El sistema debe ser x-derecha, y-arriba y rotación antihoraria.", "/coordinate_system"));
  }
  if (!document.spatial_id || !Number.isInteger(document.revision) || document.revision < 0) {
    out.push(diag("SPATIAL_DOCUMENT", "error", "spatial_id o revisión inválidos.", "/spatial_id"));
  }
  for (const key of Object.keys(document)) {
    if (!ROOT_FIELDS.has(key)) out.push(diag("SPATIAL_UNKNOWN_FIELD", "info", `Campo aditivo conservado '${key}'.`, `/${key}`));
  }

  const ids = new Set<string>();
  const frameById = new Map<string, SpatialFrame>();
  const layerIds = new Set<string>();
  const placementIds = new Set<string>();

  for (const [index, layer] of (document.layers || []).entries()) {
    uniqueId(ids, layer.layer_id, `/layers/${index}`, out, "Capa");
    layerIds.add(layer.layer_id);
    if (!LAYER_KINDS.has(layer.kind)) out.push(diag("SPATIAL_LAYER_KIND", "error", `Tipo de capa inválido '${layer.kind}'.`, `/layers/${index}`, layer.layer_id));
    if (!Number.isInteger(layer.order)) out.push(diag("SPATIAL_LAYER_ORDER", "error", `Orden no entero en '${layer.layer_id}'.`, `/layers/${index}`, layer.layer_id));
    if (layer.opacity !== undefined && !(layer.opacity >= 0 && layer.opacity <= 1)) out.push(diag("SPATIAL_LAYER_OPACITY", "error", `Opacidad inválida en '${layer.layer_id}'.`, `/layers/${index}`, layer.layer_id));
  }
  const orders = new Set<number>();
  for (const [index, layer] of (document.layers || []).entries()) {
    if (orders.has(layer.order)) out.push(diag("SPATIAL_DUPLICATE_ORDER", "error", `Orden de capa repetido '${layer.order}'.`, `/layers/${index}`, layer.layer_id));
    orders.add(layer.order);
  }
  for (const kind of ["structure", "equipment"]) {
    if (!(document.layers || []).some((layer) => layer.kind === kind)) {
      out.push(diag("SPATIAL_LAYER_MISSING", "error", `Falta la capa obligatoria '${kind}'.`, "/layers"));
    }
  }

  for (const [index, frame] of (document.frames || []).entries()) {
    frameById.set(frame.frame_id, frame);
    void index;
  }
  validateFrames(document.frames || [], frameById, ids, out);
  validatePlacements(document, catalog, frameById, layerIds, placementIds, ids, out);
  validateRoutes(document, catalog, frameById, layerIds, placementIds, ids, out);
  validateAuxiliary(document, frameById, layerIds, placementIds, ids, out);

  out.push(...validateSymbolCatalog(catalog).map((entry) => ({ ...entry, severity: entry.severity })));
  return out;
}

export { validateSceneContract, validateSymbolCatalog };
