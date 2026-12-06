import { describe, expect, it } from "vitest";
import {
  DocumentHistory,
  EditorError,
  addRouteWaypoint,
  alignPlacements,
  deletePlacements,
  distributePlacements,
  duplicatePlacements,
  movePlacements,
  rebindRoute,
  removeRouteWaypoint,
  resizePlacement,
  rotatePlacements,
  setLayerLocked,
  snapAngle,
  snapPoint,
} from "../editor";
import { createDemoDocument, demoCatalog } from "../demo/scenes";
import { validateSpatialDocument } from "../validation";
import type { SpatialDocument } from "../types";

function fixture(): SpatialDocument {
  return createDemoDocument({ equipment: 18, routes: 12, levels: 1 });
}

function errors(document: SpatialDocument) {
  return validateSpatialDocument(document, demoCatalog).filter((entry) => entry.severity === "error");
}

describe("operaciones de edición", () => {
  it("mueve y rota sin alterar topología ni parámetros funcionales", () => {
    const document = fixture();
    const ids = document.placements.slice(0, 3).map((entry) => entry.placement_id);
    const bindings = structuredClone(document.bindings);
    const routeRefs = document.routes.map((route) => route.functional_connection_ref);
    const moved = movePlacements(document, ids, 137, -42, { gridMm: 10, snap: true });
    expect(moved.document.placements.find((entry) => entry.placement_id === ids[0])?.anchor_mm)
      .toEqual({ x: document.placements[0].anchor_mm.x + 140, y: document.placements[0].anchor_mm.y - 40 });
    expect(moved.document.bindings).toEqual(bindings);
    expect(moved.document.routes.map((route) => route.functional_connection_ref)).toEqual(routeRefs);
    const rotated = rotatePlacements(moved.document, ids, 90);
    expect(rotated.document.bindings).toEqual(bindings);
    expect(rotated.document.placements.find((entry) => entry.placement_id === ids[0])?.rotation_deg)
      .toBe((document.placements[0].rotation_deg + 90) % 360);
    expect(errors(rotated.document)).toEqual([]);
  });

  it("aplica rejilla y ángulo de 15°", () => {
    expect(snapPoint({ x: 14, y: 26 }, { gridMm: 10, snap: true })).toEqual({ x: 10, y: 30 });
    expect(snapPoint({ x: 14, y: 26 }, { snap: false })).toEqual({ x: 14, y: 26 });
    expect(snapAngle(7)).toBe(0);
    expect(snapAngle(8)).toBe(15);
    expect(snapAngle(44)).toBe(45);
    expect(snapAngle(-7)).toBe(0);
  });

  it("rechaza edición en capas bloqueadas", () => {
    const document = fixture();
    const locked = setLayerLocked(document, "equipment", true).document;
    expect(() => movePlacements(locked, [locked.placements[0].placement_id], 10, 0)).toThrow(EditorError);
    expect(() => deletePlacements(locked, [locked.placements[0].placement_id])).toThrow(/bloqueada/);
  });

  it("redimensiona manteniendo el ancla", () => {
    const document = fixture();
    const id = document.placements[0].placement_id;
    const result = resizePlacement(document, id, 2, 0.5);
    const resized = result.document.placements.find((entry) => entry.placement_id === id)!;
    expect(resized.anchor_mm).toEqual(document.placements[0].anchor_mm);
    expect(resized.footprint_mm.width).toBe(document.placements[0].footprint_mm.width * 2);
    expect(resized.footprint_mm.height).toBe(Math.round(document.placements[0].footprint_mm.height * 0.5));
  });

  it("alinea y distribuye selecciones", () => {
    const document = fixture();
    const ids = document.placements.slice(0, 4).map((entry) => entry.placement_id);
    const aligned = alignPlacements(document, ids, "left").document;
    const xs = ids.map((id) => aligned.placements.find((entry) => entry.placement_id === id)!.anchor_mm.x);
    expect(new Set(xs).size).toBeLessThanOrEqual(2);
    const distributed = distributePlacements(document, ids, "x").document;
    const anchors = ids.map((id) => distributed.placements.find((entry) => entry.placement_id === id)!.anchor_mm.x).sort((a, b) => a - b);
    const gaps = anchors.slice(1).map((value, index) => value - anchors[index]);
    expect(Math.max(...gaps) - Math.min(...gaps)).toBeLessThanOrEqual(1);
  });

  it("duplica y elimina con referencias coherentes", () => {
    const document = fixture();
    const id = document.placements[0].placement_id;
    const duplicated = duplicatePlacements(document, [id]).document;
    const copies = duplicated.placements.filter((entry) => entry.placement_id.startsWith(`${id}:copy`));
    expect(copies).toHaveLength(1);
    expect(duplicated.bindings.equipment.some((entry) => entry.spatial_id === copies[0].placement_id)).toBe(false);
    expect(copies[0].equipment_ref).toBeUndefined();
    expect(errors(duplicated)).toEqual([]);
    const deleted = deletePlacements(document, [id]);
    expect(deleted.document.placements.some((entry) => entry.placement_id === id)).toBe(false);
    expect(deleted.document.routes.some((route) => route.from.kind === "port" && route.from.placement_id === id)).toBe(false);
    expect(errors(deleted.document)).toEqual([]);
  });

  it("edita rutas y valida el rebind explícito", () => {
    const document = fixture();
    const route = document.routes.find((entry) => entry.domain === "electrical")!;
    const originalPoints = route.waypoints_mm.length;
    const added = addRouteWaypoint(document, route.route_id, 1, { x: 111, y: 222 }).document;
    expect(added.routes.find((entry) => entry.route_id === route.route_id)?.waypoints_mm).toHaveLength(originalPoints + 1);
    const removed = removeRouteWaypoint(added, route.route_id, 1).document;
    expect(removed.routes.find((entry) => entry.route_id === route.route_id)?.waypoints_mm).toHaveLength(originalPoints);
    const target = document.placements.find((entry) => entry.symbol_id?.includes("motor"))!;
    const rebound = rebindRoute(document, demoCatalog, route.route_id, "from", target.placement_id, "power");
    expect(rebound.document.routes.find((entry) => entry.route_id === route.route_id)?.from).toEqual({ kind: "port", placement_id: target.placement_id, port_id: "power" });
    expect(() => rebindRoute(document, demoCatalog, route.route_id, "from", target.placement_id, "shaft")).toThrow(/no admite/);
  });
});

