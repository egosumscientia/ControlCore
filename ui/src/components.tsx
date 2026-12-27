import { useState } from "react";
import { formatMeasurement, formatTick, niceDomain, statusLabel, statusTone, timeLabel } from "./format";
import type { Measurement } from "./types";

export type Tone = "good" | "warning" | "critical" | "neutral" | "info";

const ICON_PATHS: Record<string, string> = {
  gauge: "M4 18a8 8 0 1 1 16 0M12 14l4-4M5 18h14",
  sliders: "M4 7h10M18 7h2M4 17h2M10 17h10M14 4v6M8 14v6",
  trend: "M3 17l6-6 4 4 8-9M15 6h6v6",
  bell: "M6 9a6 6 0 0 1 12 0c0 7 3 7 3 9H3c0-2 3-2 3-9M10 21h4",
  list: "M8 6h13M8 12h13M8 18h13M3 6h.01M3 12h.01M3 18h.01",
  map: "M3 6l6-2 6 2 6-2v14l-6 2-6-2-6 2V6M9 4v14M15 6v14",
  grid: "M4 4h7v7H4zM13 4h7v7h-7zM4 13h7v7H4zM13 13h7v7h-7z",
  report: "M6 3h9l4 4v14H6zM15 3v4h4M9 12h6M9 16h6",
  code: "M8 8l-4 4 4 4M16 8l4 4-4 4M13 5l-2 14",
  layers: "M12 3l9 5-9 5-9-5 9-5zM3 12l9 5 9-5M3 16l9 5 9-5",
  settings: "M12 8a4 4 0 1 0 0 8 4 4 0 0 0 0-8M12 2v3M12 19v3M4.9 4.9L7 7M17 17l2.1 2.1M2 12h3M19 12h3M4.9 19.1L7 17M17 7l2.1-2.1",
  shield: "M12 3l8 3v6c0 4.5-3 7.5-8 9-5-1.5-8-4.5-8-9V6l8-3zM9 12l2 2 4-4",
  users: "M16 21v-2a4 4 0 0 0-4-4H6a4 4 0 0 0-4 4v2M9 11a4 4 0 1 0 0-8 4 4 0 0 0 0 8M22 21v-2a4 4 0 0 0-3-3.87M16 3.13a4 4 0 0 1 0 7.75",
  flask: "M9 3h6M10 3v6L4 19a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2l-6-10V3M7.5 14h9",
  menu: "M4 6h16M4 12h16M4 18h16",
  logout: "M9 21H5a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h4M16 17l5-5-5-5M21 12H9",
  activity: "M3 12h4l3-8 4 16 3-8h4",
  bolt: "M13 2L4 14h7l-1 8 9-12h-7l1-8z",
  thermometer: "M14 14.76V5a2 2 0 0 0-4 0v9.76a4 4 0 1 0 4 0zM12 9v8",
  power: "M12 2v10M18.4 6.6a9 9 0 1 1-12.8 0",
  check: "M4 12l5 5L20 6",
  x: "M6 6l12 12M18 6L6 18",
  alert: "M12 3l10 18H2L12 3zM12 9v5M12 17h.01",
  info: "M12 22a10 10 0 1 0 0-20 10 10 0 0 0 0 20zM12 10v6M12 7h.01",
  clock: "M12 22a10 10 0 1 0 0-20 10 10 0 0 0 0 20zM12 6v6l4 2",
  pause: "M8 5v14M16 5v14",
  play: "M7 4l13 8-13 8V4z",
  refresh: "M20 11a8 8 0 0 0-14.9-3M4 4v4h4M4 13a8 8 0 0 0 14.9 3M20 20v-4h-4",
  download: "M12 3v12M7 10l5 5 5-5M4 21h16",
  lock: "M6 11h12v10H6zM8 11V7a4 4 0 0 1 8 0v4",
  file: "M6 3h9l4 4v14H6zM15 3v4h4M9 12h6M9 16h6",
  camera: "M4 7h3l2-3h6l2 3h3v12H4zM12 16a3.5 3.5 0 1 0 0-7 3.5 3.5 0 0 0 0 7z",
  chevronLeft: "M15 6l-6 6 6 6",
  chevronRight: "M9 6l6 6-6 6",
  plus: "M12 5v14M5 12h14",
};

export function Icon({ name, size = 18 }: { name: string; size?: number }) {
  return (
    <svg
      className="icon"
      viewBox="0 0 24 24"
      width={size}
      height={size}
      fill="none"
      stroke="currentColor"
      strokeWidth="1.7"
      strokeLinecap="round"
      strokeLinejoin="round"
      aria-hidden="true"
      focusable="false"
    >
      <path d={ICON_PATHS[name] ?? ICON_PATHS.grid} />
    </svg>
  );
}

