import { applyVisualTransform, resolveVisualValue, type ReadingStatus } from "./physical-bindings";
import type {
  SceneItem,
  SceneItemVisual,
  SpatialDocument,
  VisualBinding,
} from "./types";

/**
 * B47.3 — motor de animación exclusivamente visual.
 *
 * Reglas:
 * - usa tiempo de simulación, no el reloj de pared;
 * - no modifica documentos, telemetría, física, API ni núcleo;
 * - sin lectura válida conserva la última representación y marca la calidad;
 * - la interpolación es visual y acotada; nunca inventa magnitudes.
 */

export type AnimationReading = {
  spatial_id?: string;
  quantity: string;
  value: number | null;
  unit?: string;
  status?: ReadingStatus;
};

export type AnimationRecall = {
  reading: AnimationReading | null;
  status: ReadingStatus;
};

export type AnimationFrame = {
  spatial_id: string;
  visual: SceneItemVisual;
  quality: ReadingStatus;
  active: boolean;
};

export type AnimationPatch = { id: string; patch: Partial<SceneItem> };

export type PlaybackState = {
  playing: boolean;
  rate: number;
  sim_time_ms: number;
};

const MAX_SIM_MS = 1e12;
const MIN_SCALE = 0.05;

function keyOf(spatialId: string, quantity: string): string {
  return `${spatialId}/${quantity}`;
}

function integrationFactor(quantity: string, property: string): number {
  if (property === "rotation" && quantity === "shaft_speed_rpm") return 6; // rpm → deg/s
  if (property === "flow" && quantity === "shaft_speed_rpm") return 1 / 60; // rpm → rev/s
  if ((property === "translation_x" || property === "translation_y") && quantity === "velocity_mm_s") return 1;
  if ((property === "translation_x" || property === "translation_y") && quantity === "shaft_speed_rpm") return 6;
  return 0;
}

function worstStatus(values: ReadingStatus[]): ReadingStatus {
  if (values.some((status) => status === "invalid")) return "invalid";
  if (values.some((status) => status === "unknown")) return "unknown";
  if (values.some((status) => status === "stale")) return "stale";
  return "valid";
}

function hasDirectProperty(bindings: VisualBinding[], spatialId: string, property: string): boolean {
  return bindings.some((binding) => binding.spatial_id === spatialId && binding.property === property);
}

function rotationOf(visual: SceneItemVisual): number | null {
  if (typeof visual.rotation_deg === "number") return visual.rotation_deg;
  const parts = visual.parts || {};
  for (const value of Object.values(parts)) {
    if (typeof value.rotation_deg === "number") return value.rotation_deg;
  }
  return null;
}

function setRotation(visual: SceneItemVisual, value: number): void {
  const parts = visual.parts || {};
  const first = Object.keys(parts)[0];
  if (first) {
    visual.parts = { ...parts, [first]: { ...parts[first], rotation_deg: value } };
    return;
  }
  visual.rotation_deg = value;
}

function phaseFromTime(simTimeMs: number, magnitude: number, sign: 1 | -1): number {
  const cycles = (simTimeMs / 1000) * Math.abs(magnitude) * 0.1 * sign;
  return ((cycles % 1) + 1) % 1;
}

export function readingsFromSnapshot(
  snapshot: Array<{ spatial_id: string; quantity: string; value: number | null; unit?: string; status?: ReadingStatus }>,
): AnimationReading[] {
  return snapshot.map((entry) => ({
    spatial_id: entry.spatial_id,
    quantity: entry.quantity,
    value: entry.value,
    unit: entry.unit,
    status: entry.status,
  }));
}

export class AnimationEngine {
  readonly document: SpatialDocument;
  private readonly bindings: VisualBinding[];
  private readonly readings = new Map<string, AnimationReading>();
  private readonly accumulators = new Map<string, number>();
  private readonly lastVisuals = new Map<string, SceneItemVisual>();
  private lastStatus = new Map<string, ReadingStatus>();
  private simTimeMs = 0;
  private elapsedMs = 0;

  constructor(document: SpatialDocument) {
    this.document = document;
    this.bindings = [...(document.bindings.visual || [])];
  }

