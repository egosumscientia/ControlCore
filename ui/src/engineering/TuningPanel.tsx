import { useEffect, useState } from "react";
import { api } from "../api";
import { Badge, Banner } from "../components";

type Project = { project_id: string; document?: Record<string, any> };

const value = (value: string, unit: string, dataClass = "declarado") => ({ value, unit, data_class: dataClass, source_ref: "ui:engineering", validity: "nominal" });

export function TuningPanel({ project }: { project: Project }) {
  const [tuningId, setTuningId] = useState(`tun-${project.project_id}-01`);
  const [gain, setGain] = useState("2");
  const [tau, setTau] = useState("0.5");
  const [mode, setMode] = useState("virtual_bench");
  const [applicationId, setApplicationId] = useState("");
  const [authorization, setAuthorization] = useState("");
  const [samples, setSamples] = useState("[]");
  const [studies, setStudies] = useState<Array<Record<string, any>>>([]);
  const [selected, setSelected] = useState<Record<string, any> | null>(null);
  const [result, setResult] = useState<Record<string, any> | null>(null);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);

  const context = () => {
    const doc = project.document ?? {};
    return {
      project_id: project.project_id,
      installation_id: doc.installations?.[0]?.installation_id ?? "",
      asset_id: doc.assets?.[0]?.asset_id ?? "",
      axis_id: doc.assets?.[0]?.axis_ids?.[0] ?? null,
      configuration_id: "cfg-001",
    };
  };

  const payload = (identified?: Record<string, any>) => ({
    study: {
      tuning_id: tuningId, ...context(), application_id: applicationId || null, mode, controller: "pi_speed",
      objective: "tracking", method_version: "controlcore.tuning.method/1", status: "borrador",
    },
    plant_model: identified ?? {
      model_ref: { kind: "identified", id: "model-ui", revision: "1" },
      structure: "first_order", order: 1,
      parameters: { gain: value(gain, "1"), tau_s: value(tau, "s") },
      source: "declarado", validity: { domain: "nominal", input_min: "0", input_max: "10" },
    },
    experiment: {
      excitation: "step", amplitude: value("1", "1"), duration_s: "5", sample_period_s: "0.01", seed: 12345,
      safety_limits: { max_speed_rad_s: value("100", "rad/s"), max_current_a: value("10", "A"), max_temperature_c: value("80", "C") },
    },
    algorithm: {
      name: "optimization", version: "1", objective: "tracking",
      constraints: { kp_max: "1", ki_max: "10", actuator_max: "10", overshoot_max_pct: "20", settling_max_s: "5" },
      convergence: { tolerance: "0.001", max_iterations: 100 },
    },
  });

  const load = async () => {
    try { setStudies(await api.engineeringTuningList(project.project_id) as Array<Record<string, any>>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "No fue posible listar sintonizaciones"); }
  };
  useEffect(() => { void load(); }, [project.project_id]);

  const identify = async () => {
    setBusy(true); setError(""); setMessage("");
    try {
      const parsed = JSON.parse(samples);
      const model = await api.engineeringTuningIdentify(parsed, "0.01", 12345) as Record<string, any>;
      setResult({ plant_model: model });
      setMessage("Modelo identificado. Cree el estudio para ajustar el controlador.");
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Identificación rechazada"); }
    finally { setBusy(false); }
  };

  const create = async () => {
    setBusy(true); setError(""); setMessage("");
    try {
      const identified = result?.plant_model?.structure ? result.plant_model : undefined;
      const created = await api.engineeringTuningCreate(payload(identified)) as Record<string, any>;
      setSelected(created); setResult(created.document);
      setMessage(`Sintonización ${tuningId} creada.`);
      await load();
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Ajuste rechazado"); }
    finally { setBusy(false); }
  };

  const status = async (target: string) => {
    if (!selected) return;
    setBusy(true); setError("");
    try {
      const updated = await api.engineeringTuningStatus(selected.record_id, target) as Record<string, any>;
      setSelected(updated); setResult(updated.document);
      setMessage(`Estado ${target}.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Transición rechazada"); }
    finally { setBusy(false); }
  };

  const apply = async () => {
    if (!selected) { setError("Seleccione un estudio aprobado."); return; }
    setBusy(true); setError(""); setMessage("");
    try {
      const response = await api.engineeringTuningApply(selected.record_id, authorization) as Record<string, any>;
      setResult(response);
      setMessage(`Aplicado por B17 en la versión ${response.configuration_version}.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Aplicación rechazada"); }
    finally { setBusy(false); }
  };

  return (
    <section className="panel" aria-label="Sintonización automática B44" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Sintonización automática B44</h3><p className="muted">Identificación · PI/PID · márgenes · solo propuesta</p></div>
        {result?.results?.margins ? <Badge tone="good">PM {result.results.margins.phase_margin_deg?.value}°</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Sintonización" detail={error} /> : null}
      {message ? <Banner tone="good" title="Sintonización" detail={message} /> : null}
      <div style={{ display: "grid", gridTemplateColumns: "repeat(4, minmax(120px, 1fr))", gap: 8 }}>
        <label>Estudio<input value={tuningId} onChange={(event) => setTuningId(event.target.value)} /></label>
        <label>K planta<input type="number" value={gain} onChange={(event) => setGain(event.target.value)} /></label>
        <label>τ planta s<input type="number" value={tau} onChange={(event) => setTau(event.target.value)} /></label>
        <label>Aplicación B43<input value={applicationId} onChange={(event) => setApplicationId(event.target.value)} placeholder="app-..." /></label>
        <label>Modo<select value={mode} onChange={(event) => setMode(event.target.value)}>
          <option value="offline">offline</option><option value="virtual_bench">virtual_bench</option><option value="commissioning">commissioning</option>
        </select></label>
      </div>
      <label style={{ display: "block", marginTop: 8 }}>Muestras para identificación (JSON: input/output)
        <textarea rows={5} value={samples} onChange={(event) => setSamples(event.target.value)} style={{ width: "100%", fontFamily: "monospace" }} />
      </label>
      <div style={{ display: "flex", gap: 8, flexWrap: "wrap", marginTop: 8 }}>
        <button type="button" className="ghost" disabled={busy} onClick={() => void identify()}>Identificar</button>
        <button type="button" disabled={busy} onClick={() => void create()}>Crear y ajustar</button>
        <button type="button" className="ghost" disabled={busy || !selected} onClick={() => void status("en_revision")}>Revisión</button>
        <button type="button" className="ghost" disabled={busy || !selected} onClick={() => void status("aprobado")}>Aprobar</button>
        <label>Autorización B17<input value={authorization} onChange={(event) => setAuthorization(event.target.value)} /></label>
        <button type="button" disabled={busy || !selected} onClick={() => void apply()}>Aplicar por B17</button>
      </div>
      <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 16, marginTop: 12 }}>
        <div>
          <h4>Estudios</h4>
          <div className="empty-state" hidden={studies.length > 0}>Sin estudios.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {studies.map((item) => <li key={item.record_id}><button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => { setSelected(item); setResult(item.document); }}>{item.record_id} · {item.status}</button></li>)}
          </ul>
        </div>
        <div>
          <h4>Resultado</h4>
          {result?.results ? (
            <table>
              <tbody>
                {Object.entries(result.results.gains ?? {}).map(([key, item]: [string, any]) => <tr key={key}><td>{key}</td><td className="mono">{item.value} {item.unit}</td></tr>)}
                <tr><td>Margen fase</td><td>{result.results.margins?.phase_margin_deg?.value}°</td></tr>
                <tr><td>Sobreimpulso</td><td>{result.results.transient?.overshoot_pct?.value} %</td></tr>
                <tr><td>Asentamiento</td><td>{result.results.transient?.settling_s?.value} s</td></tr>
                <tr><td>Convergencia</td><td>{String(result.results.convergence?.converged)} · {result.results.convergence?.iterations} iteraciones</td></tr>
              </tbody>
            </table>
          ) : result?.plant_model ? <p className="muted">K={result.plant_model.parameters?.gain?.value} · τ={result.plant_model.parameters?.tau_s?.value} s</p> : <p className="muted">Sin resultado.</p>}
        </div>
      </div>
    </section>
  );
}