export function BrandMark() {
  return (
    <span className="brand-lockup" aria-label="ControlCore by makeAutomatic">
      <span className="brand-mark" aria-hidden="true">
        <svg viewBox="0 0 32 32" width="28" height="28" fill="none">
          <path d="M16 2.8 27.4 9.4v13.2L16 29.2 4.6 22.6V9.4L16 2.8Z" stroke="currentColor" strokeWidth="1.6" />
          <path d="M11.2 16.4a5 5 0 1 1 8.6 3.4" stroke="currentColor" strokeWidth="1.8" strokeLinecap="round" />
          <circle cx="19.8" cy="19.8" r="1.8" fill="currentColor" />
        </svg>
      </span>
      <span className="brand-text" aria-hidden="true">
        <span className="brand">ControlCore</span>
        <span className="brand-by">by makeAutomatic</span>
      </span>
    </span>
  );
}

export function Badge({ tone, children }: { tone: Tone; children: React.ReactNode }) {
  return <span className={`badge badge-${tone}`}>{children}</span>;
}

export type CheckboxOption = {
  value: string;
  label: string;
  disabled?: boolean;
};

export function CheckboxGroup({
  label,
  options,
  value,
  onChange,
  disabled = false,
  hideLabel = false,
  className = "",
}: {
  label: string;
  options: CheckboxOption[];
  value: string[];
  onChange: (next: string[]) => void;
  disabled?: boolean;
  hideLabel?: boolean;
  className?: string;
}) {
  return (
    <fieldset className={`multi-check${disabled ? " is-disabled" : ""}${className ? ` ${className}` : ""}`} disabled={disabled}>
      <legend className={hideLabel ? "multi-check-sr" : undefined}>{label}</legend>
      <div className="multi-check-options">
        {options.length === 0 ? <span className="multi-check-empty">Sin opciones disponibles.</span> : null}
        {options.map((option) => {
          const checked = value.includes(option.value);
          const optionDisabled = disabled || option.disabled;
          return (
            <label
              key={option.value}
              className={`multi-check-option${checked ? " is-selected" : ""}${optionDisabled ? " is-disabled" : ""}`}
            >
              <input
                type="checkbox"
                checked={checked}
                disabled={optionDisabled}
                onChange={(event) => {
                  const next = event.target.checked
                    ? [...value, option.value]
                    : value.filter((item) => item !== option.value);
                  onChange(next);
                }}
              />
              <span>{option.label}</span>
            </label>
          );
        })}
      </div>
    </fieldset>
  );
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
  const icon = tone === "good" ? "check" : tone === "info" ? "info" : "alert";
  return (
    <div className={`banner banner-${tone}`} role="status">
      <span className="banner-icon"><Icon name={icon} size={16} /></span>
      <strong>{title}</strong>
      {detail ? <span>{detail}</span> : null}
    </div>
  );
}

