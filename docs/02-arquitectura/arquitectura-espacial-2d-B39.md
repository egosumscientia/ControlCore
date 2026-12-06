# Arquitectura espacial 2D — B39.0

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Arquitectura y especificación de la estación espacial 2D
**Versión:** 1.8
**Estado:** Completado técnicamente — pendiente de aceptación formal (DEC-B39-001)
**Fase:** Fase VII — Estación espacial 2D
**Bloque:** B39.0 — exclusivamente documental y arquitectónico
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito y alcance

Este documento formaliza la arquitectura de una estación espacial 2D interactiva de ControlCore para aplicaciones académicas e industriales. La estación representa, genera y edita instalaciones, edificios, plantas y estaciones industriales, y vincula esa representación con la topología funcional, la simulación y el control existentes.

**B39.0 es exclusivamente documental y arquitectónico.** No modifica código funcional ni incorpora código todavía; define la estrategia para que B39.1 incorpore y adapte el núcleo gráfico propio compatible. No autoriza B39.1 ni realiza actividades físicas. Las afirmaciones de este documento describen arquitectura y criterios; no constituyen implementación, medición ni validación.

La estación espacial:

- Es una **representación**, no la fuente de verdad del comportamiento físico.
- **No sustituye** el núcleo determinista C++20, la autorización, el arbitraje, las protecciones ni la validación física.
- **No introduce** dependencias de nube, servicios externos, LLM ni componentes propietarios.
- **No duplica** capacidades ya implementadas en B6–B38.

## 2. Estado y evidencia verificable

### 2.1. Capacidades existentes en ControlCore

| Capacidad | Estado | Evidencia |
|---|---|---|
| Núcleo determinista, HAL y planta virtual | Implementado | B6–B21; `include/controlcore/`, `core/`, `tests/` |
| Siete familias y 16 variantes | Implementado | B7; `docs/04-modulos/modelos-motores-B7.md` |
| Control, protecciones, estados y comandos | Implementado | B14–B16; `docs/04-modulos/` |
| Configuración, auditoría y persistencia | Implementado | B17; PostgreSQL 18.7 verificado en B18 |
| Eventos, alarmas y diagnóstico | Implementado | B18; `api/service.py` |
| API FastAPI REST/WS y autenticación local | Implementado | B20; `api/main.py` (`/api/v1`, `/ws/v1`) |
| UI React 19 / TypeScript 5.8 / Vite 6 | Implementado | B20; `ui/src/App.tsx`, `ui/package.json` |
| Catálogo operativo de equipos y variantes | Aprobado | B22 v0.3; `docs/04-modulos/seleccion-componentes-B22.md` |
| Protocolos y plataformas virtuales ESP32/PLC | Implementado en alcance virtual | B19, B33–B38 |
| Validación virtual integral | Implementado | B21; `docs/05-validacion/validacion-integral-B21.md` |

### 2.2. Capacidades inexistentes en ControlCore

La inspección del árbol confirma que **no existe** módulo espacial, escena 2D, catálogo de símbolos, editor gráfico ni persistencia de planos en ControlCore. Las únicas coincidencias de «spatial» corresponden a comentarios matemáticos en modelos de motores. B39.1 no parte de cero: incorpora y adapta el núcleo gráfico propio de makeAutomatic descrito en §2.3. B39.2–B39.7 construyen sobre esa base; solo desarrollan lo ausente y reimplementan lo técnicamente incompatible.

### 2.3. Evidencia del núcleo gráfico reutilizable E-39-01

El núcleo gráfico E-39-01 es **desarrollo propio de makeAutomatic**, sin avisos de terceros en los seis módulos verificados. Su reutilización selectiva fue autorizada el 2026-12-05. En el repositorio de origen, la copia se conserva byte a byte con SHA-256; la procedencia, el commit y las rutas exactas se registran en `DEC-B39-001` §5. B39.1 incorporará una copia adaptada, renombrada y desacoplada, no una dependencia entre productos. B39.0 no incorpora todavía ese código.

Capacidades implementadas y verificadas en el núcleo reutilizable:

- **Geometría afín:** traslación, rotación, escala, composición, aplicación, inversión, huellas rectangulares y poligonales, cajas envolventes, intersección, contención, área, punto en polígono/contorno y distancia a segmento/polilínea.
- **Escena:** validación de documento, resolución de matrices de marcos, construcción de escena resuelta, agregados, umbrales LOD, firmas de elemento y diferencias entre escenas.
- **Renderizado SVG/DOM:** índice espacial, capas ordenadas, símbolos por referencia, recorte por viewport, agregación por densidad, virtualización, reutilización de nodos, parcheo incremental, lotes de canalizaciones, etiquetas anticolisión, hit testing, foco y región viva ARIA.
- **Componente:** viewport con ajuste, zoom anclado, paneo, centrado y navegación por planta; selección única; teclado; arrastre para mover; `Mayús+arrastre` para redimensionar; eventos de inicio, cambio y fin de edición; actualización incremental.
- **Símbolos:** catálogo declarativo con 18 símbolos, primitivas, radio de impacto, anillo de estado y precedencia de resolución con reserva.
- **Accesibilidad y estilos:** foco visible, contraste, `forced-colors`, movimiento reducido, estado no solo por color y etiquetas ARIA.

Brechas verificadas del núcleo reutilizable:

- No incluye rotación con tirador, selección múltiple, marquesina, rejilla magnética ni edición de canalizaciones. La especificación de edición documenta deshacer/rehacer con pila de 50 estados, pero el componente reutilizable **no** lo implementa.
- No incluye puertos, validación de conectividad eléctrica/mecánica/de comunicación, catálogo industrial, topología funcional ni integración con el control.
- No incluye persistencia PostgreSQL, revisiones, bundles, API de escenas, telemetría de ControlCore, alarmas, escenarios, multieje ni plataformas ESP32/PLC.
- Usa metros y una convención y-abajo de SVG; ControlCore usa milímetros y modelo y-arriba. La adaptación se concentra en el adaptador de viewport.
- Su vocabulario de dominio y sus contratos son específicos del producto de origen; no se trasladan.

Mediciones del núcleo de referencia: escenas de 0,8 MB y 4,69 MB con p95 de render inicial de 36,9 ms y 32 ms, pan/zoom de 3,8–9 ms y heap de 12,5–60,1 MiB en un equipo de desarrollo comparable. Son evidencia de viabilidad del código reutilizado, **no mediciones de ControlCore**. Los presupuestos de §17 son objetivos a verificar en B39.1–B39.7.

## 3. Principios de arquitectura

1. **Representación ≠ topología ≠ física ≠ control.** La geometría describe dónde se dibuja algo; la topología funcional describe qué está conectado y con qué rol; la simulación describe el comportamiento físico; el control ejecuta comandos y protecciones. Ninguna capa se deduce implícitamente de otra.
2. **La edición geométrica no altera la topología funcional ni el comportamiento físico.** Mover, rotar o redimensionar un símbolo solo cambia su transformación espacial. Reasignar un puerto o una conexión es una operación explícita, validada y registrada.
3. **El núcleo permanece independiente.** El núcleo C++20 no conoce escenas, símbolos ni PostgreSQL. La estación consume la API existente y no accede a la base de datos ni al núcleo.
4. **Una sola vía de mando.** Todo comando iniciado desde la estación pasa por la API, la autorización, el arbitraje y las protecciones existentes. La estación no crea setpoints, no habilita etapas de potencia ni anula enclavamientos.
5. **Ausencia de datos no es cero.** Las magnitudes ausentes, obsoletas, inválidas o desconocidas se muestran como tales; nunca se sustituyen por valores ficticios.
6. **Determinismo y trazabilidad.** Documentos canónicos, digests SHA-256, revisiones inmutables y operaciones auditables.
7. **Autonomía con reutilización efectiva.** Se reutiliza y adapta código propio compatible de makeAutomatic; se renombra, desacopla y valida. No se trasladan nombres, identificadores ni contratos al producto, no se crean dependencias entre productos y no se usan nube, servicios externos ni LLM.
8. **KISS, DRY y YAGNI.** Se reutiliza lo existente; no se crean capas, clases ni contratos sin responsabilidad demostrada. No se implementan capacidades futuras fuera de alcance.
9. **Accesibilidad y seguridad desde el diseño.** Estado nunca solo por color; contenido no ejecutable; validación y autorización en servidor.
10. **La estación no es una función de seguridad.** No se declara PL/SIL, conformidad ni aptitud industrial por su interfaz gráfica.

