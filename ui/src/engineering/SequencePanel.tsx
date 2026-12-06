import { useEffect, useRef, useState } from "react";
import { api } from "../api";
import { Badge, Banner } from "../components";

type Project = { project_id: string; document?: Record<string, any> };
type Step = { step_id: string; name: string; initial: boolean; actions: Array<Record<string, any>>; position: { x: number; y: number } };
type Transition = { transition_id: string; source_step_ids: string[]; target_step_ids: string[]; condition: { expression_ref: string; expression: Record<string, any> } };

const initialSteps = (): Step[] => [
  { step_id: "s0", name: "Inicio", initial: true, actions: [{ qualifier: "N", action_ref: "cmd-run", duration_ms: null }], position: { x: 80, y: 90 } },
  { step_id: "s1", name: "Marcha", initial: false, actions: [{ qualifier: "S", action_ref: "cmd-run", duration_ms: null }], position: { x: 300, y: 90 } },
];

const initialTransitions = (): Transition[] => [
  { transition_id: "t0", source_step_ids: ["s0"], target_step_ids: ["s1"], condition: { expression_ref: "e0", expression: { op: "eq", left: { var: "start" }, right: { const: true } } } },
  { transition_id: "t1", source_step_ids: ["s1"], target_step_ids: ["s0"], condition: { expression_ref: "e1", expression: { op: "not", arg: { op: "eq", left: { var: "start" }, right: { const: true } } } } },
];

function payload(project: Project, sequenceId: string, steps: Step[], transitions: Transition[]) {
  const doc = project.document ?? {};
  return {
    sequence: {
      sequence_id: sequenceId, project_id: project.project_id,
      installation_id: doc.installations?.[0]?.installation_id ?? "",
      language: "sfc", profile: "controlcore.sfc/1",
      standard_ref: "IEC 61131-3 SFC; IEC 60848 GRAFCET", status: "borrador",
    },
    interface: {
      inputs: [{ name: "start", type: "bool", unit: "1", source_ref: "B16:start" }],
      outputs: [{ name: "run", command_ref: "cmd-run", type: "bool" }],
      internal_vars: [], io_mapping: [],
      axis_refs: (doc.assets ?? []).flatMap((asset: any) => (asset.axis_ids ?? []).map((axis: string) => ({ axis_id: axis, source_ref: `B39:${axis}` }))),
    },
    steps, transitions, branches: [],
    timing: { scan_period_ms: 1, time_base_ms: 1, watchdog_ms: 1000 },
    semantics: { firing_policy: "deterministic_single_scan", max_transitions_per_scan: 1 },
  };
}

