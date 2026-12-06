import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("admin runs the multifamily virtual bench and observes family protection", async ({
  page,
}) => {
  await uiLogin(page, "admin");
  await page.getByRole("button", { name: "Multifamilia" }).click();
  await expect(
    page.getByRole("heading", { name: "Banco multifamilia B7/B8/B14–B16" }),
  ).toBeVisible();
  await page.getByLabel("Motivo").fill("B17 Playwright family selection");
  await page.getByLabel("Autorización", { exact: true }).fill("AUTH-FAMILY-PW");
  await page.getByLabel("Variante").selectOption("induction:squirrel_cage");
  await page.getByLabel("Referencia (rpm)").fill("500");
  await page.getByRole("button", { name: "Habilitar" }).click();
  await page.waitForTimeout(200);
  await page.getByRole("button", { name: "Arrancar" }).click();
  for (let i = 0; i < 3; i += 1) {
    await page.getByRole("button", { name: "Avanzar 500 ms" }).click();
    await page.waitForTimeout(150);
  }
  await expect(page.getByText("RUNNING", { exact: true })).toBeVisible();
  await page.getByRole("button", { name: "Alternar pérdida de fase" }).click();
  for (let i = 0; i < 3; i += 1) {
    await page.getByRole("button", { name: "Avanzar 500 ms" }).click();
    await page.waitForTimeout(150);
  }
  await expect(page.getByText(/PhaseLoss/)).toBeVisible();
});
