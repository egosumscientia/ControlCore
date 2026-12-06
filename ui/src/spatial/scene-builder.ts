import { core } from "./vendor/core";
import { resolveSymbol, validateSpatialDocument } from "./validation";
import type {
  Matrix,
  PointMm,
  RectMm,
  SceneItem,
  SpatialAnnotation,
  SpatialDocument,
  SpatialFrame,
  SpatialLayer,
  SpatialPlacement,
  SpatialRoute,
  SpatialScene,
  SymbolCatalog,
} from "./types";

export { validateSpatialDocument, validateSymbolCatalog, validateSceneContract } from "./validation";
export { resolveSymbol } from "./validation";

type GeometryApi = {
  compose(a: Matrix, b: Matrix): Matrix;
  translation(x: number, y: number): Matrix;
  rotationDegrees(deg: number): Matrix;
  apply(m: Matrix, p: PointMm): PointMm;
  transformBounds(m: Matrix, r: RectMm): RectMm;
  boundsOfPoints(points: PointMm[]): RectMm;
  unionBounds(a: RectMm, b: RectMm): RectMm;
  expandBounds(r: RectMm, amount: number): RectMm;
};

type SceneCoreApi = {
  frameMatrices(frames: SpatialFrame[]): Map<string, Matrix>;
  ancestors(frameId: string, byId: Map<string, SpatialFrame>): SpatialFrame[];
  aggregateItem(args: Record<string, unknown>): SceneItem;
  lodForScale(scale: number, thresholds: number[]): number;
  validateThresholds(thresholds: number[]): number[];
  SpatialContractError: new (code: string, message: string, details?: unknown) => Error;
};

const G = core.geometry as unknown as GeometryApi;
const SC = core.sceneCore as unknown as SceneCoreApi;

const REQUIRED_LAYERS: SpatialLayer[] = [
  { layer_id: "structure", name: "Estructura", kind: "structure", order: 10, visible: true, locked: false },
  { layer_id: "equipment", name: "Equipos", kind: "equipment", order: 20, visible: true, locked: false },
  { layer_id: "connection", name: "Conexiones", kind: "connection", order: 30, visible: true, locked: false },
  { layer_id: "annotation", name: "Anotaciones", kind: "annotation", order: 40, visible: true, locked: false },
  { layer_id: "overlay", name: "Estados", kind: "overlay", order: 50, visible: true, locked: false },
  { layer_id: "diagnostic", name: "Diagnóstico", kind: "diagnostic", order: 60, visible: true, locked: false },
];


function normaliseLayers(document: SpatialDocument): SpatialLayer[] {
  const layers = (document.layers || []).map((layer) => ({ ...layer, id: layer.layer_id }));
  for (const required of REQUIRED_LAYERS) {
    if (!layers.some((layer) => layer.kind === required.kind)) {
      layers.push({ ...required, id: required.layer_id, order: required.order + layers.length });
    }
  }
  return layers.sort((a, b) => a.order - b.order || a.layer_id.localeCompare(b.layer_id));
}

function layerFor(layers: SpatialLayer[], kind: SpatialLayer["kind"]): SpatialLayer {
  const found = layers.find((layer) => layer.kind === kind);
  if (!found) throw new Error(`Capa inexistente '${kind}'.`);
  return found;
}

function frameContext(frameId: string, frameById: Map<string, SpatialFrame>): { levelId: string | null; areaId: string | null } {
  const chain = SC.ancestors(frameId, frameById);
  const levelId = chain.find((frame) => frame.kind === "level")?.frame_id || null;
  const areaId = chain.find((frame) => frame.kind === "area")?.frame_id || null;
  return { levelId, areaId };
}

function structureItem(frame: SpatialFrame, matrix: Matrix, layer: SpatialLayer, levelId: string | null, areaId: string | null): SceneItem {
  const extent = frame.extent_mm || { x: 0, y: 0, width: 4000, height: 3000 };
  const geometry = { type: "rect" as const, ...extent };
  const bounds = G.transformBounds(matrix, G.boundsOfPoints([{ x: extent.x, y: extent.y }, { x: extent.x + extent.width, y: extent.y + extent.height }]));
  const kind = frame.kind === "area" ? "area" : "level";
  const label = frame.name || frame.frame_id;
  return {
    id: frame.frame_id,
    kind,
    layer_id: layer.layer_id,
    layer_kind: layer.kind,
    order: layer.order,
    transform: matrix,
    geometry,
    bounds,
    label,
    accessible_label: `${kind === "level" ? "Nivel" : "Área"} ${label}`,
    symbol_id: null,
    status: null,
    entity_ref: null,
    spatial_ref: { kind, id: frame.frame_id },
    frame_id: frame.frame_id,
    level_id: levelId,
    area_id: areaId,
    lod_min: 0,
    lod_max: 3,
    selectable: true,
    provenance: null,
    metadata: { frame_kind: frame.kind },
  };
}

