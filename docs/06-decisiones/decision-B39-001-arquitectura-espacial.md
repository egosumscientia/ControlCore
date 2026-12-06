# DEC-B39-001 — Arquitectura de la estación espacial 2D

**Fecha:** 2026-12-06 · **Bloque:** B39.0/B39.1 · **Estado:** **B39.0 aceptado formalmente; B39.1–B39.7 completados técnicamente — pendientes de aceptación formal; Fase VII cerrada técnicamente** · **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

## 1. Contexto

ControlCore dispone de núcleo determinista, simulación multifamilia, control, protecciones, configuración, diagnóstico, comunicaciones, API y UI React/TypeScript (B6–B38). No dispone de representación espacial 2D, catálogo de símbolos, editor gráfico ni persistencia de planos. El responsable del proyecto solicitó formalizar una estación espacial 2D interactiva para aplicaciones académicas e industriales, **reutilizando y adaptando selectivamente el patrimonio gráfico propio de makeAutomatic** y preservando la autonomía tecnológica de ControlCore.

La corrección del 2026-12-06 establece que la reutilización efectiva de código compatible es la estrategia preferente. La reimplementación se limita a aquello cuya incompatibilidad técnica esté demostrada.

B39.0 es exclusivamente documental y arquitectónico. No implementa código todavía y no autoriza B39.1 ni actividades físicas. B39.1 deberá incorporar y adaptar el código gráfico compatible.

## 2. Decisiones

1. **Estación como representación, no como fuente de verdad.** La geometría, la topología funcional, la simulación y el control se mantienen separados. La edición geométrica no altera implícitamente la topología ni el comportamiento físico.
2. **Cuatro contratos versionados.** `controlcore.spatial/1` (autoría), `controlcore.scene/1` (escena resuelta), `controlcore.symbols/1` (catálogo) y `controlcore.spatial.bundle/1` (contenedor). Versión mayor en el literal; versiones mayores desconocidas se rechazan. Los contratos son propios de ControlCore.
3. **Unidades y coordenadas.** Milímetros enteros, `x` a la derecha, `y` hacia arriba y rotación antihoraria en el modelo. La inversión de `y` se aplica una sola vez en el adaptador del renderizador SVG.
4. **Componente aislado sobre núcleo adaptado.** `ControlCoreSpatial2D` en React/TypeScript envuelve el núcleo gráfico adaptado; recibe escena, símbolos, modo y fuentes de datos; no llama a la API, no conoce tokens y no accede a PostgreSQL ni al núcleo. Emite intenciones de comando y cambios de escena al host.
5. **Renderizador SVG/DOM primario.** Se reutiliza y adapta el renderizador propio existente, que ya implementa capas, índice espacial, LOD, recorte, agregación, virtualización y parcheo. Se mantiene una interfaz de renderizador sustituible. Canvas/WebGL solo se considerará si los presupuestos de rendimiento no se cumplen y con autorización.
6. **Catálogo industrial.** Siete familias y 16 variantes de motor, más accionamientos y variadores, fuentes, sensores, controladores, cargas, protecciones y conectividad; mínimo 66 entradas. El catálogo es presentación y conectividad, no límites eléctricos aprobados.
7. **Conectividad declarativa.** Rutas eléctricas, mecánicas, de comunicación y de contención con puertos tipados. Las rutas no crean redes ni topología; la pertenencia funcional se referencia, no se duplica.
8. **Dinámica sin valores en la escena.** La escena contiene solo definiciones de vínculo. La telemetría, las alarmas y las protecciones se consumen de la API existente; la frescura se conserva y la ausencia no se convierte en cero.
9. **Una sola vía de mando.** Los comandos desde la estación pasan por la API, la autorización, el arbitraje y las protecciones de B16/B15. Los modos `view`, `operate`, `edit` y `simulate` separan explícitamente la edición de la operación.
10. **Persistencia propiedad de la API.** PostgreSQL con revisiones inmutables, cabeza de concurrencia optimista, operaciones append-only, canonicalización JSON y SHA-256. Importación atómica; exportación determinista.
11. **Escenarios y plataformas reutilizados.** Los escenarios B12/B21, el multieje B37 y las arquitecturas virtuales A/B/C de B19/B33–B38 se referencian; no se duplica su lógica.
12. **Reutilización efectiva y autonomía.** Se incorpora y adapta código propio compatible de geometría, escena, renderizado SVG, componente, símbolos, estilos y actualización incremental. Se renombran namespace, clases, eventos, CSS, contratos, identificadores y literales. No se crean dependencias entre productos ni se trasladan nombres o contratos al producto. La procedencia se registra en §5.
13. **Desarrollo nuevo y reimplementación justificada.** Se reimplementa únicamente lo incompatible; lo ausente se desarrolla nuevo. Pertenecen a este alcance los contratos y validadores propios, el adaptador industrial B7/B22, puertos y conectividad, la envoltura React, las extensiones de edición ausentes, la dinámica de ControlCore, la persistencia y los escenarios/plataformas. Toda reimplementación debe citar la incompatibilidad demostrada; todo desarrollo nuevo, la ausencia que lo justifica.
14. **Alcance documental.** B39.0 no modifica código funcional, no mide rendimiento, no valida físicamente y no declara seguridad, PL/SIL ni aptitud industrial.

