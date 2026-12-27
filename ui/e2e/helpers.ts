import { expect, type APIRequestContext, type Page } from "@playwright/test";

export const credentials = {
  admin: { username: "admin", password: "admin-local" },
  technician: { username: "technician", password: "technician-local" },
  operator: { username: "operator", password: "operator-local" },
};

export async function apiLogin(
  request: APIRequestContext,
  username: string,
): Promise<string> {
  const response = await request.post("/api/v1/auth/login", {
    data: {
      username,
      password: `${username}-local`,
    },
  });
  expect(response.ok()).toBeTruthy();
  return (await response.json()).token as string;
}

export async function ensureReady(
  request: APIRequestContext,
  operatorToken: string,
  adminToken: string,
): Promise<void> {
  await request.post("/api/v1/lab/clear-faults", {
    headers: { Authorization: `Bearer ${adminToken}` },
  });
  const headers = { Authorization: `Bearer ${operatorToken}` };
  for (let attempt = 0; attempt < 40; attempt += 1) {
    const response = await request.get("/api/v1/state", { headers });
    expect(response.ok()).toBeTruthy();
    const state = await response.json();
    if (state.state === "READY" || state.state === "DISABLED") {
      if (state.state === "READY") return;
    } else if (state.state === "FAULT" || state.state === "RECOVERY") {
      await request.post("/api/v1/commands", {
        headers,
        data: { type: "reset", reference_rpm: 0 },
      });
    } else {
      await request.post("/api/v1/commands", {
        headers,
        data: { type: "stop", reference_rpm: 0 },
      });
    }
    await new Promise((resolve) => setTimeout(resolve, 200));
  }
  throw new Error("bench did not reach READY");
}

export async function ensurePortfolioInstalled(page: Page): Promise<void> {
  await page.getByRole("button", { name: "Portafolio industrial", exact: true }).click();
  await expect(
    page.getByRole("heading", { name: "Portafolio industrial permanente" }),
  ).toBeVisible();
  // Install is idempotent and preserves existing projects. Tests must not
  // depend on another spec having installed the library first.
  await page.getByRole("button", { name: "Instalar / reparar biblioteca" }).click();
  await expect(page.getByText(/Biblioteca instalada/)).toBeVisible({
    timeout: 120_000,
  });
  await expect(page.locator(".portfolio-card")).toHaveCount(8);
  await expect(page.getByText("instalado", { exact: true })).toHaveCount(8, {
    timeout: 30_000,
  });
}

export async function uiLogin(page: Page, username: string): Promise<void> {
  await page.goto("/");
  await page.getByLabel("Usuario").fill(username);
  await page.getByLabel("Contraseña").fill(`${username}-local`);
  await page.getByRole("button", { name: "Entrar" }).click();
  await expect(page.getByRole("button", { name: "Centro de operación", exact: true })).toBeVisible();
}

export async function expectState(page: Page, state: string): Promise<void> {
  await expect(page.getByText(state, { exact: true }).first()).toBeVisible();
}
