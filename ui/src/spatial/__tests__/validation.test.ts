import { describe, expect, it } from "vitest";
import {
  canonicalSpatialJson,
  documentDigest,
  normalizeSpatialDocument,
  sealSpatialDocument,
  verifySpatialIntegrity,
  validateSceneContract,
  validateSymbolCatalog,
} from "../contracts";
import { INDUSTRIAL_CATALOG, catalogCoverage, createIndustrialCatalog } from "../catalog";
import { createDemoDocument, demoCatalog } from "../demo/scenes";
import { generateSpatialDocument } from "../generation";
import { buildScene } from "../scene-builder";
import { validateSpatialDocument } from "../validation";
import type { SpatialDocument } from "../types";

function minimalDocument(): SpatialDocument {
  return generateSpatialDocument({
    spatial_id: "sp:test",
    template: "level",
    levels: 2,
    equipment: [
      { functional_id: "motor-1", equipment_kind: "motor", catalog_ref: "cc.motor.dc.pm" },
      { functional_id: "motor-2", equipment_kind: "motor", catalog_ref: "cc.motor.dc.pm" },
      { functional_id: "motor-3", equipment_kind: "motor", catalog_ref: "cc.motor.dc.pm" },
    ],
  }).document;
}

function errors(document: SpatialDocument) {
  return validateSpatialDocument(document, demoCatalog).filter((entry) => entry.severity === "error");
}

describe("canonicalización e integridad", () => {
  it("produce un digest estable y round-trip sin pérdida", () => {
    const document = createDemoDocument({ equipment: 24, routes: 12, levels: 1 });
    expect(verifySpatialIntegrity(document)).toBe(true);
    const normalized = normalizeSpatialDocument(document);
    expect(canonicalSpatialJson(normalized)).toBe(canonicalSpatialJson(document));
    const resealed = sealSpatialDocument(structuredClone(normalized));
    expect(resealed.integrity.digest).toBe(document.integrity.digest);
    expect(documentDigest(resealed)).toBe(resealed.integrity.digest);
  });

  it("ordena IDs y normaliza ángulos y longitudes", () => {
    const document = structuredClone(createDemoDocument({ equipment: 12, routes: 8, levels: 1 }));
    document.frames.reverse();
    document.placements[0].rotation_deg = -90.0006;
    document.placements[0].anchor_mm = { x: 10.4, y: 20.6 };
    const normalized = normalizeSpatialDocument(document);
    expect(normalized.placements[0].anchor_mm).toEqual({ x: 10, y: 21 });
    expect(normalized.placements.find((entry) => entry.rotation_deg === 269.999)).toBeTruthy();
    const frameIds = normalized.frames.map((entry) => entry.frame_id);
    expect(frameIds).toEqual([...frameIds].sort((left, right) => left.localeCompare(right)));
  });

  it("detecta manipulación del documento", () => {
    const document = structuredClone(createDemoDocument({ equipment: 12, routes: 8, levels: 1 }));
    document.title = "Manipulado";
    expect(verifySpatialIntegrity(document)).toBe(false);
  });
});