## 4. Estrategia de reutilización efectiva y adaptación selectiva

### 4.1. Estrategia preferente

B39.1 **incorporará y adaptará efectivamente** el núcleo gráfico propio de makeAutomatic. La reutilización de código compatible es la estrategia preferente; la reimplementación se reserva para aquello cuya incompatibilidad técnica esté demostrada. La adaptación no crea dependencias entre productos: el código se copia al repositorio de ControlCore, se renombra y se valida con pruebas propias.

La autonomía se preserva en el producto: no se trasladan nombres de producto, espacios de nombres, identificadores, contratos, eventos, clases CSS, literales de almacenamiento, cadenas de interfaz ni vocabularios de dominio. La procedencia se conserva únicamente como registro interno de trazabilidad y atribución.

### 4.2. Inventario de reutilización

| ID | Implementación reutilizable | Capacidades | Adaptación en ControlCore |
|---|---|---|---|
| R-GEO-01 | Módulo de geometría afín | Traslación, rotación, escala, composición, inversión, huellas, cajas, intersección, contención, área y distancias | Copia adaptada; namespace propio; metros → milímetros; pruebas de caracterización |
| R-SCENE-01 | Validador y resolvedor de escena | Validación, matrices de marcos, agregados, LOD, firmas y diferencias | Adaptar al contrato `controlcore.scene/1` y al vocabulario industrial |
| R-RENDER-01 | Renderizador SVG/DOM | Índice espacial, capas, símbolos, recorte, agregación, virtualización, pooling, parcheo, hit testing, ARIA | Copia adaptada; renombrar clases, eventos y CSS; inyectar catálogo propio; y-arriba |
| R-COMP-01 | Componente de viewport e interacción | Ajuste, zoom anclado, paneo, selección única, teclado, mover, redimensionar, eventos de edición, actualización incremental | Envolver en React; renombrar API/eventos; ampliar edición en B39.3 |
| R-SYM-01 | Catálogo y resolución de símbolos | 18 símbolos declarativos, primitivas, anillo de estado, precedencia y reserva | Reemplazar catálogo por ≥ 66 símbolos industriales; conservar el motor |
| R-CSS-01 | Hoja de estilos del núcleo | Capas, foco, contraste, `forced-colors`, movimiento reducido | Renombrar prefijos y tokens; revisar identidad visual |
| R-DOM-01 | Adaptador de escena de dominio | Separación entre dominio, documento y escena; generación y mapeo | Reutilizar el patrón; escribir el adaptador B7/B22 de ControlCore |
| R-PATCH-01 | Actualización incremental | `patchItems`, actualización de geometría, reconstrucción de índice al terminar el gesto | Reutilizar para telemetría y edición; añadir coalescencia y frescura |

No se identificó código reutilizable de persistencia PostgreSQL, bundles, API de escenas, telemetría, alarmas, escenarios, multieje ni plataformas en el núcleo gráfico. Esas capacidades se implementan en B39.5/B39.6, reutilizando los contratos y servicios existentes de ControlCore.

### 4.3. Reglas de adaptación

1. **Copia con procedencia.** El código adaptado se incorpora en `ui/src/spatial/vendor/` con un archivo de procedencia, commit, rutas, SHA-256 y titularidad. No se usa submódulo, paquete remoto, `import` entre repositorios ni acceso de red.
2. **Renombrado completo.** Namespace, clases, funciones exportadas, eventos, atributos `data-*`, clases CSS, claves de almacenamiento y literales de contrato se renombran al espacio de ControlCore. El producto no conserva identificadores del origen.
3. **Desacoplamiento de dominio.** Se elimina el vocabulario específico del producto de origen. El catálogo, la escena y los vínculos se inyectan desde ControlCore; el núcleo no conoce el dominio eléctrico.
4. **Unidades y ejes.** La geometría se adapta a milímetros enteros y modelo y-arriba. La inversión de y se aplica una sola vez en el adaptador de viewport, con pruebas de ida y vuelta.
5. **Contratos propios.** Los validadores se adaptan a `controlcore.spatial/1`, `controlcore.scene/1`, `controlcore.symbols/1` y `controlcore.spatial.bundle/1`. Ningún contrato del origen se conserva.
6. **Sin regresiones.** Antes de adaptar se añaden pruebas de caracterización sobre el comportamiento reutilizado; después se comparan resultados. Los cambios de comportamiento deben ser intencionales, documentados y aprobados.
7. **Inyección y ciclo de vida.** El componente se monta en un contenedor React, recibe escena, símbolos y fuentes de datos por propiedades, y libera listeners, observadores y temporizadores al desmontar.
8. **Licencia y atribución.** El titular es makeAutomatic y no hay avisos de terceros en los módulos verificados. Se conserva la procedencia; cualquier activo de terceros requerirá revisión legal y atribución obligatoria.

### 4.4. Desarrollo nuevo y reimplementación justificada

Se reimplementa únicamente aquello cuya incompatibilidad con el núcleo reutilizable esté demostrada. Lo que no existe en el núcleo se desarrolla nuevo y se declara como tal. En ambos casos se cita la causa.

- Contratos, validadores, canonicalización y migraciones propias de ControlCore.
- Adaptador de escena industrial B7/B22 y catálogo de ≥ 66 equipos.
- Puertos y validación de conectividad eléctrica, mecánica y de comunicación.
- Envoltura React/TypeScript y host de la UI.
- Rotación, selección múltiple, marquesina, snapping, alineación, edición de rutas y deshacer/rehacer.
- Adaptador de telemetría, alarmas, protecciones y comandos de ControlCore.
- Persistencia PostgreSQL, revisiones, bundles, importación/exportación.
- Escenarios, multieje, plataformas ESP32/PLC y pruebas de aceptación.

El inventario de §4.2 y las pruebas de B39.1 verifican que se incorporan R-GEO-01, R-SCENE-01, R-RENDER-01, R-COMP-01, R-SYM-01, R-CSS-01 y R-PATCH-01, y que solo se reimplementa lo justificado.

## 5. Separación de capas

```
┌─────────────────────────────────────────────────────────────┐
│ 4. CONTROL (B13–B21)                                        │
│    comandos, autorización, arbitraje, protecciones, alarmas │
└───────────────▲──────────────────────────────┬──────────────┘
                │ estados/magnitudes (solo lectura)
                │ comandos (vía API existente)
┌───────────────┴──────────────────────────────▼──────────────┐
│ 3. SIMULACIÓN (B6–B12, B33–B38)                             │
│    planta, periféricos, escenarios, plataformas virtuales   │
└───────────────▲──────────────────────────────┬──────────────┘
                │ telemetría/escenarios         │ bindings funcionales
┌───────────────┴──────────────────────────────▼──────────────┐
│ 2. TOPOLOGÍA FUNCIONAL (referencias, no duplicación)        │
│    equipo ↔ rol ↔ eje ↔ controlador ↔ protección ↔ carga    │
└───────────────▲──────────────────────────────┬──────────────┘
                │ bindings declarativos         │ validación
┌───────────────┴──────────────────────────────▼──────────────┐
│ 1. GEOMETRÍA ESPACIAL (controlcore.spatial/1)               │
│    marcos, colocaciones, rutas, capas, anotaciones          │
└─────────────────────────────────────────────────────────────┘
```

Reglas de frontera:

- **Geometría → topología:** solo mediante `bindings` explícitos; una colocación sin binding es válida como layout.
- **Topología → simulación/control:** mediante los contratos existentes de B14–B21; la estación no crea ni modifica modelos físicos.
- **Simulación/control → geometría:** solo lectura para representar estados; nunca escribe en la escena.
- **Persistencia:** la API es la única propietaria; la UI no accede a PostgreSQL.
- **Núcleo:** no depende de la estación en ningún sentido.

La topología funcional **no se duplica** en la escena. La escena almacena referencias (`functional_id`, `connection_ref`) y la API resuelve su validez contra el modelo funcional existente. Si una referencia deja de existir, la escena queda marcada como inconsistente; no se inventa un reemplazo.

## 6. Visión de componentes

| Componente | Ubicación propuesta | Responsabilidad |
|---|---|---|
| `ControlCoreSpatial2D` | `ui/src/spatial/ControlCoreSpatial2D.tsx` | Componente React de representación e interacción |
| Núcleo adaptado | `ui/src/spatial/vendor/` | Copia renombrada y adaptada de geometría, escena, renderizador, componente, símbolos y estilos |
| Renderizador | `ui/src/spatial/render/svg-renderer.ts` | Dibujo SVG, capas, LOD, recorte y parcheo |
| Modelo de escena | `ui/src/spatial/model/` | Tipos, validación, transformaciones y canonicalización en cliente |
| Editor | `ui/src/spatial/editor/` | Comandos, snapping, selección, asas y deshacer/rehacer |
| Adaptador de datos | `ui/src/spatial/adapters/` | Telemetría, alarmas, topología y comandos |
| Catálogo | `ui/src/spatial/catalog/` | Símbolos, equipos y puertos |
| Persistencia | `api/spatial/` y migraciones PostgreSQL | Escenas, revisiones, importación/exportación |
| Contratos | `docs/02-arquitectura/contratos-espaciales-B39.md` | Definición normativa versionada |

La UI mantiene el shell, la autenticación, los paneles existentes y el cliente API. La estación se integra como una sección más, con permisos por rol. No se crea una segunda aplicación ni un segundo sistema de autenticación.

## 7. Contratos

La especificación normativa completa está en `docs/02-arquitectura/contratos-espaciales-B39.md`.

| Contrato | Responsabilidad | Persistencia |
|---|---|---|
| `controlcore.spatial/1` | Documento de autoría: marcos, colocaciones, rutas, capas, anotaciones y bindings declarativos | Fuente de verdad espacial |
| `controlcore.scene/1` | Escena resuelta para renderizado: transformaciones mundiales, bounds, LOD, diagnósticos y estadísticas | Derivada; caché permitida, nunca fuente de verdad |
| `controlcore.symbols/1` | Catálogo declarativo de símbolos, puertos, LOD, estados y metadatos | Versionado; snapshot dentro del bundle |
| `controlcore.spatial.bundle/1` | Contenedor portátil con manifiesto, documentos, activos, checksums y referencias de escenario | Importación/exportación atómica |

Reglas comunes:

- Versión mayor en el literal (`/1`); una versión mayor desconocida se rechaza.
- Campos obligatorios estrictos; extensiones aditivas desconocidas se conservan pero no se interpretan.
- Sin código ejecutable, sin expresiones, sin macros, sin acceso a red.
- IDs estables e inmutables; nunca se reutiliza un ID para otro objeto.
- Validación en cliente para experiencia y en servidor para autoridad.

## 8. Componente `ControlCoreSpatial2D`

### 8.1. API pública propuesta

```ts
export type SpatialMode = "view" | "operate" | "edit" | "simulate";

export interface ControlCoreSpatial2DProps {
  scene: SpatialDocument;          // inmutable; el host posee la revisión
  symbols: SymbolCatalog;
  mode: SpatialMode;
  selection: SpatialSelection[];
  viewport?: ViewportState;
  telemetry?: TelemetrySource;
  alarms?: AlarmSource;
  topology?: FunctionalTopologyPort;
  onSelectionChange?(selection: SpatialSelection[]): void;
  onViewportChange?(viewport: ViewportState): void;
  onSceneCommit?(next: SpatialDocument, change: SceneChange): void;
  onCommandIntent?(intent: SpatialCommandIntent): void;
  onDiagnostic?(diagnostic: SpatialDiagnostic): void;
}
```

Reglas:

- El componente **no** llama a `fetch`, no conoce tokens y no accede a PostgreSQL ni al núcleo.
- La escena es inmutable. Toda edición produce una nueva escena y un `SceneChange`; el host decide si la persiste.
- La selección y el viewport pueden ser controlados o no controlados; el host puede imponerlos.
- Los comandos se emiten como intención; el host los traduce a la API existente.
- El renderizador se inyecta tras una interfaz; el componente no depende de SVG en su API pública.
- Los errores de validación se emiten como diagnósticos estructurados, no como cadenas sueltas.
- El componente funciona sin telemetría, sin topología y sin persistencia (modo layout).

### 8.2. Modos

| Modo | Geometría | Telemetría | Comandos | Uso |
|---|---|---|---|---|
| `view` | Solo lectura | Visible | No | Supervisión pasiva |
| `operate` | Solo lectura | Visible | Sí, vía API y B16 | Operación autorizada |
| `edit` | Edición | Visible, sin acciones | **Deshabilitados** | Edición de layout |
| `simulate` | Solo lectura | Visible | Directivas de escenario vía API de laboratorio | Ensayos reproducibles |

El cambio de modo es explícito y visible. Nunca se pasa de `edit` a `operate` por una interacción gráfica. Las asas de edición no existen en `operate`; los controles de mando no existen en `edit`.

### 8.3. Estado y ciclo de vida

- El host posee la escena, la selección persistente y la revisión.
- El componente posee el viewport efímero (salvo control externo), el hover, el arrastre en curso y las guías de snapping.
- El renderizador mantiene un grafo de escena propio y parchea nodos; React no re-renderiza la escena completa por cada frame.
- La telemetría se coalesce por `requestAnimationFrame`; se descartan frames antiguos por secuencia.
- Al desmontar se cancelan suscripciones, temporizadores y observadores; no quedan listeners globales.
- La escena se valida al entrar; una escena inválida se muestra en modo diagnóstico, no se intenta corregir silenciosamente.

## 9. Modelo de representación y generación

### 9.1. Unidades y coordenadas

- Longitudes en **milímetros enteros**; ángulos en grados con hasta tres decimales.
- Eje **x a la derecha**, eje **y hacia arriba** en el modelo; rotación positiva en sentido antihorario.
- El renderizador SVG aplica **una sola vez** la inversión de y (`screen_y = ty − scale·world_y`). El modelo nunca usa y hacia abajo.
- Origen del sitio en `(0, 0)`; cada marco tiene origen y rotación local; la matriz mundial es la composición desde la raíz.
- Profundidad máxima de marcos: 8. Sin ciclos. Un marco no puede ser padre de sí mismo.

### 9.2. Marcos y colocaciones

- Marcos: `site`, `building`, `level`, `area`, `station`. Cada uno delimita un ámbito; `level` representa una planta.
- Una colocación pertenece a un marco, tiene ancla, rotación, huella (`footprint`) y símbolo.
- La huella es local al ancla; la rotación gira alrededor del ancla.
- Una entidad funcional tiene como máximo una colocación primaria; las vistas adicionales se modelan como alias explícitos, no como duplicados silenciosos.
- Las entidades no colocadas se conservan con un motivo (`hidden`, `no_space`, `external`, `not_applicable`, `no_catalog`). Nunca se eliminan por no caber.

### 9.3. Generación

La estación puede generar layouts a partir de:

- plantillas de instalación (`site`, edificio, planta, sala eléctrica, banco de ensayo);
- catálogo de equipos y capacidades;
- topología funcional existente (equipos y ejes ya definidos);
- importación de un bundle;
- duplicación de una escena con nuevos IDs.