  get timeMs(): number { return this.simTimeMs; }
  get bindingCount(): number { return this.bindings.length; }
  get relationCount(): number { return (this.document.relations || []).length; }

  setReadings(readings: AnimationReading[], nowMs = this.simTimeMs): void {
    this.readings.clear();
    for (const reading of readings) {
      if (!reading.spatial_id) continue;
      this.readings.set(keyOf(reading.spatial_id, reading.quantity), reading);
    }
    this.lastStatus = new Map();
    for (const binding of this.bindings) {
      const reading = this.readings.get(keyOf(binding.spatial_id, binding.quantity));
      const status = resolveVisualValue(binding, reading).status;
      const previous = this.lastStatus.get(binding.binding_id);
      if (status === "valid" || status === "stale" || previous === undefined) {
        this.lastStatus.set(binding.binding_id, status);
      }
    }
    if (!Number.isFinite(nowMs)) this.simTimeMs = this.simTimeMs;
  }

  /** Avanza el tiempo de simulación e integra velocidades de forma determinista. */
  advance(dtMs: number): void {
    if (!Number.isFinite(dtMs) || dtMs <= 0) return;
    const seconds = dtMs / 1000;
    for (const binding of this.bindings) {
      if (binding.integration !== "integrate") continue;
      const factor = integrationFactor(binding.quantity, binding.property);
      if (!factor) continue;
      const reading = this.currentReading(binding);
      if (!reading || reading.status !== "valid") continue;
      if (typeof reading.value !== "number" || !Number.isFinite(reading.value)) continue;
      const key = binding.binding_id;
      const previous = this.accumulators.get(key) || 0;
      this.accumulators.set(key, previous + reading.value * factor * seconds);
    }
    this.simTimeMs = Math.min(MAX_SIM_MS, this.simTimeMs + dtMs);
    this.elapsedMs += dtMs;
  }

  reset(): void {
    this.accumulators.clear();
    this.lastVisuals.clear();
    this.lastStatus.clear();
    this.simTimeMs = 0;
    this.elapsedMs = 0;
  }

  /**
   * Reconstruye el estado integrado desde una historia de lecturas. Es la
   * operación determinista para reproducir o buscar un instante.
   */
  replay(history: Array<{ dt_ms: number; readings: AnimationReading[] }>): void {
    this.reset();
    for (const step of history) {
      this.setReadings(step.readings);
      this.advance(step.dt_ms);
    }
  }

  seek(simTimeMs: number, history?: Array<{ dt_ms: number; readings: AnimationReading[] }>): void {
    if (!Number.isFinite(simTimeMs)) return;
    if (history) {
      // Replay only up to the requested instant. Replaying the full history
      // and then relabeling the time reports accumulators from the end.
      this.reset();
      const target = Math.max(0, Math.min(MAX_SIM_MS, simTimeMs));
      for (const step of history) {
        if (this.simTimeMs + step.dt_ms <= target) {
          this.setReadings(step.readings);
          this.advance(step.dt_ms);
        } else {
          this.setReadings(step.readings);
          this.advance(target - this.simTimeMs);
          break;
        }
      }
      this.simTimeMs = target;
      return;
    }
    this.simTimeMs = Math.max(0, Math.min(MAX_SIM_MS, simTimeMs));
  }

  frame(): AnimationFrame[] {
    const grouped = new Map<string, VisualBinding[]>();
    for (const binding of this.bindings) {
      const list = grouped.get(binding.spatial_id) || [];
      list.push(binding);
      grouped.set(binding.spatial_id, list);
    }
    const frames: AnimationFrame[] = [];
    for (const [spatialId, bindings] of grouped.entries()) {
      const previous = this.lastVisuals.get(spatialId) || {};
      const visual: SceneItemVisual = {
        ...previous,
        translate_mm: previous.translate_mm ? { ...previous.translate_mm } : undefined,
        scale: previous.scale ? { ...previous.scale } : undefined,
        parts: previous.parts ? Object.fromEntries(Object.entries(previous.parts).map(([id, value]) => [id, { ...value }])) : undefined,
      };
      const statuses: ReadingStatus[] = [];
      let active = false;
      for (const binding of bindings) {
        const reading = this.currentReading(binding);
        if (!reading) {
          statuses.push(this.lastStatus.get(binding.binding_id) || "unknown");
          continue;
        }
        const resolved = resolveVisualValue(binding, reading);
        statuses.push(resolved.status);
        if (resolved.value === null) continue;
        const value = binding.integration === "integrate"
          ? this.integratedValue(binding)
          : resolved.value;
        if (value === null) continue;
        this.applyProperty(visual, binding, value, reading);
        if (resolved.status === "valid") active = true;
      }
      this.lastVisuals.set(spatialId, visual);
      frames.push({
        spatial_id: spatialId,
        visual,
        quality: worstStatus(statuses.length ? statuses : ["unknown"]),
        active,
      });
    }
    this.applyRelations(frames, new Set(grouped.keys()));
    return frames;
  }

