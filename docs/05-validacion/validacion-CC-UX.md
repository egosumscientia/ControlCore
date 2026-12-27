# Validación CC-UX — Renovación integral del frontend

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.2
**Estado:** Completado técnicamente — aceptación definitiva pendiente del propietario
**Fecha:** 2026-12-26
**Línea base:** `a0e818c` (CC-UX-03B)
**Referencia CC-UX-FINAL:** `8f99cde` (CC-UX-04)
**Referencia CC-UX-C01:** `00e6f0a` (CC-UX-FINAL)
**Referencia CC-UX-C02:** `abac448` (CC-UX-C01)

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
| CC-UX-C01 | Consolidación funcional: 14 vistas reducidas a 8 mediante composición real (sin pestañas internas), preservando permisos individuales por rol, carga condicionada de datos, accesos contextuales y la experiencia gráfica/audiovisual. |
| CC-UX-C02 | Refinamiento ergonómico: paneles laterales independientes y persistentes en Estación gráfica e Ingeniería, etiquetas legibles por densidad en la instalación genérica, prioridad de edición en Ingeniería, normalización de textos y diagnóstico documentado de la advertencia `spatial_id no verificado`. |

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

## 13. CC-UX-C01 — Consolidación funcional y aprovechamiento del espacio

### 13.1 Correspondencia 14 vistas → 8 vistas y permisos preservados

El acceso mínimo histórico era: Supervisión 1, Control 1, Tendencias 1, Alarmas 1,
Eventos 2, Estación 2D 1, Portafolio 1, Reportes 1, Ingeniería 1, Multifamilia 2,
Configuración 2, Auditoría 2, Usuarios 3 y Laboratorio 3 (Operador 1, Técnico 2,
Administrador 3). La consolidación conserva cada restricción individual:

| Vista consolidada | Acceso mínimo de la vista | Funcionalidades integradas | Restricciones preservadas dentro de la vista |
|---|---|---|---|
| Centro de operación | 1 | Supervisión (estado, variables, alarmas activas) + Control (órdenes, condiciones de habilitación) + tendencias instantáneas compactas | Roles y disponibilidad de órdenes según estado reportado por el núcleo; mismas etapas de comando y confirmaciones. |
| Tendencias | 1 | Tendencias | Sin cambios; historial y estados adquiridos por el mismo canal de supervisión. |
| Alarmas y eventos | 1 | Alarmas + Eventos | **Eventos solo Técnico/Administrador (nivel ≥ 2)**: el Operador ve únicamente Alarmas, el panel de eventos no se monta y no se solicita `/api/v1/events`. Alarma y reconocimiento disponibles desde nivel 1 como antes. |
| Estación gráfica | 1 | Estación 2D/2.5D/Comparativa (CC-UX-03/03B/FINAL intactas) | Modos de edición reservados a nivel ≥ 2; `Guardar revisión` deshabilitado para nivel < 2; mismas referencias de navegación y contextos. |
| Portafolio industrial | 1 | Portafolio industrial permanente | Roles de escritura y acciones del portafolio sin cambios; «Informes» abre Ingeniería con contexto. |
| Ingeniería | 1 | Ingeniería de proyectos + Reportes e históricos | Permisos de edición/aprobación de proyectos sin cambios; informes disponibles para los tres roles como antes; el contexto se sincroniza al abrir un proyecto y se puede quitar. |
| Laboratorio | 2 | Banco multifamilia + Laboratorio de pruebas virtuales | **Laboratorio de enlaces y fallas solo Administrador (nivel ≥ 3)**: para Técnico solo se monta el banco multifamilia; las acciones de enlace/inyección no existen en el DOM ni se ejecutan. |
| Administración | 2 | Configuración + Auditoría + Usuarios | Configuración y Auditoría disponibles desde nivel 2; **Usuarios solo Administrador (nivel ≥ 3)**: el panel no se monta y no se solicitan `/api/v1/users` ni `/api/v1/access`. Edición C1 de configuración sigue reservada a Administrador. |

