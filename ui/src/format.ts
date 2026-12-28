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
  if (!nanoseconds || !Number.isFinite(nanoseconds)) return "—";
  const date = new Date(nanoseconds / 1_000_000);
  if (!Number.isFinite(date.getTime())) return "—";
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
    let pad = Math.abs(min) > 0 ? Math.abs(min) * 0.05 : 1;
    if (!Number.isFinite(pad) || pad === 0) pad = Math.abs(min) || 1;
    min -= pad;
    max += pad;
    if (!Number.isFinite(min) || !Number.isFinite(max)) {
      const scale = Math.max(Math.abs(finite[0]), 1);
      min = -scale;
      max = scale;
    }
  }
  // Normaliza el cálculo para evitar desbordamiento o subdesbordamiento de
  // min/max cuando la magnitud es extrema, y vuelve a la escala original.
  const scale = Math.max(Math.abs(min), Math.abs(max)) || 1;
  let a = min / scale;
  let b = max / scale;
  if (!(b > a)) {
    const pad = Math.max(Math.abs(a), Math.abs(b), 1e-12) * 0.05;
    a -= pad;
    b += pad;
  }
  const rawStep = (b - a) / Math.max(1, targetTicks);
  const magnitude = 10 ** Math.floor(Math.log10(rawStep));
  const normalized = rawStep / magnitude;
  const factor = normalized <= 1 ? 1 : normalized <= 2 ? 2 : normalized <= 2.5 ? 2.5 : normalized <= 5 ? 5 : 10;
  const stepNormalized = factor * magnitude;
  let niceMinNormalized = Math.floor(a / stepNormalized) * stepNormalized;
  let niceMaxNormalized = Math.ceil(b / stepNormalized) * stepNormalized;
  if (
    !Number.isFinite(niceMinNormalized) ||
    !Number.isFinite(niceMaxNormalized) ||
    !(niceMaxNormalized > niceMinNormalized)
  ) {
    niceMinNormalized = a;
    niceMaxNormalized = b;
  }
  let minValue = niceMinNormalized * scale;
  let maxValue = niceMaxNormalized * scale;
  if (!Number.isFinite(minValue) || !Number.isFinite(maxValue) || !(maxValue > minValue)) {
    minValue = min;
    maxValue = max;
  }
  if (!Number.isFinite(minValue) || !Number.isFinite(maxValue) || !(maxValue > minValue)) {
    return { min: 0, max: 1, step: 0.25, ticks: [0, 0.25, 0.5, 0.75, 1] };
  }
  const spanNormalized = niceMaxNormalized - niceMinNormalized;
  let count = Math.round(spanNormalized / stepNormalized);
  if (!Number.isFinite(count) || count < 1 || count > 1000) {
    count = Math.max(1, Math.min(1000, Math.round(targetTicks)));
  }
  const stepRaw = (spanNormalized / count) * scale;
  const step = Number.isFinite(stepRaw) && stepRaw > 0 ? stepRaw : scale > 0 && Number.isFinite(scale) ? scale : 1;
  const ticks: number[] = [];
  for (let index = 0; index <= count; index += 1) {
    const t = index / count;
    const value = minValue * (1 - t) + maxValue * t;
    ticks.push(Number(value.toPrecision(12)));
  }
  return { min: minValue, max: maxValue, step, ticks };
}

/** Posición normalizada [0,1] dentro de un dominio, sin desbordar el rango. */
export function domainFraction(value: number, min: number, max: number): number {
  if (!Number.isFinite(value) || !Number.isFinite(min) || !Number.isFinite(max) || max === min) return 0.5;
  const span = max - min;
  if (Number.isFinite(span) && span > 0) return (value - min) / span;
  const halfSpan = max / 2 - min / 2;
  const halfOffset = value / 2 - min / 2;
  if (Number.isFinite(halfSpan) && halfSpan > 0 && Number.isFinite(halfOffset)) return halfOffset / halfSpan;
  const scale = Math.max(Math.abs(min), Math.abs(max));
  if (!Number.isFinite(scale) || scale === 0) return 0.5;
  const denominator = max / scale - min / scale;
  const numerator = value / scale - min / scale;
  return denominator > 0 && Number.isFinite(numerator) ? numerator / denominator : 0.5;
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

/** Analiza un campo numérico de texto sin sustituir valores inválidos por cero. */
export function parseFiniteInput(
  text: string,
  options?: { min?: number; max?: number },
): number | null {
  const trimmed = text.trim();
  if (!trimmed || !/^[+-]?(?:\d+\.?\d*|\.\d+)(?:[eE][+-]?\d+)?$/.test(trimmed)) return null;
  const value = Number(trimmed);
  if (!Number.isFinite(value)) return null;
  if (options?.min !== undefined && value < options.min) return null;
  if (options?.max !== undefined && value > options.max) return null;
  return value;
}
