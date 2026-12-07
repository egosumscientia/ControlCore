import { createRef } from "react";
import { render, waitFor } from "@testing-library/react";
import { describe, expect, it } from "vitest";
import { ControlCoreSpatial2D } from "../ControlCoreSpatial2D";
import { INDUSTRIAL_CATALOG } from "../catalog";
import { createDemoDocument } from "../demo/scenes";
import type { ControlCoreSpatial2DHandle } from "../types";

function p95(values: number[]): number {
  const sorted = [...values].sort((left, right) => left - right);
  return sorted[Math.min(sorted.length - 1, Math.floor(sorted.length * 0.95))];
}

describe("B47.6 frecuencia gráfica", () => {
  it("aplica 60 parches visuales a 250 equipos y mide p95", async () => {
    const document = createDemoDocument({ equipment: 250, routes: 500, levels: 3 });
    const ref = createRef<ControlCoreSpatial2DHandle>();
    render(<ControlCoreSpatial2D ref={ref} document={document} catalog={INDUSTRIAL_CATALOG} height={800} />);
    await waitFor(() => expect(window.document.querySelector(".cc-spatial-svg")).not.toBeNull());
    const ids = document.placements.map((placement) => placement.placement_id);
    const times: number[] = [];
    for (let frame = 0; frame < 60; frame += 1) {
      const patches = ids.map((id, index) => ({ id, patch: { visual: { rotation_deg: (frame + index) * 6 } } }));
      const start = performance.now();
      ref.current?.applyPatches(patches);
      times.push(performance.now() - start);
    }
    const measured = p95(times);
    const result = {
      items: ids.length,
      frames: times.length,
      patch_p95_ms: Number(measured.toFixed(2)),
      effective_fps: Math.round(1000 / measured),
    };
    console.log("B47_FPS", JSON.stringify(result));
    expect(result.effective_fps).toBeGreaterThanOrEqual(30);
    expect(measured).toBeLessThanOrEqual(33);
  });
});
