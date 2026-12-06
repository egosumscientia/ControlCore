import { useEffect, useMemo, useState } from "react";
import { api } from "../api";
import { Badge, Banner } from "../components";

type Project = { project_id: string; document?: Record<string, any> };

type Value = { value: string; unit: string; data_class: string; source_ref: string; validity: string };

export function value(value: string, unit: string): Value {
  return { value, unit, data_class: "declarado", source_ref: "ui:engineering", validity: "nominal" };
}

export function sizingInputs(form: Record<string, string>): Record<string, any> {
  return {
    load: {
      static_torque_nm: value(form.staticTorque, "N*m"),
      friction_torque_nm: value(form.friction, "N*m"),
      inertia_kg_m2: value(form.inertia, "kg*m2"),
      motor_inertia_kg_m2: value(form.motorInertia, "kg*m2"),
    },
    transmission: { ratio: value(form.ratio, "1"), efficiency: value(form.efficiency, "1") },
    motion: {
      initial_speed_rad_s: value("0", "rad/s"),
      final_speed_rad_s: value(form.speed, "rad/s"),
      acceleration_time_s: value(form.acceleration, "s"),
    },
    cycle: { segments: [
      { duration_s: value("1", "s"), speed_rad_s: value(String(Number(form.speed) / 2), "rad/s"), torque_nm: value(form.staticTorque, "N*m") },
      { duration_s: value("2", "s"), speed_rad_s: value(form.speed, "rad/s"), torque_nm: value(String(Number(form.staticTorque) + Number(form.friction)), "N*m") },
    ] },
    braking: { torque_nm: value(form.braking, "N*m"), initial_speed_rad_s: value(form.speed, "rad/s"), final_speed_rad_s: value("0", "rad/s") },
    thermal: { resistance_k_per_w: value(form.resistance, "K/W"), time_constant_s: value(form.thermalTime, "s"), motor_efficiency: value(form.motorEfficiency, "1") },
    environment: { ambient_temperature_c: value(form.ambient, "C"), altitude_m: value("0", "m"), cooling: value("natural", "1") },
    supply: { voltage_v: value("24", "V") },
    limits: {
      max_speed_rad_s: value(form.maxSpeed, "rad/s"),
      max_torque_nm: value(form.maxTorque, "N*m"),
      max_power_w: value(form.maxPower, "W"),
      max_ambient_temperature_c: value("40", "C"),
    },
  };
}

const DEFAULT_FORM = {
  staticTorque: "0.1", friction: "0.01", inertia: "0.001", motorInertia: "0.000075",
  ratio: "2", efficiency: "0.9", speed: "100", acceleration: "0.5", braking: "0.2",
  resistance: "2", thermalTime: "60", motorEfficiency: "0.8", ambient: "30",
  maxSpeed: "350", maxTorque: "0.27", maxPower: "100",
};

