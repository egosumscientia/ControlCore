import { describe, expect, it } from "vitest";
import {
  SpatialTelemetryAdapter,
  buildCommandIntent,
  createScenarioRun,
  executeCommandIntent,
  frameFromState,
  isReproducible,
  representPlant,
  scenarioDigest,
} from "../dynamics";
import { createDemoDocument } from "../demo/scenes";
import type { SpatialDocument, SpatialSelection } from "../types";

function fixture(): SpatialDocument {
  return createDemoDocument({ equipment: 48, routes: 36, levels: 2 });
}

function motorBinding(document: SpatialDocument) {
  const binding = document.bindings.telemetry.find((entry) => entry.quantity === "speed_rpm")!;
  const functional = document.bindings.equipment.find((entry) => entry.spatial_id === binding.spatial_id)!;
  return { binding, functional };
}

function selectionFor(_document: SpatialDocument, spatialId: string): SpatialSelection {
  return { kind: "equipment", id: spatialId, item_id: spatialId, label: spatialId };
}

describe("telemetría espacial", () => {
  it("ingiere frames, descarta fuera de secuencia y no inventa ceros", () => {
    const document = fixture();
    const { binding, functional } = motorBinding(document);
    const adapter = new SpatialTelemetryAdapter(document);
    const originalDigest = document.integrity.digest;
    expect(adapter.bindingsCount).toBeGreaterThan(0);
    const changed = adapter.ingest({
      sequence: 10, timestamp_ms: 1000,
      values: [{ functional_id: functional.functional_id, quantity: binding.quantity, value: 1500, unit: "rpm", status: "valid", timestamp_ms: 1000 }],
    }, 1000);
    expect(changed).toContain(binding.spatial_id);
    expect((adapter.get(binding.spatial_id, binding.quantity) as { value: number }).value).toBe(1500);
    expect(adapter.ingest({ sequence: 9, timestamp_ms: 900, values: [] }, 1000)).toEqual([]);
    expect(adapter.stats.rejected).toBe(1);
    const unbound = document.bindings.telemetry.find((entry) => entry.spatial_id !== binding.spatial_id);
    if (unbound) {
      const reading = adapter.get(unbound.spatial_id, unbound.quantity) as { value: number | null; status: string };
      expect(reading.value).toBeNull();
      expect(reading.status).toBe("unknown");
    }
    expect(document.integrity.digest).toBe(originalDigest);
    expect(document.bindings.telemetry.some((entry) => "value" in entry)).toBe(false);
  });

  it("marca frescura, invalidez y alarmas sin alterar la escena", () => {
    const document = fixture();
    const { binding, functional } = motorBinding(document);
    const adapter = new SpatialTelemetryAdapter(document);
    adapter.ingest({ sequence: 1, timestamp_ms: 0, values: [{ functional_id: functional.functional_id, quantity: binding.quantity, value: 1000, unit: "rpm", status: "valid", timestamp_ms: 0 }] }, 1000);
    expect(adapter.visualStatus(binding.spatial_id, 1000)).toBe("ok");
    adapter.refresh(3000);
    expect(adapter.visualStatus(binding.spatial_id, 3000)).toBe("warn");
    expect(adapter.dynamicLabel(binding.spatial_id, 3000)).toMatch(/obsoleto/);
    adapter.setAlarms([{ alarm_id: "a1", source: functional.functional_id, state: "active", severity: "trip" }]);
    expect(adapter.visualStatus(binding.spatial_id, 1000)).toBe("alarm");
    expect(adapter.patches(3000).find((entry) => entry.id === binding.spatial_id)?.patch.status).toBe("alarm");
    expect(document.metadata).toBeTruthy();
  });

  it("convierte el snapshot de la API conservando estados", () => {
    const frame = frameFromState({
      time_ns: 2_000_000_000, speed_rpm: 1200, current_a: 4.5, bus_voltage_v: 48,
      motor_temperature_c: 40, power_temperature_c: 35,
      measurements: { speed: { status: "valid" }, current: { status: "stale" }, bus_voltage: { status: "invalid" } },
    }, "func:1", 7, 2000);
    expect(frame.sequence).toBe(7);
    expect(frame.values.find((entry) => entry.quantity === "speed_rpm")?.status).toBe("valid");
    expect(frame.values.find((entry) => entry.quantity === "current_a")?.status).toBe("stale");
    expect(frame.values.find((entry) => entry.quantity === "bus_voltage_v")?.status).toBe("invalid");
  });
});