La navegación lateral se reorganizó en cuatro grupos: **Operación** (Centro de
operación, Tendencias, Alarmas y eventos), **Activos** (Estación gráfica,
Portafolio industrial), **Proyectos** (Ingeniería, Laboratorio) y **Gestión**
(Administración). La insignia de alarmas activas permanece sobre el acceso a
Alarmas y eventos. La firma **ControlCore by makeAutomatic**, los tokens y la
identidad visual se conservan.

### 13.2 Composición implementada

- **Centro de operación:** cuadrícula adaptativa que sitúa Variables de proceso
  en la cabecera, Estado operativo y Alarmas activas en la columna izquierda,
  Órdenes de operación y Condiciones de habilitación en el centro/derecha, y
  Tendencias instantáneas con cinco mini-gráficas reutilizando la adquisición
  existente (últimas 60 muestras, sin suavizado). Se reutilizan los
  subcomponentes extraídos de supervisión/control sin duplicar lógica.
- **Alarmas y eventos:** composición conjunta; apilada hasta 1759 px y en dos
  columnas desde 1760 px. Para Operador ocupa todo el ancho solo con Alarmas.
- **Ingeniería:** espacio de trabajo de proyectos a la izquierda y panel
  contextual «Reportes e históricos» a la derecha desde 1280 px (fijo al hacer
  scroll y con scroll propio); apilado por debajo de 1280 px. Con acceso
  contextual externo (Portafolio/Estación), los informes se priorizan arriba en
  pantallas estrechas. Al seleccionar un proyecto se actualiza el contexto de
  informes (proyecto, instalación/activo) y se ofrece «Quitar contexto».
- **Laboratorio:** banco multifamilia como zona principal y, para
  Administrador, zona claramente separada «Pruebas de enlace y fallas
  virtuales» con encabezado y borde propios; copy de contexto de ejecución
  conservado.
- **Administración:** Configuración a ancho completo como área primaria (sus
  tablas conservan todos los campos y la edición C1 restringida); debajo,
  Auditoría y Usuarios coexisten en dos columnas para Administrador (una columna
  para Técnico). Las tablas de Accesos limitan su altura con scroll interno
  (cabecera fija) para no alargar la vista. Desde 1800 px los grupos de
  Configuración se disponen en dos columnas manteniendo el ancho legible de
  cada tabla.

### 13.3 Integridad funcional, peticiones y contexto

- Se eliminó la encuesta duplicada de alarmas de la antigua pestaña Alarmas
  (el canal de supervisión ya las actualiza cada segundo).
- La carga condicionada por rol se aplica antes de cada petición: el Operador
  no solicita eventos, configuración, auditoría, accesos ni usuarios; el Técnico
  no solicita accesos ni usuarios; el Administrador conserva todas sus cargas.
- Un cambio de rol o sesión reconcilia la pestaña activa a Centro de operación,
  y el cierre de sesión limpia eventos, auditoría, accesos, configuración,
  usuarios, resultado de comando, contexto de informes y presentación.
- Se conservan accesos contextuales: Portafolio → Informes, Estación gráfica →
  Ver históricos del equipo, selección de proyecto de Ingeniería → contexto de
  informes, y Portafolio → Estación gráfica.
- No se modificaron API, núcleo científico, modelos, persistencia, protecciones
  ni datos de proyectos instalados. Estación gráfica, Portafolio y CC-UX-FINAL
  permanecen intactos salvo las referencias de navegación y el destino de los
  accesos contextuales.

### 13.4 Validación focalizada

Navegador real Chrome 159, instancia local operativa (datos) y entorno aislado
con PostgreSQL 18.7 temporal (permisos y estados vacíos):

