import { useEffect, useState } from "react";
import { parseFiniteInput } from "../format";
import { api } from "../api";
import { Badge, Banner } from "../components";
import { ActionRow, declared, FieldGrid, SelectField, TextField, ValueField } from "./fields";
import "./engineering.css";

type Project = { project_id: string; revision: number; document?: Record<string, any> };
type Sample = { input: string; output: string };

const DEFAULT_CONSTRAINTS = {
  kpMax: "1", kiMax: "10", actuatorMax: "10", overshootMax: "20", settlingMax: "5",
};

export function TuningPanel({ project, role = "technician" }: { project: Project; role?: string }) {
  const [tuningId, setTuningId] = useState(`tun-${project.project_id}-01`);
  const [gain, setGain] = useState("2");
  const [tau, setTau] = useState("0.5");
  const [mode, setMode] = useState("virtual_bench");
  const [controller, setController] = useState("pi_speed");
  const [applicationId, setApplicationId] = useState("");
  const [applications, setApplications] = useState<Array<Record<string, any>>>([]);
  const [authorization, setAuthorization] = useState("");
  const [samples, setSamples] = useState<Sample[]>([]);
  const [samplePeriod, setSamplePeriod] = useState("0.01");
  const [duration, setDuration] = useState("5");
  const [seed, setSeed] = useState("12345");
  const [constraints, setConstraints] = useState(DEFAULT_CONSTRAINTS);
  const [studies, setStudies] = useState<Array<Record<string, any>>>([]);
  const [selected, setSelected] = useState<Record<string, any> | null>(null);
  const [result, setResult] = useState<Record<string, any> | null>(null);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);
  const canWrite = role === "technician" || role === "admin";
  const seedNumber = parseFiniteInput(seed, { min: 0 });
  const seedInteger = seedNumber !== null && Number.isInteger(seedNumber) ? seedNumber : null;
  const checkSeed = () => {
    if (seedInteger === null) { setError("La semilla debe ser un entero no negativo."); return false; }
    return true;
  };

  const context = () => {
    const doc = project.document ?? {};
    return {
      project_id: project.project_id,
      installation_id: doc.installations?.[0]?.installation_id ?? "",
      asset_id: doc.assets?.[0]?.asset_id ?? "",
      axis_id: doc.assets?.[0]?.axis_ids?.[0] ?? null,
      configuration_id: doc.assets?.[0]?.configuration_ref?.id ?? "cfg-001",
    };
  };

  const payload = (identified?: Record<string, any>) => ({
    study: {
      tuning_id: tuningId, ...context(), application_id: applicationId || null, mode, controller: controller,
      objective: "tracking", method_version: "controlcore.tuning.method/1", status: "borrador",
    },
    plant_model: identified ?? {
      model_ref: { kind: "identified", id: "model-ui", revision: "1" },
      structure: "first_order", order: 1,
      parameters: { gain: declared(gain, "1"), tau_s: declared(tau, "s") },
      source: "declarado", validity: { domain: "nominal", input_min: "0", input_max: "10" },
    },
    experiment: {
      excitation: "step", amplitude: declared("1", "1"), duration_s: duration, sample_period_s: samplePeriod, seed: seedInteger ?? 0,
      safety_limits: {
        max_speed_rad_s: declared("100", "rad/s"), max_current_a: declared("10", "A"), max_temperature_c: declared("80", "C"),
      },
    },
    algorithm: {
      name: "optimization", version: "1", objective: "tracking",
      constraints: {
        kp_max: constraints.kpMax, ki_max: constraints.kiMax, actuator_max: constraints.actuatorMax,
        overshoot_max_pct: constraints.overshootMax, settling_max_s: constraints.settlingMax,
      },
      convergence: { tolerance: "0.001", max_iterations: 100 },
    },
  });

  const load = async () => {
    try { setStudies(await api.engineeringTuningList(project.project_id) as Array<Record<string, any>>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "No fue posible listar sintonizaciones"); }
  };

  useEffect(() => {
    void load();
    api.engineeringApplications(project.project_id)
      .then((rows) => setApplications(rows as Array<Record<string, any>>))
      .catch(() => setApplications([]));
    setTuningId(`tun-${project.project_id}-01`);
    setSelected(null); setResult(null); setMessage(""); setError("");
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [project.project_id]);

  const identify = async () => {
    if (seedInteger === null) { setError("La semilla debe ser un entero no negativo."); return; }
    setBusy(true); setError(""); setMessage("");
    try {
      if (samples.length < 10) throw new Error("Introduzca al menos 10 muestras de entrada y salida.");
      const model = await api.engineeringTuningIdentify(
        samples.map((sample) => ({ input: sample.input, output: sample.output })),
        samplePeriod, seedInteger,
      ) as Record<string, any>;
      setResult({ plant_model: model });
      setMessage("Modelo identificado. Cree el estudio para ajustar el controlador.");
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Identificación rechazada"); }
    finally { setBusy(false); }
  };

  const create = async () => {
    if (!checkSeed()) return;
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

  const save = async () => {
    if (!selected?.document) { setError("Cree o abra un estudio primero."); return; }
    if (!checkSeed()) return;
    setBusy(true); setError(""); setMessage("");
    try {
      const next = payload();
      const document = {
        ...structuredClone(selected.document),
        study: { ...selected.document.study, ...next.study },
        plant_model: next.plant_model, experiment: next.experiment, algorithm: next.algorithm,
      };
      const saved = await api.engineeringTuningSave(selected.record_id, document, selected.revision) as Record<string, any>;
      setSelected(saved); setResult(saved.document); setMessage(`Sintonización actualizada en revisión ${saved.revision}.`);
      await load();
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Actualización rechazada"); }
    finally { setBusy(false); }
  };

  const openStudy = async (id: string) => {
    setBusy(true); setError(""); setMessage("");
    try {
      const record = await api.engineeringTuningGet(id) as Record<string, any>;
      const doc = record.document ?? {};
      setSelected(record); setResult(doc);
      setTuningId(record.record_id);
      setMode(doc.study?.mode ?? "virtual_bench");
      setController(doc.study?.controller ?? "pi_speed");
      setApplicationId(doc.study?.application_id ?? "");
      setGain(String(doc.plant_model?.parameters?.gain?.value ?? "2"));
      setTau(String(doc.plant_model?.parameters?.tau_s?.value ?? "0.5"));
      setDuration(String(doc.experiment?.duration_s ?? "5"));
      setSamplePeriod(String(doc.experiment?.sample_period_s ?? "0.01"));
      setSeed(String(doc.experiment?.seed ?? 0));
      setConstraints({
        kpMax: String(doc.algorithm?.constraints?.kp_max ?? "1"),
        kiMax: String(doc.algorithm?.constraints?.ki_max ?? "10"),
        actuatorMax: String(doc.algorithm?.constraints?.actuator_max ?? "10"),
        overshootMax: String(doc.algorithm?.constraints?.overshoot_max_pct ?? "20"),
        settlingMax: String(doc.algorithm?.constraints?.settling_max_s ?? "5"),
      });
      setMessage(`Sintonización ${id} cargada.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Estudio no disponible"); }
    finally { setBusy(false); }
  };

  const duplicate = () => {
    setTuningId(`${selected?.record_id ?? tuningId}-copy-${String(Date.now()).slice(-4)}`);
    setSelected(null);
    setMessage("Copia preparada; pulse Crear y ajustar para guardarla.");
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
      setMessage(`Aplicado en la versión ${response.configuration_version}.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Aplicación rechazada"); }
    finally { setBusy(false); }
  };

  const importCsv = async (file: File) => {
    try {
      const text = await file.text();
      const rows = text.split(/\r?\n/).map((line) => line.trim()).filter((line) => line && !/^[a-zA-Z]/.test(line))
        .map((line) => line.split(/[,;\t]/)).filter((parts) => parts.length >= 2)
        .map((parts) => ({ input: parts[0].trim(), output: parts[1].trim() }));
      if (!rows.length) throw new Error("El CSV no contiene filas de entrada y salida.");
      setSamples(rows);
      setMessage(`${rows.length} muestras importadas desde CSV.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "CSV rechazado"); }
  };

  return (
    <section className="panel" aria-label="Sintonización automática" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Sintonización automática</h3><p className="muted">Identificación · PI/PID · márgenes · solo propuesta</p></div>
        {result?.results?.margins ? <Badge tone="good">PM {result.results.margins.phase_margin_deg?.value}°</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Sintonización" detail={error} /> : null}
      {message ? <Banner tone="good" title="Sintonización" detail={message} /> : null}
      <FieldGrid columns={4}>
        <TextField label="Estudio" value={tuningId} onChange={setTuningId} />
        <ValueField label="K de planta" value={gain} unit="1" onChange={setGain} />
        <ValueField label="τ de planta" value={tau} unit="s" onChange={setTau} />
        <SelectField label="Aplicación" value={applicationId} onChange={setApplicationId} options={[{ value: "", label: "Sin aplicación" }, ...applications.map((item) => ({ value: item.record_id, label: `${item.record_id} · ${item.status}` }))]} />
        <SelectField label="Modo" value={mode} onChange={setMode} options={[{ value: "offline", label: "offline" }, { value: "virtual_bench", label: "virtual_bench" }, { value: "commissioning", label: "commissioning" }]} />
        <SelectField label="Controlador" value={controller} onChange={setController} options={[{ value: "pi_speed", label: "PI velocidad" }, { value: "pid_speed", label: "PID velocidad" }, { value: "pid_position", label: "PID posición" }]} />
        <ValueField label="Duración del experimento" value={duration} unit="s" onChange={setDuration} />
        <ValueField label="Período de muestreo" value={samplePeriod} unit="s" onChange={setSamplePeriod} />
        <ValueField label="Semilla" value={seed} unit="1" step="1" min="0" onChange={setSeed} />
      </FieldGrid>
      <fieldset className="form-section" aria-label="Restricciones de ajuste"><legend>Restricciones y límites de seguridad</legend>
        <FieldGrid columns={5}>
          <ValueField label="Kp máximo" value={constraints.kpMax} unit="1" onChange={(value) => setConstraints({ ...constraints, kpMax: value })} />
          <ValueField label="Ki máximo" value={constraints.kiMax} unit="1/s" onChange={(value) => setConstraints({ ...constraints, kiMax: value })} />
          <ValueField label="Actuador máximo" value={constraints.actuatorMax} unit="1" onChange={(value) => setConstraints({ ...constraints, actuatorMax: value })} />
          <ValueField label="Sobreimpulso máximo" value={constraints.overshootMax} unit="%" onChange={(value) => setConstraints({ ...constraints, overshootMax: value })} />
          <ValueField label="Asentamiento máximo" value={constraints.settlingMax} unit="s" onChange={(value) => setConstraints({ ...constraints, settlingMax: value })} />
        </FieldGrid>
      </fieldset>
      <fieldset className="form-section" aria-label="Muestras de identificación"><legend>Muestras de identificación</legend>
        <p className="muted">Introduzca pares entrada/salida. También puede importar un CSV técnico opcional.</p>
        <table className="entity-table">
          <thead><tr><th>#</th><th>Entrada</th><th>Salida</th><th /></tr></thead>
          <tbody>
            {samples.map((sample, index) => (
              <tr key={index}>
                <td>{index + 1}</td>
                <td><input type="number" value={sample.input} onChange={(event) => setSamples(samples.map((item, position) => position === index ? { ...item, input: event.target.value } : item))} /></td>
                <td><input type="number" value={sample.output} onChange={(event) => setSamples(samples.map((item, position) => position === index ? { ...item, output: event.target.value } : item))} /></td>
                <td><button type="button" className="ghost" onClick={() => setSamples(samples.filter((_, position) => position !== index))}>Quitar</button></td>
              </tr>
            ))}
          </tbody>
        </table>
        <ActionRow>
          <button type="button" className="ghost" onClick={() => setSamples([...samples, { input: "0", output: "0" }])}>Añadir muestra</button>
          <label className="field" style={{ maxWidth: 240 }}><span>Importar CSV (entrada,salida)</span><input type="file" accept=".csv,text/csv" onChange={(event) => { const file = event.target.files?.[0]; if (file) void importCsv(file); }} /></label>
        </ActionRow>
      </fieldset>
      <ActionRow>
        <button type="button" className="ghost" disabled={busy} onClick={() => void identify()}>Identificar</button>
        <button type="button" disabled={busy || !canWrite} onClick={() => void create()}>Crear y ajustar</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={() => void save()}>Guardar cambios</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={duplicate}>Duplicar</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={() => void status("en_revision")}>Revisión</button>
        <button type="button" className="ghost" disabled={busy || role !== "admin" || !selected} onClick={() => void status("aprobado")}>Aprobar</button>
        <TextField label="Autorización" value={authorization} onChange={setAuthorization} />
        <button type="button" disabled={busy || !canWrite || !selected} onClick={() => void apply()}>Aplicar cambio</button>
      </ActionRow>
      <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 16, marginTop: 12 }}>
        <div>
          <h4>Estudios</h4>
          <div className="empty-state" hidden={studies.length > 0}>Sin estudios.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {studies.map((item) => <li key={item.record_id}><button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => void openStudy(item.record_id)}>{item.record_id} · {item.status}</button></li>)}
          </ul>
        </div>
        <div>
          <h4>Resultado</h4>
          {result?.results ? (
            <table>
              <tbody>
                {Object.entries(result.results.gains ?? {}).map(([key, item]: [string, any]) => <tr key={key}><td>{key}</td><td className="mono">{item.value} {item.unit}</td></tr>)}
                <tr><td>Margen de fase</td><td>{result.results.margins?.phase_margin_deg?.value}°</td></tr>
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
