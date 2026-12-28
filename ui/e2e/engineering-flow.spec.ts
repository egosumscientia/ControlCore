import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("engineering project runs from creation to commissioning report", async ({ page }) => {
  await uiLogin(page, "admin");
  await page.getByRole("button", { name: "Ingeniería" }).click();
  const workspace = page.getByRole("region", { name: "Ingeniería de proyectos" });
  await expect(workspace.getByRole("heading", { name: "Ingeniería de proyectos" })).toBeVisible();
  // Referencia actualizada: desde CC-UX-C01 el formulario de creación se abre
  // explícitamente con «Nuevo proyecto» (los campos no están visibles antes).
  await workspace.getByRole("button", { name: "Nuevo proyecto", exact: true }).click();

  const projectId = `prj-e2e-${Date.now()}`;
  await workspace.getByLabel("Identificador", { exact: true }).first().fill(projectId);
  await workspace.getByLabel("Código", { exact: true }).fill("LINEA-E2E");
  await workspace.getByLabel("Nombre", { exact: true }).fill("Línea de auditoría");
  await workspace.getByRole("button", { name: "Crear proyecto" }).click();
  await expect(workspace.getByText(new RegExp(`Proyecto ${projectId} creado`))).toBeVisible();
  await expect(workspace.locator("textarea")).toHaveCount(0);

  const sizing = workspace.getByRole("region", { name: "Dimensionamiento" });
  await expect(sizing).toBeVisible();
  await sizing.getByRole("button", { name: "Guardar estudio" }).click();
  await expect(sizing.getByText(/Estudio .* guardado/)).toBeVisible();

  const applications = workspace.getByRole("region", { name: "Aplicaciones industriales" });
  await applications.getByRole("button", { name: "Crear aplicación" }).click();
  await expect(applications.getByText(/Aplicación .* creada/)).toBeVisible();

  await applications.getByLabel("Tipo de aplicación").selectOption("multi_axis");
  await applications.getByRole("button", { name: "Crear aplicación" }).click();
  await expect(applications.getByText(/Aplicación app-multi_axis creada/)).toBeVisible();
  await applications.getByRole("button", { name: "Simular multieje acoplado" }).click();
  await expect(applications.getByText(/Simulación multieje completada/)).toBeVisible();
  await expect(applications.getByText("Error máximo de relación")).toBeVisible();

  const tuning = workspace.getByRole("region", { name: "Sintonización automática" });
  await tuning.getByRole("button", { name: "Crear y ajustar" }).click();
  await expect(tuning.getByText(/Sintonización .* creada/)).toBeVisible();

  const sequences = workspace.getByRole("region", { name: "Secuencias SFC GRAFCET" });
  await sequences.getByRole("button", { name: "Crear", exact: true }).click();
  await expect(sequences.getByText(/Secuencia .* creada/)).toBeVisible();
  await sequences.getByRole("button", { name: "Revisión", exact: true }).click();
  await sequences.getByRole("button", { name: "Aprobar", exact: true }).click();
  await expect(sequences.getByText("Estado aprobado.")).toBeVisible();
  await sequences.getByRole("button", { name: "Compilar" }).click();
  await expect(sequences.getByText(/Compilado sha256:/)).toBeVisible();
  await sequences.getByRole("button", { name: "Ejecutar L2" }).click();
  await expect(sequences.getByText(/Runtime L2 iniciado/)).toBeVisible();
  await sequences.getByRole("button", { name: "Avanzar L2 10 ms" }).click();
  await expect(sequences.getByText("ejecutando", { exact: true }).first()).toBeVisible();
  await sequences.getByRole("button", { name: "Detener L2" }).click();
  await expect(sequences.getByText(/Runtime L2 detenido/)).toBeVisible();
  await expect(sequences.getByText(/l2-seq-/).first()).toBeVisible();
  await expect(sequences.getByText("l2", { exact: true }).first()).toBeVisible();
  await sequences.getByRole("button", { name: "Iniciar runtime" }).click();
  await expect(sequences.getByText("Runtime iniciado.")).toBeVisible();
  await sequences.getByRole("button", { name: "Scan" }).click();
  await expect(sequences.getByText(/t=1 ms/)).toBeVisible();

  const reports = workspace.getByRole("region", { name: "Informes de ingeniería" });
  const reportTitles = [
    "Expediente técnico del proyecto",
    "Memoria de cálculo electromecánico",
    "Selección y comparación de componentes",
    "Caracterización de aplicaciones industriales",
    "Identificación de modelos dinámicos",
    "Sintonización, estabilidad y respuesta de controladores",
    "Validación de secuencias SFC/GRAFCET",
    "Protocolo e informe de puesta en marcha virtual",
    "Informe consolidado de ingeniería",
  ];
  for (const title of reportTitles) {
    await reports.getByLabel("Tipo de informe").selectOption({ label: title });
    await reports.getByRole("button", { name: "Vista previa" }).click();
    await expect(reports.getByRole("article", { name: "Informe generado" })).toBeVisible();
    await reports.getByRole("button", { name: "Generar y almacenar" }).click();
    await expect(reports.getByText(/generado y almacenado/)).toBeVisible();
  }
  await expect(reports.locator("table").first().locator("tbody tr")).toHaveCount(9);
  const download = page.waitForEvent("download");
  await reports.getByRole("button", { name: "Exportar CSV" }).click();
  await download;

  const commissioning = workspace.getByRole("region", { name: "Puesta en marcha virtual" });
  await commissioning.getByRole("button", { name: "Añadir caso" }).click();
  await commissioning.getByRole("button", { name: "Crear", exact: true }).click();
  await expect(commissioning.getByText(/Protocolo .* creado/)).toBeVisible();
  await commissioning.getByRole("button", { name: "Revisión", exact: true }).click();
  await commissioning.getByRole("button", { name: "Aprobar", exact: true }).click();
  await expect(commissioning.getByText("Estado aprobado.")).toBeVisible();
  await commissioning.getByRole("button", { name: "Ejecutar", exact: true }).click();
  await expect(commissioning.getByText("Ejecución virtual completada.")).toBeVisible();
  await expect(commissioning.getByText("pass").first()).toBeVisible();
  await commissioning.getByRole("button", { name: "Informe de cierre" }).click();
  await expect(commissioning.getByText(/Informe de cierre/)).toBeVisible();

  await page.getByRole("button", { name: "Estación gráfica" }).click();
  await expect(page.getByText(/Multieje .* tramas publicadas en Estación gráfica/)).toBeVisible();

  await page.reload();
  await page.getByRole("button", { name: "Ingeniería" }).click();
  await expect(page.getByRole("region", { name: "Ingeniería de proyectos" }).getByText(/Línea de auditoría/)).toBeVisible();
});
