import { createRef } from "react";
import { render, screen, waitFor } from "@testing-library/react";
import { describe, expect, it, vi } from "vitest";
import { ControlCoreSpatial2D } from "../ControlCoreSpatial2D";
import { createDemoDocument, demoCatalog } from "../demo/scenes";
import { createPumpingProject } from "../demo/industrial-projects";
import { INDUSTRIAL_CATALOG } from "../catalog";
import type { ControlCoreSpatial2DHandle, SpatialDocument } from "../types";

describe("ControlCoreSpatial2D", () => {
  it("monta el componente, renderiza capas y expone métricas", async () => {
    const spatialDocument = createDemoDocument({ equipment: 18, routes: 12, levels: 1 });
    const ref = createRef<ControlCoreSpatial2DHandle>();
    const onSelection = vi.fn();
    render(
      <ControlCoreSpatial2D
        ref={ref}
        document={spatialDocument}
        catalog={demoCatalog}
        height={600}
        onSelectionChange={onSelection}
      />,
    );
    await waitFor(() => expect(window.document.querySelector(".cc-spatial-svg")).not.toBeNull());
    expect(window.document.querySelectorAll("[data-layer-id]").length).toBeGreaterThanOrEqual(6);
    expect(window.document.querySelectorAll("[data-item-id]").length).toBeGreaterThan(0);
    expect(ref.current?.getStats().totalItems).toBeGreaterThan(0);
    ref.current?.setLayerVisibility("connection", false);
    expect(ref.current?.getLayers().find((layer) => layer.layer_id === "connection")?.visible).toBe(false);
  });

  it("expone encuadre general y de selección reutilizando los límites de escena", async () => {
    const project = createPumpingProject();
    const ref = createRef<ControlCoreSpatial2DHandle>();
    render(<ControlCoreSpatial2D ref={ref} document={project} catalog={INDUSTRIAL_CATALOG} height={600} />);
    await waitFor(() => expect(window.document.querySelector(".cc-spatial-svg")).not.toBeNull());
    const fit = ref.current?.getFitViewport(48);
    expect(fit?.scale).toBeGreaterThan(0);
    const bounds = ref.current?.getItemsBounds(["motor-1", "pump-1"]);
    expect(bounds?.width).toBeGreaterThan(0);
    const detail = ref.current?.getItemsViewport(["motor-1", "pump-1"], { padding: 0.2, maxZoomFactor: 3.2 });
    expect(detail?.scale).toBeGreaterThan(fit!.scale);
    ref.current?.setViewport(detail!);
    expect(ref.current?.getViewport().scale).toBeCloseTo(detail!.scale, 4);
  });

  it("selecciona varios elementos y los refleja en el DOM", async () => {
    const spatialDocument = createDemoDocument({ equipment: 18, routes: 12, levels: 1 });
    const ref = createRef<ControlCoreSpatial2DHandle>();
    render(<ControlCoreSpatial2D ref={ref} document={spatialDocument} catalog={demoCatalog} mode="edit" height={600} />);
    await waitFor(() => expect(window.document.querySelector(".cc-spatial-svg")).not.toBeNull());
    const ids = spatialDocument.placements.slice(0, 2).map((entry) => entry.placement_id);
    ref.current?.setSelection(ids);
    await waitFor(() => expect(ref.current?.getSelectionList()).toHaveLength(2));
    expect(window.document.querySelectorAll(".is-selected").length).toBe(2);
    ref.current?.setSelection([ids[0]]);
    await waitFor(() => expect(window.document.querySelectorAll(".is-selected").length).toBe(1));
  });

  it("aplica transformaciones visuales a partes móviles y flujo de rutas", async () => {
    const base = createDemoDocument({ equipment: 18, routes: 12, levels: 1 });
    const document: SpatialDocument = base;
    const pumpFrame = document.frames.find((entry) => entry.kind === "level") || document.frames[0];
    document.placements.push({
      placement_id: "pump-visual",
      frame_id: pumpFrame.frame_id,
      symbol_id: "cc.fluid.pump.centrifugal",
      anchor_mm: { x: 2400, y: 1600 },
      rotation_deg: 0,
      footprint_mm: { x: -350, y: -250, width: 700, height: 500 },
      layer_id: "equipment",
    });
    const route = document.routes[0];
    const ref = createRef<ControlCoreSpatial2DHandle>();
    render(<ControlCoreSpatial2D ref={ref} document={document} catalog={demoCatalog} height={600} />);
    await waitFor(() => expect(window.document.querySelector(".cc-spatial-svg")).not.toBeNull());
    ref.current?.applyPatches([
      { id: "pump-visual", patch: { visual: { parts: { impeller: { rotation_deg: 90 } } } } },
      { id: route.route_id, patch: { visual: { flow: { active: true, phase: 0.5, direction: 1 } } } },
    ]);
    await waitFor(() => {
      const part = window.document.querySelector('[data-part-id="impeller"]');
      expect(part?.getAttribute("transform")).toContain("rotate(90)");
      const polyline = window.document.querySelector(`[data-item-id="${route.route_id}"] polyline`);
      expect(polyline?.getAttribute("stroke-dashoffset")).toBe("7.000");
    });
  });

  it("muestra un diagnóstico cuando la escena es inválida", async () => {
    const document: SpatialDocument = createDemoDocument({ equipment: 12, routes: 8, levels: 1 });
    document.placements[0].frame_id = "level:missing";
    const onDiagnostic = vi.fn();
    render(
      <ControlCoreSpatial2D
        document={document}
        catalog={demoCatalog}
        height={400}
        onDiagnostic={onDiagnostic}
      />,
    );
    await waitFor(() => expect(screen.getByRole("alert")).toHaveTextContent(/Marco inexistente/));
    expect(onDiagnostic).toHaveBeenCalled();
  });
});
