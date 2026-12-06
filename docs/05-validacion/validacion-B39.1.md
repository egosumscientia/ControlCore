# Validación B39.1 — Componente gráfico autónomo

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de implementación y validación de B39.1
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fase:** Fase VII — Estación espacial 2D
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B39.1 incorpora y adapta el núcleo gráfico propio de makeAutomatic, implementa `ControlCoreSpatial2D` en React/TypeScript y proporciona un demostrador aislado con escenas representativas. **No modifica la API, PostgreSQL, el núcleo C++20 ni los repositorios de origen. No realiza actividades físicas.**

La validación cubre procedencia, equivalencia funcional del núcleo puro, caracterización del componente, compilación frontend, accesibilidad básica y presupuestos de rendimiento S1/S2.

## 2. Procedencia e integridad

- Titular: makeAutomatic; módulos de origen sin avisos de terceros; reutilización selectiva autorizada el 2026-12-05.
- Origen y checksums de los seis archivos: `DEC-B39-001` §5.
- Correspondencia de archivos y tratamiento: `ui/src/spatial/vendor/PROVENANCE.md`.
- Checksums de los archivos adaptados: `ui/src/spatial/vendor/SHA256SUMS`.
- No se usa submódulo, paquete remoto, `import` entre repositorios ni acceso de red. La copia es local y se renombra al espacio de ControlCore.

## 3. Reutilización efectiva

| Categoría | Líneas | Detalle |
|---|---:|---|
| Reutilizado sin cambio de lógica | 249 | R-GEO-01: geometría afín, cajas, intersección, contención y distancias |
| Adaptado | 2.598 | R-RENDER-01 (1.373), R-COMP-01 (729), R-CSS-01 (299), R-SCENE-01 (147), motor R-SYM-01 (~50) |
| Nuevo | 2.273 | Constructor/validador de escena, tipos, envoltura React, demostrador, pruebas, benchmark y catálogo de 57 símbolos |
| **Total** | **5.120** | Sin doble contabilización; R-PATCH-01 está incluido en R-RENDER/R-COMP |

El validador y el constructor de escena del origen (~750 líneas) no se reutilizaron: su esquema de documento es incompatible con `controlcore.spatial/1`. Se conservaron las funciones puras de matrices, firmas, diferencias, LOD y agregados, y se implementó un constructor propio. El catálogo de símbolos se reemplazó por uno industrial de demostración; B39.2 ampliará la cobertura a ≥ 66 equipos.

## 4. Implementación

| Artefacto | Ruta |
|---|---|
| Núcleo adaptado | `ui/src/spatial/vendor/core/` |
| Geometría | `geometry.js` |
| Escena reutilizada | `scene-core.js` |
| Renderizador SVG | `renderer.js` |
| Componente de interacción | `component.js` |
| Símbolos | `symbols.js` |
| Estilos | `styles.css` |
| Constructor de escena | `ui/src/spatial/scene-builder.ts` |
| Componente React | `ui/src/spatial/ControlCoreSpatial2D.tsx` |
| Tipos | `ui/src/spatial/types.ts` |
| Demostrador | `ui/spatial-demo.html`, `ui/src/spatial/demo/` |
| Pruebas | `ui/src/spatial/__tests__/` |
| Benchmark | `ui/scripts/spatial-benchmark.mjs` |

Adaptaciones principales: namespace propio; contratos `controlcore.*`; milímetros enteros; modelo y-arriba con una sola inversión en `toRenderScene`; eventos `controlcore:spatial:*`; clases CSS `cc-spatial-*`; vocabulario `level/area/route`; índice espacial en mm; umbrales LOD en px/mm; área de impacto para selección; soporte de anotaciones.

## 5. Pruebas ejecutadas

### 5.1. Compilación

- `npm run build`: **superado**. `tsc -b` sin errores y Vite generó `index.html` y `spatial-demo.html`.
- Sin dependencias nuevas; `ui/package.json` no cambió.

### 5.2. Pruebas frontend

