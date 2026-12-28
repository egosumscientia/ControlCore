import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("bloquea el arranque con referencia vacía o no numérica en el Centro de operación", async ({ page }) => {
  await uiLogin(page, "operator");
  await page.getByRole("button", { name: "Habilitar", exact: true }).click();
  const reference = page.getByLabel("Referencia de velocidad");
  await expect(reference).toBeVisible();
  await expect(page.getByRole("button", { name: "Arrancar", exact: true })).toBeEnabled();
  await reference.fill("");
  await expect(page.getByRole("alert").filter({ hasText: /referencia/i })).toBeVisible();
  await expect(page.getByRole("button", { name: "Arrancar", exact: true })).toBeDisabled();
  await reference.fill("200");
  await expect(page.getByRole("button", { name: "Arrancar", exact: true })).toBeEnabled();
});

test("bloquea el arranque del banco multifamilia con referencia inválida", async ({ page }) => {
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Laboratorio", exact: true }).click();
  await expect(page.getByText("Banco multifamilia virtual")).toBeVisible();
  const reference = page.locator("label", { hasText: "Referencia (rpm)" }).locator("input");
  await expect(reference).toBeVisible();
  await reference.fill("abc");
  await expect(page.getByText(/La referencia debe ser un número finito/)).toBeVisible();
  await expect(page.getByRole("button", { name: "Arrancar", exact: true })).toBeDisabled();
  await reference.fill("200");
  await expect(page.getByRole("button", { name: "Arrancar", exact: true })).toBeEnabled();
});
