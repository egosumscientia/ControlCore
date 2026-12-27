import { describe, expect, it } from "vitest";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { INDUSTRIAL_PROJECTS } from "../demo/industrial-projects";
import { isometricCatalogFor } from "../iso-catalog";
import { toIsometricScene } from "../iso-projection";
import { buildScene, toRenderScene } from "../scene-builder";

describe("CC-UX-03B representación isométrica 2.5D", () => {
  it("deriva el catálogo isométrico conservando símbolos y partes móviles", () => {
    const iso = isometricCatalogFor(INDUSTRIAL_CATALOG);
    expect(iso.id).toBe(`${INDUSTRIAL_CATALOG.id}@iso25d`);
    for (const [id, definition] of Object.entries(INDUSTRIAL_CATALOG.symbols)) {
      const derived = iso.symbols[id];
      expect(derived, id).toBeDefined();
      expect(derived.category).toBe(definition.category);
      expect(derived.primitives.length, id).toBeGreaterThan(0);
      expect(derived.moving_parts?.map((part) => part.part_id))
        .toEqual(definition.moving_parts?.map((part) => part.part_id) || []);
      expect(derived.bbox_mm?.width, id).toBeGreaterThan(0);
      expect(derived.bbox_mm?.height, id).toBeGreaterThan(0);
    }
    // Cache estable para reutilizar el catálogo derivado entre vistas.
    expect(isometricCatalogFor(INDUSTRIAL_CATALOG)).toBe(iso);
  });

  it("proyecta los ocho proyectos preservando elementos, capas y conexiones", () => {
    const isoCatalog = isometricCatalogFor(INDUSTRIAL_CATALOG);
    for (const project of INDUSTRIAL_PROJECTS) {
      const document = project.create();
      const plan = toRenderScene(buildScene(document, INDUSTRIAL_CATALOG, { scale: 0.12 }));
      const iso = toIsometricScene(plan, isoCatalog);
      expect(iso.items.map((item) => item.id)).toEqual(plan.items.map((item) => item.id));
      expect(iso.items.filter((item) => item.kind === "equipment").length, project.id)
        .toBe(document.placements.length);
      expect(iso.items.filter((item) => item.kind === "route").length, project.id)
        .toBe(document.routes.length);
      for (const item of iso.items) {
        expect(Number.isFinite(item.bounds.x) && Number.isFinite(item.bounds.y), item.id).toBe(true);
        expect(Number.isFinite(item.bounds.width) && Number.isFinite(item.bounds.height), item.id).toBe(true);
      }
      // Las conexiones quedan detrás de los equipos para lograr oclusión 2.5D.
      const connection = iso.layers.find((layer) => layer.kind === "connection")!;
      const equipment = iso.layers.find((layer) => layer.kind === "equipment")!;
      expect(connection.order).toBeLessThan(equipment.order);
      // El plano 2D original no se muta al proyectar.
      expect(plan.layers.find((layer) => layer.kind === "connection")!.order)
        .toBeGreaterThan(plan.layers.find((layer) => layer.kind === "equipment")!.order);
    }
  });

  it("mapea traslaciones de banda y elevación a ejes isométricos coherentes", () => {
    const isoCatalog = isometricCatalogFor(INDUSTRIAL_CATALOG);
    const conveyor = isoCatalog.symbols["cc.conveying.belt"].moving_parts!.find((part) => part.part_id === "belt");
    const load = isoCatalog.symbols["cc.lifting.load"].moving_parts!.find((part) => part.part_id === "load");
    const multi = isoCatalog.symbols["cc.motion.multi_axis"].moving_parts!;
    expect(conveyor?.iso_axis).toBe("iso-x");
    expect(load?.iso_axis).toBe("screen-y");
    expect(multi.find((part) => part.part_id === "x_axis")?.iso_axis).toBe("iso-x");
    expect(multi.find((part) => part.part_id === "y_axis")?.iso_axis).toBe("iso-y");
  });
});