describe("validación estructural controlcore.spatial/1", () => {
  it("acepta el documento de demostración", () => {
    expect(errors(createDemoDocument({ equipment: 24, routes: 12, levels: 2 }))).toEqual([]);
  });

  it("rechaza IDs duplicados, marcos ausentes y ciclos", () => {
    const document = minimalDocument();
    document.frames.push(
      { frame_id: "cycle:a", kind: "area", parent_id: "cycle:b", origin_mm: { x: 0, y: 0 }, rotation_deg: 0 },
      { frame_id: "cycle:b", kind: "area", parent_id: "cycle:a", origin_mm: { x: 0, y: 0 }, rotation_deg: 0 },
    );
    document.placements[1].placement_id = document.placements[0].placement_id;
    document.placements[2].frame_id = "gen:missing";
    const codes = errors(document).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_DUPLICATE_ID");
    expect(codes).toContain("SPATIAL_FRAME_MISSING");
  });

  it("rechaza profundidad de marcos mayor que 8", () => {
    const document = minimalDocument();
    for (let index = 0; index < 9; index += 1) {
      document.frames.push({
        frame_id: `deep:${index}`,
        kind: "area",
        parent_id: index === 0 ? "gen:level:1" : `deep:${index - 1}`,
        origin_mm: { x: 0, y: 0 },
        rotation_deg: 0,
      });
    }
    expect(errors(document).map((entry) => entry.code)).toContain("SPATIAL_FRAME_DEPTH");
  });

  it("rechaza falta de capa obligatoria, orden duplicado y opacidad inválida", () => {
    const document = minimalDocument();
    document.layers = document.layers.filter((layer) => layer.kind !== "equipment");
    document.layers[0].opacity = 2;
    document.layers.push({ ...document.layers[0], layer_id: "structure:copy", order: document.layers[0].order });
    const codes = errors(document).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_LAYER_MISSING");
    expect(codes).toContain("SPATIAL_DUPLICATE_ORDER");
    expect(codes).toContain("SPATIAL_LAYER_OPACITY");
  });

  it("rechaza símbolo explícito inexistente y huella inválida", () => {
    const document = minimalDocument();
    document.placements[0].symbol_id = "cc.motor.noexiste";
    document.placements[1].footprint_mm.width = 0;
    const codes = errors(document).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_SYMBOL_MISSING");
    expect(codes).toContain("SPATIAL_FOOTPRINT");
  });

  it("rechaza dominio incompatible, puerto ausente y cardinalidad excedida", () => {
    const catalog = structuredClone(INDUSTRIAL_CATALOG);
    for (const definition of Object.values(catalog.symbols)) {
      for (const port of definition.ports || []) port.max_connections = 1;
    }
    const document = minimalDocument();
    const first = document.placements[0];
    const second = document.placements[1];
    const third = document.placements[2];
    document.routes = [
      {
        route_id: "rt:bad-domain", domain: "electrical", connection_type: "power_dc", layer_id: "connection",
        from: { kind: "port", placement_id: first.placement_id, port_id: "shaft" },
        to: { kind: "port", placement_id: second.placement_id, port_id: "power" }, waypoints_mm: [{ x: 0, y: 0 }, { x: 1, y: 1 }],
      },
      {
        route_id: "rt:missing", domain: "electrical", connection_type: "power_dc", layer_id: "connection",
        from: { kind: "port", placement_id: first.placement_id, port_id: "nope" },
        to: { kind: "port", placement_id: second.placement_id, port_id: "power" }, waypoints_mm: [{ x: 0, y: 0 }, { x: 1, y: 1 }],
      },
      {
        route_id: "rt:overflow", domain: "electrical", connection_type: "power_dc", layer_id: "connection",
        from: { kind: "port", placement_id: first.placement_id, port_id: "power" },
        to: { kind: "port", placement_id: third.placement_id, port_id: "power" }, waypoints_mm: [{ x: 0, y: 0 }, { x: 1, y: 1 }],
      },
      {
        route_id: "rt:overflow-2", domain: "electrical", connection_type: "power_dc", layer_id: "connection",
        from: { kind: "port", placement_id: first.placement_id, port_id: "power" },
        to: { kind: "port", placement_id: second.placement_id, port_id: "power" }, waypoints_mm: [{ x: 0, y: 0 }, { x: 1, y: 1 }],
      },
    ];
    const codes = validateSpatialDocument(document, catalog).filter((entry) => entry.severity === "error").map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_PORT_DOMAIN_MISMATCH");
    expect(codes).toContain("SPATIAL_PORT_MISSING");
    expect(codes).toContain("SPATIAL_PORT_OVERFLOW");
  });

  it("detecta ciclos mecánicos y rutas degeneradas", () => {
    const document = minimalDocument();
    const [a, b, c] = document.placements;
    const edge = (id: string, from: typeof a, to: typeof a) => ({
      route_id: id, domain: "mechanical" as const, connection_type: "coupling" as const, layer_id: "connection",
      from: { kind: "port" as const, placement_id: from.placement_id, port_id: "shaft" },
      to: { kind: "port" as const, placement_id: to.placement_id, port_id: "shaft" },
      waypoints_mm: [{ x: 0, y: 0 }, { x: 1, y: 1 }],
    });
    document.routes = [edge("rt:a-b", a, b), edge("rt:b-c", b, c), edge("rt:c-a", c, a)];
    document.routes[0].waypoints_mm = [{ x: 0, y: 0 }];
    const codes = errors(document).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_MECHANICAL_CYCLE");
    expect(codes).toContain("SPATIAL_ROUTE_DEGENERATE");
  });

  it("detecta vínculos huérfanos y cantidades duplicadas", () => {
    const document = minimalDocument();
    document.bindings.telemetry.push(
      { binding_id: "tel:1", spatial_id: document.placements[0].placement_id, quantity: "speed_rpm", unit: "rpm", source: "runtime", aggregation: "instant", stale_after_ms: 1000 },
      { binding_id: "tel:2", spatial_id: document.placements[0].placement_id, quantity: "speed_rpm", unit: "rpm", source: "runtime", aggregation: "instant", stale_after_ms: 1000 },
      { binding_id: "tel:3", spatial_id: "missing", quantity: "current_a", unit: "A", source: "runtime", aggregation: "instant", stale_after_ms: 1000 },
    );
    const codes = errors(document).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_BINDING_DUPLICATE");
    expect(codes).toContain("SPATIAL_BINDING_ORPHAN");
  });
});

