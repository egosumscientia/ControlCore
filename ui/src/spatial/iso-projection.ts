import type {
  Matrix,
  PointMm,
  RectMm,
  SceneItem,
  SpatialScene,
  SymbolCatalog,
} from "./types";

/**
 * CC-UX-03B · Proyección isométrica 2.5D sobre la escena ya resuelta.
 *
 * No crea geometría de dominio ni altera el documento: transforma la escena
 * de renderizado (mm, y-abajo) a un plano isométrico para reutilizar el
 * renderizador SVG, selección, etiquetas, estados y animación existentes.
 * Las cotas volumétricas de los símbolos son ilustrativas.
 */

const C30 = Math.sqrt(3) / 2;
const IDENTITY: Matrix = { a: 1, b: 0, c: 0, d: 1, e: 0, f: 0 };
const round = (value: number) => Math.round(value * 100) / 100;

function project(x: number, y: number): PointMm {
  return { x: round((x - y) * C30), y: round((x + y) * 0.5) };
}

function applyMatrix(matrix: Matrix, point: PointMm): PointMm {
  return {
    x: matrix.a * point.x + matrix.c * point.y + matrix.e,
    y: matrix.b * point.x + matrix.d * point.y + matrix.f,
  };
}

function projectPoint(matrix: Matrix, point: PointMm): PointMm {
  const world = applyMatrix(matrix, point);
  return project(world.x, world.y);
}

function boundsOf(points: PointMm[]): RectMm {
  let minX = Infinity;
  let minY = Infinity;
  let maxX = -Infinity;
  let maxY = -Infinity;
  for (const point of points) {
    minX = Math.min(minX, point.x);
    minY = Math.min(minY, point.y);
    maxX = Math.max(maxX, point.x);
    maxY = Math.max(maxY, point.y);
  }
  if (!Number.isFinite(minX)) return { x: 0, y: 0, width: 1, height: 1 };
  return { x: round(minX), y: round(minY), width: round(maxX - minX), height: round(maxY - minY) };
}

function unionBounds(a: RectMm | null, b: RectMm): RectMm {
  if (!a) return { ...b };
  const x = Math.min(a.x, b.x);
  const y = Math.min(a.y, b.y);
  const right = Math.max(a.x + a.width, b.x + b.width);
  const bottom = Math.max(a.y + a.height, b.y + b.height);
  return { x: round(x), y: round(y), width: round(right - x), height: round(bottom - y) };
}

function rectCorners(rect: RectMm): PointMm[] {
  return [
    { x: rect.x, y: rect.y },
    { x: rect.x + rect.width, y: rect.y },
    { x: rect.x + rect.width, y: rect.y + rect.height },
    { x: rect.x, y: rect.y + rect.height },
  ];
}

function projectRectBounds(matrix: Matrix, rect: RectMm): RectMm {
  return boundsOf(rectCorners(rect).map((corner) => projectPoint(matrix, corner)));
}

function projectGeometry(matrix: Matrix, item: SceneItem): { geometry: SceneItem["geometry"]; bounds: RectMm } {
  if (item.geometry.type === "rect") {
    const rect = item.geometry;
    const points = rectCorners(rect).map((corner) => projectPoint(matrix, corner));
    return {
      geometry: { type: "polygon", points },
      bounds: boundsOf(points),
    };
  }
  const points = item.geometry.points.map((point) => projectPoint(matrix, point));
  return {
    geometry: { type: "polyline", points },
    bounds: boundsOf(points),
  };
}

