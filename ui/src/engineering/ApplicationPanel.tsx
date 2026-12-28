import { useEffect, useMemo, useState } from "react";
import { domainFraction, parseFiniteInput } from "../format";
import { api } from "../api";
import { Badge, Banner } from "../components";
import { ActionRow, declared, FieldGrid, SelectField, TextField, ValueField } from "./fields";
import "./engineering.css";

type Project = { project_id: string; revision: number; document?: Record<string, any> };
type Family = { family: string; variant: string; label?: string };

type SchemaField = { key: string; label: string; unit: string; step?: string; min?: string; optional?: boolean };

const SCHEMAS: Record<string, SchemaField[]> = {
  conveyor: [
    { key: "mass_kg", label: "Masa", unit: "kg" }, { key: "belt_speed_m_s", label: "Velocidad de banda", unit: "m/s" },
    { key: "friction_coefficient", label: "Coeficiente de fricción", unit: "1" }, { key: "incline_deg", label: "Inclinación", unit: "deg" },
    { key: "pulley_radius_m", label: "Radio de polea", unit: "m" }, { key: "gear_ratio", label: "Relación", unit: "1" },
    { key: "gear_efficiency", label: "Eficiencia", unit: "1" },
  ],
  pump: [
    { key: "flow_m3_s", label: "Caudal", unit: "m³/s" }, { key: "head_m", label: "Altura", unit: "m" },
    { key: "density_kg_m3", label: "Densidad", unit: "kg/m³" }, { key: "efficiency", label: "Eficiencia", unit: "1" },
    { key: "static_head_m", label: "Altura estática", unit: "m" }, { key: "rated_speed_rad_s", label: "Velocidad nominal", unit: "rad/s" },
  ],
  fan: [
    { key: "flow_m3_s", label: "Caudal", unit: "m³/s" }, { key: "pressure_pa", label: "Presión", unit: "Pa" },
    { key: "density_kg_m3", label: "Densidad", unit: "kg/m³" }, { key: "efficiency", label: "Eficiencia", unit: "1" },
    { key: "rated_speed_rad_s", label: "Velocidad nominal", unit: "rad/s" },
  ],
  compressor: [
    { key: "flow_m3_s", label: "Caudal", unit: "m³/s" }, { key: "suction_pressure_pa", label: "Presión de aspiración", unit: "Pa" },
    { key: "discharge_pressure_pa", label: "Presión de descarga", unit: "Pa" }, { key: "efficiency", label: "Eficiencia", unit: "1" },
    { key: "rated_speed_rad_s", label: "Velocidad nominal", unit: "rad/s" },
  ],
  hoist: [
    { key: "mass_kg", label: "Masa", unit: "kg" }, { key: "gravity_m_s2", label: "Gravedad", unit: "m/s²" },
    { key: "radius_m", label: "Radio", unit: "m" }, { key: "counterweight_kg", label: "Contrapeso", unit: "kg" },
    { key: "brake_torque_nm", label: "Par de freno", unit: "N*m" }, { key: "speed_m_s", label: "Velocidad", unit: "m/s" },
  ],
  positioning: [
    { key: "mass_kg", label: "Masa", unit: "kg" }, { key: "inertia_kg_m2", label: "Inercia", unit: "kg*m²" },
    { key: "stroke_m", label: "Carrera", unit: "m" }, { key: "acceleration_m_s2", label: "Aceleración lineal", unit: "m/s²" },
    { key: "drive_radius_m", label: "Radio de accionamiento", unit: "m", optional: true },
    { key: "deceleration_m_s2", label: "Deceleración", unit: "m/s²" }, { key: "dwell_s", label: "Permanencia", unit: "s" },
    { key: "precision_m", label: "Precisión", unit: "m" }, { key: "friction_nm", label: "Fricción", unit: "N*m" },
  ],
  winding: [
    { key: "tension_n", label: "Tensión", unit: "N" }, { key: "radius_min_m", label: "Radio mínimo", unit: "m" },
    { key: "radius_max_m", label: "Radio máximo", unit: "m" }, { key: "width_m", label: "Ancho", unit: "m" },
    { key: "line_speed_m_s", label: "Velocidad de línea", unit: "m/s" }, { key: "inertia_kg_m2", label: "Inercia", unit: "kg*m²" },
    { key: "taper", label: "Conicidad", unit: "1" },
  ],
  multi_axis: [
    { key: "sync_tolerance_rad", label: "Tolerancia de sincronización", unit: "rad", min: "0.000001" },
    { key: "coupling_stiffness_nm_rad", label: "Rigidez de acoplamiento", unit: "N*m/rad" },
    { key: "coupling_damping_nms_rad", label: "Amortiguamiento de acople", unit: "N*m*s/rad", optional: true },
    { key: "max_speed_rad_s", label: "Velocidad máxima", unit: "rad/s" },
  ],
};