  /**
   * B47.4: el movimiento acoplado solo procede de relaciones explícitas. Una
   * ruta gráfica por sí sola nunca genera movimiento. La relación no sobreescribe
   * una propiedad que ya tenga vínculo directo.
   */
  private applyRelations(frames: AnimationFrame[], direct: Set<string>): void {
    const relations = this.document.relations || [];
    if (!relations.length) return;
    const byId = new Map(frames.map((frame) => [frame.spatial_id, frame]));
    const ensureFrame = (spatialId: string): AnimationFrame => {
      const existing = byId.get(spatialId);
      if (existing) return existing;
      const created: AnimationFrame = {
        spatial_id: spatialId,
        visual: this.lastVisuals.get(spatialId) || {},
        quality: "valid",
        active: false,
      };
      frames.push(created);
      byId.set(spatialId, created);
      return created;
    };
    for (const relation of relations) {
      const source = ensureFrame(relation.from.placement_id);
      const target = ensureFrame(relation.to.placement_id);
      const rotation = rotationOf(source.visual);
      if (rotation === null) continue;
      if (relation.kind === "lead_screw" || relation.kind === "rack_pinion" || relation.kind === "hoist") {
        const translation = (relation.sign * rotation * relation.ratio) / 360;
        const axis = relation.kind === "hoist" ? "y" : "x";
        if (hasDirectProperty(this.bindings, target.spatial_id, axis === "y" ? "translation_y" : "translation_x")) continue;
        if (axis === "y") {
          target.visual.translate_mm = { x: target.visual.translate_mm?.x || 0, y: translation };
        } else {
          target.visual.translate_mm = { x: translation, y: target.visual.translate_mm?.y || 0 };
        }
        target.active = true;
      } else {
        if (hasDirectProperty(this.bindings, target.spatial_id, "rotation")) continue;
        setRotation(target.visual, relation.sign * rotation * relation.ratio);
        target.active = true;
      }
      this.lastVisuals.set(target.spatial_id, target.visual);
    }
  }

  private currentReading(binding: VisualBinding): AnimationReading | null {
    return this.readings.get(keyOf(binding.spatial_id, binding.quantity)) || null;
  }

  private integratedValue(binding: VisualBinding): number | null {
    const value = this.accumulators.get(binding.binding_id);
    if (value === undefined || !Number.isFinite(value)) return null;
    return applyVisualTransform(binding, value);
  }