| Comprobación | Resultado |
|---|---|
| Ocho vistas a 768, 1024, 1440 y 1920 px | 32/32 sin desbordamiento horizontal de página |
| Coexistencia de funcionalidades (marcadores por vista) | 8/8 vistas en los 4 anchos |
| Contraste WCAG AA (texto visible) | 0 incumplimientos |
| Controles interactivos sin nombre accesible | 0 |
| Errores de consola, HTTP o violaciones CSP | 0 |
| Anchos intermedios 1101, 1200, 1280, 1366, 1600, 1760 y 1800 px | Sin desbordamientos en las ocho vistas |
| Permisos y ausencia de peticiones prohibidas por rol | E2E dedicadas: Operador y Técnico superadas |
| Contextos: Portafolio → Informes (CC-P01), Estación → Ver históricos (equipo), Ingeniería → proyecto (CC-P01) y «Quitar contexto» | 3/3 activan contexto y restauran estado; a 1024 px los informes contextuales quedan visibles arriba |
| Flujos preservados: operación, alarmas, multifamilia, ingeniería, reportes, portafolio, configuración/auditoría, estación y grabación | E2E focalizadas superadas |
| Altura principal a 1440 px (referencia de aprovechamiento) | Centro 899 px, Tendencias 748, Alarmas y eventos 290, Estación 846, Portafolio 1363, Ingeniería 1270 (panel de informes fijo), Laboratorio 713, Administración 2600 (tablas completas) |

| Prueba | Resultado |
|---|---|
| `npm run build` (compilación final) | Superada — 80 módulos |
| `npm test` (Vitest, ejecución secuencial `--maxWorkers=1`) | 25 archivos, 121/121 pruebas |
| E2E focalizadas en entorno aislado | 19/19 (`admin-safety` 2, `consolidation` 4, `csp`, `engineering-flow`, `family-flow`, `operator-flow`, `portfolio-flow`, `portfolio-reports` 2, `recording-mode` 2, `reports-flow` 2, `spatial-station`, `technician-config-audit`) + `portfolio-all` 1/1 en ejecución aislada independiente |

**Nota de ejecución de Vitest:** la prueba preexistente
`performance-render-b47.test.tsx` mide p95 de renderizado y umbrales de CPU;
bajo carga concurrente del host superó ligeramente el umbral (33,6 ms frente a
33 ms), mientras que ejecutada aislada o con `--maxWorkers=1` obtuvo 9,26 ms y
108–170 FPS efectivos, con la suite completa 121/121. No se modificó la prueba
ni el renderizador.

**Calidad y reutilización:** se reutilizan `MeasurementCard`, `CommandStages`,
`Badge`, `EmptyState`, `Icon`, `BrandMark`, `Sparkline` (intacto) y un nuevo
`MiniSparkline` compacto justificado por la lectura sin ejes; se extrajeron los
subpaneles de supervisión y control en `panels.tsx` sin duplicar lógica;
`EngineeringWorkspace` expone un callback opcional de contexto sin alterar sus
permisos; `ReportsPanel` añade contexto opcional con limpieza; `App.tsx`
concentra la composición y la guarda de permisos. No se añadieron dependencias
ni módulos duplicados. Riesgo residual: `App.tsx` mantiene la composición de
las ocho vistas y debe seguir una guarda mínima por funcionalidad al añadir
nuevas integraciones.

**Limitaciones residuales:** las incidencias de CC-P08 (API/datos persistidos)
se conservan fuera de alcance; En Ingeniería a 1440 px, el panel contextual derecho queda fijo y solo ocupa
su contenido, mientras el espacio de proyectos mantiene la altura de su
formulario; no se
incorporaron pestañas internas ni se ocultó información en desplegables; la
validación es de navegador de escritorio y no sustituye validación física ni
aceptación normativa. Evidencias no versionadas en
`.controlcore/ux-captures/cc-c01/1440-<vista>.png` (8 capturas representativas)
y `{768,1024,1920}-<vista>.png`. Aceptación definitiva: propietario.

