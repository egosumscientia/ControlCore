import { describe, expect, it } from "vitest";
import { AnimationEngine } from "../animation";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { INDUSTRIAL_PROJECTS } from "../demo/industrial-projects";
import { validateVisualBindings } from "../physical-bindings";
import { validateRelationRules } from "../composition";
import { validateSpatialDocument } from "../validation";
import type { SceneItemVisual } from "../types";

function valueOf(visual: SceneItemVisual, reference: { property: string; part_id?: string }): number | undefined {
  const target = reference.part_id ? visual.parts?.[reference.part_id] : visual;
  if (!target) return undefined;
  if (reference.property === "rotation") return target.rotation_deg;
  if (reference.property === "translation_x") return target.translate_mm?.x;
  if (reference.property === "translation_y") return target.translate_mm?.y;
  if (reference.property === "scale_x") return target.scale?.x;
  if (reference.property === "scale_y") return target.scale?.y;
  return undefined;
}

describe("B47.6 proyectos industriales demostrativos", () => {
  it("genera ocho documentos válidos, deterministas y aislados", () => {
    expect(INDUSTRIAL_PROJECTS).toHaveLength(8);
    const ids = new Set<string>();
    for (const project of INDUSTRIAL_PROJECTS) {
      const first = project.create();
      const second = project.create();
      expect(first.spatial_id).toBe(`spatial:CC-P0${INDUSTRIAL_PROJECTS.indexOf(project) + 1}`);
      expect(first.integrity.digest).toBe(second.integrity.digest);
      ids.add(first.spatial_id);
      const errors = validateSpatialDocument(first, INDUSTRIAL_CATALOG).filter((entry) => entry.severity === "error");
      expect(errors, project.id).toEqual([]);
      expect(validateVisualBindings(first, INDUSTRIAL_CATALOG).filter((entry) => entry.severity === "error"), project.id).toEqual([]);
      expect(validateRelationRules(first, INDUSTRIAL_CATALOG), project.id).toEqual([]);
      document: {
        expect(first.placements.length).toBeGreaterThanOrEqual(3);
        expect(first.routes.length).toBeGreaterThanOrEqual(2);
        expect(first.bindings.visual?.length).toBeGreaterThan(0);
      }
    }
    expect(ids.size).toBe(8);
  });

  it("valida movimientos contra referencias analíticas independientes", () => {
    for (const project of INDUSTRIAL_PROJECTS) {
      const document = project.create();
      for (const tMs of [1000, 5000, 10000]) {
        const engine = new AnimationEngine(document);
        engine.setReadings(project.readings(tMs));
        engine.advance(tMs);
        const frames = engine.frame();
        for (const reference of project.reference(tMs)) {
          const frame = frames.find((entry) => entry.spatial_id === reference.spatial_id);
          expect(frame, `${project.id}/${reference.spatial_id}`).toBeDefined();
          const value = valueOf(frame!.visual, { property: reference.property, part_id: reference.part_id });
          expect(value, `${project.id}/${reference.spatial_id}/${reference.property}`).not.toBeUndefined();
          expect(Math.abs((value as number) - reference.value), `${project.id}/${reference.spatial_id}/${reference.property}`).toBeLessThan(1e-3);
        }
      }
    }
  });

  it("no mezcla el estado de animación entre proyectos", () => {
    const pump = INDUSTRIAL_PROJECTS[0].create();
    const conveyor = INDUSTRIAL_PROJECTS[1].create();
    const pumpEngine = new AnimationEngine(pump);
    const conveyorEngine = new AnimationEngine(conveyor);
    pumpEngine.setReadings(INDUSTRIAL_PROJECTS[0].readings(2000));
    pumpEngine.seek(2000);
    conveyorEngine.setReadings(INDUSTRIAL_PROJECTS[1].readings(2000));
    conveyorEngine.seek(2000);
    const pumpFrames = pumpEngine.frame();
    const conveyorFrames = conveyorEngine.frame();
    expect(pumpFrames.some((frame) => frame.spatial_id === "product-1")).toBe(false);
    expect(conveyorFrames.some((frame) => frame.spatial_id === "pump-1")).toBe(false);
    expect(pumpEngine.frame()).toEqual(pumpFrames);
  });
});
