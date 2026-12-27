import { expect, test } from "@playwright/test";
import {
  apiLogin,
  credentials,
  ensureReady,
  expectState,
  uiLogin,
} from "./helpers";

test("operator supervises and commands the virtual controller", async ({
  page,
  request,
}) => {
  const adminToken = await apiLogin(request, "admin");
  const operatorToken = await apiLogin(request, "operator");
  await ensureReady(request, operatorToken, adminToken);

  await uiLogin(page, "operator");
  await expectState(page, "READY");
  await expect(page.getByText(/VÁLIDA|OBSOLETA|INVÁLIDA|DESCONOCIDA/).first()).toBeVisible();

  await page.getByRole("button", { name: "Centro de operación", exact: true }).click();
  await page.getByRole("button", { name: "Habilitar", exact: true }).click();
  await expect(page.getByText("Resultado de la última orden")).toBeVisible();
  await expect(page.getByText("Verificado").first()).toBeVisible();
  await page.getByRole("button", { name: "Arrancar" }).click();
  await expectState(page, "RUNNING");
  await expect(page.getByText("VÁLIDA").first()).toBeVisible();

  await page.getByRole("button", { name: "Parar" }).click();
  await expectState(page, "READY");

  await page.getByRole("button", { name: "Tendencias" }).click();
  await expect(page.getByText("Tendencias de proceso")).toBeVisible();
  await expect(page.getByText("Velocidad", { exact: true }).first()).toBeVisible();

  await page.getByRole("button", { name: "Alarmas y eventos", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Alarmas" })).toBeVisible();
});
