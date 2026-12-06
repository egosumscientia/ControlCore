import { useEffect, useMemo, useRef, useState } from "react";
import { ControlCoreSpatial2D } from "../ControlCoreSpatial2D";
import { createDemoDocument, demoCatalog } from "./scenes";
import type {
  ControlCoreSpatial2DHandle,
  SceneDiagnostic,
  SpatialLayer,
  SpatialSelection,
} from "../types";
import "./demo.css";

type Variant = "small" | "S1" | "S2" | "S3";

const VARIANTS: Record<Variant, { equipment: number; routes: number; levels: number; label: string }> = {
  small: { equipment: 48, routes: 36, levels: 2, label: "Demostración" },
  S1: { equipment: 250, routes: 500, levels: 2, label: "S1 — 250 equipos / 500 rutas" },
  S2: { equipment: 1000, routes: 2000, levels: 3, label: "S2 — 1.000 equipos / 2.000 rutas" },
  S3: { equipment: 5000, routes: 10000, levels: 10, label: "S3 — 5.000 equipos / 10.000 rutas" },
};

function initialVariant(): Variant {
  const value = new URLSearchParams(window.location.search).get("bench");
  return value === "S1" || value === "S2" || value === "S3" ? value : "small";
}

function percentile(values: number[], p: number): number {
  if (!values.length) return 0;
  const sorted = [...values].sort((a, b) => a - b);
  return sorted[Math.min(sorted.length - 1, Math.floor((sorted.length - 1) * p))];
}

