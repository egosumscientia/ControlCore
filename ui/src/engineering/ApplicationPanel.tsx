import { useEffect, useMemo, useState } from "react";
import { api } from "../api";
import { Badge, Banner } from "../components";

type Project = { project_id: string; document?: Record<string, any> };

const value = (value: string, unit: string) => ({ value, unit, data_class: "declarado", source_ref: "ui:engineering", validity: "nominal" });

function parameters(kind: string): Record<string, any> {
  const common = { mass_kg: value("100", "kg"), inertia_kg_m2: value("0.001", "kg*m2") };
  switch (kind) {
    case "conveyor": return { mass_kg: value("100", "kg"), belt_speed_m_s: value("1", "m/s"), friction_coefficient: value("0.05", "1"), incline_deg: value("0", "deg"), pulley_radius_m: value("0.1", "m"), gear_ratio: value("2", "1"), gear_efficiency: value("0.9", "1") };
    case "pump": return { flow_m3_s: value("0.01", "m3/s"), head_m: value("10", "m"), density_kg_m3: value("1000", "kg/m3"), efficiency: value("0.7", "1"), static_head_m: value("4", "m"), rated_speed_rad_s: value("100", "rad/s") };
    case "fan": return { flow_m3_s: value("1", "m3/s"), pressure_pa: value("500", "Pa"), density_kg_m3: value("1.2", "kg/m3"), efficiency: value("0.6", "1"), rated_speed_rad_s: value("100", "rad/s") };
    case "compressor": return { flow_m3_s: value("0.01", "m3/s"), suction_pressure_pa: value("100000", "Pa"), discharge_pressure_pa: value("300000", "Pa"), efficiency: value("0.7", "1"), rated_speed_rad_s: value("100", "rad/s") };
    case "hoist": return { mass_kg: value("50", "kg"), gravity_m_s2: value("9.80665", "m/s2"), radius_m: value("0.1", "m"), counterweight_kg: value("10", "kg"), brake_torque_nm: value("20", "N*m"), speed_m_s: value("0.5", "m/s") };
    case "positioning": return { mass_kg: value("10", "kg"), inertia_kg_m2: value("0.01", "kg*m2"), stroke_m: value("0.5", "m"), acceleration_m_s2: value("2", "m/s2"), deceleration_m_s2: value("2", "m/s2"), dwell_s: value("0.2", "s"), precision_m: value("0.0001", "m"), friction_nm: value("0.2", "N*m") };
    case "winding": return { tension_n: value("10", "N"), radius_min_m: value("0.05", "m"), radius_max_m: value("0.2", "m"), width_m: value("0.3", "m"), line_speed_m_s: value("2", "m/s"), inertia_kg_m2: value("0.005", "kg*m2"), taper: value("0.1", "1") };
    default: return { ...common, sync_tolerance_rad: value("0.001", "rad"), coupling_stiffness_nm_rad: value("100", "N*m/rad"), max_speed_rad_s: value("10", "rad/s") };
  }
}

function payload(kind: string, project: Project, applicationId: string, parametersJson: string, family = "dc", variant = "pmdc") {
  const doc = project.document ?? {};
  const installation = doc.installations?.[0];
  const asset = doc.assets?.[0];
  const envelope = {
    max_speed_rad_s: value("1000", "rad/s"), max_torque_nm: value("1000", "N*m"),
    max_power_w: value("100000", "W"), max_acceleration_rad_s2: value("1000", "rad/s2"),
    temperature_range_c: { min: value("0", "C"), max: value("40", "C") },
    duty_cycle: "S1", interlocks: [],
  };
  const application: Record<string, any> = {
    application_id: applicationId, kind, project_id: project.project_id,
    installation_id: installation?.installation_id ?? "", asset_id: asset?.asset_id ?? "",
    axis_id: asset?.axis_ids?.[0] ?? null, status: "borrador",
  };
  if (kind === "compressor") application.compressor_type = "reciprocating";
  if (kind === "multi_axis") application.axes = [
    { axis_id: "axis-x", inertia_kg_m2: value("0.01", "kg*m2"), max_speed_rad_s: value("10", "rad/s"), max_torque_nm: value("1", "N*m") },
    { axis_id: "axis-y", inertia_kg_m2: value("0.01", "kg*m2"), max_speed_rad_s: value("10", "rad/s"), max_torque_nm: value("1", "N*m") },
  ];
  return {
    application, parameters: JSON.parse(parametersJson),
    operating_envelope: envelope,
    simulation_binding: {
      model_ref: { kind: "b7_model", id: "bldc-48v", revision: "1" },
      family, variant,
      scenario_ref: { kind: "scenario", id: "scn-001", revision: "2" },
      seed: 12345, clock_domain: "simulated", time_scale: "1", data_mode: "simulado",
    },
    constraints: { interlocks: [] },
  };
}

