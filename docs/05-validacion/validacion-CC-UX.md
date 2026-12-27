# Validación CC-UX — Renovación integral del frontend

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Versión:** 1.0  
**Estado:** Completado técnicamente — aceptación definitiva pendiente del propietario  
**Fecha:** 2026-12-26  
**Línea base:** `a0e818c` (CC-UX-03B)
**Referencia CC-UX-FINAL:** `8f99cde` (CC-UX-04)

---

## 1. Alcance consolidado

El programa CC-UX renovó la interfaz sin incorporar capacidades tecnológicas ni
dependencias nuevas. El núcleo científico, los modelos matemáticos, los
algoritmos, la API, la persistencia, los permisos, las protecciones y las
funcionalidades se conservan íntegramente.

| Intervención | Resultado consolidado |
|---|---|
| CC-UX-01 | Sistema visual propio de ingeniería industrial, firma **ControlCore by makeAutomatic**, navegación lateral agrupada por dominios y jerarquía tipográfica oscura con colores semánticos reservados. |
| CC-UX-02 | Interfaz operativa y científica: supervisión, control, tendencias, alarmas, eventos, configuración, auditoría, usuarios, multifamilia y laboratorio con estados vacíos, mensajes y formatos numéricos consistentes. |
| CC-UX-03 | Ingeniería gráfica: Estación 2D con editor, Portafolio industrial permanente con miniaturas SVG y ocho proyectos CC-P01–CC-P08. |
| CC-UX-03B | Representación electromecánica isométrica 2.5D ilustrativa, vista Comparativa 2D/2.5D sincronizada y modo de presentación inmersiva. |
| CC-UX-04 | Validación y consolidación integral de las 14 vistas y los ocho proyectos; refinamientos mínimos justificados; compilación final, suite UI y E2E pertinentes; documentación consolidada. |
| CC-UX-FINAL | Experiencia audiovisual de ingeniería: modo grabación a pantalla completa 16:9 con controles autoocultables y recuperables, firma permanente, cámara con encuadre inteligente y seguimiento opcional, telemetría integrada con datos reales y estados, respeto de movimiento reducido; validación de los ocho proyectos en 2D, 2.5D y Comparativa; integridad del renderizador actualizada. |

## 2. Refinamientos CC-UX-04

Todos son mínimos, localizados y no modifican contratos, datos ni arquitectura:

1. **Tabla de Accesos (Auditoría).** `ui/src/styles.css` y `ui/src/panels.tsx`:
   diseño de tabla fija con anchos de columna definidos, truncado con elipsis y
   título completo en la columna Correlación; la columna Hora conserva sus 8
   caracteres. El panel Auditoría pasa a una columna por debajo de 1200 px para
   evitar la compresión a 1024 px. Elimina el recorte lateral visible a 1440 px.
2. **Icono de pestaña.** `ui/index.html`: icono SVG embebido con la marca
   hexagonal de ControlCore sobre el fondo oscuro. Elimina el único error de
   consola atribuible al frontend (`GET /favicon.ico` → 404), sin peticiones
   externas, sin dependencias y compatible con la CSP (`img-src 'self' data:`).
3. **Colisión de etiquetas rotadas en Estación 2D.** `ui/src/spatial/vendor/core/renderer.js`:
   la reserva de colisión de `_layoutLabels` usa la dirección real de la
   etiqueta en pantalla cuando el equipo está girado, en lugar de un rectángulo
   horizontal fijo, reutilizando `G.transformBounds` y `G.intersects` del núcleo
   geométrico existente. En la instalación de demostración los solapamientos
   medidos pasan de 4 a 2 (contactos mínimos de 4–5 px entre etiquetas de área
   y equipo). No altera geometría, contrato de escena, dominio ni animación.
4. **Desambiguación de selector E2E.** `ui/e2e/spatial-station.spec.ts`:
   se añade `exact: true` a la búsqueda del encabezado «Capas», que desde
   CC-UX-03 convive con el encabezado «Propiedades y capas». No modifica el
   producto; alinea la prueba con la terminología de la interfaz.

No se reconstruyeron interfaces ni se modificó la firma oficial.

## 3. Validación de las 14 vistas

Vistas: Supervisión, Control, Tendencias, Alarmas, Eventos, Configuración,
Auditoría, Usuarios, Multifamilia, Estación 2D, Portafolio, Reportes, Ingeniería
y Laboratorio; además de la pantalla de acceso.

