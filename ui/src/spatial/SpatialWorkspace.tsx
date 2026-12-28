import { useCallback, useEffect, useMemo, useRef, useState, type CSSProperties } from "react";
import { parseFiniteInput } from "../format";
import { ControlCoreSpatial2D } from "./ControlCoreSpatial2D";
import {
  DocumentHistory,
  EditorError,
  addRoute,
  addRouteWaypoint,
  alignPlacements,
  deletePlacements,
  distributePlacements,
  duplicatePlacements,
  insertPlacement,
  movePlacements,
  rebindRoute,
  removeRelation,
  removeRouteWaypoint,
  removeTelemetryBinding,
  removeVisualBinding,
  renamePlacement,
  resizePlacement,
  resizePlacementTo,
  rotatePlacements,
  setLayerLocked,
  setLayerVisibility,
  setSpatialReferences,
  updateRouteWaypoint,
  upsertRelation,
  upsertTelemetryBinding,
  upsertVisualBinding,
  type AlignMode,
  type SceneChange,
} from "./editor";
import { portsForSymbol } from "./catalog";
import { VISUAL_MAGNITUDES, visualPartsFor, validateVisualBindings } from "./physical-bindings";
import { validateRelationRules } from "./composition";
import {
  SpatialTelemetryAdapter,
  buildCommandIntent,
  formatReadingValue,
  type CommandIntent,
  type CommandRole,
  type SpatialAlarm,
  type TelemetryReading,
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
  RelationKind,
  SpatialDocument,
  SpatialMode,
  SpatialPlacement,
  SpatialRoute,
  SpatialSelection,
  SymbolCatalog,
  SymbolPrimitive,
  VisualBinding,
  VisualProperty,
} from "./types";
import { BrandMark, Icon } from "../components";
import { DEFAULT_PANEL_PREFERENCES, usePanelPreferences, type PanelPreferences } from "../usePanelPreferences";
import { PanelResizer, clampPanelWidth, useContainerWidth } from "../PanelResizer";
import "./workspace.css";

const SPATIAL_PANEL_DEFAULTS: PanelPreferences = { ...DEFAULT_PANEL_PREFERENCES, rightWidth: 320 };
const SPATIAL_RIGHT_MIN = 240;
const SPATIAL_RIGHT_MAX = 520;
const SPATIAL_MAIN_MIN = 340;
const SPATIAL_LIBRARY_WIDTH = 232;

type ViewMode = "2d" | "iso" | "compare";
type CameraMode = "overview" | "detail";
type CameraViewport = { scale: number; tx: number; ty: number };

const CAMERA_TWEEN_MS = 650;
const REC_CONTROLS_IDLE_MS = 1500;
const REC_HINT_MS = 2800;
const REC_TELEMETRY_LIMIT = 4;

const QUANTITY_LABELS: Record<string, string> = {
  shaft_speed_rpm: "Velocidad de eje",
  flow_l_min: "Caudal",
  velocity_mm_s: "Velocidad",
  position_mm: "Posición X",
  position_y_mm: "Posición Y",
  pressure_bar: "Presión",
  operating_state: "Estado",
};

const REC_STATUS_LABELS: Record<string, string> = {
  valid: "válida",
  stale: "obsoleta",
  invalid: "inválida",
  unknown: "sin datos",
};

function quantityLabel(quantity: string): string {
  return QUANTITY_LABELS[quantity] || quantity.replace(/_/g, " ");
}

function easeInOutCubic(t: number): number {
  return t < 0.5 ? 4 * t * t * t : 1 - Math.pow(-2 * t + 2, 3) / 2;
}

function interpolateViewport(from: CameraViewport, to: CameraViewport, t: number): CameraViewport {
  return {
    scale: from.scale * Math.pow(to.scale / from.scale, t),
    tx: from.tx + (to.tx - from.tx) * t,
    ty: from.ty + (to.ty - from.ty) * t,
  };
}

function overviewFitPadding(recording: boolean): number {
  return recording ? 96 : 48;
}

function detailPadding(viewMode: ViewMode, recording: boolean): number {
  if (recording) return viewMode === "compare" ? 0.15 : 0.19;
  return viewMode === "compare" ? 0.12 : 0.16;
}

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
  projects?: Array<{ id: string; label: string; create: () => SpatialDocument }>;
  sequences?: Array<{ id: string; label: string }>;
  scenarios?: Array<{ id: string; label: string }>;
  onProjectLoad?: (projectId: string) => void;
  presentation?: boolean;
  onPresentationChange?: (presenting: boolean) => void;
  autoPlay?: boolean;
  panelPreferencesScope?: string;
}

type Gesture = { ids: string[]; before: SpatialDocument; mode: "move" | "resize" } | null;

const PREVIEW_CATEGORY_COLORS: Record<string, string> = {
  motor: "#63b3e8", drive: "#e0b25e", supply: "#e58a8a", sensor: "#8fd0f2",
  controller: "#b3a6ee", load: "#6bd1c3", protection: "#efb44f", connectivity: "#9fb2c4",
  transmission: "#c49aee", fluid: "#4fc9dc", conveying: "#7bd69b", air: "#84c8ee",
  lifting: "#e8c15c", pneumatic: "#a6c4dd", winding: "#e39ac9", motion: "#9cc0e0",
};
const PREVIEW_NEUTRAL = "#9fb2c4";
const PREVIEW_STROKE = "#d6e4f0";
const PREVIEW_CONTRAST = "#f4fbff";

function previewColor(value: string | undefined, fallback: string, body: string): string {
  if (!value) return fallback;
  if (value === "body") return body;
  if (value === "stroke") return PREVIEW_STROKE;
  if (value === "contrast") return PREVIEW_CONTRAST;
  if (value === "none" || value === "transparent") return "none";
  return value;
}

