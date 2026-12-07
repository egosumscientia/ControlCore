import { render, screen, fireEvent, waitFor } from "@testing-library/react";
import { describe, expect, it, vi } from "vitest";
import { SpatialWorkspace } from "../SpatialWorkspace";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { createDemoDocument } from "../demo/scenes";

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
});