La generación es **determinista**: mismos insumos, misma escena, mismo digest. No inventa equipos que no estén en el catálogo ni conexiones que no estén en la topología. Los elementos generados sin ubicación se marcan como no colocados y se listan para decisión humana.

### 9.4. Escenas de referencia

- **S1:** 250 equipos, 500 rutas, 50 anotaciones, 3 niveles.
- **S2:** 1.000 equipos, 2.000 rutas, 200 anotaciones, 5 niveles.
- **S3:** 5.000 equipos, 10.000 rutas, 1.000 anotaciones, 10 niveles (estrés con virtualización).

## 10. Navegación, selección y edición

### 10.1. Navegación

- Paneo con arrastre en vacío, botón central o `Espacio` + arrastre; rueda con zoom anclado al puntero.
- Escala mínima 0,02 px/mm y máxima 8 px/mm; `fit` a escena, marco, nivel o selección.
- `0`/`Home`: ajustar; `+`/`−`: zoom; flechas: paneo; `PageUp`/`PageDown`: nivel anterior/siguiente.
- Minimapa opcional en B39.3, no requisito de B39.1.
- El viewport se conserva por escena y por usuario solo si el host lo decide; no se persiste en la escena.

### 10.2. Selección

- Clic simple; `Ctrl`/`Meta` + clic para múltiple; `Shift` + clic para rango; marquesina en vacío para selección por área.
- `Escape` limpia; `Tab`/`Shift+Tab` recorre el orden espacial; `Enter`/`Espacio` selecciona.
- La selección es una lista de referencias estables (`kind`, `id`), no de índices.
- Si una entidad desaparece, se elimina de la selección y se emite un diagnóstico; no se selecciona otra por proximidad.
- La selección no ejecuta comandos ni cambia el modo.

### 10.3. Edición

La base reutilizable R-COMP-01 ya implementa arrastre para mover, `Mayús+arrastre` para redimensionar, eventos de inicio/cambio/fin y actualización incremental del nodo. B39.3 conserva ese comportamiento y añade las capacidades ausentes:

Operaciones mínimas de B39.3:

- Mover, rotar (90° y libre con `Shift`), duplicar, eliminar y renombrar.
- Alinear, distribuir y agrupar; ordenar capas.
- Editar huella y ancla en el panel de propiedades; no se redimensiona un equipo arrastrando un asa.
- Añadir, mover y eliminar puntos de ruta; unir y separar rutas.
- Reasignar el extremo de una ruta a otro puerto mediante una operación explícita `rebind`, con validación de dominio y confirmación.
- Snapping a rejilla configurable (1, 10, 100 mm), a puertos (8 px) y a guías de alineación; ángulo a 15° con `Shift`.
- Deshacer/rehacer por comandos inversos, 100 pasos, agrupando un arrastre en una sola entrada; `Ctrl+Z`/`Ctrl+Shift+Z`.
- Toda operación produce un `SceneChange` con tipo, IDs afectados, antes/después y origen (`human`, `import`, `generation`).

### 10.4. Invariantes de edición

1. Mover o rotar no cambia `functional_id`, `connection_ref` ni ningún parámetro físico.
2. Cambiar una ruta no cambia la pertenencia de red funcional; solo cambia su geometría.
3. Un `rebind` de puerto es la única operación que puede proponer un cambio de conectividad; requiere validación y queda auditado.
4. Editar una entidad bloqueada o en una capa bloqueada se rechaza.
5. Editar una escena publicada crea una revisión de trabajo; no modifica la publicada.
6. Un cambio inválido no se aplica parcialmente: se rechaza completo y se informa.

### 10.5. Capas, escalas y LOD

- Capas: `structure`, `equipment`, `connection`, `annotation`, `overlay`, `diagnostic`; orden, visibilidad, bloqueo y opacidad.
- La capa no cambia la semántica; una ruta en la capa de equipos sigue siendo una ruta.
- Escala de impresión admitida como metadato (1:20, 1:50, 1:100); no altera coordenadas.
- LOD por escala de pantalla, con umbrales equivalentes a 0,35/0,8/2,5 px/m:
  - L0 `< 0,00035 px/mm`: agregados por marco y contornos.
  - L1 `0,00035–0,0008`: símbolos simplificados, sin etiquetas de área.
  - L2 `0,0008–0,0025`: símbolos completos, anillo de estado.
  - L3 `> 0,0025`: etiquetas, puertos, valores y detalles.
- La corrección a milímetros se verificó en B39.1: los umbrales iniciales en px/mm eran 1000 veces mayores y ocultaban los equipos en la vista completa; los valores anteriores conservan el comportamiento del núcleo reutilizado.
- El LOD nunca oculta una alarma activa ni un enclavamiento; esos indicadores se muestran en todas las capas y niveles.
- Las etiquetas usan una rejilla de anticolisión; el solapamiento se resuelve por prioridad (alarma > protección > estado > nombre).

## 11. Catálogo de equipos

El catálogo espacial es una **capa de presentación y conectividad**. No define límites eléctricos aprobados ni parámetros de control; esos provienen de B17, B22 y la configuración validada.

### 11.1. Motores: siete familias y dieciséis variantes

| Familia | Variantes | Entradas de catálogo |
|---|---|---|
| DC | PM, excitación independiente, shunt, serie | 4 |
| BLDC | trapezoidal | 1 |
| PMSM | SPM, IPM | 2 |
| Inducción | jaula, rotor bobinado | 2 |
| Síncrona | rotor excitado saliente, cilíndrica | 2 |
| Paso a paso | imán permanente, reluctancia variable, híbrido | 3 |
| SRM | mapa analítico, mapa tabulado | 2 |
| **Total** | | **16** |

Cada variante tiene una entrada de catálogo con símbolo, puertos eléctricos y mecánicos, rol funcional admitido y metadatos de compatibilidad. Las variantes que comparten envolvente pueden compartir símbolo base con insignia de variante; el catálogo sigue teniendo 16 entradas distintas.

### 11.2. Equipos asociados

| Categoría | Mínimo | Ejemplos |
|---|---|---|
| Accionamientos y variadores | 7 | puente H DC, inversor trifásico LV/HV, puente asimétrico SRM, driver de paso a paso, servo drive, VFD |
| Fuentes y potencia | 7 | AC/DC 24 V y 48 V, bus DC, fuente de campo, precarga, chopper de frenado, transformador |
| Sensores | 10 | encoder incremental/absoluto, resolver, Hall, corriente, tensión, PT1000, par, velocidad, posición/proximidad |
| Controladores | 5 | ESP32-S3, S7-1200 G2, híbrido PLC+ESP32, adaptador HIL, PLC virtual |
| Cargas | 8 | inercial, transportador, bomba/ventilador, dinamómetro, actuador lineal, freno, fricción, carga definida por usuario |
| Protecciones | 8 | fusible, magnetotérmico, contactor, relé térmico, sobretensión/subtensión, pérdida de fase, watchdog, relé de seguridad/STO |
| Conectividad | 5 | bornera, caja de unión, bandeja, conector, barra de tierra |
| **Total mínimo** | **66** | |

Las protecciones y el relé de seguridad son **representaciones**. Su presencia en la escena no certifica ninguna función de seguridad, no declara PL/SIL y no sustituye el análisis de riesgos ni la validación física.

### 11.3. Estructura de una entrada de catálogo

- `catalog_id`, `version`, `equipment_kind`, `label`, `family`, `variant`.
- `symbol_id` y variantes visuales.
- `ports[]`: `port_id`, `domain`, `connection_types[]`, `direction`, `max_connections`, `position_mm`.
- `functional_roles[]`: `motor`, `drive`, `supply`, `sensor`, `controller`, `load`, `protection`, `connectivity`.
- `compatibility`: familias, tensión/corriente como **metadatos**, protocolos.
- `metadata`: fabricante/referencia opcional, notas, fuente; nunca límites operativos aprobados.

## 12. Conectividad

### 12.1. Dominios y tipos

