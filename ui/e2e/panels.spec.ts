import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("spatial station panels hide, collapse, recover and persist per user", async ({ page }) => {
  const errors: string[] = [];
  page.on("pageerror", (error) => errors.push(String(error)));
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Estación gráfica" }).click();
  await expect(page.locator(".cc-spatial-svg")).toBeVisible();
  const canvas = page.locator(".cc-ws-canvas");
  const initialWidth = (await canvas.boundingBox())!.width;
  await page.evaluate(() => {
    (document.querySelector(".cc-spatial-svg") as any).__ccMark = "same";
  });
  await page.locator(".cc-spatial-item[data-kind=\"equipment\"]").nth(3).locator(".cc-spatial-symbol").click({ force: true });
  await expect(page.locator(".cc-spatial-item.is-selected")).toHaveCount(1);
  await page.getByRole("button", { name: "Reproducir", exact: true }).click();
  await page.waitForTimeout(300);
  const timeBefore = await page.locator(".cc-ws-toolbar .cc-ws-muted").innerText();

  await page.locator(".cc-ws-panel-toolbar").getByRole("button", { name: "Biblioteca" }).click();
  await expect(page.locator(".cc-ws-library")).toHaveCount(0);
  expect((await canvas.boundingBox())!.width).toBeGreaterThan(initialWidth + 100);
  expect(await page.evaluate(() => (document.querySelector(".cc-spatial-svg") as any)?.__ccMark)).toBe("same");
  await expect(page.locator(".cc-spatial-item.is-selected")).toHaveCount(1);

  await page.getByRole("button", { name: "Plegar panel de propiedades" }).click();
  await expect(page.getByRole("button", { name: "Expandir panel de propiedades" })).toBeVisible();
  await expect(page.locator(".cc-ws-sidebar")).toHaveCount(0);
  await expect(page.locator(".cc-ws-rail.cc-ws-rail-right")).toBeVisible();
  expect((await canvas.boundingBox())!.width).toBeGreaterThan(initialWidth + 60);
  await page.getByRole("button", { name: "Expandir panel de propiedades" }).click();
  await expect(page.locator(".cc-ws-sidebar")).toBeVisible();

  await page.getByRole("button", { name: "Ocultar panel de propiedades" }).click();
  await expect(page.locator(".cc-ws-sidebar")).toHaveCount(0);
  await expect(page.locator(".cc-ws-rail")).toHaveCount(0);
  expect((await canvas.boundingBox())!.width).toBeGreaterThan(initialWidth + 200);
  await expect(page.locator(".cc-spatial-item.is-selected")).toHaveCount(1);
  await page.locator(".cc-ws-panel-toolbar").getByRole("button", { name: "Propiedades" }).click();
  await expect(page.locator(".cc-ws-sidebar")).toBeVisible();

  await page.locator(".cc-ws-panel-toolbar").getByRole("button", { name: "Biblioteca" }).click();
  await expect(page.locator(".cc-ws-library")).toBeVisible();
  await page.waitForTimeout(350);
  expect(await page.locator(".cc-ws-toolbar .cc-ws-muted").innerText()).not.toBe(timeBefore);
  await expect(page.locator(".cc-spatial-item.is-selected")).toHaveCount(1);
  await page.locator(".cc-ws-view-switch").getByRole("button", { name: "2.5D", exact: true }).click();
  await expect(page.locator(".cc-ws-view-stage")).toBeVisible();
  await page.locator(".cc-ws-view-switch").getByRole("button", { name: "2D", exact: true }).click();
  await expect(page.locator(".cc-ws-library")).toBeVisible();
  await expect(page.locator(".cc-ws-sidebar")).toBeVisible();

  await page.getByRole("button", { name: "Presentación" }).click();
  await expect(page.locator(".cc-ws.is-presenting")).toBeVisible();
  await expect(page.locator(".cc-ws-library")).toHaveCount(0);
  await expect(page.locator(".cc-ws-sidebar")).toHaveCount(0);
  await page.keyboard.press("Escape");
  await expect(page.locator(".cc-ws.is-presenting")).toHaveCount(0);
  await expect(page.locator(".cc-ws-library")).toBeVisible();
  await expect(page.locator(".cc-ws-sidebar")).toBeVisible();

  await page.locator(".cc-ws-panel-toolbar").getByRole("button", { name: "Biblioteca" }).click();
  await page.getByRole("button", { name: "Ocultar panel de propiedades" }).click();
  await page.reload();
  await expect(page.getByRole("button", { name: "Estación gráfica" })).toBeVisible();
  await page.getByRole("button", { name: "Estación gráfica" }).click();
  await expect(page.locator(".cc-spatial-svg")).toBeVisible();
  await expect(page.locator(".cc-ws-library")).toHaveCount(0);
  await expect(page.locator(".cc-ws-sidebar")).toHaveCount(0);
  await expect(page.locator(".cc-ws-rail")).toHaveCount(0);
  await page.locator(".cc-ws-panel-toolbar").getByRole("button", { name: "Biblioteca" }).click();
  await page.locator(".cc-ws-panel-toolbar").getByRole("button", { name: "Propiedades" }).click();
  await expect(page.locator(".cc-ws-library")).toBeVisible();
  await expect(page.locator(".cc-ws-sidebar")).toBeVisible();
  expect(await page.evaluate(() => localStorage.getItem("controlcore.panels.v1:spatial:technician"))).toContain('"left":true');
  expect(errors).toEqual([]);
});

