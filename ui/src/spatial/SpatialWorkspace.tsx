import { useCallback, useEffect, useMemo, useRef, useState } from "react";
import { ControlCoreSpatial2D } from "./ControlCoreSpatial2D";
import {
  DocumentHistory,
  EditorError,
  addRouteWaypoint,
  alignPlacements,
  deletePlacements,
  distributePlacements,
  duplicatePlacements,
  movePlacements,
  rebindRoute,
  removeRouteWaypoint,
  renamePlacement,
  resizePlacement,
  rotatePlacements,
  setLayerLocked,
  setLayerVisibility,
  updateRouteWaypoint,
  type AlignMode,
  type SceneChange,
} from "./editor";
import { portsForSymbol } from "./catalog";
import {
  SpatialTelemetryAdapter,
  buildCommandIntent,
  type CommandIntent,
  type CommandRole,
  type SpatialAlarm,
} from "./dynamics";
import { AnimationEngine, AnimationPlayer, animationPatches, readingsFromSnapshot } from "./animation";
import {
  connectionReport,
  validateConnectivity,
  validateFunctionalReferences,
  type FunctionalTopologyPort,
} from "./connectivity";
import type {
  ControlCoreSpatial2DHandle,
  SpatialDocument,
  SpatialMode,
  SpatialPlacement,
  SpatialRoute,
  SpatialSelection,
  SymbolCatalog,
} from "./types";
import "./workspace.css";

export interface SpatialWorkspaceProps {
  document: SpatialDocument;
  catalog: SymbolCatalog;
  mode?: SpatialMode;
  height?: number | string;
  snapEnabled?: boolean;
  gridMm?: number;
  onChange?: (document: SpatialDocument, change: SceneChange) => void;
  onModeChange?: (mode: SpatialMode) => void;
  onSelectionChange?: (selection: SpatialSelection[]) => void;
  allowedModes?: SpatialMode[];
  topology?: FunctionalTopologyPort;
  telemetry?: SpatialTelemetryAdapter;
  telemetryTick?: number;
  alarms?: SpatialAlarm[];
  role?: CommandRole;
  onCommandIntent?: (intent: CommandIntent) => void;
}

type Gesture = { ids: string[]; before: SpatialDocument; mode: "move" | "resize" } | null;

