import { catalogEntry, portsForSymbol } from "./catalog";
import { normalizeSpatialDocument, roundAngle, sealSpatialDocument } from "./contracts";
import type {
  PointMm,
  RectMm,
  SpatialDocument,
  SpatialLayer,
  SpatialPlacement,
  SpatialRoute,
  SymbolCatalog,
} from "./types";

export type ChangeOrigin = "human" | "import" | "generation";

export type SceneChange = {
  type: string;
  ids: string[];
  origin: ChangeOrigin;
  before?: unknown;
  after?: unknown;
};

export type EditResult = { document: SpatialDocument; change: SceneChange };

export type SnapOptions = { gridMm?: number; snap?: boolean; angleStepDeg?: number };

const MAX_UNDO = 100;

function clone<T>(value: T): T {
  return structuredClone(value);
}

function bump(document: SpatialDocument): SpatialDocument {
  return sealSpatialDocument({ ...document, revision: document.revision + 1 });
}

function layerOf(document: SpatialDocument, layerId: string): SpatialLayer | undefined {
  return document.layers.find((layer) => layer.layer_id === layerId);
}

export class EditorError extends Error {
  code: string;
  constructor(code: string, message: string) {
    super(message);
    this.code = code;
    this.name = "EditorError";
  }
}

export function assertEditable(document: SpatialDocument, placementIds: string[]): SpatialPlacement[] {
  const placements: SpatialPlacement[] = [];
  for (const id of placementIds) {
    const placement = document.placements.find((entry) => entry.placement_id === id);
    if (!placement) throw new EditorError("SPATIAL_PLACEMENT_MISSING", `Colocación inexistente '${id}'.`);
    const layer = layerOf(document, placement.layer_id);
    if (layer?.locked) throw new EditorError("SPATIAL_LAYER_LOCKED", `La capa '${layer.layer_id}' está bloqueada.`);
    placements.push(placement);
  }
  return placements;
}

export function snapValue(value: number, options: SnapOptions = {}): number {
  const grid = options.gridMm ?? 10;
  if (options.snap === false || grid <= 0) return Math.round(value);
  return Math.round(value / grid) * grid;
}

export function snapPoint(point: PointMm, options: SnapOptions = {}): PointMm {
  return { x: snapValue(point.x, options), y: snapValue(point.y, options) };
}

export function snapAngle(angle: number, options: SnapOptions = {}): number {
  const step = options.angleStepDeg ?? 15;
  if (options.snap === false || step <= 0) return roundAngle(angle);
  return roundAngle(Math.round(angle / step) * step);
}

function extentOf(placement: SpatialPlacement): RectMm {
  return {
    x: placement.anchor_mm.x + placement.footprint_mm.x,
    y: placement.anchor_mm.y + placement.footprint_mm.y,
    width: placement.footprint_mm.width,
    height: placement.footprint_mm.height,
  };
}

export function movePlacements(
  document: SpatialDocument,
  placementIds: string[],
  dx: number,
  dy: number,
  options: SnapOptions = {},
): EditResult {
  assertEditable(document, placementIds);
  const next = normalizeSpatialDocument(clone(document));
  const dxSnap = snapValue(dx, options);
  const dySnap = snapValue(dy, options);
  const ids = new Set(placementIds);
  for (const placement of next.placements) {
    if (!ids.has(placement.placement_id)) continue;
    placement.anchor_mm = { x: snapValue(placement.anchor_mm.x + dxSnap, options), y: snapValue(placement.anchor_mm.y + dySnap, options) };
  }
  return {
    document: bump(next),
    change: { type: "move", ids: [...ids], origin: "human", before: { dx, dy }, after: { dxMm: dxSnap, dyMm: dySnap } },
  };
}

export function rotatePlacements(
  document: SpatialDocument,
  placementIds: string[],
  deltaDeg: number,
  options: SnapOptions = {},
): EditResult {
  assertEditable(document, placementIds);
  const next = normalizeSpatialDocument(clone(document));
  const delta = snapAngle(deltaDeg, options);
  const ids = new Set(placementIds);
  for (const placement of next.placements) {
    if (!ids.has(placement.placement_id)) continue;
    placement.rotation_deg = roundAngle((placement.rotation_deg || 0) + delta);
  }
  return {
    document: bump(next),
    change: { type: "rotate", ids: [...ids], origin: "human", before: { deltaDeg }, after: { deltaDeg: delta } },
  };
}

