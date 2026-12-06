import { describe, expect, it } from "vitest";
import { generateSpatialDocument } from "../generation";
import { verifySpatialIntegrity } from "../contracts";
import { buildScene } from "../scene-builder";
import { demoCatalog } from "../demo/scenes";
import { validateSpatialDocument } from "../validation";

const EQUIPMENT = [
  { functional_id: "axis-1", equipment_kind: "motor", catalog_ref: "cc.motor.pmsm.ipm", label: "M1" },
  { functional_id: "axis-2", equipment_kind: "motor", catalog_ref: "cc.motor.dc.pm", label: "M2" },
  { functional_id: "drive-1", equipment_kind: "drive", catalog_ref: "cc.drive.servo" },
  { functional_id: "plc-1", equipment_kind: "controller", catalog_ref: "cc.controller.esp32_s3" },
  { functional_id: "load-1", equipment_kind: "load", catalog_ref: "cc.load.inertial" },
];

describe("generación determinista de layouts", () => {
  it("produce el mismo digest con los mismos insumos", () => {
    const input = {
      spatial_id: "sp:gen", template: "electrical_room" as const, equipment: EQUIPMENT,
      connections: [
        { functional_connection_ref: "axis-1-power", from_functional_id: "drive-1", to_functional_id: "axis-1", domain: "electrical" as const, connection_type: "power_dc" as const },
        { functional_connection_ref: "axis-1-shaft", from_functional_id: "axis-1", to_functional_id: "load-1", domain: "mechanical" as const, connection_type: "coupling" as const },
        { functional_connection_ref: "plc-axis-1", from_functional_id: "plc-1", to_functional_id: "drive-1", domain: "communication" as const, connection_type: "ethernet" as const },
      ],
    };
    const first = generateSpatialDocument(input);
    const second = generateSpatialDocument(input);
    expect(first.report.digest).toBe(second.report.digest);
    expect(first.document.integrity.digest).toBe(second.document.integrity.digest);
    expect(verifySpatialIntegrity(first.document)).toBe(true);
    expect(first.report.placed).toBe(EQUIPMENT.length);
    expect(first.document.routes).toHaveLength(3);
    expect(validateSpatialDocument(first.document, demoCatalog).filter((entry) => entry.severity === "error")).toEqual([]);
    expect(() => buildScene(first.document, demoCatalog)).not.toThrow();
  });

  it("no inventa equipos sin catálogo ni conexiones sin extremos", () => {
    const result = generateSpatialDocument({
      spatial_id: "sp:gen",
      template: "site",
      equipment: [
        { functional_id: "known", equipment_kind: "motor", catalog_ref: "cc.motor.pmsm.spm" },
        { functional_id: "unknown", equipment_kind: "motor", catalog_ref: "cc.motor.inventado" },
      ],
      connections: [
        { functional_connection_ref: "c1", from_functional_id: "known", to_functional_id: "unknown", domain: "electrical", connection_type: "power_dc" },
      ],
    });
    expect(result.report.placed).toBe(1);
    expect(result.report.unplaced).toEqual([{ functional_id: "unknown", reason: "no_catalog" }]);
    expect(result.report.omitted_connections).toEqual(["c1"]);
    expect(result.document.routes).toHaveLength(0);
    expect(result.document.placements).toHaveLength(1);
  });

  it("marca no_space cuando la plantilla no admite más equipos", () => {
    const equipment = Array.from({ length: 40 }, (_, index) => ({
      functional_id: `motor-${index}`, equipment_kind: "motor", catalog_ref: "cc.motor.dc.pm",
    }));
    const result = generateSpatialDocument({ spatial_id: "sp:bench", template: "bench", equipment });
    expect(result.report.unplaced.some((entry) => entry.reason === "no_space")).toBe(true);
  });
});
