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
    fireEvent.click(screen.getByRole("button", { name: "Crear proyecto" }));
    await waitFor(() => expect(mocks.engineeringCreate).toHaveBeenCalledTimes(1));
    expect(await screen.findByText(/Proyecto prj-001 creado/)).toBeInTheDocument();
    expect(await screen.findByRole("heading", { name: "Aplicaciones industriales" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Dimensionamiento" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Sintonización automática" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Secuencias SFC/GRAFCET" })).toBeInTheDocument();
    expect(screen.getByRole("heading", { name: "Puesta en marcha virtual" })).toBeInTheDocument();
  });
});
