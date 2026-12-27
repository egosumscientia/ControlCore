import { expect, test } from "@playwright/test";
import { uiLogin } from "./helpers";

test("CSP is enforced in the browser and does not break the UI", async ({
  page,
  request,
}) => {
  await page.addInitScript(() => {
    (window as any).__cspViolations = [];
    document.addEventListener("securitypolicyviolation", (event) => {
      (window as any).__cspViolations.push({
        directive: event.violatedDirective,
        blocked: event.blockedURI,
      });
    });
  });

  await uiLogin(page, "operator");
  await expect(page.getByRole("button", { name: "Centro de operación" })).toBeVisible();

  const injected = await page.evaluate(() => {
    const script = document.createElement("script");
    script.textContent = "window.__inlineExecuted = true;";
    document.body.appendChild(script);
    return Boolean((window as any).__inlineExecuted);
  });
  expect(injected).toBe(false);

  const violations = await page.evaluate(
    () => (window as any).__cspViolations as Array<{ directive: string }>,
  );
  expect(violations.some((item) => item.directive.includes("script-src"))).toBe(
    true,
  );

  const health = await request.get("/api/v1/health");
  const policy = health.headers()["content-security-policy"];
  expect(policy).toContain("connect-src 'self'");
  expect(policy).not.toContain("connect-src 'self' ws:");
  expect(policy).toContain("frame-ancestors 'none'");
});