## 14. CC-UX-C02 — Refinamiento ergonómico y visual

### 14.1 Paneles laterales independientes

Se incorporó un mecanismo compartido (`ui/src/usePanelPreferences.ts`) con
preferencias persistentes por usuario y vista en `localStorage`
(`controlcore.panels.v1:<vista>:<usuario>`), tolerante a almacenamiento no
disponible. La navegación principal no participa: los paneles son controles
locales de cada vista.

- **Estación gráfica** (reutilizando los mecanismos de `SpatialWorkspace`):
  - Panel izquierdo (Biblioteca): **visible u oculto completamente**; oculto
    libera el espacio, sin franja residual. Recuperación mediante el botón
    permanente «Biblioteca» de la barra superior de herramientas.
  - Panel derecho (Propiedades y capas): **expandido, plegado u oculto**. El
    estado plegado deja una franja vertical estrecha con icono y botón de
    expansión; el estado oculto desaparece por completo. La barra superior
    ofrece el control permanente «Propiedades» para ocultar y recuperar.
  - El lienzo 2D se conserva montado mediante claves estables: cambiar paneles
    no remonta el SVG, no pierde selección, reproducción, estado de simulación
    ni el encuadre. La preferencia se restablece al volver de 2.5D/Comparativa.
  - Presentación y grabación (CC-UX-FINAL) ocultan ambos paneles por estado
    derivado temporal sin sobrescribir la preferencia guardada; al salir se
    restauran. En presentación el lienzo ocupa todo el ancho disponible.
- **Ingeniería** (composición `engineering-hub` adaptada sin duplicar lógica):
  - Panel izquierdo (Proyectos y nuevo proyecto): visible u oculto
    completamente; el editor se expande automáticamente. El formulario sigue
    montado (estado controlado en `EngineeringWorkspace`).
  - Panel derecho (Informes e históricos): expandido, plegado u oculto con
    franja vertical de expansión y controles en el encabezado de informes. El
    componente `ReportsPanel` permanece montado en los tres estados para
    conservar filtros y documento generado; se añadió un hueco opcional de
    acciones de cabecera (`headerActions`).
  - Barra superior permanente de Ingeniería con «Proyectos» e «Informes e
    históricos» para recuperar paneles ocultos.

Medidas verificadas a 1440 px (ancho de lienzo/editor): Estación 578 px
(expandido) → 818 px (izquierdo oculto) → 1102 px (derecho plegado) → 1146 px
(ambos ocultos). Ingeniería: editor 479 px (expandido) → 755 px (izquierdo
oculto) → 1112 px (derecho plegado) → 1166 px (ambos ocultos).

### 14.2 Correcciones visuales residuales

- **Etiquetas y anotaciones de la instalación genérica** (`core/renderer.js`,
  `_layoutLabels`): reserva de colisión con anclaje correcto de rótulos de
  nivel/área y anotaciones; margen de legibilidad de 2 px y criterio de
  densidad/escala: cuando hay más de 16 equipos visibles y menos de 30 000 px²
  de superficie de lienzo por equipo, se muestran solo las etiquetas
  prioritarias (selección/foco). Al ampliar, la densidad baja y las etiquetas
  reaparecen automáticamente. Resultado medido en la instalación de
  demostración: **0 solapamientos** a 768, 1440 y 1920 px (8 rótulos de
  estructura/anotación; con un equipo seleccionado, 9 sin solapes). Los ocho
  proyectos industriales conservan sus etiquetas (3–4 equipos). No se
  modificaron geometrías, topología ni física.
- **Ingeniería prioriza edición:** la columna de trabajo pasa a 1,9fr frente a
  1fr de informes desde 1280 px; el panel izquierdo parte de 260 px y el editor
  recibe el resto (2,15fr vs 0,85fr). A 1024 px el espacio de trabajo ocupa todo
  el ancho y los informes quedan debajo; con contexto externo, los informes se
  priorizan arriba en pantallas estrechas. El panel derecho conserva scroll
  propio y posición fija.
