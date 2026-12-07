import { describe, expect, it } from "vitest";
import { INDUSTRIAL_CATALOG, catalogCoverage, createIndustrialCatalog, portsForSymbol } from "../catalog";
import { validateSymbolCatalog } from "../contracts";

const BASE_IDS = [
  "cc.motor.dc.pm", "cc.motor.dc.separately_excited", "cc.motor.dc.shunt", "cc.motor.dc.series",
  "cc.motor.bldc.trapezoidal", "cc.motor.pmsm.spm", "cc.motor.pmsm.ipm",
  "cc.motor.induction.squirrel_cage", "cc.motor.induction.wound_rotor",
  "cc.motor.synchronous.salient", "cc.motor.synchronous.cylindrical",
  "cc.motor.stepper.pm", "cc.motor.stepper.vr", "cc.motor.stepper.hybrid",
  "cc.motor.srm.analytic", "cc.motor.srm.tabulated",
  "cc.drive.h_bridge_dc", "cc.drive.inverter_lv", "cc.drive.inverter_hv", "cc.drive.srm_bridge",
  "cc.drive.stepper", "cc.drive.servo", "cc.drive.vfd",
  "cc.supply.acdc_24", "cc.supply.acdc_48", "cc.supply.dc_bus", "cc.supply.field",
  "cc.supply.precharge", "cc.supply.brake_chopper", "cc.supply.transformer",
  "cc.sensor.encoder_incremental", "cc.sensor.encoder_absolute", "cc.sensor.resolver", "cc.sensor.hall",
  "cc.sensor.current", "cc.sensor.voltage", "cc.sensor.pt1000", "cc.sensor.torque", "cc.sensor.speed",
  "cc.sensor.proximity",
  "cc.controller.esp32_s3", "cc.controller.s7_1200_g2", "cc.controller.hybrid", "cc.controller.hil",
  "cc.controller.virtual_plc",
  "cc.load.inertial", "cc.load.conveyor", "cc.load.pump_fan", "cc.load.dynamometer",
  "cc.load.linear_actuator", "cc.load.brake", "cc.load.friction", "cc.load.user_defined",
  "cc.protection.fuse", "cc.protection.breaker", "cc.protection.contactor", "cc.protection.overload",
  "cc.protection.over_under_voltage", "cc.protection.phase_loss", "cc.protection.watchdog",
  "cc.protection.safety_relay",
  "cc.connectivity.terminal", "cc.connectivity.junction", "cc.connectivity.tray",
  "cc.connectivity.connector", "cc.connectivity.ground_bar",
];

describe("B47.1 catálogo industrial ampliado", () => {
  it("conserva los 66 símbolos existentes con sus identificadores", () => {
    const coverage = catalogCoverage(INDUSTRIAL_CATALOG);
    expect(coverage.base_total).toBe(66);
    for (const id of BASE_IDS) {
      expect(INDUSTRIAL_CATALOG.symbols[id], id).toBeDefined();
      expect(INDUSTRIAL_CATALOG.symbols[id].id).toBe(id);
    }
    expect(coverage.familyCount).toBe(7);
    expect(coverage.variantCount).toBe(16);
  });

  it("añade al menos 28 componentes en los ocho grupos industriales", () => {
    const coverage = catalogCoverage(createIndustrialCatalog());
    expect(coverage.industrial_total).toBeGreaterThanOrEqual(28);
    expect(coverage.groupCount).toBe(8);
    expect(coverage.meetsIndustrialMinimum).toBe(true);
  });

  it("declara geometría, dimensiones, puertos y partes móviles válidas", () => {
    const catalog = createIndustrialCatalog();
    expect(validateSymbolCatalog(catalog)).toEqual([]);
    for (const entry of catalog.entries || []) {
      if (!(entry.metadata as Record<string, unknown> | undefined)?.category_group) continue;
      const definition = catalog.symbols[entry.symbol_id];
      expect(definition.dimensions_mm, entry.symbol_id).toBeDefined();
      expect(definition.moving_parts?.length, entry.symbol_id).toBeGreaterThan(0);
      expect(portsForSymbol(catalog, entry.symbol_id).length).toBeGreaterThan(0);
      const parts = new Set<string>();
      for (const part of definition.moving_parts || []) {
        expect(parts.has(part.part_id)).toBe(false);
        parts.add(part.part_id);
        expect(part.primitives.length).toBeGreaterThan(0);
      }
    }
  });

  it("expone puertos hidráulicos y neumáticos compatibles", () => {
    const fluid = portsForSymbol(INDUSTRIAL_CATALOG, "cc.fluid.pump.centrifugal");
    expect(fluid.some((port) => port.domain === "hydraulic")).toBe(true);
    const pneumatic = portsForSymbol(INDUSTRIAL_CATALOG, "cc.pneumatic.compressor");
    expect(pneumatic.some((port) => port.domain === "pneumatic")).toBe(true);
    const lifting = portsForSymbol(INDUSTRIAL_CATALOG, "cc.lifting.hoist");
    expect(lifting.some((port) => port.connection_types.includes("rope"))).toBe(true);
  });
});
