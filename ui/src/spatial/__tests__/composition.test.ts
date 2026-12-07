import { describe, expect, it } from "vitest";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { buildComposition, validateComposition, validateRelationRules } from "../composition";
import { createDemoDocument } from "../demo/scenes";
import type { SpatialDocument, SpatialRelation } from "../types";

function documentWithComponents() {
  const base = createDemoDocument({ equipment: 2, routes: 2, levels: 1 });
  const frame = base.frames.find((entry) => entry.kind === "level") || base.frames[0];
  const document: SpatialDocument = {
    ...base,
    placements: [
      ...base.placements,
      { placement_id: "pump-c", frame_id: frame.frame_id, symbol_id: "cc.fluid.pump.centrifugal", anchor_mm: { x: 1000, y: 1000 }, rotation_deg: 0, footprint_mm: { x: -350, y: -250, width: 700, height: 500 }, layer_id: "equipment" },
      { placement_id: "gear-c", frame_id: frame.frame_id, symbol_id: "cc.transmission.gear", anchor_mm: { x: 2000, y: 1000 }, rotation_deg: 0, footprint_mm: { x: -350, y: -250, width: 700, height: 500 }, layer_id: "equipment" },
      { placement_id: "tank-c", frame_id: frame.frame_id, symbol_id: "cc.fluid.tank", anchor_mm: { x: 3000, y: 1000 }, rotation_deg: 0, footprint_mm: { x: -350, y: -250, width: 700, height: 500 }, layer_id: "equipment" },
    ],
  };
  return document;
}

function gearRelation(overrides: Partial<SpatialRelation> = {}): SpatialRelation {
  return {
    relation_id: "rel-1", kind: "coupling",
    from: { placement_id: "gear-c" }, to: { placement_id: "pump-c" },
    ratio: 2, unit: "ratio", sign: 1, source: "explicit_model",
    ...overrides,
  };
}

describe("B47.4 composición de máquinas", () => {
  it("valida una relación explícita compatible", () => {
    const document = documentWithComponents();
    document.relations = [gearRelation()];
    expect(validateRelationRules(document, INDUSTRIAL_CATALOG)).toEqual([]);
    expect(validateComposition(document, INDUSTRIAL_CATALOG)).toEqual([]);
  });

  it("distingue rutas gráficas de relaciones funcionales", () => {
    const document = documentWithComponents();
    const summary = buildComposition(document, INDUSTRIAL_CATALOG);
    expect(summary.graphical_routes).toBe(document.routes.length);
    expect(summary.functional_relations).toBe(0);
    document.relations = [gearRelation()];
    const withRelation = buildComposition(document, INDUSTRIAL_CATALOG);
    expect(withRelation.functional_relations).toBe(1);
    expect(withRelation.relation_kinds.coupling).toBe(1);
  });

  it("rechaza relaciones incompatibles y unidades incorrectas", () => {
    const document = documentWithComponents();
    document.relations = [
      gearRelation({ relation_id: "rel-bad", to: { placement_id: "tank-c" } }),
      gearRelation({ relation_id: "rel-unit", kind: "lead_screw", unit: "ratio" }),
    ];
    const codes = validateRelationRules(document, INDUSTRIAL_CATALOG).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_RELATION_COMPATIBILITY");
    expect(codes).toContain("SPATIAL_RELATION_UNIT");
  });

  it("detecta ciclos y relaciones consigo mismo", () => {
    const document = documentWithComponents();
    document.relations = [
      gearRelation({ relation_id: "a" }),
      gearRelation({ relation_id: "b", from: { placement_id: "pump-c" }, to: { placement_id: "gear-c" } }),
    ];
    expect(validateRelationRules(document, INDUSTRIAL_CATALOG).some((entry) => entry.code === "SPATIAL_RELATION_CYCLE")).toBe(true);
    document.relations = [gearRelation({ relation_id: "self", to: { placement_id: "gear-c" } })];
    expect(validateRelationRules(document, INDUSTRIAL_CATALOG).some((entry) => entry.code === "SPATIAL_RELATION_SELF")).toBe(true);
  });

  it("exige modelo explícito para atribuir comportamiento", () => {
    const document = documentWithComponents();
    document.relations = [{ ...gearRelation(), source: "graphical" as never }];
    expect(validateRelationRules(document, INDUSTRIAL_CATALOG).some((entry) => entry.code === "SPATIAL_RELATION_SOURCE")).toBe(true);
  });
});
