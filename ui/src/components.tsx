import { useState } from "react";
import { formatMeasurement, statusLabel, statusTone } from "./format";
import type { Measurement } from "./types";

export type Tone = "good" | "warning" | "critical" | "neutral" | "info";

export function Badge({ tone, children }: { tone: Tone; children: React.ReactNode }) {
  return <span className={`badge badge-${tone}`}>{children}</span>;
}

export function Banner({
  tone,
  title,
  detail,
}: {
  tone: Tone;
  title: string;
  detail?: string;
}) {
  return (
    <div className={`banner banner-${tone}`} role="status">
      <strong>{title}</strong>
      {detail ? <span>{detail}</span> : null}
    </div>
  );
}

export function MeasurementCard({
  label,
  measurement,
}: {
  label: string;
  measurement: Measurement;
}) {
  const display =
    measurement.status === "valid" || measurement.status === "stale"
      ? formatMeasurement(measurement)
      : "—";
  return (
    <article className="measurement-card">
      <div className="measurement-label">{label}</div>
      <div className="measurement-value">
        {display}
        <span className="measurement-unit">{measurement.unit}</span>
      </div>
      <div className={`measurement-status status-${measurement.status}`}>
        {statusLabel(measurement.status)}
      </div>
    </article>
  );
}

export function CommandStages({
  result,
}: {
  result: {
    requested: boolean;
    accepted: boolean;
    executed: boolean;
    verified: boolean;
  } | null;
}) {
  const stages = [
    ["Solicitado", result?.requested],
    ["Aceptado", result?.accepted],
    ["Ejecutado", result?.executed],
    ["Verificado", result?.verified],
  ] as const;
  return (
    <ol className="stage-list" aria-label="Etapas del comando">
      {stages.map(([label, reached]) => (
        <li key={label} className={reached ? "stage reached" : "stage"}>
          <span aria-hidden="true">{reached ? "✓" : "○"}</span> {label}
        </li>
      ))}
    </ol>
  );
}

export type TrendPoint = { value: number | null; time: number };

export function Sparkline({
  title,
  unit,
  points,
  color,
  status,
}: {
  title: string;
  unit: string;
  points: TrendPoint[];
  color: string;
  status: Measurement["status"];
}) {
  const [hover, setHover] = useState<number | null>(null);
  const width = 240;
  const height = 58;
  const pad = 4;
  const values = points
    .filter((point): point is { value: number; time: number } => point.value !== null)
    .map((point) => point.value);
  const minimum = values.length ? Math.min(...values) : 0;
  const maximum = values.length ? Math.max(...values) : 1;
  const range = maximum - minimum || 1;
  const x = (index: number) =>
    pad + (points.length <= 1 ? 0 : (index / (points.length - 1)) * (width - pad * 2));
  const y = (value: number) =>
    height - pad - ((value - minimum) / range) * (height - pad * 2);
  let drawing = false;
  const path = points
    .map((point, index) => {
      if (point.value === null) {
        drawing = false;
        return "";
      }
      const segment = `${drawing ? "L" : "M"}${x(index).toFixed(1)},${y(point.value).toFixed(1)}`;
      drawing = true;
      return segment;
    })
    .filter(Boolean)
    .join(" ");
  const latestIndex = points.length - 1;
  const latest = points.length ? points[latestIndex] : null;
  const hovered = hover !== null ? points[hover] : null;

  return (
    <figure className="trend">
      <figcaption>
        <span className="trend-title">{title}</span>
        <span className="trend-latest">
          {latest && latest.value !== null
            ? latest.value.toFixed(unit === "rpm" ? 0 : 2)
            : "—"}{" "}
          {unit}
        </span>
        <span className={`measurement-status status-${status}`}>{statusLabel(status)}</span>
      </figcaption>
      {points.length < 2 ? (
        <div className="trend-empty">Sin datos suficientes</div>
      ) : (
        <svg
          className="trend-svg"
          viewBox={`0 0 ${width} ${height}`}
          role="img"
          aria-label={`${title}: ${latest?.value?.toFixed(2) ?? "sin datos"} ${unit}`}
          onMouseLeave={() => setHover(null)}
          onMouseMove={(event) => {
            const rect = event.currentTarget.getBoundingClientRect();
            const relative = (event.clientX - rect.left) / rect.width;
            const index = Math.round(relative * (points.length - 1));
            setHover(Math.max(0, Math.min(points.length - 1, index)));
          }}
        >
          <line x1={pad} y1={height - pad} x2={width - pad} y2={height - pad} className="trend-axis" />
          <path d={path} fill="none" stroke={color} strokeWidth="2" strokeLinejoin="round" strokeLinecap="round" />
          {latest && latest.value !== null ? (
            <circle cx={x(latestIndex)} cy={y(latest.value)} r="3" fill={color} />
          ) : null}
          {hover !== null ? (
            <>
              <line x1={x(hover)} y1={pad} x2={x(hover)} y2={height - pad} className="trend-crosshair" />
              {hovered && hovered.value !== null ? (
                <circle cx={x(hover!)} cy={y(hovered.value)} r="4" fill={color} stroke="var(--surface-1)" strokeWidth="2" />
              ) : null}
            </>
          ) : null}
        </svg>
      )}
      {hovered ? (
        <div className="trend-tooltip" role="status">
          {hovered.value === null ? "—" : hovered.value.toFixed(unit === "rpm" ? 0 : 2)} {unit}
          <span>{new Date(hovered.time / 1_000_000).toLocaleTimeString("es-ES", { hour12: false })}</span>
        </div>
      ) : null}
      <details className="trend-table">
        <summary>Ver tabla</summary>
        <table>
          <thead>
            <tr>
              <th>Hora</th>
              <th>{title}</th>
            </tr>
          </thead>
          <tbody>
            {points.slice(-8).map((point) => (
              <tr key={point.time}>
                <td>{new Date(point.time / 1_000_000).toLocaleTimeString("es-ES", { hour12: false })}</td>
                <td>
                  {point.value === null ? "—" : point.value.toFixed(unit === "rpm" ? 0 : 2)} {unit}
                </td>
              </tr>
            ))}
          </tbody>
        </table>
      </details>
    </figure>
  );
}

export function EmptyState({ message }: { message: string }) {
  return <div className="empty-state">{message}</div>;
}

export function toneForSeverity(severity: string): Tone {
  if (severity === "critical" || severity === "trip") return "critical";
  if (severity === "warning") return "warning";
  if (severity === "info") return "info";
  return "neutral";
}

export function statusToneClass(status: Measurement["status"]) {
  return statusTone(status);
}