| Dominio | Tipos admitidos | Semántica espacial |
|---|---|---|
| Eléctrico | `power_ac`, `power_dc`, `control_signal`, `field`, `earth` | Ruta entre puertos eléctricos; no calcula redes ni coordinación de protecciones |
| Mecánico | `shaft`, `coupling`, `linear`, `mount`, `brake` | Acoplamiento entre puertos mecánicos; no simula par ni rigidez |
| Comunicación | `ethernet`, `modbus_rtu`, `modbus_tcp`, `profinet`, `opc_ua`, `spi`, `i2c`, `uart` | Enlace lógico entre controladores y dispositivos; no ejecuta protocolos |
| Contención | `cable_tray`, `conduit` | Infraestructura física; no es una conexión funcional |

### 12.2. Rutas

- Una ruta tiene ≥ 2 puntos, dominio, tipo, extremos y capa.
- Los extremos pueden ser `{equipment_id, port_id}` o `{frame_id, anchor_mm}` para terminaciones libres explícitas.
- `functional_connection_ref` es opcional; si existe, debe resolver a una conexión del modelo funcional.
- Una ruta no crea una red: la pertenencia a red, la protección y el comportamiento provienen del modelo funcional.
- Las rutas se dibujan ortogonales por defecto; se admiten segmentos libres. Los cambios de ruta no alteran la conectividad.

### 12.3. Validación

- El dominio y el tipo del puerto deben coincidir con la ruta.
- `max_connections` por puerto no se excede.
- No hay extremos huérfanos salvo `unconnected` explícito.
- Un acoplamiento mecánico no forma ciclos dentro de un mismo eje.
- Una comunicación punto a punto tiene exactamente dos extremos; un bus admite `multi_drop` declarado.
- Una referencia funcional inexistente marca la escena como inconsistente; no se repara automáticamente.
- La validación **no** afirma corrección eléctrica, mecánica ni de seguridad; solo coherencia estructural y de dominio.

### 12.4. Puerto de topología funcional

B39.4 implementará un puerto de solo lectura:

```ts
export interface FunctionalTopologyPort {
  listEquipment(): Promise<FunctionalEquipment[]>;
  validateBinding(binding: SpatialBinding): ValidationResult;
  listConnections(equipmentId: string): Promise<FunctionalConnection[]>;
  getTelemetrySchema(equipmentId: string): Promise<TelemetrySchema>;
}
```

El puerto se implementa en la UI/API sobre los contratos existentes; no se crea un segundo modelo de control. La estación no escribe topología sin una operación explícita y autorizada.

## 13. Dinámica, simulación y control

### 13.1. Vínculos declarativos

La escena contiene solo definiciones:

- `equipment`: `spatial_id` → `functional_id`, rol y referencia de catálogo.
- `telemetry`: `spatial_id` → cantidad, unidad, origen, agregación, `stale_after_ms`.
- `alarms`: `spatial_id` → origen/código, sin almacenar estados.
- `controls`: `spatial_id` → superficie de mando existente y comandos admitidos.

Nunca se almacenan valores, series, estados, alarmas ni resultados en la escena.

### 13.2. Flujo de datos

```
RuntimeService / WS existente
        │ snapshot + frames
        ▼
TelemetrySource (adaptador)
        │ coalescencia, secuencia, frescura
        ▼
SpatialBindingAdapter (mapa functional_id → spatial_id)
        │ parches por entidad
        ▼
Renderizador (texto, anillo, insignia, ARIA)
```

- Se reutiliza `/ws/v1/telemetry` y `/api/v1/state`; no se crea un canal de control nuevo.
- Para multiequipo se admite un `TelemetryFrame` agregado por la API en B39.5; el adaptador ignora campos desconocidos.
- Los frames fuera de secuencia o antiguos se descartan; no se acumulan colas sin límite.
- La actualización se limita a 20 Hz y se coalesce por frame de animación.
- `valid`, `stale`, `invalid` y `unknown` se conservan. Un valor ausente se muestra como «—» o «sin datos», nunca como 0.
- La frescura se evalúa con `stale_after_ms`; al superarse, el estilo cambia y la etiqueta ARIA lo declara.
- El estado visual **no** es una conclusión eléctrica ni una autorización de operación.

### 13.3. Alarmas y protecciones

- Las alarmas B18 se muestran por origen funcional: anillo, insignia, glifo y etiqueta; nunca solo color.
- El reconocimiento se realiza contra la API existente y requiere rol; la estación no resuelve alarmas por sí misma.
- Una protección enclavada se muestra como tal; la estación no la borra, no la reinicia y no la anula.
- El restablecimiento y el reinicio siguen el flujo B16/B17 existente.
- La estación puede enlazar al panel de alarmas y al control; no duplica su lógica.

### 13.4. Comandos

- Solo en modo `operate` o `simulate`.
- La intención incluye `spatial_id`, `functional_id`, comando, referencia y correlación.
- El host llama a `ApiClient` y muestra las etapas solicitada/validada/aceptada/ejecutada/verificada.
- La API y el núcleo vuelven a validar rol, estado, configuración y protecciones.
- No hay comandos por selección, por doble clic ni por arrastre.
- Un fallo de comunicación se muestra como tal; no se reintenta indefinidamente ni se simula éxito.
- En `edit` los controles de mando están deshabilitados y se explica por qué.

### 13.5. Simulación y fallas

- Los algoritmos de control (B14/B37) y los lazos existentes no se reimplementan ni se parametrizan desde la escena; la estación solo referencia el equipo, el eje o el grupo y muestra su estado.
- Los escenarios reutilizan B12/B21 y las APIs de laboratorio existentes.
- La escena solo guarda la referencia del escenario, la semilla, la base de tiempo y el conjunto de parámetros; no duplica el motor de simulación.
- Las fallas, perturbaciones y cargas se inyectan por la API existente; la escena las representa.
- La reproducibilidad exige mismo escenario, misma semilla, misma base de tiempo y misma revisión de escena.
- Los resultados de simulación no se presentan como mediciones físicas.

## 14. Escenarios y arquitecturas

- **Escenarios reproducibles:** referencia B12/B21 + parámetros + semilla + reloj virtual; digest de la escena y del escenario.
- **Multieje:** bindings a ejes y grupos B37; la estación muestra el grupo, el error de seguimiento y la parada ante falla; no implementa sincronización.
- **Arquitecturas virtuales:** A (ESP32-S3), B (S7-1200 G2), C (PLC + ESP32 híbrido), según B19/B33–B38. La escena muestra controladores, enlaces y estados; no crea lógica de plataforma.
- **Cambio de arquitectura:** explícito, con validación de bindings y revisión nueva; no se infiere por mover un controlador.
- **Escenarios de aceptación:** nominal, pérdida de comunicación, falla de sensor, protección térmica, parada de emergencia, recuperación y reinicio, y falla de persistencia.

## 15. Persistencia e interoperabilidad

### 15.1. Propiedad y esquema

La API es la única propietaria de la persistencia espacial. El núcleo no accede a PostgreSQL. Esquema propuesto (B39.6):

| Tabla | Contenido |
|---|---|
| `spatial_scene` | Identidad, nombre, estado (`draft`/`published`/`archived`), revisión actual, autor, fechas |
| `spatial_scene_revision` | `scene_id`, `revision`, `parent_revision`, `schema_version`, `document` JSONB, `document_sha256`, operación, actor, fecha, mensaje |
| `spatial_scene_head` | `scene_id`, `revision`, `version` para concurrencia optimista |
| `spatial_operation` | Operación append-only: tipo, actor, revisión, correlación, resultado |
| `spatial_symbol_catalog` | Catálogo y snapshot versionado con digest |

Las revisiones son inmutables; las operaciones son append-only; la proyección consultable es derivada y reconstruible. No se guardan valores de telemetría en estas tablas.

### 15.2. Guardado

