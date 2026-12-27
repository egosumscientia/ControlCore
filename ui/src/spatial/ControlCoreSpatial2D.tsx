import {
  forwardRef,
  useEffect,
  useImperativeHandle,
  useMemo,
  useRef,
  useState,
} from "react";
import { core } from "./vendor/core";
import { buildScene, toRenderScene, validateSpatialDocument } from "./scene-builder";
import { isometricCatalogFor } from "./iso-catalog";
import { toIsometricScene } from "./iso-projection";
import type {
  ControlCoreSpatial2DHandle,
  ControlCoreSpatial2DProps,
  SceneDiagnostic,
  SpatialComponentLike,
  SpatialSelection,
  SpatialScene,
} from "./types";
import "./vendor/core/styles.css";

function mapSelection(selection: unknown): SpatialSelection | null {
  if (!selection || typeof selection !== "object") return null;
  const value = selection as SpatialSelection;
  if (!value.item_id || !value.id || !value.kind) return null;
  return value;
}

function sceneFor(
  document: ControlCoreSpatial2DProps["document"],
  catalog: ControlCoreSpatial2DProps["catalog"],
  renderCatalog: ControlCoreSpatial2DProps["catalog"],
  projection: "2d" | "iso",
): SpatialScene {
  const scene = toRenderScene(buildScene(document, catalog, { scale: 0.12 }));
  return projection === "iso" ? toIsometricScene(scene, renderCatalog) : scene;
}