| Comprobación | Resultado |
|---|---|
| Resoluciones 768, 1024, 1440 y 1920 px | 56/56 vistas sin desbordamiento horizontal de página |
| Errores de consola, HTTP o de red | 0 en todo el recorrido |
| Violaciones CSP | 0; script en línea bloqueado y política verificada por E2E |
| Contraste WCAG AA (texto visible, auditoría automática) | 0 incumplimientos |
| Foco de teclado | Contorno visible de 2 px en controles enfocables |
| Controles interactivos sin nombre accesible | 0 |
| Estados vacíos, tablas, formularios e indicadores | Sin recortes; tablas con desplazamiento contenido cuando corresponde |

Capturas: `.controlcore/ux-captures/cc-ux-04/{768,1024,1440,1920}-<vista>.png`
y `1440-login.png` / `768-login.png` (evidencia local no versionada).

## 4. Proyectos industriales (CC-P01–CC-P08)

Verificados en 2D, 2.5D y Comparativa, y en presentación con simulación activa:

| Comprobación | Resultado |
|---|---|
| Correspondencia topológica y etiquetas 2D ↔ 2.5D | 8/8 |
| Selección sincronizada 2D → 2.5D y 2.5D → 2D | 8/8 |
| Movimiento durante la reproducción (2D y 2.5D) | 7/8; CC-P08 sin movimiento por valores de la simulación de la API (véase §7) |
| Coincidencia de magnitudes, estados y etiquetas en Comparativa | 8/8 (en ventana activa y tras finalizar, marcando lecturas obsoletas) |
| Cuadro de mando y sin superposiciones en los ocho planos | Verificado en capturas `project-CC-P0x-{2d,iso,compare}.png` |
| Rendimiento en presentación | 2D: 61–62 FPS; 2.5D: 60–62 FPS; Comparativa: 61–62 FPS (objetivo 60, mínimo 30) |
| Presentación inmersiva a 768/1024/1440/1920 px | Sin desbordes; paneles comparativos correctos |

Capturas del modo comparativo en reproducción activa:
`.controlcore/ux-captures/cc-ux-04/compare-CC-P01.png` … `compare-CC-P08.png`.

## 5. Compilación y pruebas

| Prueba | Resultado |
|---|---|
| `npm run build` (compilación final) | Superada — 80 módulos; `ui/dist` |
| `npm test` (Vitest) | 25 archivos, 116/116 pruebas superadas |
| E2E `csp`, `portfolio-all`, `portfolio-flow`, `spatial-station` | 4/4 pruebas superadas en instancia aislada (véase §5.1) |
| Pruebas de navegador | Chrome 159 de escritorio, modo headless |

### 5.1 Credenciales locales

La instancia operativa local (`http://127.0.0.1:8000`) conserva únicamente la
cuenta `admin` con la contraseña definida por el operador en
`.controlcore/controlcore.env`; no existen cuentas de técnico/operador ni
contraseñas `-local`. No se modificó la seguridad, no se crearon usuarios en la
instancia operativa y no se usaron credenciales de producción.

Las pruebas E2E que usan las credenciales de prueba existentes
(`admin-local`, `technician-local`, `operator-local`) se ejecutaron contra una
**instancia aislada** con PostgreSQL 18.7 temporal (`--locale=C --encoding=UTF8`)
y estado temporal, siguiendo el patrón de pruebas aisladas documentado en
`api/README.md`, que no utiliza la base operativa ni la base `controlcore_operational`.

Resultado E2E en Chrome 159 headless: **4/4 pruebas superadas**:

- `csp.spec.ts` — CSP aplicada; script en línea bloqueado y política verificada.
- `portfolio-all.spec.ts` — los ocho proyectos CC-P01–CC-P08 abiertos,
  simulados y perturbados desde la interfaz (8/8).
- `portfolio-flow.spec.ts` — instalación idempotente y operación de CC-P01.
- `spatial-station.spec.ts` — Estación 2D y editor; ejecutada primero en la
  corrida conjunta (3/4 superadas; único fallo: locator ambiguo «Capas»), se
  corrigió el selector con `exact: true` y se repitió la prueba: **1/1 superada**.
  No se relajó ninguna comprobación funcional ni de seguridad.

La base temporal se configuró inicialmente con `--no-locale` (SQL_ASCII), lo
que provocó `UntranslatableCharacter` al instalar los documentos con tildes;
se corrigió la configuración del entorno de prueba a UTF-8, como los scripts de
pruebas del repositorio. No fue un defecto del producto ni del frontend.