export function ApplicationPanel({ project }: { project: Project }) {
  const [kind, setKind] = useState("conveyor");
  const [applicationId, setApplicationId] = useState("app-conveyor");
  const [family, setFamily] = useState("dc");
  const [variant, setVariant] = useState("pmdc");
  const [text, setText] = useState(JSON.stringify(parameters("conveyor"), null, 2));
  const [applications, setApplications] = useState<Array<Record<string, any>>>([]);
  const [selected, setSelected] = useState<Record<string, any> | null>(null);
  const [speed, setSpeed] = useState("10");
  const [result, setResult] = useState<Record<string, any> | null>(null);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);

  const hasContext = useMemo(() => Boolean((project.document?.installations ?? []).length && (project.document?.assets ?? []).length), [project]);

  const load = async () => {
    try {
      const list = await api.engineeringApplications(project.project_id) as Array<Record<string, any>>;
      setApplications(list);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "No fue posible listar aplicaciones"); }
  };
  useEffect(() => { void load(); }, [project.project_id]);

  const changeKind = (next: string) => {
    setKind(next); setApplicationId(`app-${next}`); setText(JSON.stringify(parameters(next), null, 2)); setResult(null);
  };

  const create = async () => {
    setBusy(true); setError(""); setMessage("");
    try {
      const created = await api.engineeringApplicationCreate(payload(kind, project, applicationId, text, family, variant)) as Record<string, any>;
      setSelected(created); setResult(created.document);
      setMessage(`Aplicación ${applicationId} creada.`);
      await load();
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Aplicación rechazada"); }
    finally { setBusy(false); }
  };

  const evaluate = async () => {
    if (!selected) { setError("Cree o seleccione una aplicación primero."); return; }
    setBusy(true); setError("");
    try { setResult(await api.engineeringApplicationEvaluate(selected.record_id, speed) as Record<string, any>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "Evaluación rechazada"); }
    finally { setBusy(false); }
  };

  const simulate = async () => {
    if (!selected) { setError("Cree o seleccione una aplicación primero."); return; }
    setBusy(true); setError("");
    try { setResult(await api.engineeringApplicationSimulate(selected.record_id, 10000, "10") as Record<string, any>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "Simulación rechazada"); }
    finally { setBusy(false); }
  };

  const simulateCore = async () => {
    if (!selected) { setError("Cree o seleccione una aplicación primero."); return; }
    setBusy(true); setError("");
    try { setResult(await api.engineeringApplicationSimulateCore(selected.record_id, 1000) as Record<string, any>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "Simulación B7/B9 rechazada"); }
    finally { setBusy(false); }
  };

  return (
    <section className="panel" aria-label="Aplicaciones industriales B43" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Aplicaciones industriales B43</h3><p className="muted">Ley de carga, envolvente y vínculo de simulación</p></div>
        {result?.load_model?.law ? <Badge tone="neutral">{result.load_model.law}</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Aplicaciones" detail={error} /> : null}
      {message ? <Banner tone="good" title="Aplicaciones" detail={message} /> : null}
      {!hasContext ? <Banner tone="warning" title="Proyecto sin equipo" detail="Añada instalación y equipo al proyecto antes de crear aplicaciones." /> : null}
      <div style={{ display: "grid", gridTemplateColumns: "repeat(3, minmax(150px, 1fr))", gap: 8 }}>
        <label>Tipo<select value={kind} onChange={(event) => changeKind(event.target.value)}>
          {["conveyor", "pump", "fan", "compressor", "hoist", "positioning", "winding", "multi_axis"].map((item) => <option key={item} value={item}>{item}</option>)}
        </select></label>
        <label>Identificador<input value={applicationId} onChange={(event) => setApplicationId(event.target.value)} /></label>
        <label>Velocidad de evaluación rad/s<input type="number" value={speed} onChange={(event) => setSpeed(event.target.value)} /></label>
        <label>Familia B7/B9<input value={family} onChange={(event) => setFamily(event.target.value)} /></label>
        <label>Variante B7/B9<input value={variant} onChange={(event) => setVariant(event.target.value)} /></label>
      </div>
      <label style={{ display: "block", marginTop: 8 }}>Parámetros declarados (JSON con unidad y fuente)
        <textarea rows={10} value={text} onChange={(event) => setText(event.target.value)} style={{ width: "100%", fontFamily: "monospace" }} />
      </label>
      <div style={{ display: "flex", gap: 8, flexWrap: "wrap", marginTop: 8 }}>
        <button type="button" disabled={busy || !hasContext} onClick={() => void create()}>Crear aplicación</button>
        <button type="button" disabled={busy || !selected} onClick={() => void evaluate()}>Evaluar carga</button>
        <button type="button" className="ghost" disabled={busy || !selected} onClick={() => void simulate()}>Simular 10.000 pasos</button>
        <button type="button" className="ghost" disabled={busy || !selected} onClick={() => void simulateCore()}>Simular B7/B9</button>
      </div>
      <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 16, marginTop: 12 }}>
        <div>
          <h4>Aplicaciones del proyecto</h4>
          <div className="empty-state" hidden={applications.length > 0}>Sin aplicaciones.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {applications.map((item) => (
              <li key={item.record_id}><button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => { setSelected(item); setResult(item.document); }}>
                {item.record_id} · {item.status}
              </button></li>
            ))}
          </ul>
        </div>
        <div>
          <h4>Resultado</h4>
          {result ? (
            <table>
              <tbody>
                {result.load_model?.operating_point ? Object.entries(result.load_model.operating_point).filter(([, item]: [string, any]) => item?.value !== undefined).map(([key, item]: [string, any]) => (
                  <tr key={key}><td>{key}</td><td className="mono">{item.value} {item.unit}</td><td>{item.validity}</td></tr>
                )) : null}
                {result.load_torque_nm ? <tr><td>load_torque_nm</td><td className="mono">{result.load_torque_nm.value} {result.load_torque_nm.unit}</td><td>{result.validity.domain}</td></tr> : null}
                {result.trace_sha256 ? <tr><td>trace_sha256</td><td className="mono" colSpan={2}>{result.trace_sha256.slice(0, 24)}…</td></tr> : null}
              </tbody>
            </table>
          ) : <p className="muted">Sin resultado.</p>}
        </div>
      </div>
    </section>
  );
}
