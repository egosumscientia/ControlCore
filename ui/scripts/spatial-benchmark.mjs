/*
 * Benchmark focalizado de B39.1.
 * Requiere: npm run build && npm run preview -- --port 4173
 * Uso: node scripts/spatial-benchmark.mjs
 */
import { writeFile } from "node:fs/promises";
import { fileURLToPath } from "node:url";
import { chromium } from "@playwright/test";

const base = process.env.CONTROLCORE_SPATIAL_URL || "http://localhost:4173/spatial-demo.html";
const budgets = {
  S1: { render: 150, pan: 8, hit: 4, heap: 40 },
  S2: { render: 500, pan: 16, hit: 16, heap: 120 },
  S3: { render: 2000, pan: 33, hit: 50, heap: 400 },
};

function round(value) {
  return Number.isFinite(value) ? Number(value.toFixed(3)) : value;
}

const browser = await chromium.launch({
  headless: true,
  args: ["--enable-precise-memory-info"],
});
const report = { generated_at: new Date().toISOString(), base, variants: {}, passed: true };

for (const variant of ["S1", "S2", "S3"]) {
  const page = await browser.newPage({ viewport: { width: 1440, height: 900 } });
  const errors = [];
  page.on("pageerror", (error) => errors.push(String(error)));
  const started = Date.now();
  await page.goto(`${base}?bench=${variant}`, { waitUntil: "networkidle" });
  await page.waitForFunction(() => Boolean(window.__ccSpatialBench?.ready), null, { timeout: 30_000 });
  await page.waitForTimeout(800);
  const full = await page.evaluate(() => window.__ccSpatialBench.measureFull());
  const detail = await page.evaluate(() => window.__ccSpatialBench.measure());
  const budget = budgets[variant];
  const result = {
    load_ms: Date.now() - started,
    full_render_p95_ms: round(full.renderP95),
    detail_render_p95_ms: round(detail.renderP95),
    pan_p95_ms: round(detail.panP95),
    hit_p95_ms: round(detail.hitP95),
    heap_mb: round(detail.heapMB),
    rendered_nodes_full: full.stats?.renderedNodes ?? null,
    total_items: full.stats?.totalItems ?? null,
    lod: full.stats?.lod ?? null,
    aggregated: full.stats?.aggregated ?? null,
    errors,
    budgets: budget,
    passed:
      full.renderP95 <= budget.render &&
      detail.panP95 <= budget.pan &&
      detail.hitP95 <= budget.hit &&
      (detail.heapMB === null || detail.heapMB <= budget.heap) &&
      errors.length === 0,
  };
  report.variants[variant] = result;
  report.passed = report.passed && result.passed;
  await page.close();
}

await browser.close();
const target = process.env.CONTROLCORE_SPATIAL_REPORT
  ? fileURLToPath(new URL(process.env.CONTROLCORE_SPATIAL_REPORT, `file://${process.cwd()}/`))
  : fileURLToPath(new URL("../../docs/05-validacion/rendimiento-B39.1.json", import.meta.url));
await writeFile(target, `${JSON.stringify(report, null, 2)}\n`, "utf8");
console.log(JSON.stringify(report, null, 2));
if (!report.passed) process.exitCode = 1;