describe("catálogo y escena", () => {
  it("cubre 66 equipos, 7 familias y 16 variantes", () => {
    const coverage = catalogCoverage(createIndustrialCatalog());
    expect(coverage.total).toBeGreaterThanOrEqual(66);
    expect(coverage.familyCount).toBe(7);
    expect(coverage.variantCount).toBe(16);
    expect(coverage.meetsMinimum).toBe(true);
    expect(validateSymbolCatalog(demoCatalog)).toEqual([]);
  });

  it("rechaza catálogos sin reserva o con puertos incoherentes", () => {
    const catalog = structuredClone(INDUSTRIAL_CATALOG);
    delete catalog.symbols[catalog.fallback_id];
    const symbol = catalog.symbols["cc.motor.dc.pm"];
    symbol.ports = [{ port_id: "p", label: "p", domain: "electrical", connection_types: ["shaft"], position_mm: { x: 0, y: 0 }, direction: "left", max_connections: 0 }];
    const codes = validateSymbolCatalog(catalog).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_SYMBOL_MISSING");
    expect(codes).toContain("SYMBOL_PORT_DOMAIN");
    expect(codes).toContain("SYMBOL_PORT_CARDINALITY");
  });

  it("rechaza contenido ejecutable en símbolos y bindings en la escena", () => {
    const catalog = structuredClone(INDUSTRIAL_CATALOG);
    catalog.symbols["cc.motor.dc.pm"].primitives = [
      { type: "foreignObject" as never, x: 0, y: 0, width: 10, height: 10 } as never,
      { type: "path", d: "M0 0 url(javascript:alert(1))" },
    ];
    const codes = validateSymbolCatalog(catalog).map((entry) => entry.code);
    expect(codes).toContain("SYMBOL_PRIMITIVE");
    expect(codes).toContain("SYMBOL_UNSAFE");
    const scene = buildScene(createDemoDocument({ equipment: 12, routes: 8, levels: 1 }), demoCatalog);
    (scene as unknown as Record<string, unknown>).bindings = { equipment: [] };
    expect(validateSceneContract(scene).map((entry) => entry.code)).toContain("SPATIAL_SCENE_BINDINGS");
  });

  it("valida la escena resuelta", () => {
    const scene = buildScene(createDemoDocument({ equipment: 12, routes: 8, levels: 1 }), demoCatalog);
    expect(validateSceneContract(scene)).toEqual([]);
    scene.lod.level = 5;
    scene.items[0].bounds.width = Number.NaN;
    const codes = validateSceneContract(scene).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_SCENE_LOD");
    expect(codes).toContain("SPATIAL_SCENE_BOUNDS");
  });
});