export function SizingPanel({ project }: { project: Project }) {
  const [form, setForm] = useState(DEFAULT_FORM);
  const [studyId, setStudyId] = useState(`siz-${project.project_id}-01`);
  const [result, setResult] = useState<Record<string, any> | null>(null);
  const [sensitivity, setSensitivity] = useState<Record<string, any> | null>(null);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);

  const context = useMemo(() => {
    const document = project.document ?? {};
    const installation = document.installations?.[0];
    const asset = document.assets?.[0];
    return {
      project_id: project.project_id,
      installation_id: installation?.installation_id ?? "",
      asset_id: asset?.asset_id ?? "",
      axis_id: asset?.axis_ids?.[0] ?? null,
    };
  }, [project]);

  useEffect(() => {
    setStudyId(`siz-${project.project_id}-01`);
    setResult(null);
    setSensitivity(null);
    setMessage("");
    setError("");
  }, [project.project_id]);

  const study = () => ({
    study_id: studyId,
    ...context,
    purpose: "seleccion_motor",
    method_version: "controlcore.sizing.method/1",
    status: "borrador",
  });

  const run = async (store: boolean) => {
    if (!context.installation_id || !context.asset_id) {
      setError("El proyecto no contiene instalación y equipo. Añádalos en el proyecto antes de dimensionar.");
      return;
    }
    setBusy(true); setError(""); setMessage("");
    try {
      const payload = { study: study(), inputs: sizingInputs(form) };
      const response = store
        ? await api.engineeringSizingCreate(payload) as Record<string, any>
        : await api.engineeringSizingPreview(payload) as Record<string, any>;
      setResult(response.document ?? response);
      setMessage(store ? `Estudio ${studyId} guardado en revisión ${response.revision}.` : "Cálculo previo no persistido.");
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Cálculo rechazado");
    } finally { setBusy(false); }
  };

  const inspectSensitivity = async () => {
    setBusy(true); setError("");
    try {
      setSensitivity(await api.engineeringSizingSensitivity(studyId) as Record<string, any>);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Sensibilidad no disponible");
    } finally { setBusy(false); }
  };

  const field = (key: keyof typeof DEFAULT_FORM, label: string, step = "any") => (
    <label>{label}
      <input type="number" step={step} value={form[key]} onChange={(event) => setForm({ ...form, [key]: event.target.value })} />
    </label>
  );

  return (
    <section className="panel" aria-label="Dimensionamiento B42" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Dimensionamiento B42</h3><p className="muted">Cálculo declarado · B22 · validez e incertidumbre</p></div>
        {result ? <Badge tone={result.selection?.status === "propuesta" ? "good" : "warning"}>{result.selection?.status ?? "sin selección"}</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Dimensionamiento" detail={error} /> : null}
      {message ? <Banner tone="good" title="Dimensionamiento" detail={message} /> : null}
      <div style={{ display: "grid", gridTemplateColumns: "repeat(4, minmax(120px, 1fr))", gap: 8 }}>
        <label>Estudio<input value={studyId} onChange={(event) => setStudyId(event.target.value)} /></label>
        {field("staticTorque", "Par estático N·m")}
        {field("friction", "Fricción N·m")}
        {field("inertia", "Inercia carga kg·m²")}
        {field("motorInertia", "Inercia motor kg·m²")}
        {field("ratio", "Relación i")}
        {field("efficiency", "Eficiencia")}
        {field("speed", "Velocidad rad/s")}
        {field("acceleration", "Aceleración s")}
        {field("braking", "Par freno N·m")}
        {field("resistance", "R térmica K/W")}
        {field("thermalTime", "τ térmica s")}
        {field("motorEfficiency", "η motor")}
        {field("ambient", "Ambiente °C")}
      </div>
      <div style={{ display: "flex", gap: 8, marginTop: 12, flexWrap: "wrap" }}>
        <button type="button" disabled={busy} onClick={() => void run(false)}>Calcular</button>
        <button type="button" disabled={busy} onClick={() => void run(true)}>Guardar estudio</button>
        <button type="button" className="ghost" disabled={busy || !result} onClick={() => void inspectSensitivity()}>Sensibilidad</button>
      </div>
      {result ? (
        <div style={{ marginTop: 12 }}>
          <p className="muted">Método {result.study?.method_version} · dominio {result.validity?.domain}</p>
          <table>
            <thead><tr><th>Resultado</th><th>Valor</th><th>Unidad</th><th>Clase</th><th>Validez</th></tr></thead>
            <tbody>
              {Object.entries(result.results ?? {}).map(([key, item]: [string, any]) => (
                <tr key={key}><td>{key}</td><td className="mono">{item.value}</td><td>{item.unit}</td><td>{item.data_class}</td><td>{item.validity}</td></tr>
              ))}
            </tbody>
          </table>
          {result.validity?.warnings?.length ? <Banner tone="warning" title="Fuera de dominio" detail={result.validity.warnings.join(" · ")} /> : null}
          <h4>Selección propuesta</h4>
          <table>
            <thead><tr><th>Componente</th><th>Comprobación</th><th>Requerido</th><th>Ofrecido</th><th>Margen</th><th>Veredicto</th></tr></thead>
            <tbody>
              {(result.selection?.components ?? []).flatMap((component: any) => component.checks.map((check: any) => (
                <tr key={`${component.catalog_ref.id}-${check.check_id}`}>
                  <td>{component.catalog_ref.id}</td><td>{check.check_id}</td><td>{check.required} {check.unit}</td><td>{check.offered}</td><td>{check.margin}</td><td>{check.verdict}</td>
                </tr>
              )))}
            </tbody>
          </table>
        </div>
      ) : null}
      {sensitivity ? (
        <div style={{ marginTop: 12 }}>
          <h4>Sensibilidad e incertidumbre</h4>
          <table>
            <thead><tr><th>Entrada</th><th>Salida</th><th>Derivada</th><th>Relativa</th></tr></thead>
            <tbody>{sensitivity.sensitivity.map((row: any) => (
              <tr key={row.input}><td>{row.input}</td><td>{row.output}</td><td>{row.derivative}</td><td>{row.relative ?? "—"}</td></tr>
            ))}</tbody>
          </table>
          <p className="muted">Incertidumbre combinada: {JSON.stringify(sensitivity.combined_uncertainty)}</p>
        </div>
      ) : null}
    </section>
  );
}