## 6. Integridad tecnológica

- Sin dependencias nuevas ni instalación de skills.
- Sin cambios en `api/`, núcleo C++, persistencia PostgreSQL, permisos,
  protecciones, protocolos ni modelos matemáticos.
- Sin comandos físicos, operaciones sobre AWS ni modificaciones de los
  proyectos industriales instalados.
- Los ocho proyectos operativos existentes se conservaron sin reinstalación.

## 7. Limitaciones residuales

1. **CC-P08 — movimiento no observable.** La simulación de portfolio de la API
   entrega velocidades de eje ≈0 rpm y posición 0,0 → 0,2 mm (señales del
   último run consultadas en lectura). El frontend representa fielmente esos
   valores y no amplifica ni inventa movimiento. Corregir la traza exige
   autorización para intervenir el servicio/API, fuera del alcance de CC-UX-04.
2. **CC-P08 — etiquetas del plano instalado.** El documento espacial persistido
   etiqueta ambos motores como «Motor PMSM SPM» (nombre de símbolo), mientras
   las tarjetas del portafolio los describen como X/Y. Cambiarlo requiere
   actualizar el documento persistido, fuera del alcance de solo frontend.
3. **Estación 2D de demostración.** Persisten 2 contactos mínimos (4–5 px) entre
   etiquetas de área y etiqueta de equipo; no afectan la legibilidad de los
   ocho proyectos ni la selección.
4. **Validación de navegador.** Ejecutada en Chrome de escritorio; no sustituye
   validación física, eléctrica, mecánica, ambiental, ni conformidad
   normativa o PL/SIL.
5. **Evidencias.** Las capturas residen en `.controlcore/ux-captures/cc-ux-04/`
   (directorio ignorado por Git). La aceptación definitiva del programa
   corresponde exclusivamente al propietario.

## 8. Calidad y reutilización

- **Reutilizados:** estilos y componentes existentes (`Badge`, `Banner`, `Icon`,
  `EmptyState`, tablas y tokens visuales); visualizadores 2D/2.5D y motor de
  animación existentes; scripts y helpers Playwright del repositorio. El único
  cambio en pruebas es la desambiguación `exact: true` de
  `ui/e2e/spatial-station.spec.ts`.
- **Nuevos:** solo una regla CSS localizada con su clase de tabla, un atributo
  de icono SVG embebido y un cálculo local acotado de rectángulo de colisión
  dentro de `_layoutLabels` que reutiliza `G.transformBounds` y `G.intersects`.
  No se crearon componentes, clases ni módulos nuevos.
- **Duplicaciones/refactorizaciones:** ninguna introducida; no se refactorizó
  código fuera del alcance.
- **Riesgos de mantenibilidad pendientes:** la nomenclatura X/Y de CC-P08 existe
  en `PortfolioPanel` y no en el documento espacial persistido; la deriva de
  `SHA256SUMS` respecto de las adaptaciones autorizadas quedó resuelta en §11.

## 9. CC-UX-FINAL — Experiencia audiovisual de ingeniería

### 9.1 Modo grabación

Se amplía el modo de presentación existente de `SpatialWorkspace` con una
modalidad de grabación local (sin grabador propio; orientada a la captura nativa
del sistema):

- Superficie gráfica máxima: el lienzo SVG 2D o 2.5D ocupa el 100 % del
  viewport, sin barra, paneles, encabezados de panel, leyendas ni herramientas.
- Composición 16:9: títulos, firma y telemetría se anclan en esquinas seguras con
  márgenes proporcionales (`clamp`) y sin solaparse; el encuadre de grabación
  reserva margen adicional para la composición.
- Ocultación automática de controles y recuperación inmediata mediante puntero,
  toque o teclado; el modo teclado mantiene la barra mientras el foco permanezca
  en ella. Un aviso discreto inicial indica la interacción y desaparece.
- Firma permanente **ControlCore by makeAutomatic** (`BrandMark` reutilizado) y
  título del proyecto con representación y modo operativo discretos.
- Compatible con 2D, 2.5D y Comparativa; en grabación la comparativa mantiene
  los paneles lado a lado incluso por debajo de 900 px para preservar el 16:9.
- `Escape` sale del modo grabación (vuelve a la presentación con controles); un
  segundo `Escape` sale de la presentación.

