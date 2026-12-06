# Validación B39.5 — Dinámica, simulación y control

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B39.5
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fase:** Fase VII — Estación espacial 2D
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B39.5 enlaza la estación con la telemetría, alarmas, protecciones, comandos, escenarios, ejes y arquitecturas virtuales existentes. Los valores viven fuera de la escena; los mandos pasan exclusivamente por la API y B16. Sin cambios en el núcleo C++20 ni en PostgreSQL. Sin actividades físicas.

## 2. Implementación

| Artefacto | Ruta | Función |
|---|---|---|
| Dinámica | `ui/src/spatial/dynamics.ts` | Adaptador de telemetría, frescura, alarmas, comandos, escenarios, ejes y arquitecturas |
| Estación | `ui/src/spatial/SpatialWorkspace.tsx` | Lecturas por equipo, alarmas, botones de mando y parcheo incremental |
| Integración | `ui/src/App.tsx` | `frameFromState` sobre el snapshot/WS existente, comandos por `api.command` y alarmas B18 |
| Pruebas | `__tests__/dynamics.test.ts` | 8 pruebas nuevas |

`SpatialTelemetryAdapter` descarta frames fuera de secuencia, conserva `valid/stale/invalid/unknown`, evalúa `stale_after_ms` y produce parches `status`, `dynamic_label` y `dynamic_state`. No escribe valores en `spatial/1`. `frameFromState` reutiliza el snapshot de la API sin inventar magnitudes.

## 3. Mandos y alarmas

- `buildCommandIntent` exige modo `operate`/`simulate`, rol autorizado, vínculo funcional y comando declarado; rechaza `edit` y `view`.
- `executeCommandIntent` usa la función inyectada (API existente), registra etapas solicitada/validada/aceptada/ejecutada/verificada y conserva el rechazo; no reintenta ni simula éxito.
- Las alarmas se muestran por origen funcional y no se reconocen ni resuelven desde la estación: el reconocimiento sigue en el panel B18/API.
- Las protecciones no se anulan, reinician ni borran desde la escena.

## 4. Escenarios, ejes y arquitecturas

- `ScenarioDefinition` incluye escena, revisión, digest, semilla, base de tiempo y parámetros; `createScenarioRun` produce un digest reproducible. `isReproducible` exige coincidencia de semilla, tiempo y escena.
- `representPlant` deriva ejes, enlaces mecánicos/de comunicación y arquitectura A/B/C desde los vínculos existentes; no crea lógica de control ni de plataforma.
- Los escenarios B12/B21 y las plataformas B19/B33–B38 se referencian, no se duplican.

## 5. Pruebas ejecutadas

- `npm test`: **57 pruebas superadas, 0 fallos** (8 nuevas de B39.5; 49 previas).
- Telemetría: ingesta, rechazo de secuencia, valor desconocido sin cero, frescura, invalidez y alarma.
- Inmutabilidad: el documento conserva su digest y no contiene valores.
- Mandos: rechazo en `edit`, `view` y sin rol; comando no declarado; aceptación, rechazo de API y fallo de comunicación sin éxito simulado.
- Escenarios: mismo digest con misma semilla; diferencia con otra semilla.
- Ejes/arquitectura: ejes, enlaces y controladores presentes.
- Presupuesto: 1.000 bindings parcheados en p95 < 16 ms (jsdom).
- `npx tsc -b` y `npx vite build`: superados.

## 6. Límites

- No se ejecutan protocolos, algoritmos de control ni simulación física; la estación solo representa y enlaza.
- La telemetría de demostración usa el snapshot del equipo virtual; no representa una medición física.
- Las arquitecturas y ejes se derivan de bindings; una clasificación ambigua se marca `unknown`.

## 7. Conclusión

B39.5 **satisface sus criterios técnicos**: telemetría con frescura, alarmas visibles, comandos por API, escenarios reproducibles y representación de ejes/arquitecturas verificados. Queda **pendiente de aceptación formal**.

## 8. Historial

- **1.0 — 2026-12-06 — B39.5:** adaptador de telemetría, comandos, escenarios y representación de ejes/arquitecturas; 8 pruebas nuevas (57 en total).

---

**ControlCore — makeAutomatic**
**Validación B39.5 — v1.0**
