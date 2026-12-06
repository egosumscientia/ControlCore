import { describe, expect, it } from "vitest";
import { buildScene, toRenderScene, validateSpatialDocument } from "../scene-builder";
import { createDemoDocument, demoCatalog } from "../demo/scenes";
import type { SpatialDocument } from "../types";

function cloneDocument(): SpatialDocument {
  return structuredClone(createDemoDocument({ equipment: 48, routes: 36, levels: 1, title: "Banco de prueba" }));
}

describe("constructor de escena controlcore.scene/1", () => {
  it("valida y construye una escena representativa", () => {
    const document = cloneDocument();
    const diagnostics = validateSpatialDocument(document, demoCatalog);
    expect(diagnostics.filter((entry) => entry.severity === "error")).toEqual([]);
    const scene = buildScene(document, demoCatalog);
    expect(scene.contract_version).toBe("controlcore.scene/1");
    expect(scene.items.length).toBeGreaterThan(document.placements.length);
    expect(scene.levels).toHaveLength(1);
    expect(scene.areas).toHaveLength(2);
    expect(scene.layers.every((layer) => Boolean(layer.id))).toBe(true);
    expect(scene.stats.placements).toBe(48);
    expect(scene.stats.routes).toBe(document.routes.length);
    expect(scene.bounds.width).toBeGreaterThan(0);
    expect(scene.level_aggregates.length).toBe(1);
    expect(scene.area_aggregates.length).toBe(2);
    expect(scene.site_aggregate).not.toBeNull();
  });

  it("conserva los ítems de equipo con símbolo y referencia funcional", () => {
    const scene = buildScene(cloneDocument(), demoCatalog);
    const equipment = scene.items.filter((item) => item.kind === "equipment");
    expect(equipment).toHaveLength(48);
    expect(equipment.every((item) => item.symbol_id && item.entity_ref?.id)).toBe(true);
    expect(equipment.every((item) => item.level_id === "level:1")).toBe(true);
    expect(equipment.some((item) => item.area_id === "area:1A")).toBe(true);
  });

  it("invierte y una sola vez en el adaptador de renderizado", () => {
    const scene = buildScene(cloneDocument(), demoCatalog);
    const render = toRenderScene(scene);
    const original = scene.items.find((item) => item.kind === "equipment");
    const flipped = render.items.find((item) => item.id === original?.id);
    expect(original).toBeDefined();
    expect(flipped).toBeDefined();
    expect(flipped?.bounds.y).toBeCloseTo(-(original!.bounds.y + original!.bounds.height), 6);
    expect(flipped?.transform.f).toBeCloseTo(-original!.transform.f, 6);
  });

  it("rechaza IDs duplicados y marcos inexistentes", () => {
    const document = cloneDocument();
    document.placements[1].placement_id = document.placements[0].placement_id;
    document.placements[2].frame_id = "level:missing";
    const diagnostics = validateSpatialDocument(document, demoCatalog);
    expect(diagnostics.some((entry) => entry.code === "SPATIAL_DUPLICATE_ID")).toBe(true);
    expect(diagnostics.some((entry) => entry.code === "SPATIAL_FRAME_MISSING")).toBe(true);
    expect(() => buildScene(document, demoCatalog)).toThrow(/Marco inexistente|ID repetido/);
  });

  it("rechaza rutas degeneradas y símbolos inexistentes", () => {
    const document = cloneDocument();
    document.routes[0].waypoints_mm = [{ x: 0, y: 0 }];
    document.placements[0].symbol_id = "motor.inexistente";
    const diagnostics = validateSpatialDocument(document, demoCatalog);
    expect(diagnostics.some((entry) => entry.code === "SPATIAL_ROUTE_DEGENERATE")).toBe(true);
    expect(diagnostics.some((entry) => entry.code === "SPATIAL_SYMBOL_FALLBACK")).toBe(true);
  });
});
