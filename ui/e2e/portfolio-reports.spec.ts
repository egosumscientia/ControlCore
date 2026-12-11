import { expect, test } from "@playwright/test";
import { ensurePortfolioInstalled, uiLogin } from "./helpers";

test.setTimeout(120_000);

async function openSpatialReport(page: import("@playwright/test").Page) {
  await ensurePortfolioInstalled(page);
  const card = page.locator(".portfolio-card").filter({ hasText: "CC-P01" });
  await card.getByRole("button", { name: "Informes" }).click();
  await page.getByRole("combobox", { name: "Informe", exact: true }).selectOption({ label: "Evidencia espacial 2D de máquina" });
  await page.getByRole("combobox", { name: "Plantilla", exact: true }).selectOption({ label: "Evidencia espacial 2D" });
  await page.getByRole("button", { name: "Generar informe" }).click();
  await expect(page.getByRole("heading", { name: "Plano 2D y estructura" }).first()).toBeVisible({ timeout: 30_000 });
}

test("technician previews and exports R-ESP-01 from the general reports module", async ({ page }) => {
  await uiLogin(page, "technician");
  await openSpatialReport(page);
  const [download] = await Promise.all([
    page.waitForEvent("download"),
    page.getByRole("button", { name: "Exportar PDF" }).click(),
  ]);
  expect(download.suggestedFilename()).toMatch(/\.pdf$/);
  await page.getByRole("button", { name: "Exportar CSV" }).click();
  await expect(page.getByText(/Exportado|CSV/i).first()).toBeVisible({ timeout: 15_000 });
});

test("admin archives and recovers the canonical spatial report", async ({ page }) => {
  await uiLogin(page, "admin");
  await openSpatialReport(page);
  await page.getByRole("button", { name: "Almacenar informe" }).click();
  await expect(page.getByText(/Almacenado/)).toBeVisible({ timeout: 15_000 });
  await page.getByRole("button", { name: "Recuperar almacenado" }).click();
  await expect(page.getByText(/Recuperado/)).toBeVisible({ timeout: 15_000 });
});
