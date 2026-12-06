import type { Measurement, MeasurementStatus } from "./types";

const DECIMALS: Record<string, number> = {
  rpm: 0,
  A: 2,
  V: 1,
  "°C": 1,
  "": 3,
};

export function formatMeasurement(measurement: Measurement): string {
  if (
    measurement.value === null ||
    measurement.value === undefined ||
    !Number.isFinite(measurement.value)
  ) {
    return "—";
  }
  const decimals = DECIMALS[measurement.unit] ?? 2;
  return measurement.value.toFixed(decimals);
}

export const STATUS_LABEL: Record<MeasurementStatus, string> = {
  valid: "VÁLIDA",
  stale: "OBSOLETA",
  invalid: "INVÁLIDA",
  unknown: "DESCONOCIDA",
};

export function statusLabel(status: MeasurementStatus): string {
  return STATUS_LABEL[status] ?? "DESCONOCIDA";
}

export function statusTone(status: MeasurementStatus): "good" | "warning" | "critical" | "neutral" {
  if (status === "valid") return "good";
  if (status === "stale") return "warning";
  if (status === "invalid") return "critical";
  return "neutral";
}

export function stateTone(state: string): "good" | "warning" | "critical" | "neutral" {
  if (state === "RUNNING" || state === "READY") return "good";
  if (state === "ENABLED" || state === "STOPPING" || state === "SELF_TEST") return "warning";
  if (state === "FAULT") return "critical";
  return "neutral";
}

export function timeLabel(nanoseconds: number): string {
  if (!nanoseconds) return "—";
  const date = new Date(nanoseconds / 1_000_000);
  return date.toLocaleTimeString("es-ES", { hour12: false });
}

export function commandStage(
  result: { requested: boolean; validated: boolean; accepted: boolean; executed: boolean; verified: boolean } | null,
): Array<{ label: string; reached: boolean }> {
  if (!result) {
    return [
      { label: "Solicitado", reached: false },
      { label: "Aceptado", reached: false },
      { label: "Ejecutado", reached: false },
      { label: "Verificado", reached: false },
    ];
  }
  return [
    { label: "Solicitado", reached: result.requested },
    { label: "Aceptado", reached: result.accepted },
    { label: "Ejecutado", reached: result.executed },
    { label: "Verificado", reached: result.verified },
  ];
}
