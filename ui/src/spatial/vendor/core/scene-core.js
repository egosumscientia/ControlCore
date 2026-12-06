/*
 * ControlCore · núcleo espacial · escena resuelta
 * Funciones reutilizadas y adaptadas del núcleo de escena de makeAutomatic.
 * Opera en milímetros y modelo y-arriba; el adaptador de renderizado invierte y.
 */
(function (global) {
  "use strict";

  const NS = global.ControlCoreSpatialCore = global.ControlCoreSpatialCore || {};
  const G = NS.geometry;
  const SCENE_CONTRACT = "controlcore.scene/1";
  const DEFAULT_LOD_THRESHOLDS = Object.freeze([0.00035, 0.0008, 0.0025]);

  class SpatialContractError extends Error {
    constructor(code, message, details = null) {
      super(message);
      this.name = "SpatialContractError";
      this.code = code;
      this.details = details;
    }
  }

  function fail(code, message, details = null) {
    throw new SpatialContractError(code, message, details);
  }

  function frameMatrices(frames) {
    const byId = new Map(frames.map((frame) => [frame.frame_id, frame]));
    const matrices = new Map();
    const visiting = new Set();
    function resolve(id) {
      if (matrices.has(id)) return matrices.get(id);
      if (visiting.has(id)) fail("SPATIAL_FRAME_CYCLE", `Ciclo de marcos en '${id}'.`, { frame: id });
      visiting.add(id);
      const frame = byId.get(id);
      if (!frame) fail("SPATIAL_FRAME_MISSING", `Marco inexistente '${id}'.`, { frame: id });
      const origin = frame.origin_mm || { x: 0, y: 0 };
      const local = G.compose(
        G.translation(origin.x, origin.y),
        G.rotationDegrees(frame.rotation_deg || 0),
      );
      const world = frame.parent_id === null || frame.parent_id === undefined
        ? local
        : G.compose(resolve(frame.parent_id), local);
      visiting.delete(id);
      matrices.set(id, world);
      return world;
    }
    for (const frame of frames) resolve(frame.frame_id);
    return matrices;
  }

  function ancestors(frameId, frameById) {
    const chain = [];
    let frame = frameById.get(frameId);
    while (frame) {
      chain.push(frame);
      frame = frame.parent_id === null || frame.parent_id === undefined
        ? null : frameById.get(frame.parent_id);
    }
    return chain;
  }

  function itemSignature(item) {
    return JSON.stringify([
      item.kind, item.layer_id, item.transform, item.geometry, item.label,
      item.accessible_label, item.symbol_id, item.status, item.lod_min,
      item.lod_max, item.selectable, item.entity_ref, item.spatial_ref,
    ]);
  }

  function aggregateItem({ id, kind, layer, label, accessibleLabel, bounds, count, frameId, spatialRef, groupKind }) {
    const center = { x: bounds.x + bounds.width / 2, y: bounds.y + bounds.height / 2 };
    return {
      id,
      kind: "aggregate",
      group_kind: groupKind,
      layer_id: layer.id,
      layer_kind: layer.kind,
      order: 0,
      transform: { ...G.IDENTITY },
      geometry: { type: "rect", x: bounds.x, y: bounds.y, width: bounds.width, height: bounds.height },
      bounds: { ...bounds },
      center,
      label,
      accessible_label: accessibleLabel,
      count,
      frame_id: frameId,
      spatial_ref: spatialRef ? { kind: spatialRef.kind, id: spatialRef.id } : null,
      lod_min: 0,
      lod_max: 0,
      selectable: false,
    };
  }

  function lodForScale(scale, thresholds = DEFAULT_LOD_THRESHOLDS) {
    if (!Number.isFinite(scale) || scale <= 0) return 0;
    if (scale >= thresholds[2]) return 3;
    if (scale >= thresholds[1]) return 2;
    if (scale >= thresholds[0]) return 1;
    return 0;
  }

  function validateThresholds(thresholds) {
    if (!Array.isArray(thresholds) || thresholds.length !== 3 ||
      !thresholds.every((value) => Number.isFinite(value) && value > 0) ||
      !(thresholds[0] < thresholds[1] && thresholds[1] < thresholds[2])) {
      fail("SPATIAL_LOD_THRESHOLDS", "Los umbrales LOD deben ser tres números crecientes y positivos.", { thresholds });
    }
    return thresholds;
  }

  function diffScenes(previous, next) {
    const before = new Map((previous?.items || []).map((item) => [item.id, item]));
    const after = new Map((next?.items || []).map((item) => [item.id, item]));
    const added = [];
    const removed = [];
    const changed = [];
    const unchanged = [];
    for (const [id, item] of after) {
      if (!before.has(id)) added.push(id);
      else if (itemSignature(before.get(id)) !== itemSignature(item)) changed.push(id);
      else unchanged.push(id);
    }
    for (const id of before.keys()) if (!after.has(id)) removed.push(id);
    return {
      added, removed, changed, unchanged,
      counts: { added: added.length, removed: removed.length, changed: changed.length, unchanged: unchanged.length },
    };
  }

  NS.SCENE_CONTRACT = SCENE_CONTRACT;
  NS.DEFAULT_LOD_THRESHOLDS = DEFAULT_LOD_THRESHOLDS;
  NS.SpatialContractError = SpatialContractError;
  NS.sceneCore = {
    SCENE_CONTRACT,
    DEFAULT_LOD_THRESHOLDS,
    SpatialContractError,
    frameMatrices,
    ancestors,
    itemSignature,
    aggregateItem,
    lodForScale,
    validateThresholds,
    diffScenes,
  };
})(typeof window !== "undefined" ? window : globalThis);