## 3. Alternativas consideradas

| Alternativa | Evaluación |
|---|---|
| Visualizador estático de planos | Insuficiente: no permite generar, editar ni vincular la estación con simulación y control |
| Reimplementar todo el núcleo gráfico desde cero | Rechazada: desperdicia patrimonio propio, duplica mantenimiento y contradice el mandato de reutilización efectiva |
| Copiar el código sin adaptación | Rechazada: conserva namespaces, contratos, unidades, vocabulario y estilos del origen; impide la autonomía del producto |
| Dependencia, submódulo o paquete remoto | Rechazada: crea acoplamiento entre productos y riesgo de versión |
| Renderizador 3D o motor gráfico externo | Rechazada para B39: mayor complejidad, dependencias y coste; el alcance es 2D industrial |
| Estación como SCADA/CAD completo | Rechazada: duplica funciones fuera de alcance y debilita la separación con el núcleo |
| Reutilización efectiva + adaptación selectiva + contratos propios + API existente | **Seleccionada:** preserva patrimonio, autonomía, trazabilidad y separación con el control |

## 4. Consecuencias

- B39.0 queda **aceptado formalmente** el 2026-12-06. Cumple los criterios documentales de §19.0 de la arquitectura: estrategia de reutilización efectiva, inventario, contratos, separación de capas, componente, catálogo, conectividad, dinámica, escenarios, persistencia, matriz de requisitos, presupuestos y ausencia de código funcional.
- **B39.1–B39.7 quedan completados técnicamente, pendientes de aceptación formal.** La Fase VII queda cerrada técnicamente. No se inicia ningún desarrollo posterior sin autorización expresa. B39.2 requiere autorización expresa.
- **B39.1 deberá incorporar y adaptar** R-GEO-01, R-SCENE-01, R-RENDER-01, R-COMP-01, R-SYM-01, R-CSS-01 y R-PATCH-01. Solo podrá reimplementar lo justificado en §2.13.
- No se modifica la línea base de requisitos B2; los 26 requisitos derivados se registran en la arquitectura y requieren incorporación formal si se aprueban.
- No se reabren B1–B38 ni se alteran sus aceptaciones. B22 v0.3, B23/B26 suspendidos y los alcances físicos de B24/B25/B27 conservan su estado.
- Persisten riesgos de rendimiento, duplicación de topología, telemetría obsoleta, bundles maliciosos, copia no adaptada y falsa sensación de seguridad; se documentan con mitigaciones.
- La estación no sustituye la validación física ni las evaluaciones de seguridad.
- Las decisiones abiertas no bloqueantes se resolverán en B39.1–B39.6.

## 5. Procedencia y alcance de reutilización

Registro interno de trazabilidad. Los nombres y rutas de esta sección **no se trasladan** a código, contratos, UI, espacios de nombres ni documentación de producto; se conservan solo para atribución y verificación.

