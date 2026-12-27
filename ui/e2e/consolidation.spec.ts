import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("admin sees eight consolidated views with coexisting functions", async ({ page }) => {
  const errors: string[] = [];
  page.on("pageerror", (error) => errors.push(String(error)));
  await uiLogin(page, "admin");
  for (const name of [
    "Centro de operación",
    "Tendencias",
    "Alarmas y eventos",
    "Estación gráfica",
    "Portafolio industrial",
    "Ingeniería",
    "Laboratorio",
    "Administración",
  ]) {
    await expect(page.getByRole("button", { name, exact: true })).toBeVisible();
  }
  await expect(page.getByRole("heading", { name: "Variables de proceso" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Órdenes de operación" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Condiciones de habilitación" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Tendencias instantáneas" })).toBeVisible();

  await page.getByRole("button", { name: "Alarmas y eventos", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Alarmas" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Eventos y fallas" })).toBeVisible();

  await page.getByRole("button", { name: "Ingeniería", exact: true }).click();
  await expect(page.getByRole("region", { name: "Ingeniería de proyectos" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Reportes e históricos" })).toBeVisible();

  await page.getByRole("button", { name: "Laboratorio", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Banco multifamilia B7/B8/B14–B16" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Laboratorio de pruebas virtuales" })).toBeVisible();

  await page.getByRole("button", { name: "Administración", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Configuración por criticidad" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Auditoría de configuración" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Gestión de usuarios" })).toBeVisible();
  expect(errors).toEqual([]);
});

test("operator permissions restrict consolidated views and data loading", async ({ page }) => {
  const requests: string[] = [];
  page.on("request", (request) => {
    const url = new URL(request.url());
    if (url.pathname.startsWith("/api/")) requests.push(url.pathname);
  });
  await uiLogin(page, "operator");
  await expect(page.getByRole("button", { name: "Laboratorio", exact: true })).toHaveCount(0);
  await expect(page.getByRole("button", { name: "Administración", exact: true })).toHaveCount(0);
  await expect(page.getByRole("button", { name: "Usuarios", exact: true })).toHaveCount(0);
  await page.getByRole("button", { name: "Alarmas y eventos", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Alarmas" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Eventos y fallas" })).toHaveCount(0);
  await page.waitForTimeout(600);
  expect(requests.some((path) => path.startsWith("/api/v1/events"))).toBe(false);
  expect(requests.some((path) => path.startsWith("/api/v1/users"))).toBe(false);
  expect(requests.some((path) => path.startsWith("/api/v1/audit"))).toBe(false);
  expect(requests.some((path) => path.startsWith("/api/v1/configuration"))).toBe(false);
});

test("technician consolidated permissions exclude users and lab fault injection", async ({ page }) => {
  const requests: string[] = [];
  page.on("request", (request) => {
    const url = new URL(request.url());
    if (url.pathname.startsWith("/api/")) requests.push(url.pathname);
  });
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Laboratorio", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Banco multifamilia B7/B8/B14–B16" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Laboratorio de pruebas virtuales" })).toHaveCount(0);
  await expect(page.getByRole("button", { name: "Simular pérdida de enlace" })).toHaveCount(0);
  await page.getByRole("button", { name: "Administración", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Configuración por criticidad" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Auditoría de configuración" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Gestión de usuarios" })).toHaveCount(0);
  expect(requests.some((path) => path.startsWith("/api/v1/users"))).toBe(false);
  expect(requests.some((path) => path.startsWith("/api/v1/access"))).toBe(false);
});

test("station contextual access opens engineering reports with scope and can be cleared", async ({ page }) => {
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Estación gráfica" }).click();
  await expect(page.locator(".cc-spatial-svg")).toBeVisible();
  await page.locator('.cc-spatial-item[data-kind="equipment"]').nth(3).locator('.cc-spatial-symbol').click({ force: true });
  const history = page.getByRole("button", { name: "Ver históricos del equipo" });
  await expect(history).toBeEnabled();
  await history.click();
  await expect(page.getByRole("heading", { name: "Ingeniería de proyectos" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Reportes e históricos" })).toBeVisible();
  await expect(page.getByText(/Contexto:/)).toBeVisible();
  await page.getByRole("button", { name: "Quitar contexto" }).click();
  await expect(page.getByText(/Contexto:/)).toHaveCount(0);
});