### 9.2 Cámara y composición dinámica

Reutiliza viewport, encuadre, selección y animación existentes:

- **General:** recupera el encuadre general con transición suave (fundido de
  escala y traslación, 650 ms).
- **Detalle:** encuadra la selección y sus vecinos conectados por rutas o
  relaciones explícitas (mecanismo); sin selección, encuadra los componentes
  animados. Garantiza un zoom mínimo de 1,18× sobre el encuadre general y un
  máximo de 3,2×; nunca reduce el encuadre.
- **Seguir (opcional):** mantiene centrado el mecanismo observado siguiendo los
  límites renderizados reales (incluidas las partes móviles), a 80 ms con
  suavizado; cesa al recuperar General o al desactivarlo.
- Al cambiar entre 2D, 2.5D y Comparativa se conserva el encuadre de detalle
  activo en todas las representaciones.
- El control manual (rueda, puntero, botones) cancela cualquier transición en
  curso. Con `prefers-reduced-motion: reduce`, las transiciones son inmediatas,
  el seguimiento se deshabilita y las animaciones CSS se anulan.

### 9.3 Telemetría visual integrada

Panel discreto en la esquina superior derecha (oculto mientras los controles
están visibles) que muestra exclusivamente lecturas reales del adaptador:

- Componentes observados: selección o, sin ella, componentes con lecturas no
  desconocidas (máximo 4; se indica el resto).
- Valores con unidades mediante el formateador compartido `formatReadingValue`
  (reutilizado por el renderizador y la telemetría; el estado adimensional `1`
  se muestra sin unidad). Para lecturas inválidas o desconocidas no se muestra
  valor.
- Estados explícitos y diferenciados con punto y texto: **válida**, **obsoleta**,
  **inválida**, **sin datos**; las lecturas obsoletas conservan el último valor
  real y se marcan en color de aviso.
- Referencia temporal: tiempo de simulación `t = X,XX s` y estado de
  reproducción; sin telemetría la interfaz declara «Sin lecturas disponibles» o
  «Telemetría no asociada».
- No se modifica el motor de animación, las lecturas, los tiempos ni las trazas.

### 9.4 Correcciones de composición

- Se corrigió un defecto previo de presentación en 2.5D individual: el panel no
  crecía a la altura disponible y el lienzo quedaba en 240 px. Ahora
  `.cc-ws-view-stage > .cc-ws-pane` crece con el escenario.
- En grabación, la telemetría se ubica en la esquina superior derecha y se
  oculta durante la barra de controles; el encuadre de grabación usa margen
  seguro de 96 px.

## 10. Validación audiovisual (CC-UX-FINAL)

Ejecutada en Chrome 159 headless sobre la instancia operativa local (lectura y
presentación de los ocho proyectos instalados):

| Comprobación | Resultado |
|---|---|
| Ocho proyectos en 2D, 2.5D y Comparativa (grabación) | 8/8 superados |
| Composición: SVG 1440×810 a pantalla completa, overlays dentro del viewport, firma/título/telemetría sin solaparse | 8/8 |
| Correspondencia topológica y de etiquetas 2D ↔ 2.5D | 8/8 |
| Selección sincronizada desde 2D y desde 2.5D | 8/8 |
| Magnitudes, estados y etiquetas coincidentes en Comparativa | 8/8 |
| Telemetría activa: todas válidas, valores coincidentes con el lienzo, unidades y tiempo | 8/8 |
| Telemetría tras finalizar: pasa a «obsoleta» conservando el último valor | 8/8 |
| Detalle con zoom real y transición suave (2D y 2.5D) | 8/8 |
| Cambio a 2.5D y 2D manteniendo el encuadre de detalle | 8/8 |
| Seguimiento opcional (activado/desactivado) y General restaura el encuadre | 8/8 |
| Escape: sale de grabación y luego de presentación | 8/8 |
| 16:9 horizontal 768×432, 1024×576, 1440×810 y 1920×1080 | 4/4: SVG llena el viewport, overlays y barra dentro, cero desbordamientos; Comparativa 2 paneles lado a lado (384/512/720/960 px) |
| Movimiento reducido | Seguir deshabilitado, transición de detalle inmediata, animación CSS `none`, cero errores |
| Demostración sin telemetría | «Sin lecturas disponibles», sin valores inventados |
| Rendimiento en grabación (2D / 2.5D / Comparativa) | 60–63 FPS (2D 62–63; 2.5D 62; Comparativa 60–61); mínimo observado 60 FPS, objetivo 60 FPS cumplido |
| Errores de consola, HTTP o violaciones CSP | 0 |

