import { render, screen, fireEvent, waitFor } from "@testing-library/react";
import { describe, expect, it, vi } from "vitest";
import { SpatialWorkspace } from "../SpatialWorkspace";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { createDemoDocument } from "../demo/scenes";
import { createPumpingProject } from "../demo/industrial-projects";
import { SpatialTelemetryAdapter } from "../dynamics";

describe("B47.5 estación gráfica", () => {
  it("muestra biblioteca por grupos, búsqueda y previsualización", async () => {
    const document = createDemoDocument({ equipment: 18, routes: 12, levels: 1 });
    render(<SpatialWorkspace document={document} catalog={INDUSTRIAL_CATALOG} mode="edit" />);
    await waitFor(() => expect(screen.getByLabelText("Buscar")).toBeTruthy());
    expect(screen.getAllByRole("img").length).toBeGreaterThan(20);
    const search = screen.getByLabelText("Buscar");
    fireEvent.change(search, { target: { value: "bomba" } });
    expect(screen.getByTitle(/Bomba centrífuga/)).toBeTruthy();
    fireEvent.change(search, { target: { value: "zzz-no-existe" } });
    expect(screen.getByText("Sin coincidencias.")).toBeTruthy();
  });

  it("inserta un componente desde la biblioteca gráfica", async () => {
    const document = createDemoDocument({ equipment: 18, routes: 12, levels: 1 });
    const onChange = vi.fn();
    render(<SpatialWorkspace document={document} catalog={INDUSTRIAL_CATALOG} mode="edit" onChange={onChange} />);
    const item = await screen.findByTitle(/Bomba centrífuga/);
    fireEvent.click(item);
    await waitFor(() => expect(onChange).toHaveBeenCalled());
    const [next, change] = onChange.mock.calls.at(-1)!;
    expect(change.type).toBe("insert");
    expect(next.placements.length).toBe(document.placements.length + 1);
  });

  it("expone los modos de diseño, simulación y supervisión", () => {
    const document = createDemoDocument({ equipment: 12, routes: 8, levels: 1 });
    render(<SpatialWorkspace document={document} catalog={INDUSTRIAL_CATALOG} mode="edit" />);
    expect(screen.getByRole("option", { name: "Diseño" })).toBeTruthy();
    expect(screen.getByRole("option", { name: "Simulación" })).toBeTruthy();
    expect(screen.getByRole("option", { name: "Supervisión" })).toBeTruthy();
  });

  it("modo grabación: oculta controles, los recupera al interactuar y sale con Escape", async () => {
    const spatial = createDemoDocument({ equipment: 12, routes: 8, levels: 1 });
    render(<SpatialWorkspace document={spatial} catalog={INDUSTRIAL_CATALOG} mode="view" />);
    fireEvent.click(screen.getByRole("button", { name: /Presentación/ }));
    const grabacion = await screen.findByRole("button", { name: "Grabación" });
    fireEvent.click(grabacion);
    await waitFor(() => expect(window.document.querySelector(".cc-ws.is-recording .cc-ws-rec-chrome")).not.toBeNull());
    expect(window.document.querySelector(".cc-ws-rec-title-main")?.textContent).toContain("Instalación industrial de demostración");
    expect(window.document.querySelector(".cc-ws-rec-signature .brand-lockup")?.getAttribute("aria-label")).toBe("ControlCore by makeAutomatic");
    expect(screen.queryByRole("button", { name: "Salir de grabación" })).toBeNull();
    const root = window.document.getElementById("cc-spatial-workspace")!;
    fireEvent.pointerMove(root);
    await waitFor(() => expect(screen.getByRole("button", { name: "Salir de grabación" })).toBeTruthy());
    expect(screen.getByRole("button", { name: "General" })).toBeTruthy();
    expect(screen.getByRole("button", { name: "Detalle" })).toBeTruthy();
    expect(screen.getByRole("button", { name: "Seguir" })).toBeTruthy();
    fireEvent.keyDown(window, { key: "Escape" });
    await waitFor(() => expect(screen.queryByRole("button", { name: "Salir de grabación" })).toBeNull());
    expect(screen.getByRole("button", { name: "Grabación" })).toBeTruthy();
    expect(screen.getByRole("button", { name: "General" }).getAttribute("aria-pressed")).toBe("true");
    expect(screen.getByRole("button", { name: "Seguir" }).getAttribute("aria-pressed")).toBe("false");
    fireEvent.keyDown(window, { key: "Escape" });
    await waitFor(() => expect(screen.queryByRole("button", { name: "Grabación" })).toBeNull());
    expect(screen.getByRole("button", { name: /Presentación/ })).toBeTruthy();
  });

  it("mantiene paneles laterales independientes, persistentes y sin remontar el lienzo", async () => {
    const scope = "test:spatial-panels";
    const storageKey = `controlcore.panels.v1:${scope}`;
    window.localStorage.removeItem(storageKey);
    const spatial = createDemoDocument({ equipment: 12, routes: 8, levels: 1 });
    const first = render(
      <SpatialWorkspace document={spatial} catalog={INDUSTRIAL_CATALOG} mode="view" panelPreferencesScope={scope} />,
    );
    await waitFor(() => expect(window.document.querySelector(".cc-spatial-svg")).not.toBeNull());
    const svg = window.document.querySelector(".cc-spatial-svg");
    expect(window.document.querySelector(".cc-ws-library")).not.toBeNull();
    expect(window.document.querySelector(".cc-ws-sidebar")).not.toBeNull();
    fireEvent.click(screen.getByRole("button", { name: "Biblioteca" }));
    await waitFor(() => expect(window.document.querySelector(".cc-ws-library")).toBeNull());
    expect(window.document.querySelector(".cc-spatial-svg")).toBe(svg);
    expect(JSON.parse(window.localStorage.getItem(storageKey) || "{}").left).toBe(false);
    fireEvent.click(screen.getByRole("button", { name: "Plegar panel de propiedades" }));
    await waitFor(() => expect(screen.getByRole("button", { name: "Expandir panel de propiedades" })).toBeTruthy());
    expect(window.document.querySelector(".cc-ws-sidebar")).toBeNull();
    expect(JSON.parse(window.localStorage.getItem(storageKey) || "{}").right).toBe("collapsed");
    fireEvent.click(screen.getByRole("button", { name: "Expandir panel de propiedades" }));
    await waitFor(() => expect(window.document.querySelector(".cc-ws-sidebar")).not.toBeNull());
    fireEvent.click(screen.getByRole("button", { name: "Ocultar panel de propiedades" }));
    await waitFor(() => expect(window.document.querySelector(".cc-ws-sidebar")).toBeNull());
    expect(screen.queryByRole("button", { name: "Expandir panel de propiedades" })).toBeNull();
    expect(JSON.parse(window.localStorage.getItem(storageKey) || "{}").right).toBe("hidden");
    fireEvent.click(screen.getByRole("button", { name: "Propiedades" }));
    await waitFor(() => expect(window.document.querySelector(".cc-ws-sidebar")).not.toBeNull());
    expect(window.document.querySelector(".cc-spatial-svg")).toBe(svg);
    fireEvent.click(screen.getByRole("button", { name: "Plegar panel de propiedades" }));
    first.unmount();
    render(
      <SpatialWorkspace document={spatial} catalog={INDUSTRIAL_CATALOG} mode="view" panelPreferencesScope={scope} />,
    );
    await waitFor(() => expect(window.document.querySelector(".cc-spatial-svg")).not.toBeNull());
    expect(window.document.querySelector(".cc-ws-library")).toBeNull();
    expect(screen.getByRole("button", { name: "Expandir panel de propiedades" })).toBeTruthy();
    window.localStorage.removeItem(storageKey);
  });

  it("integra en modo grabación únicamente la telemetría real disponible", async () => {
    const spatial = createPumpingProject();
    const telemetry = new SpatialTelemetryAdapter(spatial);
    telemetry.ingest({
      sequence: 1,
      timestamp_ms: 1000,
      values: [
        { spatial_id: "motor-1", quantity: "shaft_speed_rpm", value: 1450, unit: "rpm", status: "valid" },
        { spatial_id: "pump-1", quantity: "shaft_speed_rpm", value: 1450, unit: "rpm", status: "valid" },
        { spatial_id: "pump-1", quantity: "flow_l_min", value: 12, unit: "L/min", status: "valid" },
      ],
    });
    render(<SpatialWorkspace document={spatial} catalog={INDUSTRIAL_CATALOG} mode="simulate" presentation telemetry={telemetry} />);
    fireEvent.click(await screen.findByRole("button", { name: "Grabación" }));
    const rows = await waitFor(() => {
      const list = [...window.document.querySelectorAll(".cc-ws-rec-tel-item")].map((node) => node.textContent || "");
      expect(list.length).toBeGreaterThan(0);
      return list;
    });
    const text = rows.join(" | ");
    expect(text).toContain("Motor PMSM SPM");
    expect(text).toContain("1450 rpm");
    expect(text).toContain("válida");
    expect(text).toContain("Bomba centrífuga");
    expect(text).toContain("12 L/min");
    const header = window.document.querySelector(".cc-ws-rec-tel-head")?.textContent || "";
    expect(header).toContain("Simulación");
    expect(header).toMatch(/t = [\d.]+ s/);
  });
});