  private applyProperty(visual: SceneItemVisual, binding: VisualBinding, value: number, reading: AnimationReading): void {
    const transformed = binding.integration === "direct"
      ? applyVisualTransform(binding, value)
      : value;
    const part = binding.part_id ? (visual.parts?.[binding.part_id] || {}) : null;
    const target = (next: Partial<NonNullable<SceneItemVisual["parts"]>[string]>) => {
      if (binding.part_id) {
        visual.parts = { ...(visual.parts || {}), [binding.part_id]: { ...(part || {}), ...next } };
      }
    };
    switch (binding.property) {
      case "rotation":
        if (binding.part_id) target({ rotation_deg: transformed });
        else visual.rotation_deg = transformed;
        break;
      case "translation_x":
        if (binding.part_id) target({ translate_mm: { x: transformed, y: part?.translate_mm?.y || 0 } });
        else visual.translate_mm = { x: transformed, y: visual.translate_mm?.y || 0 };
        break;
      case "translation_y":
        if (binding.part_id) target({ translate_mm: { x: part?.translate_mm?.x || 0, y: transformed } });
        else visual.translate_mm = { x: visual.translate_mm?.x || 0, y: transformed };
        break;
      case "scale_x": {
        const scale = Math.max(MIN_SCALE, transformed);
        if (binding.part_id) target({ scale: { x: scale, y: part?.scale?.y ?? 1 } });
        else visual.scale = { x: scale, y: visual.scale?.y ?? 1 };
        break;
      }
      case "scale_y": {
        const scale = Math.max(MIN_SCALE, transformed);
        if (binding.part_id) target({ scale: { x: part?.scale?.x ?? 1, y: scale } });
        else visual.scale = { x: visual.scale?.x ?? 1, y: scale };
        break;
      }
      case "flow": {
        const phase = binding.integration === "integrate"
          ? ((transformed % 1) + 1) % 1
          : phaseFromTime(this.simTimeMs, transformed || 1, binding.sign);
        visual.flow = {
          active: reading.status === "valid",
          phase,
          direction: binding.sign,
        };
        break;
      }
      case "visibility":
        if (binding.part_id) target({ visible: transformed > 0.5 });
        else visual.opacity = transformed > 0.5 ? 1 : 0;
        break;
      case "state":
        visual.opacity = transformed > 0.5 ? 1 : 0.55;
        break;
      default:
        break;
    }
  }
}

/** Convierte los frames en parches incrementales para el renderizador. */
export function animationPatches(frames: AnimationFrame[]): AnimationPatch[] {
  return frames.map((frame) => ({ id: frame.spatial_id, patch: { visual: frame.visual } }));
}

/** Utilidad pura para animaciones directas sin integración. */
export function computeDirectFrame(
  document: SpatialDocument,
  readings: AnimationReading[],
  simTimeMs: number,
): AnimationFrame[] {
  const engine = new AnimationEngine(document);
  engine.setReadings(readings);
  engine.seek(simTimeMs);
  return engine.frame();
}

export class AnimationPlayer {
  readonly engine: AnimationEngine;
  state: PlaybackState = { playing: false, rate: 1, sim_time_ms: 0 };
  private onFrame: (frames: AnimationFrame[], state: PlaybackState) => void;
  private lastWallMs: number | null = null;

  constructor(engine: AnimationEngine, onFrame: (frames: AnimationFrame[], state: PlaybackState) => void) {
    this.engine = engine;
    this.onFrame = onFrame;
  }

  play(): PlaybackState {
    this.state.playing = true;
    this.lastWallMs = null;
    return { ...this.state };
  }

  pause(): PlaybackState {
    this.state.playing = false;
    this.lastWallMs = null;
    return { ...this.state };
  }

  setRate(rate: number): PlaybackState {
    this.state.rate = Number.isFinite(rate) ? Math.max(0.05, Math.min(16, rate)) : 1;
    return { ...this.state };
  }

  step(dtMs: number): AnimationFrame[] {
    this.engine.advance(dtMs);
    this.state.sim_time_ms = this.engine.timeMs;
    const frames = this.engine.frame();
    this.onFrame(frames, { ...this.state });
    return frames;
  }

  seek(simTimeMs: number, history?: Array<{ dt_ms: number; readings: AnimationReading[] }>): AnimationFrame[] {
    this.engine.seek(simTimeMs, history);
    this.state.sim_time_ms = this.engine.timeMs;
    const frames = this.engine.frame();
    this.onFrame(frames, { ...this.state });
    return frames;
  }

  /** Debe invocarse desde requestAnimationFrame con el reloj de pared. */
  tick(wallNowMs: number): AnimationFrame[] {
    if (!this.state.playing) return [];
    if (this.lastWallMs === null) this.lastWallMs = wallNowMs;
    const wallDelta = Math.max(0, Math.min(100, wallNowMs - this.lastWallMs));
    this.lastWallMs = wallNowMs;
    if (wallDelta <= 0) return [];
    return this.step(wallDelta * this.state.rate);
  }
}