const DEFAULTS: Record<string, Record<string, string>> = {
  conveyor: { mass_kg: "100", belt_speed_m_s: "1", friction_coefficient: "0.05", incline_deg: "0", pulley_radius_m: "0.1", gear_ratio: "2", gear_efficiency: "0.9" },
  pump: { flow_m3_s: "0.01", head_m: "10", density_kg_m3: "1000", efficiency: "0.7", static_head_m: "4", rated_speed_rad_s: "100" },
  fan: { flow_m3_s: "1", pressure_pa: "500", density_kg_m3: "1.2", efficiency: "0.6", rated_speed_rad_s: "100" },
  compressor: { flow_m3_s: "0.01", suction_pressure_pa: "100000", discharge_pressure_pa: "300000", efficiency: "0.7", rated_speed_rad_s: "100" },
  hoist: { mass_kg: "50", gravity_m_s2: "9.80665", radius_m: "0.1", counterweight_kg: "10", brake_torque_nm: "20", speed_m_s: "0.5" },
  positioning: { mass_kg: "10", inertia_kg_m2: "0.01", stroke_m: "0.5", acceleration_m_s2: "2", deceleration_m_s2: "2", dwell_s: "0.2", precision_m: "0.0001", friction_nm: "0.2" },
  winding: { tension_n: "10", radius_min_m: "0.05", radius_max_m: "0.2", width_m: "0.3", line_speed_m_s: "2", inertia_kg_m2: "0.005", taper: "0.1" },
  multi_axis: { sync_tolerance_rad: "0.5", coupling_stiffness_nm_rad: "0.02", coupling_damping_nms_rad: "0.02", max_speed_rad_s: "10" },
};

type AxisRow = { axis_id: string; inertia_kg_m2: string; max_speed_rad_s: string; max_torque_nm: string; ratio: string; offset_rad: string; following_error_limit_rad: string };
type RelationRow = { relation_id: string; kind: string; master_axis: string; follower_axis: string; ratio: string; offset_rad: string; stiffness_nm_rad: string; damping_nms_rad: string };

const DEFAULT_AXES: AxisRow[] = [
  { axis_id: "axis-x", inertia_kg_m2: "0.01", max_speed_rad_s: "10", max_torque_nm: "1", ratio: "1", offset_rad: "0", following_error_limit_rad: "10" },
  { axis_id: "axis-y", inertia_kg_m2: "0.01", max_speed_rad_s: "10", max_torque_nm: "1", ratio: "1", offset_rad: "0", following_error_limit_rad: "10" },
];

const DEFAULT_ENVELOPE = {
  max_speed_rad_s: "1000", max_torque_nm: "1000", max_power_w: "100000",
  max_acceleration_rad_s2: "1000", temp_min_c: "0", temp_max_c: "40", duty_cycle: "S1",
};

function value(value: string, unit: string) {
  return declared(value, unit);
}

function AxisChart({ trace }: { trace: Array<Record<string, any>> }) {
  const series = trace.filter((row) => Array.isArray(row.axis_speeds));
  if (!series.length) return <p className="muted">Sin traza para graficar.</p>;
  const width = 680; const height = 200; const pad = 34;
  const values = series.flatMap((row) => row.axis_speeds.map(Number)).filter((value) => Number.isFinite(value));
  if (!values.length) return <p className="muted">Sin valores numéricos para graficar.</p>;
  const minimum = Math.min(...values); const maximum = Math.max(...values);
  const axisCount = series[0].axis_speeds.length;
  const colours = ["#5ee09a", "#78a6c8", "#e0b35e", "#c98cd6", "#e07a7a", "#8fd6d0"];
  const x = (index: number) => pad + (series.length <= 1 ? 0 : (index / (series.length - 1)) * (width - pad * 2));
  const y = (value: number) => height - pad - domainFraction(value, minimum, maximum) * (height - pad * 2);
  return (
    <figure className="chart-wrap">
      <figcaption className="muted">Velocidad por eje (rpm) · acoplamiento dinámico</figcaption>
      <svg viewBox={`0 0 ${width} ${height}`} role="img" aria-label="Velocidad de ejes multi-axis">
        <line x1={pad} y1={height - pad} x2={width - pad} y2={height - pad} stroke="#3a4b5c" />
        <line x1={pad} y1={pad} x2={pad} y2={height - pad} stroke="#3a4b5c" />
        <text x={pad} y={pad - 8} fill="#9fb6c8" fontSize={10}>{maximum.toFixed(1)}</text>
        <text x={pad} y={height - pad + 14} fill="#9fb6c8" fontSize={10}>{minimum.toFixed(1)}</text>
        {Array.from({ length: axisCount }, (_, axis) => {
          const path = series.map((row, index) => `${index === 0 ? "M" : "L"}${x(index).toFixed(1)},${y(Number(row.axis_speeds[axis])).toFixed(1)}`).join(" ");
          return <path key={axis} d={path} fill="none" stroke={colours[axis % colours.length]} strokeWidth={2} />;
        })}
      </svg>
      <div className="tag-list">
        {Array.from({ length: axisCount }, (_, axis) => <li key={axis} style={{ color: colours[axis % colours.length] }}>Eje {axis + 1}</li>)}
      </div>
    </figure>
  );
}