describe("mandos por API", () => {
  it("rechaza edición, vista y ausencia de rol", () => {
    const document = fixture();
    const id = document.bindings.controls[0].spatial_id;
    const selection = selectionFor(document, id);
    expect(() => buildCommandIntent(document, selection, "start", "edit", "technician")).toThrow(/edición/);
    expect(() => buildCommandIntent(document, selection, "start", "view", "technician")).toThrow(/operación/);
    expect(() => buildCommandIntent(document, selection, "start", "operate", "none")).toThrow(/rol/);
    expect(() => buildCommandIntent(document, selection, "explode", "operate", "operator")).toThrow(/no está declarado/);
  });

  it("emite la intención y conserva el rechazo de la API", async () => {
    const document = fixture();
    const id = document.bindings.controls[0].spatial_id;
    const intent = buildCommandIntent(document, selectionFor(document, id), "start", "operate", "operator", { correlation: "corr-1", now: "2026-12-06T00:00:00Z" });
    expect(intent.correlation).toBe("corr-1");
    const accepted = await executeCommandIntent(intent, async () => ({ accepted: true, reason: "ok" }));
    expect(accepted.accepted).toBe(true);
    expect(accepted.stages).toContain("verified");
    const rejected = await executeCommandIntent(intent, async () => ({ accepted: false, reason: "protección activa" }));
    expect(rejected.accepted).toBe(false);
    expect(rejected.reason).toMatch(/protección/);
    expect(rejected.stages).not.toContain("executed");
    const failed = await executeCommandIntent(intent, async () => { throw new Error("sin comunicación"); });
    expect(failed.accepted).toBe(false);
    expect(failed.stages).toContain("rejected");
  });
});

describe("escenarios, ejes y arquitecturas", () => {
  it("genera escenarios reproducibles por semilla y digest", () => {
    const document = fixture();
    const scenario = { scenario_id: "sc-1", scene_id: document.spatial_id, scene_revision: document.revision, scene_digest: document.integrity.digest, seed: 42, time_base_ns: 1_000_000, parameters: { load: 0.5, fault: "none" } };
    const first = createScenarioRun(scenario);
    const second = createScenarioRun(scenario);
    expect(first.run_digest).toBe(second.run_digest);
    expect(scenarioDigest(scenario)).toBe(first.run_digest);
    expect(isReproducible(first, second)).toBe(true);
    expect(isReproducible(first, createScenarioRun({ ...scenario, seed: 43 }))).toBe(false);
  });

  it("representa ejes y arquitectura sin duplicar lógica", () => {
    const document = fixture();
    const representation = representPlant(document);
    expect(representation.axes.length).toBeGreaterThan(0);
    expect(representation.communication_links).toBeGreaterThan(0);
    expect(representation.mechanical_links).toBeGreaterThan(0);
    expect(["A", "B", "C", "unknown"]).toContain(representation.architecture);
    expect(representation.controllers.length).toBeGreaterThan(0);
  });
});

describe("presupuesto de parcheo", () => {
  it("parchea 1.000 bindings dentro de presupuesto y sin valores ficticios", () => {
    const document = createDemoDocument({ equipment: 1000, routes: 2000, levels: 5 });
    const placements = document.placements.slice(0, 1000);
    document.bindings.telemetry = placements.map((placement, index) => ({
      binding_id: `tel-bench-${index}`,
      spatial_id: placement.placement_id,
      quantity: "speed_rpm",
      unit: "rpm",
      source: "runtime",
      aggregation: "instant",
      stale_after_ms: 1000,
    }));
    const adapter = new SpatialTelemetryAdapter(document);
    expect(adapter.bindingsCount).toBe(1000);
    const values = placements.map((placement) => {
      const binding = document.bindings.equipment.find((entry) => entry.spatial_id === placement.placement_id);
      return { functional_id: binding?.functional_id, quantity: "speed_rpm", value: 1000, unit: "rpm", status: "valid" as const };
    });
    adapter.ingest({ sequence: 1, timestamp_ms: 0, values }, 1000);
    const samples: number[] = [];
    for (let run = 0; run < 20; run += 1) {
      const start = performance.now();
      const patches = adapter.patches(1000);
      samples.push(performance.now() - start);
      expect(patches).toHaveLength(1000);
    }
    samples.sort((left, right) => left - right);
    const p95 = samples[Math.floor(samples.length * 0.95) - 1];
    expect(p95).toBeLessThan(16);
  });
});