export function SequencePanel({ project }: { project: Project }) {
  const [sequenceId, setSequenceId] = useState(`seq-${project.project_id}`);
  const [steps, setSteps] = useState<Step[]>(initialSteps);
  const [transitions, setTransitions] = useState<Transition[]>(initialTransitions);
  const [selected, setSelected] = useState<Record<string, any> | null>(null);
  const [sequences, setSequences] = useState<Array<Record<string, any>>>([]);
  const [source, setSource] = useState("s0");
  const [target, setTarget] = useState("s1");
  const [conditionVar, setConditionVar] = useState("start");
  const [conditionValue, setConditionValue] = useState("true");
  const [dragging, setDragging] = useState<string | null>(null);
  const [runId, setRunId] = useState("");
  const [now, setNow] = useState(0);
  const [inputStart, setInputStart] = useState(false);
  const [active, setActive] = useState<string[]>([]);
  const [outputs, setOutputs] = useState<Record<string, boolean>>({});
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);
  const svg = useRef<SVGSVGElement | null>(null);

  const load = async () => {
    try { setSequences(await api.engineeringSequences(project.project_id) as Array<Record<string, any>>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "No fue posible listar secuencias"); }
  };
  useEffect(() => { void load(); }, [project.project_id]);

  const addStep = () => {
    const index = steps.length;
    const step: Step = {
      step_id: `s${index}`, name: `Etapa ${index}`, initial: index === 0,
      actions: [{ qualifier: "N", action_ref: "cmd-run", duration_ms: null }],
      position: { x: 80 + (index % 5) * 110, y: 60 + Math.floor(index / 5) * 100 },
    };
    setSteps([...steps, step]);
  };

  const addTransition = () => {
    const value = conditionValue === "true" ? true : conditionValue === "false" ? false : conditionValue;
    const transition: Transition = {
      transition_id: `t${transitions.length}`,
      source_step_ids: [source], target_step_ids: [target],
      condition: { expression_ref: `e${transitions.length}`, expression: { op: "eq", left: { var: conditionVar }, right: { const: value } } },
    };
    setTransitions([...transitions, transition]);
  };

  const move = (event: React.PointerEvent<SVGSVGElement>) => {
    if (!dragging || !svg.current) return;
    const box = svg.current.getBoundingClientRect();
    const x = Math.max(50, Math.min(590, ((event.clientX - box.left) / box.width) * 640));
    const y = Math.max(40, Math.min(320, ((event.clientY - box.top) / box.height) * 360));
    setSteps((current) => current.map((step) => step.step_id === dragging ? { ...step, position: { x, y } } : step));
  };

  const mutate = async (operation: () => Promise<unknown>, success: string) => {
    setBusy(true); setError(""); setMessage("");
    try { await operation(); if (success) setMessage(success); await load(); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "Operación rechazada"); }
    finally { setBusy(false); }
  };

  const create = () => void mutate(async () => {
    const created = await api.engineeringSequenceCreate(payload(project, sequenceId, steps, transitions)) as Record<string, any>;
    setSelected(created);
  }, `Secuencia ${sequenceId} creada.`);

  const save = () => {
    if (!selected?.document) { setError("Cree o abra una secuencia primero."); return; }
    const document = { ...selected.document, steps, transitions };
    void mutate(async () => setSelected(await api.engineeringSequenceSave(selected.record_id, document, selected.revision) as Record<string, any>), "Secuencia guardada.");
  };

  const changeStatus = (status: string) => {
    if (!selected) return;
    void mutate(async () => setSelected(await api.engineeringSequenceStatus(selected.record_id, status) as Record<string, any>), `Estado ${status}.`);
  };

  const compile = () => {
    if (!selected) return;
    void mutate(async () => {
      const result = await api.engineeringSequenceCompile(selected.record_id) as Record<string, any>;
      setMessage(`Compilado ${result.compiled.sha256.slice(0, 18)}…`);
    }, "");
  };

  const start = () => {
    if (!selected) { setError("Seleccione una secuencia aprobada."); return; }
    void mutate(async () => {
      const started = await api.engineeringSequenceStart(selected.record_id) as Record<string, any>;
      setRunId(started.run_id); setNow(0); setActive(started.active_steps); setOutputs({});
    }, "Runtime iniciado.");
  };

  const scan = async () => {
    if (!runId) { setError("Inicie el runtime."); return; }
    setBusy(true); setError("");
    try {
      const result = await api.engineeringSequenceScan(runId, { start: { value: inputStart, valid: true } }, now) as Record<string, any>;
      setActive(result.active_steps ?? []); setOutputs(result.outputs ?? {}); setNow(now + 1);
      if (result.status === "seguro") setMessage(`Estado seguro: ${result.reason}.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Scan rechazado"); }
    finally { setBusy(false); }
  };

  const stop = () => void mutate(async () => {
    if (runId) await api.engineeringSequenceStop(runId);
    setActive([]); setOutputs({}); setRunId("");
  }, "Runtime detenido.");

  const center = (stepId: string) => {
    const step = steps.find((item) => item.step_id === stepId);
    return { x: (step?.position.x ?? 60), y: (step?.position.y ?? 60) };
  };

  return (
    <section className="panel" aria-label="Secuencias SFC GRAFCET B45" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Secuencias SFC/GRAFCET B45</h3><p className="muted">Editor gráfico · compilación · runtime determinista</p></div>
        {selected ? <Badge tone={selected.status === "aprobado" ? "good" : "neutral"}>{selected.status}</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Secuencias" detail={error} /> : null}
      {message ? <Banner tone="good" title="Secuencias" detail={message} /> : null}
      <div style={{ display: "grid", gridTemplateColumns: "240px 1fr", gap: 12 }}>
        <div>
          <label>Identificador<input value={sequenceId} onChange={(event) => setSequenceId(event.target.value)} /></label>
          <div style={{ display: "flex", gap: 6, margin: "8px 0", flexWrap: "wrap" }}>
            <button type="button" disabled={busy} onClick={create}>Crear</button>
            <button type="button" disabled={busy || !selected} onClick={save}>Guardar</button>
            <button type="button" className="ghost" disabled={busy || !selected} onClick={() => changeStatus("en_revision")}>Revisión</button>
            <button type="button" className="ghost" disabled={busy || !selected} onClick={() => changeStatus("aprobado")}>Aprobar</button>
            <button type="button" className="ghost" disabled={busy || !selected} onClick={compile}>Compilar</button>
          </div>
          <h4>Secuencias</h4>
          <div className="empty-state" hidden={sequences.length > 0}>Sin secuencias.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {sequences.map((item) => <li key={item.record_id}><button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => { setSelected(item); setSteps(item.document.steps); setTransitions(item.document.transitions); }}>{item.record_id} · {item.status}</button></li>)}
          </ul>
          <h4>Añadir etapa</h4>
          <button type="button" onClick={addStep}>Nueva etapa</button>
          <h4 style={{ marginTop: 12 }}>Añadir transición</h4>
          <label>Origen<select value={source} onChange={(event) => setSource(event.target.value)}>{steps.map((step) => <option key={step.step_id} value={step.step_id}>{step.step_id}</option>)}</select></label>
          <label>Destino<select value={target} onChange={(event) => setTarget(event.target.value)}>{steps.map((step) => <option key={step.step_id} value={step.step_id}>{step.step_id}</option>)}</select></label>
          <label>Variable<input value={conditionVar} onChange={(event) => setConditionVar(event.target.value)} /></label>
          <label>Valor<input value={conditionValue} onChange={(event) => setConditionValue(event.target.value)} /></label>
          <button type="button" onClick={addTransition}>Añadir transición</button>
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
            {steps.map((step) => (
              <g key={step.step_id} onPointerDown={() => setDragging(step.step_id)} style={{ cursor: "grab" }}>
                <rect x={step.position.x - 50} y={step.position.y - 22} width={100} height={44} rx={6}
                  fill={active.includes(step.step_id) ? "#1f5d3f" : step.initial ? "#324a5e" : "#263441"} stroke={active.includes(step.step_id) ? "#5ee09a" : "#78a6c8"} strokeWidth={2} />
                <text x={step.position.x} y={step.position.y - 2} textAnchor="middle" fill="#e8f0f6" fontSize={12}>{step.step_id}</text>
                <text x={step.position.x} y={step.position.y + 13} textAnchor="middle" fill="#9fb6c8" fontSize={9}>{step.name}</text>
              </g>
            ))}
          </svg>
          <div style={{ display: "flex", gap: 6, marginTop: 8, flexWrap: "wrap" }}>
            <button type="button" disabled={busy || !selected} onClick={start}>Iniciar runtime</button>
            <button type="button" disabled={busy || !runId} onClick={() => void scan()}>Scan</button>
            <button type="button" className="ghost" disabled={busy || !runId} onClick={stop}>Detener</button>
            <label>start<input type="checkbox" checked={inputStart} onChange={(event) => setInputStart(event.target.checked)} /></label>
            <span className="muted">t={now} ms · activas: {active.join(", ") || "—"} · salidas: {JSON.stringify(outputs)}</span>
          </div>
        </div>
      </div>
    </section>
  );
}