Capturas principales (no versionadas): `.controlcore/ux-captures/cc-ux-final/recording-CC-P01.png`
… `recording-CC-P08.png` (modo grabación en 2.5D con telemetría activa), además
de `mode-CC-P0x-{2d,compare}.png` y `responsive-{768x432,1024x576,1440x810,1920x1080}-compare.png`.

## 11. Integridad del renderizador y referencias

Revisión focalizada de `ui/src/spatial/vendor`:

- Archivos adaptados con deriva autorizada respecto de B39.1: `core/component.js`,
  `core/renderer.js` y `core/styles.css` (modificaciones de presentación de
  CC-UX-03 `4a95553`, CC-UX-03B `a0e818c`, CC-UX-04 `8f99cde` y CC-UX-FINAL).
- `core/geometry.js`, `core/index.js`, `core/scene-core.js`, `core/symbols.js` y
  `core/index.d.ts` no fueron modificados y conservan sus sumas originales.
- Se documentaron las adaptaciones autorizadas en `PROVENANCE.md` (sección
  «Adaptaciones posteriores autorizadas (programa CC-UX)», preservando titular,
  origen y correspondencia).
- Se actualizaron en `SHA256SUMS` únicamente las cuatro entradas afectadas
  (`core/component.js`, `core/renderer.js`, `core/styles.css`, `PROVENANCE.md`);
  no se regeneraron hashes no modificados.
- `shasum -a 256 -c SHA256SUMS`: 9/9 OK.

## 12. Pruebas, calidad y limitaciones de CC-UX-FINAL

| Prueba | Resultado |
|---|---|
| `npm run build` (compilación final) | Superada — 80 módulos |
| `npm test` (Vitest) | 25 archivos, 119/119 pruebas (3 nuevas: cámara, modo grabación y telemetría real) |
| E2E focalizadas en instancia aislada (PostgreSQL 18.7 temporal UTF-8, credenciales de prueba) | 5/5: `recording-mode` (2), `spatial-station`, `csp`, `portfolio-flow` |
| Verificación audiovisual dirigida | 8/8 proyectos y 4/4 tamaños 16:9 superados |

**Calidad y reutilización:** se reutilizan el renderizador SVG, el reproductor,
los componentes `BrandMark`/`Icon`, los estilos y el entorno aislado existentes.
Los nuevos helpers de cámara (`getFitViewport`, `getItemsBounds`,
`getItemsViewport`, `getItemsClientBounds`, `_fitTarget`) viven en
`core/component.js` y exponen métodos acotados; `formatReadingValue` se comparte
desde `dynamics.ts`. No se añadieron dependencias, motores gráficos, skills ni
módulos duplicados. Riesgo de mantenibilidad residual: `SpatialWorkspace.tsx`
concentra ahora la presentación, cámara y HUD; una extracción futura a
subcomponentes requeriría autorización.

**Limitaciones residuales:**

1. **CC-P08 (fuera de alcance según el encargo):** la simulación de la API
   entrega velocidades ≈0 rpm y posiciones 0,0–0,2 mm, por lo que no se observa
   movimiento; el plano instalado etiqueta ambos motores como «Motor PMSM SPM».
   El modo grabación muestra fielmente esos valores con estado «válida» porque
   la API los declara válidos; no se corrigieron API ni datos persistidos.
2. **Piezas móviles y huella estática:** en reproducciones largas una pieza
   móvil puede recorrer más allá de su huella o etiqueta estática (p. ej., la
   carga suspendida de CC-P04). El encuadre general usa los límites estáticos de
   la escena; la fidelidad de la animación no se altera.
3. **Grabación:** el modo prepara la composición para la captura nativa del
   sistema; no incorpora codificación de vídeo.
4. **Validación:** navegador Chrome de escritorio; no sustituye validación
   física, eléctrica, mecánica, ambiental ni conformidad normativa o PL/SIL.
5. **Evidencias:** residen en `.controlcore/ux-captures/cc-ux-final/`
   (directorio ignorado por Git). La aceptación definitiva corresponde al
   propietario.

---

**ControlCore — makeAutomatic**  
*Ingeniería, automatización y desarrollo de soluciones industriales.*