- **Truncamientos:** hash de configuración completo en Estado operativo y
  cabecera de Configuración (sin elipsis), marcador de escenario más corto
  («Escenario declarado»), control de archivo más compacto y panel lateral de
  proyectos ampliado a 260 px. Se conservan con `title` los identificadores
  completos de correlación/contexto y la simulación abreviada del portafolio,
  por densidad de tabla/tarjeta.
- **Textos en español e identificadores:** se retiraron referencias internas de
  desarrollo de los textos visibles (B19 en la alerta de comunicación, B7/B8/B14–B16
  del banco multifamilia, B40/B42/B43/B44/B45/B46 en paneles de Ingeniería,
  B7/B9 en etiquetas de modelo y el encabezado de fase del demostrador
  espacial); etiquetas de precondición/evidencia y modelos de simulación se
  muestran en español conservando sus valores técnicos (`sequence`, `tuning`,
  `core_family`, `first_order`, etc.). Los mensajes de estación usan el nombre
  vigente «Estación gráfica». Se conservan parámetros, identificadores de
  informe, pasos, comandos, hashes y referencias técnicas para trazabilidad.
- **Alarmas y eventos** no cambió su composición ni se añadieron registros.

### 14.3 Diagnóstico de `spatial_id no verificado: spatial:CC-P04`

**Evidencia verificable (lectura, sin modificar datos):**

- `GET /api/v1/spatial/spatial%3ACC-P04` → **200** (el documento espacial existe).
- `GET /api/v1/engineering/projects/prj-CC-P04` → `warnings: ["spatial_id no verificado: spatial:CC-P04"]`
  con `installations[0].spatial_id = "spatial:CC-P04"`.
- Los ocho proyectos instalados (`prj-CC-P01` … `prj-CC-P08`) emiten el mismo
  tipo de advertencia para su respectivo `spatial:CC-Pxx`; no es específico de
  CC-P04.
- `api/portfolio_service.py` valida el proyecto al instalarlo con
  `references.spatial_ids = [spatial_id]`; `create_project` valida con
  `_reference_index(references)`. En lectura, `api/engineering_service.py`
  `_view()` ejecuta `validate_project(payload)` **sin** `reference_index`, por
  lo que `engineering_contract._reference_warnings` (líneas 409–418) añade la
  advertencia «no verificado» a cualquier instalación con `spatial_id` cuando
  no se aporta índice de referencias.

**Causa demostrada:** la advertencia es un falso positivo de la ruta de lectura
de proyectos de Ingeniería: el proyecto no guarda el índice de referencias y la
vista no lo resuelve contra el almacén espacial antes de validar.

**Corrección aplicada:** ninguna. Resolver el índice de referencias en lectura
modifica `api/engineering_service.py`/`engineering_contract.py` (API),
expresamente preservada por el alcance de CC-UX-C02. No se ocultó la
advertencia ni se alteraron datos o mecanismos de integridad. Queda documentada
como limitación residual; la corrección mínima propuesta para un bloque
autorizado de API es resolver `reference_index` en `_view()` contra el almacén
espacial/configuración y reportar como no verificado únicamente lo que no
exista.

### 14.4 Validación focalizada

Navegador real Chrome 159 sobre la instancia operativa y entorno aislado con
PostgreSQL 18.7 temporal:

| Comprobación | Resultado |
|---|---|
| Ocho vistas a 768, 1024, 1440 y 1920 px | 32/32 sin desbordamiento ni errores de consola/HTTP/CSP; contraste AA 0 incumplimientos; 0 controles sin nombre accesible; marcadores de coexistencia completos |
| Estación gráfica: 6 combinaciones (izquierdo visible/oculto × derecho expandido/plegado/oculto) | 6/6 sin desbordamiento; estado DOM/rail correcto y lienzo creciente (578 → 818 → 1102 → 1146 px) |
| Ingeniería: 6 combinaciones | 6/6 sin desbordamiento; panel/rail/informes correctos y editor creciente (479 → 755 → 1112 → 1166 px) |
| Conservación en Estación: SVG no remontado, selección, reproducción en curso y tiempo | Verificado por identidad de nodo, 1 seleccionado antes/después, reproducción avanzando (`t = 0,25 s → 1,77 s`) |
| Conservación en Ingeniería: filtro de informe y contexto del proyecto | `R-ACT-03` y «Contexto: CC-P01 · Sistema de bombeo» persisten tras plegar, ocultar y recuperar |
| Presentación/grabación | Paneles ausentes (0 biblioteca, 0 propiedades, 0 rail); al salir se restauran ambos paneles |
| Persistencia por usuario y vista | Claves `spatial:technician` (E2E), `engineering:technician` y `admin` verificadas tras recargar |
| Contextos Portafolio → Informes y Estación → Ver históricos con panel de informes oculto | Contexto conservado y visible al recuperar el panel (`CC-P01 · Sistema de bombeo`, `DC serie 4`); «Quitar contexto» funciona |
| Solapamientos de etiquetas en demostración | 0 a 768, 1440 y 1920 px (vista general y con selección) |
| Diagnóstico `spatial:CC-P04` | Causa demostrada en API `_view`; sin cambio de API/datos; warning conservado |

| Prueba | Resultado |
|---|---|
| `npm run build` (compilación final) | Superada — 80 módulos |
| `npm test -- --maxWorkers=1` | 25 archivos, 122/122 pruebas (nueva prueba de paneles, persistencia y no remontaje; polyfill de `localStorage` solo en jsdom) |
| E2E focalizadas en entorno aislado | 21/21: `panels` 2, `consolidation` 4, `admin-safety` 2, `operator-flow`, `family-flow`, `engineering-flow`, `reports-flow` 2, `portfolio-flow`, `portfolio-reports` 2, `spatial-station`, `technician-config-audit`, `recording-mode` 2, `csp` |

**Calidad y reutilización:** se comparte `usePanelPreferences` entre ambas
vistas; se reutilizan los estilos de rail de `SpatialWorkspace` y la
composición `engineering-hub`; `ReportsPanel` añade un hueco de acciones y
`EngineeringWorkspace` una propiedad de visibilidad sin duplicar componentes;
el renderizador amplía su algoritmo existente de etiquetas sin nuevo motor.
`PROVENANCE.md` y `SHA256SUMS` actualizados solo para `core/renderer.js` y
`PROVENANCE.md` (verificación SHA-256 9/9 OK). Sin dependencias nuevas ni
cambios en API, núcleo, persistencia, permisos o seguridad.

**Evidencias no versionadas:** `.controlcore/ux-captures/cc-c02/` —
`estacion-expandido.png`, `estacion-izquierdo-oculto.png`,
`estacion-derecho-plegado.png`, `estacion-paneles-ocultos.png`,
`estacion-{768,1920}-paneles-ocultos.png`; `ingenieria-expandido.png`,
`ingenieria-izquierdo-oculto.png`, `ingenieria-derecho-plegado.png`,
`ingenieria-paneles-ocultos.png`; y `views/` con las 8 vistas × 4 anchos.
**Limitaciones residuales:** advertencia de API documentada en §14.3 (fuera
del alcance frontend); en Ingeniería las tablas extensas del editor mantienen
desplazamiento horizontal cuando el espacio de trabajo es estrecho; las
etiquetas de equipos se ocultan en la vista general muy densa por diseño y
reaparecen al ampliar o seleccionar; validación de navegador de escritorio, sin
sustituir validación física. Aceptación definitiva: propietario.

---

**ControlCore — makeAutomatic**  
*Ingeniería, automatización y desarrollo de soluciones industriales.*
