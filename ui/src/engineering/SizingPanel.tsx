import { useEffect, useMemo, useState } from "react";
import { api } from "../api";
import { Badge, Banner } from "../components";
import { ActionRow, declared, FieldGrid, SelectField, ValueField } from "./fields";
import "./engineering.css";

type Project = { project_id: string; revision: number; document?: Record<string, any> };

const DEFAULT_FORM = {
  staticTorque: "0.1", friction: "0.01", inertia: "0.001", motorInertia: "0.000075",
  ratio: "2", efficiency: "0.9", speed: "100", initialSpeed: "0", acceleration: "0.5", braking: "0.2",
  resistance: "2", thermalTime: "60", motorEfficiency: "0.8", ambient: "30", altitude: "0",
  cooling: "natural", voltage: "24", maxSpeed: "350", maxTorque: "0.27", maxPower: "100",
  maxAmbient: "40",
};

type Segment = { duration: string; speed: string; torque: string };

const DEFAULT_SEGMENTS: Segment[] = [
  { duration: "1", speed: "50", torque: "0.1" },
  { duration: "2", speed: "100", torque: "0.11" },
];

function sizingInputs(form: typeof DEFAULT_FORM, segments: Segment[]): Record<string, any> {
  return {
    load: {
      static_torque_nm: declared(form.staticTorque, "N*m"),
      friction_torque_nm: declared(form.friction, "N*m"),
      inertia_kg_m2: declared(form.inertia, "kg*m2"),
      motor_inertia_kg_m2: declared(form.motorInertia, "kg*m2"),
    },
    transmission: { ratio: declared(form.ratio, "1"), efficiency: declared(form.efficiency, "1") },
    motion: {
      initial_speed_rad_s: declared(form.initialSpeed, "rad/s"),
      final_speed_rad_s: declared(form.speed, "rad/s"),
      acceleration_time_s: declared(form.acceleration, "s"),
    },
    cycle: {
      segments: segments.map((segment) => ({
        duration_s: declared(segment.duration, "s"),
        speed_rad_s: declared(segment.speed, "rad/s"),
        torque_nm: declared(segment.torque, "N*m"),
      })),
    },
    braking: {
      torque_nm: declared(form.braking, "N*m"),
      initial_speed_rad_s: declared(form.speed, "rad/s"),
      final_speed_rad_s: declared("0", "rad/s"),
    },
    thermal: {
      resistance_k_per_w: declared(form.resistance, "K/W"),
      time_constant_s: declared(form.thermalTime, "s"),
      motor_efficiency: declared(form.motorEfficiency, "1"),
    },
    environment: {
      ambient_temperature_c: declared(form.ambient, "C"),
      altitude_m: declared(form.altitude, "m"),
      cooling: declared(form.cooling, "1"),
    },
    supply: { voltage_v: declared(form.voltage, "V") },
    limits: {
      max_speed_rad_s: declared(form.maxSpeed, "rad/s"),
      max_torque_nm: declared(form.maxTorque, "N*m"),
      max_power_w: declared(form.maxPower, "W"),
      max_ambient_temperature_c: declared(form.maxAmbient, "C"),
    },
  };
}

function formFromInputs(inputs: Record<string, any>): { form: typeof DEFAULT_FORM; segments: Segment[] } {
  const text = (value: any, fallback: string) => String(value?.value ?? fallback);
  const next = {
    staticTorque: text(inputs.load?.static_torque_nm, DEFAULT_FORM.staticTorque),
    friction: text(inputs.load?.friction_torque_nm, DEFAULT_FORM.friction),
    inertia: text(inputs.load?.inertia_kg_m2, DEFAULT_FORM.inertia),
    motorInertia: text(inputs.load?.motor_inertia_kg_m2, DEFAULT_FORM.motorInertia),
    ratio: text(inputs.transmission?.ratio, DEFAULT_FORM.ratio),
    efficiency: text(inputs.transmission?.efficiency, DEFAULT_FORM.efficiency),
    speed: text(inputs.motion?.final_speed_rad_s, DEFAULT_FORM.speed),
    initialSpeed: text(inputs.motion?.initial_speed_rad_s, DEFAULT_FORM.initialSpeed),
    acceleration: text(inputs.motion?.acceleration_time_s, DEFAULT_FORM.acceleration),
    braking: text(inputs.braking?.torque_nm, DEFAULT_FORM.braking),
    resistance: text(inputs.thermal?.resistance_k_per_w, DEFAULT_FORM.resistance),
    thermalTime: text(inputs.thermal?.time_constant_s, DEFAULT_FORM.thermalTime),
    motorEfficiency: text(inputs.thermal?.motor_efficiency, DEFAULT_FORM.motorEfficiency),
    ambient: text(inputs.environment?.ambient_temperature_c, DEFAULT_FORM.ambient),
    altitude: text(inputs.environment?.altitude_m, DEFAULT_FORM.altitude),
    cooling: text(inputs.environment?.cooling, DEFAULT_FORM.cooling),
    voltage: text(inputs.supply?.voltage_v, DEFAULT_FORM.voltage),
    maxSpeed: text(inputs.limits?.max_speed_rad_s, DEFAULT_FORM.maxSpeed),
    maxTorque: text(inputs.limits?.max_torque_nm, DEFAULT_FORM.maxTorque),
    maxPower: text(inputs.limits?.max_power_w, DEFAULT_FORM.maxPower),
    maxAmbient: text(inputs.limits?.max_ambient_temperature_c, DEFAULT_FORM.maxAmbient),
  };
  const segments = (inputs.cycle?.segments ?? []).map((segment: any) => ({
    duration: text(segment.duration_s, "1"),
    speed: text(segment.speed_rad_s, "0"),
    torque: text(segment.torque_nm, "0"),
  }));
  return { form: next, segments: segments.length ? segments : DEFAULT_SEGMENTS };
}

