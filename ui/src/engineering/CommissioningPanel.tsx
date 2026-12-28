import { useEffect, useState } from "react";
import { parseFiniteInput } from "../format";
import { api } from "../api";
import { Badge, Banner, CheckboxGroup } from "../components";
import { ActionRow, FieldGrid, SelectField, TextField, ValueField } from "./fields";
import "./engineering.css";

type Project = { project_id: string; revision: number; document?: Record<string, any> };

type Case = {
  case_id: string;
  scenario_ref: { kind: string; id: string; revision: string };
  setup: Record<string, any>;
  steps: Array<Record<string, any>>;
  expected: { metric: string; value: string; unit: string; tolerance: string };
  abort_conditions: Array<{ quantity?: string; op: string; value: string }>;
  evidence_required: string[];
  simulation: Record<string, any>;
};

const OPERATORS = ["gt", "ge", "lt", "le", "eq", "ne"];
const CORE_METRICS = ["final_speed_rpm", "peak_speed_rpm", "final_current_a", "peak_current_a", "final_position_rad", "final_bus_voltage_v", "final_motor_temperature_c"];
const FIRST_METRICS = ["final_output", "peak_output", "mean_output", "rms_output"];
const CORE_QUANTITIES = ["speed_rpm", "current_a", "position_rad", "bus_voltage_v", "motor_temperature_c"];

function baseCase(index: number, scenario: string): Case {
  return {
    case_id: `c${index}`,
    scenario_ref: { kind: "scenario", id: scenario || "scn-001", revision: "1" },
    setup: {},
    steps: [],
    expected: { metric: "final_speed_rpm", value: "200", unit: "rpm", tolerance: "5" },
    abort_conditions: [{ quantity: "speed_rpm", op: "gt", value: "1000" }],
    evidence_required: ["trace"],
    simulation: {
      model: "core_family", family: "dc", variant: "pmdc",
      duration_ms: 2000, sample_period_ms: 10,
      commands: [{ at_ms: 0, type: "enable", reference_rpm: 0 }, { at_ms: 10, type: "start", reference_rpm: 200 }],
      faults: [], seed: 1,
    },
  };
}

