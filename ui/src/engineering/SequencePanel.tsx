import { useEffect, useMemo, useRef, useState } from "react";
import { parseFiniteInput } from "../format";
import { api } from "../api";
import { Badge, Banner } from "../components";
import { ActionRow, FieldGrid, SelectField, TextField, ValueField } from "./fields";
import "./engineering.css";

type Project = { project_id: string; revision: number; document?: Record<string, any> };
type Step = { step_id: string; name: string; initial: boolean; actions: Array<Record<string, any>>; position: { x: number; y: number } };
type Transition = { transition_id: string; source_step_ids: string[]; target_step_ids: string[]; condition: { expression_ref: string; expression: Record<string, any> } };
type InterfaceInput = { name: string; type: string; unit: string; source_ref: string };
type InterfaceOutput = { name: string; command_ref: string; type: string };

const QUALIFIERS = ["N", "S", "R", "P", "D", "SD", "DS", "SL"];
const OPERATORS: Array<{ value: string; label: string }> = [
  { value: "eq", label: "igual a" }, { value: "ne", label: "distinto de" },
  { value: "lt", label: "menor que" }, { value: "le", label: "menor o igual" },
  { value: "gt", label: "mayor que" }, { value: "ge", label: "mayor o igual" },
];
const TIMING_DEFAULT = { scan_period_ms: "1", time_base_ms: "1", watchdog_ms: "1000" };

const initialSteps = (): Step[] => [
  { step_id: "s0", name: "Inicio", initial: true, actions: [{ qualifier: "N", action_ref: "cmd-run", duration_ms: null }], position: { x: 80, y: 90 } },
  { step_id: "s1", name: "Marcha", initial: false, actions: [{ qualifier: "S", action_ref: "cmd-run", duration_ms: null }], position: { x: 300, y: 90 } },
];

const initialTransitions = (): Transition[] => [
  { transition_id: "t0", source_step_ids: ["s0"], target_step_ids: ["s1"], condition: { expression_ref: "e0", expression: { op: "eq", left: { var: "start" }, right: { const: true } } } },
  { transition_id: "t1", source_step_ids: ["s1"], target_step_ids: ["s0"], condition: { expression_ref: "e1", expression: { op: "not", arg: { op: "eq", left: { var: "start" }, right: { const: true } } } } },
];