export function SpatialDemo() {
  const [variant, setVariant] = useState<Variant>(initialVariant);
  const [mode, setMode] = useState<"view" | "edit">("view");
  const [selection, setSelection] = useState<SpatialSelection | null>(null);
  const [diagnostics, setDiagnostics] = useState<SceneDiagnostic[]>([]);
  const [stats, setStats] = useState<Record<string, unknown>>({});
  const [layers, setLayers] = useState<SpatialLayer[]>([]);
  const viewerRef = useRef<ControlCoreSpatial2DHandle>(null);

  const document = useMemo(() => {
    const config = VARIANTS[variant];
    return createDemoDocument(config);
  }, [variant]);

  useEffect(() => {
    setLayers(document.layers);
    setDiagnostics([]);
  }, [document]);

  useEffect(() => {
    const timer = window.setTimeout(() => {
      viewerRef.current?.fitArea("area:1A");
      setStats(viewerRef.current?.getStats() || {});
    }, 0);
    return () => window.clearTimeout(timer);
  }, [document]);

  useEffect(() => {
    const globalWindow = window as typeof window & {
      __ccSpatialBench?: {
        ready: boolean;
        variant: Variant;
        getStats: () => Record<string, unknown>;
        fitAll: () => void;
        measureFull: () => Record<string, unknown>;
        measure: () => Record<string, unknown>;
      };
    };
    globalWindow.__ccSpatialBench = {
      ready: true,
      variant,
      getStats: () => viewerRef.current?.getStats() || {},
      fitAll: () => viewerRef.current?.fit(),
      measureFull: () => {
        const handle = viewerRef.current;
        if (!handle) return { ready: false };
        handle.fit();
        const renderMs: number[] = [];
        for (let index = 0; index < 5; index += 1) {
          const start = performance.now();
          handle.renderNow();
          renderMs.push(performance.now() - start);
        }
        const memory = (performance as Performance & { memory?: { usedJSHeapSize: number } }).memory;
        return {
          ready: true,
          stats: handle.getStats(),
          renderMs,
          renderP95: percentile(renderMs, 0.95),
          heapMB: memory ? memory.usedJSHeapSize / (1024 * 1024) : null,
        };
      },
      measure: () => {
        const handle = viewerRef.current;
        if (!handle) return { ready: false };
        const renderMs: number[] = [];
        const panMs: number[] = [];
        const hitMs: number[] = [];
        for (let index = 0; index < 5; index += 1) {
          const start = performance.now();
          handle.renderNow();
          renderMs.push(performance.now() - start);
        }
        for (let index = 0; index < 30; index += 1) {
          const start = performance.now();
          handle.panBy(index % 2 === 0 ? 8 : -8, index % 3 === 0 ? 5 : -5);
          panMs.push(performance.now() - start);
        }
        const centerX = document.frames[0]?.origin_mm.x || 0;
        const centerY = document.frames[0]?.origin_mm.y || 0;
        for (let index = 0; index < 100; index += 1) {
          const start = performance.now();
          handle.hitTestWorld(centerX + (index % 20) * 250, centerY + Math.floor(index / 20) * 250);
          hitMs.push(performance.now() - start);
        }
        const memory = (performance as Performance & { memory?: { usedJSHeapSize: number } }).memory;
        return {
          ready: true,
          variant,
          stats: handle.getStats(),
          renderMs,
          panMs,
          hitMs,
          renderP95: percentile(renderMs, 0.95),
          panP95: percentile(panMs, 0.95),
          hitP95: percentile(hitMs, 0.95),
          heapMB: memory ? memory.usedJSHeapSize / (1024 * 1024) : null,
        };
      },
    };
    return () => {
      delete globalWindow.__ccSpatialBench;
    };
  }, [variant, document]);

  const toggleLayer = (layer: SpatialLayer) => {
    const next = !layer.visible;
    viewerRef.current?.setLayerVisibility(layer.layer_id, next);
    setLayers((current) => current.map((entry) => entry.layer_id === layer.layer_id ? { ...entry, visible: next } : entry));
  };

  return (
    <main className="cc-demo">
      <header className="cc-demo__header">
        <div>
          <p className="cc-demo__eyebrow">ControlCore · Fase VII · B39.1</p>
          <h1>Estación espacial 2D</h1>
          <p className="cc-demo__subtitle">
            Demostrador aislado: sin API, PostgreSQL ni núcleo C++20. Escena de contrato en milímetros y modelo y-arriba.
          </p>
        </div>
        <dl className="cc-demo__metrics">
          <div><dt>Equipos</dt><dd>{document.placements.length}</dd></div>
          <div><dt>Rutas</dt><dd>{document.routes.length}</dd></div>
          <div><dt>Nodos</dt><dd>{String(stats.renderedNodes ?? "—")}</dd></div>
          <div><dt>LOD</dt><dd>{String(stats.lod ?? "—")}</dd></div>
        </dl>
      </header>

      <section className="cc-demo__toolbar" aria-label="Controles de la estación">
        <label>
          Escena
          <select value={variant} onChange={(event) => setVariant(event.target.value as Variant)}>
            {Object.entries(VARIANTS).map(([key, value]) => <option key={key} value={key}>{value.label}</option>)}
          </select>
        </label>
        <button type="button" onClick={() => viewerRef.current?.fit()}>Ajustar</button>
        <button type="button" onClick={() => viewerRef.current?.zoomIn()}>Acercar</button>
        <button type="button" onClick={() => viewerRef.current?.zoomOut()}>Alejar</button>
        <button type="button" aria-pressed={mode === "edit"} onClick={() => setMode(mode === "edit" ? "view" : "edit")}>
          {mode === "edit" ? "Salir de edición" : "Editar plano"}
        </button>
        <button type="button" onClick={() => setStats(viewerRef.current?.getStats() || {})}>Actualizar métricas</button>
      </section>

      <section className="cc-demo__body">
        <div className="cc-demo__viewer">
          <ControlCoreSpatial2D
            ref={viewerRef}
            document={document}
            catalog={demoCatalog}
            mode={mode}
            height="100%"
            onSelectionChange={setSelection}
            onDiagnostic={(entry) => setDiagnostics((current) => [...current.slice(-9), entry])}
          />
        </div>
        <aside className="cc-demo__aside">
          <section>
            <h2>Capas</h2>
            <ul className="cc-demo__layers">
              {layers.map((layer) => (
                <li key={layer.layer_id}>
                  <label>
                    <input type="checkbox" checked={layer.visible} onChange={() => toggleLayer(layer)} />
                    {layer.name}
                  </label>
                </li>
              ))}
            </ul>
          </section>
          <section>
            <h2>Selección</h2>
            {selection ? (
              <dl className="cc-demo__selection">
                <div><dt>Tipo</dt><dd>{selection.kind}</dd></div>
                <div><dt>ID</dt><dd>{selection.id}</dd></div>
                <div><dt>Etiqueta</dt><dd>{selection.label}</dd></div>
              </dl>
            ) : <p className="cc-demo__muted">Sin selección.</p>}
          </section>
          <section>
            <h2>Diagnóstico</h2>
            {diagnostics.length ? (
              <ul className="cc-demo__diagnostics">
                {diagnostics.map((entry, index) => (
                  <li key={`${entry.code}-${index}`} data-severity={entry.severity}>{entry.code}: {entry.message}</li>
                ))}
              </ul>
            ) : <p className="cc-demo__muted">Sin diagnósticos.</p>}
          </section>
          <section>
            <h2>Rendimiento</h2>
            <dl className="cc-demo__selection">
              <div><dt>Nodos</dt><dd>{String(stats.renderedNodes ?? "—")}</dd></div>
              <div><dt>Último render</dt><dd>{typeof stats.lastRenderMs === "number" ? `${stats.lastRenderMs.toFixed(1)} ms` : "—"}</dd></div>
              <div><dt>Agregado</dt><dd>{stats.aggregated ? "sí" : "no"}</dd></div>
            </dl>
          </section>
        </aside>
      </section>
    </main>
  );
}