**Titularidad:** el registro de procedencia del núcleo declara desarrollo propio de makeAutomatic, sin avisos de terceros, y autorización de reutilización selectiva del 2026-12-05.

**Origen verificado:**

- Repositorio `https://github.com/egosumscientia/SmartEnergy`.
- Rama `feature/SimEnergy`, commit `0e32d85083b8be4e041b837b871d03871f4cb657`, ruta `simenergy/interfaces/spatial2d/static/`.
- Copia byte a byte en la rama `main` del repositorio de origen, commit verificado `cc435064561c94b1fea4bf83a392b29456ab933e`, ruta `frontend/vendor/simenergy-spatial/1.0.0/`, verificada con SHA-256.
- Evidencia de edición en el repositorio de origen: `docs/simenergy/plano-2d/e05-edicion.md`; contrato de componente en origen: `docs/simenergy/plano-2d/e02-contrato-componente.md`.
- Los seis SHA-256 de la tabla coinciden entre la rama fuente y la copia vendorizada; verificación realizada el 2026-12-06.
- Adaptador de dominio y generador de escena: `frontend/js/spatial/adapter.js` y `frontend/js/spatial/scene-builder.js`; se reutiliza el patrón, no el código de dominio.

| Archivo verificado | SHA-256 | Función reutilizable | ID | Acción B39.1 |
|---|---|---|---|---|
| `spatial2d-geometry.js` | `18bf9d12370ab57f8b45ce1dd8fa06c8484f0dfaa2edb4b6e769469a28fd7c29` | Geometría afín, huellas, cajas, intersección, contención, área y distancias | R-GEO-01 | Copiar, renombrar y adaptar a mm |
| `spatial2d-scene.js` | `a549f8c22f19cb7a99418d214c1658c742acf976428417155e517bc19cf5b7bf` | Validación, matrices de marcos, escena resuelta, agregados, LOD, firmas y diferencias | R-SCENE-01 | Adaptar a `controlcore.scene/1` |
| `spatial2d-renderer.js` | `ea97aa8c8ba0128ff5829e3216abfe2ffd500ef65df694d075c6441e181148bd` | SVG, índice espacial, capas, símbolos, recorte, agregación, virtualización, pooling, parcheo, hit testing, ARIA | R-RENDER-01 | Copiar, renombrar y adaptar |
| `spatial2d-component.js` | `f5be46edc8e250d3718f3698026059353a4699d3a63ffc8c5774da0d924f187f` | Viewport, navegación, selección única, teclado, mover, redimensionar, eventos de edición, actualización incremental | R-COMP-01 | Copiar, renombrar y ampliar |
| `spatial2d-symbols.v1.js` | `8c103508f2b498d2b08df6911f634fc1bec88733a3f9a47aba48e0bbbadf5857` | Motor de catálogo, primitivas, precedencia, reserva y anillo de estado | R-SYM-01 | Conservar motor; reemplazar catálogo |
| `spatial2d.css` | `eecb398eaa5bd3c73b44f4a19f7951cb250fdae53fb794f83c0ba18e9316a5d2` | Capas, foco, contraste, `forced-colors`, movimiento reducido | R-CSS-01 | Renombrar prefijos y tokens |
| `adapter.js` / `scene-builder.js` | — | Separación dominio/documento/escena y generación | R-DOM-01 | Reutilizar patrón; escribir adaptador B7/B22 |

**Superficie verificada (registro interno, no se traslada al producto):** geometría `translation`, `rotationDegrees`, `scaling`, `compose`, `apply`, `invert`, `boundsOfPoints`, `transformBounds`, `pointInPolygon`, `distanceToPolyline`; escena `validateDocument`, `frameMatrices`, `buildScene`, `diffScenes`, `lodForScale`; render `SpatialIndex`, `RendererAdapter`, `SvgRendererAdapter`, `patchItems`, `updateItemGeometry`, `moveFrameItems`, `hitTest`, `_layoutLabels`; componente `setViewport`, `fit`, `fitBounds`, `zoomAt`, `panBy`, `zoomToItem`, `selectItem`, `clearSelection`, `moveItem`, `resizeItem`, `setEditing`; símbolos `symbolLibrary.resolve`. Estas firmas se verificaron por inspección el 2026-12-06 y son la base del inventario R-*.

