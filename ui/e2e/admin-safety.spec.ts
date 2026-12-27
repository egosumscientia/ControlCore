import { expect, test } from "@playwright/test";
import { apiLogin, ensureReady, expectState, uiLogin } from "./helpers";

test("admin observes communication loss, acknowledges the alarm and safely resets a protection", async ({
  page,
  request,
}) => {
  const adminToken = await apiLogin(request, "admin");
  const operatorToken = await apiLogin(request, "operator");
  await ensureReady(request, operatorToken, adminToken);
  await request.post("/api/v1/lab/communication", {
    headers: { Authorization: `Bearer ${adminToken}` },
    data: { available: true },
  });

  await uiLogin(page, "admin");
  await page.getByRole("button", { name: "Laboratorio" }).click();
  await page.getByRole("button", { name: "Simular pérdida de enlace" }).click();
  await expect(page.getByText("Pérdida de comunicación B19")).toBeVisible();

  await page.getByRole("button", { name: "Alarmas y eventos", exact: true }).click();
  const communicationRow = page
    .getByRole("row")
    .filter({ hasText: "communication_loss" })
    .filter({ hasText: "active" })
    .first();
  await expect(communicationRow).toBeVisible();
  const alarmId = await communicationRow.getByRole("cell").first().innerText();
  await communicationRow.getByRole("button", { name: "Reconocer" }).click();
  await expect(
    page.getByRole("row").filter({ hasText: alarmId }).getByText("acknowledged"),
  ).toBeVisible();

  await page.getByRole("button", { name: "Laboratorio" }).click();
  await page.getByRole("button", { name: "Reactivar enlace" }).click();
  await expect(page.getByText("Pérdida de comunicación B19")).toHaveCount(0);

  await page.getByRole("button", { name: "Sobrecorriente" }).click();
  await expectState(page, "FAULT");
  await page.getByRole("button", { name: "Limpiar fallas" }).click();
  await page.getByRole("button", { name: "Centro de operación", exact: true }).click();
  await page.getByRole("button", { name: "Restablecer" }).click();
  await expect(page.getByText(/DISABLED|READY|RECOVERY/).first()).toBeVisible();
  await expect(page.getByText("RUNNING", { exact: true })).toHaveCount(0);
});

test("unauthenticated and operator access is restricted", async ({ page, request }) => {
  await page.goto("/");
  await expect(page.getByRole("button", { name: "Entrar" })).toBeVisible();
  const anonymous = await request.get("/api/v1/state");
  expect(anonymous.status()).toBe(401);

  await uiLogin(page, "operator");
  await expect(page.getByRole("button", { name: "Administración", exact: true })).toHaveCount(0);
  await expect(page.getByRole("button", { name: "Laboratorio", exact: true })).toHaveCount(0);
});
