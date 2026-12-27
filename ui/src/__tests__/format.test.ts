import { describe, expect, it } from "vitest";
import { commandStage, formatDecimal, formatMeasurement, formatTick, niceDomain, statusLabel, statusTone } from "../format";

describe("measurement formatting", () => {
  it("formats values and reports status labels", () => {
    expect(
      formatMeasurement({ value: 12.345, unit: "A", valid: false, status: "invalid" }),
    ).toBe("12.35");
    expect(statusLabel("invalid")).toBe("INVÁLIDA");
    expect(statusLabel("stale")).toBe("OBSOLETA");
    expect(statusLabel("unknown")).toBe("DESCONOCIDA");
    expect(statusTone("valid")).toBe("good");
    expect(statusTone("stale")).toBe("warning");
    expect(statusTone("invalid")).toBe("critical");
  });

  it("formats engineering units", () => {
    expect(formatMeasurement({ value: 300.4, unit: "rpm", valid: true, status: "valid" })).toBe("300");
    expect(formatMeasurement({ value: 24.02, unit: "V", valid: true, status: "valid" })).toBe("24.0");
    expect(formatMeasurement({ value: 31.25, unit: "°C", valid: true, status: "valid" })).toBe("31.3");
    expect(formatMeasurement({ value: null, unit: "A", valid: false, status: "unknown" })).toBe("—");
  });
});

describe("command stages", () => {
  it("keeps requested, accepted, executed and verified distinct", () => {
    expect(
      commandStage({
        requested: true,
        validated: true,
        accepted: false,
        executed: false,
        verified: false,
      }).map((stage) => stage.reached),
    ).toEqual([true, false, false, false]);
  });
});

describe("precision and scientific scales", () => {
  it("removes binary floating point noise without changing the number", () => {
    expect(formatDecimal("0.59999999999999998")).toBe("0.6");
    expect(formatDecimal("27.600000000000001")).toBe("27.6");
    expect(formatDecimal("1.0000000000000001e-05")).toBe("0.00001");
    expect(Number(formatDecimal("0.014999999999999999"))).toBe(0.015);
  });

  it("builds readable graduated domains and ticks", () => {
    const domain = niceDomain([1.2, 1.2], 4);
    expect(domain.min).toBeLessThan(1.2);
    expect(domain.max).toBeGreaterThan(1.2);
    expect(domain.ticks.length).toBeGreaterThan(2);
    expect(formatTick(27.6, 2.5)).toBe("28");
    expect(formatTick(0.6, 0.2)).toBe("0,6");
  });
});
