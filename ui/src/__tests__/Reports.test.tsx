import { fireEvent, render, screen, waitFor } from "@testing-library/react";
import { beforeEach, describe, expect, it, vi } from "vitest";
import type { ReportDocument } from "../types";

const mocks = vi.hoisted(() => ({
  reportCatalog: vi.fn(),
  reportTemplates: vi.fn(),
  reportPreview: vi.fn(),
  reportExport: vi.fn(),
  historyExportCsv: vi.fn(),
}));

vi.mock("../api", () => {
  class ApiError extends Error {
    status: number;
    code: string;
    constructor(status: number, code: string, message: string) {
      super(message);
      this.status = status;
      this.code = code;
    }
  }
  return { ApiError, api: mocks };
});

import { ReportsPanel } from "../reports";

function report(overrides: Partial<ReportDocument> = {}): ReportDocument {
  return {
    schema_version: "controlcore.report/1",
    report_id: "sha256:abc",
    revision: 1,
    content_hash: "sha256:def",
    generated_at: "2026-12-06T12:00:00Z",
    families: ["R-OPE-01"],
    scope: { installation_id: "lab" },
    period: {
      start: "2026-12-06T08:00:00Z",
      end: "2026-12-06T16:00:00Z",
      timezone: "UTC",
      semi_open: true,
      granularity: "hour",
      dst_fold: null,
    },
    options: { include_simulated: true },
    summary: {
      status: "completo",
      metrics: [
        {
          metric_id: "running_time",
          label: "Tiempo en marcha",
          value: "1800",
          unit: "s",
          coverage: "1",
          quality: "valida",
        },
      ],
      findings_count: 0,
      coverage: "1",
      data_modes: { fisico: 0, simulado: 1, desconocido: 0 },
    },
    sections: [
      {
        section_id: "r-ope-01",
        family: "R-OPE-01",
        title: "Resumen de turno",
        status: "completo",
        period: {
          start: "2026-12-06T08:00:00Z",
          end: "2026-12-06T16:00:00Z",
          timezone: "UTC",
          semi_open: true,
          granularity: "hour",
          dst_fold: null,
        },
        scope: { installation_id: "lab" },
        metrics: [
          {
            metric_id: "running_time",
            label: "Tiempo en marcha",
            magnitude: "time",
            unit: "s",
            aggregation: "sum",
            value: "1800",
            coverage: "1",
            quality: "valida",
            data_mode: "simulado",
            denominator: null,
            support: { start: "2026-12-06T08:00:00Z", end: "2026-12-06T16:00:00Z" },
            sources: [{ kind: "history", ref: "state" }],
            limitations: [],
          },
        ],
        series: [],
        tables: [
          {
            table_id: "assets",
            title: "Resumen por equipo",
            columns: [
              { key: "asset_id", label: "Equipo", type: "string", unit: null },
              { key: "running_s", label: "Marcha", type: "decimal", unit: "s" },
            ],
            rows: [{ asset_id: "core-01", running_s: "1800" }],
            truncated: false,
            row_count: 1,
          },
        ],
        findings: [],
        quality: { coverage: "1" },
        limitations: [],
      },
    ],
    data_quality: {},
    provenance: {},
    limitations: ["sin_interpretacion_de_causa"],
    ...overrides,
  };
}

beforeEach(() => {
  vi.clearAllMocks();
  mocks.reportCatalog.mockResolvedValue([
    {
      family: "R-OPE-01",
      title: "Resumen de turno",
      audiences: ["operator"],
      periods: ["turno"],
      status: "disponible",
      limitations: [],
    },
  ]);
  mocks.reportTemplates.mockResolvedValue([
    {
      template_id: "operativo-turno",
      title: "Operativo de turno",
      version: "1",
      families: ["R-OPE-01"],
      audience: "operator",
    },
  ]);
  mocks.reportPreview.mockResolvedValue(report());
  mocks.reportExport.mockResolvedValue({
    blob: new Blob(["informe"], { type: "text/csv" }),
    filename: "informe.csv",
    reportId: "sha256:abc",
    contentHash: "sha256:def",
  });
  mocks.historyExportCsv.mockResolvedValue({
    blob: new Blob(["muestras"], { type: "text/csv" }),
    filename: "muestras.csv",
  });
  Object.defineProperty(URL, "createObjectURL", { value: vi.fn(() => "blob:report"), writable: true });
  Object.defineProperty(URL, "revokeObjectURL", { value: vi.fn(), writable: true });
});

describe("ReportsPanel", () => {
  it("loads the catalog and renders a report with operational labels", async () => {
    render(<ReportsPanel role="operator" context={null} />);
    await waitFor(() => expect(mocks.reportCatalog).toHaveBeenCalled());
    fireEvent.click(screen.getByRole("button", { name: "Generar informe" }));
    await waitFor(() => expect(screen.getByText("Resumen de turno")).toBeInTheDocument());
    expect(screen.getByText(/Datos de simulación/)).toBeInTheDocument();
    expect(screen.getByText("Accionamiento principal")).toBeInTheDocument();
    expect(screen.queryByText("core-01")).not.toBeInTheDocument();
    expect(screen.getAllByText(/1\.800 s/).length).toBeGreaterThan(0);
  });

  it("shows a context badge and empty data without inventing values", async () => {
    mocks.reportPreview.mockResolvedValue(
      report({
        summary: {
          status: "vacio",
          metrics: [
            {
              metric_id: "running_time",
              label: "Tiempo en marcha",
              value: null,
              unit: "s",
              coverage: null,
              quality: "no_calculable",
            },
          ],
          findings_count: 0,
          coverage: null,
          data_modes: { fisico: 0, simulado: 1, desconocido: 0 },
        },
        limitations: ["sin_intervalos_de_estado"],
      }),
    );
    render(
      <ReportsPanel
        role="operator"
        context={{ spatialId: "spatial:demo", assetId: "functional:motor:1", label: "Motor 1" }}
      />,
    );
    await waitFor(() => expect(screen.getByText(/Contexto: Motor 1/)).toBeInTheDocument());
    fireEvent.click(screen.getByRole("button", { name: "Generar informe" }));
    await waitFor(() => expect(screen.getByText("Sin dato")).toBeInTheDocument());
    expect(screen.getByText(/sin intervalos de estado/)).toBeInTheDocument();
  });

  it("exports the generated report through the API", async () => {
    render(<ReportsPanel role="operator" context={null} />);
    await waitFor(() => expect(mocks.reportCatalog).toHaveBeenCalled());
    fireEvent.click(screen.getByRole("button", { name: "Generar informe" }));
    await waitFor(() => expect(mocks.reportPreview).toHaveBeenCalled());
    fireEvent.click(screen.getByRole("button", { name: "Exportar CSV" }));
    await waitFor(() => expect(mocks.reportExport).toHaveBeenCalledWith(expect.anything(), "csv"));
    await waitFor(() => expect(screen.getByText("Exportación descargada.")).toBeInTheDocument());
  });

  it("shows an operational error instead of internal details", async () => {
    mocks.reportPreview.mockRejectedValue(new Error("HISTORY_PERIOD_INVALID"));
    render(<ReportsPanel role="operator" context={null} />);
    await waitFor(() => expect(mocks.reportCatalog).toHaveBeenCalled());
    fireEvent.click(screen.getByRole("button", { name: "Generar informe" }));
    await waitFor(() => expect(screen.getAllByText(/No se pudo generar el informe/).length).toBeGreaterThan(0));
  });
});