function placementItem(placement: SpatialPlacement, matrix: Matrix, layer: SpatialLayer, catalog: SymbolCatalog, levelId: string | null, areaId: string | null): SceneItem {
  const symbol = resolveSymbol(placement, catalog);
  const local = G.compose(G.translation(placement.anchor_mm.x, placement.anchor_mm.y), G.rotationDegrees(placement.rotation_deg || 0));
  const transform = G.compose(matrix, local);
  const geometry = { type: "rect" as const, ...placement.footprint_mm };
  const bounds = G.transformBounds(transform, G.boundsOfPoints([
    { x: geometry.x, y: geometry.y },
    { x: geometry.x + geometry.width, y: geometry.y + geometry.height },
  ]));
  const label = typeof placement.metadata?.label === "string" ? placement.metadata.label : `${symbol.definition.label} ${placement.placement_id}`;
  const status = typeof placement.metadata?.status === "string" ? placement.metadata.status : "unknown";
  return {
    id: placement.placement_id,
    kind: "equipment",
    layer_id: layer.layer_id,
    layer_kind: layer.kind,
    order: placement.z_index ?? layer.order,
    transform,
    geometry,
    bounds,
    label,
    accessible_label: `${label}, ${symbol.definition.label}, ${status}`,
    symbol_id: symbol.definition.id,
    symbol_label: symbol.definition.label,
    status,
    entity_ref: placement.equipment_ref ? { kind: "equipment", id: placement.equipment_ref } : null,
    spatial_ref: null,
    frame_id: placement.frame_id,
    level_id: levelId,
    area_id: areaId,
    lod_min: 0,
    lod_max: 3,
    selectable: true,
    provenance: placement.provenance || null,
    metadata: placement.metadata || null,
  };
}

function routeItem(route: SpatialRoute, layer: SpatialLayer): SceneItem {
  const points = route.waypoints_mm;
  const bounds = G.boundsOfPoints(points);
  const label = typeof route.provenance?.source_ref === "string" ? route.provenance.source_ref : `Ruta ${route.route_id}`;
  return {
    id: route.route_id,
    kind: "route",
    layer_id: layer.layer_id,
    layer_kind: layer.kind,
    order: layer.order,
    transform: { a: 1, b: 0, c: 0, d: 1, e: 0, f: 0 },
    geometry: { type: "polyline", points },
    bounds,
    label,
    accessible_label: `Ruta ${route.connection_type} ${route.route_id}`,
    symbol_id: null,
    status: null,
    entity_ref: route.functional_connection_ref ? { kind: "connection", id: route.functional_connection_ref } : null,
    spatial_ref: null,
    frame_id: null,
    level_id: null,
    area_id: null,
    lod_min: 0,
    lod_max: 3,
    selectable: false,
    provenance: route.provenance || null,
    metadata: { domain: route.domain, connection_type: route.connection_type, bus_ref: route.bus_ref },
  };
}

function annotationItem(annotation: SpatialAnnotation, matrix: Matrix, layer: SpatialLayer, levelId: string | null, areaId: string | null): SceneItem {
  const width = Math.max(800, annotation.text.length * 180);
  const height = 400;
  const transform = G.compose(matrix, G.compose(G.translation(annotation.anchor_mm.x, annotation.anchor_mm.y), G.rotationDegrees(annotation.rotation_deg || 0)));
  const geometry = { type: "rect" as const, x: 0, y: -height / 2, width, height };
  return {
    id: annotation.annotation_id,
    kind: "annotation",
    layer_id: layer.layer_id,
    layer_kind: layer.kind,
    order: layer.order,
    transform,
    geometry,
    bounds: G.transformBounds(transform, G.boundsOfPoints([{ x: 0, y: -height / 2 }, { x: width, y: height / 2 }])),
    label: annotation.text,
    accessible_label: `Anotación: ${annotation.text}`,
    symbol_id: null,
    status: null,
    entity_ref: null,
    spatial_ref: null,
    frame_id: annotation.frame_id,
    level_id: levelId,
    area_id: areaId,
    lod_min: 2,
    lod_max: 3,
    selectable: false,
    provenance: null,
    metadata: { annotation_kind: annotation.kind },
  };
}

