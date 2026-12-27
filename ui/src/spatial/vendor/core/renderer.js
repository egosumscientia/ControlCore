/*
 * ControlCore · núcleo espacial · adaptador de renderizado SVG/DOM
 * Implementa SpatialRenderer sobre una escena ya resuelta. No conoce el
 * documento espacial ni el dominio eléctrico: dibuja, virtualiza, hace culling
 * y expone hit testing y accesibilidad.
 */
(function (global) {
  "use strict";

  const NS = global.ControlCoreSpatialCore = global.ControlCoreSpatialCore || {};
  const G = NS.geometry;
  const SVG_NS = "http://www.w3.org/2000/svg";

  const PALETTE = Object.freeze({
    background: "#0c1218",
    surface: "#111920",
    text: "#dce8f3",
    muted: "#8fa1b3",
    focus: "#7cc3ec",
    selection: "#7cc3ec",
    level_fill: "#101820",
    level_stroke: "#31475a",
    area_fill: "#12202b",
    area_stroke: "#3b5a72",
    route: "#5d8199",
    aggregate: "#cfe0ee",
    aggregate_fill: "#13202b",
    symbol_stroke: "#d6e4f0",
    symbol_contrast: "#f4fbff",
    status_text: "#071018",
    symbol_categories: {
      motor: "#63b3e8",
      drive: "#e0b25e",
      supply: "#e58a8a",
      sensor: "#8fd0f2",
      controller: "#b3a6ee",
      load: "#6bd1c3",
      protection: "#efb44f",
      connectivity: "#9fb2c4",
      transmission: "#c49aee",
      fluid: "#4fc9dc",
      conveying: "#7bd69b",
      air: "#84c8ee",
      lifting: "#e8c15c",
      pneumatic: "#a6c4dd",
      winding: "#e39ac9",
      motion: "#9cc0e0",
    },
    symbols: {
      "symbol.fallback": "#8fa1b3",
      "equipment.generic": "#9fb2c4",
    },
    status: {
      ok: { label: "correcto", color: "#43c58c", glyph: "✓" },
      warn: { label: "aviso", color: "#e9b44c", glyph: "!" },
      alarm: { label: "alarma", color: "#ef6b6b", glyph: "×" },
      unknown: { label: "desconocido", color: "#8d9dac", glyph: "?" },
      offline: { label: "sin conexión", color: "#6f7f8f", glyph: "–" },
    },
  });

  function svgElement(tag, attributes = {}, className = null, text = null) {
    const node = global.document.createElementNS(SVG_NS, tag);
    for (const [name, value] of Object.entries(attributes)) {
      if (value !== undefined && value !== null) node.setAttribute(name, String(value));
    }
    if (className) node.setAttribute("class", className);
    if (text !== null) node.textContent = text;
    return node;
  }

  function statusInfo(status) {
    return PALETTE.status[status] || PALETTE.status.unknown;
  }

  function symbolColor(symbolId, category) {
    if (category && PALETTE.symbol_categories[category]) return PALETTE.symbol_categories[category];
    if (PALETTE.symbols[symbolId]) return PALETTE.symbols[symbolId];
    const parts = String(symbolId || "").toLowerCase().split(".");
    for (const part of parts) {
      if (PALETTE.symbol_categories[part]) return PALETTE.symbol_categories[part];
      if (PALETTE.symbols[part]) return PALETTE.symbols[part];
    }
    return PALETTE.symbols["symbol.fallback"];
  }

  function shadeHex(hex, factor) {
    const match = /^#([0-9a-f]{6})$/i.exec(String(hex || ""));
    if (!match) return hex;
    const value = parseInt(match[1], 16);
    const clamp = (channel) => Math.max(0, Math.min(255, Math.round(channel * factor)));
    const r = clamp((value >> 16) & 255);
    const g = clamp((value >> 8) & 255);
    const b = clamp(value & 255);
    return `rgb(${r}, ${g}, ${b})`;
  }

  function roleColor(role, body, contrast) {
    if (role === "body") return body;
    if (role === "stroke") return PALETTE.symbol_stroke;
    if (role === "contrast") return contrast;
    if (role === "body-soft") return shadeHex(body, 1.24);
    if (role === "body-dim") return shadeHex(body, 0.68);
    if (role === "body-deep") return shadeHex(body, 0.44);
    if (role === "shadow") return "rgba(3, 8, 12, 0.42)";
    if (role === "none" || role === "transparent") return "none";
    return body;
  }

  function structuralSignature(item) {
    return JSON.stringify([
      item.kind, item.layer_id, item.geometry, item.symbol_id,
      item.label, item.entity_ref, item.spatial_ref,
    ]);
  }

  function localBounds(outline) {
    if (!outline) return { x: -1, y: -1, width: 2, height: 2 };
    if (outline.type === "rect") {
      return { x: outline.x, y: outline.y, width: outline.width, height: outline.height };
    }
    return G.boundsOfPoints(outline.points || []);
  }

  class SpatialIndex {
    constructor(items, bounds) {
      this.items = items;
      this.overflow = [];
      this.cellSize = Math.max(500, Math.min(5000, Math.min(bounds.width, bounds.height) / 48 || 1000));
      this.minX = bounds.x;
      this.minY = bounds.y;
      this.cells = new Map();
      for (const item of items) this._insert(item);
    }

    _insert(item) {
      const b = item.bounds;
      const x0 = Math.floor((b.x - this.minX) / this.cellSize);
      const y0 = Math.floor((b.y - this.minY) / this.cellSize);
      const x1 = Math.floor((b.x + b.width - this.minX) / this.cellSize);
      const y1 = Math.floor((b.y + b.height - this.minY) / this.cellSize);
      const count = (x1 - x0 + 1) * (y1 - y0 + 1);
      if (!Number.isFinite(count) || count > 64) {
        this.overflow.push(item);
        return;
      }
      for (let x = x0; x <= x1; x++) {
        for (let y = y0; y <= y1; y++) {
          const key = `${x}:${y}`;
          if (!this.cells.has(key)) this.cells.set(key, []);
          this.cells.get(key).push(item);
        }
      }
    }

    query(bounds) {
      const x0 = Math.floor((bounds.x - this.minX) / this.cellSize);
      const y0 = Math.floor((bounds.y - this.minY) / this.cellSize);
      const x1 = Math.floor((bounds.x + bounds.width - this.minX) / this.cellSize);
      const y1 = Math.floor((bounds.y + bounds.height - this.minY) / this.cellSize);
      const found = new Map();
      for (let x = x0; x <= x1; x++) {
        for (let y = y0; y <= y1; y++) {
          const list = this.cells.get(`${x}:${y}`);
          if (!list) continue;
          for (const item of list) {
            if (!found.has(item.id) && G.intersects(item.bounds, bounds)) found.set(item.id, item);
          }
        }
      }
      for (const item of this.overflow) {
        if (!found.has(item.id) && G.intersects(item.bounds, bounds)) found.set(item.id, item);
      }
      return Array.from(found.values());
    }
  }

  class SpatialRenderer {
    mount() { throw new Error("SpatialRenderer.mount no implementado"); }
    unmount() { throw new Error("SpatialRenderer.unmount no implementado"); }
    setScene() { throw new Error("SpatialRenderer.setScene no implementado"); }
    updateScene() { throw new Error("SpatialRenderer.updateScene no implementado"); }
    setViewport() { throw new Error("SpatialRenderer.setViewport no implementado"); }
    setSelection() { throw new Error("SpatialRenderer.setSelection no implementado"); }
    setLayerVisibility() { throw new Error("SpatialRenderer.setLayerVisibility no implementado"); }
    renderNow() { throw new Error("SpatialRenderer.renderNow no implementado"); }
    hitTest() { throw new Error("SpatialRenderer.hitTest no implementado"); }
    focusItem() { throw new Error("SpatialRenderer.focusItem no implementado"); }
    announce() { throw new Error("SpatialRenderer.announce no implementado"); }
    getStats() { throw new Error("SpatialRenderer.getStats no implementado"); }
    destroy() { throw new Error("SpatialRenderer.destroy no implementado"); }
  }

  class SvgSpatialRenderer extends SpatialRenderer {
    constructor(container, options = {}) {
      super();
      this.container = container;
      this.symbolLibrary = options.symbolLibrary || NS.SYMBOL_LIBRARY;
      this.maxNodes = options.maxNodes || 4000;
      this.overscanPx = options.overscanPx || 96;
      this.scene = null;
      this.viewport = { scale: 1, tx: 0, ty: 0, width: 800, height: 600, lod: 1 };
      this.layerGroups = new Map();
      this.labelGroups = new Map();
      this.nodeMap = new Map();
      this.routeBatches = new Map();
      this.detachedNodes = new Map();
      this.pool = [];
      this.itemIndex = new Map();
      this.selectedItemId = null;
      this.selectedItemIds = new Set();
      this.focusItemId = null;
      this.onItemActivate = null;
      this._raf = 0;
      this._needsRender = false;
      this._structureVersion = 0;
      this._metaVersion = 0;
      this.stats = {
        totalItems: 0,
        visibleCandidates: 0,
        culled: 0,
        renderedNodes: 0,
        pooledNodes: 0,
        virtualized: 0,
        aggregated: false,
        mode: "idle",
        lod: 1,
        scale: 1,
        renderPasses: 0,
        nodesCreated: 0,
        nodesReused: 0,
        nodesRemoved: 0,
        incrementalUpdates: 0,
        labelsVisible: 0,
        labelsHidden: 0,
        routeBatches: 0,
        routeCount: 0,
        lastRenderMs: 0,
      };
    }

    mount() {
      if (this.root) return this;
      const isometric = String(this.symbolLibrary?.id || "").includes("@iso25d");
      this.root = global.document.createElement("div");
      this.root.className = isometric ? "cc-spatial-root cc-spatial-root-iso" : "cc-spatial-root";
      this.root.style.position = "relative";
      const instructionsId = `cc-spatial-instructions-${++SvgSpatialRenderer.uid}`;
      this.svg = svgElement("svg", {
        class: "cc-spatial-svg",
        role: "application",
        tabindex: "0",
        "aria-label": isometric ? "Plano isométrico 2.5D ilustrativo interactivo" : "Plano 2D interactivo",
        "aria-describedby": instructionsId,
        "aria-roledescription": isometric ? "plano isométrico 2.5D ilustrativo" : "plano 2D interactivo",
      });
      this.svg.setAttribute("width", "100%");
      this.svg.setAttribute("height", "100%");
      this.svg.setAttribute("preserveAspectRatio", "xMidYMid meet");
      const title = svgElement("title", {}, null, isometric ? "Plano isométrico 2.5D ilustrativo" : "Plano 2D");
      const desc = svgElement("desc", { id: instructionsId }, null,
        "Use Tab para recorrer elementos, flechas para desplazar, más y menos para ampliar, " +
        "Inicio para ajustar la vista, RePág y AvPág para cambiar de planta, Enter o espacio " +
        "para seleccionar y Escape para limpiar la selección.");
      this.svg.append(title, desc);
      this.viewportGroup = svgElement("g", { class: "cc-spatial-viewport" });
      this.svg.append(this.viewportGroup);
      this.liveRegion = global.document.createElement("div");
      this.liveRegion.className = "cc-spatial-live";
      this.liveRegion.setAttribute("aria-live", "polite");
      this.liveRegion.setAttribute("aria-atomic", "true");
      this.root.append(this.svg, this.liveRegion);
      this.container.append(this.root);
      this._buildSymbolDefinitions();
      if (this.scene) {
        this._syncLayers();
        this._pruneNodesNotInScene();
      }
      this.svg.addEventListener("click", (event) => {
        const target = event.target.closest?.("[data-item-id]");
        if (target && this.onItemActivate) this.onItemActivate(target.getAttribute("data-item-id"), event);
      });
      return this;
    }

    unmount() {
      if (this._raf) global.cancelAnimationFrame(this._raf);
      this._raf = 0;
      this.root?.remove();
      this.root = null;
      this.nodeMap.clear();
      this.pool.length = 0;
      this.layerGroups.clear();
      this.labelGroups.clear();
      this.routeBatches.clear();
      this.detachedNodes.clear();
    }

    _buildSymbolDefinitions() {
      if (this.defs || !this.svg) return;
      this.defs = svgElement("defs", { class: "cc-spatial-defs" });
      this.defPrefix = `cc-s-${++SvgSpatialRenderer.uid}`;
      for (const [symbolId, symbol] of Object.entries(this.symbolLibrary.symbols)) {
        const group = svgElement("g", { id: `${this.defPrefix}-sym-${symbolId}` });
        const body = symbolColor(symbolId, symbol.category);
        for (const primitive of symbol.primitives) {
          const shape = this._buildPrimitive(primitive, body, PALETTE.symbol_contrast);
          if (shape) group.append(shape);
        }
        this.defs.append(group);
      }
      this.svg.prepend(this.defs);
    }

    _symbolHref(symbolId) {
      return `#${this.defPrefix}-sym-${symbolId}`;
    }

    _sortedLayers() {
      return (this.scene?.layers || []).slice().sort((a, b) => a.order - b.order || a.id.localeCompare(b.id));
    }

    _layerGroup(layer) {
      if (this.layerGroups.has(layer.id)) return this.layerGroups.get(layer.id);
      const group = svgElement("g", {
        class: `cc-spatial-layer cc-spatial-layer-${layer.kind}`,
        "data-layer-id": layer.id,
        "data-layer-kind": layer.kind,
      });
      group.setAttribute("aria-hidden", layer.visible ? "false" : "true");
      if (!layer.visible) group.setAttribute("hidden", "hidden");
      const labels = svgElement("g", { class: "cc-spatial-layer-labels", "pointer-events": "none" });
      group.append(labels);
      this.layerGroups.set(layer.id, group);
      this.labelGroups.set(layer.id, labels);
      this.viewportGroup.append(group);
      return group;
    }

    _syncLayers() {
      if (!this.viewportGroup) return;
      const layers = this._sortedLayers();
      for (const layer of layers) this._layerGroup(layer);
      for (const [id, group] of this.layerGroups) {
        if (!layers.some((layer) => layer.id === id)) {
          group.remove();
          this.layerGroups.delete(id);
          this.labelGroups.delete(id);
          this.routeBatches.delete(id);
        }
      }
      for (const layer of layers) this.viewportGroup.append(this.layerGroups.get(layer.id));
      this._applyLayerVisibility();
    }

    _layerVisible(layerId) {
      const layer = (this.scene?.layers || []).find((entry) => entry.id === layerId);
      return !layer || layer.visible;
    }

    _applyLayerVisibility() {
      if (!this.scene) return;
      for (const layer of this.scene.layers) {
        const group = this.layerGroups.get(layer.id);
        if (!group) continue;
        if (layer.visible) group.removeAttribute("hidden");
        else group.setAttribute("hidden", "hidden");
        group.setAttribute("aria-hidden", layer.visible ? "false" : "true");
      }
      const labels = this.scene.layers.find((layer) => layer.kind === "annotation");
      const statuses = this.scene.layers.find((layer) => layer.kind === "overlay");
      const magnitudes = this.scene.layers.find((layer) => layer.kind === "overlay");
      this.root?.classList.toggle("cc-spatial-hide-labels", labels ? !labels.visible : false);
      this.root?.classList.toggle("cc-spatial-hide-status", statuses ? !statuses.visible : false);
      this.root?.classList.toggle("cc-spatial-hide-magnitude", magnitudes ? !magnitudes.visible : false);
    }

    setScene(scene) {
      const previous = this.scene;
      this.scene = scene;
      this.itemIndex = new Map((scene.items || []).map((item) => [item.id, item]));
      this.levelAggregates = scene.level_aggregates || [];
      this.areaAggregates = scene.area_aggregates || [];
      this.groupAggregates = scene.group_aggregates || [];
      this.siteAggregate = scene.site_aggregate || null;
      this.aggregateIndex = new Map();
      const aggregatePool = [...this.levelAggregates, ...this.areaAggregates, ...this.groupAggregates];
      if (this.siteAggregate) aggregatePool.push(this.siteAggregate);
      for (const item of aggregatePool) this.aggregateIndex.set(item.id, item);
      this.index = new SpatialIndex(scene.items || [], scene.bounds);
      this._metaVersion += 1;
      for (const node of this.detachedNodes.values()) node.remove();
      this.detachedNodes.clear();
      this._syncLayers();
      this.stats.totalItems = scene.items.length;
      if (previous) {
        this._pruneNodesNotInScene();
        this.stats.incrementalUpdates += 1;
      }
      this.requestRender();
      return this;
    }

    updateScene(scene) {
      return this.setScene(scene);
    }

    _pruneNodesNotInScene() {
      for (const id of Array.from(this.nodeMap.keys())) {
        if (!this.itemIndex.has(id) && !this.aggregateIndex.has(id)) this._unmountNode(id, false);
      }
    }

    patchItems(patches) {
      if (!this.scene) return [];
      const changed = [];
      const structural = [];
      for (const entry of patches) {
        const id = typeof entry === "string" ? entry : entry.id;
        const patch = typeof entry === "string" ? {} : entry.patch || entry;
        const item = this.itemIndex.get(id);
        if (!item) continue;
        const before = structuralSignature(item);
        Object.assign(item, patch);
        if (item.bounds && (patch.bounds || patch.center)) {
          // La escena es autoridad sobre bounds; una actualización de sólo
          // estado no debe inventar geometría.
        }
        changed.push(id);
        if (structuralSignature(item) !== before) structural.push(id);
        const node = this.nodeMap.get(id);
        if (node) {
          if (structuralSignature(item) !== node.__structuralSignature) this._rebuildNodeContent(node, item);
          this._updateNodeMeta(node, item);
          this._applyDynamic(node, item);
        }
        const detached = this.detachedNodes.get(id);
        if (detached) {
          detached.remove();
          this.detachedNodes.delete(id);
        }
      }
      if (structural.length) {
        this.index = new SpatialIndex(this.scene.items, this.scene.bounds);
        this._metaVersion += 1;
      }
      this.stats.incrementalUpdates += 1;
      this.requestRender();
      return changed;
    }

    setViewport(viewport) {
      this.viewport = { ...this.viewport, ...viewport };
      this.requestRender();
    }

    setSelection(itemId) {
      const ids = (Array.isArray(itemId) ? itemId : itemId ? [itemId] : []).filter(Boolean);
      const previous = this.selectedItemIds || new Set();
      this.selectedItemIds = new Set(ids);
      this.selectedItemId = ids[0] || null;
      for (const id of previous) {
        if (!this.selectedItemIds.has(id) && this.nodeMap.has(id)) this._applySelection(this.nodeMap.get(id), id);
      }
      for (const id of this.selectedItemIds) {
        if (this.nodeMap.has(id)) this._applySelection(this.nodeMap.get(id), id);
      }
      this.requestRender();
    }

    setFocus(itemId) {
      this.focusItemId = itemId || null;
    }

    setLayerVisibility(layerId, visible) {
      if (!this.scene) return;
      const layer = this.scene.layers.find((entry) => entry.id === layerId);
      if (!layer) return;
      layer.visible = Boolean(visible);
      this._applyLayerVisibility();
      this.requestRender();
    }

    requestRender() {
      this._needsRender = true;
      if (this._raf) return;
      this._raf = global.requestAnimationFrame(() => {
        this._raf = 0;
        if (this._needsRender) this.renderNow();
      });
    }

    renderNow() {
      if (this._raf) {
        global.cancelAnimationFrame(this._raf);
        this._raf = 0;
      }
      if (!this.scene || !this.root) return this.stats;
      const started = global.performance.now();
      this._needsRender = false;
      this._render();
      this.stats.lastRenderMs = global.performance.now() - started;
      this.stats.renderPasses += 1;
      return this.stats;
    }

    _viewportWorldRect() {
      const { scale, tx, ty, width, height } = this.viewport;
      return { x: -tx / scale, y: -ty / scale, width: width / scale, height: height / scale };
    }

    _render() {
      const lod = this.viewport.lod;
      const world = this._viewportWorldRect();
      const margin = this.overscanPx / this.viewport.scale;
      const expanded = G.expandBounds(world, margin);
      const plan = this._planRender(expanded, lod);
      this._reconcile(plan.items);
      this._updateRouteBatches(plan.routes);
      const transform = `translate(${this.viewport.tx} ${this.viewport.ty}) scale(${this.viewport.scale})`;
      this.viewportGroup.setAttribute("transform", transform);
      this._layoutLabels(lod);
      this._layoutMagnitudes(lod);
      this.stats.visibleCandidates = plan.candidates;
      this.stats.culled = plan.culled;
      this.stats.renderedNodes = this.nodeMap.size;
      this.stats.pooledNodes = this.pool.length;
      this.stats.virtualized = plan.virtualized;
      this.stats.aggregated = plan.mode === "density" || plan.mode === "aggregate";
      this.stats.mode = plan.mode;
      this.stats.lod = lod;
      this.stats.scale = this.viewport.scale;
    }

    _layoutLabels(lod) {
      const labelsLayer = this.scene?.layers.find((layer) => layer.kind === "annotation");
      if (!labelsLayer || !labelsLayer.visible) return;
      if (lod !== 3) {
        this.stats.labelsVisible = 0;
        this.stats.labelsHidden = 0;
        return;
      }
      const scale = this.viewport.scale;
      const tx = this.viewport.tx;
      const ty = this.viewport.ty;
      const grid = new Map();
      const cellSize = 48;
      const addRect = (rect) => {
        const x0 = Math.floor(rect.x / cellSize);
        const x1 = Math.floor((rect.x + rect.width) / cellSize);
        const y0 = Math.floor(rect.y / cellSize);
        const y1 = Math.floor((rect.y + rect.height) / cellSize);
        for (let x = x0; x <= x1; x++) {
          for (let y = y0; y <= y1; y++) {
            const key = `${x}:${y}`;
            if (!grid.has(key)) grid.set(key, []);
            grid.get(key).push(rect);
          }
        }
      };
      const collides = (rect) => {
        const x0 = Math.floor(rect.x / cellSize);
        const x1 = Math.floor((rect.x + rect.width) / cellSize);
        const y0 = Math.floor(rect.y / cellSize);
        const y1 = Math.floor((rect.y + rect.height) / cellSize);
        for (let x = x0; x <= x1; x++) {
          for (let y = y0; y <= y1; y++) {
            const list = grid.get(`${x}:${y}`);
            if (!list) continue;
            for (const other of list) if (G.intersects(rect, other)) return true;
          }
        }
        return false;
      };
      const toScreen = (world) => ({
        x: world.x * scale + tx,
        y: world.y * scale + ty,
      });
      for (const [id, node] of this.nodeMap) {
        const item = this.itemIndex.get(id);
        if (!item) continue;
        if (item.kind === "level" || item.kind === "area") {
          const label = node.__parts?.label;
          if (!label) continue;
          const localX = Number(label.getAttribute("x"));
          const localY = Number(label.getAttribute("y"));
          if (!Number.isFinite(localX) || !Number.isFinite(localY)) continue;
          const screen = toScreen(G.apply(item.transform, { x: localX, y: localY }));
          const text = item.label || "";
          if (item.kind === "level") {
            const fontPx = 13;
            addRect({ x: screen.x, y: screen.y - fontPx - 1, width: Math.max(32, text.length * 7.2 + 4), height: fontPx + 4 });
          } else {
            const fontPx = 10;
            addRect({ x: screen.x, y: screen.y - fontPx / 2 - 2, width: Math.max(28, text.length * 5.9 + 4), height: fontPx + 4 });
          }
        } else if (item.kind === "annotation") {
          if (!node.__parts?.text) continue;
          const screen = toScreen(G.apply(item.transform, { x: 0, y: 0 }));
          const text = item.label || "";
          const fontPx = 12;
          const width = Math.max(24, text.length * 6.7 + 4);
          const linear = item.transform ? { a: item.transform.a, b: item.transform.b } : { a: 1, b: 0 };
          const magnitude = Math.hypot(linear.a, linear.b) || 1;
          if (Math.abs(linear.b / magnitude) > 0.05) {
            addRect({ x: screen.x - fontPx / 2 - 2, y: screen.y - width, width: fontPx + 4, height: width + 2 });
          } else {
            addRect({ x: screen.x, y: screen.y - fontPx / 2 - 2, width, height: fontPx + 4 });
          }
        }
      }
      const entries = [];
      for (const [id, node] of this.nodeMap) {
        const item = this.itemIndex.get(id);
        if (!item || item.kind !== "equipment") continue;
        if (!node.__parts?.label) continue;
        entries.push({ id, node, item });
      }
      entries.sort((first, second) => {
        const priority = (entry) => entry.id === this.selectedItemId || entry.id === this.focusItemId ? 0 : 1;
        return priority(first) - priority(second) || first.id.localeCompare(second.id);
      });
      // Criterio de legibilidad por densidad/escala: en vistas muy densas solo
      // se muestran las etiquetas prioritarias (selección o foco); al ampliar o
      // reducir la densidad reaparecen automáticamente.
      const viewportArea = Math.max(1, this.viewport.width * this.viewport.height);
      const labelsTooDense = entries.length > 16 && viewportArea / entries.length < 30000;
      let visible = 0;
      let hidden = 0;
      const industrial = (this.symbolLibrary.box || 16) >= 100;
      for (const { id, node, item } of entries) {
        const label = node.__parts.label;
        const priority = id === this.selectedItemId || id === this.focusItemId;
        if (labelsTooDense && !priority) {
          label.style.display = "none";
          hidden += 1;
          continue;
        }
        const anchor = toScreen(G.apply(item.transform, { x: 0, y: 0 }));
        const width = Math.max(24, (item.label || "").length * 6.4 + 4);
        const height = 14;
        const candidates = [];
        if (industrial) {
          const bounds = item.bounds;
          const left = bounds.x * scale + tx;
          const top = bounds.y * scale + ty;
          const right = left + bounds.width * scale;
          const bottom = top + bounds.height * scale;
          const centerX = (left + right) / 2;
          const centerY = (top + bottom) / 2;
          candidates.push(
            { x: centerX - width / 2, y: top - height - 6, centered: true },
            { x: centerX - width / 2, y: bottom + 5, centered: true },
            { x: right + 8, y: centerY - height / 2, centered: false },
            { x: left - width - 8, y: centerY - height / 2, centered: false },
          );
        }
        candidates.push(
          { x: anchor.x + 10, y: anchor.y - 20, centered: false },
          { x: anchor.x + 10, y: anchor.y + 6, centered: false },
          { x: anchor.x - width - 10, y: anchor.y - 20, centered: false },
          { x: anchor.x - width - 10, y: anchor.y + 6, centered: false },
          { x: anchor.x - width / 2, y: anchor.y - 31, centered: true },
          { x: anchor.x - width / 2, y: anchor.y + 17, centered: true },
        );
        // La etiqueta hereda la rotación del equipo; la reserva de colisión usa
        // la dirección real del texto en pantalla, no un rectángulo horizontal fijo.
        const linear = item.transform ? { a: item.transform.a, b: item.transform.b } : { a: 1, b: 0 };
        const length = Math.hypot(linear.a, linear.b) || 1;
        const rotation = {
          a: linear.a / length, b: linear.b / length,
          c: -linear.b / length, d: linear.a / length, e: 0, f: 0,
        };
        const rectOf = (candidate) => {
          const anchorX = candidate.centered ? candidate.x + width / 2 : candidate.x;
          const anchorY = candidate.y + height / 2;
          const local = candidate.centered
            ? { x: -width / 2, y: -height / 2, width, height }
            : { x: 0, y: -height / 2, width, height };
          const bounds = G.transformBounds(rotation, local);
          return { x: anchorX + bounds.x, y: anchorY + bounds.y, width: bounds.width, height: bounds.height };
        };
        const padded = (candidate) => {
          const rect = rectOf(candidate);
          return { x: rect.x - 2, y: rect.y - 2, width: rect.width + 4, height: rect.height + 4 };
        };
        let chosen = null;
        for (const candidate of candidates) {
          const rect = padded(candidate);
          if (rect.x < 2 || rect.y < 2 ||
            rect.x + rect.width > this.viewport.width - 2 ||
            rect.y + rect.height > this.viewport.height - 2) continue;
          if (!collides(rect)) {
            chosen = candidate;
            addRect(rect);
            break;
          }
        }
        if (!chosen && priority) {
          chosen = candidates.find((candidate) => candidate.centered) || candidates[0];
          addRect(padded(chosen));
        }
        if (chosen) {
          const inverse = G.invert(item.transform);
          if (!inverse) {
            label.style.display = "none";
            hidden += 1;
            continue;
          }
          const screenX = chosen.centered ? chosen.x + width / 2 : chosen.x;
          const local = G.apply(inverse, {
            x: (screenX - tx) / scale,
            y: (chosen.y + height / 2 - ty) / scale,
          });
          label.style.display = "";
          label.setAttribute("x", `${local.x}`);
          label.setAttribute("y", `${local.y}`);
          if (chosen.centered) label.setAttribute("text-anchor", "middle");
          else label.removeAttribute("text-anchor");
          visible += 1;
        } else {
          label.style.display = "none";
          hidden += 1;
        }
      }
      this.stats.labelsVisible = visible;
      this.stats.labelsHidden = hidden;
    }

    _layoutMagnitudes(lod) {
      if (lod < 2) return;
      const magnitudesLayer = this.scene?.layers.find((layer) => layer.kind === "overlay");
      if (!magnitudesLayer || !magnitudesLayer.visible) return;
      const scale = this.viewport.scale;
      const tx = this.viewport.tx;
      const ty = this.viewport.ty;
      const cellSize = 40;
      const grid = new Map();
      const addRect = (rect) => {
        const x0 = Math.floor(rect.x / cellSize), x1 = Math.floor((rect.x + rect.width) / cellSize);
        const y0 = Math.floor(rect.y / cellSize), y1 = Math.floor((rect.y + rect.height) / cellSize);
        for (let x = x0; x <= x1; x++) for (let y = y0; y <= y1; y++) {
          const key = `${x}:${y}`;
          if (!grid.has(key)) grid.set(key, []);
          grid.get(key).push(rect);
        }
      };
      const collides = (rect) => {
        const x0 = Math.floor(rect.x / cellSize), x1 = Math.floor((rect.x + rect.width) / cellSize);
        const y0 = Math.floor(rect.y / cellSize), y1 = Math.floor((rect.y + rect.height) / cellSize);
        for (let x = x0; x <= x1; x++) for (let y = y0; y <= y1; y++) {
          for (const other of grid.get(`${x}:${y}`) || []) {
            if (G.intersects(rect, other)) return true;
          }
        }
        return false;
      };
      const entries = [];
      for (const [id, node] of this.nodeMap) {
        const item = this.itemIndex.get(id);
        if (!item || item.kind !== "equipment" || !node.__parts?.magnitude || !item.dynamic_label) continue;
        node.__parts.magnitude.style.display = "";
        entries.push({ id, node, item });
      }
      entries.sort((first, second) => {
        const priority = (entry) => entry.id === this.selectedItemId || entry.id === this.focusItemId ? 0 : 1;
        return priority(first) - priority(second) || first.id.localeCompare(second.id);
      });
      const industrial = (this.symbolLibrary.box || 16) >= 100;
      for (const { id, node, item } of entries) {
        const world = G.apply(item.transform, { x: 0, y: 0 });
        const x = world.x * scale + tx;
        const width = Math.max(20, (item.dynamic_label || "").length * 6 + 4);
        const priority = id === this.selectedItemId || id === this.focusItemId;
        const y = industrial
          ? item.bounds.y * scale + ty + item.bounds.height * scale + 22
          : world.y * scale + ty + 15;
        const rect = { x: x - width / 2, y: y - 7, width, height: 14 };
        if (!priority && item.dynamic_label === "— sin datos") {
          node.__parts.magnitude.style.display = "none";
          continue;
        }
        if (!priority && (rect.x < 2 || rect.x + rect.width > this.viewport.width - 2 ||
          rect.y < 2 || rect.y + rect.height > this.viewport.height - 2 || collides(rect))) {
          node.__parts.magnitude.style.display = "none";
        } else {
          if (industrial) {
            const inverse = G.invert(item.transform);
            if (inverse) {
              const local = G.apply(inverse, { x: (x - tx) / scale, y: (y - ty) / scale });
              node.__parts.magnitude.setAttribute("x", local.x.toFixed(2));
              node.__parts.magnitude.setAttribute("y", local.y.toFixed(2));
            }
          }
          addRect(rect);
        }
      }
    }

    _planRender(expanded, lod) {
      const visibleLayer = (item) => this._layerVisible(item.layer_id);
      const inLod = (item) => item.lod_min <= lod && item.lod_max >= lod;
      let mode = "normal";
      let candidates = [];
      let routes = [];
      let virtualized = 0;
      let culled = 0;

      if (lod === 0) {
        mode = "aggregate";
        candidates = this.scene.items.filter((item) =>
          item.kind === "level" && visibleLayer(item) && G.intersects(item.bounds, expanded));
        const useSiteAggregate = this.siteAggregate && this.levelAggregates.length > 1 &&
          this.scene.bounds.width * this.viewport.scale < 420;
        const aggregatePool = useSiteAggregate ? [this.siteAggregate] : this.levelAggregates;
        for (const aggregate of aggregatePool) {
          if (G.intersects(aggregate.bounds, expanded)) candidates.push(aggregate);
        }
      } else {
        const found = this.index.query(expanded);
        const visible = found.filter((item) => inLod(item) && visibleLayer(item));
        const visibleRoutes = visible.filter((item) => item.kind === "route");
        const visibleItems = visible.filter((item) => item.kind !== "route");
        const animatedRoutes = visibleRoutes.filter((item) => item.visual && item.visual.flow);
        const batchedRoutes = visibleRoutes.filter((item) => !item.visual || !item.visual.flow);
        const equipmentCount = visibleItems.reduce((count, item) => count + (item.kind === "equipment" ? 1 : 0), 0);
        culled = found.length - visible.length;
        if (equipmentCount > this.maxNodes) {
          mode = "density";
          candidates = visibleItems.filter((item) => item.kind === "level" || item.kind === "area");
          for (const aggregate of this._densityAggregatePool(expanded)) candidates.push(aggregate);
          virtualized = Math.max(0, equipmentCount - candidates.filter((item) => item.kind === "aggregate").length);
        } else {
          candidates = visibleItems.concat(animatedRoutes);
          routes = batchedRoutes;
        }
      }

      const selected = this.selectedItemId ? this.itemIndex.get(this.selectedItemId) ||
        this.aggregateIndex.get(this.selectedItemId) : null;
      if (selected && visibleLayer(selected) && !candidates.some((item) => item.id === selected.id)) {
        candidates.push(selected);
      }
      const focused = this.focusItemId ? this.itemIndex.get(this.focusItemId) ||
        this.aggregateIndex.get(this.focusItemId) : null;
      if (focused && visibleLayer(focused) && !candidates.some((item) => item.id === focused.id)) {
        candidates.push(focused);
      }

      const unique = new Map();
      for (const item of candidates) unique.set(item.id, item);
      let desired = Array.from(unique.values());
      const candidateCount = desired.length;
      if (desired.length > this.maxNodes) {
        virtualized += desired.length - this.maxNodes;
        const center = { x: expanded.x + expanded.width / 2, y: expanded.y + expanded.height / 2 };
        desired.sort((first, second) => {
          const priority = (item) => item.id === this.selectedItemId || item.id === this.focusItemId ? -1 : 0;
          const p = priority(first) - priority(second);
          if (p) return p;
          const da = (first.bounds.x + first.bounds.width / 2 - center.x) ** 2 +
            (first.bounds.y + first.bounds.height / 2 - center.y) ** 2;
          const db = (second.bounds.x + second.bounds.width / 2 - center.x) ** 2 +
            (second.bounds.y + second.bounds.height / 2 - center.y) ** 2;
          return da - db || first.id.localeCompare(second.id);
        });
        desired = desired.slice(0, this.maxNodes);
      }
      desired.sort((first, second) => {
        const la = this._layerOrder(first.layer_id);
        const lb = this._layerOrder(second.layer_id);
        return la - lb || first.id.localeCompare(second.id);
      });
      return { items: desired, routes, candidates: candidateCount, culled, virtualized, mode };
    }

    _densityAggregatePool(expanded) {
      const scale = this.viewport.scale;
      const visibleSpaces = this.areaAggregates.filter((item) => G.intersects(item.bounds, expanded));
      if (visibleSpaces.length) {
        const width = visibleSpaces.reduce((sum, item) => sum + item.bounds.width, 0) / visibleSpaces.length * scale;
        const height = visibleSpaces.reduce((sum, item) => sum + item.bounds.height, 0) / visibleSpaces.length * scale;
        if (width >= 90 && height >= 40) return visibleSpaces;
      }
      const visibleFloors = this.levelAggregates.filter((item) => G.intersects(item.bounds, expanded));
      if (visibleFloors.length) {
        const width = visibleFloors.reduce((sum, item) => sum + item.bounds.width, 0) / visibleFloors.length * scale;
        const height = visibleFloors.reduce((sum, item) => sum + item.bounds.height, 0) / visibleFloors.length * scale;
        if (width >= 110 && height >= 48) return visibleFloors;
      }
      if (this.siteAggregate) return [this.siteAggregate];
      if (visibleFloors.length) return visibleFloors;
      return visibleSpaces;
    }

    _updateRouteBatches(routes) {
      const byLayer = new Map();
      for (const item of routes) {
        if (!byLayer.has(item.layer_id)) byLayer.set(item.layer_id, []);
        byLayer.get(item.layer_id).push(item);
      }
      for (const [layerId, items] of byLayer) {
        const layerGroup = this.layerGroups.get(layerId);
        if (!layerGroup) continue;
        let batch = this.routeBatches.get(layerId);
        if (!batch) {
          batch = svgElement("path", {
            class: "cc-spatial-route-batch",
            role: "img",
            "aria-label": `Canalizaciones visibles: ${items.length}`,
            fill: "none",
            "vector-effect": "non-scaling-stroke",
          });
          const labelGroup = this.labelGroups.get(layerId);
          if (labelGroup) layerGroup.insertBefore(batch, labelGroup);
          else layerGroup.append(batch);
          this.routeBatches.set(layerId, batch);
        }
        const cacheKey = `${this._metaVersion}|${items.length}|${items.map((item) => item.id).join(",")}`;
        if (batch.__cacheKey !== cacheKey) {
          let path = "";
          for (const item of items) {
            const points = item.geometry.points || [];
            for (let index = 0; index < points.length; index++) {
              const world = G.apply(item.transform, points[index]);
              path += `${index === 0 ? "M" : "L"}${world.x.toFixed(2)} ${world.y.toFixed(2)} `;
            }
          }
          batch.setAttribute("d", path);
          batch.__cacheKey = cacheKey;
        }
        batch.setAttribute("aria-label", `Canalizaciones visibles: ${items.length}`);
        batch.setAttribute("data-route-count", String(items.length));
      }
      for (const [layerId, batch] of this.routeBatches) {
        if (!byLayer.has(layerId)) {
          batch.remove();
          this.routeBatches.delete(layerId);
        }
      }
      this.stats.routeBatches = this.routeBatches.size;
      this.stats.routeCount = routes.length;
    }

    computeBounds(transform, geometry) {
      return G.transformBounds(transform, G.boundsOfPoints(G.outlinePoints(geometry)));
    }

    rebuildIndex() {
      if (this.scene) this.index = new SpatialIndex(this.scene.items, this.scene.bounds);
    }

    updateItemGeometry(itemId, patch, options = {}) {
      const item = this.itemIndex.get(itemId);
      if (!item) return null;
      const geometryChanged = patch.geometry !== undefined;
      Object.assign(item, patch);
      const node = this.nodeMap.get(itemId);
      if (node) {
        if (geometryChanged) this._rebuildNodeContent(node, item);
        this._updateNodeMeta(node, item);
        this._applyDynamic(node, item);
      }
      const detached = this.detachedNodes.get(itemId);
      if (detached) {
        if (geometryChanged) {
          detached.remove();
          this.detachedNodes.delete(itemId);
        } else {
          detached.setAttribute("transform", G.matrixAttribute(item.transform));
        }
      }
      if (options.index !== false) this.rebuildIndex();
      this.requestRender();
      return item;
    }

    moveFrameItems(frameId, dx, dy) {
      if (!this.scene) return 0;
      const children = new Map();
      for (const frame of this.scene.frames) {
        if (frame.parent === null) continue;
        if (!children.has(frame.parent)) children.set(frame.parent, []);
        children.get(frame.parent).push(frame.id);
      }
      const frameIds = new Set([frameId]);
      const stack = [frameId];
      while (stack.length) {
        for (const child of children.get(stack.pop()) || []) {
          if (!frameIds.has(child)) { frameIds.add(child); stack.push(child); }
        }
      }
      let moved = 0;
      for (const item of this.scene.items) {
        if (!frameIds.has(item.frame_id)) continue;
        item.transform = { ...item.transform, e: item.transform.e + dx, f: item.transform.f + dy };
        item.bounds = { ...item.bounds, x: item.bounds.x + dx, y: item.bounds.y + dy };
        const node = this.nodeMap.get(item.id);
        if (node) node.setAttribute("transform", G.matrixAttribute(item.transform));
        const detached = this.detachedNodes.get(item.id);
        if (detached) detached.setAttribute("transform", G.matrixAttribute(item.transform));
        moved += 1;
      }
      this.rebuildIndex();
      this.requestRender();
      return moved;
    }

    _layerOrder(layerId) {
      const layer = this.scene?.layers.find((entry) => entry.id === layerId);
      return layer ? layer.order : 0;
    }

    _reconcile(desired) {
      const desiredIds = new Set(desired.map((item) => item.id));
      for (const id of Array.from(this.nodeMap.keys())) {
        if (!desiredIds.has(id)) this._unmountNode(id);
      }
      for (const item of desired) this._mountOrUpdate(item);
    }

    _mountOrUpdate(item) {
      let node = this.nodeMap.get(item.id);
      if (!node && this.detachedNodes.has(item.id)) {
        node = this.detachedNodes.get(item.id);
        this.detachedNodes.delete(item.id);
        this.nodeMap.set(item.id, node);
        this.stats.nodesReused += 1;
      }
      if (!node) {
        node = this.pool.pop();
        if (node) {
          this.stats.nodesReused += 1;
          node.__metaVersion = -1;
          node.__structuralSignature = null;
        } else {
          node = svgElement("g");
          this.stats.nodesCreated += 1;
          node.__metaVersion = -1;
        }
        node.setAttribute("class", "cc-spatial-item");
        node.setAttribute("data-item-id", item.id);
        node.setAttribute("tabindex", "-1");
        this.nodeMap.set(item.id, node);
        this._rebuildNodeContent(node, item);
      } else if (node.__structuralSignature !== structuralSignature(item)) {
        this._rebuildNodeContent(node, item);
      }
      const layerGroup = this.layerGroups.get(item.layer_id);
      if (layerGroup && node.parentNode !== layerGroup) {
        const labelGroup = this.labelGroups.get(item.layer_id);
        if (labelGroup) layerGroup.insertBefore(node, labelGroup);
        else layerGroup.append(node);
      }
      if (node.__metaVersion !== this._metaVersion) {
        this._updateNodeMeta(node, item);
        node.__metaVersion = this._metaVersion;
      }
      this._applyDynamic(node, item);
    }

    _unmountNode(id, retainNode = true) {
      const node = this.nodeMap.get(id);
      if (!node) return;
      if (node.__parts?.labelIsOverlay) node.__parts.label?.remove();
      node.remove();
      this.nodeMap.delete(id);
      this.stats.nodesRemoved += 1;
      const retain = retainNode && (node.__itemKind === "equipment" || node.__itemKind === "aggregate") &&
        this.detachedNodes.size < this.maxNodes;
      if (retain) this.detachedNodes.set(id, node);
      else if (this.pool.length < 512) this.pool.push(node);
    }

    _rebuildNodeContent(node, item) {
      if (node.__parts?.labelIsOverlay) node.__parts.label?.remove();
      node.replaceChildren();
      node.__parts = {};
      node.__dynScale = undefined;
      node.__dynLod = undefined;
      node.__dynStatus = undefined;
      node.__dynMagnitude = undefined;
      node.__dynMagnitudeState = undefined;
      node.__structuralSignature = structuralSignature(item);
      const isAggregate = item.kind === "aggregate";
      node.setAttribute("role", isAggregate ? "img" : item.selectable ? "button" : "img");
      node.setAttribute("aria-pressed", item.selectable ? "false" : "false");
      if (item.kind === "equipment") this._buildEquipment(node, item);
      else if (item.kind === "level" || item.kind === "area") this._buildStructure(node, item);
      else if (item.kind === "route") this._buildRoute(node, item);
      else if (item.kind === "annotation") this._buildAnnotation(node, item);
      else if (item.kind === "aggregate") this._buildAggregate(node, item);
    }

    _geometryShape(geometry, className) {
      if (!geometry) return null;
      if (geometry.type === "rect") {
        return svgElement("rect", {
          x: geometry.x, y: geometry.y, width: geometry.width, height: geometry.height,
        }, className);
      }
      if (geometry.type === "polygon") {
        return svgElement("polygon", {
          points: (geometry.points || []).map((point) => `${point.x},${point.y}`).join(" "),
        }, className);
      }
      return null;
    }

    _buildStructure(node, item) {
      const shape = this._geometryShape(item.geometry, `cc-spatial-shape cc-spatial-${item.kind}`);
      if (shape) node.append(shape);
      const bounds = localBounds(item.geometry);
      const label = svgElement("text", {
        class: `cc-spatial-label cc-spatial-structure-label cc-spatial-${item.kind}-label`,
        x: bounds.x + bounds.width / 2,
        y: bounds.y + bounds.height / 2,
        "text-anchor": "middle",
        "dominant-baseline": "middle",
      }, null, item.label);
      label.setAttribute("transform", G.matrixAttribute(item.transform));
      const labelGroup = this.labelGroups.get(item.layer_id);
      (labelGroup || node).append(label);
      const ring = svgElement("rect", {
        class: "cc-spatial-select-ring cc-spatial-focus-ring",
        x: bounds.x, y: bounds.y, width: bounds.width, height: bounds.height,
        "vector-effect": "non-scaling-stroke",
      });
      node.append(ring);
      node.__parts = { shape, label, labelIsOverlay: true, ring, bounds };
    }

    _buildRoute(node, item) {
      const polyline = svgElement("polyline", {
        class: "cc-spatial-route",
        points: (item.geometry.points || []).map((point) => `${point.x},${point.y}`).join(" "),
        fill: "none",
        "vector-effect": "non-scaling-stroke",
      });
      node.append(polyline);
      node.__parts = { polyline };
    }

    _buildAnnotation(node, item) {
      const text = svgElement("text", {
        class: "cc-spatial-annotation",
        x: 0,
        y: 0,
        "dominant-baseline": "middle",
      }, null, item.label);
      node.append(text);
      node.__parts = { text, label: null, labelIsOverlay: false };
    }

    _buildEquipment(node, item) {
      const symbol = this.symbolLibrary.symbols[item.symbol_id] ||
        this.symbolLibrary.symbols[this.symbolLibrary.fallback_id] ||
        this.symbolLibrary.symbols["symbol.fallback"];
      const color = symbolColor(symbol.id, symbol.category);
      const hitArea = this._geometryShape(item.geometry, "cc-spatial-hit");
      if (hitArea) {
        hitArea.setAttribute("fill", "transparent");
        hitArea.setAttribute("stroke", "none");
        hitArea.setAttribute("pointer-events", "all");
        node.append(hitArea);
      }
      const footprint = this._geometryShape(item.geometry, "cc-spatial-footprint");
      if (footprint) {
        footprint.setAttribute("fill", "none");
        footprint.setAttribute("stroke", color);
        node.append(footprint);
      }
      const symbolGroup = svgElement("g", { class: "cc-spatial-symbol", "data-symbol-kind": symbol.category || "" });
      const motionGroup = svgElement("g", { class: "cc-spatial-motion" });
      motionGroup.append(svgElement("use", { href: this._symbolHref(symbol.id) }));
      symbolGroup.append(motionGroup);
      const status = statusInfo(item.status);
      const statusGroup = svgElement("g", { class: "cc-spatial-status" });
      const statusRing = svgElement("circle", {
        cx: 0, cy: 0, r: 9.4, fill: "none", stroke: status.color,
        "stroke-width": 2.2, "vector-effect": "non-scaling-stroke",
      });
      const badge = svgElement("circle", {
        cx: 7.2, cy: -7.2, r: 3.7, fill: status.color, stroke: PALETTE.symbol_contrast,
        "stroke-width": 0.8, "vector-effect": "non-scaling-stroke",
      });
      const glyph = svgElement("text", {
        x: 7.2, y: -6.85, "text-anchor": "middle", "dominant-baseline": "middle",
        "font-size": 4.6, "font-weight": "700", fill: PALETTE.status_text,
      }, null, status.glyph);
      statusGroup.append(statusRing, badge, glyph);
      symbolGroup.append(statusGroup);
      const ring = svgElement("rect", {
        class: "cc-spatial-select-ring cc-spatial-focus-ring",
        x: -11, y: -11, width: 22, height: 22, rx: 2,
        "vector-effect": "non-scaling-stroke",
      });
      symbolGroup.append(ring);
      node.append(symbolGroup);
      const label = svgElement("text", {
        class: "cc-spatial-label cc-spatial-equipment-label",
        "dominant-baseline": "middle",
      }, null, item.label);
      const magnitude = svgElement("text", {
        class: "cc-spatial-magnitude",
        "text-anchor": "middle",
        "dominant-baseline": "middle",
      });
      node.append(label, magnitude);
      node.__parts = {
        symbolGroup, motionGroup, statusGroup, statusRing, badge, glyph,
        label, magnitude, ring, symbol, movingGroup: null, partNodes: null,
      };
      node.__dynVisualSig = undefined;
      this._ensureMovingParts(node, item);
    }

    _buildPrimitive(primitive, body, contrast) {
      const fill = roleColor(primitive.fill, body, contrast);
      const stroke = roleColor(primitive.stroke, body, contrast);
      const baseWidth = primitive.strokeWidth === undefined ? 1 : primitive.strokeWidth;
      const width = (this.symbolLibrary?.box || 16) >= 100 ? baseWidth * 2.2 : baseWidth;
      if (primitive.type === "rect") {
        return svgElement("rect", {
          x: primitive.x, y: primitive.y, width: primitive.width, height: primitive.height,
          rx: primitive.rx || 0, fill, stroke, "stroke-width": width,
        });
      }
      if (primitive.type === "circle") {
        return svgElement("circle", {
          cx: primitive.cx, cy: primitive.cy, r: primitive.r,
          fill, stroke, "stroke-width": width,
        });
      }
      if (primitive.type === "polygon") {
        return svgElement("polygon", {
          points: (primitive.points || []).map((point) => point.join(",")).join(" "),
          fill, stroke, "stroke-width": width,
        });
      }
      if (primitive.type === "path") {
        return svgElement("path", {
          d: primitive.d, fill, stroke, "stroke-width": width,
          "stroke-linecap": "round", "stroke-linejoin": "round",
        });
      }
      if (primitive.type === "line") {
        return svgElement("line", {
          x1: primitive.x1, y1: primitive.y1, x2: primitive.x2, y2: primitive.y2,
          stroke, "stroke-width": width, "stroke-linecap": "round",
        });
      }
      if (primitive.type === "text") {
        return svgElement("text", {
          x: primitive.x, y: primitive.y, "text-anchor": primitive.anchor || "middle",
          "dominant-baseline": "middle", "font-size": primitive.size || 6,
          "font-weight": "700", fill,
        }, null, primitive.text);
      }
      return null;
    }

    _buildAggregate(node, item) {
      const background = svgElement("rect", { class: "cc-spatial-aggregate-bg", rx: 6 });
      const dot = svgElement("circle", { class: "cc-spatial-aggregate-dot" });
      const text = svgElement("text", {
        class: "cc-spatial-aggregate-label", "text-anchor": "middle", "dominant-baseline": "middle",
      }, null, item.label);
      node.append(background, dot, text);
      node.__parts = { background, dot, text };
    }

    _updateNodeMeta(node, item) {
      node.__itemKind = item.kind;
      node.setAttribute("data-item-id", item.id);
      node.setAttribute("data-kind", item.kind);
      node.setAttribute("data-layer-id", item.layer_id);
      if (item.entity_ref) {
        node.setAttribute("data-entity-kind", item.entity_ref.kind);
        node.setAttribute("data-entity-id", item.entity_ref.id);
      } else {
        node.removeAttribute("data-entity-kind");
        node.removeAttribute("data-entity-id");
      }
      const accessible = item.accessible_label || item.label;
      node.setAttribute("aria-label", item.dynamic_label
        ? `${accessible}, ${item.dynamic_label}` : accessible);
      node.setAttribute("aria-pressed", String(item.id === this.selectedItemId));
      node.setAttribute("transform", G.matrixAttribute(item.transform));
      node.classList.toggle("cc-spatial-selectable", Boolean(item.selectable));
      const parts = node.__parts;
      if (parts?.labelIsOverlay && parts.label) {
        parts.label.setAttribute("transform", G.matrixAttribute(item.transform));
        const labelGroup = this.labelGroups.get(item.layer_id);
        if (labelGroup && parts.label.parentNode !== labelGroup) labelGroup.append(parts.label);
      }
    }

    _applySelection(node, id) {
      const selected = this.selectedItemIds ? this.selectedItemIds.has(id) : id === this.selectedItemId;
      if (node.__selected === selected) return;
      node.__selected = selected;
      node.classList.toggle("is-selected", selected);
      node.setAttribute("aria-pressed", String(selected));
    }

    _ensureMovingParts(node, item) {
      const parts = node.__parts;
      const symbol = parts?.symbol;
      if (!parts || !symbol || !Array.isArray(symbol.moving_parts) || !symbol.moving_parts.length) return;
      if (!parts.movingGroup) {
        parts.movingGroup = svgElement("g", { class: "cc-spatial-moving-parts" });
        parts.partNodes = {};
        const parent = parts.symbolGroup;
        if (parts.statusGroup && parts.statusGroup.parentNode === parent) {
          parent.insertBefore(parts.movingGroup, parts.statusGroup);
        } else {
          parent.append(parts.movingGroup);
        }
      }
      const body = symbolColor(symbol.id, symbol.category);
      for (const part of symbol.moving_parts) {
        if (parts.partNodes[part.part_id]) continue;
        const group = svgElement("g", { class: "cc-spatial-part", "data-part-id": part.part_id });
        for (const primitive of part.primitives || []) {
          const shape = this._buildPrimitive(primitive, body, PALETTE.symbol_contrast);
          if (shape) group.append(shape);
        }
        parts.movingGroup.append(group);
        parts.partNodes[part.part_id] = group;
      }
    }

    _visualTransform(value, pivot) {
      const tx = value?.translate_mm?.x || 0;
      const ty = value?.translate_mm?.y || 0;
      const rotation = value?.rotation_deg || 0;
      const sx = value?.scale?.x ?? 1;
      const sy = value?.scale?.y ?? 1;
      const px = pivot?.x || 0;
      const py = pivot?.y || 0;
      return `translate(${tx} ${ty}) translate(${px} ${py}) rotate(${rotation}) scale(${sx} ${sy}) translate(${-px} ${-py})`;
    }

    _applyVisualParts(node, item) {
      const parts = node.__parts;
      const visual = item.visual;
      if (!parts || !visual) return;
      const signature = JSON.stringify(visual);
      if (node.__dynVisualSig === signature) return;
      this._ensureMovingParts(node, item);
      const visualParts = parts.symbol?.moving_parts || [];
      const rotaryKinds = new Set(["rotor", "impeller", "wheel", "gear", "pulley", "drum", "screw", "hoist", "roller", "fan"]);
      const primaryRotary = visualParts.find((part) => rotaryKinds.has(part.kind));
      const wholeRotation = typeof visual.rotation_deg === "number" && visual.rotation_deg !== 0
        ? visual.rotation_deg : 0;
      const redirectRotation = Boolean(wholeRotation && primaryRotary);
      if (parts.motionGroup) {
        const motionValue = redirectRotation ? { ...visual, rotation_deg: 0 } : visual;
        parts.motionGroup.setAttribute("transform", this._visualTransform(motionValue, null));
        if (visual.opacity !== undefined) parts.motionGroup.setAttribute("opacity", String(visual.opacity));
      }
      const pivots = new Map(visualParts.map((part) => [part.part_id, part.pivot_mm]));
      const partValues = { ...(visual.parts || {}) };
      if (redirectRotation && primaryRotary) {
        const current = partValues[primaryRotary.part_id] || {};
        partValues[primaryRotary.part_id] = {
          ...current,
          rotation_deg: (current.rotation_deg || 0) + wholeRotation,
        };
      }
      const partKinds = new Map(visualParts.map((part) => [part.part_id, part.kind]));
      const nonRotaryKinds = new Set(["belt", "flow", "product", "axis"]);
      const partByPivot = new Map(visualParts.map((part) => [part.part_id, part]));
      for (const [partId, group] of Object.entries(parts.partNodes || {})) {
        let value = partValues[partId] || {};
        if (nonRotaryKinds.has(partKinds.get(partId)) && typeof value.rotation_deg === "number") {
          value = { ...value, rotation_deg: 0 };
        }
        const isoAxis = partByPivot.get(partId)?.iso_axis;
        if (isoAxis && value.translate_mm) {
          const tx = value.translate_mm.x || 0;
          const ty = value.translate_mm.y || 0;
          if (isoAxis === "iso-x") value = { ...value, translate_mm: { x: tx * 0.8660254, y: tx * 0.5 } };
          else if (isoAxis === "iso-y") value = { ...value, translate_mm: { x: -ty * 0.8660254, y: ty * 0.5 } };
          else if (isoAxis === "screen-y") value = { ...value, translate_mm: { x: 0, y: ty } };
        }
        group.setAttribute("transform", this._visualTransform(value, pivots.get(partId)));
        group.setAttribute("visibility", value.visible === false ? "hidden" : "visible");
        if (visual.flow && partId === "flow") {
          const phase = ((visual.flow.phase % 1) + 1) % 1;
          const offset = (phase * 32 * (visual.flow.direction || 1)).toFixed(2);
          group.setAttribute("data-flow-active", visual.flow.active ? "true" : "false");
          for (const shape of group.querySelectorAll("line, polyline, path")) {
            shape.setAttribute("stroke-dasharray", "22 10");
            shape.setAttribute("stroke-dashoffset", offset);
            shape.setAttribute("stroke-linecap", "round");
          }
        }
      }
      node.__dynVisualSig = signature;
      node.setAttribute("data-visual-state", visual.flow?.active ? "moving" : "static");
    }

    _applyVisualFlow(node, item) {
      const polyline = node.__parts?.polyline;
      if (!polyline) return;
      const flow = item.visual?.flow;
      if (!flow) {
        polyline.classList.remove("is-flowing");
        polyline.removeAttribute("stroke-dasharray");
        polyline.removeAttribute("stroke-dashoffset");
        polyline.removeAttribute("data-flow");
        return;
      }
      const phase = ((flow.phase % 1) + 1) % 1;
      polyline.setAttribute("stroke-dasharray", "8 6");
      polyline.setAttribute("stroke-dashoffset", String((phase * 14 * (flow.direction || 1)).toFixed(3)));
      polyline.setAttribute("data-flow", flow.active ? "active" : "idle");
      if (flow.active) polyline.classList.add("is-flowing");
      else polyline.classList.remove("is-flowing");
    }

    _applyDynamic(node, item) {
      const lod = this.viewport.lod;
      const parts = node.__parts || {};
      const scale = this.viewport.scale;
      const scaleChanged = node.__dynScale !== scale;
      const lodChanged = node.__dynLod !== lod;
      const statusChanged = node.__dynStatus !== item.status;
      this._applySelection(node, item.id);
      if (lodChanged) node.setAttribute("data-lod", String(lod));
      if (item.kind === "equipment") {
        if (scaleChanged || lodChanged) {
          const box = this.symbolLibrary.box || 16;
          const industrial = box >= 100;
          const symbolPx = lod >= 3 ? 12 : lod === 2 ? 9 : 6;
          const minPx = lod >= 3 ? 30 : lod === 2 ? 22 : 14;
          const symbolScale = industrial
            ? Math.max(1, minPx / (box * scale))
            : symbolPx / (box * scale);
          parts.symbolGroup?.setAttribute("transform", `scale(${symbolScale})`);
          if (parts.label) {
            parts.label.setAttribute("font-size", `${11 / scale}`);
            parts.label.setAttribute("stroke-width", `${3 / scale}`);
            parts.label.setAttribute("x", `${10 / scale}`);
            parts.label.setAttribute("y", `${-10 / scale}`);
          }
          if (parts.magnitude) {
            parts.magnitude.setAttribute("font-size", `${9 / scale}`);
            parts.magnitude.setAttribute("stroke-width", `${2.5 / scale}`);
            parts.magnitude.setAttribute("x", "0");
            parts.magnitude.setAttribute("y", `${15 / scale}`);
          }
          if (parts.statusGroup && parts.statusRing && parts.badge && parts.glyph) {
            if (industrial) {
              const unit = symbolScale * scale;
              const geometry = item.geometry?.type === "rect" ? item.geometry : { x: -350, y: -250, width: 700, height: 500 };
              const inset = 9 / scale;
              const cx = (geometry.x + geometry.width - inset) / symbolScale;
              const cy = (geometry.y + inset) / symbolScale;
              parts.statusGroup.setAttribute("transform", `translate(${cx} ${cy})`);
              parts.statusRing.setAttribute("display", "none");
              parts.badge.setAttribute("cx", "0");
              parts.badge.setAttribute("cy", "0");
              parts.badge.setAttribute("r", `${7 / unit}`);
              parts.badge.setAttribute("stroke-width", `${1.1}`);
              parts.glyph.setAttribute("x", "0");
              parts.glyph.setAttribute("y", `${0.2 / unit}`);
              parts.glyph.setAttribute("font-size", `${9 / unit}`);
              if (parts.ring) {
                const pad = 7 / unit;
                parts.ring.setAttribute("x", `${geometry.x / symbolScale - pad}`);
                parts.ring.setAttribute("y", `${geometry.y / symbolScale - pad}`);
                parts.ring.setAttribute("width", `${geometry.width / symbolScale + pad * 2}`);
                parts.ring.setAttribute("height", `${geometry.height / symbolScale + pad * 2}`);
              }
            } else {
              parts.statusGroup.removeAttribute("transform");
              parts.statusRing.removeAttribute("display");
              parts.badge.setAttribute("cx", "7.2");
              parts.badge.setAttribute("cy", "-7.2");
              parts.badge.setAttribute("r", "3.7");
              parts.glyph.setAttribute("x", "7.2");
              parts.glyph.setAttribute("y", "-6.85");
              parts.glyph.setAttribute("font-size", "4.6");
            }
          }
        }
        if (statusChanged && parts.statusRing && parts.badge && parts.glyph) {
          const info = statusInfo(item.status);
          parts.statusRing.setAttribute("stroke", info.color);
          parts.badge.setAttribute("fill", info.color);
          parts.glyph.textContent = info.glyph;
        }
        if (parts.magnitude && (node.__dynMagnitude !== item.dynamic_label ||
          node.__dynMagnitudeState !== item.dynamic_state)) {
          parts.magnitude.textContent = item.dynamic_label || "";
          parts.magnitude.setAttribute("data-state", item.dynamic_state || "");
          node.setAttribute("data-dynamic", item.dynamic_label ? "true" : "false");
          const accessible = item.accessible_label || item.label;
          node.setAttribute("aria-label", item.dynamic_label
            ? `${accessible}, ${item.dynamic_label}` : accessible);
          node.__dynMagnitude = item.dynamic_label;
          node.__dynMagnitudeState = item.dynamic_state;
        }
        this._applyVisualParts(node, item);
      } else if (item.kind === "route") {
        this._applyVisualFlow(node, item);
      } else if (item.kind === "level" || item.kind === "area") {
        if (parts.label && parts.bounds && (scaleChanged || lodChanged)) {
          const bounds = parts.bounds;
          const fontPx = item.kind === "level" ? 13 : 10;
          parts.label.setAttribute("data-label-lod", String(lod));
          parts.label.setAttribute("font-size", `${fontPx / scale}`);
          parts.label.setAttribute("stroke-width", `${3 / scale}`);
          if (item.kind === "level") {
            parts.label.setAttribute("x", `${bounds.x}`);
            parts.label.setAttribute("y", `${bounds.y - 5 / scale}`);
            parts.label.setAttribute("text-anchor", "start");
            parts.label.setAttribute("dominant-baseline", "auto");
          } else {
            parts.label.setAttribute("x", `${bounds.x + 6 / scale}`);
            parts.label.setAttribute("y", `${bounds.y + bounds.height - 8 / scale}`);
            parts.label.setAttribute("text-anchor", "start");
            parts.label.setAttribute("dominant-baseline", "middle");
          }
        }
      } else if (item.kind === "annotation") {
        if (parts.text && (scaleChanged || lodChanged)) {
          parts.text.setAttribute("font-size", `${12 / scale}`);
          parts.text.setAttribute("stroke-width", `${3 / scale}`);
        }
      } else if (item.kind === "aggregate" && scaleChanged) {
        const radius = 15 / scale;
        const fontPx = 12;
        const textWidth = Math.max(28, (item.label || "").length * fontPx * 0.58 + 14) / scale;
        const textHeight = 19 / scale;
        const center = item.center || {
          x: item.bounds.x + item.bounds.width / 2,
          y: item.bounds.y + item.bounds.height / 2,
        };
        parts.dot?.setAttribute("cx", center.x);
        parts.dot?.setAttribute("cy", center.y);
        parts.dot?.setAttribute("r", radius);
        if (parts.background) {
          parts.background.setAttribute("x", center.x - textWidth / 2);
          parts.background.setAttribute("y", center.y - textHeight / 2);
          parts.background.setAttribute("width", textWidth);
          parts.background.setAttribute("height", textHeight);
        }
        if (parts.text) {
          parts.text.setAttribute("x", center.x);
          parts.text.setAttribute("y", center.y);
          parts.text.setAttribute("font-size", `${fontPx / scale}`);
          parts.text.setAttribute("stroke-width", `${3 / scale}`);
        }
      }
      node.__dynScale = scale;
      node.__dynLod = lod;
      node.__dynStatus = item.status;
    }

    hitTest(clientX, clientY) {
      const element = global.document.elementFromPoint(clientX, clientY);
      const node = element?.closest?.("[data-item-id]");
      if (!node) return null;
      const id = node.getAttribute("data-item-id");
      return this.itemIndex.get(id) || this.aggregateIndex.get(id) || null;
    }

    hitTestWorld(point) {
      const query = { x: point.x, y: point.y, width: 0.001, height: 0.001 };
      const candidates = this.index.query(query);
      const priority = { equipment: 0, area: 1, level: 2, route: 3 };
      let best = null;
      let bestScore = Infinity;
      for (const item of candidates) {
        if (!G.containsPoint(item.bounds, point)) continue;
        const inverse = G.invert(item.transform);
        if (!inverse) continue;
        const local = G.apply(inverse, point);
        let hit = false;
        if (item.kind === "route") {
          hit = G.distanceToPolyline(local, item.geometry.points || []) <= 8 / this.viewport.scale;
        } else if (item.kind === "equipment") {
          hit = G.pointInOutline(local, item.geometry) ||
            Math.hypot(local.x, local.y) <= 20 / this.viewport.scale;
        } else {
          hit = G.pointInOutline(local, item.geometry);
        }
        if (hit) {
          const area = item.bounds.width * item.bounds.height;
          const score = (priority[item.kind] ?? 4) * 1e12 + area;
          if (score < bestScore) {
            best = item;
            bestScore = score;
          }
        }
      }
      return best;
    }

    focusItem(itemId) {
      const node = this.nodeMap.get(itemId);
      if (!node) return false;
      node.focus({ preventScroll: true });
      return global.document.activeElement === node;
    }

    announce(message) {
      if (!this.liveRegion) return;
      this.liveRegion.textContent = "";
      global.setTimeout(() => { this.liveRegion.textContent = message; }, 20);
    }

    resize(width, height) {
      this.viewport.width = Math.max(1, width);
      this.viewport.height = Math.max(1, height);
      this.svg?.setAttribute("viewBox", `0 0 ${this.viewport.width} ${this.viewport.height}`);
      this.requestRender();
    }

    getStats() {
      return { ...this.stats };
    }

    destroy() {
      this.unmount();
      this.scene = null;
      this.itemIndex.clear();
      this.aggregateIndex?.clear();
    }
  }
  SvgSpatialRenderer.uid = 0;

  NS.PALETTE = PALETTE;
  NS.statusInfo = statusInfo;
  NS.SpatialRenderer = SpatialRenderer;
  NS.SvgSpatialRenderer = SvgSpatialRenderer;
  NS.SpatialIndex = SpatialIndex;
  NS.renderers = { svg: SvgSpatialRenderer };
})(typeof window !== "undefined" ? window : globalThis);
