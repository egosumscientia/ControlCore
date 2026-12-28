import { expect, test } from "@playwright/test";
import { apiLogin, ensureReady, uiLogin } from "./helpers";

test("technician validates, applies and audits a tuning change", async ({
  page,
  request,
}) => {
  const adminToken = await apiLogin(request, "admin");
  const operatorToken = await apiLogin(request, "operator");
  await ensureReady(request, operatorToken, adminToken);
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Administración", exact: true }).click();
  const input = page.getByLabel("Nuevo valor de speed_kp");
  await expect(input).toBeVisible();
  const current = Number(await input.inputValue());
  const next = current === 0.016 ? 0.017 : 0.016;
  await input.fill(String(next));
  await page.getByLabel("Motivo").fill("B21 Playwright validation");
  await page.getByRole("textbox", { name: "Autorización", exact: true }).fill("AUTH-B21-PW");
  await page.getByRole("button", { name: "Validar y aplicar" }).click();
  await expect(page.getByText("Cambio aceptado y auditado.")).toBeVisible();

  await expect(page.getByRole("heading", { name: "Auditoría de configuración" })).toBeVisible();
  await expect(page.getByText("speed_kp").first()).toBeVisible();
  await expect(page.getByText("B21 Playwright validation").first()).toBeVisible();
});