test("engineering panels hide, collapse, recover and persist while keeping form state", async ({ page }) => {
  const errors: string[] = [];
  page.on("pageerror", (error) => errors.push(String(error)));
  await uiLogin(page, "technician");
  await page.getByRole("button", { name: "Ingeniería", exact: true }).click();
  await expect(page.getByRole("heading", { name: "Ingeniería de proyectos" })).toBeVisible();
  await expect(page.getByRole("heading", { name: "Reportes e históricos" })).toBeVisible();
  const projectsPanel = page.locator(".engineering-projects-panel");
  const editor = page.locator(".engineering-editor-panel");
  await expect(projectsPanel).toBeVisible();
  const editorWidth0 = (await editor.boundingBox())!.width;

  await page.locator(".engineering-toolbar").getByRole("button", { name: "Proyectos", exact: true }).click();
  await expect(projectsPanel).toBeHidden();
  const editorWidth1 = (await editor.boundingBox())!.width;
  expect(editorWidth1).toBeGreaterThan(editorWidth0 + 100);

  await page.getByRole("button", { name: "Plegar panel de informes" }).click();
  await expect(page.getByRole("button", { name: "Expandir panel de informes e históricos" })).toBeVisible();
  await expect(page.locator(".reports-panel")).toBeHidden();
  const editorWidth2 = (await editor.boundingBox())!.width;
  expect(editorWidth2).toBeGreaterThan(editorWidth1 + 100);

  await page.getByRole("button", { name: "Expandir panel de informes e históricos" }).click();
  await expect(page.getByRole("heading", { name: "Reportes e históricos" })).toBeVisible();
  await page.getByRole("combobox", { name: "Informe", exact: true }).selectOption("R-ACT-03");
  await page.getByRole("button", { name: "Ocultar panel de informes" }).click();
  await expect(page.locator(".engineering-hub-reports")).toBeHidden();
  await page.locator(".engineering-toolbar").getByRole("button", { name: "Informes e históricos" }).click();
  await expect(page.getByRole("combobox", { name: "Informe", exact: true })).toHaveValue("R-ACT-03");

  await page.locator(".engineering-toolbar").getByRole("button", { name: "Proyectos", exact: true }).click();
  await expect(projectsPanel).toBeVisible();
  await page.locator(".engineering-toolbar").getByRole("button", { name: "Proyectos", exact: true }).click();
  await page.getByRole("button", { name: "Plegar panel de informes" }).click();
  await page.reload();
  await page.getByRole("button", { name: "Ingeniería", exact: true }).click();
  await expect(page.locator(".engineering-projects-panel")).toBeHidden();
  await expect(page.getByRole("button", { name: "Expandir panel de informes e históricos" })).toBeVisible();
  expect(await page.evaluate(() => localStorage.getItem("controlcore.panels.v1:engineering:technician"))).toContain('"right":"collapsed"');
  expect(errors).toEqual([]);
});