export function SequencePanel({ project, role = "technician" }: { project: Project; role?: string }) {
  const [sequenceId, setSequenceId] = useState(`seq-${project.project_id}`);
  const [steps, setSteps] = useState<Step[]>(initialSteps);
  const [transitions, setTransitions] = useState<Transition[]>(initialTransitions);
  const [inputs, setInputs] = useState<InterfaceInput[]>([{ name: "start", type: "bool", unit: "1", source_ref: "B16:start" }]);
  const [outputs, setOutputs] = useState<InterfaceOutput[]>([{ name: "run", command_ref: "cmd-run", type: "bool" }]);
  const [internalVars, setInternalVars] = useState<Array<{ name: string; type: string }>>([]);
  const [timing, setTiming] = useState(TIMING_DEFAULT);
  const [firingPolicy, setFiringPolicy] = useState("deterministic_single_scan");
  const [maxTransitions, setMaxTransitions] = useState("1");
  const [selected, setSelected] = useState<Record<string, any> | null>(null);
  const [sequences, setSequences] = useState<Array<Record<string, any>>>([]);
  const [stepIndex, setStepIndex] = useState(0);
  const [source, setSource] = useState("s0");
  const [target, setTarget] = useState("s1");
  const [conditionKind, setConditionKind] = useState("comparison");
  const [conditionVar, setConditionVar] = useState("start");
  const [conditionOp, setConditionOp] = useState("eq");
  const [conditionType, setConditionType] = useState("bool");
  const [conditionValue, setConditionValue] = useState("true");
  const [timerStep, setTimerStep] = useState("s0");
  const [timerMs, setTimerMs] = useState("1000");
  const [dragging, setDragging] = useState<string | null>(null);
  const [runId, setRunId] = useState("");
  const [now, setNow] = useState(0);
  const [inputStart, setInputStart] = useState(false);
  const [active, setActive] = useState<string[]>([]);
  const [outputsState, setOutputsState] = useState<Record<string, boolean>>({});
  const [b18, setB18] = useState<Record<string, any> | null>(null);
  const [l2RunId, setL2RunId] = useState("");
  const [l2Snapshot, setL2Snapshot] = useState<Record<string, any> | null>(null);
  const [l2History, setL2History] = useState<Array<Record<string, any>>>([]);
  const [l2Inputs, setL2Inputs] = useState<Record<string, boolean | string>>({});
  const [executions, setExecutions] = useState<Array<Record<string, any>>>([]);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);
  const svg = useRef<SVGSVGElement | null>(null);
  const canWrite = role === "technician" || role === "admin";
  const canApprove = role === "admin";

  const variables = useMemo(() => [
    ...inputs.map((item) => ({ value: item.name, label: `${item.name} (${item.type})` })),
    ...internalVars.map((item) => ({ value: item.name, label: `${item.name} (${item.type})` })),
  ], [inputs, internalVars]);

  useEffect(() => {
    setL2Inputs((current) => Object.fromEntries(inputs.map((item) => [
      item.name,
      current[item.name] ?? (item.type === "bool" ? false : "0"),
    ])));
  }, [inputs]);

  const load = async () => {
    try {
      const [sequenceRows, executionRows] = await Promise.all([
        api.engineeringSequences(project.project_id) as Promise<Array<Record<string, any>>>,
        api.engineeringSequenceExecutions(undefined, 30) as Promise<Array<Record<string, any>>>,
      ]);
      setSequences(sequenceRows);
      setExecutions(executionRows);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "No fue posible listar secuencias"); }
  };

  useEffect(() => {
    void load();
    setSequenceId(`seq-${project.project_id}`);
    setSelected(null); setMessage(""); setError("");
    setL2RunId(""); setL2Snapshot(null); setL2History([]);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [project.project_id]);

  const validateConfiguration = (): string => {
    const scan = parseFiniteInput(timing.scan_period_ms, { min: 1 });
    const base = parseFiniteInput(timing.time_base_ms, { min: 1 });
    const watchdog = parseFiniteInput(timing.watchdog_ms, { min: 1 });
    const maximum = parseFiniteInput(maxTransitions, { min: 1 });
    if (scan === null || !Number.isInteger(scan)) return "El período de scan debe ser un entero positivo.";
    if (base === null || !Number.isInteger(base)) return "La base de tiempo debe ser un entero positivo.";
    if (watchdog === null || !Number.isInteger(watchdog)) return "El watchdog debe ser un entero positivo.";
    if (maximum === null || !Number.isInteger(maximum)) return "El máximo de transiciones debe ser un entero positivo.";
    return "";
  };

  const payload = () => ({
    sequence: {
      sequence_id: sequenceId, project_id: project.project_id,
      installation_id: project.document?.installations?.[0]?.installation_id ?? "",
      language: "sfc", profile: "controlcore.sfc/1",
      standard_ref: "IEC 61131-3 SFC; IEC 60848 GRAFCET", status: "borrador",
    },
    interface: {
      inputs, outputs, internal_vars: internalVars, io_mapping: [],
      axis_refs: (project.document?.assets ?? []).flatMap((asset: any) => (asset.axis_ids ?? []).map((axis: string) => ({ axis_id: axis, source_ref: `B39:${axis}` }))),
    },
    steps, transitions, branches: [],
    timing: {
      scan_period_ms: Number(timing.scan_period_ms), time_base_ms: Number(timing.time_base_ms), watchdog_ms: Number(timing.watchdog_ms),
    },
    semantics: { firing_policy: firingPolicy, max_transitions_per_scan: Number(maxTransitions) },
  });

  const mutate = async (operation: () => Promise<unknown>, success: string) => {
    setBusy(true); setError(""); setMessage("");
    try { await operation(); if (success) setMessage(success); await load(); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "Operación rechazada"); }
    finally { setBusy(false); }
  };

  const create = () => {
    const issue = validateConfiguration();
    if (issue) { setError(issue); return; }
    void mutate(async () => {
      const created = await api.engineeringSequenceCreate(payload()) as Record<string, any>;
      setSelected(created);
    }, `Secuencia ${sequenceId} creada.`);
  };

  const save = () => {
    if (!selected?.document) { setError("Cree o abra una secuencia primero."); return; }
    const issue = validateConfiguration();
    if (issue) { setError(issue); return; }
    const next = payload();
    const document = {
      ...structuredClone(selected.document),
      sequence: { ...selected.document.sequence, ...next.sequence },
      interface: next.interface, steps: next.steps, transitions: next.transitions,
      timing: next.timing, semantics: next.semantics,
    };
    void mutate(async () => setSelected(await api.engineeringSequenceSave(selected.record_id, document, selected.revision) as Record<string, any>), "Secuencia guardada.");
  };

  const openSequence = async (id: string) => {
    setBusy(true); setError(""); setMessage("");
    try {
      const record = await api.engineeringSequenceGet(id) as Record<string, any>;
      const doc = record.document ?? {};
      setSelected(record);
      setSequenceId(record.record_id);
      setSteps((doc.steps ?? []).map((step: any) => ({ ...step, position: step.position ?? { x: 80, y: 60 } })));
      setTransitions(doc.transitions ?? []);
      setInputs(doc.interface?.inputs ?? []);
      setOutputs(doc.interface?.outputs ?? []);
      setInternalVars(doc.interface?.internal_vars ?? []);
      setTiming({
        scan_period_ms: String(doc.timing?.scan_period_ms ?? "1"),
        time_base_ms: String(doc.timing?.time_base_ms ?? "1"),
        watchdog_ms: String(doc.timing?.watchdog_ms ?? "1000"),
      });
      setFiringPolicy(doc.semantics?.firing_policy ?? "deterministic_single_scan");
      setMaxTransitions(String(doc.semantics?.max_transitions_per_scan ?? 1));
      setStepIndex(0);
      setMessage(`Secuencia ${id} cargada.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Secuencia no disponible"); }
    finally { setBusy(false); }
  };

  const duplicate = () => {
    setSequenceId(`${selected?.record_id ?? sequenceId}-copy-${String(Date.now()).slice(-4)}`);
    setSelected(null);
    setMessage("Copia preparada; pulse Crear para guardarla.");
  };

  const changeStatus = (status: string) => {
    if (!selected) return;
    void mutate(async () => setSelected(await api.engineeringSequenceStatus(selected.record_id, status) as Record<string, any>), `Estado ${status}.`);
  };

  const compile = () => {
    if (!selected) return;
    void mutate(async () => {
      const result = await api.engineeringSequenceCompile(selected.record_id) as Record<string, any>;
      setMessage(`Compilado ${String(result.compiled.sha256).slice(0, 18)}…`);
    }, "");
  };

  const start = () => {
    if (!selected) { setError("Seleccione una secuencia aprobada."); return; }
    void mutate(async () => {
      const started = await api.engineeringSequenceStart(selected.record_id) as Record<string, any>;
      setRunId(started.run_id); setNow(0); setActive(started.active_steps); setOutputsState({}); setB18(null);
    }, "Runtime iniciado.");
  };

  const scan = async () => {
    if (!runId) { setError("Inicie el runtime."); return; }
    setBusy(true); setError("");
    try {
      const result = await api.engineeringSequenceScan(runId, { start: { value: inputStart, valid: true } }, now) as Record<string, any>;
      setActive(result.active_steps ?? []); setOutputsState(result.outputs ?? {}); setNow(now + 1);
      setB18(result.b18 ?? null);
      if (result.status === "seguro") setMessage(`Estado seguro: ${result.reason}.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Scan rechazado"); }
    finally { setBusy(false); }
  };

  const stop = () => void mutate(async () => {
    if (runId) {
      const result = await api.engineeringSequenceStop(runId) as Record<string, any>;
      setB18(result.b18 ?? null);
    }
    setActive([]); setOutputsState({}); setRunId("");
  }, "Runtime detenido.");

  const l2Payload = () => Object.fromEntries(
    Object.entries(l2Inputs).map(([name, value]) => {
      const input = inputs.find((item) => item.name === name);
      if (input?.type === "bool") return [name, { value: Boolean(value), valid: true }];
      const numeric = Number(value);
      return [name, Number.isFinite(numeric) ? { value: numeric, valid: true } : { value: null, valid: false }];
    }),
  );

  const startL2 = () => {
    if (!selected) { setError("Seleccione una secuencia aprobada y compilada."); return; }
    if (runId) { setError("Detenga el runtime L3 antes de iniciar L2."); return; }
    setBusy(true); setError(""); setMessage("");
    try {
      void api.engineeringSequenceL2Start(selected.record_id).then((result) => {
        setL2RunId(result.run_id);
        setL2Snapshot(result.snapshot);
        setL2History([]);
        setMessage(`Runtime L2 iniciado: ${result.run_id}.`);
      }).catch((failure) => setError(failure instanceof Error ? failure.message : "Inicio L2 rechazado"))
        .finally(() => setBusy(false));
    } catch (failure) {
      setError(failure instanceof Error ? failure.message : "Inicio L2 rechazado");
      setBusy(false);
    }
  };

  const advanceL2 = async (milliseconds: number) => {
    if (!l2RunId) { setError("Inicie el runtime L2."); return; }
    setBusy(true); setError(""); setMessage("");
    try {
      const result = await api.engineeringSequenceL2Advance(l2RunId, milliseconds, l2Payload()) as Record<string, any>;
      setL2Snapshot(result.snapshot);
      const history = await api.engineeringSequenceL2History(l2RunId) as Record<string, any>;
      setL2History(history.history ?? []);
      if (result.snapshot?.status_text === "seguro") {
        setMessage(`Runtime L2 en estado seguro: ${result.snapshot.safe_reason}.`);
      }
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Avance L2 rechazado"); }
    finally { setBusy(false); }
  };

  const stopL2 = async (abort: boolean) => {
    if (!l2RunId) return;
    setBusy(true); setError(""); setMessage("");
    try {
      const result = abort
        ? await api.engineeringSequenceL2Abort(l2RunId) as Record<string, any>
        : await api.engineeringSequenceL2Stop(l2RunId) as Record<string, any>;
      setL2Snapshot(result.snapshot ?? null);
      setL2History(result.snapshot ? [] : l2History);
      setMessage(abort ? "Runtime L2 abortado." : "Runtime L2 detenido.");
      setL2RunId("");
      await load();
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Detención L2 rechazada"); }
    finally { setBusy(false); }
  };

  const addStep = () => {
    const index = steps.length;
    setSteps([...steps, {
      step_id: `s${index}`, name: `Etapa ${index}`, initial: false,
      actions: [{ qualifier: "N", action_ref: outputs[0]?.command_ref ?? "cmd-run", duration_ms: null }],
      position: { x: 80 + (index % 5) * 115, y: 60 + Math.floor(index / 5) * 100 },
    }]);
    setStepIndex(index);
  };

  const removeStep = (index: number) => {
    if (steps.length <= 1) return;
    const removed = steps[index].step_id;
    const next = steps.filter((_, position) => position !== index);
    setSteps(next);
    setTransitions(transitions.filter((transition) => !transition.source_step_ids.includes(removed) && !transition.target_step_ids.includes(removed)));
    setStepIndex(Math.max(0, index - 1));
  };

  const updateStep = (patch: Partial<Step>) => {
    setSteps(steps.map((step, index) => index === stepIndex ? { ...step, ...patch } : step));
  };

  const setInitial = (index: number) => {
    setSteps(steps.map((step, position) => ({ ...step, initial: position === index })));
  };

  const addTransition = () => {
    if (conditionKind === "timer" && parseFiniteInput(timerMs, { min: 0 }) === null) {
      setError("El tiempo del temporizador debe ser un número finito no negativo.");
      return;
    }
    const expression = conditionKind === "timer"
      ? { op: "timer", step_id: timerStep, ms: parseFiniteInput(timerMs, { min: 0 }) }
      : { op: conditionOp, left: { var: conditionVar }, right: { const: parseValue(conditionValue, conditionType) } };
    const transition: Transition = {
      transition_id: `t${transitions.length}`,
      source_step_ids: [source], target_step_ids: [target],
      condition: { expression_ref: `e${transitions.length}`, expression },
    };
    setTransitions([...transitions, transition]);
  };

  const parseValue = (raw: string, type: string) => {
    if (type === "bool") return raw === "true";
    if (type === "number") return Number(raw);
    return raw;
  };

  const move = (event: React.PointerEvent<SVGSVGElement>) => {
    if (!dragging || !svg.current) return;
    const box = svg.current.getBoundingClientRect();
    const x = Math.max(50, Math.min(590, ((event.clientX - box.left) / box.width) * 640));
    const y = Math.max(40, Math.min(320, ((event.clientY - box.top) / box.height) * 360));
    setSteps((current) => current.map((step) => step.step_id === dragging ? { ...step, position: { x, y } } : step));
  };

  const center = (stepId: string) => {
    const step = steps.find((item) => item.step_id === stepId);
    return { x: (step?.position.x ?? 60), y: (step?.position.y ?? 60) };
  };

  const selectedStep = steps[stepIndex];

  return (
    <section className="panel" aria-label="Secuencias SFC GRAFCET" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Secuencias SFC/GRAFCET</h3><p className="muted">Editor gráfico · etapas, acciones, condiciones · compilación · runtime determinista</p></div>
        {selected ? <Badge tone={selected.status === "aprobado" ? "good" : "neutral"}>{selected.status}</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Secuencias" detail={error} /> : null}
      {message ? <Banner tone="good" title="Secuencias" detail={message} /> : null}
      <FieldGrid columns={4}>
        <TextField label="Identificador" value={sequenceId} onChange={setSequenceId} />
        <ValueField label="Período de scan" value={timing.scan_period_ms} unit="ms" step="1" min="1" onChange={(value) => setTiming({ ...timing, scan_period_ms: value })} />
        <ValueField label="Base de tiempo" value={timing.time_base_ms} unit="ms" step="1" min="1" onChange={(value) => setTiming({ ...timing, time_base_ms: value })} />
        <ValueField label="Watchdog" value={timing.watchdog_ms} unit="ms" step="1" min="1" onChange={(value) => setTiming({ ...timing, watchdog_ms: value })} />
        <SelectField label="Política de disparo" value={firingPolicy} onChange={setFiringPolicy} options={[{ value: "deterministic_single_scan", label: "deterministic_single_scan" }, { value: "deterministic_multi_scan", label: "deterministic_multi_scan" }]} />
        <ValueField label="Máx. transiciones por scan" value={maxTransitions} unit="1" step="1" min="1" onChange={setMaxTransitions} />
      </FieldGrid>
      <ActionRow>
        <button type="button" disabled={busy || !canWrite} onClick={create}>Crear</button>
        <button type="button" disabled={busy || !canWrite || !selected} onClick={save}>Guardar</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={duplicate}>Duplicar</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={() => changeStatus("en_revision")}>Revisión</button>
        <button type="button" className="ghost" disabled={busy || !canApprove || !selected} onClick={() => changeStatus("aprobado")}>Aprobar</button>
        <button type="button" className="ghost" disabled={busy || !selected} onClick={compile}>Compilar</button>
      </ActionRow>
      <fieldset className="form-section" aria-label="Interfaz de la secuencia"><legend>Interfaz de entradas y salidas</legend>
        <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 12 }}>
          <div>
            <h4>Entradas</h4>
            <table className="entity-table">
              <thead><tr><th>Nombre</th><th>Tipo</th><th>Unidad</th><th>Fuente</th><th /></tr></thead>
              <tbody>{inputs.map((item, index) => (
                <tr key={index}>
                  <td><input value={item.name} onChange={(event) => setInputs(inputs.map((entry, position) => position === index ? { ...entry, name: event.target.value } : entry))} /></td>
                  <td><select value={item.type} onChange={(event) => setInputs(inputs.map((entry, position) => position === index ? { ...entry, type: event.target.value } : entry))}><option value="bool">bool</option><option value="number">number</option></select></td>
                  <td><input value={item.unit} onChange={(event) => setInputs(inputs.map((entry, position) => position === index ? { ...entry, unit: event.target.value } : entry))} /></td>
                  <td><input value={item.source_ref} onChange={(event) => setInputs(inputs.map((entry, position) => position === index ? { ...entry, source_ref: event.target.value } : entry))} /></td>
                  <td><button type="button" className="ghost" onClick={() => setInputs(inputs.filter((_, position) => position !== index))}>Quitar</button></td>
                </tr>
              ))}</tbody>
            </table>
            <button type="button" className="ghost" onClick={() => setInputs([...inputs, { name: `input${inputs.length + 1}`, type: "bool", unit: "1", source_ref: "B16:signal" }])}>Añadir entrada</button>
          </div>
          <div>
            <h4>Salidas</h4>
            <table className="entity-table">
              <thead><tr><th>Nombre</th><th>Comando</th><th /></tr></thead>
              <tbody>{outputs.map((item, index) => (
                <tr key={index}>
                  <td><input value={item.name} onChange={(event) => setOutputs(outputs.map((entry, position) => position === index ? { ...entry, name: event.target.value } : entry))} /></td>
                  <td><input value={item.command_ref} onChange={(event) => setOutputs(outputs.map((entry, position) => position === index ? { ...entry, command_ref: event.target.value } : entry))} /></td>
                  <td><button type="button" className="ghost" onClick={() => setOutputs(outputs.filter((_, position) => position !== index))}>Quitar</button></td>
                </tr>
              ))}</tbody>
            </table>
            <button type="button" className="ghost" onClick={() => setOutputs([...outputs, { name: `output${outputs.length + 1}`, command_ref: `cmd-${outputs.length + 1}`, type: "bool" }])}>Añadir salida</button>
            <h4>Variables internas</h4>
            <table className="entity-table">
              <thead><tr><th>Nombre</th><th>Tipo</th><th /></tr></thead>
              <tbody>{internalVars.map((item, index) => (
                <tr key={index}>
                  <td><input value={item.name} onChange={(event) => setInternalVars(internalVars.map((entry, position) => position === index ? { ...entry, name: event.target.value } : entry))} /></td>
                  <td><select value={item.type} onChange={(event) => setInternalVars(internalVars.map((entry, position) => position === index ? { ...entry, type: event.target.value } : entry))}><option value="bool">bool</option><option value="number">number</option></select></td>
                  <td><button type="button" className="ghost" onClick={() => setInternalVars(internalVars.filter((_, position) => position !== index))}>Quitar</button></td>
                </tr>
              ))}</tbody>
            </table>
            <button type="button" className="ghost" onClick={() => setInternalVars([...internalVars, { name: `var${internalVars.length + 1}`, type: "bool" }])}>Añadir variable</button>
          </div>
        </div>
      </fieldset>
      <div style={{ display: "grid", gridTemplateColumns: "300px 1fr", gap: 12 }}>
        <div>
          <h4>Etapas</h4>
          <div className="empty-state" hidden={steps.length > 0}>Sin etapas.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {steps.map((step, index) => (
              <li key={step.step_id}><button type="button" className={index === stepIndex ? "tab active" : "tab"} style={{ width: "100%", textAlign: "left" }} onClick={() => setStepIndex(index)}>
                {step.step_id} · {step.name}{step.initial ? " · inicial" : ""}
              </button></li>
            ))}
          </ul>
          <button type="button" className="ghost" onClick={addStep}>Nueva etapa</button>
          {selectedStep ? (
            <fieldset className="form-section"><legend>Etapa {selectedStep.step_id}</legend>
              <FieldGrid columns={1}>
                <TextField label="Identificador" value={selectedStep.step_id} onChange={(value) => updateStep({ step_id: value })} />
                <TextField label="Nombre" value={selectedStep.name} onChange={(value) => updateStep({ name: value })} />
                <label className="field"><span>Etapa inicial</span><input type="checkbox" checked={selectedStep.initial} onChange={() => setInitial(stepIndex)} /></label>
              </FieldGrid>
              <h4>Acciones</h4>
              <table className="entity-table">
                <thead><tr><th>Calificador</th><th>Comando</th><th>Duración</th><th /></tr></thead>
                <tbody>
                  {selectedStep.actions.map((action, actionIndex) => (
                    <tr key={actionIndex}>
                      <td><select value={action.qualifier} onChange={(event) => updateStep({ actions: selectedStep.actions.map((entry, position) => position === actionIndex ? { ...entry, qualifier: event.target.value } : entry) })}>{QUALIFIERS.map((item) => <option key={item} value={item}>{item}</option>)}</select></td>
                      <td><select value={action.action_ref} onChange={(event) => updateStep({ actions: selectedStep.actions.map((entry, position) => position === actionIndex ? { ...entry, action_ref: event.target.value } : entry) })}>{outputs.map((item) => <option key={item.command_ref} value={item.command_ref}>{item.name} ({item.command_ref})</option>)}</select></td>
                      <td><input type="number" value={action.duration_ms ?? ""} placeholder="—" onChange={(event) => updateStep({ actions: selectedStep.actions.map((entry, position) => position === actionIndex ? { ...entry, duration_ms: event.target.value === "" ? null : Number(event.target.value) } : entry) })} /></td>
                      <td><button type="button" className="ghost" onClick={() => updateStep({ actions: selectedStep.actions.filter((_, position) => position !== actionIndex) })}>Quitar</button></td>
                    </tr>
                  ))}
                </tbody>
              </table>
              <ActionRow>
                <button type="button" className="ghost" onClick={() => updateStep({ actions: [...selectedStep.actions, { qualifier: "N", action_ref: outputs[0]?.command_ref ?? "cmd-run", duration_ms: null }] })}>Añadir acción</button>
                <button type="button" className="ghost" disabled={steps.length <= 1} onClick={() => removeStep(stepIndex)}>Eliminar etapa</button>
              </ActionRow>
            </fieldset>
          ) : null}
        </div>
        <div>
          <svg ref={svg} viewBox="0 0 640 360" style={{ width: "100%", height: 360, background: "#0f1720", borderRadius: 8 }}
            onPointerMove={move} onPointerUp={() => setDragging(null)} onPointerLeave={() => setDragging(null)}>
            {transitions.map((transition) => {
              const from = center(transition.source_step_ids[0]);
              const to = center(transition.target_step_ids[0]);
              return <g key={transition.transition_id}>
                <line x1={from.x} y1={from.y + 22} x2={to.x} y2={to.y - 22} stroke="#78a6c8" strokeWidth={2} markerEnd="url(#arrow)" />
                <text x={(from.x + to.x) / 2} y={(from.y + to.y) / 2 - 6} fill="#9fb6c8" fontSize={10}>{transition.transition_id}:{transition.condition.expression_ref}</text>
              </g>;
            })}
            <defs><marker id="arrow" markerWidth="8" markerHeight="8" refX="6" refY="3" orient="auto"><path d="M0,0 L6,3 L0,6 z" fill="#78a6c8" /></marker></defs>
            {steps.map((step, index) => (
              <g key={step.step_id} onPointerDown={() => { setDragging(step.step_id); setStepIndex(index); }} style={{ cursor: "grab" }}>
                <rect x={step.position.x - 50} y={step.position.y - 22} width={100} height={44} rx={6}
                  fill={active.includes(step.step_id) ? "#1f5d3f" : step.initial ? "#324a5e" : "#263441"} stroke={active.includes(step.step_id) ? "#5ee09a" : index === stepIndex ? "#e0b35e" : "#78a6c8"} strokeWidth={2} />
                <text x={step.position.x} y={step.position.y - 2} textAnchor="middle" fill="#e8f0f6" fontSize={12}>{step.step_id}</text>
                <text x={step.position.x} y={step.position.y + 13} textAnchor="middle" fill="#9fb6c8" fontSize={9}>{step.name}</text>
              </g>
            ))}
          </svg>
          <fieldset className="form-section"><legend>Transiciones</legend>
            <FieldGrid columns={4}>
              <SelectField label="Origen" value={source} onChange={setSource} options={steps.map((step) => ({ value: step.step_id, label: step.step_id }))} />
              <SelectField label="Destino" value={target} onChange={setTarget} options={steps.map((step) => ({ value: step.step_id, label: step.step_id }))} />
              <SelectField label="Tipo de condición" value={conditionKind} onChange={setConditionKind} options={[{ value: "comparison", label: "Comparación" }, { value: "timer", label: "Temporizador" }]} />
              {conditionKind === "timer" ? (
                <>
                  <SelectField label="Etapa temporizada" value={timerStep} onChange={setTimerStep} options={steps.map((step) => ({ value: step.step_id, label: step.step_id }))} />
                  <ValueField label="Tiempo" value={timerMs} unit="ms" step="1" min="0" onChange={setTimerMs} />
                </>
              ) : (
                <>
                  <SelectField label="Variable" value={conditionVar} onChange={setConditionVar} options={variables.length ? variables : [{ value: "start", label: "start" }]} />
                  <SelectField label="Operador" value={conditionOp} onChange={setConditionOp} options={OPERATORS} />
                  <SelectField label="Tipo de valor" value={conditionType} onChange={setConditionType} options={[{ value: "bool", label: "Booleano" }, { value: "number", label: "Numérico" }, { value: "string", label: "Texto" }]} />
                  {conditionType === "bool" ? (
                    <SelectField label="Valor" value={conditionValue} onChange={setConditionValue} options={[{ value: "true", label: "true" }, { value: "false", label: "false" }]} />
                  ) : (
                    <TextField label="Valor" value={conditionValue} onChange={setConditionValue} />
                  )}
                </>
              )}
            </FieldGrid>
            <ActionRow><button type="button" className="ghost" onClick={addTransition}>Añadir transición</button></ActionRow>
            <table className="entity-table">
              <thead><tr><th>ID</th><th>Origen → destino</th><th>Condición</th><th /></tr></thead>
              <tbody>{transitions.map((transition, index) => (
                <tr key={transition.transition_id}>
                  <td>{transition.transition_id}</td>
                  <td>{transition.source_step_ids.join(",")} → {transition.target_step_ids.join(",")}</td>
                  <td className="mono">{transition.condition.expression_ref} · {transition.condition.expression.op}</td>
                  <td><button type="button" className="ghost" onClick={() => setTransitions(transitions.filter((_, position) => position !== index))}>Quitar</button></td>
                </tr>
              ))}</tbody>
            </table>
          </fieldset>
          <ActionRow>
            <button type="button" disabled={busy || !selected || Boolean(l2RunId)} onClick={start}>Iniciar runtime</button>
            <button type="button" disabled={busy || !runId} onClick={() => void scan()}>Scan</button>
            <button type="button" className="ghost" disabled={busy || !runId} onClick={stop}>Detener</button>
            <label className="field"><span>Entrada start</span><input type="checkbox" checked={inputStart} onChange={(event) => setInputStart(event.target.checked)} /></label>
            <span className="muted">t={now} ms · activas: {active.join(", ") || "—"} · salidas: {Object.entries(outputsState).filter(([, value]) => value).map(([key]) => key).join(", ") || "—"}</span>
          </ActionRow>
          {b18 ? <Banner tone="info" title="Eventos seguros" detail={`correlación ${b18.correlation ?? "—"} · alarmas ${(b18.alarms ?? []).join(", ") || "ninguna"} · resueltas ${(b18.resolved ?? []).join(", ") || "ninguna"}`} /> : null}
          <fieldset className="form-section" aria-label="Runtime SFC L2 nativo">
            <legend>Runtime SFC L2 nativo (C++20)</legend>
            <p className="muted">Mismo artefacto compilado; intérprete fijo en el ciclo L2. L2 y L3 no pueden ejecutarse simultáneamente.</p>
            <table className="entity-table">
              <thead><tr><th>Entrada</th><th>Tipo</th><th>Valor</th></tr></thead>
              <tbody>
                {inputs.map((item) => (
                  <tr key={item.name}>
                    <td>{item.name}</td>
                    <td>{item.type}</td>
                    <td>{item.type === "bool" ? (
                      <input type="checkbox" checked={Boolean(l2Inputs[item.name])} onChange={(event) => setL2Inputs({ ...l2Inputs, [item.name]: event.target.checked })} />
                    ) : (
                      <input type="number" value={String(l2Inputs[item.name] ?? "0")} onChange={(event) => setL2Inputs({ ...l2Inputs, [item.name]: event.target.value })} />
                    )}</td>
                  </tr>
                ))}
              </tbody>
            </table>
            <ActionRow>
              <button type="button" disabled={busy || !selected || Boolean(runId) || Boolean(l2RunId)} onClick={startL2}>Ejecutar L2</button>
              <button type="button" disabled={busy || !l2RunId} onClick={() => void advanceL2(10)}>Avanzar L2 10 ms</button>
              <button type="button" className="ghost" disabled={busy || !l2RunId} onClick={() => void advanceL2(100)}>Avanzar L2 100 ms</button>
              <button type="button" className="ghost" disabled={busy || !l2RunId} onClick={() => void stopL2(false)}>Detener L2</button>
              <button type="button" className="ghost" disabled={busy || !l2RunId} onClick={() => void stopL2(true)}>Abortar L2</button>
            </ActionRow>
            {l2Snapshot ? (
              <>
                <FieldGrid columns={4}>
                  <div className="field"><span>Estado L2</span><strong>{l2Snapshot.status_text}</strong></div>
                  <div className="field"><span>Scans</span><strong>{l2Snapshot.scan_count}</strong></div>
                  <div className="field"><span>Transiciones</span><strong>{l2Snapshot.transitions_total}</strong></div>
                  <div className="field"><span>Seguro</span><strong>{l2Snapshot.safe_reason || "—"}</strong></div>
                </FieldGrid>
                <p className="muted">
                  Activas: {(l2Snapshot.active_step_ids ?? []).join(", ") || "—"} · últimas transiciones: {(l2Snapshot.last_transition_ids ?? []).join(", ") || "—"} · salidas: {(l2Snapshot.output_refs ?? []).map((ref: string, index: number) => `${ref}=${l2Snapshot.outputs?.[index] ? "1" : "0"}`).join(", ") || "—"}
                </p>
                <p className="muted">Run {l2RunId} · artefacto {String(l2Snapshot.artifact_sha256 ?? "").slice(0, 20)}… · historial {l2History.length} entradas · {l2Snapshot.safe_count} eventos seguros</p>
                {l2History.length ? (
                  <table className="entity-table">
                    <thead><tr><th>t (ns)</th><th>Transición</th><th>Causa</th></tr></thead>
                    <tbody>{l2History.slice(-8).map((record, index) => (
                      <tr key={index}><td>{record.time_ns}</td><td>{record.transition_id || "—"}</td><td>{record.cause}</td></tr>
                    ))}</tbody>
                  </table>
                ) : null}
              </>
            ) : <p className="muted">Cargue una secuencia aprobada y compile antes de ejecutar L2.</p>}
            <h4>Ejecuciones históricas</h4>
            <div className="empty-state" hidden={executions.length > 0}>Sin ejecuciones registradas.</div>
            <table className="entity-table">
              <thead><tr><th>Ejecución</th><th>Motor</th><th>Estado</th><th>Scans</th><th>Creada</th></tr></thead>
              <tbody>{executions.slice(0, 12).map((record) => (
                <tr key={record.run_id}>
                  <td className="mono">{record.run_id}</td>
                  <td>{record.engine}</td>
                  <td>{record.status}</td>
                  <td>{record.scans}</td>
                  <td>{record.created_at ? new Date(record.created_at).toLocaleString("es-CO") : "—"}</td>
                </tr>
              ))}</tbody>
            </table>
          </fieldset>
          {selected ? (
            <div>
              <h4>Secuencias</h4>
              <ul style={{ listStyle: "none", padding: 0 }}>
                {sequences.map((item) => <li key={item.record_id}><button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => void openSequence(item.record_id)}>{item.record_id} · {item.status}</button></li>)}
              </ul>
            </div>
          ) : null}
        </div>
      </div>
    </section>
  );
}