export function buildScene(document: SpatialDocument, catalog: SymbolCatalog, options: { scale?: number; lodThresholds?: [number, number, number] } = {}): SpatialScene {
  const diagnostics = validateSpatialDocument(document, catalog);
  const errors = diagnostics.filter((entry) => entry.severity === "error");
  if (errors.length) {
    const ErrorCtor = SC.SpatialContractError;
    throw new ErrorCtor(errors[0].code, errors[0].message, errors);
  }
  const layers = normaliseLayers(document);
  const structureLayer = layerFor(layers, "structure");
  const equipmentLayer = layerFor(layers, "equipment");
  const connectionLayer = layerFor(layers, "connection");
  const annotationLayer = layerFor(layers, "annotation");
  const frameById = new Map(document.frames.map((frame) => [frame.frame_id, frame]));
  const matrices = SC.frameMatrices(document.frames);
  const items: SceneItem[] = [];

  for (const frame of document.frames) {
    if (frame.kind !== "level" && frame.kind !== "area") continue;
    const matrix = matrices.get(frame.frame_id);
    if (!matrix) continue;
    const context = frameContext(frame.frame_id, frameById);
    items.push(structureItem(frame, matrix, structureLayer, context.levelId, context.areaId));
  }

  for (const placement of document.placements) {
    const matrix = matrices.get(placement.frame_id);
    if (!matrix) continue;
    const context = frameContext(placement.frame_id, frameById);
    items.push(placementItem(placement, matrix, equipmentLayer, catalog, context.levelId, context.areaId));
  }

  for (const route of document.routes) items.push(routeItem(route, connectionLayer));

  for (const annotation of document.annotations) {
    const matrix = matrices.get(annotation.frame_id);
    if (!matrix) continue;
    const context = frameContext(annotation.frame_id, frameById);
    items.push(annotationItem(annotation, matrix, annotationLayer, context.levelId, context.areaId));
  }

  const levels: SpatialScene["levels"] = document.frames
    .filter((frame) => frame.kind === "level")
    .map((frame, index) => {
      const bounds = items.find((item) => item.id === frame.frame_id)?.bounds || { x: 0, y: 0, width: 4000, height: 3000 };
      return {
        id: frame.frame_id,
        parent: frame.parent_id ?? null,
        kind: frame.kind,
        label: frame.name || frame.frame_id,
        level: frame.elevation_mm ?? index * 3000,
        bounds,
      };
    })
    .sort((a, b) => a.level - b.level || a.id.localeCompare(b.id));

  const areas: SpatialScene["areas"] = document.frames
    .filter((frame) => frame.kind === "area")
    .map((frame) => ({
      id: frame.frame_id,
      label: frame.name || frame.frame_id,
      bounds: items.find((item) => item.id === frame.frame_id)?.bounds || { x: 0, y: 0, width: 2000, height: 1500 },
    }));

  const equipment = items.filter((item) => item.kind === "equipment");
  const levelAggregates = levels.map((level) => {
    const count = equipment.filter((item) => item.level_id === level.id).length;
    return SC.aggregateItem({
      id: `aggregate:level:${level.id}`,
      layer: structureLayer,
      label: level.label,
      accessibleLabel: `Nivel ${level.label}, ${count} equipos`,
      bounds: level.bounds,
      count,
      frameId: level.id,
      spatialRef: { kind: "level", id: level.id },
      groupKind: "level",
    });
  });
  const areaAggregates = areas.map((area) => {
    const count = equipment.filter((item) => item.area_id === area.id).length;
    return SC.aggregateItem({
      id: `aggregate:area:${area.id}`,
      layer: structureLayer,
      label: area.label,
      accessibleLabel: `Área ${area.label}, ${count} equipos`,
      bounds: area.bounds,
      count,
      frameId: null,
      spatialRef: { kind: "area", id: area.id },
      groupKind: "area",
    });
  });
  let siteBounds: RectMm | null = null;
  for (const level of levels) siteBounds = siteBounds ? G.unionBounds(siteBounds, level.bounds) : level.bounds;
  const siteAggregate = siteBounds ? SC.aggregateItem({
    id: "aggregate:site",
    layer: structureLayer,
    label: document.title || document.spatial_id,
    accessibleLabel: `Instalación ${document.title || document.spatial_id}, ${equipment.length} equipos`,
    bounds: siteBounds,
    count: equipment.length,
    frameId: null,
    spatialRef: { kind: "site", id: document.spatial_id },
    groupKind: "site",
  }) : null;

  let bounds: RectMm | null = null;
  for (const item of items) bounds = bounds ? G.unionBounds(bounds, item.bounds) : item.bounds;
  bounds = bounds ? G.expandBounds(bounds, 200) : { x: 0, y: 0, width: 1000, height: 1000 };

  const thresholds = SC.validateThresholds(options.lodThresholds || [0.00035, 0.0008, 0.0025]);
  const level = SC.lodForScale(options.scale ?? 0.12, thresholds);
  const frames: SpatialScene["frames"] = document.frames.map((frame) => {
    const bounds = items.find((item) => item.id === frame.frame_id)?.bounds || { x: 0, y: 0, width: 0, height: 0 };
    return {
      id: frame.frame_id,
      parent: frame.parent_id ?? null,
      kind: frame.kind,
      label: frame.name || frame.frame_id,
      level: frame.elevation_mm ?? 0,
      bounds,
    };
  });

  return {
    contract_version: "controlcore.scene/1",
    contract: "controlcore.scene/1",
    schema_version: 1,
    source: {
      contract: "controlcore.spatial/1",
      spatial_id: document.spatial_id,
      revision: document.revision,
      digest: document.integrity?.digest || "",
    },
    units: { length: "mm", angle: "deg" },
    layers,
    items,
    frames,
    levels,
    areas,
    bounds,
    level_aggregates: levelAggregates,
    area_aggregates: areaAggregates,
    group_aggregates: [],
    site_aggregate: siteAggregate,
    lod: { thresholds_px_per_mm: thresholds as [number, number, number], level },
    diagnostics,
    stats: {
      frames: document.frames.length,
      placements: document.placements.length,
      routes: document.routes.length,
      annotations: document.annotations.length,
      items: items.length,
    },
    integrity: document.integrity || { algorithm: "SHA-256", digest: "" },
  };
}