function SymbolPreview({ primitives, label, category }: { primitives: SymbolPrimitive[]; label: string; category?: string }) {
  const body = (category && PREVIEW_CATEGORY_COLORS[category]) || PREVIEW_NEUTRAL;
  return (
    <svg viewBox="-380 -280 760 560" role="img" aria-label={label} className="cc-ws-preview">
      {primitives.map((primitive, index) => {
        const strokeWidth = (("strokeWidth" in primitive && primitive.strokeWidth) || 8) * 1.6;
        if (primitive.type === "rect") return <rect key={index} x={primitive.x} y={primitive.y} width={primitive.width} height={primitive.height} rx={primitive.rx || 0} fill={previewColor(primitive.fill, "none", body)} stroke={previewColor(primitive.stroke, "none", body)} strokeWidth={strokeWidth} />;
        if (primitive.type === "circle") return <circle key={index} cx={primitive.cx} cy={primitive.cy} r={primitive.r} fill={previewColor(primitive.fill, "none", body)} stroke={previewColor(primitive.stroke, "none", body)} strokeWidth={strokeWidth} />;
        if (primitive.type === "line") return <line key={index} x1={primitive.x1} y1={primitive.y1} x2={primitive.x2} y2={primitive.y2} stroke={previewColor(primitive.stroke, "none", body)} strokeWidth={strokeWidth} strokeLinecap="round" />;
        if (primitive.type === "polyline") return <polyline key={index} points={primitive.points.map((point) => point.join(",")).join(" ")} fill="none" stroke={previewColor(primitive.stroke, "none", body)} strokeWidth={strokeWidth} strokeLinejoin="round" />;
        if (primitive.type === "polygon") return <polygon key={index} points={primitive.points.map((point) => point.join(",")).join(" ")} fill={previewColor(primitive.fill, "none", body)} stroke={previewColor(primitive.stroke, "none", body)} strokeWidth={strokeWidth} />;
        if (primitive.type === "path") return <path key={index} d={primitive.d} fill={previewColor(primitive.fill, "none", body)} stroke={previewColor(primitive.stroke, "none", body)} strokeWidth={strokeWidth} strokeLinecap="round" />;
        return <text key={index} x={primitive.x} y={primitive.y} textAnchor="middle" dominantBaseline="middle" fontSize={primitive.size || 120} fill={previewColor(primitive.fill, body, body)}>{primitive.text}</text>;
      })}
    </svg>
  );
}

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
  projects = [],
  sequences = [],
  scenarios = [],
  onProjectLoad,
  presentation: presentationProp,
  onPresentationChange,
  autoPlay = false,
  panelPreferencesScope,
}: SpatialWorkspaceProps) {
  const [current, setCurrent] = useState<SpatialDocument>(incoming);
  const [, setVersion] = useState(0);
  const [selection, setSelection] = useState<SpatialSelection[]>([]);
  const [snap, setSnap] = useState(snapEnabled);
  const [grid, setGrid] = useState(gridMm);
  const [message, setMessage] = useState("");
  const [connectivityMessage, setConnectivityMessage] = useState("");
  const [rebind, setRebind] = useState<{ end: "from" | "to"; placementId: string; portId: string }>({ end: "from", placementId: "", portId: "" });
  const [libraryQuery, setLibraryQuery] = useState("");
  const [libraryGroup, setLibraryGroup] = useState("all");
  const [panelPreferences, setPanelPreferences] = usePanelPreferences(panelPreferencesScope, SPATIAL_PANEL_DEFAULTS);
  const [localPresentation, setLocalPresentation] = useState(false);
  const [viewMode, setViewMode] = useState<ViewMode>("2d");
  const [viewportInfo, setViewportInfo] = useState({ scale: 1, lod: 3 });
  const [isoViewportInfo, setIsoViewportInfo] = useState({ scale: 1, lod: 3 });
  const presentation = presentationProp ?? localPresentation;
  const libraryVisible = !presentation && panelPreferences.left;
  const inspectorMode = presentation ? "hidden" : panelPreferences.right;
  const [bodyRef, bodyWidth] = useContainerWidth<HTMLDivElement>();
  const spatialRightMinMain = SPATIAL_MAIN_MIN + (libraryVisible ? SPATIAL_LIBRARY_WIDTH : 0);
  const rightWidth = clampPanelWidth(panelPreferences.rightWidth, bodyWidth, {
    min: SPATIAL_RIGHT_MIN,
    max: SPATIAL_RIGHT_MAX,
    minMain: spatialRightMinMain,
  });
  const wasPresenting = useRef(false);
  const [recording, setRecording] = useState(false);
  const [recControlsVisible, setRecControlsVisible] = useState(false);
  const [recHintVisible, setRecHintVisible] = useState(false);
  const [cameraMode, setCameraMode] = useState<CameraMode>("overview");
  const [followEnabled, setFollowEnabled] = useState(false);
  const [reducedMotion, setReducedMotion] = useState(() =>
    typeof window !== "undefined" && typeof window.matchMedia === "function"
      ? window.matchMedia("(prefers-reduced-motion: reduce)").matches
      : false,
  );
  const cameraModeRef = useRef<CameraMode>("overview");
  const cameraFocusRef = useRef<string[]>([]);
  const cameraAnimationsRef = useRef<{ "2d"?: number; iso?: number }>({});
  const recHideTimerRef = useRef<number | null>(null);
  const recHintTimerRef = useRef<number | null>(null);
  const recBarRef = useRef<HTMLDivElement | null>(null);
  const recKeyboardRef = useRef(false);
  const [routeForm, setRouteForm] = useState({ fromPlacement: "", fromPort: "", toPlacement: "", toPort: "" });
  const [relationForm, setRelationForm] = useState({ kind: "coupling" as RelationKind, toPlacement: "", ratio: 1, unit: "ratio", sign: 1 as 1 | -1 });
  const [bindingForm, setBindingForm] = useState({
    property: "rotation" as VisualProperty,
    partId: "",
    quantity: "shaft_angle_deg",
    unit: "deg",
    integration: "direct" as "direct" | "integrate",
    sign: 1 as 1 | -1,
    scale: 1,
    offset: 0,
    staleAfterMs: 1000,
  });
  const [telemetryForm, setTelemetryForm] = useState({ quantity: "shaft_angle_deg", unit: "deg", source: "B43", staleAfterMs: 1000 });
  const component2DRef = useRef<ControlCoreSpatial2DHandle | null>(null);
  const componentIsoRef = useRef<ControlCoreSpatial2DHandle | null>(null);
  const selectionMirror = useRef<SpatialSelection[]>([]);
  const cancelCameraAnimations = () => {
    for (const key of ["2d", "iso"] as const) {
      const frame = cameraAnimationsRef.current[key];
      if (frame !== undefined) window.cancelAnimationFrame(frame);
    }
    cameraAnimationsRef.current = {};
  };
  const applyPatchesToViews = (patches: Parameters<ControlCoreSpatial2DHandle["applyPatches"]>[0]) => {
    component2DRef.current?.applyPatches(patches);
    componentIsoRef.current?.applyPatches(patches);
  };
  const fitViews = () => {
    cancelCameraAnimations();
    cameraFocusRef.current = [];
    cameraModeRef.current = "overview";
    setCameraMode("overview");
    setFollowEnabled(false);
    component2DRef.current?.fit();
    componentIsoRef.current?.fit();
  };
  const zoomInViews = () => {
    cancelCameraAnimations();
    component2DRef.current?.zoomIn();
    componentIsoRef.current?.zoomIn();
  };
  const zoomOutViews = () => {
    cancelCameraAnimations();
    component2DRef.current?.zoomOut();
    componentIsoRef.current?.zoomOut();
  };
  const historyRef = useRef<DocumentHistory | null>(null);
  const engineRef = useRef<AnimationEngine | null>(null);
  const playerRef = useRef<AnimationPlayer | null>(null);
  const lastShownRef = useRef(-1);
  const [playback, setPlayback] = useState({ playing: false, rate: 1, sim_time_ms: 0 });
  if (!historyRef.current) historyRef.current = new DocumentHistory(incoming);
  if (!engineRef.current) {
    engineRef.current = new AnimationEngine(current);
    playerRef.current = new AnimationPlayer(engineRef.current, (frames, state) => {
      applyPatchesToViews(animationPatches(frames));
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

  const activeCameraViews = () => {
    const views: Array<{ key: "2d" | "iso"; handle: ControlCoreSpatial2DHandle | null }> = [];
    if (viewMode !== "iso") views.push({ key: "2d", handle: component2DRef.current });
    if (viewMode !== "2d") views.push({ key: "iso", handle: componentIsoRef.current });
    return views;
  };
  const animateHandle = (key: "2d" | "iso", handle: ControlCoreSpatial2DHandle, target: CameraViewport, duration: number) => {
    const existing = cameraAnimationsRef.current[key];
    if (existing !== undefined) window.cancelAnimationFrame(existing);
    const from = handle.getViewport();
    if (duration <= 0 || reducedMotion) {
      delete cameraAnimationsRef.current[key];
      handle.setViewport(target);
      return;
    }
    const started = performance.now();
    const step = (now: number) => {
      const progress = Math.min(1, Math.max(0, (now - started) / duration));
      handle.setViewport(interpolateViewport(from, target, easeInOutCubic(progress)));
      if (progress < 1) cameraAnimationsRef.current[key] = window.requestAnimationFrame(step);
      else delete cameraAnimationsRef.current[key];
    };
    cameraAnimationsRef.current[key] = window.requestAnimationFrame(step);
  };
  const resolveCameraTargetIds = (selectionList: SpatialSelection[]) => {
    const placementIds = new Set(current.placements.map((placement) => placement.placement_id));
    const selected = new Set<string>();
    for (const entry of selectionList) {
      if (placementIds.has(entry.item_id)) selected.add(entry.item_id);
      const route = current.routes.find((candidate) => candidate.route_id === entry.item_id);
      if (route) {
        if (route.from.kind === "port" && placementIds.has(route.from.placement_id)) selected.add(route.from.placement_id);
        if (route.to.kind === "port" && placementIds.has(route.to.placement_id)) selected.add(route.to.placement_id);
      }
    }
    if (selected.size) {
      const neighbours = new Set(selected);
      const link = (from: string, to: string) => {
        if (!placementIds.has(from) || !placementIds.has(to)) return;
        if (selected.has(from)) neighbours.add(to);
        if (selected.has(to)) neighbours.add(from);
      };
      for (const route of current.routes) {
        if (route.from.kind === "port" && route.to.kind === "port") link(route.from.placement_id, route.to.placement_id);
      }
      for (const relation of current.relations || []) link(relation.from.placement_id, relation.to.placement_id);
      return [...neighbours];
    }
    const animated = new Set((current.bindings.visual || []).map((binding) => binding.spatial_id));
    const moving = [...animated].filter((id) => placementIds.has(id));
    return moving.length ? moving : [...placementIds];
  };
  const detailTargetFor = (handle: ControlCoreSpatial2DHandle, ids: string[], padding: number) => {
    const target = handle.getItemsViewport(ids, { padding, maxZoomFactor: 3.2 });
    if (!target) return null;
    const overview = handle.getFitViewport(overviewFitPadding(recording));
    if (!overview) return target;
    const minScale = overview.scale * 1.18;
    if (target.scale >= minScale) return target;
    const viewport = handle.getViewport();
    const width = viewport.width || 0;
    const height = viewport.height || 0;
    if (width <= 0 || height <= 0 || target.scale <= 0) return target;
    const scale = Math.min(minScale, overview.scale * 3.2);
    const cx = (width / 2 - target.tx) / target.scale;
    const cy = (height / 2 - target.ty) / target.scale;
    return { scale, tx: width / 2 - cx * scale, ty: height / 2 - cy * scale };
  };
  const focusDetail = (animate = true) => {
    const ids = resolveCameraTargetIds(selectionRef.current);
    cameraFocusRef.current = ids;
    cameraModeRef.current = "detail";
    setCameraMode("detail");
    const padding = detailPadding(viewMode, recording);
    for (const { key, handle } of activeCameraViews()) {
      if (!handle) continue;
      const target = detailTargetFor(handle, ids, padding);
      if (target) animateHandle(key, handle, target, animate && !reducedMotion ? CAMERA_TWEEN_MS : 0);
    }
  };
  const goOverview = () => {
    cameraFocusRef.current = [];
    cameraModeRef.current = "overview";
    setCameraMode("overview");
    setFollowEnabled(false);
    for (const { key, handle } of activeCameraViews()) {
      if (!handle) continue;
      const target = handle.getFitViewport(overviewFitPadding(recording));
      if (target) animateHandle(key, handle, target, reducedMotion ? 0 : CAMERA_TWEEN_MS);
    }
  };
  const toggleFollow = () => {
    if (reducedMotion) return;
    if (followEnabled) {
      setFollowEnabled(false);
      return;
    }
    setFollowEnabled(true);
    if (cameraModeRef.current !== "detail") focusDetail(true);
  };
  const clearRecordingTimers = () => {
    if (recHideTimerRef.current !== null) {
      window.clearTimeout(recHideTimerRef.current);
      recHideTimerRef.current = null;
    }
    if (recHintTimerRef.current !== null) {
      window.clearTimeout(recHintTimerRef.current);
      recHintTimerRef.current = null;
    }
  };
  const scheduleRecordingHide = useCallback(() => {
    if (recHideTimerRef.current !== null) window.clearTimeout(recHideTimerRef.current);
    recHideTimerRef.current = window.setTimeout(() => {
      recHideTimerRef.current = null;
      const bar = recBarRef.current;
      let busy = false;
      try {
        busy = Boolean(bar && (bar.matches(":hover") || (recKeyboardRef.current && bar.contains(document.activeElement))));
      } catch {
        busy = false;
      }
      if (busy) {
        scheduleRecordingHide();
        return;
      }
      setRecControlsVisible(false);
    }, REC_CONTROLS_IDLE_MS);
  }, []);
  const revealRecordingControls = useCallback(() => {
    if (!recording) return;
    setRecControlsVisible(true);
    setRecHintVisible(false);
    scheduleRecordingHide();
  }, [recording, scheduleRecordingHide]);
  const enterRecording = useCallback(() => setRecording(true), []);
  const exitRecording = useCallback(() => {
    cameraFocusRef.current = [];
    cameraModeRef.current = "overview";
    setCameraMode("overview");
    setRecording(false);
    setRecControlsVisible(false);
    setRecHintVisible(false);
    setFollowEnabled(false);
  }, []);

  useEffect(() => {
    if (typeof window === "undefined" || typeof window.matchMedia !== "function") return undefined;
    const media = window.matchMedia("(prefers-reduced-motion: reduce)");
    const update = () => {
      setReducedMotion(media.matches);
      if (media.matches) setFollowEnabled(false);
    };
    update();
    if (typeof media.addEventListener === "function") media.addEventListener("change", update);
    return () => {
      if (typeof media.removeEventListener === "function") media.removeEventListener("change", update);
    };
  }, []);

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
      applyPatchesToViews(animationPatches(frames));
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
        applyPatchesToViews([...telemetry.patches(), ...animationPatches(frames)]);
      } else {
        applyPatchesToViews(telemetry.patches());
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

  useEffect(() => {
    if (presentation) {
      if (!wasPresenting.current) {
        setRecording(false);
        setFollowEnabled(false);
        cameraModeRef.current = "overview";
        setCameraMode("overview");
        cameraFocusRef.current = [];
      }
      document.body.classList.add("cc-presenting");
    } else if (wasPresenting.current) {
      document.body.classList.remove("cc-presenting");
      document.body.classList.remove("cc-recording");
      setRecording(false);
      setRecControlsVisible(false);
      setRecHintVisible(false);
      setFollowEnabled(false);
      cameraFocusRef.current = [];
      cameraModeRef.current = "overview";
      setCameraMode("overview");
      clearRecordingTimers();
      cancelCameraAnimations();
    }
    wasPresenting.current = presentation;
    const timer = window.setTimeout(() => fitViews(), 90);
    return () => window.clearTimeout(timer);
    // Only react to presentation state; panels are captured when entering.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [presentation]);

  useEffect(() => () => {
    document.body.classList.remove("cc-presenting");
    document.body.classList.remove("cc-recording");
    clearRecordingTimers();
    cancelCameraAnimations();
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, []);

  useEffect(() => {
    if (recording) {
      document.body.classList.add("cc-recording");
      setRecControlsVisible(false);
      setRecHintVisible(true);
      setFollowEnabled(false);
      cameraModeRef.current = "overview";
      setCameraMode("overview");
      cameraFocusRef.current = [];
      if (recHintTimerRef.current !== null) window.clearTimeout(recHintTimerRef.current);
      recHintTimerRef.current = window.setTimeout(() => {
        recHintTimerRef.current = null;
        setRecHintVisible(false);
      }, REC_HINT_MS);
      const fitTimer = window.setTimeout(() => {
        cancelCameraAnimations();
        for (const { handle } of activeCameraViews()) {
          if (!handle) continue;
          const target = handle.getFitViewport(overviewFitPadding(true));
          if (target) handle.setViewport(target);
          else handle.fit();
        }
      }, 140);
      return () => window.clearTimeout(fitTimer);
    }
    document.body.classList.remove("cc-recording");
    clearRecordingTimers();
    setRecControlsVisible(false);
    setRecHintVisible(false);
    setFollowEnabled(false);
    if (presentation) {
      const fitTimer = window.setTimeout(() => fitViews(), 110);
      return () => window.clearTimeout(fitTimer);
    }
    return undefined;
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [recording]);

  useEffect(() => {
    const player = playerRef.current;
    if (!player) return;
    const shouldPlay = (presentation || autoPlay) && mode !== "edit";
    if (shouldPlay) {
      const next = player.play();
      setPlayback({ ...next, sim_time_ms: player.engine.timeMs });
    } else if (!presentation) {
      const next = player.pause();
      setPlayback({ ...next, sim_time_ms: player.engine.timeMs });
    }
    // Restart playback when a new document/runtime is loaded in presentation.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [presentation, autoPlay, mode, current.spatial_id, current.revision]);

  const changePresentation = useCallback((next: boolean) => {
    if (presentationProp === undefined) setLocalPresentation(next);
    onPresentationChange?.(next);
  }, [onPresentationChange, presentationProp]);

  const updateViewport = useCallback((viewport: { scale: number; lod: number }) => {
    setViewportInfo((current) => {
      const sameScale = Math.abs(current.scale - viewport.scale) <= Math.max(viewport.scale, 1e-6) * 0.012;
      return sameScale && current.lod === viewport.lod ? current : { scale: viewport.scale, lod: viewport.lod };
    });
  }, []);

  const updateIsoViewport = useCallback((viewport: { scale: number; lod: number }) => {
    setIsoViewportInfo((current) => {
      const sameScale = Math.abs(current.scale - viewport.scale) <= Math.max(viewport.scale, 1e-6) * 0.012;
      return sameScale && current.lod === viewport.lod ? current : { scale: viewport.scale, lod: viewport.lod };
    });
  }, []);

  const changeViewMode = useCallback((next: ViewMode) => {
    setViewMode(next);
    if (next !== "2d" && mode === "edit") onModeChange?.("view");
  }, [mode, onModeChange]);

  useEffect(() => {
    if (viewMode !== "2d" && mode === "edit") onModeChange?.("view");
  }, [mode, onModeChange, viewMode]);

  useEffect(() => {
    cameraModeRef.current = "overview";
    setCameraMode("overview");
    cameraFocusRef.current = [];
    setFollowEnabled(false);
  }, [current.spatial_id]);

  useEffect(() => {
    const timer = window.setTimeout(() => {
      cancelCameraAnimations();
      const detailIds = cameraModeRef.current === "detail" ? cameraFocusRef.current : [];
      if (detailIds.length) {
        const padding = detailPadding(viewMode, recording);
        if (viewMode !== "iso") {
          const handle = component2DRef.current;
          const target = handle ? detailTargetFor(handle, detailIds, padding) : null;
          if (target && handle) handle.setViewport(target);
          else handle?.fit();
        }
        if (viewMode !== "2d") {
          const handle = componentIsoRef.current;
          const target = handle ? detailTargetFor(handle, detailIds, padding) : null;
          if (target && handle) handle.setViewport(target);
          else handle?.fit();
        }
      } else {
        for (const handle of [viewMode !== "iso" ? component2DRef.current : null, viewMode !== "2d" ? componentIsoRef.current : null]) {
          if (!handle) continue;
          const target = recording ? handle.getFitViewport(overviewFitPadding(true)) : null;
          if (target) handle.setViewport(target);
          else handle.fit();
        }
      }
      const ids = selectionRef.current.map((entry) => entry.item_id);
      if (ids.length) {
        if (viewMode !== "iso") component2DRef.current?.setSelection(ids);
        if (viewMode !== "2d") componentIsoRef.current?.setSelection(ids);
      }
    }, 90);
    return () => window.clearTimeout(timer);
    // Refit and mirror selection when switching representation or project.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [viewMode, current.spatial_id]);

  const selectionKey = selection.map((entry) => entry.item_id).join("|");
  useEffect(() => {
    if (!presentation || !recording) return;
    if (cameraModeRef.current !== "detail" || !selectionKey) return;
    focusDetail(true);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [selectionKey, presentation, recording]);

  useEffect(() => {
    if (!presentation || !recording || !followEnabled || reducedMotion) return undefined;
    let frame = 0;
    let last = 0;
    const tick = (now: number) => {
      frame = window.requestAnimationFrame(tick);
      if (now - last < 80) return;
      last = now;
      const ids = resolveCameraTargetIds(selectionRef.current);
      for (const { key, handle } of activeCameraViews()) {
        if (!handle || cameraAnimationsRef.current[key] !== undefined) continue;
        const bounds = handle.getItemsClientBounds(ids);
        if (!bounds || bounds.width <= 0 || bounds.height <= 0) continue;
        const viewport = handle.getViewport();
        const width = viewport.width || 0;
        const height = viewport.height || 0;
        if (width <= 0 || height <= 0) continue;
        const dx = width / 2 - (bounds.x + bounds.width / 2);
        const dy = height / 2 - (bounds.y + bounds.height / 2);
        if (Math.abs(dx) < 2 && Math.abs(dy) < 2) continue;
        handle.setViewport({ tx: viewport.tx + dx * 0.35, ty: viewport.ty + dy * 0.35 });
      }
    };
    frame = window.requestAnimationFrame(tick);
    return () => window.cancelAnimationFrame(frame);
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [presentation, recording, followEnabled, reducedMotion, viewMode, current]);

  const scaleText = (scale: number) => `1:${scale > 0 ? Math.max(1, Math.round((1 / scale) / 0.264583)) : 1}`;
  const activeScale = viewMode === "iso" ? isoViewportInfo.scale : viewportInfo.scale;
  const drawingScale = activeScale > 0
    ? Math.max(1, Math.round((1 / activeScale) / 0.264583))
    : 1;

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

  const selectedIds = useMemo(() => selection.map((entry) => entry.item_id), [selection]);
  const selectedIdSet = useMemo(() => new Set(selectedIds), [selectedIds]);
  const selectedPlacements = useMemo(
    () => selectedIds.map((id) => current.placements.find((placement) => placement.placement_id === id)).filter(Boolean) as SpatialPlacement[],
    [selectedIds, current],
  );
  // Freshness is time-dependent even when the adapter and telemetry tick are stable.
  const readings = telemetry?.snapshot() ?? [];
  const selectedReadings = readings.filter((reading) => selectedIdSet.has(reading.spatial_id));
  const selectedRoute = useMemo(() => {
    if (selectedIds.length !== 1) return null;
    return current.routes.find((route) => route.route_id === selectedIds[0]) || null;
  }, [selectedIds, current]);

  const libraryGroups = useMemo(() => {
    const entries = (catalog.entries || []).filter((entry) => Boolean((entry.metadata as Record<string, unknown> | undefined)?.category_group));
    const groups = new Map<string, typeof entries>();
    for (const entry of entries) {
      const group = String((entry.metadata as Record<string, unknown>).category_group);
      const list = groups.get(group) || [];
      list.push(entry);
      groups.set(group, list);
    }
    return [...groups.entries()].sort(([left], [right]) => left.localeCompare(right));
  }, [catalog]);

  const libraryEntries = useMemo(() => {
    const query = libraryQuery.trim().toLowerCase();
    return (catalog.entries || []).filter((entry) => {
      const group = String((entry.metadata as Record<string, unknown> | undefined)?.category_group || "");
      if (!group) return false;
      if (libraryGroup !== "all" && group !== libraryGroup) return false;
      if (!query) return true;
      return `${entry.label} ${entry.catalog_id} ${group}`.toLowerCase().includes(query);
    });
  }, [catalog, libraryQuery, libraryGroup]);

  const diagnostics = useMemo(() => {
    const visual = validateVisualBindings(current, catalog);
    const relations = validateRelationRules(current, catalog);
    const seen = new Set<string>();
    return [...visual, ...relations].filter((entry) => {
      const key = `${entry.code}:${entry.path}`;
      if (seen.has(key)) return false;
      seen.add(key);
      return true;
    });
  }, [current, catalog]);

  const connectedPlacements = useMemo(() => {
    const ids = new Set<string>();
    for (const route of current.routes) {
      if (route.from.kind === "port") ids.add(route.from.placement_id);
      if (route.to.kind === "port") ids.add(route.to.placement_id);
    }
    for (const relation of current.relations || []) {
      ids.add(relation.from.placement_id);
      ids.add(relation.to.placement_id);
    }
    return ids;
  }, [current]);
  const disconnected = current.placements.filter((placement) => !connectedPlacements.has(placement.placement_id)).length;
  const selectedParts = selectedPlacements.length === 1 ? visualPartsFor(current, catalog, selectedPlacements[0].placement_id) : [];
  const selectedVisualBindings = selectedPlacements.length === 1
    ? (current.bindings.visual || []).filter((entry) => entry.spatial_id === selectedPlacements[0].placement_id)
    : [];
  const selectedTelemetry = selectedPlacements.length === 1
    ? current.bindings.telemetry.filter((entry) => entry.spatial_id === selectedPlacements[0].placement_id)
    : [];
  const references = (current.metadata?.references as Record<string, string> | undefined) || {};
  const errorCount = diagnostics.filter((entry) => entry.severity === "error").length;
  const staleCount = readings.filter((reading) => reading.status === "stale" || reading.status === "invalid").length;

  const handleSelectionFrom = useCallback((source: "2d" | "iso", list: SpatialSelection[]) => {
    const previous = selectionMirror.current;
    const same = previous.length === list.length &&
      previous.every((entry, index) => entry.item_id === list[index]?.item_id && entry.kind === list[index]?.kind);
    selectionMirror.current = list;
    if (same) return;
    setSelection(list);
    onSelectionChange?.(list);
    const ids = list.map((entry) => entry.item_id);
    if (source !== "2d") component2DRef.current?.setSelection(ids);
    if (source !== "iso") componentIsoRef.current?.setSelection(ids);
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

  useEffect(() => {
    if (!presentation && !recording) return undefined;
    const onKey = (event: KeyboardEvent) => {
      if (recording) {
        if (event.key === "Escape") {
          event.preventDefault();
          exitRecording();
          return;
        }
        recKeyboardRef.current = true;
        revealRecordingControls();
        return;
      }
      if (event.key === "Escape") {
        event.preventDefault();
        changePresentation(false);
      }
    };
    window.addEventListener("keydown", onKey);
    return () => window.removeEventListener("keydown", onKey);
  }, [changePresentation, exitRecording, presentation, recording, revealRecordingControls]);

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
      const target = parseFiniteInput(value);
      if (target === null) return;
      run(() => rotatePlacements(current, [placement.placement_id], target - placement.rotation_deg, { ...options, snap: false }));
      return;
    }
    const target = parseFiniteInput(value);
    if (target === null) return;
    const delta = target - placement.anchor_mm[field];
    run(() => movePlacements(current, [placement.placement_id], field === "x" ? delta : 0, field === "y" ? delta : 0, { ...options, snap: false }));
  };

  const updateRoutePoint = (route: SpatialRoute, index: number, axis: "x" | "y", value: string) => {
    const numeric = parseFiniteInput(value);
    if (numeric === null) return;
    const point = { ...route.waypoints_mm[index], [axis]: numeric };
    run(() => updateRouteWaypoint(current, route.route_id, index, point, options));
  };

  const routePorts = useMemo(() => {
    if (!rebind.placementId) return [];
    const placement = current.placements.find((entry) => entry.placement_id === rebind.placementId);
    return portsForSymbol(catalog, placement?.symbol_id || placement?.catalog_ref);
  }, [catalog, current, rebind.placementId]);

  const insertSymbol = (symbolId: string) => {
    const target = selectedPlacements[0];
    const frame = target?.frame_id
      || current.frames.find((entry) => entry.kind === "level")?.frame_id
      || current.frames[0]?.frame_id;
    if (!frame) {
      setMessage("No hay marcos disponibles para insertar.");
      return;
    }
    let anchor = { x: 0, y: 0 };
    if (target) {
      anchor = { x: target.anchor_mm.x + 900, y: target.anchor_mm.y };
    } else {
      const level = current.frames.find((entry) => entry.kind === "level") || current.frames[0];
      const extent = level.extent_mm;
      anchor = { x: (extent?.x || 0) + (extent?.width || 3000) / 2, y: (extent?.y || 0) + (extent?.height || 2000) / 2 };
    }
    try {
      const result = insertPlacement(current, catalog, symbolId, frame, anchor);
      apply(result.document, result.change);
      const id = result.change.ids[0];
      setSelection([{ kind: "equipment", id, item_id: id, label: catalog.symbols[symbolId]?.label || id }]);
    } catch (error) {
      announce(error);
    }
  };

  const connectPlacements = () => {
    if (!routeForm.fromPlacement || !routeForm.toPlacement || !routeForm.fromPort || !routeForm.toPort) return;
    run(() => addRoute(current, catalog, routeForm.fromPlacement, routeForm.fromPort, routeForm.toPlacement, routeForm.toPort));
  };

  const addVisualBinding = () => {
    const placement = selectedPlacements[0];
    if (!placement) return;
    const magnitude = VISUAL_MAGNITUDES[bindingForm.quantity];
    const unit = magnitude?.units.includes(bindingForm.unit) ? bindingForm.unit : magnitude?.units[0];
    if (!unit) {
      setMessage("Seleccione una magnitud y unidad válidas.");
      return;
    }
    const binding: VisualBinding = {
      binding_id: `vb-${placement.placement_id}-${bindingForm.partId || "all"}-${bindingForm.property}`,
      spatial_id: placement.placement_id,
      property: bindingForm.property,
      ...(bindingForm.partId ? { part_id: bindingForm.partId } : {}),
      quantity: bindingForm.quantity,
      unit,
      integration: bindingForm.integration,
      sign: bindingForm.sign,
      scale: Number.isFinite(bindingForm.scale) ? bindingForm.scale : 1,
      offset: Number.isFinite(bindingForm.offset) ? bindingForm.offset : 0,
      stale_after_ms: bindingForm.staleAfterMs,
    };
    run(() => upsertVisualBinding(current, binding));
  };

  const addTelemetryBinding = () => {
    const placement = selectedPlacements[0];
    if (!placement) return;
    const magnitude = VISUAL_MAGNITUDES[telemetryForm.quantity];
    const unit = magnitude?.units.includes(telemetryForm.unit) ? telemetryForm.unit : magnitude?.units[0];
    if (!unit) {
      setMessage("Magnitud de telemetría inválida.");
      return;
    }
    run(() => upsertTelemetryBinding(current, {
      binding_id: `tel-${placement.placement_id}-${telemetryForm.quantity}`,
      spatial_id: placement.placement_id,
      quantity: telemetryForm.quantity,
      unit,
      source: telemetryForm.source || "B43",
      aggregation: "instant",
      stale_after_ms: telemetryForm.staleAfterMs,
    }));
  };

  const addRelationBinding = () => {
    const placement = selectedPlacements[0];
    if (!placement || !relationForm.toPlacement) return;
    run(() => upsertRelation(current, {
      relation_id: `rel-${placement.placement_id}-${relationForm.toPlacement}`,
      kind: relationForm.kind,
      from: { placement_id: placement.placement_id },
      to: { placement_id: relationForm.toPlacement },
      ratio: relationForm.ratio,
      unit: relationForm.unit,
      sign: relationForm.sign,
      source: "explicit_model",
    }));
  };

  const changeReference = (key: "project_id" | "sequence_id" | "scenario_id", value: string) => {
    run(() => setSpatialReferences(current, { ...references, [key]: value }));
  };

  const loadProject = (projectId: string) => {
    const project = projects.find((entry) => entry.id === projectId);
    if (!project) return;
    const document = project.create();
    lastEmitted.current = document;
    setCurrent(document);
    historyRef.current = new DocumentHistory(document);
    onChangeRef.current?.(document, { type: "project:load", ids: [projectId], origin: "generation" });
    onProjectLoad?.(projectId);
    setMessage(`Proyecto cargado: ${project.label}`);
  };

  const applyRebind = () => {
    if (!selectedRoute || !rebind.placementId || !rebind.portId) return;
    run(() => rebindRoute(current, catalog, selectedRoute.route_id, rebind.end, rebind.placementId, rebind.portId));
  };

  const canvasHeight = presentation ? "100%" : height;
  const modeLabel = mode === "edit" ? "Diseño" : mode === "operate" ? "Operación" : mode === "simulate" ? "Simulación" : "Supervisión";
  const presentationLegend = presentation ? (
    <div className="cc-ws-legend" aria-label="Leyenda de estados">
      <span><i className="cc-ws-dot is-ok" />Correcto</span>
      <span><i className="cc-ws-dot is-warn" />Aviso</span>
      <span><i className="cc-ws-dot is-alarm" />Alarma</span>
      <span><i className="cc-ws-dot is-unknown" />Sin datos</span>
    </div>
  ) : null;
  const spatialCallbacks = {
    onDiagnostic: (entry: { severity: string; code: string; message: string }) => {
      if (entry.severity === "error") setMessage(`${entry.code}: ${entry.message}`);
    },
  };
  const viewportText = presentation
    ? ""
    : `${Math.round(playback.rate * 100) / 100}×`;
  const viewLabel = viewMode === "2d" ? "Plano 2D" : viewMode === "iso" ? "Isométrico 2.5D" : "Comparativa 2D y 2.5D";
  const recordingTelemetry = (() => {
    const bySpatial = new Map<string, TelemetryReading[]>();
    for (const reading of readings) {
      const list = bySpatial.get(reading.spatial_id) || [];
      list.push(reading);
      bySpatial.set(reading.spatial_id, list);
    }
    const placementIds = new Set(current.placements.map((entry) => entry.placement_id));
    const selectedEquipment = [...new Set(selection.map((entry) => entry.item_id).filter((id) => placementIds.has(id)))];
    const observed = selectedEquipment.length
      ? selectedEquipment
      : selection.length
        ? []
        : [...bySpatial.entries()]
          .filter(([id, list]) => placementIds.has(id) && list.some((reading) => reading.status !== "unknown"))
          .map(([id]) => id);
    const labelFor = (id: string) => {
      const placement = current.placements.find((entry) => entry.placement_id === id);
      const label = placement?.metadata?.label;
      return typeof label === "string" && label ? label : id;
    };
    const rows = observed.slice(0, REC_TELEMETRY_LIMIT).map((id) => ({
      id,
      label: labelFor(id),
      readings: (bySpatial.get(id) || []).map((reading) => ({
        key: `${id}:${reading.quantity}`,
        label: quantityLabel(reading.quantity),
        value: reading.status === "valid" || reading.status === "stale" ? formatReadingValue(reading) : "—",
        status: reading.status,
        statusLabel: REC_STATUS_LABELS[reading.status] || "sin datos",
      })),
    }));
    const empty = !telemetry
      ? "Telemetría no asociada"
      : selection.length
        ? "Selección sin lecturas asociadas"
        : "Sin lecturas disponibles";
    return { rows, more: Math.max(0, observed.length - rows.length), empty };
  })();
  const cameraControls = (
    <div className="segmented-control cc-ws-camera-controls" role="group" aria-label="Cámara y encuadre">
      <button
        type="button"
        className={cameraMode === "overview" ? "is-active" : ""}
        aria-pressed={cameraMode === "overview"}
        onClick={goOverview}
        title="Recuperar el encuadre general"
      >
        General
      </button>
      <button
        type="button"
        className={cameraMode === "detail" ? "is-active" : ""}
        aria-pressed={cameraMode === "detail"}
        onClick={() => focusDetail(true)}
        title="Encuadrar la selección y su mecanismo conectado"
      >
        Detalle
      </button>
      <button
        type="button"
        className={followEnabled ? "is-active" : ""}
        aria-pressed={followEnabled}
        disabled={reducedMotion}
        onClick={toggleFollow}
        title={reducedMotion ? "Seguimiento no disponible con movimiento reducido" : "Seguir visualmente el mecanismo en movimiento"}
      >
        Seguir
      </button>
    </div>
  );
  return (
    <section
      className={`cc-ws${presentation ? " is-presenting" : ""}${recording ? " is-recording" : ""}${recording && recControlsVisible ? " is-controls-visible" : ""}`}
      id="cc-spatial-workspace"
      tabIndex={0}
      aria-label="Editor de estación espacial"
      onPointerMove={recording ? () => { recKeyboardRef.current = false; revealRecordingControls(); } : undefined}
      onPointerDown={recording ? () => { recKeyboardRef.current = false; revealRecordingControls(); } : undefined}
      onPointerDownCapture={() => cancelCameraAnimations()}
      onWheelCapture={() => {
        cancelCameraAnimations();
        if (recording) revealRecordingControls();
      }}
    >
      {presentation && (!recording || recControlsVisible) ? (
        <div
          className={`cc-ws-present-bar${recording ? " cc-ws-rec-bar" : ""}`}
          ref={recording ? recBarRef : undefined}
        >
          <div className="cc-ws-present-title">
            <span className="cc-ws-present-brand">ControlCore</span>
            <span className="cc-ws-present-doc">{current.title || current.spatial_id}</span>
            <span className="cc-ws-present-mode">{modeLabel}</span>
            <div className="segmented-control cc-ws-present-views" role="group" aria-label="Representación">
              {(["2d", "iso", "compare"] as const).map((id) => (
                <button
                  key={id}
                  type="button"
                  className={viewMode === id ? "is-active" : ""}
                  aria-pressed={viewMode === id}
                  onClick={() => changeViewMode(id)}
                >
                  {id === "2d" ? "2D" : id === "iso" ? "2.5D" : "Comparativa"}
                </button>
              ))}
            </div>
          </div>
          <div className="cc-ws-present-controls" role="toolbar" aria-label="Controles de reproducción">
            <button
              type="button"
              onClick={togglePlayback}
              disabled={mode === "edit"}
              aria-label={playback.playing ? "Pausar" : "Reproducir"}
              title={playback.playing ? "Pausar" : "Reproducir"}
            >
              <Icon name={playback.playing ? "pause" : "play"} size={15} />
            </button>
            <button
              type="button"
              onClick={() => stepAnimation(100)}
              disabled={mode === "edit"}
              aria-label="Paso 100 ms"
              title="Paso 100 ms"
            >
              +0,1 s
            </button>
            <button
              type="button"
              onClick={resetAnimation}
              disabled={mode === "edit"}
              aria-label="Reiniciar"
              title="Reiniciar"
            >
              <Icon name="refresh" size={15} />
            </button>
            <label className="cc-ws-field">Velocidad
              <select value={playback.rate} onChange={(event) => changeRate(Number(event.target.value))} disabled={mode === "edit"}>
                <option value={0.5}>0,5×</option><option value={1}>1×</option><option value={2}>2×</option><option value={4}>4×</option>
              </select>
            </label>
            <span className="cc-ws-time" aria-live="polite">t = {(playback.sim_time_ms / 1000).toFixed(2)} s</span>
            {cameraControls}
            {recording ? (
              <button type="button" className="ghost" onClick={exitRecording} title="Salir del modo grabación">
                Salir de grabación
              </button>
            ) : (
              <button type="button" className="ghost" onClick={enterRecording} title="Modo grabación: oculta controles y amplía la superficie">
                <Icon name="camera" size={14} />
                Grabación
              </button>
            )}
            <button type="button" className="ghost" onClick={() => changePresentation(false)}>
              Salir de presentación
            </button>
          </div>
        </div>
      ) : null}

      {presentation && recording ? (
        <div className="cc-ws-rec-chrome">
          {!recControlsVisible ? (
            <div className="cc-ws-rec-title">
              <span className="cc-ws-rec-title-main">{current.title || current.spatial_id}</span>
              <span className="cc-ws-rec-title-sub">
                <span>{viewLabel}</span>{" "}
                <span>{modeLabel}</span>
              </span>
            </div>
          ) : null}
          <div className="cc-ws-rec-signature">
            <BrandMark />
          </div>
          <aside className="cc-ws-rec-telemetry" aria-label="Telemetría integrada">
            <header className="cc-ws-rec-tel-head">
              <span className="cc-ws-rec-tel-title">Telemetría</span>{" "}
              <span className="cc-ws-rec-tel-context">{modeLabel}</span>{" "}
              <span className="cc-ws-rec-tel-time">
                <span>{playback.playing ? "en reproducción" : "en pausa"}</span>{" "}
                <span>t = {(playback.sim_time_ms / 1000).toFixed(2)} s</span>
              </span>
            </header>
            {recordingTelemetry.rows.length ? (
              <ul className="cc-ws-rec-tel-list">
                {recordingTelemetry.rows.map((row) => (
                  <li key={row.id} className="cc-ws-rec-tel-item">
                    <span className="cc-ws-rec-tel-name" title={row.label}>{row.label}</span>
                    <span className="cc-ws-rec-tel-readings">
                      {row.readings.length ? row.readings.map((reading) => (
                        <span
                          key={reading.key}
                          className={`cc-ws-rec-reading is-${reading.status}`}
                          title={`${reading.label}: ${reading.value}, ${reading.statusLabel}`}
                        >
                          <span className="cc-ws-rec-qty">{reading.label}</span>
                          <span className="cc-ws-rec-value">{reading.value}</span>
                          <span className="cc-ws-rec-state"><i aria-hidden="true" />{reading.statusLabel}</span>
                        </span>
                      )) : (
                        <span className="cc-ws-rec-reading is-unknown">
                          <span className="cc-ws-rec-state"><i aria-hidden="true" />sin datos</span>
                        </span>
                      )}
                    </span>
                  </li>
                ))}
                {recordingTelemetry.more ? (
                  <li className="cc-ws-rec-tel-more">+{recordingTelemetry.more} componentes observados</li>
                ) : null}
              </ul>
            ) : (
              <p className="cc-ws-rec-tel-empty">{recordingTelemetry.empty}</p>
            )}
          </aside>
          {recHintVisible && !recControlsVisible ? (
            <div className="cc-ws-rec-hint" role="status">
              Modo grabación. Mueva el puntero para mostrar controles. Esc para salir.
            </div>
          ) : null}
        </div>
      ) : null}

      <div className="cc-ws-toolbar" role="toolbar" aria-label="Herramientas de edición">
        <div className="cc-ws-toolbar-section">
          {projects.length ? (
            <label className="cc-ws-field">Proyecto
              <select value="" onChange={(event) => loadProject(event.target.value)}>
                <option value="">—</option>
                {projects.map((project) => <option key={project.id} value={project.id}>{project.label}</option>)}
              </select>
            </label>
          ) : null}
          <label className="cc-ws-field">Modo
            <select value={mode} onChange={(event) => onModeChange?.(event.target.value as SpatialMode)}>
              <option value="view" disabled={!allowedModes.includes("view")}>Supervisión</option>
              <option value="edit" disabled={!allowedModes.includes("edit") || viewMode !== "2d"}>Diseño</option>
              <option value="operate" disabled={!allowedModes.includes("operate")}>Operación</option>
              <option value="simulate" disabled={!allowedModes.includes("simulate")}>Simulación</option>
            </select>
          </label>
          <div className="segmented-control cc-ws-view-switch" role="group" aria-label="Representación">
            {(["2d", "iso", "compare"] as const).map((id) => (
              <button
                key={id}
                type="button"
                className={viewMode === id ? "is-active" : ""}
                aria-pressed={viewMode === id}
                title={id === "iso" ? "Vista isométrica 2.5D ilustrativa" : id === "compare" ? "Comparativa 2D / 2.5D sincronizada" : "Plano 2D de ingeniería"}
                onClick={() => changeViewMode(id)}
              >
                {id === "2d" ? "2D" : id === "iso" ? "2.5D" : "Comparativa"}
              </button>
            ))}
          </div>
        </div>
        <div className="cc-ws-toolbar-section cc-ws-panel-toolbar" role="group" aria-label="Paneles laterales">
          <button
            type="button"
            className={libraryVisible ? "is-active" : ""}
            aria-pressed={libraryVisible}
            onClick={() => setPanelPreferences((current) => ({ ...current, left: !current.left }))}
            title={libraryVisible ? "Ocultar biblioteca" : "Mostrar biblioteca"}
          >
            <Icon name="layers" size={14} />
            <span>Biblioteca</span>
          </button>
          <button
            type="button"
            className={inspectorMode === "expanded" ? "is-active" : ""}
            aria-pressed={inspectorMode !== "hidden"}
            onClick={() => setPanelPreferences((current) => ({ ...current, right: current.right === "hidden" ? "expanded" : "hidden" }))}
            title={inspectorMode === "hidden" ? "Mostrar propiedades" : "Ocultar propiedades"}
          >
            <Icon name="sliders" size={14} />
            <span>Propiedades</span>
          </button>
          <button
            type="button"
            className={`cc-ws-panel-collapse${inspectorMode === "collapsed" ? " is-active" : ""}`}
            aria-pressed={inspectorMode === "collapsed"}
            aria-label="Plegar propiedades"
            title="Plegar panel de propiedades"
            disabled={presentation}
            onClick={() => setPanelPreferences((current) => ({ ...current, right: "collapsed" }))}
          >
            <Icon name="chevronRight" size={14} />
          </button>
        </div>
        <div className="cc-ws-toolbar-section">
          {viewMode === "2d" ? (
            <>
              <label className="cc-ws-field"><input type="checkbox" checked={snap} onChange={(event) => setSnap(event.target.checked)} /> Rejilla</label>
              <label className="cc-ws-field">mm
                <select value={grid} onChange={(event) => setGrid(Number(event.target.value))}>
                  <option value={1}>1</option><option value={10}>10</option><option value={100}>100</option>
                </select>
              </label>
            </>
          ) : null}
          <button type="button" onClick={() => fitViews()} title="Ajustar encuadre a la escena">Ajustar</button>
          <button type="button" onClick={() => zoomOutViews()} aria-label="Reducir zoom" title="Reducir zoom">−</button>
          <button type="button" onClick={() => zoomInViews()} aria-label="Aumentar zoom" title="Aumentar zoom">+</button>
          <span className="cc-ws-scale" title={`Escala de dibujo aproximada a 96 ppp · ${viewportText}`}>1:{drawingScale}</span>
          {viewMode !== "2d" ? (
            <span className="cc-ws-iso-note" title="Geometrías ilustrativas 2.5D sin exactitud dimensional tridimensional certificada">
              2.5D ilustrativo · sin exactitud dimensional 3D
            </span>
          ) : null}
          {mode !== "edit" ? (
            <button type="button" className="ghost cc-ws-present-button" onClick={() => changePresentation(true)} title="Modo presentación inmersivo">
              <Icon name="play" size={14} />
              Presentación
            </button>
          ) : null}
        </div>
        {mode === "edit" && viewMode === "2d" ? (
          <div className="cc-ws-toolbar-section cc-ws-edit-tools">
            <button type="button" onClick={undo} disabled={!historyRef.current?.canUndo} title="Deshacer (Ctrl+Z)">Deshacer</button>
            <button type="button" onClick={redo} disabled={!historyRef.current?.canRedo} title="Rehacer (Ctrl+Mayús+Z)">Rehacer</button>
            <span className="cc-ws-sep" />
            <button type="button" onClick={() => rotate(90)} disabled={!selectedPlacements.length}>Rotar +90°</button>
            <button type="button" onClick={() => rotate(-90)} disabled={!selectedPlacements.length}>Rotar −90°</button>
            <button type="button" onClick={duplicate} disabled={!selectedPlacements.length}>Duplicar</button>
            <button type="button" onClick={remove} disabled={!selection.length}>Eliminar</button>
            <span className="cc-ws-sep" />
            <button type="button" onClick={() => align("left")} disabled={selectedPlacements.length < 2}>Izquierda</button>
            <button type="button" onClick={() => align("center_x")} disabled={selectedPlacements.length < 2}>Centro X</button>
            <button type="button" onClick={() => align("top")} disabled={selectedPlacements.length < 2}>Arriba</button>
            <button type="button" onClick={() => run(() => distributePlacements(current, selectedIds, "x"))} disabled={selectedPlacements.length < 3}>Distribuir X</button>
          </div>
        ) : (
          <div className="cc-ws-toolbar-section cc-ws-playback-tools">
            <button type="button" onClick={togglePlayback} aria-pressed={playback.playing}>
              <Icon name={playback.playing ? "pause" : "play"} size={14} />
              {playback.playing ? "Pausar" : "Reproducir"}
            </button>
            <button type="button" onClick={() => stepAnimation(100)}>Paso 100 ms</button>
            <button type="button" onClick={resetAnimation}>Reiniciar</button>
            <label className="cc-ws-field">Velocidad
              <select value={playback.rate} onChange={(event) => changeRate(Number(event.target.value))}>
                <option value={0.5}>0,5×</option><option value={1}>1×</option><option value={2}>2×</option><option value={4}>4×</option>
              </select>
            </label>
            <span className="cc-ws-muted" aria-live="polite">t = {(playback.sim_time_ms / 1000).toFixed(2)} s</span>
          </div>
        )}
      </div>

      <div
        ref={bodyRef}
        className={`cc-ws-body${libraryVisible ? "" : " is-library-hidden"}${inspectorMode === "collapsed" ? " is-inspector-collapsed" : ""}${inspectorMode === "hidden" ? " is-inspector-hidden" : ""}`}
        style={{ "--ws-right": `${rightWidth}px` } as CSSProperties}
      >
        {libraryVisible ? (
        <aside key="library" className="cc-ws-library" aria-label="Biblioteca de componentes">
          <div className="cc-ws-panel-head">
            <h3>Biblioteca</h3>
            <button
              type="button"
              className="cc-ws-collapse"
              onClick={() => setPanelPreferences((current) => ({ ...current, left: false }))}
              aria-label="Ocultar biblioteca"
              title="Ocultar biblioteca"
            >
              <Icon name="x" size={14} />
            </button>
          </div>
          <label className="cc-ws-field">Buscar
            <input type="search" value={libraryQuery} onChange={(event) => setLibraryQuery(event.target.value)} placeholder="bomba, engranaje…" />
          </label>
          <label className="cc-ws-field">Grupo
            <select value={libraryGroup} onChange={(event) => setLibraryGroup(event.target.value)}>
              <option value="all">Todos</option>
              {libraryGroups.map(([group]) => <option key={group} value={group}>{group}</option>)}
            </select>
          </label>
          <div className="cc-ws-library-grid">
            {libraryEntries.map((entry) => {
              const definition = catalog.symbols[entry.symbol_id];
              if (!definition) return null;
              return (
                <button
                  type="button"
                  key={entry.catalog_id}
                  className="cc-ws-library-item"
                  title={`${entry.label} · ${entry.catalog_id}`}
                  disabled={mode !== "edit"}
                  onClick={() => insertSymbol(entry.symbol_id)}
                >
                  <SymbolPreview primitives={[...definition.primitives, ...(definition.moving_parts || []).flatMap((part) => part.primitives)]} label={entry.label} category={definition.category} />
                  <span>{entry.label}</span>
                </button>
              );
            })}
          </div>
          {libraryEntries.length === 0 ? <p className="cc-ws-muted">Sin coincidencias.</p> : null}
          <p className="cc-ws-muted">{libraryEntries.length} componentes · inserción en el marco seleccionado</p>
        </aside>
        ) : null}
        {viewMode === "2d" ? (
        <div key="canvas" className="cc-ws-canvas" style={{ height: canvasHeight }}>
          <div className="cc-ws-canvas-tag">
            <span className="cc-ws-canvas-title">{current.title || current.spatial_id}</span>
            <span className="cc-ws-canvas-mode">{modeLabel}</span>
          </div>
          <ControlCoreSpatial2D
            ref={component2DRef}
            document={current}
            catalog={catalog}
            mode={mode}
            projection="2d"
            height={canvasHeight}
            onSelectionListChange={(list) => handleSelectionFrom("2d", list)}
            onViewportChange={updateViewport}
            onEditStart={onEditStart}
            onEdit={onEdit}
            onEditEnd={onEditEnd}
            onDiagnostic={spatialCallbacks.onDiagnostic}
          />
          {presentationLegend}
        </div>
        ) : (
        <div className={`cc-ws-view-stage${viewMode === "compare" ? " is-compare" : ""}`}>
          {viewMode !== "iso" ? (
            <section className="cc-ws-pane cc-ws-pane-2d" aria-label="Vista 2D">
              <header className="cc-ws-pane-head">
                <span className="cc-ws-pane-badge">2D</span>
                <span className="cc-ws-pane-title">Plano de planta</span>
                <span className="cc-ws-pane-scale">{scaleText(viewportInfo.scale)}</span>
              </header>
              <div className="cc-ws-pane-canvas" style={{ height: presentation ? undefined : canvasHeight }}>
                <ControlCoreSpatial2D
                  ref={component2DRef}
                  document={current}
                  catalog={catalog}
                  mode={mode === "edit" ? "view" : mode}
                  projection="2d"
                  height="100%"
                  onSelectionListChange={(list) => handleSelectionFrom("2d", list)}
                  onViewportChange={updateViewport}
                  onEditStart={onEditStart}
                  onEdit={onEdit}
                  onEditEnd={onEditEnd}
                  onDiagnostic={spatialCallbacks.onDiagnostic}
                />
                {presentationLegend}
              </div>
            </section>
          ) : null}
          <section className="cc-ws-pane cc-ws-pane-iso" aria-label="Vista isométrica 2.5D">
              <header className="cc-ws-pane-head">
                <span className="cc-ws-pane-badge">2.5D</span>
                <span className="cc-ws-pane-title">Isométrico ilustrativo</span>
                <span className="cc-ws-pane-scale">{scaleText(isoViewportInfo.scale)}</span>
              </header>
              <div className="cc-ws-pane-canvas" style={{ height: presentation ? undefined : canvasHeight }}>
                <ControlCoreSpatial2D
                  ref={componentIsoRef}
                  document={current}
                  catalog={catalog}
                  mode={mode === "edit" ? "view" : mode}
                  projection="iso"
                  height="100%"
                  onSelectionListChange={(list) => handleSelectionFrom("iso", list)}
                  onViewportChange={updateIsoViewport}
                  onEditStart={onEditStart}
                  onEdit={onEdit}
                  onEditEnd={onEditEnd}
                  onDiagnostic={spatialCallbacks.onDiagnostic}
                />
                {presentationLegend}
            </div>
          </section>
        </div>
        )}
        {inspectorMode === "expanded" && !presentation ? (
          <PanelResizer
            label="Redimensionar panel de propiedades"
            width={rightWidth}
            containerWidth={bodyWidth}
            min={SPATIAL_RIGHT_MIN}
            max={SPATIAL_RIGHT_MAX}
            minMain={spatialRightMinMain}
            defaultValue={SPATIAL_PANEL_DEFAULTS.rightWidth}
            onResize={(width) => setPanelPreferences((current) => ({ ...current, rightWidth: width }))}
          />
        ) : null}
        {inspectorMode === "expanded" ? (
        <aside key="inspector" className="cc-ws-sidebar" aria-label="Propiedades y capas">
          <div className="cc-ws-panel-head">
            <h3>Propiedades y capas</h3>
            <div className="cc-ws-panel-actions">
              <button
                type="button"
                className="cc-ws-collapse"
                onClick={() => setPanelPreferences((current) => ({ ...current, right: "collapsed" }))}
                aria-label="Plegar panel de propiedades"
                title="Plegar panel de propiedades"
              >
                <Icon name="chevronRight" size={14} />
              </button>
              <button
                type="button"
                className="cc-ws-collapse"
                onClick={() => setPanelPreferences((current) => ({ ...current, right: "hidden" }))}
                aria-label="Ocultar panel de propiedades"
                title="Ocultar panel de propiedades"
              >
                <Icon name="x" size={14} />
              </button>
            </div>
          </div>
          <h3>Selección ({selection.length})</h3>
          {selection.length === 0 ? <p className="cc-ws-muted">Seleccione equipos, rutas o use la marquesina en vacío.</p> : null}
          {selectedPlacements.length === 1 ? (
            <div className="cc-ws-props">
              <label>Etiqueta<input value={String(selectedPlacements[0].metadata?.label || "")} onChange={(event) => updatePlacementField(selectedPlacements[0], "label", event.target.value)} /></label>
              <label>X mm<input type="number" value={selectedPlacements[0].anchor_mm.x} onChange={(event) => updatePlacementField(selectedPlacements[0], "x", event.target.value)} /></label>
              <label>Y mm<input type="number" value={selectedPlacements[0].anchor_mm.y} onChange={(event) => updatePlacementField(selectedPlacements[0], "y", event.target.value)} /></label>
              <label>Rotación °<input type="number" value={selectedPlacements[0].rotation_deg} onChange={(event) => updatePlacementField(selectedPlacements[0], "rotation", event.target.value)} /></label>
              <label>Ancho mm<input type="number" value={selectedPlacements[0].footprint_mm.width} onChange={(event) => { const width = parseFiniteInput(event.target.value, { min: 1 }); if (width !== null) run(() => resizePlacementTo(current, selectedPlacements[0].placement_id, width, selectedPlacements[0].footprint_mm.height)); }} /></label>
              <label>Alto mm<input type="number" value={selectedPlacements[0].footprint_mm.height} onChange={(event) => { const height = parseFiniteInput(event.target.value, { min: 1 }); if (height !== null) run(() => resizePlacementTo(current, selectedPlacements[0].placement_id, selectedPlacements[0].footprint_mm.width, height)); }} /></label>
              <div className="cc-ws-muted">Símbolo: {selectedPlacements[0].symbol_id}</div>
              <div className="cc-ws-muted">Capa: {selectedPlacements[0].layer_id} · partes móviles: {selectedParts.length}</div>

              <h4>Partes móviles y vinculaciones</h4>
              {selectedParts.length ? <div className="cc-ws-muted">Partes: {selectedParts.join(", ")}</div> : <div className="cc-ws-muted">El símbolo no declara partes móviles.</div>}
              {selectedVisualBindings.map((binding) => (
                <div key={binding.binding_id} className="cc-ws-reading">
                  <strong>{binding.property}{binding.part_id ? `/${binding.part_id}` : ""}</strong> ← {binding.quantity} [{binding.unit}]
                  <button type="button" onClick={() => run(() => removeVisualBinding(current, binding.binding_id))}>Quitar</button>
                </div>
              ))}
              <div className="cc-ws-form">
                <label>Propiedad
                  <select value={bindingForm.property} onChange={(event) => setBindingForm({ ...bindingForm, property: event.target.value as VisualProperty })}>
                    {["rotation", "translation_x", "translation_y", "scale_x", "scale_y", "flow", "state", "visibility"].map((property) => <option key={property} value={property}>{property}</option>)}
                  </select>
                </label>
                <label>Parte
                  <select value={bindingForm.partId} onChange={(event) => setBindingForm({ ...bindingForm, partId: event.target.value })}>
                    <option value="">Símbolo completo</option>
                    {selectedParts.map((part) => <option key={part} value={part}>{part}</option>)}
                  </select>
                </label>
                <label>Magnitud
                  <select value={bindingForm.quantity} onChange={(event) => {
                    const magnitude = VISUAL_MAGNITUDES[event.target.value];
                    setBindingForm({ ...bindingForm, quantity: event.target.value, unit: magnitude?.units[0] || "" });
                  }}>
                    {Object.keys(VISUAL_MAGNITUDES).map((quantity) => <option key={quantity} value={quantity}>{quantity}</option>)}
                  </select>
                </label>
                <label>Unidad
                  <select value={bindingForm.unit} onChange={(event) => setBindingForm({ ...bindingForm, unit: event.target.value })}>
                    {(VISUAL_MAGNITUDES[bindingForm.quantity]?.units || []).map((unit) => <option key={unit} value={unit}>{unit}</option>)}
                  </select>
                </label>
                <label>Integración
                  <select value={bindingForm.integration} onChange={(event) => setBindingForm({ ...bindingForm, integration: event.target.value as "direct" | "integrate" })}>
                    <option value="direct">directa</option><option value="integrate">integrada</option>
                  </select>
                </label>
                <label>Signo
                  <select value={bindingForm.sign} onChange={(event) => setBindingForm({ ...bindingForm, sign: Number(event.target.value) as 1 | -1 })}>
                    <option value={1}>+1</option><option value={-1}>−1</option>
                  </select>
                </label>
                <label>Escala<input type="number" step="0.1" value={bindingForm.scale} onChange={(event) => setBindingForm({ ...bindingForm, scale: Number(event.target.value) })} /></label>
                <label>Desplazamiento<input type="number" step="0.1" value={bindingForm.offset} onChange={(event) => setBindingForm({ ...bindingForm, offset: Number(event.target.value) })} /></label>
                <button type="button" onClick={addVisualBinding} disabled={mode !== "edit"}>Vincular propiedad</button>
              </div>

              <h4>Telemetría de origen</h4>
              {selectedTelemetry.map((binding) => (
                <div key={binding.binding_id} className="cc-ws-reading">
                  {binding.quantity} [{binding.unit}] · {binding.source}
                  <button type="button" onClick={() => run(() => removeTelemetryBinding(current, binding.binding_id))}>Quitar</button>
                </div>
              ))}
              <div className="cc-ws-form">
                <label>Magnitud
                  <select value={telemetryForm.quantity} onChange={(event) => {
                    const magnitude = VISUAL_MAGNITUDES[event.target.value];
                    setTelemetryForm({ ...telemetryForm, quantity: event.target.value, unit: magnitude?.units[0] || "" });
                  }}>
                    {Object.keys(VISUAL_MAGNITUDES).map((quantity) => <option key={quantity} value={quantity}>{quantity}</option>)}
                  </select>
                </label>
                <label>Unidad
                  <select value={telemetryForm.unit} onChange={(event) => setTelemetryForm({ ...telemetryForm, unit: event.target.value })}>
                    {(VISUAL_MAGNITUDES[telemetryForm.quantity]?.units || []).map((unit) => <option key={unit} value={unit}>{unit}</option>)}
                  </select>
                </label>
                <label>Fuente<input value={telemetryForm.source} onChange={(event) => setTelemetryForm({ ...telemetryForm, source: event.target.value })} /></label>
                <label>Frescura ms<input type="number" value={telemetryForm.staleAfterMs} onChange={(event) => setTelemetryForm({ ...telemetryForm, staleAfterMs: Number(event.target.value) })} /></label>
                <button type="button" onClick={addTelemetryBinding} disabled={mode !== "edit"}>Añadir telemetría</button>
              </div>

              <h4>Relación funcional</h4>
              <div className="cc-ws-form">
                <label>Tipo
                  <select value={relationForm.kind} onChange={(event) => setRelationForm({ ...relationForm, kind: event.target.value as RelationKind, unit: event.target.value === "lead_screw" ? "mm/rev" : "ratio" })}>
                    {["gear", "belt", "coupling", "pulley", "lead_screw", "rack_pinion", "hoist"].map((kind) => <option key={kind} value={kind}>{kind}</option>)}
                  </select>
                </label>
                <label>Con
                  <select value={relationForm.toPlacement} onChange={(event) => setRelationForm({ ...relationForm, toPlacement: event.target.value })}>
                    <option value="">—</option>
                    {current.placements.filter((entry) => entry.placement_id !== selectedPlacements[0].placement_id).map((entry) => <option key={entry.placement_id} value={entry.placement_id}>{entry.placement_id}</option>)}
                  </select>
                </label>
                <label>Ratio<input type="number" step="0.1" value={relationForm.ratio} onChange={(event) => setRelationForm({ ...relationForm, ratio: Number(event.target.value) })} /></label>
                <label>Unidad<input value={relationForm.unit} onChange={(event) => setRelationForm({ ...relationForm, unit: event.target.value })} /></label>
                <label>Signo
                  <select value={relationForm.sign} onChange={(event) => setRelationForm({ ...relationForm, sign: Number(event.target.value) as 1 | -1 })}>
                    <option value={1}>+1</option><option value={-1}>−1</option>
                  </select>
                </label>
                <button type="button" onClick={addRelationBinding} disabled={mode !== "edit" || !relationForm.toPlacement}>Relacionar</button>
              </div>
              {(current.relations || []).filter((relation) => relation.from.placement_id === selectedPlacements[0].placement_id || relation.to.placement_id === selectedPlacements[0].placement_id).map((relation) => (
                <div className="cc-ws-reading" key={relation.relation_id}>
                  {relation.relation_id}: {relation.kind} {relation.ratio}{relation.unit === "mm/rev" ? " mm/rev" : ":1"}
                  <button type="button" onClick={() => run(() => removeRelation(current, relation.relation_id))}>Quitar</button>
                </div>
              ))}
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

          <h3>Conectar componentes</h3>
          <div className="cc-ws-form">
            <label>Desde
              <select value={routeForm.fromPlacement} onChange={(event) => setRouteForm({ ...routeForm, fromPlacement: event.target.value, fromPort: "" })}>
                <option value="">—</option>
                {current.placements.map((placement) => <option key={placement.placement_id} value={placement.placement_id}>{placement.placement_id}</option>)}
              </select>
            </label>
            <label>Puerto origen
              <select value={routeForm.fromPort} onChange={(event) => setRouteForm({ ...routeForm, fromPort: event.target.value })}>
                <option value="">—</option>
                {portsForSymbol(catalog, current.placements.find((placement) => placement.placement_id === routeForm.fromPlacement)?.symbol_id).map((port) => (
                  <option key={port.port_id} value={port.port_id}>{port.port_id} ({port.domain})</option>
                ))}
              </select>
            </label>
            <label>Hasta
              <select value={routeForm.toPlacement} onChange={(event) => setRouteForm({ ...routeForm, toPlacement: event.target.value, toPort: "" })}>
                <option value="">—</option>
                {current.placements.map((placement) => <option key={placement.placement_id} value={placement.placement_id}>{placement.placement_id}</option>)}
              </select>
            </label>
            <label>Puerto destino
              <select value={routeForm.toPort} onChange={(event) => setRouteForm({ ...routeForm, toPort: event.target.value })}>
                <option value="">—</option>
                {portsForSymbol(catalog, current.placements.find((placement) => placement.placement_id === routeForm.toPlacement)?.symbol_id).map((port) => (
                  <option key={port.port_id} value={port.port_id}>{port.port_id} ({port.domain})</option>
                ))}
              </select>
            </label>
            <button type="button" onClick={connectPlacements} disabled={mode !== "edit" || !routeForm.fromPort || !routeForm.toPort}>Crear conexión</button>
          </div>

          <h3>Indicadores</h3>
          <div className={`cc-ws-quality ${errorCount ? "is-error" : ""}`}>{errorCount} errores de vinculación · {disconnected} componentes sin conexión · {staleCount} lecturas obsoletas o inválidas</div>
          {diagnostics.slice(0, 6).map((entry) => (
            <div className={`cc-ws-message is-${entry.severity}`} key={`${entry.code}:${entry.path}`}>{entry.code}: {entry.message}</div>
          ))}

          <h3>Referencias</h3>
          <div className="cc-ws-form">
            <label>Proyecto
              <select value={references.project_id || ""} onChange={(event) => changeReference("project_id", event.target.value)}>
                <option value="">—</option>
                {projects.map((project) => <option key={project.id} value={project.id}>{project.label}</option>)}
              </select>
            </label>
            <label>Secuencia SFC
              <select value={references.sequence_id || ""} onChange={(event) => changeReference("sequence_id", event.target.value)}>
                <option value="">—</option>
                {sequences.map((sequence) => <option key={sequence.id} value={sequence.id}>{sequence.label}</option>)}
              </select>
            </label>
            <label>Escenario
              <select value={references.scenario_id || ""} onChange={(event) => changeReference("scenario_id", event.target.value)}>
                <option value="">—</option>
                {scenarios.map((scenario) => <option key={scenario.id} value={scenario.id}>{scenario.label}</option>)}
              </select>
            </label>
          </div>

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
        ) : inspectorMode === "collapsed" ? (
          <button
            key="inspector-rail"
            type="button"
            className="cc-ws-rail cc-ws-rail-right"
            onClick={() => setPanelPreferences((current) => ({ ...current, right: "expanded" }))}
            aria-label="Expandir panel de propiedades"
            title="Expandir panel de propiedades"
          >
            <Icon name="sliders" size={16} />
            <span>Propiedades</span>
          </button>
        ) : null}
      </div>
    </section>
  );
}

export default SpatialWorkspace;
