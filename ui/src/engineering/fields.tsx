import type { ReactNode } from "react";

export type DeclaredValue = {
  value: string;
  unit: string;
  data_class: string;
  source_ref: string;
  validity: string;
};

export function declared(value: string, unit: string, dataClass = "declarado"): DeclaredValue {
  return {
    value,
    unit,
    data_class: dataClass,
    source_ref: "ui:engineering",
    validity: "nominal",
  };
}

export function numeric(value: unknown, fallback = "0"): string {
  if (value === null || value === undefined || value === "") return fallback;
  if (typeof value === "object" && value !== null && "value" in value) {
    return String((value as { value: unknown }).value ?? fallback);
  }
  return String(value);
}

export function unitOf(value: unknown, fallback: string): string {
  if (typeof value === "object" && value !== null && "unit" in value) {
    return String((value as { unit: unknown }).unit ?? fallback);
  }
  return fallback;
}

export function ValueField({
  label,
  value,
  unit,
  onChange,
  step = "any",
  min,
  max,
  hint,
  disabled,
}: {
  label: string;
  value: string;
  unit: string;
  onChange: (next: string) => void;
  step?: string;
  min?: string;
  max?: string;
  hint?: string;
  disabled?: boolean;
}) {
  return (
    <label className="field">
      <span>{label}</span>
      <span className="field-row">
        <input
          type="number"
          step={step}
          min={min}
          max={max}
          value={value}
          disabled={disabled}
          onChange={(event) => onChange(event.target.value)}
        />
        <span className="unit" aria-label={`unidad ${unit}`}>{unit}</span>
      </span>
      {hint ? <small className="muted">{hint}</small> : null}
    </label>
  );
}

export function SelectField({
  label,
  value,
  onChange,
  options,
  disabled,
}: {
  label: string;
  value: string;
  onChange: (next: string) => void;
  options: Array<{ value: string; label: string }>;
  disabled?: boolean;
}) {
  return (
    <label className="field">
      <span>{label}</span>
      <select value={value} disabled={disabled} onChange={(event) => onChange(event.target.value)}>
        {options.map((option) => (
          <option key={option.value} value={option.value}>{option.label}</option>
        ))}
      </select>
    </label>
  );
}

export function TextField({
  label,
  value,
  onChange,
  placeholder,
  disabled,
}: {
  label: string;
  value: string;
  onChange: (next: string) => void;
  placeholder?: string;
  disabled?: boolean;
}) {
  return (
    <label className="field">
      <span>{label}</span>
      <input value={value} placeholder={placeholder} disabled={disabled} onChange={(event) => onChange(event.target.value)} />
    </label>
  );
}

export function FieldGrid({ children, columns = 3 }: { children: ReactNode; columns?: number }) {
  return (
    <div className="field-grid" style={{ gridTemplateColumns: `repeat(${columns}, minmax(140px, 1fr))` }}>
      {children}
    </div>
  );
}

export function FormSection({ title, detail, children }: { title: string; detail?: string; children: ReactNode }) {
  return (
    <fieldset className="form-section">
      <legend>{title}</legend>
      {detail ? <p className="muted">{detail}</p> : null}
      {children}
    </fieldset>
  );
}

export function ActionRow({ children }: { children: ReactNode }) {
  return <div className="action-row">{children}</div>;
}
