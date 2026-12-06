# Validación B39.7 — Validación integral

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B39.7 y cierre técnico de la Fase VII
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fase:** Fase VII — Estación espacial 2D
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B39.7 valida la estación integrada, los 26 requisitos derivados, los presupuestos S1/S2/S3, los escenarios, la seguridad de comandos, la persistencia, la interoperabilidad y la autonomía tecnológica. No repite las pruebas ya acreditadas de B1–B38 salvo la regresión de UI, API y Playwright. Sin actividades físicas ni declaraciones de seguridad, PL/SIL o aptitud industrial.

## 2. Matriz REQ-B39-001–026

| ID | Evidencia | Estado |
|---|---|---|
| 001 | `ControlCoreSpatial2D`, `SpatialWorkspace`, App «Estación 2D»; B39.1/B39.3 | Cumple |
| 002 | Arquitectura §5; `validation.ts`, `connectivity.ts`; pruebas de invariantes | Cumple |
| 003 | Validadores `spatial/1`, `scene/1`, `symbols/1`; bundle `/1`; rechazo de versión | Cumple |
| 004 | `scene-builder.ts` `toRenderScene`; prueba de inversión única | Cumple |
| 005 | `validation.ts` marcos, ciclos, profundidad; prueba 9 niveles | Cumple |
| 006 | `generation.ts`; pruebas de digest, no colocados y conexiones omitidas | Cumple |
| 007 | Núcleo B39.1: paneo, zoom, ajuste, atajos; componente | Cumple |
| 008 | Núcleo B39.3: múltiple, marquesina; prueba de selección múltiple | Cumple |
| 009 | `editor.ts` movimiento, rotación, alineación, distribución, snapping | Cumple |
| 010 | `DocumentHistory` 100 pasos y gesto agrupado; prueba 105 commits | Cumple |
| 011 | Capas, visibilidad, bloqueo, orden y opacidad; `SpatialWorkspace` | Cumple |
| 012 | LOD 0–3 del núcleo; anillo de estado y alarmas no suprimidas | Cumple |
| 013 | Catálogo 66 entradas, 7 familias, 16 variantes; `catalogCoverage` | Cumple |
| 014 | `connectivity.ts` tres dominios y contención; pruebas | Cumple |
| 015 | Ninguna operación geométrica altera bindings ni referencias; pruebas | Cumple |
| 016 | `dynamics.ts` frescura y estados; valores fuera de la escena | Cumple |
| 017 | Alarmas/protecciones visibles; sin anulación desde la estación | Cumple |
| 018 | `buildCommandIntent`/`executeCommandIntent`; rechazo en `edit`, `view`, sin rol | Cumple |
| 019 | `ScenarioDefinition`, semilla, tiempo y digest; pruebas | Cumple |
| 020 | `representPlant` ejes y arquitectura A/B/C; pruebas | Cumple |
| 021 | PostgreSQL `spatial_revision`, `spatial_audit`; prueba real | Cumple |
| 022 | `FOR UPDATE` y 409; pruebas en memoria y PostgreSQL | Cumple |
| 023 | Bundles atómicos, SHA-256, rechazo de rutas/checksums; pruebas | Cumple |
| 024 | Presupuestos S1/S2/S3 y pruebas de accesibilidad/teclado | Cumple |
| 025 | Reutilización R-* y ausencia de dependencias entre productos | Cumple |
| 026 | Documentación y UI sin declaración de seguridad/PL/SIL | Cumple |

## 3. Rendimiento integrado

Informe: `docs/05-validacion/rendimiento-B39.7.json` (Chromium headless, 1440×900, 5 ejecuciones, p95).

| Escena | Render p95 | Pan p95 | Hit p95 | Heap | Nodos | Presupuesto |
|---|---:|---:|---:|---:|---:|---|
| S1 | 3,9 ms | 1,6 ms | 0,1 ms | 9,5 MB | 258 | ≤150/8/4/40 |
| S2 | 5,4 ms | 3,5 ms | 0,1 ms | 17,1 MB | 731 | ≤500/16/16/120 |
| S3 | 5,3 ms | 4,0 ms | 0,2 ms | 27,2 MB | 1.006 | ≤2.000/33/50/400 |

Los nodos simultáneos quedan por debajo de los límites de 2.000/4.000/6.000. La virtualización mantiene S3 con 1.006 nodos para 12.896 elementos. Son mediciones de software, no de hardware industrial.

## 4. Seguridad

- XSS: las primitivas permitidas excluyen `foreignObject`, `script`, `href` y `url()`; prueba de rechazo.
- Bundle malicioso: rutas absolutas, `..`, enlaces simbólicos, duplicados, límites y checksums rechazados; prueba de path traversal.
- Permisos: operador no crea/guarda/importa; técnico sí; administrador conserva B18.
- Replay/sobrescritura: cada importación crea una revisión nueva; nunca sobrescribe; 409 en conflicto.
- Comandos: solo API/B16, con rol, modo y comando declarado; el rechazo se conserva.
- La estación no accede al núcleo C++ ni a PostgreSQL; solo la API persiste.

## 5. Regresión ejecutada

- UI: **58 pruebas, 0 fallos** (10 archivos); `tsc -b` y `vite build` superados.
- API: **21 pruebas superadas, 3 omitidas** sin PostgreSQL; **1 prueba PostgreSQL espacial** superada con `CONTROLCORE_PG_URI=postgresql:///postgres`; las pruebas PostgreSQL preexistentes B17/B18/B21 se ejecutaron por separado con resultado favorable.
- Playwright con API y PostgreSQL: **6 pruebas, 0 fallos**, incluida la estación 2D integrada.
- Escenarios cubiertos: nominal, falla, pérdida de comunicación, protección, recuperación, persistencia y carga S3.

## 6. Límites y pendientes

- B39.7 y la Fase VII quedan **completadas técnicamente, pendientes de aceptación formal** del responsable.
- No se declara seguridad funcional, PL/SIL, conformidad normativa ni aptitud para uso industrial.
- No se ejecutaron pruebas físicas, EMC, térmicas ni de hardware real.
- Las pruebas PostgreSQL completas requieren una base aislada; la ejecución conjunta con una base compartida puede interferir con el estado de B17/B18.
- Persisten riesgos de rendimiento en escenas CAD completas, duplicación de topología por operaciones externas y bundles no firmados.

## 7. Conclusión

La estación espacial 2D de ControlCore queda **completada técnicamente en alcance software y virtual**: 26 requisitos con evidencia, presupuestos S1/S2/S3 superados, seguridad de comandos y bundles verificada, persistencia PostgreSQL y regresión UI/API/Playwright favorable. Queda **pendiente de aceptación formal**; no se inicia ningún desarrollo posterior a B39.7.

## 8. Historial

- **1.0 — 2026-12-06 — B39.7:** matriz de 26 requisitos, rendimiento S1/S2/S3, seguridad, regresión y cierre técnico de la Fase VII.

---

**ControlCore — makeAutomatic**
**Validación B39.7 — v1.0**
