# Validación B39.3 — Estación gráfica y editor

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B39.3
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fase:** Fase VII — Estación espacial 2D
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B39.3 integra la estación en la aplicación principal y completa el editor sobre el núcleo adaptado: selección múltiple, marquesina, rotación, alineación, distribución, snapping, edición de rutas, capas, deshacer/rehacer y rechazo de capas bloqueadas. Conserva movimiento, redimensionado y actualización incremental. Sin cambios en API, PostgreSQL, núcleo C++20 ni repositorios de origen. Sin actividades físicas.

## 2. Implementación

| Artefacto | Ruta | Función |
|---|---|---|
| Núcleo adaptado | `ui/src/spatial/vendor/core/component.js`, `renderer.js`, `styles.css` | Selección múltiple, marquesina, paneo con botón central/espacio, modificadores |
| Modelo de edición | `ui/src/spatial/editor.ts` | Mover, rotar, redimensionar, alinear, distribuir, duplicar, eliminar, renombrar, rutas, capas, grupos |
| Historial | `editor.ts` | 100 pasos, agrupación de gesto, estimación de memoria |
| Estación | `ui/src/spatial/SpatialWorkspace.tsx` | Barra de herramientas, propiedades, rutas, capas, atajos y accesibilidad |
| Integración | `ui/src/App.tsx` | Pestaña «Estación 2D», modos por rol y documento de demostración |
| Pruebas | `__tests__/editor.test.ts`, `component.test.tsx` | 10 pruebas nuevas |

Snapping a rejilla de 1/10/100 mm y ángulo de 15°; `Ctrl/Meta+clic` alterna selección; `Shift+clic` añade; marquesina en vacío; `Ctrl+Z`/`Ctrl+Shift+Z`; `Supr`; `R`; `Ctrl+D`. En modo `edit` los mandos están deshabilitados.

## 3. Invariantes verificadas

- Mover y rotar no modifican `functional_id`, `connection_ref`, bindings ni parámetros.
- Duplicar crea una colocación sin vínculo funcional: no inventa topología.
- Eliminar retira rutas y vínculos dependientes sin dejar huérfanos.
- Editar una capa bloqueada se rechaza con `SPATIAL_LAYER_LOCKED`.
- `rebind` es explícito, valida dominio/tipo de puerto y queda como cambio auditables.
- Una ruta conserva al menos dos puntos y no permite borrar sus extremos.

## 4. Pruebas ejecutadas

- `npm test`: **45 pruebas superadas, 0 fallos** (10 nuevas de B39.3; 35 previas).
- Edición: movimiento con rejilla, rotación, redimensionado, alineación, distribución, duplicación, eliminación, renombrado, puntos de ruta y rebind válido/inválido.
- Historial: 105 commits limitados a 100, deshacer/rehacer y gesto agrupado.
- Componente: selección múltiple con dos elementos, reflejo DOM y reducción a uno.
- `npx tsc -b` y `npx vite build`: superados.
- Integración: pestaña «Estación 2D» visible para rol operador; modos de edición restringidos a técnico/administrador.

## 5. Accesibilidad y límites

- Teclado: navegación espacial existente, `Tab`, `Enter`, `Escape`, atajos de edición; marquesina y selección múltiple anunciadas por la región ARIA del núcleo.
- Contraste, `forced-colors` y movimiento reducido conservados del núcleo adaptado.
- El editor no implementa selección por rango con `Shift` mediante teclado; usa `Ctrl/Meta` y marquesina.
- La rotación libre se expone por campo numérico y pasos de 90°/15°; no hay tirador de rotación.
- La edición no publica ni persiste: el host decide; B39.6 añade persistencia.

## 6. Conclusión

B39.3 **satisface sus criterios técnicos**: editor integrado, operaciones completas, historial de 100 pasos, snapping, edición de rutas y accesibilidad verificados. Queda **pendiente de aceptación formal**.

## 7. Historial

- **1.0 — 2026-12-06 — B39.3:** editor integrado, selección múltiple, marquesina, snapping, rutas, capas y deshacer/rehacer; 10 pruebas nuevas (45 en total).

---

**ControlCore — makeAutomatic**
**Validación B39.3 — v1.0**