export function resizePlacement(
  document: SpatialDocument,
  placementId: string,
  factorX: number,
  factorY = factorX,
): EditResult {
  const [placement] = assertEditable(document, [placementId]);
  const next = normalizeSpatialDocument(clone(document));
  const target = next.placements.find((entry) => entry.placement_id === placementId)!;
  const factor = Math.max(0.1, factorX);
  const factorVert = Math.max(0.1, factorY);
  target.footprint_mm = {
    x: target.footprint_mm.x,
    y: target.footprint_mm.y,
    width: Math.max(1, Math.round(placement.footprint_mm.width * factor)),
    height: Math.max(1, Math.round(placement.footprint_mm.height * factorVert)),
  };
  return {
    document: bump(next),
    change: { type: "resize", ids: [placementId], origin: "human", before: placement.footprint_mm, after: target.footprint_mm },
  };
}

export type AlignMode = "left" | "right" | "top" | "bottom" | "center_x" | "center_y";

export function alignPlacements(document: SpatialDocument, placementIds: string[], mode: AlignMode): EditResult {
  const placements = assertEditable(document, placementIds);
  if (placements.length < 2) throw new EditorError("SPATIAL_ALIGN_MIN", "Se requieren al menos dos colocaciones.");
  const next = normalizeSpatialDocument(clone(document));
  const targets = placements.map(extentOf);
  const minX = Math.min(...targets.map((rect) => rect.x));
  const maxX = Math.max(...targets.map((rect) => rect.x + rect.width));
  const minY = Math.min(...targets.map((rect) => rect.y));
  const maxY = Math.max(...targets.map((rect) => rect.y + rect.height));
  for (const placement of next.placements) {
    if (!placementIds.includes(placement.placement_id)) continue;
    const extent = extentOf(placement);
    if (mode === "left") placement.anchor_mm.x += minX - extent.x;
    if (mode === "right") placement.anchor_mm.x += maxX - (extent.x + extent.width);
    if (mode === "top") placement.anchor_mm.y += maxY - (extent.y + extent.height);
    if (mode === "bottom") placement.anchor_mm.y += minY - extent.y;
    if (mode === "center_x") placement.anchor_mm.x += (minX + maxX) / 2 - (extent.x + extent.width / 2);
    if (mode === "center_y") placement.anchor_mm.y += (minY + maxY) / 2 - (extent.y + extent.height / 2);
    placement.anchor_mm = { x: Math.round(placement.anchor_mm.x), y: Math.round(placement.anchor_mm.y) };
  }
  return {
    document: bump(next),
    change: { type: `align:${mode}`, ids: [...placementIds], origin: "human", before: targets, after: next.placements.filter((entry) => placementIds.includes(entry.placement_id)).map(extentOf) },
  };
}

export function distributePlacements(document: SpatialDocument, placementIds: string[], axis: "x" | "y"): EditResult {
  const placements = assertEditable(document, placementIds);
  if (placements.length < 3) throw new EditorError("SPATIAL_DISTRIBUTE_MIN", "Se requieren al menos tres colocaciones.");
  const next = normalizeSpatialDocument(clone(document));
  const ordered = [...placements].sort((left, right) => left.anchor_mm[axis] - right.anchor_mm[axis]);
  const first = ordered[0].anchor_mm[axis];
  const last = ordered[ordered.length - 1].anchor_mm[axis];
  const step = (last - first) / (ordered.length - 1);
  for (const [index, source] of ordered.entries()) {
    const target = next.placements.find((entry) => entry.placement_id === source.placement_id)!;
    target.anchor_mm[axis] = Math.round(first + step * index);
  }
  return {
    document: bump(next),
    change: { type: `distribute:${axis}`, ids: ordered.map((entry) => entry.placement_id), origin: "human" },
  };
}

function uniqueId(base: string, existing: Set<string>): string {
  let candidate = `${base}:copy`;
  let index = 2;
  while (existing.has(candidate)) {
    candidate = `${base}:copy-${index}`;
    index += 1;
  }
  return candidate;
}

export function duplicatePlacements(document: SpatialDocument, placementIds: string[], offsetMm = 500): EditResult {
  const sources = assertEditable(document, placementIds);
  const next = normalizeSpatialDocument(clone(document));
  const existing = new Set(next.placements.map((entry) => entry.placement_id));
  const mapping = new Map<string, string>();
  for (const source of sources) {
    const id = uniqueId(source.placement_id, existing);
    existing.add(id);
    mapping.set(source.placement_id, id);
    next.placements.push({
      ...clone(source),
      placement_id: id,
      equipment_ref: undefined,
      anchor_mm: { x: source.anchor_mm.x + offsetMm, y: source.anchor_mm.y + offsetMm },
      metadata: { ...(source.metadata || {}), label: `${source.metadata?.label || source.placement_id} (copia)` },
      provenance: { origin: "manual", source_ref: source.placement_id },
    });
  }
  return {
    document: bump(next),
    change: { type: "duplicate", ids: [...mapping.values()], origin: "human", before: [...mapping.keys()] },
  };
}

