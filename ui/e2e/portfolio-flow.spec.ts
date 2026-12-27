import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test.setTimeout(180_000);

test("technician installs and operates the permanent portfolio", async ({ page }) => {
  const errors: string[] = [];
  page.on("pageerror", (error) => errors.push(String(error)));
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Portafolio industrial", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Portafolio industrial permanente" })).toBeVisible();
  await page.getByRole("button", { name: "Instalar / reparar biblioteca" }).click();
  await expect(page.getByText(/Biblioteca instalada/)).toBeVisible({ timeout: 120_000 });
  const cards = page.locator(".portfolio-card");
  await expect(cards).toHaveCount(8);
  await expect(page.getByText("instalado", { exact: true })).toHaveCount(8, { timeout: 30_000 });
  const first = cards.filter({ hasText: "CC-P01" });
  await first.getByRole("button", { name: "Abrir y editar" }).click();
  await expect(page.getByRole("region", { name: "Editor de estación espacial" })).toBeVisible();
  await expect(page.locator(".cc-spatial-svg")).toBeVisible();
  await page.getByRole("button", { name: "Portafolio industrial", exact: true }).click();
  await cards.filter({ hasText: "CC-P01" }).getByRole("button", { name: "Ejecutar simulación" }).click();
  await expect(page.locator(".cc-spatial-svg")).toBeVisible();
  await expect(page.getByText(/simulación run-CC-P01/)).toBeVisible({ timeout: 30_000 });
  await page.getByRole("button", { name: "Portafolio industrial", exact: true }).click();
  await page.getByRole("button", { name: "Detener simulación" }).click();
  await cards.filter({ hasText: "CC-P01" }).getByRole("button", { name: "Perturbación / falla" }).click();
  await expect(page.getByText(/CC-P01: falla/)).toBeVisible({ timeout: 30_000 });
  expect(errors).toEqual([]);
});