function flipRect(rect: RectMm): RectMm {
  return { x: rect.x, y: -(rect.y + rect.height), width: rect.width, height: rect.height };
}

function flipMatrix(matrix: Matrix): Matrix {
  return { a: matrix.a, b: -matrix.b, c: -matrix.c, d: matrix.d, e: matrix.e, f: -matrix.f };
}

function flipGeometry(item: SceneItem): SceneItem["geometry"] {
  if (item.geometry.type === "rect") return { ...item.geometry, y: -(item.geometry.y + item.geometry.height) };
  return { ...item.geometry, points: item.geometry.points.map((point) => ({ x: point.x, y: -point.y })) };
}

function flipItem(item: SceneItem): SceneItem {
  return {
    ...item,
    transform: flipMatrix(item.transform),
    geometry: flipGeometry(item),
    bounds: flipRect(item.bounds),
    center: item.center ? { x: item.center.x, y: -item.center.y } : undefined,
  };
}

/**
 * Convierte la escena de contrato (mm, y-arriba) al espacio de renderizado
 * (mm, y-abajo de SVG). La inversión se aplica una sola vez, aquí.
 */
export function toRenderScene(scene: SpatialScene): SpatialScene {
  return {
    ...scene,
    items: scene.items.map(flipItem),
    frames: scene.frames.map((frame) => ({ ...frame, bounds: flipRect(frame.bounds) })),
    levels: scene.levels.map((level) => ({ ...level, bounds: flipRect(level.bounds) })),
    areas: scene.areas.map((area) => ({ ...area, bounds: flipRect(area.bounds) })),
    bounds: flipRect(scene.bounds),
    level_aggregates: scene.level_aggregates.map(flipItem),
    area_aggregates: scene.area_aggregates.map(flipItem),
    group_aggregates: scene.group_aggregates.map(flipItem),
    site_aggregate: scene.site_aggregate ? flipItem(scene.site_aggregate) : null,
  };
}
