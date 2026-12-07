import { describe, expect, it } from "vitest";
import { AnimationEngine } from "../animation";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { INDUSTRIAL_PROJECTS } from "../demo/industrial-projects";
import { buildScene } from "../scene-builder";
import { validateSpatialDocument } from "../validation";

const EXPECTED_CODES = ["CC-P01", "CC-P02", "CC-P03", "CC-P04", "CC-P05", "CC-P06", "CC-P07", "CC-P08"];

describe("C03 fidelidad gráfica y dinámica por proyecto", () => {
  it("valida los ocho planos, símbolos, conexiones y partes móviles", () => {
    INDUSTRIAL_PROJECTS.forEach((project, index) => {
      const document = project.create();
      expect(document.spatial_id).toBe(`spatial:${EXPECTED_CODES[index]}`);
      expect((document.metadata.references as Record<string, string>).project_id).toBe(`prj-${EXPECTED_CODES[index]}`);
      const errors = validateSpatialDocument(document, INDUSTRIAL_CATALOG).filter((entry) => entry.severity === "error");
      expect(errors, project.id).toEqual([]);
      const scene = buildScene(document, INDUSTRIAL_CATALOG);
      expect(scene.items.filter((item) => item.kind === "equipment").length).toBeGreaterThanOrEqual(3);
      expect(document.routes.length).toBeGreaterThanOrEqual(2);
      expect(document.bindings.visual?.length).toBeGreaterThanOrEqual(3);
      let movingParts = 0;
      for (const placement of document.placements) {
        const definition = INDUSTRIAL_CATALOG.symbols[placement.symbol_id || ""];
        expect(definition, `${project.id}/${placement.placement_id}`).toBeDefined();
        movingParts += definition.moving_parts?.length || 0;
      }
      expect(movingParts, project.id).toBeGreaterThan(0);
      for (const binding of document.bindings.visual || []) {
        const placement = document.placements.find((entry) => entry.placement_id === binding.spatial_id)!;
        const definition = INDUSTRIAL_CATALOG.symbols[placement.symbol_id || ""];
        if (binding.part_id) {
          expect(definition.moving_parts?.some((part) => part.part_id === binding.part_id), `${project.id}/${binding.binding_id}`).toBe(true);
        }
      }
    });
  });

  it("anima las magnitudes físicas y no inventa movimiento sin lectura", () => {
    for (const project of INDUSTRIAL_PROJECTS) {
      const document = project.create();
      const engine = new AnimationEngine(document);
      engine.setReadings(project.readings(1000));
      engine.advance(1000);
      const frames = engine.frame();
      expect(frames.length, project.id).toBeGreaterThan(0);
      for (const frame of frames) {
        const json = JSON.stringify(frame.visual);
        expect(json).not.toContain("NaN");
        expect(json).not.toContain("Infinity");
      }
      const empty = new AnimationEngine(document);
      empty.setReadings([]);
      empty.advance(1000);
      const emptyFrames = empty.frame();
      for (const frame of emptyFrames) {
        expect(frame.visual.rotation_deg ?? 0).toBe(0);
        expect(frame.visual.translate_mm?.x ?? 0).toBe(0);
        expect(frame.visual.translate_mm?.y ?? 0).toBe(0);
      }
    }
  });

  it("mantiene el acoplamiento multieje y las relaciones explícitas", () => {
    for (const project of INDUSTRIAL_PROJECTS) {
      const document = project.create();
      for (const relation of document.relations || []) {
        expect(relation.source).toBe("explicit_model");
        expect(document.placements.some((entry) => entry.placement_id === relation.from.placement_id)).toBe(true);
        expect(document.placements.some((entry) => entry.placement_id === relation.to.placement_id)).toBe(true);
      }
    }
  });
});
