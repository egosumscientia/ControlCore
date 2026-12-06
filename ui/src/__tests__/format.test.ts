import { describe, expect, it } from "vitest";
import { commandStage, formatMeasurement, statusLabel, statusTone } from "../format";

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