1. Validar esquema, referencias, dominios y límites.
2. Canonicalizar y calcular SHA-256.
3. Bloquear la cabeza, verificar `If-Match`/versión esperada.
4. Insertar revisión, actualizar cabeza e insertar operación en una transacción.
5. Si algo falla, no queda revisión parcial.

Conflicto de versión → 409, sin sobrescritura silenciosa. El usuario debe reconciliar o crear una revisión nueva.

### 15.3. Importación/exportación

- Bundle `controlcore.spatial.bundle/1` con manifiesto, documentos, catálogo, activos y checksums.
- Importación **atómica**: valida todo antes de crear una revisión; cualquier error rechaza el bundle completo.
- Importar siempre crea una revisión nueva; nunca sobrescribe una existente.
- Exportación determinista: mismo contenido canónico → mismo digest.
- Límites: 32 MiB comprimido, 64 MiB descomprimido, 10.000 entidades, 20.000 rutas; se rechaza lo que exceda con diagnóstico.
- Sin rutas absolutas, sin enlaces simbólicos, sin `../`, sin ejecutables ni macros.

### 15.4. Migraciones y compatibilidad

- Migraciones versionadas y aditivas; sin pérdida silenciosa.
- Una versión mayor desconocida se rechaza; una extensión aditiva se conserva.
- La migración se prueba con escenas de referencia y con bundles exportados.
- Copia de seguridad y restauración siguen el procedimiento PostgreSQL de B17/B18/B20.

## 16. Seguridad, autorización y límites

### 16.1. Matriz de roles propuesta

| Acción | Operador | Técnico | Administrador |
|---|---|---|---|
| Ver escena y telemetría | Sí | Sí | Sí |
| Operar desde la estación | Sí, según B16 | Sí | Sí |
| Crear/editar borrador | No | Sí | Sí |
| Publicar revisión | No | Sí | Sí |
| Importar/exportar | No | Sí | Sí |
| Archivar/eliminar lógica | No | No | Sí |
| Gestionar catálogo de símbolos | No | No | Sí |

La matriz es una propuesta de B39.0; B39.6 la formaliza con la API y la auditoría. Los permisos de la UI no sustituyen la autorización del servidor.

### 16.2. Amenazas y mitigaciones

| Amenaza | Mitigación |
|---|---|
| XSS por etiquetas o símbolos | Símbolos declarativos con lista blanca; sin `script`, `foreignObject`, manejadores ni `href` externos; escape de texto |
| Ejecución de código en bundle | Sin ejecutables, macros ni expresiones; validación de tipos y límites |
| Zip-slip / bomba de descompresión | Normalización de rutas, rechazo de `..`/enlaces, límite de ratio y tamaño |
| Manipulación de revisión | SHA-256 canónico, verificación en lectura e importación, auditoría |
| Edición no autorizada | Roles, sesión, autorización en API, auditoría |
| Mando accidental desde el plano | Modos, sin comandos por selección, confirmación, prioridad de protecciones |
| Agotamiento de recursos | Límites de entidades, virtualización, cuotas y timeouts |
| Telemetría obsoleta interpretada como segura | Estado `stale`/`invalid`/`unknown` visible y ARIA; sin valores ficticios |
| Dependencia externa | Sin nube, sin servicios externos, sin LLM, sin fuentes remotas |

### 16.3. Límites explícitos

- La estación **no** es una función de seguridad ni una interfaz de parada de emergencia.
- La estación **no** sustituye la validación eléctrica, mecánica, térmica, EMC ni normativa.
- La estación **no** declara conformidad, PL/SIL ni aptitud industrial.
- La estación **no** calcula protecciones, redes eléctricas ni coordinación.
- La estación **no** autoriza energización ni pruebas físicas.

## 17. Presupuestos de rendimiento

Equipo de referencia: 4 núcleos a 2,5 GHz, 8 GB RAM, GPU integrada, 1920×1080, Chromium actual, PostgreSQL 18.7 local. Medición: 5 ejecuciones, p95, sin caché de desarrollo, con la misma escena y el mismo hardware. Los valores son **objetivos**, no resultados de B39.0.

| Métrica | S1 (250/500) | S2 (1.000/2.000) | S3 (5.000/10.000) |
|---|---|---|---|
| Render inicial p95 | ≤ 150 ms | ≤ 500 ms | ≤ 2.000 ms |
| Pan/zoom p95 por frame | ≤ 8 ms | ≤ 16 ms | ≤ 33 ms con virtualización |
| Hit test de selección p95 | ≤ 4 ms | ≤ 16 ms | ≤ 50 ms |
| Memoria heap | ≤ 40 MB | ≤ 120 MB | ≤ 400 MB |
| Nodos DOM simultáneos | ≤ 2.000 | ≤ 4.000 | ≤ 6.000 con agregación |
| Etiquetas visibles | ≤ 300 | ≤ 600 | ≤ 800 con anticolisión |

| Métrica adicional | Objetivo |
|---|---|
| Telemetría | 20 Hz y 1.000 bindings; parche p95 ≤ 16 ms; sin re-render completo de React |
| Frescura | Detección de `stale` dentro de `stale_after_ms` + 100 ms |
| Edición | Confirmación de arrastre ≤ 50 ms; deshacer/rehacer ≤ 30 ms; 100 pasos ≤ 5 MB |
| Importación | Bundle de 10 MB ≤ 5 s; error de validación ≤ 200 ms |
| Exportación | Determinista; mismo contenido → mismo SHA-256 |
| Persistencia | Guardado de 1 MB p95 ≤ 2 s; 1.000 revisiones paginadas ≤ 200 ms |
| Arranque del componente | ≤ 100 ms sin escena; ≤ 300 ms con catálogo de 66 símbolos |

Si un presupuesto no se cumple, B39.1/B39.7 debe registrar la desviación, la causa y la mitigación; no se ajusta el presupuesto retroactivamente sin aprobación.

## 18. Requisitos derivados y trazabilidad

Estos requisitos son **derivados de B39.0** y no modifican la línea base B2. Su incorporación formal requiere autorización; se registran aquí para trazabilidad y verificación.

| ID | Requisito | Traza | Etapa |
|---|---|---|---|
| REQ-B39-001 | Representar y editar instalaciones, edificios, plantas y estaciones en 2D. | RF-027; B39 | B39.1/B39.3 |
| REQ-B39-002 | Mantener separadas geometría, topología funcional, simulación y control. | SR-001–SR-014; ADR-001/006 | Todas |
| REQ-B39-003 | Versionar los cuatro contratos y rechazar versiones mayores desconocidas. | RNF-002; B39 | B39.2/B39.6 |
| REQ-B39-004 | Usar mm enteros, x-derecha/y-arriba y una única inversión en el renderizador. | B39 | B39.1/B39.2 |
| REQ-B39-005 | Soportar marcos anidados sin ciclos y colocaciones con transformación local. | B39 | B39.2 |
| REQ-B39-006 | Generar layouts deterministas desde plantillas, catálogo y topología. | B39 | B39.2 |
| REQ-B39-007 | Navegar con paneo, zoom anclado, ajuste y atajos. | B39 | B39.1 |
| REQ-B39-008 | Seleccionar simple, múltiple y por marquesina sin ejecutar comandos. | B39 | B39.1/B39.3 |
| REQ-B39-009 | Editar con movimiento, rotación, alineación, snapping y asas. | B39 | B39.3 |
| REQ-B39-010 | Deshacer/rehacer al menos 100 pasos con agrupación de arrastres. | B39 | B39.3 |
| REQ-B39-011 | Gestionar capas, visibilidad, bloqueo, orden y escalas. | B39 | B39.3 |
| REQ-B39-012 | Aplicar LOD sin ocultar alarmas ni enclavamientos. | B39 | B39.1/B39.3 |
| REQ-B39-013 | Cubrir siete familias, 16 variantes y ≥ 66 equipos asociados. | B7; B22 | B39.2/B39.4 |
| REQ-B39-014 | Modelar conexiones eléctricas, mecánicas y de comunicación con puertos. | B7; B19; B22 | B39.4 |
| REQ-B39-015 | No crear redes ni topología por una operación geométrica. | SR-002; B39 | B39.3/B39.4 |
| REQ-B39-016 | Vincular magnitudes, estados y frescura sin almacenar valores en la escena. | RF-027; RNF-005 | B39.5 |
| REQ-B39-017 | Mostrar alarmas y protecciones sin anularlas ni reiniciarlas. | SR-003; RF-015–RF-022 | B39.5 |
| REQ-B39-018 | Ejecutar comandos solo por la vía API/B16, con roles y etapas. | SR-001/SR-002; B16 | B39.5 |
| REQ-B39-019 | Reproducir escenarios con semilla y base de tiempo. | B12; B21 | B39.5 |
| REQ-B39-020 | Representar multieje y arquitecturas ESP32/PLC/híbridas virtuales. | B19; B37; B38 | B39.5 |
| REQ-B39-021 | Persistir escenas en PostgreSQL con revisiones inmutables y auditoría. | RNF-002/RNF-003; B17/B18 | B39.6 |
| REQ-B39-022 | Soportar concurrencia optimista y rechazo de sobrescritura. | RNF-002 | B39.6 |
| REQ-B39-023 | Importar/exportar bundles atómicos con SHA-256. | RNF-002 | B39.6 |
| REQ-B39-024 | Cumplir presupuestos de rendimiento y accesibilidad. | RNF-001; B39 | B39.1–B39.7 |
| REQ-B39-025 | Garantizar autonomía tecnológica con reutilización efectiva y sin dependencias entre productos. | B39 | Todas |
| REQ-B39-026 | No declarar seguridad, PL/SIL ni aptitud industrial por la estación. | SR-014; B5 | Todas |

