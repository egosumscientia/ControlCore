/*
 * ControlCore · núcleo espacial · geometry
 * Utilidades afines 2D independientes del dominio eléctrico.
 * Contrato interno de la presentación; no conoce Network, Flow ni FastAPI.
 */
(function (global) {
  "use strict";

  const NS = global.ControlCoreSpatialCore = global.ControlCoreSpatialCore || {};
  const EPSILON = 1e-9;

  function clean(value) {
    return Math.abs(value) < EPSILON ? 0 : value;
  }

  const IDENTITY = Object.freeze({ a: 1, b: 0, c: 0, d: 1, e: 0, f: 0 });

  function translation(x, y) {
    return { a: 1, b: 0, c: 0, d: 1, e: clean(x), f: clean(y) };
  }

  function rotationDegrees(degrees) {
    const radians = (degrees * Math.PI) / 180;
    const cos = Math.cos(radians);
    const sin = Math.sin(radians);
    return { a: clean(cos), b: clean(sin), c: clean(-sin), d: clean(cos), e: 0, f: 0 };
  }

  function scaling(factor) {
    return { a: factor, b: 0, c: 0, d: factor, e: 0, f: 0 };
  }

  /** Compone dos matrices afines: devuelve parent ∘ child. */
  function compose(parent, child) {
    return {
      a: clean(parent.a * child.a + parent.c * child.b),
      b: clean(parent.b * child.a + parent.d * child.b),
      c: clean(parent.a * child.c + parent.c * child.d),
      d: clean(parent.b * child.c + parent.d * child.d),
      e: clean(parent.a * child.e + parent.c * child.f + parent.e),
      f: clean(parent.b * child.e + parent.d * child.f + parent.f),
    };
  }

  function apply(matrix, point) {
    return {
      x: clean(matrix.a * point.x + matrix.c * point.y + matrix.e),
      y: clean(matrix.b * point.x + matrix.d * point.y + matrix.f),
    };
  }

  function invert(matrix) {
    const determinant = matrix.a * matrix.d - matrix.b * matrix.c;
    if (Math.abs(determinant) < EPSILON) return null;
    return {
      a: clean(matrix.d / determinant),
      b: clean(-matrix.b / determinant),
      c: clean(-matrix.c / determinant),
      d: clean(matrix.a / determinant),
      e: clean((matrix.c * matrix.f - matrix.d * matrix.e) / determinant),
      f: clean((matrix.b * matrix.e - matrix.a * matrix.f) / determinant),
    };
  }

  function matrixAttribute(matrix) {
    return `matrix(${matrix.a} ${matrix.b} ${matrix.c} ${matrix.d} ${matrix.e} ${matrix.f})`;
  }

  function outlinePoints(outline) {
    if (!outline || typeof outline !== "object") return [];
    if (outline.type === "rect") {
      const { x, y, width, height } = outline;
      return [
        { x, y },
        { x: x + width, y },
        { x: x + width, y: y + height },
        { x, y: y + height },
      ];
    }
    if (outline.type === "polygon" && Array.isArray(outline.points)) {
      return outline.points.map((point) => ({ x: point.x, y: point.y }));
    }
    return [];
  }

  function boundsOfPoints(points) {
    if (!points.length) return { x: 0, y: 0, width: 0, height: 0 };
    let minX = Infinity, minY = Infinity, maxX = -Infinity, maxY = -Infinity;
    for (const point of points) {
      if (point.x < minX) minX = point.x;
      if (point.y < minY) minY = point.y;
      if (point.x > maxX) maxX = point.x;
      if (point.y > maxY) maxY = point.y;
    }
    return { x: minX, y: minY, width: maxX - minX, height: maxY - minY };
  }

  function transformBounds(matrix, bounds) {
    return boundsOfPoints([
      apply(matrix, { x: bounds.x, y: bounds.y }),
      apply(matrix, { x: bounds.x + bounds.width, y: bounds.y }),
      apply(matrix, { x: bounds.x + bounds.width, y: bounds.y + bounds.height }),
      apply(matrix, { x: bounds.x, y: bounds.y + bounds.height }),
    ]);
  }

  function unionBounds(first, second) {
    if (!first) return second ? { ...second } : null;
    if (!second) return { ...first };
    const x = Math.min(first.x, second.x);
    const y = Math.min(first.y, second.y);
    const right = Math.max(first.x + first.width, second.x + second.width);
    const bottom = Math.max(first.y + first.height, second.y + second.height);
    return { x, y, width: right - x, height: bottom - y };
  }

  function expandBounds(bounds, amount) {
    return {
      x: bounds.x - amount,
      y: bounds.y - amount,
      width: bounds.width + amount * 2,
      height: bounds.height + amount * 2,
    };
  }

  function intersects(first, second) {
    if (!first || !second) return false;
    return first.x <= second.x + second.width &&
      first.x + first.width >= second.x &&
      first.y <= second.y + second.height &&
      first.y + first.height >= second.y;
  }

  function containsPoint(bounds, point) {
    return point.x >= bounds.x && point.x <= bounds.x + bounds.width &&
      point.y >= bounds.y && point.y <= bounds.y + bounds.height;
  }

  function pointInPolygon(point, points) {
    let inside = false;
    for (let i = 0, j = points.length - 1; i < points.length; j = i++) {
      const xi = points[i].x, yi = points[i].y;
      const xj = points[j].x, yj = points[j].y;
      const crosses = (yi > point.y) !== (yj > point.y);
      if (crosses && point.x < ((xj - xi) * (point.y - yi)) / (yj - yi) + xi) {
        inside = !inside;
      }
    }
    return inside;
  }

  function pointInOutline(point, outline) {
    if (!outline) return false;
    if (outline.type === "rect") {
      return point.x >= outline.x && point.x <= outline.x + outline.width &&
        point.y >= outline.y && point.y <= outline.y + outline.height;
    }
    if (outline.type === "polygon") return pointInPolygon(point, outlinePoints(outline));
    return false;
  }

  function polygonArea(points) {
    let area = 0;
    for (let i = 0, j = points.length - 1; i < points.length; j = i++) {
      area += points[j].x * points[i].y - points[i].x * points[j].y;
    }
    return Math.abs(area / 2);
  }

  function distanceToSegment(point, start, end) {
    const dx = end.x - start.x;
    const dy = end.y - start.y;
    const lengthSquared = dx * dx + dy * dy;
    if (lengthSquared < EPSILON) return Math.hypot(point.x - start.x, point.y - start.y);
    let t = ((point.x - start.x) * dx + (point.y - start.y) * dy) / lengthSquared;
    t = Math.max(0, Math.min(1, t));
    return Math.hypot(point.x - (start.x + t * dx), point.y - (start.y + t * dy));
  }

  function distanceToPolyline(point, points) {
    if (points.length === 1) return Math.hypot(point.x - points[0].x, point.y - points[0].y);
    let best = Infinity;
    for (let i = 1; i < points.length; i++) {
      best = Math.min(best, distanceToSegment(point, points[i - 1], points[i]));
    }
    return best;
  }

  function rectOutline(x, y, width, height) {
    return { type: "rect", x, y, width, height };
  }

  function polygonOutline(points) {
    return { type: "polygon", points: points.map((point) => ({ x: point.x, y: point.y })) };
  }

  function normaliseOutline(outline) {
    if (!outline) return null;
    if (outline.type === "rect") {
      return rectOutline(outline.x, outline.y, outline.width, outline.height);
    }
    if (outline.type === "polygon") return polygonOutline(outline.points || []);
    return null;
  }

  function validOutline(outline) {
    if (!outline) return false;
    if (outline.type === "rect") {
      return Number.isFinite(outline.x) && Number.isFinite(outline.y) &&
        Number.isFinite(outline.width) && Number.isFinite(outline.height) &&
        outline.width > 0 && outline.height > 0;
    }
    if (outline.type === "polygon") {
      const points = outline.points || [];
      return points.length >= 3 &&
        points.every((point) => Number.isFinite(point.x) && Number.isFinite(point.y)) &&
        polygonArea(points) > EPSILON;
    }
    return false;
  }

  NS.geometry = Object.freeze({
    EPSILON,
    IDENTITY,
    translation,
    rotationDegrees,
    scaling,
    compose,
    apply,
    invert,
    matrixAttribute,
    outlinePoints,
    boundsOfPoints,
    transformBounds,
    unionBounds,
    expandBounds,
    intersects,
    containsPoint,
    pointInPolygon,
    pointInOutline,
    polygonArea,
    distanceToSegment,
    distanceToPolyline,
    rectOutline,
    polygonOutline,
    normaliseOutline,
    validOutline,
  });
})(typeof window !== "undefined" ? window : globalThis);
