import { createRef } from "react";
import { render, screen, waitFor } from "@testing-library/react";
import { describe, expect, it, vi } from "vitest";
import { ControlCoreSpatial2D } from "../ControlCoreSpatial2D";
import { createDemoDocument, demoCatalog } from "../demo/scenes";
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