export function deletePlacements(document: SpatialDocument, placementIds: string[]): EditResult {
  assertEditable(document, placementIds);
  const next = normalizeSpatialDocument(clone(document));
  const ids = new Set(placementIds);
  next.placements = next.placements.filter((entry) => !ids.has(entry.placement_id));
  next.routes = next.routes.filter((route) =>
    !(route.from.kind === "port" && ids.has(route.from.placement_id))
    && !(route.to.kind === "port" && ids.has(route.to.placement_id)));
  next.groups = next.groups.map((group) => ({ ...group, placement_ids: group.placement_ids.filter((id) => !ids.has(id)) }));
  next.bindings = {
    equipment: next.bindings.equipment.filter((entry) => !ids.has(entry.spatial_id)),
    telemetry: next.bindings.telemetry.filter((entry) => !ids.has(entry.spatial_id)),
    alarms: next.bindings.alarms.filter((entry) => !ids.has(entry.spatial_id)),
    controls: next.bindings.controls.filter((entry) => !ids.has(entry.spatial_id)),
  };
  return { document: bump(next), change: { type: "delete", ids: [...ids], origin: "human" } };
}

export function renamePlacement(document: SpatialDocument, placementId: string, label: string): EditResult {
  assertEditable(document, [placementId]);
  const next = normalizeSpatialDocument(clone(document));
  const target = next.placements.find((entry) => entry.placement_id === placementId)!;
  const before = target.metadata?.label;
  target.metadata = { ...(target.metadata || {}), label };
  return { document: bump(next), change: { type: "rename", ids: [placementId], origin: "human", before, after: label } };
}

function requireRoute(document: SpatialDocument, routeId: string): SpatialRoute {
  const route = document.routes.find((entry) => entry.route_id === routeId);
  if (!route) throw new EditorError("SPATIAL_ROUTE_MISSING", `Ruta inexistente '${routeId}'.`);
  return route;
}

export function updateRouteWaypoint(document: SpatialDocument, routeId: string, index: number, point: PointMm, options: SnapOptions = {}): EditResult {
  const route = requireRoute(document, routeId);
  if (index < 0 || index >= route.waypoints_mm.length) throw new EditorError("SPATIAL_ROUTE_POINT", "Índice de punto inválido.");
  const next = normalizeSpatialDocument(clone(document));
  const target = next.routes.find((entry) => entry.route_id === routeId)!;
  target.waypoints_mm[index] = snapPoint(point, options);
  return { document: bump(next), change: { type: "route:move-point", ids: [routeId], origin: "human", before: route.waypoints_mm[index], after: target.waypoints_mm[index] } };
}

export function addRouteWaypoint(document: SpatialDocument, routeId: string, index: number, point: PointMm, options: SnapOptions = {}): EditResult {
  const route = requireRoute(document, routeId);
  const next = normalizeSpatialDocument(clone(document));
  const target = next.routes.find((entry) => entry.route_id === routeId)!;
  const bounded = Math.max(0, Math.min(target.waypoints_mm.length, index));
  target.waypoints_mm.splice(bounded, 0, snapPoint(point, options));
  return { document: bump(next), change: { type: "route:add-point", ids: [routeId], origin: "human", before: route.waypoints_mm.length, after: target.waypoints_mm.length } };
}

export function removeRouteWaypoint(document: SpatialDocument, routeId: string, index: number): EditResult {
  const route = requireRoute(document, routeId);
  if (route.waypoints_mm.length <= 2) throw new EditorError("SPATIAL_ROUTE_DEGENERATE", "Una ruta debe conservar al menos dos puntos.");
  if (index <= 0 || index >= route.waypoints_mm.length - 1) throw new EditorError("SPATIAL_ROUTE_POINT", "No se pueden eliminar los extremos de la ruta.");
  const next = normalizeSpatialDocument(clone(document));
  const target = next.routes.find((entry) => entry.route_id === routeId)!;
  target.waypoints_mm.splice(index, 1);
  return { document: bump(next), change: { type: "route:remove-point", ids: [routeId], origin: "human", before: route.waypoints_mm.length, after: target.waypoints_mm.length } };
}

