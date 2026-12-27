import { expect, test } from "@playwright/test";
import { apiLogin, uiLogin } from "./helpers";

test("admin runs the multifamily virtual bench and observes family protection", async ({
  page,
  request,
}) => {
  const adminToken = await apiLogin(request, "admin");
  await uiLogin(page, "admin");
  await page.getByRole("button", { name: "Laboratorio", exact: true }).click();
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
  // At no load the per-phase current stays below the guard's documented
  // minimum_active_current_a (0.25 A). Phase loss must therefore be injected
  // without a false trip.
  await page.getByRole("button", { name: "Alternar pérdida de fase" }).click();
  for (let i = 0; i < 3; i += 1) {
    await page.getByRole("button", { name: "Avanzar 500 ms" }).click();
    await page.waitForTimeout(150);
  }
  await expect(page.getByText("RUNNING", { exact: true })).toBeVisible();
  await expect(page.getByText("sin falla").first()).toBeVisible();
  // A real overtemperature must trip and latch the family protection.
  const injected = await request.post("/api/v1/lab/family/fault", {
    headers: { Authorization: `Bearer ${adminToken}` },
    data: { fault: "motor_overtemperature", active: true },
  });
  expect(injected.ok()).toBeTruthy();
  for (let i = 0; i < 3; i += 1) {
    await page.getByRole("button", { name: "Avanzar 500 ms" }).click();
    await page.waitForTimeout(150);
  }
  await expect(page.getByText(/enclavada/).first()).toBeVisible();
});