**Capacidades de edición verificadas antes de clasificarlas:**

- **Implementadas en el núcleo reutilizable:** arrastre para mover, `Mayús+arrastre` para redimensionar, selección única, teclado, eventos de inicio/cambio/fin, actualización incremental del nodo y reconstrucción del índice al terminar el gesto.
- **Documentadas pero no implementadas en el núcleo:** deshacer/rehacer con pila de 50 estados; la especificación de edición lo describe a nivel de panel, pero el componente reutilizable no lo incluye.
- **No implementadas:** rotación con tirador, selección múltiple, marquesina, rejilla magnética y edición de canalizaciones.
- Por tanto, B39.3 reutiliza mover/redimensionar/eventos/actualización incremental y desarrolla las capacidades ausentes.

**Reglas de reutilización:** copia local con procedencia y checksums; renombrado completo; adaptación de unidades y ejes; contratos propios; inyección de catálogo y datos; pruebas de caracterización; sin submódulos, `import` entre repositorios ni acceso de red. El detalle está en la arquitectura §4.3.

## 6. Evidencia de B39.0

- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md` v1.2.
- `docs/02-arquitectura/contratos-espaciales-B39.md` v1.2.
- `docs/07-roadmap/plan-maestro.md` v0.33.
- `docs/02-arquitectura/arquitectura-software.md` v1.3.
- `docs/05-validacion/validacion-B39.1.md`.
- Inspección del árbol: ausencia de módulo espacial en ControlCore; UI React/TypeScript y API existentes reutilizables.
- Núcleo gráfico E-39-01: seis módulos verificados con SHA-256, capacidades y brechas inventariadas en §5 y en la arquitectura §2.3/§4.2.
- Corrección de la disposición que prohibía reutilizar código propio; la estrategia preferente pasa a ser reutilización efectiva y adaptación selectiva.

## 7. Aceptación de B39.0 y apertura de B39.1

- **B39.0 aceptado formalmente el 2026-12-06** por el responsable del proyecto. La aceptación cubre arquitectura, contratos, estrategia de reutilización efectiva, inventario R-*, separación de capas, catálogo, conectividad, dinámica, escenarios, persistencia, requisitos derivados y criterios por etapa.
- **B39.1 abierto** con el mandato de incorporar y adaptar el núcleo compatible. Estado: **completado técnicamente, pendiente de aceptación formal**. Evidencia en `docs/05-validacion/validacion-B39.1.md`.
- **B39.2 completado técnicamente**, pendiente de aceptación formal: validadores, canonicalización SHA-256, catálogo de 66 entradas y generación determinista. Evidencia en `docs/05-validacion/validacion-B39.2.md`.
- **B39.3 completado técnicamente**, pendiente de aceptación formal: editor integrado, selección múltiple y marquesina, snapping, rutas, capas y deshacer/rehacer de 100 pasos. Evidencia en `docs/05-validacion/validacion-B39.3.md`. **B39.4 no autorizado.**
- La aceptación de B39.0 y el cierre técnico de B39.1 no modifican B1–B38, no autorizan actividades físicas y no declaran seguridad, PL/SIL ni aptitud industrial.

## 8. Referencias

- `docs/07-roadmap/plan-maestro.md` §4.7 y §7.
- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md`.
- `docs/02-arquitectura/contratos-espaciales-B39.md`.
- `docs/04-modulos/modelos-motores-B7.md`.
- `docs/04-modulos/seleccion-componentes-B22.md`.
- `docs/04-modulos/aplicacion-B20.md`.
- `docs/05-validacion/validacion-integral-B21.md`.
- `docs/05-validacion/validacion-B39.1.md`.
- `docs/03-seguridad-industrial/requisitos-seguridad.md`.
