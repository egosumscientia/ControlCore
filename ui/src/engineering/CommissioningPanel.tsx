import { useEffect, useState } from "react";
import { api } from "../api";
import { Badge, Banner } from "../components";

type Project = { project_id: string; document?: Record<string, any> };

const emptyCaseTemplate = {
  case_id: "",
  scenario_ref: { kind: "scenario", id: "", revision: "1" },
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

export function CommissioningPanel({ project }: { project: Project }) {
  const [protocolId, setProtocolId] = useState(`prt-${project.project_id}`);
  const [objective, setObjective] = useState("");
  const [scenarioId, setScenarioId] = useState("");
  const [casesText, setCasesText] = useState("[]");
  const [seed, setSeed] = useState("7");
  const [protocols, setProtocols] = useState<Array<Record<string, any>>>([]);
  const [selected, setSelected] = useState<Record<string, any> | null>(null);
  const [run, setRun] = useState<Record<string, any> | null>(null);
  const [report, setReport] = useState<Record<string, any> | null>(null);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);

  const load = async () => {
    try { setProtocols(await api.engineeringCommissioningList(project.project_id) as Array<Record<string, any>>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "No fue posible listar protocolos"); }
  };
  useEffect(() => { void load(); }, [project.project_id]);

  const payload = () => {
    const doc = project.document ?? {};
    return {
      protocol: {
        protocol_id: protocolId, project_id: project.project_id,
        installation_id: doc.installations?.[0]?.installation_id ?? "",
        objective: objective || `aceptacion_virtual_${project.project_id}`,
        scope: { asset_ids: doc.assets?.map((asset: any) => asset.asset_id) ?? [], axis_ids: [] },
        mode: "virtual", safety: "sin_energizacion", roles: ["tecnico", "administrador"], status: "borrador",
      },
      preconditions: [{ kind: "project", record_id: project.project_id }],
      cases: JSON.parse(casesText),
    };
  };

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

  const status = (target: string) => {
    if (!selected) return;
    void mutate(async () => setSelected(await api.engineeringCommissioningStatus(selected.record_id, target) as Record<string, any>), `Estado ${target}.`);
  };

  const execute = () => {
    if (!selected) { setError("Seleccione un protocolo aprobado."); return; }
    void mutate(async () => {
      const result = await api.engineeringCommissioningRun(selected.record_id, Number(seed)) as Record<string, any>;
      setRun(result); setReport(null);
    }, "Ejecución virtual completada.");
  };

  const buildReport = () => {
    if (!run) return;
    void mutate(async () => setReport(await api.engineeringCommissioningReport(run.run_id) as Record<string, any>), "Informe B40 generado.");
  };

  const insertCase = () => {
    if (!scenarioId.trim()) { setError("Indique un escenario B12/B21 antes de insertar el caso."); return; }
    const parsed = JSON.parse(casesText);
    const item = JSON.parse(JSON.stringify(emptyCaseTemplate));
    item.case_id = `c${parsed.length + 1}`;
    item.scenario_ref.id = scenarioId.trim();
    parsed.push(item);
    setCasesText(JSON.stringify(parsed, null, 2));
  };

  return (
    <section className="panel" aria-label="Puesta en marcha virtual B46" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Puesta en marcha virtual B46</h3><p className="muted">Protocolo configurable · modelo B7/B9 · evidencia · informe B40</p></div>
        {run ? <Badge tone={run.verdict?.status === "pass" ? "good" : "warning"}>{run.verdict?.status ?? "sin veredicto"}</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Puesta en marcha" detail={error} /> : null}
      {message ? <Banner tone="good" title="Puesta en marcha" detail={message} /> : null}
      <div style={{ display: "grid", gridTemplateColumns: "260px 1fr", gap: 16 }}>
        <div>
          <label>Protocolo<input value={protocolId} onChange={(event) => setProtocolId(event.target.value)} /></label>
          <label>Objetivo<input value={objective} onChange={(event) => setObjective(event.target.value)} placeholder="aceptación virtual" /></label>
          <label>Semilla<input type="number" value={seed} onChange={(event) => setSeed(event.target.value)} /></label>
          <label>Escenario<input value={scenarioId} onChange={(event) => setScenarioId(event.target.value)} placeholder="scn-..." /></label>
          <div style={{ display: "flex", flexWrap: "wrap", gap: 6, marginTop: 8 }}>
            <button type="button" disabled={busy} onClick={create}>Crear</button>
            <button type="button" className="ghost" disabled={busy || !selected} onClick={() => status("en_revision")}>Revisión</button>
            <button type="button" className="ghost" disabled={busy || !selected} onClick={() => status("aprobado")}>Aprobar</button>
            <button type="button" disabled={busy || !selected} onClick={execute}>Ejecutar</button>
            <button type="button" className="ghost" disabled={busy || !run} onClick={buildReport}>Informe B40</button>
          </div>
          <h4>Protocolos</h4>
          <div className="empty-state" hidden={protocols.length > 0}>Sin protocolos.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {protocols.map((item) => <li key={item.record_id}><button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => { setSelected(item); setRun(null); setReport(null); }}>{item.record_id} · {item.status}</button></li>)}
          </ul>
        </div>
        <div>
          <label style={{ display: "block" }}>Casos del protocolo (JSON editable)
            <textarea rows={16} value={casesText} onChange={(event) => setCasesText(event.target.value)} style={{ width: "100%", fontFamily: "monospace" }} />
          </label>
          <button type="button" className="ghost" onClick={insertCase}>Insertar plantilla B7/B9 editable</button>
          {run ? (
            <>
              <h4 style={{ marginTop: 12 }}>Resultados</h4>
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
              {report ? <Banner tone="good" title="Informe B40" detail={`${report.report.report_id} · ${report.report.content_hash}`} /> : null}
            </>
          ) : <p className="muted" style={{ marginTop: 12 }}>Defina casos, cree el protocolo, apruébelo y ejecútelo.</p>}
        </div>
      </div>
    </section>
  );
}