export function ApplicationPanel({
  project,
  role = "technician",
  onMultiaxisFrame,
}: {
  project: Project;
  role?: string;
  onMultiaxisFrame?: (axes: Array<Record<string, any>>, meta: Record<string, any>) => void;
}) {
  const [kind, setKind] = useState("conveyor");
  const [applicationId, setApplicationId] = useState("app-conveyor");
  const [installationId, setInstallationId] = useState("");
  const [assetId, setAssetId] = useState("");
  const [axisId, setAxisId] = useState("");
  const [parameters, setParameters] = useState<Record<string, string>>(DEFAULTS.conveyor);
  const [envelope, setEnvelope] = useState(DEFAULT_ENVELOPE);
  const [family, setFamily] = useState("dc");
  const [variant, setVariant] = useState("pmdc");
  const [modelId, setModelId] = useState("b7:dc/pmdc");
  const [scenarioId, setScenarioId] = useState("");
  const [seed, setSeed] = useState("12345");
  const [dataMode, setDataMode] = useState("simulado");
  const [clockDomain, setClockDomain] = useState("simulated");
  const [interlocks, setInterlocks] = useState("");
  const [axes, setAxes] = useState<AxisRow[]>(DEFAULT_AXES);
  const [relations, setRelations] = useState<RelationRow[]>([]);
  const [families, setFamilies] = useState<Family[]>([]);
  const [applications, setApplications] = useState<Array<Record<string, any>>>([]);
  const [selected, setSelected] = useState<Record<string, any> | null>(null);
  const [speed, setSpeed] = useState("10");
  const [masterRpm, setMasterRpm] = useState("100");
  const [durationMs, setDurationMs] = useState("500");
  const [masterPosition, setMasterPosition] = useState("");
  const [disturbanceAxis, setDisturbanceAxis] = useState("");
  const [disturbanceTorque, setDisturbanceTorque] = useState("0.2");
  const [faultAxis, setFaultAxis] = useState("");
  const [faultType, setFaultType] = useState("bus_undervoltage");
  const [result, setResult] = useState<Record<string, any> | null>(null);
  const [multiaxisResult, setMultiaxisResult] = useState<Record<string, any> | null>(null);
  const [message, setMessage] = useState("");
  const [error, setError] = useState("");
  const [busy, setBusy] = useState(false);
  const canWrite = role === "technician" || role === "admin";
  const seedNumber = parseFiniteInput(seed, { min: 0 });
  const seedInteger = seedNumber !== null && Number.isInteger(seedNumber) ? seedNumber : null;

  const document = project.document ?? {};
  const assets = document.assets ?? [];
  const installations = document.installations ?? [];
  const scenarios = document.scenarios ?? [];
  const currentAsset = assets.find((asset: any) => asset.asset_id === assetId);
  const axisOptions = currentAsset?.axis_ids ?? [];
  const hasContext = Boolean(installations.length && assets.length);

  const load = async () => {
    try {
      setApplications(await api.engineeringApplications(project.project_id) as Array<Record<string, any>>);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "No fue posible listar aplicaciones"); }
  };

  useEffect(() => {
    void load();
    api.families().then((catalog) => setFamilies(catalog as Family[])).catch(() => setFamilies([]));
    const installation = document.installations?.[0];
    const asset = document.assets?.[0];
    setInstallationId(installation?.installation_id ?? "");
    setAssetId(asset?.asset_id ?? "");
    setAxisId(asset?.axis_ids?.[0] ?? "");
    setScenarioId(document.scenarios?.[0]?.id ?? "");
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [project.project_id]);

  const familiesFor = useMemo(() => families.filter((entry) => entry.family === family), [families, family]);

  const changeKind = (next: string) => {
    setKind(next);
    setApplicationId(`app-${next}`);
    setParameters(DEFAULTS[next] ?? {});
    setAxes(DEFAULT_AXES);
    setRelations([]);
    setResult(null); setMultiaxisResult(null);
  };

  const changeFamily = (next: string) => {
    setFamily(next);
    const entry = families.find((item) => item.family === next);
    const nextVariant = entry?.variant ?? "";
    setVariant(nextVariant);
    setModelId(`b7:${next}/${nextVariant}`);
  };

  const parameterValues = () => Object.fromEntries(
    (SCHEMAS[kind] ?? []).filter((field) => !field.optional || parameters[field.key] !== undefined)
      .map((field) => [field.key, value(parameters[field.key] ?? "0", field.unit)])
  );

  const appBlock = () => ({
    application_id: applicationId,
    kind,
    project_id: project.project_id,
    installation_id: installationId,
    asset_id: assetId,
    axis_id: axisId || null,
    status: "borrador",
    ...(kind === "compressor" ? { compressor_type: "reciprocating" } : {}),
    ...(kind === "multi_axis" ? {
      axes: axes.map((axis) => ({
        axis_id: axis.axis_id,
        inertia_kg_m2: value(axis.inertia_kg_m2, "kg*m2"),
        max_speed_rad_s: value(axis.max_speed_rad_s, "rad/s"),
        max_torque_nm: value(axis.max_torque_nm, "N*m"),
        ratio: value(axis.ratio, "1"),
        offset_rad: value(axis.offset_rad, "rad"),
        following_error_limit_rad: value(axis.following_error_limit_rad, "rad"),
      })),
      kinematic_relations: relations.map((relation) => ({
        relation_id: relation.relation_id, kind: relation.kind,
        master_axis: relation.master_axis, follower_axis: relation.follower_axis,
        ratio: value(relation.ratio, "1"), offset_rad: value(relation.offset_rad, "rad"),
        stiffness_nm_rad: value(relation.stiffness_nm_rad, "N*m/rad"),
        damping_nms_rad: value(relation.damping_nms_rad, "N*m*s/rad"),
      })),
    } : {}),
  });

  const payload = () => ({
    application: appBlock(),
    parameters: parameterValues(),
    operating_envelope: {
      max_speed_rad_s: value(envelope.max_speed_rad_s, "rad/s"),
      max_torque_nm: value(envelope.max_torque_nm, "N*m"),
      max_power_w: value(envelope.max_power_w, "W"),
      max_acceleration_rad_s2: value(envelope.max_acceleration_rad_s2, "rad/s2"),
      temperature_range_c: { min: value(envelope.temp_min_c, "C"), max: value(envelope.temp_max_c, "C") },
      duty_cycle: envelope.duty_cycle,
      interlocks: interlocks.split(",").map((item) => item.trim()).filter(Boolean),
    },
    simulation_binding: {
      model_ref: { kind: "b7_model", id: modelId, revision: "1" },
      family, variant,
      scenario_ref: { kind: "scenario", id: scenarioId || "scn-declarado", revision: "1" },
      seed: seedInteger ?? 0, clock_domain: clockDomain, time_scale: "1", data_mode: dataMode,
    },
    constraints: { interlocks: interlocks.split(",").map((item) => item.trim()).filter(Boolean) },
    interface: {
      inputs: [], outputs: [],
      axis_refs: currentAsset ? (currentAsset.axis_ids ?? []).map((axis: string) => ({ axis_id: axis, source_ref: `B39:${axis}` })) : [],
    },
  });

  const create = async () => {
    if (seedInteger === null) { setError("La semilla debe ser un entero no negativo."); return; }
    setBusy(true); setError(""); setMessage("");
    try {
      const created = await api.engineeringApplicationCreate(payload()) as Record<string, any>;
      setSelected(created); setResult(created.document);
      setMessage(`Aplicación ${applicationId} creada.`);
      await load();
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Aplicación rechazada"); }
    finally { setBusy(false); }
  };

  const save = async (includeResults: boolean) => {
    if (!selected?.document) { setError("Cree o abra una aplicación primero."); return; }
    if (seedInteger === null) { setError("La semilla debe ser un entero no negativo."); return; }
    setBusy(true); setError(""); setMessage("");
    try {
      const next = payload();
      const updated = structuredClone(selected.document);
      updated.application = { ...updated.application, ...next.application };
      updated.parameters = next.parameters;
      updated.operating_envelope = next.operating_envelope;
      updated.simulation_binding = next.simulation_binding;
      updated.constraints = next.constraints;
      updated.interface = next.interface;
      if (includeResults && multiaxisResult) {
        updated.multiaxis_result = multiaxisResult;
        updated.multiaxis_result_saved_at = new Date().toISOString();
      }
      const saved = await api.engineeringApplicationSave(selected.record_id, updated, selected.revision) as Record<string, any>;
      setSelected(saved); setResult(saved.document);
      setMessage(includeResults ? "Configuración y resultados multieje guardados." : "Aplicación actualizada.");
      await load();
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Actualización rechazada"); }
    finally { setBusy(false); }
  };

  const openApplication = async (id: string) => {
    setBusy(true); setError(""); setMessage("");
    try {
      const record = await api.engineeringApplicationGet(id) as Record<string, any>;
      applyDocument(record);
      setSelected(record); setResult(record.document);
      setMessage(`Aplicación ${id} cargada.`);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Aplicación no disponible"); }
    finally { setBusy(false); }
  };

  const applyDocument = (record: Record<string, any>) => {
    const doc = record.document ?? {};
    const app = doc.application ?? {};
    const nextKind = app.kind ?? "conveyor";
    setKind(nextKind);
    setApplicationId(app.application_id ?? record.record_id ?? "");
    setInstallationId(app.installation_id ?? "");
    setAssetId(app.asset_id ?? "");
    setAxisId(app.axis_id ?? "");
    const values: Record<string, string> = {};
    for (const [key, item] of Object.entries(doc.parameters ?? {})) {
      values[key] = String((item as any)?.value ?? "");
    }
    setParameters({ ...(DEFAULTS[nextKind] ?? {}), ...values });
    const env = doc.operating_envelope ?? {};
    setEnvelope({
      max_speed_rad_s: String(env.max_speed_rad_s?.value ?? ""), max_torque_nm: String(env.max_torque_nm?.value ?? ""),
      max_power_w: String(env.max_power_w?.value ?? ""), max_acceleration_rad_s2: String(env.max_acceleration_rad_s2?.value ?? ""),
      temp_min_c: String(env.temperature_range_c?.min?.value ?? ""), temp_max_c: String(env.temperature_range_c?.max?.value ?? ""),
      duty_cycle: String(env.duty_cycle ?? "S1"),
    });
    setInterlocks((env.interlocks ?? []).join(", "));
    const binding = doc.simulation_binding ?? {};
    setFamily(binding.family ?? "dc"); setVariant(binding.variant ?? "pmdc");
    setModelId(binding.model_ref?.id ?? "b7:dc/pmdc");
    setScenarioId(binding.scenario_ref?.id ?? "");
    setSeed(String(binding.seed ?? 0)); setDataMode(binding.data_mode ?? "simulado"); setClockDomain(binding.clock_domain ?? "simulated");
    setAxes((app.axes ?? []).map((axis: any) => ({
      axis_id: axis.axis_id ?? "", inertia_kg_m2: String(axis.inertia_kg_m2?.value ?? ""),
      max_speed_rad_s: String(axis.max_speed_rad_s?.value ?? ""), max_torque_nm: String(axis.max_torque_nm?.value ?? ""),
      ratio: String(axis.ratio?.value ?? "1"), offset_rad: String(axis.offset_rad?.value ?? "0"),
      following_error_limit_rad: String(axis.following_error_limit_rad?.value ?? "0.05"),
    })));
    setRelations((app.kinematic_relations ?? []).map((relation: any) => ({
      relation_id: relation.relation_id ?? "", kind: relation.kind ?? "flexible_coupling",
      master_axis: relation.master_axis ?? "", follower_axis: relation.follower_axis ?? "",
      ratio: String(relation.ratio?.value ?? "1"), offset_rad: String(relation.offset_rad?.value ?? "0"),
      stiffness_nm_rad: String(relation.stiffness_nm_rad?.value ?? "10"),
      damping_nms_rad: String(relation.damping_nms_rad?.value ?? "0.2"),
    })));
    setMultiaxisResult(doc.multiaxis_result ?? null);
  };

  const duplicate = async () => {
    if (!selected?.document) { setError("Seleccione una aplicación para duplicar."); return; }
    setApplicationId(`${selected.record_id}-copy-${String(Date.now()).slice(-4)}`);
    setSelected(null);
    setMultiaxisResult(null);
    setMessage("Copia preparada; pulse Crear aplicación para guardarla con nuevo identificador.");
  };

  const evaluate = async () => {
    if (!selected) { setError("Cree o seleccione una aplicación primero."); return; }
    setBusy(true); setError("");
    try { setResult(await api.engineeringApplicationEvaluate(selected.record_id, speed) as Record<string, any>); }
    catch (failure) { setError(failure instanceof Error ? failure.message : "Evaluación rechazada"); }
    finally { setBusy(false); }
  };

  const simulate = async (mode: "core" | "load") => {
    if (!selected) { setError("Cree o seleccione una aplicación primero."); return; }
    setBusy(true); setError("");
    try {
      setResult(mode === "core"
        ? await api.engineeringApplicationSimulateCore(selected.record_id, 1000) as Record<string, any>
        : await api.engineeringApplicationSimulate(selected.record_id, 10000, "10") as Record<string, any>);
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Simulación rechazada"); }
    finally { setBusy(false); }
  };

  const simulateMultiaxis = async () => {
    if (!selected) { setError("Cree o seleccione una aplicación multieje primero."); return; }
    const rpmValue = parseFiniteInput(masterRpm);
    if (rpmValue === null) { setError("La velocidad maestra debe ser un número finito."); return; }
    const durationValue = parseFiniteInput(durationMs, { min: 1, max: 60000 });
    if (durationValue === null || !Number.isInteger(durationValue)) {
      setError("La duración debe ser un entero entre 1 y 60000 ms."); return;
    }
    if (seedInteger === null) { setError("La semilla debe ser un entero no negativo."); return; }
    if (masterPosition.trim() !== "" && parseFiniteInput(masterPosition) === null) {
      setError("La posición maestra debe ser un número finito."); return;
    }
    if (disturbanceAxis !== "" && parseFiniteInput(disturbanceTorque) === null) {
      setError("El par de perturbación debe ser un número finito."); return;
    }
    setBusy(true); setError(""); setMessage("");
    try {
      const response = await api.engineeringApplicationSimulateMultiaxis(selected.record_id, {
        master_rpm: masterRpm.trim(),
        duration_ms: durationValue,
        master_position_rad: masterPosition.trim() || null,
        disturbance_axis: disturbanceAxis === "" ? null : Number(disturbanceAxis),
        disturbance_torque_nm: disturbanceAxis === "" ? null : disturbanceTorque.trim(),
        fault_axis: faultAxis === "" ? null : Number(faultAxis),
        fault: faultAxis === "" ? "" : faultType,
        coupling: true,
        seed: seedInteger,
      }) as Record<string, any>;
      setMultiaxisResult(response);
      setResult(response);
      setMessage("Simulación multieje completada; resultados listos para guardar.");
      onMultiaxisFrame?.(response.axes ?? [], { applicationId: selected.record_id, trace: response.trace, trace_sha256: response.trace_sha256 });
    } catch (failure) { setError(failure instanceof Error ? failure.message : "Simulación multieje rechazada"); }
    finally { setBusy(false); }
  };

  return (
    <section className="panel" aria-label="Aplicaciones industriales" style={{ marginTop: 16 }}>
      <header className="panel-header">
        <div><h3>Aplicaciones industriales</h3><p className="muted">Campos dinámicos por tipo · envolvente · multieje · vínculo con máquinas</p></div>
        {result?.load_model?.law ? <Badge tone="neutral">{result.load_model.law}</Badge> : null}
      </header>
      {error ? <Banner tone="critical" title="Aplicaciones" detail={error} /> : null}
      {message ? <Banner tone="good" title="Aplicaciones" detail={message} /> : null}
      {!hasContext ? <Banner tone="warning" title="Proyecto sin equipo" detail="Añada instalación y equipo al proyecto antes de crear aplicaciones." /> : null}
      <FieldGrid columns={4}>
        <SelectField label="Tipo de aplicación" value={kind} onChange={changeKind} options={Object.keys(SCHEMAS).map((item) => ({ value: item, label: item }))} />
        <TextField label="Identificador" value={applicationId} onChange={setApplicationId} />
        <SelectField label="Instalación" value={installationId} onChange={setInstallationId} options={installations.map((item: any) => ({ value: item.installation_id, label: item.name || item.installation_id }))} />
        <SelectField label="Equipo" value={assetId} onChange={(value) => { setAssetId(value); const asset = assets.find((item: any) => item.asset_id === value); setAxisId(asset?.axis_ids?.[0] ?? ""); }} options={assets.map((item: any) => ({ value: item.asset_id, label: item.name || item.asset_id }))} />
        <SelectField label="Eje" value={axisId} onChange={setAxisId} options={[{ value: "", label: "Sin eje" }, ...axisOptions.map((axis: string) => ({ value: axis, label: axis }))]} />
        <SelectField label="Familia" value={family} onChange={changeFamily} options={[...new Set(families.map((item) => item.family))].map((item) => ({ value: item, label: item }))} />
        <SelectField label="Variante" value={variant} onChange={(value) => { setVariant(value); setModelId(`b7:${family}/${value}`); }} options={familiesFor.map((item) => ({ value: item.variant, label: item.label || item.variant }))} />
        <TextField label="Referencia de modelo" value={modelId} onChange={setModelId} />
        <SelectField label="Escenario" value={scenarioId} onChange={setScenarioId} options={[{ value: "", label: "Sin escenario" }, ...scenarios.map((item: any) => ({ value: item.id, label: `${item.id} · r${item.revision}` }))]} />
        <ValueField label="Semilla" value={seed} unit="1" step="1" min="0" onChange={setSeed} />
        <SelectField label="Modo de dato" value={dataMode} onChange={setDataMode} options={[{ value: "simulado", label: "Simulado" }, { value: "declarado", label: "Declarado" }, { value: "fisico", label: "Físico" }]} />
        <SelectField label="Dominio de reloj" value={clockDomain} onChange={setClockDomain} options={[{ value: "simulated", label: "Simulado" }, { value: "real", label: "Real" }, { value: "accelerated", label: "Acelerado" }, { value: "paused", label: "Pausado" }]} />
      </FieldGrid>
      <fieldset className="form-section"><legend>Parámetros de {kind}</legend>
        <FieldGrid columns={4}>
          {(SCHEMAS[kind] ?? []).map((field) => (
            <ValueField key={field.key} label={field.label} unit={field.unit} step={field.step} min={field.min}
              value={parameters[field.key] ?? ""} onChange={(value) => setParameters({ ...parameters, [field.key]: value })} />
          ))}
        </FieldGrid>
        <TextField label="Interbloqueos (separados por coma)" value={interlocks} onChange={setInterlocks} />
      </fieldset>
      <fieldset className="form-section"><legend>Envolvente operativa</legend>
        <FieldGrid columns={4}>
          <ValueField label="Velocidad máxima" value={envelope.max_speed_rad_s} unit="rad/s" onChange={(value) => setEnvelope({ ...envelope, max_speed_rad_s: value })} />
          <ValueField label="Par máximo" value={envelope.max_torque_nm} unit="N*m" onChange={(value) => setEnvelope({ ...envelope, max_torque_nm: value })} />
          <ValueField label="Potencia máxima" value={envelope.max_power_w} unit="W" onChange={(value) => setEnvelope({ ...envelope, max_power_w: value })} />
          <ValueField label="Aceleración máxima" value={envelope.max_acceleration_rad_s2} unit="rad/s²" onChange={(value) => setEnvelope({ ...envelope, max_acceleration_rad_s2: value })} />
          <ValueField label="Temperatura mínima" value={envelope.temp_min_c} unit="°C" onChange={(value) => setEnvelope({ ...envelope, temp_min_c: value })} />
          <ValueField label="Temperatura máxima" value={envelope.temp_max_c} unit="°C" onChange={(value) => setEnvelope({ ...envelope, temp_max_c: value })} />
          <TextField label="Ciclo de servicio" value={envelope.duty_cycle} onChange={(value) => setEnvelope({ ...envelope, duty_cycle: value })} />
        </FieldGrid>
      </fieldset>
      {kind === "multi_axis" ? (
        <>
          <fieldset className="form-section" aria-label="Ejes multieje"><legend>Ejes y relaciones cinemáticas</legend>
            <table className="entity-table">
              <thead><tr><th>Eje</th><th>Inercia</th><th>Vel. máx</th><th>Par máx</th><th>Relación</th><th>Desfase</th><th>Límite seg.</th><th /></tr></thead>
              <tbody>
                {axes.map((axis, index) => (
                  <tr key={index}>
                    <td><input value={axis.axis_id} onChange={(event) => setAxes(axes.map((item, position) => position === index ? { ...item, axis_id: event.target.value } : item))} /></td>
                    <td><ValueField label="Inercia" value={axis.inertia_kg_m2} unit="kg*m²" onChange={(value) => setAxes(axes.map((item, position) => position === index ? { ...item, inertia_kg_m2: value } : item))} /></td>
                    <td><ValueField label="Vel. máx" value={axis.max_speed_rad_s} unit="rad/s" onChange={(value) => setAxes(axes.map((item, position) => position === index ? { ...item, max_speed_rad_s: value } : item))} /></td>
                    <td><ValueField label="Par máx" value={axis.max_torque_nm} unit="N*m" onChange={(value) => setAxes(axes.map((item, position) => position === index ? { ...item, max_torque_nm: value } : item))} /></td>
                    <td><ValueField label="Relación" value={axis.ratio} unit="1" onChange={(value) => setAxes(axes.map((item, position) => position === index ? { ...item, ratio: value } : item))} /></td>
                    <td><ValueField label="Desfase" value={axis.offset_rad} unit="rad" onChange={(value) => setAxes(axes.map((item, position) => position === index ? { ...item, offset_rad: value } : item))} /></td>
                    <td><ValueField label="Límite seg." value={axis.following_error_limit_rad} unit="rad" onChange={(value) => setAxes(axes.map((item, position) => position === index ? { ...item, following_error_limit_rad: value } : item))} /></td>
                    <td><button type="button" className="ghost" disabled={axes.length <= 2} onClick={() => setAxes(axes.filter((_, position) => position !== index))}>Quitar</button></td>
                  </tr>
                ))}
              </tbody>
            </table>
            <ActionRow>
              <button type="button" className="ghost" disabled={axes.length >= 8} onClick={() => setAxes([...axes, { axis_id: `axis-${axes.length + 1}`, inertia_kg_m2: "0.01", max_speed_rad_s: "10", max_torque_nm: "1", ratio: "1", offset_rad: "0", following_error_limit_rad: "0.05" }])}>Añadir eje</button>
            </ActionRow>
            <h4>Relaciones cinemáticas</h4>
            <div className="empty-state" hidden={relations.length > 0}>Sin relaciones explícitas; se usa acoplamiento flexible adyacente con la rigidez declarada.</div>
            <table className="entity-table">
              <thead><tr><th>Relación</th><th>Tipo</th><th>Maestro</th><th>Seguidor</th><th>Relación</th><th>Desfase</th><th>Rigidez</th><th>Amortiguamiento</th><th /></tr></thead>
              <tbody>
                {relations.map((relation, index) => (
                  <tr key={index}>
                    <td><input value={relation.relation_id} onChange={(event) => setRelations(relations.map((item, position) => position === index ? { ...item, relation_id: event.target.value } : item))} /></td>
                    <td><select value={relation.kind} onChange={(event) => setRelations(relations.map((item, position) => position === index ? { ...item, kind: event.target.value } : item))}>
                      <option value="rigid_gearing">rigid_gearing</option><option value="flexible_coupling">flexible_coupling</option>
                    </select></td>
                    <td><select value={relation.master_axis} onChange={(event) => setRelations(relations.map((item, position) => position === index ? { ...item, master_axis: event.target.value } : item))}>{axes.map((axis) => <option key={axis.axis_id} value={axis.axis_id}>{axis.axis_id}</option>)}</select></td>
                    <td><select value={relation.follower_axis} onChange={(event) => setRelations(relations.map((item, position) => position === index ? { ...item, follower_axis: event.target.value } : item))}>{axes.map((axis) => <option key={axis.axis_id} value={axis.axis_id}>{axis.axis_id}</option>)}</select></td>
                    <td><ValueField label="Relación" value={relation.ratio} unit="1" onChange={(value) => setRelations(relations.map((item, position) => position === index ? { ...item, ratio: value } : item))} /></td>
                    <td><ValueField label="Desfase" value={relation.offset_rad} unit="rad" onChange={(value) => setRelations(relations.map((item, position) => position === index ? { ...item, offset_rad: value } : item))} /></td>
                    <td><ValueField label="Rigidez" value={relation.stiffness_nm_rad} unit="N*m/rad" onChange={(value) => setRelations(relations.map((item, position) => position === index ? { ...item, stiffness_nm_rad: value } : item))} /></td>
                    <td><ValueField label="Amortiguamiento" value={relation.damping_nms_rad} unit="N*m*s/rad" onChange={(value) => setRelations(relations.map((item, position) => position === index ? { ...item, damping_nms_rad: value } : item))} /></td>
                    <td><button type="button" className="ghost" onClick={() => setRelations(relations.filter((_, position) => position !== index))}>Quitar</button></td>
                  </tr>
                ))}
              </tbody>
            </table>
            <ActionRow>
              <button type="button" className="ghost" onClick={() => setRelations([...relations, { relation_id: `rel-${relations.length + 1}`, kind: "flexible_coupling", master_axis: axes[0]?.axis_id ?? "", follower_axis: axes[1]?.axis_id ?? "", ratio: "1", offset_rad: "0", stiffness_nm_rad: parameters.coupling_stiffness_nm_rad ?? "10", damping_nms_rad: parameters.coupling_damping_nms_rad ?? "0.2" }])}>Añadir relación</button>
            </ActionRow>
          </fieldset>
          <fieldset className="form-section" aria-label="Simulación multieje"><legend>Simulación multieje y acoplamiento dinámico</legend>
            <FieldGrid columns={4}>
              <ValueField label="Velocidad maestra" value={masterRpm} unit="rpm" onChange={setMasterRpm} />
              <ValueField label="Duración" value={durationMs} unit="ms" step="1" min="1" onChange={setDurationMs} />
              <ValueField label="Posición maestra objetivo" value={masterPosition} unit="rad" onChange={setMasterPosition} hint="opcional" />
              <SelectField label="Eje de perturbación" value={disturbanceAxis} onChange={setDisturbanceAxis} options={[{ value: "", label: "Sin perturbación" }, ...axes.map((axis, index) => ({ value: String(index), label: axis.axis_id }))]} />
              <ValueField label="Par de perturbación" value={disturbanceTorque} unit="N*m" onChange={setDisturbanceTorque} />
              <SelectField label="Eje de falla" value={faultAxis} onChange={setFaultAxis} options={[{ value: "", label: "Sin falla" }, ...axes.map((axis, index) => ({ value: String(index), label: axis.axis_id }))]} />
              <SelectField label="Tipo de falla" value={faultType} onChange={setFaultType} options={["bus_undervoltage", "bus_overvoltage", "motor_overtemperature", "phase_loss", "encoder_loss"].map((item) => ({ value: item, label: item }))} />
            </FieldGrid>
            <ActionRow>
              <button type="button" disabled={busy || !canWrite || !selected || kind !== "multi_axis"} onClick={() => void simulateMultiaxis()}>Simular multieje acoplado</button>
              <button type="button" className="ghost" disabled={busy || !canWrite || !selected || !multiaxisResult} onClick={() => void save(true)}>Guardar configuración y resultados</button>
              {multiaxisResult ? <Badge tone={multiaxisResult.faulted ? "warning" : "good"}>{multiaxisResult.faulted ? `falla ${multiaxisResult.fault_axis}` : "sin falla"}</Badge> : null}
            </ActionRow>
            {multiaxisResult ? (
              <>
                <AxisChart trace={multiaxisResult.trace ?? []} />
                <FieldGrid columns={4}>
                  <div className="field"><span>Error máximo de seguimiento</span><strong>{multiaxisResult.maximum_position_error_rad}</strong><small className="muted">rad</small></div>
                  <div className="field"><span>Error máximo de relación</span><strong>{multiaxisResult.maximum_relation_error_rad}</strong><small className="muted">rad</small></div>
                  <div className="field"><span>SHA-256 de traza</span><strong className="mono">{String(multiaxisResult.trace_sha256 ?? "").slice(0, 20)}…</strong></div>
                  <div className="field"><span>Acoplamiento</span><strong>{multiaxisResult.coupling?.enabled ? "activo" : "inactivo"}</strong></div>
                </FieldGrid>
                <table className="entity-table">
                  <thead><tr><th>Eje</th><th>Relación</th><th>Desfase</th><th>Velocidad esperada</th><th>Observada</th></tr></thead>
                  <tbody>
                    {(multiaxisResult.analytical ?? []).map((row: any) => (
                      <tr key={row.axis_id}><td>{row.axis_id}</td><td>{row.ratio}</td><td>{row.offset_rad}</td><td>{row.expected_speed_rpm}</td><td>{row.observed_speed_rpm}</td></tr>
                    ))}
                  </tbody>
                </table>
                {multiaxisResult.coupling?.torque_saturated ? <Banner tone="warning" title="Par de acople saturado" detail="El par de acoplamiento alcanzó el límite numérico del simulador." /> : null}
              </>
            ) : null}
          </fieldset>
        </>
      ) : null}
      <ActionRow>
        <button type="button" disabled={busy || !canWrite || !hasContext} onClick={() => void create()}>Crear aplicación</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={() => void save(false)}>Guardar cambios</button>
        <button type="button" className="ghost" disabled={busy || !canWrite || !selected} onClick={() => void duplicate()}>Duplicar</button>
        <button type="button" disabled={busy || !selected} onClick={() => void evaluate()}>Evaluar carga</button>
        <button type="button" className="ghost" disabled={busy || !selected} onClick={() => void simulate("load")}>Simular carga</button>
        <button type="button" className="ghost" disabled={busy || !selected} onClick={() => void simulate("core")}>Simular máquina</button>
        <label className="field" style={{ maxWidth: 180 }}><span>Velocidad de evaluación</span><span className="field-row"><input type="number" value={speed} onChange={(event) => setSpeed(event.target.value)} /><span className="unit">rad/s</span></span></label>
      </ActionRow>
      <div style={{ display: "grid", gridTemplateColumns: "1fr 1fr", gap: 16, marginTop: 12 }}>
        <div>
          <h4>Aplicaciones del proyecto</h4>
          <div className="empty-state" hidden={applications.length > 0}>Sin aplicaciones.</div>
          <ul style={{ listStyle: "none", padding: 0 }}>
            {applications.map((item) => (
              <li key={item.record_id}><button type="button" className="tab" style={{ width: "100%", textAlign: "left" }} onClick={() => void openApplication(item.record_id)}>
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
                {result.trace_sha256 ? <tr><td>trace_sha256</td><td className="mono" colSpan={2}>{String(result.trace_sha256).slice(0, 24)}…</td></tr> : null}
              </tbody>
            </table>
          ) : <p className="muted">Sin resultado.</p>}
        </div>
      </div>
    </section>
  );
}