export function CommissioningPanel({ project, role = "technician" }: { project: Project; role?: string }) {
  const [protocolId, setProtocolId] = useState(`prt-${project.project_id}`);
  const [objective, setObjective] = useState("");
  const [assetIds, setAssetIds] = useState<string[]>([]);
  const [axisIds, setAxisIds] = useState("");
  const [roles, setRoles] = useState<string[]>(["tecnico", "administrador"]);
  const [preconditions, setPreconditions] = useState<Array<Record<string, any>>>([]);
  const [cases, setCases] = useState<Case[]>([]);
  const [caseIndex, setCaseIndex] = useState(0);
  const [seed, setSeed] = useState("7");
  const [protocols, setProtocols] = useState<Array<Record<string, any>>>([]);
  const [selected, setSelected] = useState<Record<string, any> | null>(null);
  const [run, setRun] = useState<Record<string, any> | null>(null);
  const [report, setReport] = useState<Record<string, any> | null>(null);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);
  const canWrite = role === "technician" || role === "admin";
  const canApprove = role === "admin";
  const seedNumber = parseFiniteInput(seed, { min: 0 });
  const seedInteger = seedNumber !== null && Number.isInteger(seedNumber) ? seedNumber : null;
  const document = project.document ?? {};
  const assets = document.assets ?? [];
  const scenarios = document.scenarios ?? [];

  const load = async () => {
    try { setProtocols(await api.engineeringCommissioningList(project.project_id) as Array<Record<string, any>>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "No fue posible listar protocolos"); }
  };

  useEffect(() => {
    void load();
    setProtocolId(`prt-${project.project_id}`);
    setObjective("");
    setAssetIds((document.assets ?? []).map((asset: any) => asset.asset_id));
    setAxisIds((document.assets ?? []).flatMap((asset: any) => asset.axis_ids ?? []).join(", "));
    setCases([]); setCaseIndex(0); setSelected(null); setRun(null); setReport(null);
    setPreconditions([{ kind: "project", record_id: project.project_id }]);
    setMessage(""); setError("");
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [project.project_id]);

  const current = cases[caseIndex];
  const simulation = current?.simulation ?? {};
  const isCore = simulation.model === "core_family";
  const metricOptions = (isCore ? CORE_METRICS : FIRST_METRICS).map((item) => ({ value: item, label: item }));

  const payload = () => ({
    protocol: {
      protocol_id: protocolId, project_id: project.project_id,
      installation_id: document.installations?.[0]?.installation_id ?? "",
      objective: objective || `aceptacion_virtual_${project.project_id}`,
      scope: { asset_ids: assetIds, axis_ids: axisIds.split(",").map((item) => item.trim()).filter(Boolean) },
      mode: "virtual", safety: "sin_energizacion", roles, status: "borrador",
    },
    preconditions,
    cases,
  });

  const mutate = async (operation: () => Promise<unknown>, success: string) => {
    setBusy(true); setError(""); setMessage("");
    try { await operation(); setMessage(success); await load(); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "Operación rechazada"); }
    finally { setBusy(false); }
  };

  const create = () => void mutate(async () => {
    const created = await api.engineeringCommissioningCreate(payload()) as Record<string, any>;
    setSelected(created);
  }, `Protocolo ${protocolId} creado.`);

  const save = () => {
    if (!selected?.document) { setError("Cree o abra un protocolo primero."); return; }
    const next = payload();
    const updated = {
      ...structuredClone(selected.document),
      protocol: { ...selected.document.protocol, ...next.protocol },
      preconditions: next.preconditions,
      cases: next.cases,
    };
    void mutate(async () => {
      const saved = await api.engineeringCommissioningSave(selected.record_id, updated, selected.revision) as Record<string, any>;
      setSelected(saved);
    }, "Protocolo actualizado.");
  };

  const openProtocol = async (id: string) => {
    setBusy(true); setError(""); setMessage("");
    try {
      const record = await api.engineeringCommissioningGet(id) as Record<string, any>;
      const doc = record.document ?? {};
      setSelected(record);
      setProtocolId(record.record_id);
      setObjective(doc.protocol?.objective ?? "");
      setAssetIds(doc.protocol?.scope?.asset_ids ?? []);
      setAxisIds((doc.protocol?.scope?.axis_ids ?? []).join(", "));
      setRoles(doc.protocol?.roles ?? ["tecnico", "administrador"]);
      setPreconditions(doc.preconditions ?? []);
      setCases(doc.cases ?? []);
      setCaseIndex(0); setRun(null); setReport(null);
      setMessage(`Protocolo ${id} cargado.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Protocolo no disponible"); }
    finally { setBusy(false); }
  };

  const duplicate = () => {
    setProtocolId(`${selected?.record_id ?? protocolId}-copy-${String(Date.now()).slice(-4)}`);
    setSelected(null);
    setMessage("Copia preparada; pulse Crear para guardarla.");
  };

  const status = (target: string) => {
    if (!selected) return;
    void mutate(async () => setSelected(await api.engineeringCommissioningStatus(selected.record_id, target) as Record<string, any>), `Estado ${target}.`);
  };

  const execute = () => {
    if (!selected) { setError("Seleccione un protocolo aprobado."); return; }
    if (seedInteger === null) { setError("La semilla debe ser un entero no negativo."); return; }
    void mutate(async () => {
      const result = await api.engineeringCommissioningRun(selected.record_id, seedInteger) as Record<string, any>;
      setRun(result); setReport(null);
    }, "Ejecución virtual completada.");
  };

  const buildReport = () => {
    if (!run) return;
    void mutate(async () => setReport(await api.engineeringCommissioningReport(run.run_id) as Record<string, any>), "Informe de cierre generado.");
  };

  const addCase = () => {
    setCases([...cases, baseCase(cases.length + 1, scenarios[0]?.id ?? "")]);
    setCaseIndex(cases.length);
  };

  const updateCase = (mutator: (draft: Case) => void) => {
    setCases(cases.map((item, index) => {
      if (index !== caseIndex) return item;
      const next = structuredClone(item);
      mutator(next);
      return next;
    }));
  };

  const updateSimulation = (patch: Record<string, any>) => updateCase((draft) => {
    draft.simulation = { ...draft.simulation, ...patch };
  });

  return (
    <section className="panel" aria-label="Puesta en marcha virtual" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Puesta en marcha virtual</h3><p className="muted">Protocolo · constructor de casos · fallas · criterios · evidencia · informe</p></div>
        {run ? <Badge tone={run.verdict?.status === "pass" ? "good" : "warning"}>{run.verdict?.status ?? "sin veredicto"}</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Puesta en marcha" detail={error} /> : null}
      {message ? <Banner tone="good" title="Puesta en marcha" detail={message} /> : null}
      <FieldGrid columns={4}>
        <TextField label="Protocolo" value={protocolId} onChange={setProtocolId} />
        <TextField label="Objetivo" value={objective} onChange={setObjective} placeholder="aceptación virtual" />
        <ValueField label="Semilla" value={seed} unit="1" step="1" min="0" onChange={setSeed} />
        <TextField label="Ejes (separados por coma)" value={axisIds} onChange={setAxisIds} />
      </FieldGrid>
      <CheckboxGroup
        label="Equipos en alcance"
        options={assets.map((asset: any) => ({ value: asset.asset_id, label: asset.name || asset.asset_id }))}
        value={assetIds}
        onChange={setAssetIds}
      />
      <CheckboxGroup
        label="Roles autorizados"
        options={["operador", "tecnico", "administrador"].map((item) => ({ value: item, label: item }))}
        value={roles}
        onChange={setRoles}
      />
      <fieldset className="form-section"><legend>Precondiciones</legend>
        <table className="entity-table">
          <thead><tr><th>Tipo</th><th>Registro</th><th>Referencia</th><th /></tr></thead>
          <tbody>{preconditions.map((item, index) => (
            <tr key={index}>
              <td><select value={item.kind} onChange={(event) => setPreconditions(preconditions.map((entry, position) => position === index ? { ...entry, kind: event.target.value } : entry))}>
                <option value="project">project</option><option value="record_approved">record_approved</option>
              </select></td>
              <td><select value={item.record_type ?? ""} onChange={(event) => setPreconditions(preconditions.map((entry, position) => position === index ? { ...entry, record_type: event.target.value } : entry))}>
                <option value="">—</option>{["sequence", "tuning", "application", "sizing"].map((kind) => <option key={kind} value={kind}>{{ sequence: "Secuencia", tuning: "Sintonización", application: "Aplicación", sizing: "Dimensionamiento" }[kind]}</option>)}
              </select></td>
              <td><input value={item.record_id ?? ""} onChange={(event) => setPreconditions(preconditions.map((entry, position) => position === index ? { ...entry, record_id: event.target.value } : entry))} /></td>
              <td><button type="button" className="ghost" onClick={() => setPreconditions(preconditions.filter((_, position) => position !== index))}>Quitar</button></td>
            </tr>
          ))}</tbody>
        </table>
        <button type="button" className="ghost" onClick={() => setPreconditions([...preconditions, { kind: "project", record_id: project.project_id }])}>Añadir precondición</button>
        <p className="inline-hint">El protocolo ejecuta exclusivamente en modo virtual y sin energización.</p>
      </fieldset>
      <ActionRow>
        <button type="button" disabled={busy || !canWrite} onClick={create}>Crear</button>
        <button type="button" disabled={busy || !canWrite || !selected} onClick={save}>Guardar</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={duplicate}>Duplicar</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={() => status("en_revision")}>Revisión</button>
        <button type="button" className="ghost" disabled={busy || !canApprove || !selected} onClick={() => status("aprobado")}>Aprobar</button>
        <button type="button" disabled={busy || !selected} onClick={execute}>Ejecutar</button>
        <button type="button" className="ghost" disabled={busy || !run} onClick={buildReport}>Informe de cierre</button>
      </ActionRow>
      <div style={{ display: "grid", gridTemplateColumns: "260px 1fr", gap: 16 }}>
        <div>
          <h4>Protocolos</h4>
          <div className="empty-state" hidden={protocols.length > 0}>Sin protocolos.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {protocols.map((item) => <li key={item.record_id}><button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => void openProtocol(item.record_id)}>{item.record_id} · {item.status}</button></li>)}
          </ul>
          <h4>Casos</h4>
          <div className="empty-state" hidden={cases.length > 0}>Sin casos.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {cases.map((item, index) => <li key={item.case_id}><button type="button" className={index === caseIndex ? "tab active" : "tab"} style={{ width: "100%", textAlign: "left" }} onClick={() => setCaseIndex(index)}>{item.case_id} · {item.expected.metric}</button></li>)}
          </ul>
          <button type="button" className="ghost" onClick={addCase}>Añadir caso</button>
        </div>
        <div>
          {current ? (
            <fieldset className="form-section"><legend>Caso {current.case_id}</legend>
              <FieldGrid columns={4}>
                <TextField label="Identificador" value={current.case_id} onChange={(value) => updateCase((draft) => { draft.case_id = value; })} />
                <SelectField label="Escenario" value={current.scenario_ref.id} onChange={(value) => updateCase((draft) => { draft.scenario_ref = { ...draft.scenario_ref, id: value }; })} options={[{ value: "", label: "Sin escenario" }, ...scenarios.map((item: any) => ({ value: item.id, label: `${item.id} · r${item.revision}` }))]} />
                <TextField label="Revisión del escenario" value={current.scenario_ref.revision} onChange={(value) => updateCase((draft) => { draft.scenario_ref = { ...draft.scenario_ref, revision: value }; })} />
                <SelectField label="Modelo de simulación" value={simulation.model ?? "core_family"} onChange={(value) => updateSimulation({ model: value })} options={[{ value: "core_family", label: "Familia de controladores" }, { value: "first_order", label: "Primer orden" }]} />
                <ValueField label="Duración" value={String(simulation.duration_ms ?? "2000")} unit="ms" step="1" min="1" onChange={(value) => updateSimulation({ duration_ms: value.trim() === "" ? "" : Number(value) })} />
                <ValueField label="Período de muestreo" value={String(simulation.sample_period_ms ?? "10")} unit="ms" step="1" min="1" onChange={(value) => updateSimulation({ sample_period_ms: value.trim() === "" ? "" : Number(value) })} />
                {isCore ? (
                  <>
                    <TextField label="Familia" value={String(simulation.family ?? "dc")} onChange={(value) => updateSimulation({ family: value })} />
                    <TextField label="Variante" value={String(simulation.variant ?? "pmdc")} onChange={(value) => updateSimulation({ variant: value })} />
                  </>
                ) : (
                  <>
                    <ValueField label="Ganancia" value={String(simulation.gain ?? "1")} unit="1" onChange={(value) => updateSimulation({ gain: value })} />
                    <ValueField label="τ" value={String(simulation.tau_s ?? "0.5")} unit="s" onChange={(value) => updateSimulation({ tau_s: value })} />
                    <ValueField label="Salida inicial" value={String(simulation.initial_output ?? "0")} unit="1" onChange={(value) => updateSimulation({ initial_output: value })} />
                    <ValueField label="Ruido σ" value={String(simulation.noise_sigma ?? "0")} unit="1" onChange={(value) => updateSimulation({ noise_sigma: value })} />
                  </>
                )}
              </FieldGrid>
              <h4>Condición esperada y tolerancia</h4>
              <FieldGrid columns={4}>
                <SelectField label="Métrica" value={current.expected.metric} onChange={(value) => updateCase((draft) => { draft.expected = { ...draft.expected, metric: value }; })} options={metricOptions} />
                <TextField label="Valor esperado" value={current.expected.value} onChange={(value) => updateCase((draft) => { draft.expected = { ...draft.expected, value }; })} />
                <TextField label="Unidad" value={current.expected.unit} onChange={(value) => updateCase((draft) => { draft.expected = { ...draft.expected, unit: value }; })} />
                <TextField label="Tolerancia" value={current.expected.tolerance} onChange={(value) => updateCase((draft) => { draft.expected = { ...draft.expected, tolerance: value }; })} />
              </FieldGrid>
              <h4>Condiciones de aborto</h4>
              <table className="entity-table">
                <thead><tr><th>Cantidad</th><th>Operador</th><th>Valor</th><th /></tr></thead>
                <tbody>{current.abort_conditions.map((condition, index) => (
                  <tr key={index}>
                    <td><select value={condition.quantity ?? ""} onChange={(event) => updateCase((draft) => { draft.abort_conditions[index] = { ...draft.abort_conditions[index], quantity: event.target.value }; })}>
                      <option value="">—</option>{(isCore ? CORE_QUANTITIES : ["output"]).map((item) => <option key={item} value={item}>{item}</option>)}
                    </select></td>
                    <td><select value={condition.op} onChange={(event) => updateCase((draft) => { draft.abort_conditions[index] = { ...draft.abort_conditions[index], op: event.target.value }; })}>{OPERATORS.map((item) => <option key={item} value={item}>{item}</option>)}</select></td>
                    <td><input value={condition.value} onChange={(event) => updateCase((draft) => { draft.abort_conditions[index] = { ...draft.abort_conditions[index], value: event.target.value }; })} /></td>
                    <td><button type="button" className="ghost" disabled={current.abort_conditions.length <= 1} onClick={() => updateCase((draft) => { draft.abort_conditions.splice(index, 1); })}>Quitar</button></td>
                  </tr>
                ))}</tbody>
              </table>
              <button type="button" className="ghost" onClick={() => updateCase((draft) => { draft.abort_conditions.push({ quantity: isCore ? "speed_rpm" : "output", op: "gt", value: "1000" }); })}>Añadir aborto</button>
              <h4>Evidencia requerida</h4>
              <div className="tag-list">
                {[["trace", "Traza"], ["events", "Eventos"], ["alarms", "Alarmas"]].map(([item, label]) => (
                  <label key={item} className="field" style={{ flexDirection: "row", gap: 6, alignItems: "center" }}>
                    <input type="checkbox" checked={current.evidence_required.includes(item)} onChange={(event) => updateCase((draft) => {
                      draft.evidence_required = event.target.checked
                        ? [...draft.evidence_required, item]
                        : draft.evidence_required.filter((entry) => entry !== item);
                    })} /> {label}
                  </label>
                ))}
              </div>
              <h4>{isCore ? "Comandos del modelo" : "Entradas del modelo"}</h4>
              <table className="entity-table">
                <thead><tr><th>t (ms)</th>{isCore ? <><th>Comando</th><th>Referencia rpm</th></> : <th>Valor</th>}<th /></tr></thead>
                <tbody>
                  {isCore ? (simulation.commands ?? []).map((command: any, index: number) => (
                    <tr key={index}>
                      <td><input type="number" value={command.at_ms ?? ""} onChange={(event) => updateSimulation({ commands: simulation.commands.map((entry: any, position: number) => position === index ? { ...entry, at_ms: event.target.value === "" ? "" : Number(event.target.value) } : entry) })} /></td>
                      <td><select value={command.type ?? "enable"} onChange={(event) => updateSimulation({ commands: simulation.commands.map((entry: any, position: number) => position === index ? { ...entry, type: event.target.value } : entry) })}>{["enable", "start", "stop", "disable", "reset"].map((item) => <option key={item} value={item}>{item}</option>)}</select></td>
                      <td><input type="number" value={command.reference_rpm ?? ""} onChange={(event) => updateSimulation({ commands: simulation.commands.map((entry: any, position: number) => position === index ? { ...entry, reference_rpm: event.target.value === "" ? "" : Number(event.target.value) } : entry) })} /></td>
                      <td><button type="button" className="ghost" onClick={() => updateSimulation({ commands: simulation.commands.filter((_: any, position: number) => position !== index) })}>Quitar</button></td>
                    </tr>
                  )) : (simulation.inputs ?? []).map((input: any, index: number) => (
                    <tr key={index}>
                      <td><input type="number" value={input.at_ms ?? ""} onChange={(event) => updateSimulation({ inputs: simulation.inputs.map((entry: any, position: number) => position === index ? { ...entry, at_ms: event.target.value === "" ? "" : Number(event.target.value) } : entry) })} /></td>
                      <td><input type="number" value={input.value ?? 0} onChange={(event) => updateSimulation({ inputs: simulation.inputs.map((entry: any, position: number) => position === index ? { ...entry, value: event.target.value } : entry) })} /></td>
                      <td><button type="button" className="ghost" onClick={() => updateSimulation({ inputs: simulation.inputs.filter((_: any, position: number) => position !== index) })}>Quitar</button></td>
                    </tr>
                  ))}
                </tbody>
              </table>
              <button type="button" className="ghost" onClick={() => updateSimulation(isCore
                ? { commands: [...(simulation.commands ?? []), { at_ms: 100, type: "start", reference_rpm: 200 }] }
                : { inputs: [...(simulation.inputs ?? []), { at_ms: 0, value: "1" }] })}>
                {isCore ? "Añadir comando" : "Añadir entrada"}
              </button>
              <h4>Fallas inyectadas (solo simulación)</h4>
              <table className="entity-table">
                <thead><tr><th>t (ms)</th><th>Falla</th><th>Activa</th>{isCore ? null : <th>Sesgo</th>}<th /></tr></thead>
                <tbody>{(simulation.faults ?? []).map((fault: any, index: number) => (
                  <tr key={index}>
                    <td><input type="number" value={fault.at_ms ?? ""} onChange={(event) => updateSimulation({ faults: simulation.faults.map((entry: any, position: number) => position === index ? { ...entry, at_ms: event.target.value === "" ? "" : Number(event.target.value) } : entry) })} /></td>
                    <td><select value={fault.fault} onChange={(event) => updateSimulation({ faults: simulation.faults.map((entry: any, position: number) => position === index ? { ...entry, fault: event.target.value } : entry) })}>
                      {(isCore ? ["bus_undervoltage", "bus_overvoltage", "motor_overtemperature", "phase_loss", "encoder_loss"] : ["sensor_loss", "actuator_loss", "output_bias"]).map((item) => <option key={item} value={item}>{item}</option>)}
                    </select></td>
                    <td><input type="checkbox" checked={fault.active !== false} onChange={(event) => updateSimulation({ faults: simulation.faults.map((entry: any, position: number) => position === index ? { ...entry, active: event.target.checked } : entry) })} /></td>
                    {isCore ? null : <td><input type="number" value={fault.bias ?? 0} onChange={(event) => updateSimulation({ faults: simulation.faults.map((entry: any, position: number) => position === index ? { ...entry, bias: event.target.value } : entry) })} /></td>}
                    <td><button type="button" className="ghost" onClick={() => updateSimulation({ faults: simulation.faults.filter((_: any, position: number) => position !== index) })}>Quitar</button></td>
                  </tr>
                ))}</tbody>
              </table>
              <button type="button" className="ghost" onClick={() => updateSimulation({ faults: [...(simulation.faults ?? []), { at_ms: 500, fault: isCore ? "bus_undervoltage" : "output_bias", active: true, bias: "1" }] })}>Añadir falla</button>
              <ActionRow><button type="button" className="ghost" disabled={cases.length <= 1} onClick={() => { setCases(cases.filter((_, position) => position !== caseIndex)); setCaseIndex(Math.max(0, caseIndex - 1)); }}>Eliminar caso</button></ActionRow>
            </fieldset>
          ) : <p className="muted">Añada un caso para configurarlo.</p>}
          {run ? (
            <>
              <h4>Resultados</h4>
              <p className="muted">run {run.run_id} · semilla {run.seed} · cobertura {run.coverage?.pass}/{run.coverage?.total}</p>
              <table>
                <thead><tr><th>Caso</th><th>Estado</th><th>Observado</th><th>Esperado</th><th>Desviación</th><th>Evidencia</th></tr></thead>
                <tbody>{run.results.map((item: any) => (
                  <tr key={item.case_id}>
                    <td>{item.case_id}</td><td>{item.status}</td>
                    <td>{item.observed?.value ?? "—"}</td><td>{item.expected?.value} ± {item.expected?.tolerance}</td>
                    <td>{item.deviation ?? "—"}</td><td className="mono">{item.evidence?.sha256?.slice(0, 16) ?? "—"}…</td>
                  </tr>
                ))}</tbody>
              </table>
              {report ? <Banner tone="good" title="Informe de cierre generado" detail={`${report.report.report_id} · ${report.report.content_hash}`} /> : null}
            </>
          ) : null}
        </div>
      </div>
    </section>
  );
}
