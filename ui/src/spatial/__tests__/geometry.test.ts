import { describe, expect, it } from "vitest";
import { core } from "../vendor/core";

type Geometry = {
  translation(x: number, y: number): { a: number; b: number; c: number; d: number; e: number; f: number };
  rotationDegrees(deg: number): { a: number; b: number; c: number; d: number; e: number; f: number };
  compose(a: unknown, b: unknown): { a: number; b: number; c: number; d: number; e: number; f: number };
  apply(m: unknown, p: { x: number; y: number }): { x: number; y: number };
  invert(m: unknown): { a: number; b: number; c: number; d: number; e: number; f: number } | null;
  boundsOfPoints(points: Array<{ x: number; y: number }>): { x: number; y: number; width: number; height: number };
  transformBounds(m: unknown, r: { x: number; y: number; width: number; height: number }): { x: number; y: number; width: number; height: number };
  pointInPolygon(p: { x: number; y: number }, points: Array<{ x: number; y: number }>): boolean;
  distanceToPolyline(p: { x: number; y: number }, points: Array<{ x: number; y: number }>): number;
};

const G = core.geometry as unknown as Geometry;

describe("geometría afín adaptada R-GEO-01", () => {
  it("compone traslación y rotación y aplica el punto", () => {
    const m = G.compose(G.translation(100, 200), G.rotationDegrees(90));
    const p = G.apply(m, { x: 10, y: 0 });
    expect(p.x).toBeCloseTo(100, 6);
    expect(p.y).toBeCloseTo(210, 6);
  });

  it("invierte una transformación afín", () => {
    const m = G.compose(G.translation(1200, -300), G.rotationDegrees(35));
    const inverse = G.invert(m);
    expect(inverse).not.toBeNull();
    const p = G.apply(inverse as never, G.apply(m, { x: 42, y: -17 }));
    expect(p.x).toBeCloseTo(42, 6);
    expect(p.y).toBeCloseTo(-17, 6);
  });

  it("calcula cajas envolventes y transformadas", () => {
    const bounds = G.boundsOfPoints([{ x: -10, y: 20 }, { x: 30, y: -40 }]);
    expect(bounds).toEqual({ x: -10, y: -40, width: 40, height: 60 });
    const transformed = G.transformBounds(G.translation(1000, 2000), bounds);
    expect(transformed.x).toBeCloseTo(990, 6);
    expect(transformed.y).toBeCloseTo(1960, 6);
  });

  it("detecta puntos en polígono y distancias a polilínea", () => {
    const square = [{ x: 0, y: 0 }, { x: 10, y: 0 }, { x: 10, y: 10 }, { x: 0, y: 10 }];
    expect(G.pointInPolygon({ x: 5, y: 5 }, square)).toBe(true);
    expect(G.pointInPolygon({ x: 15, y: 5 }, square)).toBe(false);
    expect(G.distanceToPolyline({ x: 5, y: 3 }, [{ x: 0, y: 0 }, { x: 10, y: 0 }])).toBeCloseTo(3, 6);
  });
});