describe("historial de deshacer/rehacer", () => {
  it("agrupa gestos y limita a 100 pasos", () => {
    const document = fixture();
    const history = new DocumentHistory(document);
    let current = document;
    for (let index = 0; index < 105; index += 1) {
      current = movePlacements(current, [document.placements[0].placement_id], 1, 0, { snap: false }).document;
      history.commit(current, { type: "move", ids: [document.placements[0].placement_id], origin: "human" });
    }
    expect(history.depth).toBe(100);
    expect(history.canUndo).toBe(true);
    const undone = history.undo();
    expect(undone?.revision).toBe(current.revision - 1);
    expect(history.canRedo).toBe(true);
    expect(history.redo()?.revision).toBe(current.revision);
    expect(history.estimateBytes()).toBeGreaterThan(0);
  });

  it("deshace un arrastre agrupado como una sola entrada", () => {
    const document = fixture();
    const history = new DocumentHistory(document);
    let current = document;
    for (let step = 0; step < 10; step += 1) {
      current = movePlacements(current, [document.placements[0].placement_id], 10, 0, { snap: false }).document;
    }
    history.commit(current, { type: "gesture", ids: [document.placements[0].placement_id], origin: "human" });
    expect(history.depth).toBe(1);
    expect(history.undo()?.revision).toBe(document.revision);
  });
});