export const ControlCoreSpatial2D = forwardRef<ControlCoreSpatial2DHandle, ControlCoreSpatial2DProps>(
  function ControlCoreSpatial2D(
    {
      document,
      catalog,
      mode = "view",
      projection = "2d",
      height = 520,
      className,
      maxNodes,
      onSelectionChange,
      onSelectionListChange,
      onViewportChange,
      onEdit,
      onEditStart,
      onEditEnd,
      onDiagnostic,
    },
    ref,
  ) {
    const containerRef = useRef<HTMLDivElement | null>(null);
    const componentRef = useRef<SpatialComponentLike | null>(null);
    const [error, setError] = useState<string>("");
    const renderCatalog = useMemo(
      () => (projection === "iso" ? isometricCatalogFor(catalog) : catalog),
      [catalog, projection],
    );
    const catalogKey = `${renderCatalog.id}@${renderCatalog.version}`;
    const documentKey = `${document.spatial_id}@${document.revision}`;
    const initialDiagnostics = useMemo(() => validateSpatialDocument(document, catalog), [document, catalog]);
    const callbacksRef = useRef({ onSelectionChange, onSelectionListChange, onViewportChange, onEdit, onEditStart, onEditEnd, onDiagnostic, mode });
    callbacksRef.current = { onSelectionChange, onSelectionListChange, onViewportChange, onEdit, onEditStart, onEditEnd, onDiagnostic, mode };

    useEffect(() => {
      for (const entry of initialDiagnostics) {
        if (entry.severity !== "info") callbacksRef.current.onDiagnostic?.(entry);
      }
    }, [initialDiagnostics]);

    useEffect(() => {
      const container = containerRef.current;
      if (!container) return;
      let component: SpatialComponentLike | null = null;
      try {
        const scene = sceneFor(document, catalog, renderCatalog, projection);
        component = new core.SpatialComponent({
          container,
          scene,
          symbolLibrary: renderCatalog,
          maxNodes,
          onSelect: (selection) => callbacksRef.current.onSelectionChange?.(mapSelection(selection)),
          onSelectionChange: (selection) => callbacksRef.current.onSelectionListChange?.(
            (selection as SpatialSelection[]).map(mapSelection).filter((entry): entry is SpatialSelection => entry !== null),
          ),
          onViewportChange: (viewport) => callbacksRef.current.onViewportChange?.(viewport),
          onEditStart: (detail) => callbacksRef.current.onEditStart?.(detail),
          onEdit: (detail) => callbacksRef.current.onEdit?.({
            item_id: detail.item_id,
            mode: detail.mode,
            dxMm: detail.dx,
            dyMm: -detail.dy,
            factor: detail.factor,
          }),
          onEditEnd: (detail) => callbacksRef.current.onEditEnd?.(detail),
        });
        component.mount();
        component.setEditing(projection !== "iso" && callbacksRef.current.mode === "edit");
        componentRef.current = component;
        setError("");
      } catch (caught) {
        const message = caught instanceof Error ? caught.message : "No se pudo construir la escena.";
        setError(message);
        callbacksRef.current.onDiagnostic?.({
          code: "SPATIAL_SCENE_BUILD",
          severity: "error",
          message,
        });
      }
      return () => {
        component?.destroy();
        componentRef.current = null;
      };
      // The component is recreated only when the catalog or projection changes.
      // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [catalogKey, maxNodes]);

    useEffect(() => {
      if (!componentRef.current) return;
      try {
        const scene = sceneFor(document, catalog, renderCatalog, projection);
        componentRef.current.updateScene(scene, { fit: false });
        setError("");
      } catch (caught) {
        const diagnostic: SceneDiagnostic = {
          code: "SPATIAL_SCENE_UPDATE",
          severity: "error",
          message: caught instanceof Error ? caught.message : "No se pudo actualizar la escena.",
        };
        setError(diagnostic.message);
        callbacksRef.current.onDiagnostic?.(diagnostic);
      }
      // eslint-disable-next-line react-hooks/exhaustive-deps
    }, [documentKey, catalogKey]);

    useEffect(() => {
      componentRef.current?.setEditing(projection !== "iso" && mode === "edit");
    }, [mode, projection]);

    useImperativeHandle(ref, () => ({
      fit() {
        componentRef.current?.fit();
      },
      fitArea(areaId) {
        componentRef.current?.fitArea(areaId);
      },
      fitLevel(levelId) {
        componentRef.current?.fitLevel(levelId);
      },
      zoomIn() {
        componentRef.current?.zoomAt(1.25);
      },
      zoomOut() {
        componentRef.current?.zoomAt(0.8);
      },
      setLayerVisibility(layerId, visible) {
        componentRef.current?.setLayerVisibility(layerId, visible);
      },
      getLayers() {
        return componentRef.current?.getLayers() || [];
      },
      getStats() {
        return componentRef.current?.getStats() || {};
      },
      getSelection() {
        return componentRef.current?.getSelection() || null;
      },
      getSelectionList() {
        return componentRef.current?.getSelectionList() || [];
      },
      setSelection(itemIds) {
        componentRef.current?.setSelection(itemIds);
      },
      applyPatches(patches) {
        componentRef.current?.patchItems(patches as never);
      },
      renderNow() {
        componentRef.current?.renderNow();
      },
      panBy(dx, dy) {
        componentRef.current?.panBy(dx, dy);
      },
      hitTestWorld(x, y) {
        return componentRef.current?.hitTestWorld({ x, y }) || null;
      },
      getViewport() {
        return componentRef.current?.getViewport() || { scale: 1, tx: 0, ty: 0, lod: 3, width: 0, height: 0 };
      },
      setViewport(viewport) {
        componentRef.current?.setViewport(viewport);
      },
      getFitViewport(padding) {
        return componentRef.current?.getFitViewport(padding) ?? null;
      },
      getItemsBounds(ids) {
        return componentRef.current?.getItemsBounds(ids) ?? null;
      },
      getItemsViewport(ids, options) {
        return componentRef.current?.getItemsViewport(ids, options) ?? null;
      },
      getItemsClientBounds(ids) {
        return componentRef.current?.getItemsClientBounds(ids) ?? null;
      },
    }), []);

    return (
      <div
        className={`${className || ""}${projection === "iso" ? " cc-projection-iso" : ""}`.trim() || undefined}
        style={{ width: "100%", height, position: "relative" }}
      >
        <div ref={containerRef} style={{ width: "100%", height: "100%" }} />
        {error ? (
          <div role="alert" className="cc-spatial-error" style={{ position: "absolute", inset: 16, background: "var(--surface-1, #11171d)", padding: 16, border: "1px solid var(--critical, #ef6b6b)", color: "#ffb3b3" }}>
            {error}
          </div>
        ) : null}
      </div>
    );
  },
);

export default ControlCoreSpatial2D;