export function MeasurementCard({
  label,
  measurement,
  icon,
  emphasis,
}: {
  label: string;
  measurement: Measurement;
  icon?: string;
  emphasis?: "primary" | "secondary";
}) {
  const display =
    measurement.status === "valid" || measurement.status === "stale"
      ? formatMeasurement(measurement)
      : "—";
  return (
    <article
      className={`measurement-card${emphasis ? ` is-${emphasis}` : ""}`}
      data-status={measurement.status}
    >
      <div className="measurement-head">
        {icon ? <span className="measurement-icon"><Icon name={icon} size={15} /></span> : null}
        <span className="measurement-label">{label}</span>
      </div>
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
  const width = 620;
  const height = 200;
  const padLeft = 54;
  const padRight = 16;
  const padTop = 18;
  const padBottom = 30;
  const plotWidth = width - padLeft - padRight;
  const plotHeight = height - padTop - padBottom;
  const finiteTimes = points.map((point) => point.time).filter(Number.isFinite);
  const tMin = finiteTimes.length ? Math.min(...finiteTimes) : 0;
  const tMax = finiteTimes.length ? Math.max(...finiteTimes) : 1;
  const tRange = tMax - tMin;
  const numericValues = points
    .map((point) => point.value)
    .filter((value): value is number => value !== null && Number.isFinite(value));
  const domain = niceDomain(numericValues, 4);
  const hasData = points.length >= 2 && numericValues.length >= 1;
  const x = (time: number) =>
    padLeft + (tRange > 0 ? ((time - tMin) / tRange) * plotWidth : plotWidth / 2);
  const y = (value: number) =>
    padTop + plotHeight - ((value - domain.min) / (domain.max - domain.min || 1)) * plotHeight;

  const segments: string[] = [];
  let current = "";
  for (const point of points) {
    if (point.value === null || !Number.isFinite(point.value) || !Number.isFinite(point.time)) {
      if (current) {
        segments.push(current);
        current = "";
      }
      continue;
    }
    current += `${current ? " " : ""}${current ? "L" : "M"}${x(point.time).toFixed(1)},${y(point.value).toFixed(1)}`;
  }
  if (current) segments.push(current);

  const latestIndex = points.length - 1;
  const latest = points.length ? points[latestIndex] : null;
  const hovered = hover !== null ? points[hover] : null;
  const xTicks = tRange > 0
    ? Array.from(new Set([tMin, tMin + tRange / 2, tMax]))
    : [tMin];
  const decimals = unit === "rpm" ? 0 : 2;
  const latestText = latest && latest.value !== null && Number.isFinite(latest.value)
    ? latest.value.toFixed(decimals)
    : "—";
  const description = `${title}, ${unit}: ${numericValues.length} valores, mínimo ${numericValues.length ? Math.min(...numericValues).toFixed(decimals) : "sin datos"}, máximo ${numericValues.length ? Math.max(...numericValues).toFixed(decimals) : "sin datos"}`;

  return (
    <figure className="trend">
      <figcaption>
        <span className="trend-title">
          <span className="chart-series-swatch" style={{ background: color }} aria-hidden="true" />
          {title}
        </span>
        <span className="trend-latest">{latestText} {unit}</span>
        <span className={`measurement-status status-${status}`}>{statusLabel(status)}</span>
      </figcaption>
      {!hasData ? (
        <div className="trend-empty">
          <Icon name="trend" size={16} />
          <span>Sin datos suficientes</span>
        </div>
      ) : (
        <div className="trend-plot">
          <svg
            className="trend-svg"
            viewBox={`0 0 ${width} ${height}`}
            role="img"
            aria-label={description}
            onMouseLeave={() => setHover(null)}
            onMouseMove={(event) => {
              const rect = event.currentTarget.getBoundingClientRect();
              const relative = (event.clientX - rect.left) / rect.width;
              const targetTime = tMin + relative * tRange;
              let bestIndex = 0;
              let bestDistance = Number.POSITIVE_INFINITY;
              points.forEach((point, index) => {
                if (!Number.isFinite(point.time)) return;
                const distance = Math.abs(point.time - targetTime);
                if (distance < bestDistance) {
                  bestDistance = distance;
                  bestIndex = index;
                }
              });
              setHover(bestIndex);
            }}
          >
            <text x={padLeft} y={12} className="chart-unit">{unit}</text>
            {domain.ticks.map((tick) => (
              <g key={tick}>
                <line
                  x1={padLeft}
                  x2={width - padRight}
                  y1={y(tick)}
                  y2={y(tick)}
                  className="chart-grid-line"
                />
                <text
                  x={padLeft - 8}
                  y={y(tick) + 3.5}
                  textAnchor="end"
                  className="chart-tick"
                >
                  {formatTick(tick, domain.step)}
                </text>
              </g>
            ))}
            {xTicks.map((time, index) => {
              const anchor = xTicks.length === 1 ? "middle" : index === 0 ? "start" : index === xTicks.length - 1 ? "end" : "middle";
              return (
                <g key={time}>
                  <line
                    x1={x(time)}
                    x2={x(time)}
                    y1={padTop}
                    y2={padTop + plotHeight}
                    className="chart-grid-line chart-grid-vertical"
                  />
                  <text
                    x={x(time)}
                    y={height - 10}
                    textAnchor={anchor}
                    className="chart-tick"
                  >
                    {timeLabel(time)}
                  </text>
                </g>
              );
            })}
            <line
              x1={padLeft}
              y1={padTop + plotHeight}
              x2={width - padRight}
              y2={padTop + plotHeight}
              className="chart-axis"
            />
            <line
              x1={padLeft}
              y1={padTop}
              x2={padLeft}
              y2={padTop + plotHeight}
              className="chart-axis"
            />
            {segments.map((segment, index) => (
              <path
                key={index}
                d={segment}
                fill="none"
                stroke={color}
                strokeWidth="2"
                strokeLinejoin="round"
                strokeLinecap="round"
                vectorEffect="non-scaling-stroke"
              />
            ))}
            {numericValues.length === 1 && latest && latest.value !== null ? (
              <circle cx={x(latest.time)} cy={y(latest.value)} r="3" fill={color} />
            ) : null}
            {latest && latest.value !== null && Number.isFinite(latest.value) ? (
              <circle
                cx={x(latest.time)}
                cy={y(latest.value)}
                r="3.5"
                fill={color}
                stroke="var(--surface-1)"
                strokeWidth="2"
              />
            ) : null}
            {hover !== null && hovered && Number.isFinite(hovered.time) ? (
              <>
                <line
                  x1={x(hovered.time)}
                  y1={padTop}
                  x2={x(hovered.time)}
                  y2={padTop + plotHeight}
                  className="chart-crosshair"
                />
                {hovered.value !== null && Number.isFinite(hovered.value) ? (
                  <circle
                    cx={x(hovered.time)}
                    cy={y(hovered.value)}
                    r="4"
                    fill={color}
                    stroke="var(--surface-1)"
                    strokeWidth="2"
                  />
                ) : null}
              </>
            ) : null}
          </svg>
          {hovered ? (
            <div className="trend-tooltip" role="status">
              <span>{timeLabel(hovered.time)}</span>
              <strong>
                {hovered.value === null ? "—" : hovered.value.toFixed(decimals)} {unit}
              </strong>
            </div>
          ) : null}
        </div>
      )}
      <details className="trend-table">
        <summary>Ver tabla</summary>
        <table>
          <thead>
            <tr>
              <th>Hora</th>
              <th>{title} ({unit})</th>
            </tr>
          </thead>
          <tbody>
            {points.slice(-8).map((point) => (
              <tr key={point.time}>
                <td>{timeLabel(point.time)}</td>
                <td>
                  {point.value === null ? "—" : point.value.toFixed(decimals)} {unit}
                </td>
              </tr>
            ))}
          </tbody>
        </table>
      </details>
    </figure>
  );
}

export function MiniSparkline({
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
  const width = 220;
  const height = 52;
  const padX = 2;
  const padY = 5;
  const finiteTimes = points.map((point) => point.time).filter(Number.isFinite);
  const tMin = finiteTimes.length ? Math.min(...finiteTimes) : 0;
  const tMax = finiteTimes.length ? Math.max(...finiteTimes) : 1;
  const tRange = tMax - tMin;
  const numericValues = points
    .map((point) => point.value)
    .filter((value): value is number => value !== null && Number.isFinite(value));
  const domain = niceDomain(numericValues, 3);
  const hasData = points.length >= 2 && numericValues.length >= 1;
  const x = (time: number) =>
    padX + (tRange > 0 ? ((time - tMin) / tRange) * (width - padX * 2) : (width - padX * 2) / 2);
  const y = (value: number) =>
    padY + (height - padY * 2) - ((value - domain.min) / (domain.max - domain.min || 1)) * (height - padY * 2);
  const segments: string[] = [];
  let current = "";
  for (const point of points) {
    if (point.value === null || !Number.isFinite(point.value) || !Number.isFinite(point.time)) {
      if (current) {
        segments.push(current);
        current = "";
      }
      continue;
    }
    current += `${current ? " " : ""}${current ? "L" : "M"}${x(point.time).toFixed(1)},${y(point.value).toFixed(1)}`;
  }
  if (current) segments.push(current);
  const latest = points.length ? points[points.length - 1] : null;
  const decimals = unit === "rpm" ? 0 : 2;
  const latestText = latest && latest.value !== null && Number.isFinite(latest.value)
    ? latest.value.toFixed(decimals)
    : "—";
  const description = `${title}, ${unit}: ${numericValues.length} valores, mínimo ${numericValues.length ? Math.min(...numericValues).toFixed(decimals) : "sin datos"}, máximo ${numericValues.length ? Math.max(...numericValues).toFixed(decimals) : "sin datos"}`;
  return (
    <figure className={`mini-trend${hasData ? "" : " is-empty"}`} data-status={status}>
      <figcaption>
        <span className="mini-trend-title">
          <span className="chart-series-swatch" style={{ background: color }} aria-hidden="true" />
          <span className="mini-trend-title-text">{title}</span>
        </span>
        <span className="mini-trend-value">
          {latestText}
          <span className="mini-trend-unit">{unit}</span>
        </span>
        <span className={`measurement-status status-${status}`}>{statusLabel(status)}</span>
      </figcaption>
      {hasData ? (
        <svg
          className="mini-trend-svg"
          viewBox={`0 0 ${width} ${height}`}
          preserveAspectRatio="none"
          role="img"
          aria-label={description}
        >
          <line x1={padX} y1={height - padY} x2={width - padX} y2={height - padY} className="mini-trend-base" />
          {segments.map((segment, index) => (
            <path
              key={index}
              d={segment}
              fill="none"
              stroke={color}
              strokeWidth="1.8"
              strokeLinejoin="round"
              strokeLinecap="round"
              vectorEffect="non-scaling-stroke"
            />
          ))}
        </svg>
      ) : (
        <div className="mini-trend-empty">Sin datos suficientes</div>
      )}
    </figure>
  );
}

export function EmptyState({
  message,
  detail,
  icon = "info",
}: {
  message: string;
  detail?: string;
  icon?: string;
}) {
  return (
    <div className="empty-state" role="status">
      <span className="empty-state-icon"><Icon name={icon} size={20} /></span>
      <span className="empty-state-body">
        <strong>{message}</strong>
        {detail ? <span className="muted">{detail}</span> : null}
      </span>
    </div>
  );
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