## 19. Criterios de aceptación por etapa

### B39.0 — Arquitectura y especificación

Verificación documental realizada el 2026-12-06:

- [x] Cuatro contratos definidos con convenciones, esquemas, invariantes, canonicalización, validación y versionado.
- [x] Separación explícita entre geometría, topología funcional, simulación y control, con reglas de frontera.
- [x] Estrategia de reutilización efectiva, inventario R-GEO/R-SCENE/R-RENDER/R-COMP/R-SYM/R-CSS/R-PATCH y reglas de adaptación.
- [x] Inventario y regla que exigen a B39.1 incorporar el núcleo compatible y justificar toda reimplementación.
- [x] Componente `ControlCoreSpatial2D` con API, modos, estado y ciclo de vida.
- [x] Catálogo de siete familias, 16 variantes y ≥ 66 equipos asociados.
- [x] Conectividad eléctrica, mecánica, de comunicación y de contención con validación.
- [x] Integración dinámica con magnitudes, estados, alarmas, protecciones, algoritmos, cargas, perturbaciones y fallas.
- [x] Escenarios reproducibles, multieje y arquitecturas virtuales ESP32/PLC/híbridas.
- [x] Persistencia PostgreSQL con revisiones, integridad, importación y exportación.
- [x] Matriz de 26 requisitos derivados con trazabilidad y criterios por etapa.
- [x] Presupuestos de rendimiento y criterios cuantificables por etapa.
- [x] Plan maestro v0.33 con B39.0–B39.7, preservando B1–B38 y sus aceptaciones.
- [x] Sin código funcional, sin actividades físicas y sin autorización de B39.1.
- [x] Sin nombres, identificadores, contratos ni dependencias de origen en el producto; procedencia registrada en `DEC-B39-001` §5.
- [x] **Aceptación formal del responsable del proyecto — 2026-12-06.**

B39.0 queda **aceptado formalmente**. La aceptación habilita B39.1 y no autoriza B39.2.

### B39.1 — Componente gráfico autónomo

Criterios de cierre:

- API pública estable y documentada; sin acceso directo a API, base de datos o núcleo.
- Renderiza S1 y S2 con los presupuestos de §17.
- Navegación, selección simple y atajos verificados; la selección múltiple y la marquesina se verifican en B39.3.
- Renderizador sustituible; SVG/DOM como implementación primaria.
- Pruebas unitarias de geometría, viewport, hit test y recorte; pruebas de componente.
- Incorpora y adapta R-GEO-01, R-SCENE-01, R-RENDER-01, R-COMP-01, R-SYM-01, R-CSS-01 y R-PATCH-01; el inventario de §4.2 y la evidencia de B39.1 demuestran qué se reutilizó, qué se renombró, qué se reimplementó por incompatibilidad y qué se desarrolló por ausencia.
- Pruebas de caracterización antes/después de la adaptación; sin regresiones no documentadas.
- Sin nombres, identificadores, contratos ni dependencias de origen en el producto.

**Estado de implementación (2026-12-06):** completado técnicamente, pendiente de aceptación formal. Evidencia en `docs/05-validacion/validacion-B39.1.md`: núcleo adaptado en `ui/src/spatial/vendor/`, componente `ControlCoreSpatial2D`, demostrador aislado, 11 pruebas nuevas (18 en total), 31 comprobaciones de equivalencia, build de producción y presupuestos S1/S2 superados. Sin acceso a API, PostgreSQL ni núcleo; sin actividades físicas.

### B39.2 — Modelo espacial y catálogo

- Validadores de `spatial/1`, `scene/1` y `symbols/1` con casos válidos e inválidos.
- Round-trip canónico sin pérdida; digests estables.
- Cobertura 7/16 y ≥ 66 entradas de catálogo.
- Marcos, colocaciones, capas, rutas y anotaciones verificados.
- Generación determinista desde plantilla y catálogo.

**Estado de implementación (2026-12-06):** completado técnicamente, pendiente de aceptación formal. Evidencia en `docs/05-validacion/validacion-B39.2.md`: validadores de los tres contratos, canonicalización y SHA-256 con round-trip, catálogo de 66 entradas (7 familias, 16 variantes) y generación determinista; 17 pruebas nuevas (28 en total) y build superado.

### B39.3 — Estación gráfica y editor

- Conserva mover, redimensionar, eventos de edición y actualización incremental del núcleo adaptado.
- Operaciones de edición completas y rechazo de entidades/capas bloqueadas.
- Undo/redo de 100 pasos; agrupación de arrastre; límites de memoria.
- Snapping, guías, alineación y distribución verificados.
- LOD y etiquetas anticolisión; alarmas visibles en todos los niveles.
- Prueba de invariante: mover/rotar no altera `functional_id`, `connection_ref` ni parámetros.
- Accesibilidad: teclado, ARIA, contraste y movimiento reducido.

**Estado de implementación (2026-12-06):** completado técnicamente, pendiente de aceptación formal. Evidencia en `docs/05-validacion/validacion-B39.3.md`: editor integrado, selección múltiple, marquesina, snapping, rutas, capas y deshacer/rehacer de 100 pasos; 10 pruebas nuevas (45 en total).

### B39.4 — Equipamiento y conectividad

- Puertos y rutas de los tres dominios; validación de dominio, cardinalidad y ciclos.
- Integridad referencial con la topología funcional; referencias huérfanas detectadas.
- `rebind` explícito, validado y auditado.
- Ninguna operación geométrica crea, elimina o reconecta topología.
- Informe de cobertura de equipos y conexiones.

**Estado de implementación (2026-12-06):** completado técnicamente, pendiente de aceptación formal. Evidencia en `docs/05-validacion/validacion-B39.4.md`: puertos y rutas de los tres dominios, `FunctionalTopologyPort`, rebind validado, informe de cobertura y 4 pruebas nuevas (49 en total).

### B39.5 — Dinámica, simulación y control

- 1.000 bindings a 20 Hz con presupuesto de parche.
- Estados `valid/stale/invalid/unknown` visibles; sin valores ficticios.
- Alarmas y protecciones visibles; reconocimiento por API; sin anulación.
- Comandos solo por API/B16; prueba de rechazo en modo `edit` y sin rol.
- Escenarios reproducibles con misma semilla y digest.
- Multieje y arquitecturas A/B/C representados sin duplicar lógica.
- Prueba de que la estación no accede al núcleo ni a PostgreSQL.

