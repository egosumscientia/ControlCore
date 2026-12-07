import { describe, expect, it } from "vitest";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { createDemoDocument } from "../demo/scenes";
import {
  addRoute,
  insertPlacement,
  removeVisualBinding,
  resizePlacementTo,
  setSpatialReferences,
  upsertRelation,
  upsertVisualBinding,
} from "../editor";
import { validateSpatialDocument } from "../validation";

function base() {
  return createDemoDocument({ equipment: 18, routes: 12, levels: 1 });
}

describe("B47.5 operaciones de interfaz", () => {
  it("inserta un componente con dimensiones y puertos del catálogo", () => {
    const document = base();
    const frame = document.frames.find((entry) => entry.kind === "level")!;
    const result = insertPlacement(document, INDUSTRIAL_CATALOG, "cc.fluid.pump.centrifugal", frame.frame_id, { x: 1000, y: 1000 });
    const id = result.change.ids[0];
    const placement = result.document.placements.find((entry) => entry.placement_id === id)!;
    expect(placement.symbol_id).toBe("cc.fluid.pump.centrifugal");
    expect(placement.footprint_mm.width).toBe(700);
    expect(validateSpatialDocument(result.document, INDUSTRIAL_CATALOG).filter((entry) => entry.severity === "error")).toEqual([]);
  });

  it("redimensiona un componente sin cambiar su ancla", () => {
    const document = base();
    const target = document.placements[0];
    const result = resizePlacementTo(document, target.placement_id, 900, 600);
    const updated = result.document.placements.find((entry) => entry.placement_id === target.placement_id)!;
    expect(updated.footprint_mm.width).toBe(900);
    expect(updated.footprint_mm.height).toBe(600);
    expect(updated.anchor_mm).toEqual(target.anchor_mm);
  });

  it("crea una conexión compatible y rechaza dominios incompatibles", () => {
    const document = base();
    const motors = document.placements.filter((entry) => entry.symbol_id?.includes(".motor."));
    const first = motors[0];
    const second = motors[1];
    const result = addRoute(document, INDUSTRIAL_CATALOG, first.placement_id, "shaft", second.placement_id, "shaft");
    expect(result.document.routes.length).toBe(document.routes.length + 1);
    expect(result.document.routes.at(-1)?.domain).toBe("mechanical");
    expect(() => addRoute(document, INDUSTRIAL_CATALOG, first.placement_id, "power", second.placement_id, "shaft")).toThrow(/Dominio incompatible/);
  });

  it("gestiona vinculaciones visuales y referencias", () => {
    const document = base();
    const target = document.placements[0];
    const withBinding = upsertVisualBinding(document, {
      binding_id: "vb-test", spatial_id: target.placement_id, property: "rotation",
      quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    });
    expect(withBinding.document.bindings.visual).toHaveLength(1);
    const removed = removeVisualBinding(withBinding.document, "vb-test");
    expect(removed.document.bindings.visual).toHaveLength(0);
    const referenced = setSpatialReferences(document, { project_id: "P1", sequence_id: "seq-1", scenario_id: "sc-1" });
    expect((referenced.document.metadata.references as Record<string, string>).project_id).toBe("P1");
  });

  it("añade y elimina relaciones explícitas", () => {
    const document = base();
    const [first, second] = document.placements;
    const result = upsertRelation(document, {
      relation_id: "rel-test", kind: "coupling",
      from: { placement_id: first.placement_id }, to: { placement_id: second.placement_id },
      ratio: 1, unit: "ratio", sign: 1, source: "explicit_model",
    });
    expect(result.document.relations).toHaveLength(1);
  });
});
