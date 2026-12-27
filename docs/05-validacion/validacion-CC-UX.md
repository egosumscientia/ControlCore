# Validación CC-UX — Renovación integral del frontend

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Versión:** 1.0  
**Estado:** Completado técnicamente — aceptación definitiva pendiente del propietario  
**Fecha:** 2026-12-26  
**Línea base:** `a0e818c` (CC-UX-03B)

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
- **Riesgos de mantenibilidad pendientes:** el archivo
  `ui/src/spatial/vendor/SHA256SUMS` ya no reflejaba las adaptaciones previas de
  CC-UX-03/03B a `renderer.js` (precedente conservado); la nomenclatura X/Y de
  CC-P08 existe en `PortfolioPanel` y no en el documento espacial persistido.

---

**ControlCore — makeAutomatic**  
*Ingeniería, automatización y desarrollo de soluciones industriales.*