**Estado de implementación (2026-12-06):** completado técnicamente, pendiente de aceptación formal. Evidencia en `docs/05-validacion/validacion-B39.5.md`: telemetría con frescura, alarmas, comandos por API, escenarios reproducibles, ejes/arquitecturas y 8 pruebas nuevas (57 en total).

### B39.6 — Persistencia e interoperabilidad

- Migraciones PostgreSQL y esquema de revisiones/cabeza/operaciones.
- Guardado atómico, conflicto 409 y auditoría.
- Importación atómica, rechazo de bundles inválidos y límites.
- Exportación determinista y verificación SHA-256.
- Restauración y migración probadas con escenas de referencia.
- Roles y autorización de publicación/importación/archivo.

**Estado de implementación (2026-12-06):** completado técnicamente, pendiente de aceptación formal. Evidencia en `docs/05-validacion/validacion-B39.6.md`: esquema PostgreSQL, revisiones inmutables, 409, auditoría, bundles atómicos y exportación determinista; 5 pruebas nuevas, una contra PostgreSQL real.

### B39.7 — Validación y aceptación integral

- Matriz completa REQ-B39-001–026 con evidencia.
- Presupuestos S1/S2/S3 medidos y registrados; desviaciones justificadas.
- Regresión de UI, API, PostgreSQL y Playwright.
- Escenarios nominal, falla, pérdida de comunicación, protección, recuperación y persistencia.
- Revisión de seguridad: XSS, bundle malicioso, permisos y replay.
- Confirmación de que no se declara seguridad, PL/SIL ni aptitud industrial.
- Aceptación formal del responsable del proyecto.

**Estado de implementación (2026-12-06):** B39.7 completado técnicamente, pendiente de aceptación formal. Evidencia en `docs/05-validacion/validacion-B39.7.md`: matriz de 26 requisitos, S1/S2/S3, seguridad y regresión; Fase VII cerrada técnicamente.

## 20. Dependencias, riesgos y pendientes

### 20.1. Dependencias

- B3/B4: arquitectura y diseño técnico.
- B7/B22: familias, variantes y catálogo operativo.
- B13–B21: control, protecciones, configuración, diagnóstico, comunicaciones y API/UI.
- B17/B18/B20: PostgreSQL, auditoría, eventos y alarmas.
- B33–B38: multieje, plataformas y protocolos virtuales.
- B39.0 para B39.1; B39.1/B39.2 para B39.3; B39.3/B39.4 para B39.5; B39.2/B39.4 para B39.6; todas para B39.7.

### 20.2. Riesgos

| Riesgo | Impacto | Mitigación |
|---|---|---|
| La estación se convierte en un CAD/SCADA fuera de alcance | Alto | Alcance acotado; sin edición de sólidos, sin cálculo eléctrico, sin SCADA |
| Duplicar la topología funcional | Alto | Solo referencias y bindings; validación contra el modelo existente |
| Rendimiento SVG a gran escala | Medio | Índice espacial, recorte, agregación, virtualización y renderizador sustituible |
| Telemetría obsoleta interpretada como segura | Alto | Estados visibles, ARIA, sin valores ficticios, límites documentados |
| Edición que altera el control | Alto | Modos, invariantes, `rebind` explícito y pruebas |
| Complejidad de undo/redo | Medio | Comandos inversos, transacciones y límites |
| Conflictos de persistencia | Medio | Concurrencia optimista y revisión nueva |
| Bundle malicioso | Alto | Validación, lista blanca, límites, checksums y auditoría |
| Reutilización incompleta o copia no adaptada | Alto | Matriz de Reutilización, renombrado completo, pruebas de caracterización y revisión en B39.1/B39.7 |
| Falsa sensación de seguridad | Alto | Avisos, límites y separación de validación física |

### 20.3. Decisiones abiertas no bloqueantes

- Formato de compresión del bundle (ZIP frente a tar+zstd).
- Multiplexación de telemetría multiequipo en la API.
- Publicación por rol Técnico o Administrador (propuesta: Técnico publica; Administrador archiva).
- Reutilización de símbolo base con insignia frente a símbolo por variante.
- Exportación a PDF/impresión (fuera de B39.0).
- Futuro 3D (fuera de alcance; no se implementa).

## 21. Referencias

- `docs/07-roadmap/plan-maestro.md` v0.32.
- `docs/02-arquitectura/arquitectura-software.md`.
- `docs/02-arquitectura/contratos-espaciales-B39.md`.
- `docs/06-decisiones/decision-B39-001-arquitectura-espacial.md`.
- `docs/04-modulos/modelos-motores-B7.md`.
- `docs/04-modulos/seleccion-componentes-B22.md`.
- `docs/04-modulos/aplicacion-B20.md`.
- `docs/04-modulos/configuracion-B17.md`.
- `docs/04-modulos/diagnostico-B18.md`.
- `docs/04-modulos/comunicaciones-B19.md`.
- `docs/05-validacion/validacion-integral-B21.md`.
- `docs/05-validacion/validacion-B39.1.md`.

## 22. Historial

- **1.0 — 2026-12-06 — B39.0:** arquitectura inicial de la estación espacial 2D; separación geometría/topología/simulación/control; estrategia de reutilización autónoma; cuatro contratos; componente React/TypeScript; catálogo 7/16 y ≥ 66 equipos; conectividad; dinámica; escenarios; persistencia PostgreSQL; seguridad; presupuestos de rendimiento; 26 requisitos derivados y criterios por etapa. Documental; sin código funcional ni actividades físicas.
- **1.1 — 2026-12-06 — Corrección de estrategia de reutilización:** se sustituye la reimplementación conceptual por reutilización efectiva y adaptación selectiva del núcleo gráfico propio de makeAutomatic; inventario R-GEO/R-SCENE/R-RENDER/R-COMP/R-SYM/R-CSS/R-PATCH; reglas de renombrado, unidades, ejes, contratos, procedencia y pruebas; brechas verificadas y reimplementación justificada. B39.1 deberá incorporar el código compatible; B39.0 permanece pendiente de aceptación formal.
- **1.8 — 2026-12-06 — B39.7:** validación integral, matriz de 26 requisitos, presupuestos S1/S2/S3 y cierre técnico de la Fase VII; pendiente de aceptación formal.
- **1.7 — 2026-12-06 — B39.6:** persistencia PostgreSQL, concurrencia optimista, auditoría e interoperabilidad de bundles; B39.6 pendiente de aceptación formal.
- **1.6 — 2026-12-06 — B39.5:** telemetría, alarmas, comandos por API, escenarios y representación de ejes/arquitecturas; B39.5 pendiente de aceptación formal.
- **1.5 — 2026-12-06 — B39.4:** conectividad estructural, puerto funcional de solo lectura, rebind e informe; B39.4 pendiente de aceptación formal.
- **1.4 — 2026-12-06 — B39.3:** editor integrado, selección múltiple y marquesina, snapping, rutas, capas y deshacer/rehacer; B39.3 pendiente de aceptación formal.
- **1.3 — 2026-12-06 — B39.2:** validadores completos, canonicalización SHA-256, catálogo de 66 entradas y generación determinista; 17 pruebas nuevas (28 en total); B39.2 pendiente de aceptación formal.
- **1.2 — 2026-12-06 — B39.0 aceptado y B39.1 implementado:** aceptación formal de B39.0; apertura de B39.1; núcleo adaptado y componente `ControlCoreSpatial2D`; demostrador aislado; corrección de umbrales LOD a px/mm; 11 pruebas nuevas (18 en total), 31 comprobaciones de equivalencia, build y presupuestos S1/S2 superados. B39.1 pendiente de aceptación formal; B39.2 no autorizado.

---

**ControlCore — makeAutomatic**
**Arquitectura espacial 2D — B39.0–B39.7 — v1.8**
