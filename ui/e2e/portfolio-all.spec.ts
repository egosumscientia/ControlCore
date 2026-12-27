import { expect, test } from "@playwright/test";
import { ensurePortfolioInstalled, uiLogin } from "./helpers";

test.setTimeout(240_000);

const CODES = ["CC-P01", "CC-P02", "CC-P03", "CC-P04", "CC-P05", "CC-P06", "CC-P07", "CC-P08"];

test("operator opens, simulates and faults all eight portfolio projects", async ({ page }) => {
  const errors: string[] = [];
  page.on("pageerror", (error) => errors.push(String(error)));
  await uiLogin(page, "technician");
  await ensurePortfolioInstalled(page);
  const cards = page.locator(".portfolio-card");
  await expect(cards).toHaveCount(8);
  for (const code of CODES) {
    const card = cards.filter({ hasText: code });
    await card.getByRole("button", { name: "Abrir y editar" }).click();
    await expect(page.locator(".cc-spatial-svg")).toBeVisible();
    await page.getByRole("button", { name: "Portafolio industrial", exact: true }).click();
    await cards.filter({ hasText: code }).getByRole("button", { name: "Ejecutar simulación" }).click();
    await expect(page.locator(".cc-spatial-svg")).toBeVisible();
    await expect(page.getByText(new RegExp(`${code}: simulación run-${code}`))).toBeVisible({ timeout: 30_000 });
    await page.getByRole("button", { name: "Portafolio industrial", exact: true }).click();
    await page.getByRole("button", { name: "Detener simulación" }).click();
    await cards.filter({ hasText: code }).getByRole("button", { name: "Perturbación / falla" }).click();
    await expect(page.getByText(new RegExp(`${code}: falla`))).toBeVisible({ timeout: 30_000 });
  }
  expect(errors).toEqual([]);
});
