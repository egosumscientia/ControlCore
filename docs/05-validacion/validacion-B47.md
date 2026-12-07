# Validación — Fase X (B47)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06
**Línea base:** `afae868d097056a2734cd01cd5b1e4f6273e949e`

---

## 1. Pruebas ejecutadas

### 1.1. UI (Vitest)

| Archivo | Contenido | Resultado |
|---|---|---|
| `catalog-b47.test.ts` | 66 símbolos intactos, 32 componentes, 8 grupos, puertos y partes | 4/4 |
| `physical-bindings.test.ts` | unidades, propiedades, partes, ausencia de datos, límites | 5/5 |
| `animation.test.ts` | rotación directa/integrada, replay, flujo, inmutabilidad, reproducción | 8/8 |
| `composition.test.ts` | relaciones, compatibilidad, unidades, ciclos, modelo explícito | 5/5 |
| `editor-b47.test.ts` | inserción, dimensionamiento, conexión, vinculaciones, referencias | 5/5 |
| `workspace-b47.test.tsx` | biblioteca, búsqueda, inserción, modos | 3/3 |
| `projects-b47.test.ts` | ocho proyectos, digests, referencias analíticas, aislamiento | 3/3 |
| `performance-b47.test.ts` | escena S1, animación, memoria, 1.000 vínculos | 2/2 |
| `performance-render-b47.test.tsx` | 250 equipos, 60 parches visuales, fps | 1/1 |

Total espacial: **17 archivos, 88 pruebas**. Se ejecutaron además las pruebas
espaciales preexistentes de B39 (geometría, escena, editor, dinámica y
componente), todas superadas.

### 1.2. API y persistencia (pytest)

| Archivo | Contenido | Resultado |
|---|---|---|
| `test_b47_contract.py` | contrato aditivo, unidades, partes, relaciones, ciclos, rechazo | 5/5 |
| `test_b47_persistence.py` | round-trip, revisiones, recuperación, aislamiento | 2/2 en memoria |
| `test_b47_persistence.py` con PostgreSQL aislado | 8 proyectos, revisión 2, recuperación, limpieza | 3/3 |
| `test_b47_report.py` | familia R-ESP-01, seis secciones, figura, CSV/PDF, determinismo, endpoint | 4/4 |
| `test_sequence_l2.py` | runtime SFC L2 y ciclo de control sin cambios | 4/4 |

Script reproducible: `api/run_b47_postgres_test.sh` (PostgreSQL 18.7 temporal).

## 2. Referencias analíticas

| Proyecto | Referencia | Tolerancia observada |
|---|---|---|
| P1 bombeo | θ = 6·n·t | < 1×10⁻³ ° |
| P2 transportadora | x = v·t; θ = x/r | < 1×10⁻³ mm/° |
| P3 ventilación | θ = 6·n·t; compuerta 45° | < 1×10⁻³ ° |
| P4 elevación | L = 2π·r·n/60·t | < 1×10⁻³ mm |
| P5 aire comprimido | θ = 6·n·t; presión directa | < 1×10⁻³ |
| P6 bobinadora | θ = (2v/k)·ln(d/d0) | < 1×10⁻³ ° |
| P7 posicionamiento | x = θ/360·paso | < 1×10⁻³ mm |
| P8 multieje | x = vx·t; y = vy·t | < 1×10⁻³ mm |

## 3. Rendimiento

Medición en host (Node/Vitest/jsdom) y PostgreSQL aislado. Detalle en
`rendimiento-B47.json`.

- Escena S1 (250 equipos/500 rutas): p95 **4,03 ms**.
- Frame de animación: p95 **0,31 ms**, p99 **0,6 ms**.
- Parche visual de 250 equipos: p95 **5,3 ms aislado**, 189 fps; bajo carga
  paralela 21,77 ms, 46 fps. Objetivo ≥ 30 fps: **cumple**.
- Telemetría de 1.000 vínculos: p95 **3,64 ms** aislado; **30,36 ms** bajo carga
  paralela, por debajo del período de 20 Hz (50 ms); 0 descartes.
- Documento S1: **407.644 bytes**.

El núcleo C++20 y el runtime SFC no se modificaron; el ciclo de control de 1 ms
se preserva por ausencia de cambios y por las pruebas focalizadas existentes.

## 4. Persistencia y aislamiento

- Ocho documentos `industrial:<proyecto>` creados, guardados y recuperados.
- Revisión 1 inmutable y revisión 2 recuperable.
- Campos `bindings.visual` y `relations` conservados en JSONB y digest.
- Limpieza de la base temporal tras la prueba; sin datos publicados.

## 5. Informes B40 ampliados

- Familia `R-ESP-01` con tipo `spatial_evidence`.
- Secciones: plano, inventario, dimensiones y vinculaciones, movimiento y
  sincronización, estados y evidencias, trazabilidad.
- Figura 2D vectorial en el documento y dibujada en el PDF; el CSV conserva solo
  datos tabulares.
- Las 16 familias y los 25 tipos anteriores de B40 permanecen disponibles y
  sin cambios. `R-ESP-01` se registra de forma aditiva y se genera por el
  endpoint espacial dedicado; el catálogo operativo general conserva sus 17
  entradas y 7 plantillas.
- Vista previa, documento persistido y exportaciones usan el mismo sobre
  canónico y el mismo `content_hash`.

## 6. Limitaciones

- Validación virtual; no física, eléctrica, mecánica, térmica ni normativa.
- jsdom no sustituye una medición de navegador físico; la frecuencia se midió
  con el renderizador adaptado y se declara como evidencia de host.
- B47 no declara PL/SIL, conformidad ni aptitud industrial.

---

**ControlCore — makeAutomatic**
**Validación B47 — v1.0 — 2026-12-06**
