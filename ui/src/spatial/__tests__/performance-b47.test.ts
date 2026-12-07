import { describe, expect, it } from "vitest";
import { AnimationEngine, type AnimationReading } from "../animation";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { sealSpatialDocument } from "../contracts";
import { createDemoDocument } from "../demo/scenes";
import { SpatialTelemetryAdapter, type TelemetryFrame } from "../dynamics";
import { buildScene } from "../scene-builder";

function p95(values: number[]): number {
  const sorted = [...values].sort((left, right) => left - right);
  return sorted[Math.min(sorted.length - 1, Math.floor(sorted.length * 0.95))];
}

function p99(values: number[]): number {
  const sorted = [...values].sort((left, right) => left - right);
  return sorted[Math.min(sorted.length - 1, Math.floor(sorted.length * 0.99))];
}

function s1Document() {
  const base = createDemoDocument({ equipment: 250, routes: 500, levels: 3 });
  return sealSpatialDocument({
    ...base,
    bindings: {
      ...base.bindings,
      telemetry: base.placements.map((placement, index) => ({
        binding_id: `tel-perf-${index}`, spatial_id: placement.placement_id, quantity: "shaft_angle_deg",
        unit: "deg", source: "B43:perf", aggregation: "instant" as const, stale_after_ms: 1000,
      })),
      visual: base.placements.map((placement, index) => ({
        binding_id: `vb-perf-${index}`, spatial_id: placement.placement_id, property: "rotation" as const,
        quantity: "shaft_angle_deg", unit: "deg", integration: "direct" as const, sign: 1 as const,
        scale: 1, offset: 0, stale_after_ms: 1000,
      })),
    },
  });
}

describe("B47.6 presupuestos de rendimiento", () => {
  it("mide escena S1, animación y memoria", () => {
    const document = s1Document();
    const buildTimes: number[] = [];
    let scene = buildScene(document, INDUSTRIAL_CATALOG);
    for (let run = 0; run < 5; run += 1) {
      const start = performance.now();
      scene = buildScene(document, INDUSTRIAL_CATALOG);
      buildTimes.push(performance.now() - start);
    }
    const readings: AnimationReading[] = document.placements.map((placement) => ({
      spatial_id: placement.placement_id, quantity: "shaft_angle_deg", value: 180, status: "valid",
    }));
    const engine = new AnimationEngine(document);
    engine.setReadings(readings);
    engine.seek(5000);
    const frameTimes: number[] = [];
    for (let run = 0; run < 120; run += 1) {
      const start = performance.now();
      engine.frame();
      frameTimes.push(performance.now() - start);
    }
    const memoryBytes = new TextEncoder().encode(JSON.stringify(document)).length;
    const result = {
      scene_build_p95_ms: Number(p95(buildTimes).toFixed(2)),
      scene_build_p99_ms: Number(p99(buildTimes).toFixed(2)),
      animation_frame_p95_ms: Number(p95(frameTimes).toFixed(2)),
      animation_frame_p99_ms: Number(p99(frameTimes).toFixed(2)),
      animation_items: scene.stats.placements,
      document_bytes: memoryBytes,
      visual_bindings: document.bindings.visual?.length || 0,
    };
    console.log("B47_PERF", JSON.stringify(result));
    expect(result.animation_items).toBe(250);
    expect(result.scene_build_p95_ms).toBeLessThan(500);
    expect(result.animation_frame_p95_ms).toBeLessThanOrEqual(16);
    expect(result.document_bytes).toBeLessThan(40 * 1024 * 1024);
  });

  it("mide telemetría concurrente de 1.000 vínculos", () => {
    const base = createDemoDocument({ equipment: 250, routes: 0, levels: 1 });
    const quantities = [
      ["shaft_angle_deg", "deg"], ["position_mm", "mm"], ["pressure_bar", "bar"], ["temperature_c", "°C"],
    ] as const;
    const telemetry = base.placements.flatMap((placement, index) =>
      quantities.map(([quantity, unit], slot) => ({
        binding_id: `tel-${index}-${slot}`, spatial_id: placement.placement_id, quantity, unit,
        source: "B43:perf", aggregation: "instant" as const, stale_after_ms: 1000,
      })),
    );
    const document = sealSpatialDocument({ ...base, bindings: { ...base.bindings, telemetry } });
    const adapter = new SpatialTelemetryAdapter(document);
    expect(adapter.bindingsCount).toBe(1000);
    const values = document.placements.flatMap((placement, index) =>
      quantities.map(([quantity], slot) => ({
        spatial_id: placement.placement_id, quantity, value: index + slot, unit: "1", status: "valid" as const,
      })),
    );
    const times: number[] = [];
    for (let sequence = 1; sequence <= 20; sequence += 1) {
      const frame: TelemetryFrame = { sequence, timestamp_ms: Date.now(), values };
      const start = performance.now();
      adapter.ingest(frame);
      times.push(performance.now() - start);
    }
    const result = {
      telemetry_bindings: adapter.bindingsCount,
      ingest_p95_ms: Number(p95(times).toFixed(2)),
      ingest_p99_ms: Number(p99(times).toFixed(2)),
      rejected: adapter.stats.rejected,
    };
    console.log("B47_TELEMETRY", JSON.stringify(result));
    expect(result.ingest_p95_ms).toBeLessThanOrEqual(50);
    expect(result.rejected).toBe(0);
  });
});