function projectItem(
  item: SceneItem,
  catalog: SymbolCatalog,
  layerOrder: Map<string, number>,
): SceneItem {
  if (item.kind === "equipment") {
    const anchor = applyMatrix(item.transform, { x: 0, y: 0 });
    const projected = project(anchor.x, anchor.y);
    const symbol = item.symbol_id ? catalog.symbols[item.symbol_id] : undefined;
    const box = symbol?.bbox_mm || { x: -380, y: -300, width: 760, height: 600 };
    const geometry: SceneItem["geometry"] = { type: "rect", x: box.x, y: box.y, width: box.width, height: box.height };
    const bounds: RectMm = {
      x: round(projected.x + box.x),
      y: round(projected.y + box.y),
      width: box.width,
      height: box.height,
    };
    return {
      ...item,
      transform: { ...IDENTITY, e: projected.x, f: projected.y },
      geometry,
      bounds,
      order: layerOrder.get(item.layer_id) ?? item.order,
    };
  }
  if (item.kind === "route") {
    const points = item.geometry.type === "polyline"
      ? item.geometry.points.map((point) => projectPoint(item.transform, point))
      : [];
    const bounds = boundsOf(points);
    return {
      ...item,
      transform: { ...IDENTITY },
      geometry: { type: "polyline", points },
      bounds,
      order: layerOrder.get(item.layer_id) ?? item.order,
    };
  }
  if (item.kind === "annotation") {
    const anchor = applyMatrix(item.transform, { x: 0, y: 0 });
    const projected = project(anchor.x, anchor.y);
    const width = Math.max(240, (item.label || "").length * 90);
    const geometry: SceneItem["geometry"] = { type: "rect", x: -width / 2, y: -40, width, height: 80 };
    return {
      ...item,
      transform: { ...IDENTITY, e: projected.x, f: projected.y },
      geometry,
      bounds: { x: round(projected.x - width / 2), y: round(projected.y - 40), width, height: 80 },
      order: layerOrder.get(item.layer_id) ?? item.order,
    };
  }
  if (item.kind === "aggregate") {
    const matrix = item.transform || IDENTITY;
    const bounds = projectRectBounds(matrix, item.bounds);
    const center = { x: round(bounds.x + bounds.width / 2), y: round(bounds.y + bounds.height / 2) };
    return {
      ...item,
      transform: { ...IDENTITY },
      geometry: { type: "rect", x: bounds.x, y: bounds.y, width: bounds.width, height: bounds.height },
      bounds,
      center,
      order: layerOrder.get(item.layer_id) ?? item.order,
    };
  }
  // level / area / structure
  const projected = projectGeometry(item.transform, item);
  return {
    ...item,
    transform: { ...IDENTITY },
    geometry: projected.geometry,
    bounds: projected.bounds,
    order: layerOrder.get(item.layer_id) ?? item.order,
  };
}

export function toIsometricScene(scene: SpatialScene, catalog: SymbolCatalog): SpatialScene {
  const layers = scene.layers.map((layer) => (
    layer.kind === "connection" ? { ...layer, order: 15 } : { ...layer }
  ));
  const layerOrder = new Map(layers.map((layer) => [String(layer.layer_id || layer.id || ""), layer.order]));
  const items = scene.items.map((item) => projectItem(item, catalog, layerOrder));
  let bounds: RectMm | null = null;
  for (const item of items) bounds = unionBounds(bounds, item.bounds);
  const frameBounds = new Map<string, RectMm>();
  for (const frame of scene.frames) {
    const structure = items.find((item) => item.id === frame.id);
    const projected = structure
      ? structure.bounds
      : projectRectBounds({ ...IDENTITY }, frame.bounds);
    frameBounds.set(frame.id, projected);
  }
  const frames = scene.frames.map((frame) => ({ ...frame, bounds: frameBounds.get(frame.id) || frame.bounds }));
  const levels = scene.levels.map((level) => ({ ...level, bounds: frameBounds.get(level.id) || projectRectBounds({ ...IDENTITY }, level.bounds) }));
  const areas = scene.areas.map((area) => ({ ...area, bounds: frameBounds.get(area.id) || projectRectBounds({ ...IDENTITY }, area.bounds) }));
  return {
    ...scene,
    layers,
    items,
    frames,
    levels,
    areas,
    bounds: bounds || projectRectBounds({ ...IDENTITY }, scene.bounds),
  };
}
