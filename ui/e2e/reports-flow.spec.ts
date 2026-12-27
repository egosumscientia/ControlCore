import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("operator consults a shift report and downloads CSV", async ({ page }) => {
  await uiLogin(page, "operator");
  await page.getByRole("button", { name: "Ingeniería", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Reportes e históricos" })).toBeVisible();
  await page.waitForTimeout(2500);
  await page.getByRole("button", { name: "Generar informe" }).click();
  await expect(page.getByRole("article", { name: "Informe generado" })).toBeVisible();
  await expect(page.getByRole("table", { name: "Indicadores" }).first()).toBeVisible();
  const download = page.waitForEvent("download");
  await page.getByRole("button", { name: "Exportar CSV" }).click();
  const file = await download;
  expect(file.suggestedFilename()).toMatch(/\.csv$/);
  await expect(page.getByText("Exportación descargada.")).toBeVisible();
});

test("supervisor consolidates an installation report", async ({ page }) => {
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Ingeniería", exact: true }).click();
  await page.getByLabel("Informe", { exact: true }).selectOption("R-ACT-03");
  await page.waitForTimeout(2500);
  await page.getByRole("button", { name: "Generar informe" }).click();
  await expect(page.getByRole("article", { name: "Informe generado" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Informe consolidado de instalación" }).first()).toBeVisible();
  await expect(page.getByText(/Equipos de la instalación|Sin datos/).first()).toBeVisible();
});