- `npm test`: **18 pruebas superadas, 0 fallos** (11 nuevas de B39.1 y 7 existentes).
  - Geometría adaptada: 4 pruebas.
  - Constructor/validador de escena: 5 pruebas.
  - Componente React: 2 pruebas.
  - Pruebas existentes de la UI: 7 pruebas (3 de formato, 4 de aplicación).
- Cobertura funcional: composición/inversión afín, cajas, punto en polígono, distancias; escena válida, 48 equipos/36 rutas, capas, niveles/áreas, agregados, inversión y; duplicados, marcos inexistentes, rutas degeneradas, símbolo de reserva; montaje, capas, métricas y diagnóstico de escena inválida.

### 5.3. Equivalencia funcional antes/después

- Comparación directa entre el núcleo de origen y el adaptado sobre geometría y funciones puras de escena: **31 comprobaciones, 0 fallos**.
- Incluye 22 funciones geométricas, matrices de tres marcos anidados, cuatro umbrales LOD convertidos de px/m a px/mm, diferencias de escena y firma de elemento.
- El renderizador y el componente no se compararon por DOM binario; se verificaron por caracterización funcional en jsdom y Chromium.

### 5.4. Verificación en navegador

- Chromium headless, 1440 × 900.
- El demostrador carga sin errores de página.
- Selección de equipo por área de impacto: verificada; la selección reporta `equipment`.
- Cambio a modo edición: clase `is-editing` verificada.
- Arrastre de equipo: transformación modificada; capacidad de movimiento conservada.
- `Mayús+arrastre`: geometría redimensionada (700 → 1.120 mm en la prueba); capacidad conservada.
- Capas: visibilidad conmutable; LOD 3 y etiquetas anticolisión observadas.

## 6. Rendimiento

Equipo de referencia: macOS arm64, Chromium headless, 1440 × 900, 5 ejecuciones, p95. El informe completo está en `docs/05-validacion/rendimiento-B39.1.json`.

| Escena | Render completo p95 | Render detalle p95 | Pan p95 | Hit p95 | Heap | Presupuesto |
|---|---:|---:|---:|---:|---:|---|
| S1 (250 equipos/500 rutas) | 3,3 ms | 2,3 ms | 1,6 ms | 0,1 ms | 7,4 MB | ≤150/8/4/40 |
| S2 (1.000 equipos/2.000 rutas) | 5,2 ms | 3,7 ms | 3,8 ms | 0,1 ms | 25,7 MB | ≤500/16/16/120 |

Los presupuestos se superan con amplio margen. La medición corresponde a la vista completa con recorte, agregación y rutas por lotes; el número de nodos visibles es 258/731. No es una medición de hardware industrial ni de una escena CAD completa.

## 7. Límites y pendientes

- **B39.2:** catálogo completo ≥ 66 equipos, validadores/canonicalización completos, generación desde plantillas y cobertura 7/16 verificada.
- **B39.3:** rotación, selección múltiple, marquesina, snapping, alineación, edición de rutas y deshacer/rehacer; B39.1 conserva mover/redimensionar y actualización incremental.
- **B39.4:** puertos, cardinalidad y validación de conectividad eléctrica/mecánica/de comunicación.
- **B39.5:** telemetría, alarmas, protecciones, escenarios, multieje y plataformas.
- **B39.6:** PostgreSQL, revisiones, bundles, importación/exportación.
- **B39.7:** validación integral y aceptación por etapa.
- La estación no declara seguridad, PL/SIL ni aptitud industrial. No sustituye la validación física.

## 8. Conclusión

B39.1 **satisface sus criterios técnicos** con la evidencia registrada: reutilización efectiva, componente funcional, demostrador aislado, build, 18 pruebas, 31 comprobaciones de equivalencia y presupuestos de rendimiento superados. Queda **pendiente de aceptación formal**. B39.2 no se inicia sin autorización expresa.

## 9. Historial

- **1.0 — 2026-12-06 — B39.1:** evidencia de reutilización, implementación, pruebas, equivalencia y rendimiento; B39.1 completado técnicamente, pendiente de aceptación formal.

---

**ControlCore — makeAutomatic**
**Validación B39.1 — v1.0**
