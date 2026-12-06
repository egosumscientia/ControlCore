import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("engineering project runs from creation to commissioning report", async ({ page }) => {
  await uiLogin(page, "admin");
  await page.getByRole("button", { name: "Ingeniería" }).click();
  const workspace = page.getByRole("region", { name: "Ingeniería de proyectos" });
  await expect(workspace.getByRole("heading", { name: "Ingeniería de proyectos" })).toBeVisible();

  const projectId = `prj-e2e-${Date.now()}`;
  await workspace.getByLabel("Identificador").first().fill(projectId);
  await workspace.getByLabel("Código").fill("LINEA-E2E");
  await workspace.getByLabel("Nombre").fill("Línea de auditoría");
  await workspace.getByRole("button", { name: "Crear", exact: true }).first().click();
  await expect(workspace.getByText(new RegExp(`Proyecto ${projectId} creado`))).toBeVisible();

  const sizing = workspace.getByRole("region", { name: "Dimensionamiento B42" });
  await expect(sizing).toBeVisible();
  await sizing.getByRole("button", { name: "Guardar estudio" }).click();
  await expect(sizing.getByText(/Estudio .* guardado/)).toBeVisible();

  const applications = workspace.getByRole("region", { name: "Aplicaciones industriales B43" });
  await applications.getByRole("button", { name: "Crear aplicación" }).click();
  await expect(applications.getByText(/Aplicación .* creada/)).toBeVisible();

  const tuning = workspace.getByRole("region", { name: "Sintonización automática B44" });
  await tuning.getByRole("button", { name: "Crear y ajustar" }).click();
  await expect(tuning.getByText(/Sintonización .* creada/)).toBeVisible();

  const sequences = workspace.getByRole("region", { name: "Secuencias SFC GRAFCET B45" });
  await sequences.getByRole("button", { name: "Crear", exact: true }).click();
  await expect(sequences.getByText(/Secuencia .* creada/)).toBeVisible();
  await sequences.getByRole("button", { name: "Revisión", exact: true }).click();
  await sequences.getByRole("button", { name: "Aprobar", exact: true }).click();
  await expect(sequences.getByText("Estado aprobado.")).toBeVisible();
  await sequences.getByRole("button", { name: "Compilar" }).click();
  await expect(sequences.getByText(/Compilado sha256:/)).toBeVisible();
  await sequences.getByRole("button", { name: "Iniciar runtime" }).click();
  await expect(sequences.getByText("Runtime iniciado.")).toBeVisible();
  await sequences.getByRole("button", { name: "Scan" }).click();
  await expect(sequences.getByText(/t=1 ms/)).toBeVisible();

  const commissioning = workspace.getByRole("region", { name: "Puesta en marcha virtual B46" });
  await commissioning.getByLabel("Escenario").fill("scn-audit");
  await commissioning.getByRole("button", { name: "Insertar plantilla B7/B9 editable" }).click();
  await commissioning.getByRole("button", { name: "Crear", exact: true }).click();
  await expect(commissioning.getByText(/Protocolo .* creado/)).toBeVisible();
  await commissioning.getByRole("button", { name: "Revisión", exact: true }).click();
  await commissioning.getByRole("button", { name: "Aprobar", exact: true }).click();
  await expect(commissioning.getByText("Estado aprobado.")).toBeVisible();
  await commissioning.getByRole("button", { name: "Ejecutar", exact: true }).click();
  await expect(commissioning.getByText("Ejecución virtual completada.")).toBeVisible();
  await expect(commissioning.getByText("pass").first()).toBeVisible();
  await commissioning.getByRole("button", { name: "Informe B40" }).click();
  await expect(commissioning.getByText(/Informe B40/)).toBeVisible();

  await page.reload();
  await page.getByRole("button", { name: "Ingeniería" }).click();
  await expect(page.getByRole("region", { name: "Ingeniería de proyectos" }).getByText(/Línea de auditoría/)).toBeVisible();
});