export function SpatialWorkspace({
  document: incoming,
  catalog,
  mode = "edit",
  height = 620,
  snapEnabled = true,
  gridMm = 10,
  onChange,
  onModeChange,
  onSelectionChange,
  allowedModes = ["view", "edit", "operate", "simulate"],
  topology,
  telemetry,
  telemetryTick = 0,
  alarms = [],
  role = "operator",
  onCommandIntent,
}: SpatialWorkspaceProps) {
  const [current, setCurrent] = useState<SpatialDocument>(incoming);
  const [, setVersion] = useState(0);
  const [selection, setSelection] = useState<SpatialSelection[]>([]);
  const [snap, setSnap] = useState(snapEnabled);
  const [grid, setGrid] = useState(gridMm);
  const [message, setMessage] = useState("");
  const [connectivityMessage, setConnectivityMessage] = useState("");
  const [rebind, setRebind] = useState<{ end: "from" | "to"; placementId: string; portId: string }>({ end: "from", placementId: "", portId: "" });
  const componentRef = useRef<ControlCoreSpatial2DHandle | null>(null);
  const historyRef = useRef<DocumentHistory | null>(null);
  const engineRef = useRef<AnimationEngine | null>(null);
  const playerRef = useRef<AnimationPlayer | null>(null);
  const lastShownRef = useRef(-1);
  const [playback, setPlayback] = useState({ playing: false, rate: 1, sim_time_ms: 0 });
  if (!historyRef.current) historyRef.current = new DocumentHistory(incoming);
  if (!engineRef.current) {
    engineRef.current = new AnimationEngine(current);
    playerRef.current = new AnimationPlayer(engineRef.current, (frames, state) => {
      componentRef.current?.applyPatches(animationPatches(frames));
      const bucket = Math.floor(state.sim_time_ms / 250);
      if (bucket !== lastShownRef.current) {
        lastShownRef.current = bucket;
        setPlayback({ ...state });
      }
    });
  }
  const gestureRef = useRef<Gesture>(null);
  const lastEmitted = useRef<SpatialDocument>(incoming);
  const onChangeRef = useRef(onChange);
  onChangeRef.current = onChange;
  const selectionRef = useRef(selection);
  selectionRef.current = selection;

  useEffect(() => {
    if (incoming.integrity.digest === lastEmitted.current.integrity.digest && incoming.revision === lastEmitted.current.revision) return;
    historyRef.current = new DocumentHistory(incoming);
    lastEmitted.current = incoming;
    setCurrent(incoming);
    setVersion((value) => value + 1);
  }, [incoming]);

  useEffect(() => {
    const engine = new AnimationEngine(current);
    engineRef.current = engine;
    playerRef.current = new AnimationPlayer(engine, (frames, state) => {
      componentRef.current?.applyPatches(animationPatches(frames));
      const bucket = Math.floor(state.sim_time_ms / 250);
      if (bucket !== lastShownRef.current) {
        lastShownRef.current = bucket;
        setPlayback({ ...state });
      }
    });
    lastShownRef.current = -1;
    setPlayback({ playing: false, rate: 1, sim_time_ms: 0 });
  }, [current.spatial_id, current.revision]);

  const options = useMemo(() => ({ gridMm: grid, snap }), [grid, snap]);
  const connectivity = useMemo(() => connectionReport(current, catalog), [current, catalog]);
  const connectivityErrors = useMemo(() => validateConnectivity(current, catalog), [current, catalog]);

  useEffect(() => {
    if (!telemetry) return;
    telemetry.setAlarms(alarms);
    const apply = () => {
      const snapshot = telemetry.snapshot();
      if (engineRef.current) {
        engineRef.current.setReadings(readingsFromSnapshot(snapshot));
        const frames = engineRef.current.frame();
        componentRef.current?.applyPatches([...telemetry.patches(), ...animationPatches(frames)]);
      } else {
        componentRef.current?.applyPatches(telemetry.patches());
      }
    };
    apply();
    const timer = window.setInterval(apply, 50);
    return () => window.clearInterval(timer);
  }, [alarms, telemetry, telemetryTick]);

  useEffect(() => {
    if (!playback.playing || mode === "edit") return;
    let frame = 0;
    const loop = (time: number) => {
      playerRef.current?.tick(time);
      frame = window.requestAnimationFrame(loop);
    };
    frame = window.requestAnimationFrame(loop);
    return () => window.cancelAnimationFrame(frame);
  }, [playback.playing, mode]);

  const announce = useCallback((error: unknown) => {
    setMessage(error instanceof EditorError ? `${error.code}: ${error.message}` : error instanceof Error ? error.message : "Operación rechazada.");
  }, []);

  const apply = useCallback((document: SpatialDocument, change: SceneChange, commit = true) => {
    lastEmitted.current = document;
    setCurrent(document);
    onChangeRef.current?.(document, change);
    if (commit) {
      historyRef.current?.commit(document, change);
    }
    setVersion((value) => value + 1);
    setMessage("");
  }, []);

  const run = useCallback((operation: () => { document: SpatialDocument; change: SceneChange }) => {
    try {
      const result = operation();
      apply(result.document, result.change);
    } catch (error) {
      announce(error);
    }
  }, [apply, announce]);

  const selectedIds = selection.map((entry) => entry.item_id);
  const selectedPlacements = useMemo(
    () => selectedIds.map((id) => current.placements.find((placement) => placement.placement_id === id)).filter(Boolean) as SpatialPlacement[],
    [selectedIds, current],
  );
  const selectedReadings = useMemo(() => {
    if (!telemetry) return [];
    const ids = new Set(selectedIds);
    return telemetry.snapshot().filter((reading) => ids.has(reading.spatial_id));
  }, [telemetry, telemetryTick, selectedIds]);
  const selectedRoute = useMemo(() => {
    if (selectedIds.length !== 1) return null;
    return current.routes.find((route) => route.route_id === selectedIds[0]) || null;
  }, [selectedIds, current]);

  const handleSelection = useCallback((list: SpatialSelection[]) => {
    setSelection(list);
    onSelectionChange?.(list);
  }, [onSelectionChange]);

  const onEditStart = useCallback((detail: { item_id: string }) => {
    const ids = selectionRef.current.some((entry) => entry.item_id === detail.item_id)
      ? selectionRef.current.map((entry) => entry.item_id)
      : [detail.item_id];
    gestureRef.current = { ids, before: current, mode: "move" };
  }, [current]);

  const onEdit = useCallback((detail: { item_id: string; mode: "move" | "resize"; dxMm: number; dyMm: number; factor?: number }) => {
    try {
      const ids = gestureRef.current?.ids?.length ? gestureRef.current.ids : selectedIds;
      if (detail.mode === "resize") {
        const result = resizePlacement(current, detail.item_id, detail.factor ?? 1);
        apply(result.document, result.change, false);
      } else {
        const result = movePlacements(current, ids.length ? ids : [detail.item_id], detail.dxMm, detail.dyMm, options);
        apply(result.document, result.change, false);
      }
    } catch (error) {
      announce(error);
    }
  }, [announce, apply, current, options, selectedIds]);

  const onEditEnd = useCallback(() => {
    const gesture = gestureRef.current;
    gestureRef.current = null;
    if (!gesture) return;
    const changed = current.integrity.digest !== gesture.before.integrity.digest;
    if (changed) historyRef.current?.commit(current, { type: "gesture", ids: gesture.ids, origin: "human" });
    setVersion((value) => value + 1);
  }, [current]);

  const undo = useCallback(() => {
    const next = historyRef.current?.undo();
    if (!next) return;
    lastEmitted.current = next;
    setCurrent(next);
    onChangeRef.current?.(next, { type: "undo", ids: [], origin: "human" });
    setVersion((value) => value + 1);
  }, []);

  const redo = useCallback(() => {
    const next = historyRef.current?.redo();
    if (!next) return;
    lastEmitted.current = next;
    setCurrent(next);
    onChangeRef.current?.(next, { type: "redo", ids: [], origin: "human" });
    setVersion((value) => value + 1);
  }, []);

  useEffect(() => {
    const node = document.getElementById("cc-spatial-workspace") || window;
    const onKey = (event: KeyboardEvent) => {
      const target = event.target as HTMLElement | null;
      if (target && ["INPUT", "SELECT", "TEXTAREA"].includes(target.tagName)) return;
      if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === "z") {
        event.preventDefault();
        if (event.shiftKey) redo(); else undo();
        return;
      }
      if (event.key === "Delete" && selectionRef.current.length) {
        event.preventDefault();
        run(() => deletePlacements(current, selectionRef.current.map((entry) => entry.item_id)));
        return;
      }
      if (event.key.toLowerCase() === "r" && selectionRef.current.length) {
        event.preventDefault();
        run(() => rotatePlacements(current, selectionRef.current.map((entry) => entry.item_id), event.shiftKey ? -90 : 90));
        return;
      }
      if ((event.ctrlKey || event.metaKey) && event.key.toLowerCase() === "d" && selectionRef.current.length) {
        event.preventDefault();
        run(() => duplicatePlacements(current, selectionRef.current.map((entry) => entry.item_id)));
      }
    };
    node.addEventListener("keydown", onKey as EventListener);
    return () => node.removeEventListener("keydown", onKey as EventListener);
  }, [current, redo, run, undo]);

  const rotate = (delta: number) => run(() => rotatePlacements(current, selectedIds, delta, options));
  const align = (mode: AlignMode) => run(() => alignPlacements(current, selectedIds, mode));
  const duplicate = () => run(() => duplicatePlacements(current, selectedIds));
  const remove = () => run(() => deletePlacements(current, selectedIds));
  const toggleLayer = (layerId: string, visible: boolean) => run(() => setLayerVisibility(current, layerId, visible));
  const lockLayer = (layerId: string, locked: boolean) => run(() => setLayerLocked(current, layerId, locked));

  const togglePlayback = () => {
    const player = playerRef.current;
    if (!player) return;
    const next = playback.playing ? player.pause() : player.play();
    setPlayback({ ...next, sim_time_ms: player.engine.timeMs });
  };
  const changeRate = (rate: number) => {
    const player = playerRef.current;
    if (!player) return;
    setPlayback({ ...player.setRate(rate), sim_time_ms: player.engine.timeMs });
  };
  const stepAnimation = (dtMs: number) => {
    const player = playerRef.current;
    if (!player) return;
    player.step(dtMs);
    setPlayback({ ...player.state });
  };
  const resetAnimation = () => {
    const player = playerRef.current;
    if (!player) return;
    player.engine.reset();
    player.seek(0);
    setPlayback({ ...player.state });
  };

  const updatePlacementField = (placement: SpatialPlacement, field: "x" | "y" | "rotation" | "label", value: string) => {
    if (field === "label") {
      run(() => renamePlacement(current, placement.placement_id, value));
      return;
    }
    if (field === "rotation") {
      const target = Number(value);
      if (!Number.isFinite(target)) return;
      run(() => rotatePlacements(current, [placement.placement_id], target - placement.rotation_deg, { ...options, snap: false }));
      return;
    }
    const target = Number(value);
    if (!Number.isFinite(target)) return;
    const delta = target - placement.anchor_mm[field];
    run(() => movePlacements(current, [placement.placement_id], field === "x" ? delta : 0, field === "y" ? delta : 0, { ...options, snap: false }));
  };

  const updateRoutePoint = (route: SpatialRoute, index: number, axis: "x" | "y", value: string) => {
    const numeric = Number(value);
    if (!Number.isFinite(numeric)) return;
    const point = { ...route.waypoints_mm[index], [axis]: numeric };
    run(() => updateRouteWaypoint(current, route.route_id, index, point, options));
  };

  const routePorts = useMemo(() => {
    if (!rebind.placementId) return [];
    const placement = current.placements.find((entry) => entry.placement_id === rebind.placementId);
    return portsForSymbol(catalog, placement?.symbol_id || placement?.catalog_ref);
  }, [catalog, current, rebind.placementId]);

  const applyRebind = () => {
    if (!selectedRoute || !rebind.placementId || !rebind.portId) return;
    run(() => rebindRoute(current, catalog, selectedRoute.route_id, rebind.end, rebind.placementId, rebind.portId));
  };

  return (
    <section className="cc-ws" id="cc-spatial-workspace" tabIndex={0} aria-label="Editor de estación espacial">
      <div className="cc-ws-toolbar" role="toolbar" aria-label="Herramientas de edición">
        <label className="cc-ws-field">Modo
          <select value={mode} onChange={(event) => onModeChange?.(event.target.value as SpatialMode)}>
            <option value="view" disabled={!allowedModes.includes("view")}>Visualización</option>
            <option value="edit" disabled={!allowedModes.includes("edit")}>Edición</option>
            <option value="operate" disabled={!allowedModes.includes("operate")}>Operación</option>
            <option value="simulate" disabled={!allowedModes.includes("simulate")}>Simulación</option>
          </select>
        </label>
        <button type="button" onClick={undo} disabled={!historyRef.current?.canUndo}>Deshacer</button>
        <button type="button" onClick={redo} disabled={!historyRef.current?.canRedo}>Rehacer</button>
        <span className="cc-ws-sep" />
        <button type="button" onClick={() => rotate(90)} disabled={!selectedPlacements.length || mode !== "edit"}>Rotar +90°</button>
        <button type="button" onClick={() => rotate(-90)} disabled={!selectedPlacements.length || mode !== "edit"}>Rotar −90°</button>
        <button type="button" onClick={duplicate} disabled={!selectedPlacements.length || mode !== "edit"}>Duplicar</button>
        <button type="button" onClick={remove} disabled={!selection.length || mode !== "edit"}>Eliminar</button>
        <span className="cc-ws-sep" />
        <button type="button" onClick={() => align("left")} disabled={selectedPlacements.length < 2 || mode !== "edit"}>Izquierda</button>
        <button type="button" onClick={() => align("center_x")} disabled={selectedPlacements.length < 2 || mode !== "edit"}>Centro X</button>
        <button type="button" onClick={() => align("top")} disabled={selectedPlacements.length < 2 || mode !== "edit"}>Arriba</button>
        <button type="button" onClick={() => run(() => distributePlacements(current, selectedIds, "x"))} disabled={selectedPlacements.length < 3 || mode !== "edit"}>Distribuir X</button>
        <span className="cc-ws-sep" />
        <label className="cc-ws-field"><input type="checkbox" checked={snap} onChange={(event) => setSnap(event.target.checked)} /> Rejilla</label>
        <label className="cc-ws-field">mm
          <select value={grid} onChange={(event) => setGrid(Number(event.target.value))}>
            <option value={1}>1</option><option value={10}>10</option><option value={100}>100</option>
          </select>
        </label>
        <button type="button" onClick={() => componentRef.current?.fit()}>Ajustar</button>
        <button type="button" onClick={() => componentRef.current?.zoomIn()}>+</button>
        <button type="button" onClick={() => componentRef.current?.zoomOut()}>−</button>
        <span className="cc-ws-sep" />
        <button type="button" onClick={togglePlayback} disabled={mode === "edit"} aria-pressed={playback.playing}>
          {playback.playing ? "Pausar" : "Reproducir"}
        </button>
        <button type="button" onClick={() => stepAnimation(100)} disabled={mode === "edit"}>Paso 100 ms</button>
        <button type="button" onClick={resetAnimation} disabled={mode === "edit"}>Reiniciar</button>
        <label className="cc-ws-field">Velocidad
          <select value={playback.rate} onChange={(event) => changeRate(Number(event.target.value))} disabled={mode === "edit"}>
            <option value={0.5}>0,5×</option><option value={1}>1×</option><option value={2}>2×</option><option value={4}>4×</option>
          </select>
        </label>
        <span className="cc-ws-muted" aria-live="polite">t = {(playback.sim_time_ms / 1000).toFixed(2)} s</span>
      </div>

      <div className="cc-ws-body">
        <div className="cc-ws-canvas" style={{ height }}>
          <ControlCoreSpatial2D
            ref={componentRef}
            document={current}
            catalog={catalog}
            mode={mode}
            height={height}
            onSelectionListChange={handleSelection}
            onEditStart={onEditStart}
            onEdit={onEdit}
            onEditEnd={onEditEnd}
            onDiagnostic={(entry) => { if (entry.severity === "error") setMessage(`${entry.code}: ${entry.message}`); }}
          />
        </div>
        <aside className="cc-ws-sidebar" aria-label="Propiedades y capas">
          <h3>Selección ({selection.length})</h3>
          {selection.length === 0 ? <p className="cc-ws-muted">Seleccione equipos, rutas o use la marquesina en vacío.</p> : null}
          {selectedPlacements.length === 1 ? (
            <div className="cc-ws-props">
              <label>Etiqueta<input value={String(selectedPlacements[0].metadata?.label || "")} onChange={(event) => updatePlacementField(selectedPlacements[0], "label", event.target.value)} /></label>
              <label>X mm<input type="number" value={selectedPlacements[0].anchor_mm.x} onChange={(event) => updatePlacementField(selectedPlacements[0], "x", event.target.value)} /></label>
              <label>Y mm<input type="number" value={selectedPlacements[0].anchor_mm.y} onChange={(event) => updatePlacementField(selectedPlacements[0], "y", event.target.value)} /></label>
              <label>Rotación °<input type="number" value={selectedPlacements[0].rotation_deg} onChange={(event) => updatePlacementField(selectedPlacements[0], "rotation", event.target.value)} /></label>
              <div className="cc-ws-muted">Símbolo: {selectedPlacements[0].symbol_id}</div>
              <div className="cc-ws-muted">Capa: {selectedPlacements[0].layer_id}</div>
              {selectedReadings.map((reading) => (
                <div key={`${reading.spatial_id}:${reading.quantity}`} className={`cc-ws-reading is-${reading.status}`}>
                  {reading.quantity}: {reading.value === null ? "— sin datos" : `${reading.value} ${reading.unit}`} · {reading.status}
                </div>
              ))}
              {mode === "operate" || mode === "simulate" ? (
                <div className="cc-ws-commands">
                  {(current.bindings.controls.find((entry) => entry.spatial_id === selectedPlacements[0].placement_id)?.commands || []).map((command) => (
                    <button type="button" key={command} onClick={() => {
                      try {
                        const intent = buildCommandIntent(current, selection[0], command, mode, role);
                        onCommandIntent?.(intent);
                      } catch (error) {
                        setMessage(error instanceof Error ? error.message : "Comando rechazado.");
                      }
                    }}>{command}</button>
                  ))}
                </div>
              ) : <div className="cc-ws-muted">Los mandos se habilitan en operación o simulación.</div>}
            </div>
          ) : null}
          {selectedRoute ? (
            <div className="cc-ws-props">
              <h4>Ruta {selectedRoute.route_id}</h4>
              <div className="cc-ws-muted">{selectedRoute.domain} / {selectedRoute.connection_type}</div>
              {selectedRoute.waypoints_mm.map((point, index) => (
                <div className="cc-ws-point" key={`${selectedRoute.route_id}:${index}`}>
                  <span>{index}</span>
                  <input type="number" aria-label={`Punto ${index} X`} value={point.x} onChange={(event) => updateRoutePoint(selectedRoute, index, "x", event.target.value)} />
                  <input type="number" aria-label={`Punto ${index} Y`} value={point.y} onChange={(event) => updateRoutePoint(selectedRoute, index, "y", event.target.value)} />
                  <button type="button" disabled={index === 0 || index === selectedRoute.waypoints_mm.length - 1} onClick={() => run(() => removeRouteWaypoint(current, selectedRoute.route_id, index))}>×</button>
                </div>
              ))}
              <button type="button" onClick={() => run(() => addRouteWaypoint(current, selectedRoute.route_id, selectedRoute.waypoints_mm.length - 1, selectedRoute.waypoints_mm[selectedRoute.waypoints_mm.length - 1]))}>Añadir punto</button>
              <h4>Reasignar extremo</h4>
              <label>Extremo
                <select value={rebind.end} onChange={(event) => setRebind({ ...rebind, end: event.target.value as "from" | "to" })}>
                  <option value="from">Desde</option><option value="to">Hasta</option>
                </select>
              </label>
              <label>Colocación
                <select value={rebind.placementId} onChange={(event) => setRebind({ ...rebind, placementId: event.target.value, portId: "" })}>
                  <option value="">—</option>
                  {current.placements.map((placement) => <option key={placement.placement_id} value={placement.placement_id}>{placement.placement_id}</option>)}
                </select>
              </label>
              <label>Puerto
                <select value={rebind.portId} onChange={(event) => setRebind({ ...rebind, portId: event.target.value })}>
                  <option value="">—</option>
                  {routePorts.map((port) => <option key={port.port_id} value={port.port_id}>{port.port_id} ({port.domain})</option>)}
                </select>
              </label>
              <button type="button" onClick={applyRebind} disabled={!rebind.placementId || !rebind.portId}>Reasignar y validar</button>
            </div>
          ) : null}

          <h3>Conectividad</h3>
          <div className="cc-ws-muted">
            {connectivity.routes} rutas · E {connectivity.by_domain.electrical} / M {connectivity.by_domain.mechanical} / C {connectivity.by_domain.communication}
          </div>
          <div className="cc-ws-muted">{connectivity.ports_used} puertos · {connectivity.functional_refs} referencias · {connectivityErrors.length} diagnósticos</div>
          {connectivityErrors.slice(0, 4).map((entry) => (
            <div className="cc-ws-message" key={`${entry.code}:${entry.item_id || entry.path}`}>{entry.code}: {entry.message}</div>
          ))}
          {topology ? (
            <button type="button" onClick={async () => {
              const diagnostics = await validateFunctionalReferences(current, topology, { strict: false });
              setConnectivityMessage(diagnostics.length ? `${diagnostics.length} referencias no resueltas` : "Referencias funcionales verificadas");
            }}>Verificar topología funcional</button>
          ) : null}
          {connectivityMessage ? <div className="cc-ws-muted">{connectivityMessage}</div> : null}

          <h3>Capas</h3>
          <ul className="cc-ws-layers">
            {current.layers.map((layer) => (
              <li key={layer.layer_id}>
                <label><input type="checkbox" checked={layer.visible} onChange={(event) => toggleLayer(layer.layer_id, event.target.checked)} /> {layer.name}</label>
                <label title="Bloquear capa"><input type="checkbox" checked={layer.locked} onChange={(event) => lockLayer(layer.layer_id, event.target.checked)} /> 🔒</label>
              </li>
            ))}
          </ul>
          <h3>Historial</h3>
          <div className="cc-ws-muted">{historyRef.current?.depth ?? 0}/100 pasos · {(historyRef.current?.estimateBytes() ?? 0) / 1024 | 0} KiB</div>
          {message ? <div role="status" className="cc-ws-message">{message}</div> : null}
        </aside>
      </div>
    </section>
  );
}

export default SpatialWorkspace;
