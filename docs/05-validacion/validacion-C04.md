# Validación C04 — Integración definitiva de informes

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06

## 1. Catálogo general

- `R-ESP-01` dejó de estar oculto; el catálogo general tiene 18 familias y
  8 plantillas.
- Se preservan las 16 familias y los 25 tipos anteriores de B40.
- La plantilla `espacial` está disponible en la interfaz de reportes.

## 2. Evidencia desde ejecuciones persistidas

`service.report_preview` detecta R-ESP-01 y genera el documento desde la escena
espacial. Las series, estados y eventos se obtienen de la última ejecución
`simulation_run` y de las ejecuciones de puesta en marcha de B46 asociadas al
proyecto. No se aceptan valores arbitrarios.

## 3. Plano fiel

`_plan_figure` construye primitivas vectoriales de los símbolos del catálogo:
rectángulos, círculos, líneas, polígonos, polilíneas y rutas `path` muestreadas.
Aplica anclaje, rotación, huella, conexiones por dominio y anillo de estado.
`_plan_drawing` dibuja esas primitivas en el PDF con ReportLab.

## 4. CSV y PDF

- CSV: datos tabulares de métricas, series, tablas y componentes; sin SVG.
- PDF: plano vectorial, series de movimiento y tablas.
- Vista previa, archivo y exportación usan el mismo documento canónico y hash.
- `test_b47_report.py` sustituye la condición tautológica por comprobaciones de
  contenido efectivas.

## 5. Integración en ingeniería

Los informes de ingeniería incorporan la sección `spatial-evidence` con el plano,
inventario y conexiones, reutilizando el mismo generador B40.

## 6. Pruebas

- `test_b47_report.py`: 4/4.
- `test_reports.py` y `test_exports.py`: sin regresiones.
- `test_portfolio_api.py`: integración genérica, archivo y PDF.
- `test_portfolio_fidelity.py`: sección espacial en expediente de ingeniería.
