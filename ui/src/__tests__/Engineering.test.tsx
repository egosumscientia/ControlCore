import { fireEvent, render, screen, waitFor } from "@testing-library/react";
import { beforeEach, describe, expect, it, vi } from "vitest";

const mocks = vi.hoisted(() => ({
  engineeringProjects: vi.fn(),
  engineeringProject: vi.fn(),
  engineeringCreate: vi.fn(),
  engineeringSave: vi.fn(),
  engineeringRevisions: vi.fn(),
  engineeringTraceability: vi.fn(),
  engineeringStatus: vi.fn(),
  engineeringBranch: vi.fn(),
  engineeringArchive: vi.fn(),
  engineeringExport: vi.fn(),
  engineeringImport: vi.fn(),
  engineeringOptions: vi.fn(),
  engineeringSizingList: vi.fn(),
  engineeringApplications: vi.fn(),
  engineeringTuningList: vi.fn(),
  engineeringSequences: vi.fn(),
  engineeringCommissioningList: vi.fn(),
  engineeringReportTypes: vi.fn(),
  engineeringReports: vi.fn(),
  families: vi.fn(),
}));

vi.mock("../api", () => {
  class ApiError extends Error {}
  return { ApiError, api: mocks };
});

import { EngineeringWorkspace } from "../engineering/EngineeringWorkspace";
import { ProjectScopeEditor } from "../engineering/ProjectEditors";
import { CheckboxGroup } from "../components";

describe("EngineeringWorkspace", () => {
  beforeEach(() => {
    vi.clearAllMocks();
    mocks.engineeringProjects.mockResolvedValue([]);
    mocks.engineeringOptions.mockResolvedValue({ capabilities: ["project.read"], catalog: { components: {} } });
    mocks.engineeringSizingList.mockResolvedValue([]);
    mocks.engineeringApplications.mockResolvedValue([]);
    mocks.engineeringTuningList.mockResolvedValue([]);
    mocks.engineeringSequences.mockResolvedValue([]);
    mocks.engineeringCommissioningList.mockResolvedValue([]);
    mocks.engineeringReportTypes.mockResolvedValue([{ report_type: "consolidated", title: "Informe consolidado de ingeniería" }]);
    mocks.engineeringReports.mockResolvedValue([]);
    mocks.families.mockResolvedValue([{ family: "dc", variant: "pmdc", label: "DC" }]);
  });

  it("shows the empty state and creates a project identity", async () => {
    mocks.engineeringCreate.mockResolvedValue({ project_id: "prj-001", revision: 1, status: "borrador", code: "LINEA-01", name: "Nueva línea" });
    mocks.engineeringProject.mockResolvedValue({ project_id: "prj-001", revision: 1, status: "borrador", code: "LINEA-01", name: "Nueva línea", document: { project: { code: "LINEA-01", name: "Nueva línea", timezone: "America/Bogota" }, permissions: [] } });
    mocks.engineeringRevisions.mockResolvedValue([]);
    mocks.engineeringTraceability.mockResolvedValue({ coverage: { requirements: 0, covered: 0, ratio: null }, gaps: [], complete: true });

    render(<EngineeringWorkspace />);
    expect(await screen.findByText("Sin proyectos.")).toBeInTheDocument();
    expect(screen.queryByRole("button", { name: "Crear proyecto" })).not.toBeInTheDocument();
    fireEvent.click(screen.getByRole("button", { name: "Nuevo proyecto" }));
    fireEvent.click(screen.getByRole("button", { name: "Crear proyecto" }));
    await waitFor(() => expect(mocks.engineeringCreate).toHaveBeenCalledTimes(1));
    expect(await screen.findByText(/Proyecto prj-001 creado/)).toBeInTheDocument();
    expect(await screen.findByRole("heading", { name: "Aplicaciones industriales" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Dimensionamiento" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Sintonización automática" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Secuencias SFC/GRAFCET" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Puesta en marcha virtual" })).toBeInTheDocument();
  });

  it("updates scope checkboxes individually and preserves the selection semantics", () => {
    let next: Record<string, any> = {};
    const document = {
      scope: { installation_ids: ["inst-1"], asset_ids: ["a1"] },
      installations: [{ installation_id: "inst-1", name: "Instalación 1" }],
      assets: [{ asset_id: "a1", name: "Motor 1" }, { asset_id: "a2", name: "Motor 2" }],
    };
    render(
      <ProjectScopeEditor
        projectId="prj-1"
        document={document}
        update={(mutator) => {
          next = structuredClone(document);
          mutator(next);
        }}
        catalog={{}}
        capabilities={[]}
        role="admin"
        onSaved={() => undefined}
        onError={() => undefined}
      />,
    );
    expect(screen.getByRole("checkbox", { name: "Motor 1" })).toBeChecked();
    expect(screen.getByRole("checkbox", { name: "Motor 2" })).not.toBeChecked();
    fireEvent.click(screen.getByRole("checkbox", { name: "Motor 2" }));
    expect(next.scope.asset_ids).toEqual(["a1", "a2"]);
    fireEvent.click(screen.getByRole("checkbox", { name: "Motor 1" }));
    expect(next.scope.asset_ids).toEqual([]);
  });

  it("exposes selected and disabled states in checkbox selectors", () => {
    render(
      <CheckboxGroup
        label="Equipos"
        options={[{ value: "a", label: "A" }, { value: "b", label: "B", disabled: true }]}
        value={["a"]}
        onChange={() => undefined}
      />,
    );
    expect(screen.getByRole("checkbox", { name: "A" }).closest("label")).toHaveClass("is-selected");
    const disabled = screen.getByRole("checkbox", { name: "B" });
    expect(disabled).toBeDisabled();
    expect(disabled.closest("label")).toHaveClass("is-disabled");
  });
});
