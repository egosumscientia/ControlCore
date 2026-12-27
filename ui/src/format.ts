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

/** Limpia ruido binario de representación sin cambiar el valor numérico original. */
export function formatDecimal(value: string | number, significant = 10): string {
  const numeric = typeof value === "number" ? value : Number(value);
  if (!Number.isFinite(numeric)) return String(value);
  if (numeric === 0) return "0";
  const cleaned = Number(numeric.toPrecision(significant));
  return cleaned.toString();
}

/** Escala "bonita" con paso legible para ejes graduados. */
export function niceDomain(
  values: number[],
  targetTicks = 4,
): { min: number; max: number; step: number; ticks: number[] } {
  const finite = values.filter((value) => Number.isFinite(value));
  if (!finite.length) {
    return { min: 0, max: 1, step: 0.25, ticks: [0, 0.25, 0.5, 0.75, 1] };
  }
  let min = Math.min(...finite);
  let max = Math.max(...finite);
  if (min === max) {
    const pad = Math.abs(min) > 0 ? Math.abs(min) * 0.05 : 1;
    min -= pad;
    max += pad;
  }
  const rawStep = (max - min) / Math.max(1, targetTicks);
  const magnitude = 10 ** Math.floor(Math.log10(rawStep));
  const normalized = rawStep / magnitude;
  const factor = normalized <= 1 ? 1 : normalized <= 2 ? 2 : normalized <= 2.5 ? 2.5 : normalized <= 5 ? 5 : 10;
  const step = factor * magnitude;
  const niceMin = Math.floor(min / step) * step;
  const niceMax = Math.ceil(max / step) * step;
  const ticks: number[] = [];
  const count = Math.round((niceMax - niceMin) / step);
  for (let index = 0; index <= count; index += 1) {
    ticks.push(Number((niceMin + index * step).toPrecision(12)));
  }
  return { min: niceMin, max: niceMax, step, ticks };
}

export function formatTick(value: number, step: number): string {
  const decimals = step >= 1 ? 0 : Math.min(4, Math.ceil(-Math.log10(step)));
  return value.toLocaleString("es-CO", {
    minimumFractionDigits: decimals,
    maximumFractionDigits: decimals,
  });
}

export function formatTimeMs(epochMs: number): string {
  if (!Number.isFinite(epochMs)) return "—";
  return new Date(epochMs).toLocaleTimeString("es-ES", { hour12: false });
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
