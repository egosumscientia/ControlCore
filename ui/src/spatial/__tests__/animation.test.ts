import { describe, expect, it } from "vitest";
import { AnimationEngine, AnimationPlayer, animationPatches, type AnimationReading } from "../animation";
import { sealSpatialDocument } from "../contracts";
import { createDemoDocument } from "../demo/scenes";
import type { SpatialDocument, VisualBinding } from "../types";

function documentWith(visual: VisualBinding[], telemetry: Array<{ binding_id: string; spatial_id: string; quantity: string; unit: string }>): SpatialDocument {
  const base = createDemoDocument({ equipment: 1, routes: 0, levels: 1 });
  const frame = base.frames.find((entry) => entry.kind === "level") || base.frames[0];
  return sealSpatialDocument({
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
        ...telemetry.map((entry) => ({ ...entry, source: "B43", aggregation: "instant" as const, stale_after_ms: 1000 })),
      ],
      visual,
    },
  });
}

function reading(quantity: string, value: number | null, status: "valid" | "stale" | "invalid" | "unknown" = "valid"): AnimationReading {
  return { spatial_id: "pump-1", quantity, value, status };
}

describe("B47.3 animación determinista", () => {
  it("rota una parte móvil proporcional al ángulo directo", () => {
    const document = documentWith([{
      binding_id: "vb-angle", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-angle", spatial_id: "pump-1", quantity: "shaft_angle_deg", unit: "deg" }]);
    const engine = new AnimationEngine(document);
    engine.setReadings([reading("shaft_angle_deg", 90)]);
    const [frame] = engine.frame();
    expect(frame.visual.parts?.impeller.rotation_deg).toBe(90);
    expect(frame.quality).toBe("valid");
  });

  it("integra velocidad angular con el tiempo de simulación", () => {
    const document = documentWith([{
      binding_id: "vb-speed", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_speed_rpm", unit: "rpm", integration: "integrate", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-speed", spatial_id: "pump-1", quantity: "shaft_speed_rpm", unit: "rpm" }]);
    const engine = new AnimationEngine(document);
    engine.setReadings([reading("shaft_speed_rpm", 60)]);
    engine.advance(500);
    engine.advance(500);
    expect(engine.timeMs).toBe(1000);
    const [frame] = engine.frame();
    expect(frame.visual.parts?.impeller.rotation_deg).toBeCloseTo(360, 9);
  });

  it("reproduce la misma historia con el mismo resultado", () => {
    const document = documentWith([{
      binding_id: "vb-speed", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_speed_rpm", unit: "rpm", integration: "integrate", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-speed", spatial_id: "pump-1", quantity: "shaft_speed_rpm", unit: "rpm" }]);
    const history = [
      { dt_ms: 250, readings: [reading("shaft_speed_rpm", 30)] },
      { dt_ms: 750, readings: [reading("shaft_speed_rpm", 90)] },
    ];
    const first = new AnimationEngine(document);
    first.replay(history);
    const second = new AnimationEngine(document);
    second.replay(history);
    expect(first.frame()).toEqual(second.frame());
  });

  it("conserva la última posición válida y marca la calidad al faltar datos", () => {
    const document = documentWith([{
      binding_id: "vb-angle", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-angle", spatial_id: "pump-1", quantity: "shaft_angle_deg", unit: "deg" }]);
    const engine = new AnimationEngine(document);
    engine.setReadings([reading("shaft_angle_deg", 90)]);
    expect(engine.frame()[0].visual.parts?.impeller.rotation_deg).toBe(90);
    engine.setReadings([reading("shaft_angle_deg", null, "unknown")]);
    const [frame] = engine.frame();
    expect(frame.visual.parts?.impeller.rotation_deg).toBe(90);
    expect(frame.quality).toBe("unknown");
  });

  it("genera fase de flujo determinista y respeta el signo", () => {
    const document = documentWith([
      {
        binding_id: "vb-flow", spatial_id: "pump-1", property: "flow",
        quantity: "flow_l_min", unit: "L/min", integration: "direct", sign: -1, scale: 1, offset: 0, stale_after_ms: 1000,
      },
    ], [{ binding_id: "tel-flow", spatial_id: "pump-1", quantity: "flow_l_min", unit: "L/min" }]);
    const left = new AnimationEngine(document);
    left.setReadings([reading("flow_l_min", 120)]);
    left.seek(2500);
    const right = new AnimationEngine(document);
    right.setReadings([reading("flow_l_min", 120)]);
    right.seek(2500);
    expect(left.frame()).toEqual(right.frame());
    expect(left.frame()[0].visual.flow?.direction).toBe(-1);
    expect(left.frame()[0].visual.flow?.active).toBe(true);
  });

  it("deriva movimiento acoplado solo desde relaciones explícitas", () => {
    const document = documentWith([{
      binding_id: "vb-angle", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-angle", spatial_id: "pump-1", quantity: "shaft_angle_deg", unit: "deg" }]);
    const frame = document.frames.find((entry) => entry.kind === "level") || document.frames[0];
    document.placements.push({
      placement_id: "gear-1", frame_id: frame.frame_id, symbol_id: "cc.transmission.gear",
      anchor_mm: { x: 3200, y: 1000 }, rotation_deg: 0,
      footprint_mm: { x: -350, y: -250, width: 700, height: 500 }, layer_id: "equipment",
    });
    document.relations = [{
      relation_id: "rel-1", kind: "gear", from: { placement_id: "pump-1" }, to: { placement_id: "gear-1" },
      ratio: 2.5, unit: "ratio", sign: -1, source: "explicit_model",
    }];
    const engine = new AnimationEngine(document);
    engine.setReadings([reading("shaft_angle_deg", 90)]);
    const frames = engine.frame();
    const gear = frames.find((entry) => entry.spatial_id === "gear-1")!;
    expect(gear.visual.rotation_deg).toBeCloseTo(-225, 9);
    const withoutRelation = new AnimationEngine({ ...document, relations: [] });
    withoutRelation.setReadings([reading("shaft_angle_deg", 90)]);
    expect(withoutRelation.frame().some((entry) => entry.spatial_id === "gear-1")).toBe(false);
  });


  it("seek con historia integra solo hasta el instante solicitado", () => {
    const document = documentWith([{
      binding_id: "vb-speed", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_speed_rpm", unit: "rpm", integration: "integrate", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-speed", spatial_id: "pump-1", quantity: "shaft_speed_rpm", unit: "rpm" }]);
    const history = [{ dt_ms: 10000, readings: [reading("shaft_speed_rpm", 60)] }];
    const engine = new AnimationEngine(document);
    engine.seek(2500, history);
    expect(engine.timeMs).toBe(2500);
    expect(engine.frame()[0].visual.parts?.impeller.rotation_deg).toBeCloseTo(900, 9);
  });

  it("no integra lecturas stale", () => {
    const document = documentWith([{
      binding_id: "vb-speed", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_speed_rpm", unit: "rpm", integration: "integrate", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-speed", spatial_id: "pump-1", quantity: "shaft_speed_rpm", unit: "rpm" }]);
    const engine = new AnimationEngine(document);
    engine.setReadings([reading("shaft_speed_rpm", 60, "stale")]);
    engine.advance(1000);
    const rotation = engine.frame()[0].visual.parts?.impeller.rotation_deg || 0;
    expect(rotation).toBe(0);
  });

  it("no modifica el documento ni los resultados de entrada", () => {
    const document = documentWith([{
      binding_id: "vb-angle", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-angle", spatial_id: "pump-1", quantity: "shaft_angle_deg", unit: "deg" }]);
    const before = JSON.stringify(document);
    const engine = new AnimationEngine(document);
    engine.setReadings([reading("shaft_angle_deg", 45)]);
    engine.advance(1000);
    animationPatches(engine.frame());
    expect(JSON.stringify(document)).toBe(before);
  });

  it("controla reproducción, pausa, velocidad, paso y búsqueda", () => {
    const document = documentWith([{
      binding_id: "vb-angle", spatial_id: "pump-1", property: "rotation", part_id: "impeller",
      quantity: "shaft_angle_deg", unit: "deg", integration: "direct", sign: 1, scale: 1, offset: 0, stale_after_ms: 1000,
    }], [{ binding_id: "tel-angle", spatial_id: "pump-1", quantity: "shaft_angle_deg", unit: "deg" }]);
    const engine = new AnimationEngine(document);
    engine.setReadings([reading("shaft_angle_deg", 10)]);
    const seen: number[] = [];
    const player = new AnimationPlayer(engine, (_frames, state) => seen.push(state.sim_time_ms));
    expect(player.play().playing).toBe(true);
    expect(player.setRate(2).rate).toBe(2);
    player.step(100);
    expect(engine.timeMs).toBe(100);
    player.pause();
    player.seek(500);
    expect(engine.timeMs).toBe(500);
    expect(seen).toEqual([100, 500]);
  });
});
