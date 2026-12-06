import { describe, expect, it } from "vitest";
import {
  connectionReport,
  validateConnectivity,
  validateFunctionalReferences,
  type FunctionalTopologyPort,
} from "../connectivity";
import { createDemoDocument, demoCatalog } from "../demo/scenes";
import { movePlacements, rebindRoute, rotatePlacements } from "../editor";
import { generateSpatialDocument } from "../generation";
import type { SpatialDocument } from "../types";

function fixture(): SpatialDocument {
  return createDemoDocument({ equipment: 48, routes: 36, levels: 1 });
}

function fakeTopology(document: SpatialDocument, options: { stale?: boolean } = {}): FunctionalTopologyPort {
  const ids = document.bindings.equipment.map((entry) => entry.functional_id);
  return {
    async listEquipment() {
      return ids.slice(0, options.stale ? ids.length - 1 : ids.length).map((functional_id) => ({ functional_id, kind: "motor" }));
    },
    async listConnections(equipmentId: string) {
      return document.routes
        .filter((route) => route.functional_connection_ref)
        .filter(() => options.stale !== true)
        .filter((route) => {
          const endpoint = route.from;
          return endpoint.kind === "port" && document.bindings.equipment.some((binding) => binding.spatial_id === endpoint.placement_id && binding.functional_id === equipmentId);
        })
        .map((route) => ({
          connection_id: route.functional_connection_ref!,
          from_functional_id: equipmentId,
          to_functional_id: equipmentId,
          domain: route.domain,
          connection_type: route.connection_type,
        }));
    },
    validateBinding() {
      return { valid: true, issues: [] };
    },
  };
}

describe("conectividad estructural", () => {
  it("valida los tres dominios del documento de demostración", () => {
    const document = fixture();
    expect(validateConnectivity(document, demoCatalog)).toEqual([]);
    const report = connectionReport(document, demoCatalog);
    expect(report.meets_domains).toBe(true);
    expect(report.by_domain.electrical).toBeGreaterThan(0);
    expect(report.by_domain.mechanical).toBeGreaterThan(0);
    expect(report.by_domain.communication).toBeGreaterThan(0);
    expect(report.ports_used).toBeGreaterThan(0);
    expect(report.diagnostics).toBe(0);
  });

  it("detecta dominio incompatible, puerto ausente, overflow, bus y ciclos", () => {
    const document = generateSpatialDocument({
      spatial_id: "sp:conn", template: "level", levels: 2,
      equipment: [
        { functional_id: "m1", equipment_kind: "motor", catalog_ref: "cc.motor.dc.pm" },
        { functional_id: "m2", equipment_kind: "motor", catalog_ref: "cc.motor.dc.pm" },
        { functional_id: "m3", equipment_kind: "motor", catalog_ref: "cc.motor.dc.pm" },
      ],
    }).document;
    const catalog = structuredClone(demoCatalog);
    for (const symbol of Object.values(catalog.symbols)) for (const port of symbol.ports || []) port.max_connections = 1;
    const [a, b, c] = document.placements;
    const route = (id: string, from: typeof a, to: typeof a, domain: "electrical" | "mechanical" | "communication", type: string) => ({
      route_id: id, domain, connection_type: type as never, layer_id: "connection",
      from: { kind: "port" as const, placement_id: from.placement_id, port_id: domain === "mechanical" ? "shaft" : domain === "communication" ? "comm" : "power" },
      to: { kind: "port" as const, placement_id: to.placement_id, port_id: domain === "mechanical" ? "shaft" : domain === "communication" ? "comm" : "power" },
      waypoints_mm: [{ x: 0, y: 0 }, { x: 1, y: 1 }],
      ...(domain === "communication" ? { bus_ref: "bus:1" } : {}),
    });
    document.routes = [
      route("r:ok", a, b, "electrical", "power_dc"),
      route("r:overflow", a, c, "electrical", "power_dc"),
      route("r:bad", a, b, "electrical", "power_dc"),
      route("r:mech1", a, b, "mechanical", "coupling"),
      route("r:mech2", b, c, "mechanical", "coupling"),
      route("r:mech3", c, a, "mechanical", "coupling"),
      route("r:bus", a, b, "communication", "ethernet"),
      route("r:missing", a, b, "electrical", "power_dc"),
    ];
    document.routes[2].connection_type = "shaft" as never;
    document.routes[2].to = { kind: "port", placement_id: b.placement_id, port_id: "nope" };
    document.routes[7].to = { kind: "port", placement_id: c.placement_id, port_id: "nope" };
    const codes = validateConnectivity(document, catalog).map((entry) => entry.code);
    expect(codes).toContain("SPATIAL_PORT_OVERFLOW");
    expect(codes).toContain("SPATIAL_PORT_MISSING");
    expect(codes).toContain("SPATIAL_MECHANICAL_CYCLE");
    expect(codes.filter((code) => code === "SPATIAL_PORT_DOMAIN_MISMATCH").length).toBeGreaterThan(0);
  });

  it("comprueba referencias funcionales sin modificar la escena", async () => {
    const document = fixture();
    const valid = await validateFunctionalReferences(document, fakeTopology(document));
    expect(valid.filter((entry) => entry.severity === "error")).toEqual([]);
    const stale = await validateFunctionalReferences(document, fakeTopology(document, { stale: true }), { strict: true });
    expect(stale.some((entry) => entry.code === "SPATIAL_BINDING_ORPHAN" && entry.severity === "error")).toBe(true);
    expect(stale.some((entry) => entry.code === "SPATIAL_REFERENCE_STALE" && entry.severity === "error")).toBe(true);
    expect(document.integrity.digest).toBe(fixture().integrity.digest);
  });

  it("las operaciones geométricas no crean ni reconectan topología", () => {
    const document = fixture();
    const before = connectionReport(document, demoCatalog);
    const bindings = structuredClone(document.bindings);
    const routeRefs = document.routes.map((route) => route.functional_connection_ref);
    const moved = movePlacements(document, [document.placements[0].placement_id], 250, 125).document;
    const rotated = rotatePlacements(moved, [document.placements[0].placement_id], 90).document;
    expect(connectionReport(rotated, demoCatalog)).toEqual(before);
    expect(rotated.bindings).toEqual(bindings);
    expect(rotated.routes.map((route) => route.functional_connection_ref)).toEqual(routeRefs);
    const route = rotated.routes.find((entry) => entry.domain === "electrical")!;
    const target = rotated.placements[1];
    const rebound = rebindRoute(rotated, demoCatalog, route.route_id, "from", target.placement_id, "power");
    expect(rebound.change.type).toBe("route:rebind");
    expect(rebound.document.bindings).toEqual(bindings);
    expect(rebound.document.routes.find((entry) => entry.route_id === route.route_id)?.functional_connection_ref)
      .toBe(route.functional_connection_ref);
  });
});