export function SizingPanel({ project, role = "technician" }: { project: Project; role?: string }) {
  const [form, setForm] = useState(DEFAULT_FORM);
  const [segments, setSegments] = useState<Segment[]>(DEFAULT_SEGMENTS);
  const [studyId, setStudyId] = useState(`siz-${project.project_id}-01`);
  const [studies, setStudies] = useState<Array<Record<string, any>>>([]);
  const [loaded, setLoaded] = useState<Record<string, any> | null>(null);
  const [result, setResult] = useState<Record<string, any> | null>(null);
  const [sensitivity, setSensitivity] = useState<Record<string, any> | null>(null);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);
  const canWrite = role === "technician" || role === "admin";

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

  const loadList = async () => {
    try {
      setStudies(await api.engineeringSizingList(project.project_id) as Array<Record<string, any>>);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "No fue posible listar estudios");
    }
  };

  useEffect(() => {
    setStudyId(`siz-${project.project_id}-01`);
    setForm(DEFAULT_FORM);
    setSegments(DEFAULT_SEGMENTS);
    setLoaded(null);
    setResult(null);
    setSensitivity(null);
    setMessage("");
    setError("");
    void loadList();
    // eslint-disable-next-line react-hooks/exhaustive-deps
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
      const inputs = sizingInputs(form, segments);
      const response = store
        ? await api.engineeringSizingCreate({ study: study(), inputs }) as Record<string, any>
        : await api.engineeringSizingPreview({ study: study(), inputs }) as Record<string, any>;
      setResult(response.document ?? response);
      setLoaded(store ? response : null);
      setMessage(store ? `Estudio ${studyId} guardado en revisión ${response.revision}.` : "Cálculo previo no persistido.");
      if (store) await loadList();
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Cálculo rechazado");
    } finally { setBusy(false); }
  };

  const updateStudy = async () => {
    if (!loaded?.document) { setError("Abra un estudio guardado para actualizarlo."); return; }
    setBusy(true); setError(""); setMessage("");
    try {
      const document = { ...loaded.document, inputs: sizingInputs(form, segments) };
      const saved = await api.engineeringSizingSave(loaded.record_id, document, loaded.revision) as Record<string, any>;
      setLoaded(saved); setResult(saved.document); setMessage(`Estudio actualizado en revisión ${saved.revision}.`);
      await loadList();
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Actualización rechazada");
    } finally { setBusy(false); }
  };

  const openStudy = async (id: string) => {
    setBusy(true); setError(""); setMessage("");
    try {
      const record = await api.engineeringSizingGet(id) as Record<string, any>;
      const mapped = formFromInputs(record.document?.inputs ?? {});
      setLoaded(record); setForm(mapped.form); setSegments(mapped.segments);
      setStudyId(record.record_id); setResult(record.document); setSensitivity(null);
      setMessage(`Estudio ${id} cargado.`);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Estudio no disponible");
    } finally { setBusy(false); }
  };

  const duplicate = () => {
    setStudyId(`${loaded?.record_id ?? studyId}-copy-${String(Date.now()).slice(-4)}`);
    setLoaded(null);
    setMessage("Copia preparada; guarde para crear el nuevo estudio.");
  };

  const inspectSensitivity = async () => {
    const id = loaded?.record_id ?? studyId;
    setBusy(true); setError("");
    try {
      setSensitivity(await api.engineeringSizingSensitivity(id) as Record<string, any>);
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Sensibilidad no disponible");
    } finally { setBusy(false); }
  };

  const field = (key: keyof typeof DEFAULT_FORM, label: string, unit: string, step = "any", min?: string) => (
    <ValueField label={label} value={form[key]} unit={unit} step={step} min={min} onChange={(value) => setForm({ ...form, [key]: value })} />
  );

  return (
    <section className="panel" aria-label="Dimensionamiento B42" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Dimensionamiento B42</h3><p className="muted">Cálculo declarado · catálogo de componentes · validez e incertidumbre</p></div>
        {result ? <Badge tone={result.selection?.status === "propuesta" ? "good" : "warning"}>{result.selection?.status ?? "sin selección"}</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Dimensionamiento" detail={error} /> : null}
      {message ? <Banner tone="good" title="Dimensionamiento" detail={message} /> : null}
      <FieldGrid columns={4}>
        <label className="field"><span>Estudio</span><input value={studyId} onChange={(event) => setStudyId(event.target.value)} /></label>
        {field("staticTorque", "Par estático", "N*m")}
        {field("friction", "Fricción", "N*m")}
        {field("inertia", "Inercia carga", "kg*m²")}
        {field("motorInertia", "Inercia motor", "kg*m²")}
        {field("ratio", "Relación i", "1", "any", "0.0001")}
        {field("efficiency", "Eficiencia", "1", "any", "0.0001")}
        {field("speed", "Velocidad final", "rad/s")}
        {field("initialSpeed", "Velocidad inicial", "rad/s")}
        {field("acceleration", "Tiempo de aceleración", "s", "any", "0.0001")}
        {field("braking", "Par de freno", "N*m")}
        {field("resistance", "R térmica", "K/W")}
        {field("thermalTime", "τ térmica", "s")}
        {field("motorEfficiency", "η motor", "1")}
        {field("ambient", "Temperatura ambiente", "°C")}
        {field("altitude", "Altitud", "m")}
        <SelectField label="Refrigeración" value={form.cooling} onChange={(value) => setForm({ ...form, cooling: value })} options={[
          { value: "natural", label: "Natural" }, { value: "forced", label: "Forzada" }, { value: "liquid", label: "Líquida" },
        ]} />
        {field("voltage", "Tensión de alimentación", "V")}
        {field("maxSpeed", "Límite de velocidad", "rad/s")}
        {field("maxTorque", "Límite de par", "N*m")}
        {field("maxPower", "Límite de potencia", "W")}
        {field("maxAmbient", "Límite de ambiente", "°C")}
      </FieldGrid>
      <h4>Ciclo de trabajo</h4>
      <table className="entity-table">
        <thead><tr><th>Duración</th><th>Velocidad</th><th>Par</th><th /></tr></thead>
        <tbody>
          {segments.map((segment, index) => (
            <tr key={index}>
              <td><ValueField label="Duración" value={segment.duration} unit="s" min="0.0001" onChange={(value) => setSegments(segments.map((item, position) => position === index ? { ...item, duration: value } : item))} /></td>
              <td><ValueField label="Velocidad" value={segment.speed} unit="rad/s" onChange={(value) => setSegments(segments.map((item, position) => position === index ? { ...item, speed: value } : item))} /></td>
              <td><ValueField label="Par" value={segment.torque} unit="N*m" onChange={(value) => setSegments(segments.map((item, position) => position === index ? { ...item, torque: value } : item))} /></td>
              <td><button type="button" className="ghost" disabled={segments.length <= 1} onClick={() => setSegments(segments.filter((_, position) => position !== index))}>Quitar</button></td>
            </tr>
          ))}
        </tbody>
      </table>
      <ActionRow>
        <button type="button" className="ghost" onClick={() => setSegments([...segments, { duration: "1", speed: "0", torque: "0" }])}>Añadir segmento</button>
        <button type="button" disabled={busy || !canWrite} onClick={() => void run(false)}>Calcular</button>
        <button type="button" disabled={busy || !canWrite} onClick={() => void run(true)}>Guardar estudio</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !loaded} onClick={() => void updateStudy()}>Actualizar estudio</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !loaded} onClick={duplicate}>Duplicar</button>
        <button type="button" className="ghost" disabled={busy || (!loaded && !result)} onClick={() => void inspectSensitivity()}>Sensibilidad</button>
      </ActionRow>
      <div style={{ display: "grid", gridTemplateColumns: "minmax(200px, 1fr) minmax(280px, 2fr)", gap: 16 }}>
        <div>
          <h4>Estudios guardados</h4>
          <div className="empty-state" hidden={studies.length > 0}>Sin estudios.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {studies.map((item) => (
              <li key={item.record_id}>
                <button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => void openStudy(item.record_id)}>
                  {item.record_id} · {item.status}
                </button>
              </li>
            ))}
          </ul>
        </div>
        <div>
          {result ? (
            <>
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
            </>
          ) : <p className="muted">Seleccione o calcule un estudio para ver resultados.</p>}
          {sensitivity ? (
            <div style={{ marginTop: 12 }}>
              <h4>Sensibilidad e incertidumbre</h4>
              <table>
                <thead><tr><th>Entrada</th><th>Salida</th><th>Derivada</th><th>Relativa</th></tr></thead>
                <tbody>{sensitivity.sensitivity.map((row: any) => (
                  <tr key={row.input}><td>{row.input}</td><td>{row.output}</td><td>{row.derivative}</td><td>{row.relative ?? "—"}</td></tr>
                ))}</tbody>
              </table>
              <table>
                <tbody>
                  {Object.entries(sensitivity.combined_uncertainty ?? {}).map(([key, value]) => (
                    <tr key={key}><td>{key}</td><td className="mono">{String(value)}</td></tr>
                  ))}
                </tbody>
              </table>
            </div>
          ) : null}
        </div>
      </div>
    </section>
  );
}
