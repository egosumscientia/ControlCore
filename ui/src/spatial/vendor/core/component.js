/*
 * ControlCore · núcleo espacial · componente gráfico reutilizable
 * Orquesta escena, adaptador de renderizado, viewport, selección, navegación
 * espacial, teclado y accesibilidad. No conoce el dominio eléctrico.
 */
(function (global) {
  "use strict";

  const NS = global.ControlCoreSpatialCore = global.ControlCoreSpatialCore || {};
  const G = NS.geometry;

  const MIN_SCALE = 0.02;
  const MAX_SCALE = 8;

  function clampScale(scale) {
    return Math.min(MAX_SCALE, Math.max(MIN_SCALE, scale));
  }

  function itemKindRank(item) {
    if (item.kind === "level") return 0;
    if (item.kind === "area") return 1;
    if (item.kind === "equipment") return 2;
    return 3;
  }

  class SpatialComponent {
    constructor(options = {}) {
      if (!options.container) throw new Error("SpatialComponent requiere un contenedor");
      this.container = options.container;
      this.symbolLibrary = options.symbolLibrary || NS.SYMBOL_LIBRARY;
      this.lodThresholds = (options.lodThresholds || NS.DEFAULT_LOD_THRESHOLDS).slice();
      this.maxNodes = options.maxNodes || 4000;
      this.entityMetadata = options.entityMetadata || null;
      this.options = options;
      this.onSelect = options.onSelect || null;
      this.onSelectionChange = options.onSelectionChange || null;
      this.onViewportChange = options.onViewportChange || null;
      this.onLodChange = options.onLodChange || null;
      this.onLayersChange = options.onLayersChange || null;
      this.onEditStart = options.onEditStart || null;
      this.onEdit = options.onEdit || null;
      this.onEditEnd = options.onEditEnd || null;
      this.editing = false;
      this._editItemId = null;
      this._editMode = null;
      this._editLast = null;
      this._editOriginal = null;
      this._editStartClient = null;
      this.scene = null;
      this.selection = null;
      this.selectionList = [];
      this._spacePressed = false;
      this._marquee = null;
      this.tabItems = [];
      this._moved = 0;
      this._dragging = false;
      this._editingPointer = false;
      this._suppressClick = false;
      this._fitted = false;
      this._listeners = [];
      this.rendererName = options.renderer || "svg";
      this.renderer = this._createRenderer();
      this._onKeyDown = this._onKeyDown.bind(this);
      this._onWheel = this._onWheel.bind(this);
      this._onPointerDown = this._onPointerDown.bind(this);
      this._onPointerMove = this._onPointerMove.bind(this);
      this._onPointerUp = this._onPointerUp.bind(this);
      this._onDoubleClick = this._onDoubleClick.bind(this);
      this._onKeyUp = this._onKeyUp.bind(this);
      if (options.scene) this.setScene(options.scene, { fit: false });
      else if (options.document) this.setDocument(options.document, { fit: false });
    }

    _createRenderer() {
      const Factory = NS.renderers[this.rendererName];
      if (!Factory) throw new Error(`Renderizador no registrado: ${this.rendererName}`);
      return new Factory(this.container, {
        symbolLibrary: this.symbolLibrary,
        maxNodes: this.maxNodes,
        overscanPx: this.options.overscanPx,
      });
    }

    mount() {
      if (this.mounted) return this;
      this.renderer.mount();
      this.svg = this.renderer.svg;
      this.renderer.onItemActivate = (itemId) => {
        if (this._suppressClick) return;
        this.selectItem(itemId);
      };
      this.svg.addEventListener("keydown", this._onKeyDown);
      this.svg.addEventListener("wheel", this._onWheel, { passive: false });
      this.svg.addEventListener("pointerdown", this._onPointerDown);
      this.svg.addEventListener("pointermove", this._onPointerMove);
      this.svg.addEventListener("pointerup", this._onPointerUp);
      this.svg.addEventListener("pointercancel", this._onPointerUp);
      this.svg.addEventListener("dblclick", this._onDoubleClick);
      this.svg.addEventListener("keyup", this._onKeyUp);
      this._resize();
      if (this.scene && !this._fitted) this.fit();
      if (global.ResizeObserver) {
        this._resizeObserver = new global.ResizeObserver(() => {
          const changed = this._resize();
          if (changed && this.scene && !this._fitted) this.fit();
        });
        this._resizeObserver.observe(this.container);
      } else {
        this._onWindowResize = () => this._resize();
        global.addEventListener("resize", this._onWindowResize);
        this._listeners.push(() => global.removeEventListener("resize", this._onWindowResize));
      }
      this.mounted = true;
      this._emit("controlcore:spatial:ready", { stats: this.getStats() });
      return this;
    }

    _resize() {
      const rect = this.container.getBoundingClientRect();
      const width = Math.floor(rect.width || this.options.width || 800);
      const height = Math.floor(rect.height || this.options.height || 600);
      const previous = this.renderer.viewport;
      const changed = previous.width !== width || previous.height !== height;
      this.renderer.resize(width, height);
      return changed;
    }

    setScene(scene, options = {}) {
      if (!scene || scene.contract_version !== NS.SCENE_CONTRACT) {
        throw new Error(`Escena incompatible; se esperaba ${NS.SCENE_CONTRACT}`);
      }
      this.scene = scene;
      this.renderer.setScene(scene);
      this._fitted = false;
      this._rebuildTabItems();
      if (this.selectionList.length) {
        const ids = this.selectionList
          .map((entry) => entry.item_id)
          .filter((id) => scene.items.some((item) => item.id === id));
        if (!ids.length) this.clearSelection({ announce: false });
        else this.setSelection(ids, { announce: false, focus: false });
      }
      if (this.mounted && options.fit !== false) this.fit();
      else this.renderer.requestRender();
      return this;
    }

    updateScene(scene, options = {}) {
      if (!scene || scene.contract_version !== NS.SCENE_CONTRACT) {
        throw new Error(`Escena incompatible; se esperaba ${NS.SCENE_CONTRACT}`);
      }
      this.scene = scene;
      this.renderer.updateScene(scene);
      this._rebuildTabItems();
      if (this.selectionList.length) {
        const ids = this.selectionList
          .map((entry) => entry.item_id)
          .filter((id) => scene.items.some((item) => item.id === id));
        if (!ids.length) this.clearSelection({ announce: false });
        else this.setSelection(ids, { announce: false, focus: false });
      }
      if (this.mounted && options.fit === true) this.fit();
      return this;
    }

    setDocument() {
      throw new Error("Use el constructor de escena de ControlCore y setScene().");
    }

    patchItems(patches) {
      const changed = this.renderer.patchItems(patches);
      if (changed.length) this.renderer.renderNow();
      if (this.selection && changed.includes(this.selection.item_id)) {
        const item = this.renderer.itemIndex.get(this.selection.item_id);
        if (item) {
          this.selection = this._selectionFromItem(item);
          this._announceSelection();
        }
      }
      return changed;
    }

    _rebuildTabItems() {
      if (!this.scene) {
        this.tabItems = [];
        return;
      }
      const levelById = new Map(this.scene.levels.map((level) => [level.id, level]));
      const visibleLayer = (id) => {
        const layer = this.scene.layers.find((entry) => entry.id === id);
        return !layer || layer.visible;
      };
      this.tabItems = this.scene.items
        .filter((item) => item.selectable && visibleLayer(item.layer_id))
        .sort((first, second) => {
          const fa = levelById.get(first.level_id);
          const fb = levelById.get(second.level_id);
          const levelA = fa ? fa.level : 0;
          const levelB = fb ? fb.level : 0;
          if (levelA !== levelB) return levelA - levelB;
          const rank = itemKindRank(first) - itemKindRank(second);
          if (rank) return rank;
          const areaA = first.area_id || "";
          const areaB = second.area_id || "";
          if (areaA !== areaB) return areaA.localeCompare(areaB);
          return first.id.localeCompare(second.id);
        });
    }

    _emit(name, detail) {
      this.container.dispatchEvent(new global.CustomEvent(name, { detail, bubbles: true }));
    }

    _viewportWithLod(viewport) {
      const scale = clampScale(viewport.scale);
      return { ...viewport, scale, lod: NS.sceneCore.lodForScale(scale, this.lodThresholds) };
    }

    setViewport(viewport, options = {}) {
      const next = this._viewportWithLod({ ...this.renderer.viewport, ...viewport });
      const previousLod = this.renderer.viewport.lod;
      this.renderer.setViewport(next);
      if (options.render !== false) this.renderer.renderNow();
      const detail = {
        scale: next.scale, tx: next.tx, ty: next.ty, lod: next.lod,
      };
      this.onViewportChange?.(detail);
      this._emit("controlcore:spatial:viewport", detail);
      if (next.lod !== previousLod) {
        this.onLodChange?.({ lod: next.lod, previous: previousLod });
        this._emit("controlcore:spatial:lod", { lod: next.lod, previous: previousLod });
        this.renderer.announce(`Nivel de detalle L${next.lod}. Escala ${next.scale.toFixed(2)}.`);
      }
      return next;
    }

    getViewport() {
      return { ...this.renderer.viewport };
    }

    _fitTarget(padding = 48) {
      const { width, height } = this.renderer.viewport;
      let bounds = this.scene.bounds;
      const visibleLayer = (id) => {
        const layer = this.scene.layers.find((entry) => entry.id === id);
        return !layer || layer.visible;
      };
      const content = this.scene.items.filter((item) =>
        (item.kind === "equipment" || item.kind === "route") && visibleLayer(item.layer_id));
      if (content.length) {
        let union = null;
        for (const item of content) {
          union = union ? G.unionBounds(union, item.bounds) : item.bounds;
        }
        if (union && union.width > 0 && union.height > 0) {
          const padMm = Math.max(180, Math.min(900, Math.max(union.width, union.height) * 0.06));
          bounds = G.expandBounds(union, padMm);
        }
      }
      const usableWidth = Math.max(1, width - padding * 2);
      const usableHeight = Math.max(1, height - padding * 2);
      const scale = clampScale(Math.min(
        usableWidth / Math.max(bounds.width, 1e-6),
        usableHeight / Math.max(bounds.height, 1e-6),
      ));
      const tx = (width - bounds.width * scale) / 2 - bounds.x * scale;
      const ty = (height - bounds.height * scale) / 2 - bounds.y * scale;
      return { scale, tx, ty };
    }

    fit(padding = 48) {
      if (!this.scene) return this;
      this._fitted = true;
      return this.setViewport(this._fitTarget(padding));
    }

    getFitViewport(padding = 48) {
      if (!this.scene) return null;
      return this._fitTarget(padding);
    }

    getItemsBounds(ids) {
      const list = Array.isArray(ids) ? ids : [ids];
      let union = null;
      for (const id of list) {
        const item = this.renderer.itemIndex.get(id);
        if (!item || !item.bounds) continue;
        union = union ? G.unionBounds(union, item.bounds) : { ...item.bounds };
      }
      return union;
    }

    getItemsViewport(ids, options = {}) {
      const union = this.getItemsBounds(ids);
      if (!union || union.width <= 0 || union.height <= 0) return null;
      const { width, height } = this.renderer.viewport;
      const padding = Number.isFinite(options.padding) ? Math.min(0.4, Math.max(0, options.padding)) : 0.16;
      const padX = Math.max(24, width * padding);
      const padY = Math.max(24, height * padding);
      const factor = Number.isFinite(options.maxZoomFactor) ? Math.max(1, options.maxZoomFactor) : 3.2;
      const overview = this._fitTarget(48);
      const scale = clampScale(Math.min(
        Math.max(1, width - padX * 2) / Math.max(union.width, 1e-6),
        Math.max(1, height - padY * 2) / Math.max(union.height, 1e-6),
        overview.scale * factor,
      ));
      const cx = union.x + union.width / 2;
      const cy = union.y + union.height / 2;
      return { scale, tx: width / 2 - cx * scale, ty: height / 2 - cy * scale };
    }

    getItemsClientBounds(ids) {
      if (!this.svg) return null;
      const list = Array.isArray(ids) ? ids : [ids];
      const base = this.svg.getBoundingClientRect();
      if (!base || base.width <= 0 || base.height <= 0) return null;
      let minX = Infinity;
      let minY = Infinity;
      let maxX = -Infinity;
      let maxY = -Infinity;
      for (const id of list) {
        const node = this.renderer.nodeMap.get(id);
        const target = node && node.__parts && node.__parts.symbolGroup ? node.__parts.symbolGroup : node;
        if (!target || typeof target.getBoundingClientRect !== "function") continue;
        const rect = target.getBoundingClientRect();
        if (!rect || (rect.width === 0 && rect.height === 0)) continue;
        minX = Math.min(minX, rect.left - base.left);
        minY = Math.min(minY, rect.top - base.top);
        maxX = Math.max(maxX, rect.right - base.left);
        maxY = Math.max(maxY, rect.bottom - base.top);
      }
      if (!Number.isFinite(minX) || !Number.isFinite(minY)) return null;
      return { x: minX, y: minY, width: maxX - minX, height: maxY - minY };
    }

    fitBounds(bounds, padding = 40) {
      const { width, height } = this.renderer.viewport;
      const scale = clampScale(Math.min(
        Math.max(1, width - padding * 2) / Math.max(bounds.width, 1e-6),
        Math.max(1, height - padding * 2) / Math.max(bounds.height, 1e-6),
      ));
      const tx = (width - bounds.width * scale) / 2 - bounds.x * scale;
      const ty = (height - bounds.height * scale) / 2 - bounds.y * scale;
      return this.setViewport({ scale, tx, ty });
    }

    centerOnItem(item, minimumScale = null) {
      const { width, height } = this.renderer.viewport;
      const scale = clampScale(minimumScale ? Math.max(minimumScale, this.renderer.viewport.scale) : this.renderer.viewport.scale);
      const cx = item.bounds.x + item.bounds.width / 2;
      const cy = item.bounds.y + item.bounds.height / 2;
      return this.setViewport({
        scale,
        tx: width / 2 - cx * scale,
        ty: height / 2 - cy * scale,
      }, { render: false });
    }

    zoomAt(factor, clientX = null, clientY = null) {
      const current = this.renderer.viewport;
      const rect = this.svg.getBoundingClientRect();
      const sx = clientX === null ? current.width / 2 : clientX - rect.left;
      const sy = clientY === null ? current.height / 2 : clientY - rect.top;
      const world = {
        x: (sx - current.tx) / current.scale,
        y: (sy - current.ty) / current.scale,
      };
      const scale = clampScale(current.scale * factor);
      return this.setViewport({
        scale,
        tx: sx - world.x * scale,
        ty: sy - world.y * scale,
      });
    }

    panBy(dx, dy) {
      const current = this.renderer.viewport;
      return this.setViewport({ tx: current.tx + dx, ty: current.ty + dy });
    }

    zoomToItem(itemId, scale = null) {
      const item = this.renderer.itemIndex.get(itemId);
      if (!item) return this;
      const targetScale = scale || Math.max(2.5, this.renderer.viewport.scale * 1.8);
      return this.centerOnItem(item, targetScale);
    }

    setEditing(enabled) {
      this.editing = Boolean(enabled);
      this.svg?.classList.toggle("is-editing", this.editing);
    }

    _screenToWorld(clientX, clientY) {
      const rect = this.svg.getBoundingClientRect();
      const viewport = this.renderer.viewport;
      return {
        x: (clientX - rect.left - viewport.tx) / viewport.scale,
        y: (clientY - rect.top - viewport.ty) / viewport.scale,
      };
    }

    _itemWorldCenter(item) {
      return { x: item.bounds.x + item.bounds.width / 2,
               y: item.bounds.y + item.bounds.height / 2 };
    }

    _translateItem(item, dx, dy) {
      const transform = { ...item.transform, e: item.transform.e + dx, f: item.transform.f + dy };
      const bounds = { ...item.bounds, x: item.bounds.x + dx, y: item.bounds.y + dy };
      this.renderer.updateItemGeometry(item.id, { transform, bounds }, { index: false });
      item.transform = transform;
      item.bounds = bounds;
    }

    _scaleOutline(outline, factor) {
      if (!outline) return outline;
      if (outline.type === "rect") {
        return { ...outline, x: outline.x * factor, y: outline.y * factor,
                 width: outline.width * factor, height: outline.height * factor };
      }
      return { ...outline, points: outline.points.map(point => ({ x: point.x * factor, y: point.y * factor })) };
    }

    moveItem(itemId, dx, dy) {
      const item = this.renderer.itemIndex.get(itemId);
      if (!item || item.kind === "aggregate") return null;
      if (item.kind === "equipment") this._translateItem(item, dx, dy);
      else this.renderer.moveFrameItems(item.frame_id, dx, dy);
      this.renderer.renderNow();
      return item;
    }

    resizeItem(itemId, factorX = 1, factorY = factorX, options = {}) {
      const item = this.renderer.itemIndex.get(itemId);
      if (!item || !["equipment", "area", "level"].includes(item.kind)) return null;
      const factor = Math.max(0.15, factorX);
      const base = options.absolute && this._editOriginal ? this._editOriginal.geometry : item.geometry;
      const geometry = this._scaleOutline(base, factor);
      const bounds = this.renderer.computeBounds(item.transform, geometry);
      this.renderer.updateItemGeometry(item.id, { geometry, bounds });
      item.geometry = geometry;
      item.bounds = bounds;
      this.renderer.renderNow();
      return item;
    }

    getEditing() { return this.editing; }

    _onWheel(event) {
      event.preventDefault();
      const factor = Math.exp(-event.deltaY * 0.0015);
      this.zoomAt(factor, event.clientX, event.clientY);
    }

    _onPointerDown(event) {
      if (event.button !== undefined && event.button !== 0 && event.button !== 1) return;
      const panRequested = event.button === 1 || this._spacePressed;
      if (this.editing && !panRequested) {
        const item = this.renderer.hitTest(event.clientX, event.clientY);
        if (item && item.selectable && item.kind !== "aggregate" && (event.ctrlKey || event.metaKey)) {
          this.toggleSelection(item.id);
          return;
        }
        if (item && item.selectable && item.kind !== "aggregate") {
          this._editingPointer = true;
          this._editItemId = item.id;
          this._editMode = event.shiftKey ? "resize" : "move";
          this._editLast = this._screenToWorld(event.clientX, event.clientY);
          this._editOriginal = { geometry: structuredClone(item.geometry), bounds: { ...item.bounds },
            transform: { ...item.transform } };
          this._editStartClient = { x: event.clientX, y: event.clientY };
          this._moved = 0;
          if (!this.selectionList.some((entry) => entry.item_id === item.id)) this.selectItem(item.id);
          this.svg.setPointerCapture?.(event.pointerId);
          this.svg.classList.add("is-editing-item");
          const start = { item_id: item.id, item: { ...item }, mode: this._editMode };
          this.onEditStart?.(start);
          this._emit("controlcore:spatial:editstart", start);
          return;
        }
        if (event.button === 0) {
          this._beginMarquee(event);
          return;
        }
      }
      this._dragging = true;
      this._moved = 0;
      this._lastX = event.clientX;
      this._lastY = event.clientY;
      this.svg.setPointerCapture?.(event.pointerId);
      this.svg.classList.add("is-panning");
    }

    _onPointerMove(event) {
      if (this._marquee) {
        this._updateMarquee(event);
        return;
      }
      if (this._editingPointer) {
        const item = this.renderer.itemIndex.get(this._editItemId);
        if (!item) return;
        const world = this._screenToWorld(event.clientX, event.clientY);
        const dx = world.x - this._editLast.x;
        const dy = world.y - this._editLast.y;
        if (Math.abs(dx) + Math.abs(dy) < 1e-9) return;
        this._moved += Math.abs(dx) + Math.abs(dy);
        this._editLast = world;
        let detail;
        if (this._editMode === "resize") {
          const factor = Math.max(0.15, 1 + (event.clientX - this._editStartClient.x) / 100);
          this.resizeItem(item.id, factor, factor, { absolute: true });
          detail = { item_id: item.id, mode: "resize", factor, dx, dy };
        } else {
          this.moveItem(item.id, dx, dy);
          detail = { item_id: item.id, mode: "move", dx, dy };
        }
        this.onEdit?.(detail);
        this._emit("controlcore:spatial:edit", detail);
        return;
      }
      if (!this._dragging) return;
      const dx = event.clientX - this._lastX;
      const dy = event.clientY - this._lastY;
      this._lastX = event.clientX;
      this._lastY = event.clientY;
      if (Math.abs(dx) + Math.abs(dy) > 0) {
        this._moved += Math.abs(dx) + Math.abs(dy);
        this.panBy(dx, dy);
      }
    }

    _beginMarquee(event) {
      const rect = this.container.getBoundingClientRect();
      this._marquee = {
        startX: event.clientX, startY: event.clientY,
        rectX: rect.left, rectY: rect.top,
        additive: event.shiftKey || event.ctrlKey || event.metaKey,
        node: global.document.createElement("div"),
      };
      this._marquee.node.className = "cc-spatial-marquee";
      this.container.appendChild(this._marquee.node);
      this._updateMarquee(event);
      this.svg.setPointerCapture?.(event.pointerId);
    }

    _updateMarquee(event) {
      const marquee = this._marquee;
      if (!marquee || !marquee.node) return;
      const left = Math.min(marquee.startX, event.clientX);
      const top = Math.min(marquee.startY, event.clientY);
      marquee.node.style.left = `${left - marquee.rectX}px`;
      marquee.node.style.top = `${top - marquee.rectY}px`;
      marquee.node.style.width = `${Math.abs(event.clientX - marquee.startX)}px`;
      marquee.node.style.height = `${Math.abs(event.clientY - marquee.startY)}px`;
      marquee.lastX = event.clientX;
      marquee.lastY = event.clientY;
    }

    _finishMarquee(event) {
      const marquee = this._marquee;
      this._marquee = null;
      if (!marquee) return;
      marquee.node?.remove();
      this.svg.releasePointerCapture?.(event.pointerId);
      const start = this._screenToWorld(marquee.startX, marquee.startY);
      const end = this._screenToWorld(marquee.lastX ?? event.clientX, marquee.lastY ?? event.clientY);
      const world = {
        x: Math.min(start.x, end.x),
        y: Math.min(start.y, end.y),
        width: Math.abs(end.x - start.x),
        height: Math.abs(end.y - start.y),
      };
      if (world.width < 1 && world.height < 1) return;
      const hits = [];
      for (const item of this.renderer.itemIndex.values()) {
        if (!item.selectable || item.kind === "aggregate") continue;
        const bounds = item.bounds;
        const intersects = bounds.x <= world.x + world.width && bounds.x + bounds.width >= world.x
          && bounds.y <= world.y + world.height && bounds.y + bounds.height >= world.y;
        if (intersects) hits.push(item.id);
      }
      const base = marquee.additive ? this.selectionList.map((entry) => entry.item_id) : [];
      this.setSelection([...new Set([...base, ...hits])]);
    }

    _onPointerUp(event) {
      if (this._marquee) {
        this._finishMarquee(event);
        return;
      }
      if (this._editingPointer) {
        const itemId = this._editItemId;
        const mode = this._editMode;
        const moved = this._moved;
        const additive = event.shiftKey;
        this._editingPointer = false;
        this._editItemId = null;
        this._editMode = null;
        this._editOriginal = null;
        this._editStartClient = null;
        this.svg.releasePointerCapture?.(event.pointerId);
        this.svg.classList.remove("is-editing-item");
        this.renderer.rebuildIndex();
        this.renderer.renderNow();
        if (moved < 4 && additive && itemId) {
          this.toggleSelection(itemId);
          return;
        }
        const detail = { item_id: itemId, mode };
        this.onEditEnd?.(detail);
        this._emit("controlcore:spatial:editend", detail);
        return;
      }
      if (!this._dragging) return;
      this._dragging = false;
      this.svg.releasePointerCapture?.(event.pointerId);
      this.svg.classList.remove("is-panning");
      if (this._moved > 4) {
        this._suppressClick = true;
        global.setTimeout(() => { this._suppressClick = false; }, 0);
      } else {
        const item = this.renderer.hitTest(event.clientX, event.clientY);
        if (item && item.selectable) {
          if (event.ctrlKey || event.metaKey) this.toggleSelection(item.id);
          else this.selectItem(item.id);
        } else if (!event.ctrlKey && !event.metaKey) {
          this.clearSelection();
        }
      }
    }

    _onKeyUp(event) {
      if (event.key === " ") this._spacePressed = false;
    }

    _onDoubleClick(event) {
      const item = this.renderer.hitTest(event.clientX, event.clientY);
      if (item && item.kind === "equipment") this.zoomToItem(item.id);
    }

    _activeItemId() {
      const active = global.document.activeElement;
      return active?.getAttribute?.("data-item-id") || null;
    }

    _setTabStop(itemId) {
      for (const [id, node] of this.renderer.nodeMap) {
        node.setAttribute("tabindex", id === itemId ? "0" : "-1");
      }
    }

    focusIndex(index, options = {}) {
      if (!this.tabItems.length) return false;
      const bounded = Math.max(0, Math.min(this.tabItems.length - 1, index));
      const item = this.tabItems[bounded];
      const minimumScale = item.kind === "equipment" ? Math.max(1, this.renderer.viewport.scale) : null;
      this.centerOnItem(item, minimumScale);
      this.renderer.setFocus(item.id);
      this.renderer.renderNow();
      const focused = this.renderer.focusItem(item.id);
      if (focused) this._setTabStop(item.id);
      if (options.select) this.selectItem(item.id, { focus: false });
      this.renderer.announce(`${item.accessible_label || item.label}. Elemento ${bounded + 1} de ${this.tabItems.length}.`);
      return focused;
    }

    _onKeyDown(event) {
      const key = event.key;
      const activeId = this._activeItemId();
      if (key === " ") this._spacePressed = true;
      const activeIndex = activeId ? this.tabItems.findIndex((item) => item.id === activeId) : -1;
      if (key === "Tab") {
        if (event.altKey || event.ctrlKey || event.metaKey) return;
        if (activeIndex === -1) {
          event.preventDefault();
          this.focusIndex(event.shiftKey ? this.tabItems.length - 1 : 0);
          return;
        }
        const next = activeIndex + (event.shiftKey ? -1 : 1);
        if (next < 0 || next >= this.tabItems.length) return;
        event.preventDefault();
        this.focusIndex(next);
        return;
      }
      if (["ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown"].includes(key)) {
        event.preventDefault();
        const step = event.shiftKey ? 240 : 48;
        if (key === "ArrowLeft") this.panBy(step, 0);
        else if (key === "ArrowRight") this.panBy(-step, 0);
        else if (key === "ArrowUp") this.panBy(0, step);
        else this.panBy(0, -step);
        return;
      }
      if (key === "+" || key === "=") {
        event.preventDefault();
        this.zoomAt(1.2);
        return;
      }
      if (key === "-" || key === "_") {
        event.preventDefault();
        this.zoomAt(1 / 1.2);
        return;
      }
      if (key === "0" || key === "Home") {
        event.preventDefault();
        this.fit();
        return;
      }
      if (key === "PageUp" || key === "PageDown") {
        event.preventDefault();
        this.navigateLevel(key === "PageDown" ? 1 : -1);
        return;
      }
      if (key === "Enter" || key === " ") {
        if (activeId) {
          event.preventDefault();
          this.selectItem(activeId);
        }
        return;
      }
      if (key === "Escape") {
        event.preventDefault();
        this.clearSelection();
        this.svg.focus({ preventScroll: true });
      }
    }

    _selectionFromItem(item) {
      if (!item) return null;
      if (item.entity_ref) {
        return {
          kind: item.entity_ref.kind,
          id: item.entity_ref.id,
          item_id: item.id,
          label: item.label,
          entity_ref: { ...item.entity_ref },
          spatial_ref: null,
        };
      }
      if (item.spatial_ref) {
        return {
          kind: item.spatial_ref.kind,
          id: item.spatial_ref.id,
          item_id: item.id,
          label: item.label,
          entity_ref: null,
          spatial_ref: { ...item.spatial_ref },
        };
      }
      if (item.kind === "equipment" || item.kind === "route") {
        return {
          kind: item.kind,
          id: item.id,
          item_id: item.id,
          label: item.label,
          entity_ref: null,
          spatial_ref: null,
        };
      }
      return null;
    }

    selectItem(itemId, options = {}) {
      const item = this.renderer.itemIndex.get(itemId);
      if (!item || !item.selectable) return null;
      return this.setSelection([itemId], options)[0] || null;
    }

    setSelection(itemIds, options = {}) {
      const ids = (Array.isArray(itemIds) ? itemIds : itemIds ? [itemIds] : []);
      const selections = [];
      for (const id of ids) {
        const item = this.renderer.itemIndex.get(id);
        if (!item || !item.selectable || item.kind === "aggregate") continue;
        const selection = this._selectionFromItem(item);
        if (selection) selections.push(selection);
      }
      this.selectionList = selections;
      this.selection = selections[0] || null;
      this.renderer.setSelection(selections.map((entry) => entry.item_id));
      if (options.focus !== false && this.selection) this._setTabStop(this.selection.item_id);
      if (options.announce !== false) this._announceSelection();
      this.onSelect?.(this.selection);
      this.onSelectionChange?.(selections.map((entry) => ({ ...entry })));
      this._emit("controlcore:spatial:select", this.selection);
      this._emit("controlcore:spatial:selection", selections.map((entry) => ({ ...entry })));
      return selections;
    }

    toggleSelection(itemId) {
      const exists = this.selectionList.some((entry) => entry.item_id === itemId);
      const ids = this.selectionList.map((entry) => entry.item_id);
      return this.setSelection(exists ? ids.filter((id) => id !== itemId) : [...ids, itemId]);
    }

    _announceSelection() {
      if (!this.selection) return;
      const count = this.selectionList.length;
      const suffix = count > 1 ? ` ${count} elementos seleccionados.` : "";
      this.renderer.announce(`Seleccionado: ${this.selection.label}. Tipo ${this.selection.kind} ${this.selection.id}.${suffix}`);
    }

    clearSelection(options = {}) {
      this.selection = null;
      this.selectionList = [];
      this.renderer.setSelection(null);
      if (options.announce !== false) this.renderer.announce("Selección vacía.");
      this.onSelect?.(null);
      this.onSelectionChange?.([]);
      this._emit("controlcore:spatial:select", null);
      this._emit("controlcore:spatial:selection", []);
    }

    getSelection() {
      return this.selection ? { ...this.selection } : null;
    }

    getSelectionList() {
      return this.selectionList.map((entry) => ({ ...entry }));
    }

    setLayerVisibility(layerId, visible) {
      this.renderer.setLayerVisibility(layerId, visible);
      const layer = this.scene?.layers.find((entry) => entry.id === layerId);
      if (layer) layer.visible = Boolean(visible);
      this._rebuildTabItems();
      if (this.selection) {
        const item = this.renderer.itemIndex.get(this.selection.item_id);
        const layerNow = item ? this.scene.layers.find((entry) => entry.id === item.layer_id) : null;
        if (layerNow && !layerNow.visible) this.clearSelection();
      }
      this.renderer.renderNow();
      const detail = { layer_id: layerId, visible: Boolean(visible), layers: this.getLayers() };
      this.onLayersChange?.(detail);
      this._emit("controlcore:spatial:layers", detail);
      return this;
    }

    toggleLayer(layerId) {
      const layer = this.scene?.layers.find((entry) => entry.id === layerId);
      if (!layer) return this;
      return this.setLayerVisibility(layerId, !layer.visible);
    }

    getLayers() {
      return (this.scene?.layers || []).map((layer) => ({ ...layer }));
    }

    getLevels() {
      return (this.scene?.levels || []).slice().sort((a, b) => a.level - b.level)
        .map((level) => ({ ...level }));
    }

    _currentLevelIndex() {
      const levels = this.getLevels();
      if (!levels.length) return -1;
      if (this.selection?.spatial_ref?.kind === "level") {
        const index = levels.findIndex((level) => level.id === this.selection.spatial_ref.id);
        if (index !== -1) return index;
      }
      if (this.selection?.item_id) {
        const item = this.renderer.itemIndex.get(this.selection.item_id);
        if (item?.level_id) {
          const index = levels.findIndex((level) => level.id === item.level_id);
          if (index !== -1) return index;
        }
      }
      const center = this._viewportCenterWorld();
      let best = 0;
      let bestDistance = Infinity;
      levels.forEach((level, index) => {
        const b = level.bounds;
        const dx = b.x + b.width / 2 - center.x;
        const dy = b.y + b.height / 2 - center.y;
        const distance = dx * dx + dy * dy;
        if (distance < bestDistance) { bestDistance = distance; best = index; }
      });
      return best;
    }

    _viewportCenterWorld() {
      const { scale, tx, ty, width, height } = this.renderer.viewport;
      return { x: (width / 2 - tx) / scale, y: (height / 2 - ty) / scale };
    }

    fitLevel(levelId) {
      const level = this.scene?.levels.find((entry) => entry.id === levelId);
      if (!level) return this;
      this.fitBounds(level.bounds, 36);
      this.renderer.announce(`Planta: ${level.label}.`);
      return this;
    }

    fitArea(areaId) {
      const area = this.scene?.areas.find((entry) => entry.id === areaId);
      if (!area) return this;
      this.fitBounds(area.bounds, 28);
      this.renderer.announce(`Espacio: ${area.label}.`);
      return this;
    }

    navigateLevel(direction) {
      const levels = this.getLevels();
      if (!levels.length) return this;
      const current = this._currentLevelIndex();
      const next = Math.max(0, Math.min(levels.length - 1, current + direction));
      return this.fitLevel(levels[next].id);
    }

    hitTest(clientX, clientY) {
      return this.renderer.hitTest(clientX, clientY);
    }

    hitTestWorld(point) {
      return this.renderer.hitTestWorld(point);
    }

    getStats() {
      return { ...this.renderer.getStats(), totalItems: this.scene?.items.length || 0 };
    }

    renderNow() {
      return this.renderer.renderNow();
    }

    destroy() {
      this._resizeObserver?.disconnect();
      for (const remove of this._listeners) remove();
      this._listeners = [];
      if (this.svg) {
        this.svg.removeEventListener("keydown", this._onKeyDown);
        this.svg.removeEventListener("wheel", this._onWheel);
        this.svg.removeEventListener("pointerdown", this._onPointerDown);
        this.svg.removeEventListener("pointermove", this._onPointerMove);
        this.svg.removeEventListener("pointerup", this._onPointerUp);
        this.svg.removeEventListener("pointercancel", this._onPointerUp);
        this.svg.removeEventListener("dblclick", this._onDoubleClick);
        this.svg.removeEventListener("keyup", this._onKeyUp);
      }
      this.renderer.destroy();
      this.mounted = false;
    }
  }

  NS.SpatialComponent = SpatialComponent;
})(typeof window !== "undefined" ? window : globalThis);
