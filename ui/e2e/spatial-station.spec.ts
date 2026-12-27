import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("technician opens the integrated 2D station and its editor", async ({ page }) => {
  const errors: string[] = [];
  page.on("pageerror", (error) => errors.push(String(error)));
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Estación gráfica" }).click();
  await expect(page.getByRole("region", { name: "Editor de estación espacial" })).toBeVisible();
  await expect(page.locator(".cc-spatial-svg")).toBeVisible();
  await expect(page.getByRole("heading", { name: "Capas", exact: true })).toBeVisible();
  await expect(page.getByText("Conectividad", { exact: true })).toBeVisible();
  await page.getByLabel("Modo").selectOption("edit");
  await page.getByRole("button", { name: "Ajustar" }).click();
  await expect(page.getByRole("button", { name: "Guardar revisión" })).toBeEnabled();
  expect(errors).toEqual([]);
});