export function rebindRoute(
  document: SpatialDocument,
  catalog: SymbolCatalog,
  routeId: string,
  end: "from" | "to",
  placementId: string,
  portId: string,
): EditResult {
  const route = requireRoute(document, routeId);
  const placement = document.placements.find((entry) => entry.placement_id === placementId);
  if (!placement) throw new EditorError("SPATIAL_PLACEMENT_MISSING", `Colocación inexistente '${placementId}'.`);
  const symbolId = placement.symbol_id || placement.catalog_ref || catalogEntry(catalog, placement.catalog_ref)?.symbol_id;
  const port = portsForSymbol(catalog, symbolId).find((entry) => entry.port_id === portId);
  if (!port) throw new EditorError("SPATIAL_PORT_MISSING", `Puerto inexistente '${placementId}/${portId}'.`);
  if (port.domain !== route.domain || !port.connection_types.includes(route.connection_type)) {
    throw new EditorError("SPATIAL_PORT_DOMAIN_MISMATCH", `El puerto '${portId}' no admite '${route.domain}/${route.connection_type}'.`);
  }
  const next = normalizeSpatialDocument(clone(document));
  const target = next.routes.find((entry) => entry.route_id === routeId)!;
  const before = { ...target[end] };
  target[end] = { kind: "port", placement_id: placementId, port_id: portId };
  return { document: bump(next), change: { type: "route:rebind", ids: [routeId], origin: "human", before, after: target[end] } };
}

export function setLayerVisibility(document: SpatialDocument, layerId: string, visible: boolean): EditResult {
  const next = normalizeSpatialDocument(clone(document));
  const layer = next.layers.find((entry) => entry.layer_id === layerId);
  if (!layer) throw new EditorError("SPATIAL_LAYER_MISSING", `Capa inexistente '${layerId}'.`);
  const before = layer.visible;
  layer.visible = visible;
  return { document: bump(next), change: { type: "layer:visibility", ids: [layerId], origin: "human", before, after: visible } };
}

export function setLayerLocked(document: SpatialDocument, layerId: string, locked: boolean): EditResult {
  const next = normalizeSpatialDocument(clone(document));
  const layer = next.layers.find((entry) => entry.layer_id === layerId);
  if (!layer) throw new EditorError("SPATIAL_LAYER_MISSING", `Capa inexistente '${layerId}'.`);
  layer.locked = locked;
  return { document: bump(next), change: { type: "layer:lock", ids: [layerId], origin: "human", before: !locked, after: locked } };
}

export function reorderLayer(document: SpatialDocument, layerId: string, order: number): EditResult {
  const next = normalizeSpatialDocument(clone(document));
  const layer = next.layers.find((entry) => entry.layer_id === layerId);
  if (!layer) throw new EditorError("SPATIAL_LAYER_MISSING", `Capa inexistente '${layerId}'.`);
  if (next.layers.some((entry) => entry.layer_id !== layerId && entry.order === order)) {
    throw new EditorError("SPATIAL_DUPLICATE_ORDER", `Orden de capa repetido '${order}'.`);
  }
  layer.order = order;
  return { document: bump(next), change: { type: "layer:order", ids: [layerId], origin: "human" } };
}

export function groupPlacements(document: SpatialDocument, placementIds: string[], groupId: string, name: string): EditResult {
  assertEditable(document, placementIds);
  const next = normalizeSpatialDocument(clone(document));
  if (next.groups.some((group) => group.group_id === groupId)) throw new EditorError("SPATIAL_GROUP_DUPLICATE", `Grupo existente '${groupId}'.`);
  next.groups.push({ group_id: groupId, name, placement_ids: [...placementIds], layer_id: "equipment" });
  return { document: bump(next), change: { type: "group", ids: [groupId], origin: "human" } };
}

export class DocumentHistory {
  private undoStack: SpatialDocument[] = [];
  private redoStack: SpatialDocument[] = [];
  private changes: SceneChange[] = [];
  readonly max: number;

  constructor(initial: SpatialDocument, max = MAX_UNDO) {
    this.max = max;
    this.undoStack.push(clone(initial));
  }

  get current(): SpatialDocument {
    return this.undoStack[this.undoStack.length - 1];
  }

  get canUndo(): boolean { return this.undoStack.length > 1; }
  get canRedo(): boolean { return this.redoStack.length > 0; }
  get depth(): number { return this.undoStack.length - 1; }
  get lastChange(): SceneChange | null { return this.changes[this.changes.length - 1] || null; }

  estimateBytes(): number {
    return new TextEncoder().encode(JSON.stringify(this.undoStack)).length;
  }

  commit(document: SpatialDocument, change: SceneChange): SpatialDocument {
    if (this.undoStack.length > this.max) this.undoStack.shift();
    this.undoStack.push(clone(document));
    this.changes.push(change);
    if (this.changes.length > this.max) this.changes.shift();
    this.redoStack = [];
    return document;
  }

  undo(): SpatialDocument | null {
    if (!this.canUndo) return null;
    const current = this.undoStack.pop()!;
    this.redoStack.push(current);
    return this.current;
  }

  redo(): SpatialDocument | null {
    if (!this.redoStack.length) return null;
    const next = this.redoStack.pop()!;
    this.undoStack.push(next);
    return next;
  }

  reset(document: SpatialDocument): void {
    this.undoStack = [clone(document)];
    this.redoStack = [];
    this.changes = [];
  }
}
