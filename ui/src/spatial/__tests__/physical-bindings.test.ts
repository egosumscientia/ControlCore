import { describe, expect, it } from "vitest";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { sealSpatialDocument } from "../contracts";
import { createDemoDocument } from "../demo/scenes";
import {
  applyVisualTransform,
  resolveVisualValue,
  validateVisualBindings,
} from "../physical-bindings";
import { validateSpatialDocument } from "../validation";
import type { SpatialDocument } from "../types";

function pumpDocument(): SpatialDocument {
  const base = createDemoDocument({ equipment: 1, routes: 0, levels: 1 });
  const frame = base.frames.find((entry) => entry.kind === "level") || base.frames[0];
  const document: SpatialDocument = {
    ...base,
    placements: [
      ...base.placements,
      {
        placement_id: "pump-1",
        frame_id: frame.frame_id,
        symbol_id: "cc.fluid.pump.centrifugal",
        anchor_mm: { x: 2000, y: 1000 },
        rotation_deg: 0,
        footprint_mm: { x: -350, y: -250, width: 700, height: 500 },
        layer_id: "equipment",
      },
    ],
    bindings: {
      ...base.bindings,
      telemetry: [
        ...base.bindings.telemetry,
        { binding_id: "tel-pump-angle", spatial_id: "pump-1", quantity: "shaft_angle_deg", unit: "deg", source: "B43", aggregation: "instant", stale_after_ms: 1000 },
        { binding_id: "tel-pump-flow", spatial_id: "pump-1", quantity: "flow_l_min", unit: "L/min", source: "B43", aggregation: "instant", stale_after_ms: 1000 },
      ],
      visual: [
        {
          binding_id: "vb-pump-impeller", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
          quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0,
          clamp: { min: -100000, max: 100000 }, stale_after_ms: 1000,
        },
        {
          binding_id: "vb-pump-flow", spatial_id: "pump-1", property: "flow",
          quantity: "flow_l_min", unit: "L/min", integration: "direct", sign: 1, scale: 1, offset: 0,
          stale_after_ms: 1000,
        },
      ],
    },
  };
  return sealSpatialDocument(document);
}

describe("B47.2 vinculación física", () => {
  it("acepta vínculos coherentes con magnitud, unidad y parte móvil", () => {
    const document = pumpDocument();
    expect(validateVisualBindings(document, INDUSTRIAL_CATALOG)).toEqual([]);
    expect(validateSpatialDocument(document, INDUSTRIAL_CATALOG).filter((entry) => entry.severity === "error")).toEqual([]);
  });

  it("rechaza unidades, propiedades y partes incompatibles", () => {
    const document = pumpDocument();
    const visual = document.bindings.visual!;
    visual[0] = { ...visual[0], unit: "rpm", property: "scale_x", part_id: "missing" };
    visual[1] = { ...visual[1], unit: "bar" };
    const codes = validateVisualBindings(document, INDUSTRIAL_CATALOG).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_BINDING_UNIT");
    expect(codes).toContain("SPATIAL_BINDING_PROPERTY");
    expect(codes).toContain("SPATIAL_BINDING_PART");
  });

  it("no convierte ausencia de datos en cero", () => {
    const document = pumpDocument();
    const binding = document.bindings.visual![0];
    const unknown = resolveVisualValue(binding, { value: null, status: "unknown" });
    expect(unknown.value).toBeNull();
    expect(unknown.status).toBe("unknown");
    const invalid = resolveVisualValue(binding, { value: 12, status: "invalid" });
    expect(invalid.value).toBe(12);
    expect(invalid.status).toBe("invalid");
  });

  it("aplica escala, desplazamiento, signo y límites sin alterar la lectura", () => {
    const binding = { scale: 2, offset: 5, sign: -1 as const, clamp: { min: -100, max: 100 } };
    expect(applyVisualTransform(binding, 10)).toBe(-25);
    expect(applyVisualTransform(binding, 1000)).toBe(-100);
    expect(applyVisualTransform(binding, -1000)).toBe(100);
  });

  it("emite aviso cuando falta el vínculo de telemetría de la magnitud", () => {
    const document = pumpDocument();
    document.bindings.telemetry = document.bindings.telemetry.filter((entry) => entry.quantity !== "flow_l_min");
    const visual = document.bindings.visual!.find((entry) => entry.binding_id === "vb-pump-flow")!;
    expect(visual).toBeDefined();
    const diagnostics = validateVisualBindings(document, INDUSTRIAL_CATALOG);
    expect(diagnostics.some((entry) => entry.code === "SPATIAL_VISUAL_SOURCE_MISSING" && entry.severity === "warning")).toBe(true);
  });
});
