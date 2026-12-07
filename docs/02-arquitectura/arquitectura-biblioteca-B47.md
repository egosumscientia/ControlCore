# Arquitectura de la biblioteca de componentes industriales dinámicos — B47

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Arquitectura y especificación de la Fase X
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fase:** Fase X — Biblioteca de componentes industriales dinámicos
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito

B47 convierte la estación espacial 2D de B39 en un entorno de representación
dinámica de máquinas industriales gobernado por los modelos físicos, la
simulación y el control de ControlCore. La estación **representa**; no calcula
física, no sustituye protecciones y no declara aptitud industrial.

## 2. Auditoría focalizada de capacidades

| Capacidad existente | Ubicación | Reutilización B47 |
|---|---|---|
| Catálogo de 66 símbolos y 7 familias/16 variantes | `ui/src/spatial/catalog.ts` | Se conserva; se amplía con nuevos componentes |
| Renderizador SVG/DOM con capas, LOD, parcheo y accesibilidad | `ui/src/spatial/vendor/core/renderer.js` | Se extiende con transformaciones visuales y flujo |
| Escena resuelta y adaptador | `ui/src/spatial/scene-builder.ts` | Se reutiliza sin cambios de contrato |
| Editor espacial, historial y snapping | `ui/src/spatial/editor.ts` | Se reutiliza; se añaden inserción y conexión |
| Telemetría con frescura y alarmas | `ui/src/spatial/dynamics.ts` | Se reutiliza; se añade animación |
| Validación y canonicalización | `ui/src/spatial/validation.ts`, `contracts.ts` | Se extiende de forma aditiva |
| API y persistencia PostgreSQL | `api/spatial_contract.py`, `api/spatial_store.py` | Se reutiliza; se preservan campos aditivos |
| Motor de informes B40 | `api/report_engine.py`, `report_export.py` | Se reutiliza; se añade familia espacial |
| Modelos y aplicaciones B43 | `api/application_engine.py`, núcleo | Solo lectura; no se duplican ecuaciones |
| Runtime SFC y secuencias B45 | `api/sequence_engine.py` | Solo referencias; no se modifica |

**Brechas identificadas:** componentes industriales reconocibles; puertos
hidráulicos y neumáticos; vinculación de propiedades visuales; animación
determinista; composición con relaciones cinemáticas explícitas; interfaz de
biblioteca e inspector; proyectos demostrativos; evidencia gráfica en informes.

## 3. Principios

1. **Representación ≠ topología ≠ física ≠ control.** La geometría indica dónde
   se dibuja; la topología qué está conectado; la simulación cómo se comporta;
   el control qué se ejecuta. Ninguna capa se deduce de otra.
2. **La animación es visual.** No modifica estados, telemetría, resultados
   físicos ni el ciclo de control.
3. **Determinismo.** La animación depende del tiempo de simulación, no del reloj
   de pared ni de aleatoriedad. Misma entrada y mismo instante → mismo resultado.
4. **Ausencia de datos no es cero.** Sin lectura válida no se inventa movimiento;
   se conserva el último valor válido o se detiene y se marca la calidad.
5. **Contratos aditivos.** Los documentos y símbolos existentes conservan forma y
   digest. Los campos nuevos son opcionales y desconocidos se conservan.
6. **Reutilización efectiva.** Se extienden B39/B40; no se crea un segundo
   catálogo, renderizador, editor, motor de simulación ni motor de informes.
7. **Sin dependencias entre productos.** Todo reside en ControlCore.

## 4. Capas y fronteras

```
CONTROL (B13–B21)  ← solo lectura de estados, comandos por API/B16
     ▲
SIMULACIÓN / MODELOS (B6–B12, B43–B45) ← magnitudes y estados
     ▲
COMPOSICIÓN FUNCIONAL (B47.4) ← relaciones explícitas, no inferidas de rutas
     ▲
GEOMETRÍA + CATÁLOGO (B39, B47.1) ← colocaciones, puertos, símbolos
     ▲
ANIMACIÓN + PRESENTACIÓN (B47.3/B47.5) ← parches visuales, sin escritura
```

Reglas de frontera:

- Una ruta gráfica no crea comportamiento físico. Solo una `relation` explícita
  con `source: "explicit_model"` define acoplamiento cinemático.
- La animación lee telemetría y relaciones; nunca escribe en el documento, la
  API de control ni la base de datos.
- La UI no accede a PostgreSQL ni al núcleo.
- El núcleo C++20 y el runtime SFC no se modifican.

## 5. Catálogo industrial (B47.1)

Se conservan los 66 símbolos existentes. Se añaden componentes en ocho grupos:

| Grupo | Componentes |
|---|---|
| Transmisión | motorreductor, reductor planetario, eje, acoplamiento, engranaje, freno |
| Fluidos | bomba centrífuga, tubería, válvula de compuerta, depósito, instrumentación de presión |
| Transporte | banda transportadora, rodillo, producto transportado |
| Ventilación | ventilador centrífugo, conducto, compuerta |
| Elevación | polipasto, polea, cable, carga |
| Neumática | compresor, depósito de aire, válvula neumática |
| Bobinado | bobinadora, desbobinadora, material continuo |
| Movimiento | mesa de posicionamiento, husillo, guía lineal, mecanismo multieje |

Cada entrada declara `catalog_id`, geometría, dimensiones, puertos y partes
móviles. Las partes móviles son descriptores visuales; no contienen física.

## 6. Vinculación física (B47.2)

Se añade `bindings.visual[]` al documento espacial. Cada vínculo relaciona una
propiedad visual con una magnitud existente:

- propiedades: `rotation`, `translation_x`, `translation_y`, `scale_x`,
  `scale_y`, `flow`, `state`, `visibility`;
- magnitudes: posición, velocidad, aceleración, par, presión, caudal, tensión
  mecánica, diámetro, temperatura y estado operativo;
- unidades admitidas por magnitud; identidad `binding_id`; `stale_after_ms`;
- `integration: "direct" | "integrate"` y `sign`;
- `scale`, `offset`, `clamp` y `part_id` opcionales.

La validación comprueba unidades, dominio, identidad, duplicados, frescura y
existencia de la colocación. **No se inventan magnitudes ni se duplican
ecuaciones físicas.**

## 7. Animación (B47.3)

`ui/src/spatial/animation.ts` implementa un motor determinista:

- rotación proporcional a la evolución angular (`direct` o `integrate`);
- traslación según posición calculada;
- movimiento de bandas, rodillos, productos y flujo con fase visual;
- variación geométrica de bobinas y mecanismos;
- movimiento coordinado multieje mediante relaciones B47.4;
- estados operativos, alarmas, protecciones y fallas por los canales B18.

Reglas:

- base de tiempo de simulación; `advance(dtMs)` y `seek(tMs)`;
- interpolación exclusivamente visual y acotada por `clamp`;
- parches incrementales a ≤ 60 Hz visuales, sin reconstruir la escena;
- reproducción, pausa, velocidad y avance temporal;
- sin escritura en API, PostgreSQL o núcleo.

## 8. Composición (B47.4)

Se añade `relations[]` explícito al documento:

```json
{"relation_id":"rel-1","kind":"gear","from":{"placement_id":"p1"},
 "to":{"placement_id":"p2"},"ratio":2.5,"unit":"ratio","sign":-1,
 "source":"explicit_model","model_ref":"B43:gear-pair"}
```

Tipos: `gear`, `belt`, `coupling`, `pulley`, `lead_screw`, `rack_pinion`,
`hoist`. La validación comprueba extremos, compatibilidad, cardinalidad,
unidades, ratio finito y ausencia de ciclos. Una ruta puede acompañar a una
relación, pero no la sustituye. Las rutas sin relación son estructura gráfica.

## 9. Interfaz (B47.5)

La estación 2D incorpora:

- biblioteca visual por categorías, búsqueda y previsualización;
- inserción, edición, dimensionamiento, orientación y conexión;
- inspector de propiedades, vinculaciones y partes móviles;
- modos diseño, simulación y supervisión;
- indicadores de calidad, desconexión y errores de vinculación;
- selección de proyectos, secuencias y escenarios por referencias;
- reproducción y controles de animación.

Todas las operaciones se realizan por interfaz gráfica; no se exige editar JSON,
código ni terminal.

## 10. Persistencia (B47.6)

Se reutilizan `spatial_document`, `spatial_revision`, `spatial_head`,
`spatial_operation`/auditoría y bundles. Los campos `relations` y
`bindings.visual` viajan dentro del payload JSONB y conservan digest, revisión,
concurrencia optimista, autorización y recuperación. No se crean tablas nuevas.

## 11. Informes (B47.7)

Se añade la familia `R-ESP-01` al motor B40 con un tipo `spatial_evidence`:

- plano 2D vectorial (figura PDF) y SVG en el documento;
- inventario de componentes y conexiones;
- dimensiones y vinculaciones físicas;
- gráficas de movimiento y sincronización;
- estados visuales reproducibles;
- evidencias de perturbaciones, fallas y puesta en marcha virtual;
- trazabilidad proyecto–revisión espacial–modelos–secuencias–resultados.

Se preservan las 16 familias y los 25 tipos existentes, sus contratos y las
exportaciones CSV/PDF. El CSV contiene datos tabulares; el PDF incorpora la
figura y las gráficas.

## 12. Presupuestos cuantitativos

| Métrica | Objetivo |
|---|---|
| Catálogo | ≥ 66 símbolos existentes intactos + ≥ 28 componentes nuevos |
| Escena con 250 equipos animados | render inicial p95 ≤ 150 ms; parche p95 ≤ 16 ms |
| Animación | ≥ 30 fps visuales en S1; p95 de cálculo ≤ 4 ms por frame |
| Telemetría concurrente | 1.000 vínculos a 20 Hz sin bloqueo; descarte por secuencia |
| Memoria | ≤ 40 MB S1; ≤ 120 MB S2 |
| Persistencia | guardado de 1 MB p95 ≤ 2 s; 1.000 revisiones paginadas ≤ 200 ms |
| Informe espacial | vista previa p95 ≤ 2 s; PDF ≤ 30 s; mismo contenido → mismo hash |
| Ciclo de control | 1 ms preservado; sin cambios en núcleo ni runtime SFC |

Una desviación se registra con causa y mitigación; no se ajusta retroactivamente.

## 13. Requisitos derivados

| ID | Requisito | Etapa |
|---|---|---|
| REQ-B47-001 | Conservar los 66 símbolos y contratos existentes. | B47.1 |
| REQ-B47-002 | Añadir componentes de ocho grupos industriales con puertos y partes móviles. | B47.1 |
| REQ-B47-003 | Vincular propiedades visuales con magnitudes reales validadas. | B47.2 |
| REQ-B47-004 | Validar unidades, dominio, identidad, calidad y frescura. | B47.2 |
| REQ-B47-005 | Animar rotación, traslación, flujo, bobinas y multieje con tiempo de simulación. | B47.3 |
| REQ-B47-006 | Garantizar que la animación no altera física ni control. | B47.3 |
| REQ-B47-007 | Componer máquinas con puertos y relaciones explícitas. | B47.4 |
| REQ-B47-008 | Diferenciar conexiones gráficas de relaciones funcionales. | B47.4 |
| REQ-B47-009 | Ofrecer biblioteca, inserción, inspector y modos por interfaz gráfica. | B47.5 |
| REQ-B47-010 | Persistir configuraciones, conexiones y vinculaciones por proyecto. | B47.6 |
| REQ-B47-011 | Construir ocho proyectos demostrativos reproducibles. | B47.6 |
| REQ-B47-012 | Validar movimientos contra referencias analíticas independientes. | B47.6 |
| REQ-B47-013 | Medir p95/p99, memoria, frecuencia gráfica y telemetría concurrente. | B47.6 |
| REQ-B47-014 | Preservar presupuestos B39 y el ciclo de control de 1 ms. | B47.6 |
| REQ-B47-015 | Añadir evidencia gráfica a informes preservando los 25 tipos B40. | B47.7 |
| REQ-B47-016 | Mantener coherencia vista previa–documento–exportaciones. | B47.7 |
| REQ-B47-017 | No declarar PL/SIL, conformidad ni aptitud industrial. | Todas |

## 14. Riesgos

| Riesgo | Impacto | Mitigación |
|---|---|---|
| Duplicar física o catálogo | Alto | Solo referencias y descriptores; reutilización B39/B43 |
| Animación interpretada como control | Alto | Modos, límites visibles, sin escritura, pruebas de invariante |
| Degradación del renderizado | Medio | Parches incrementales, partes móviles acotadas, presupuestos |
| Extensión de contrato incompatible | Alto | Campos opcionales, digest preservado, pruebas de compatibilidad |
| Referencias huérfanas | Medio | Validación de identidades y frescura |
| Falsa sensación de seguridad | Alto | Avisos y separación de validación física |

## 15. Criterios de aceptación por etapa

- **B47.0:** auditoría, contratos, arquitectura, requisitos, presupuestos y plan
  maestro actualizados; sin código funcional.
- **B47.1:** 66 símbolos intactos, ≥ 28 componentes nuevos, puertos y partes
  móviles validados; pruebas y build.
- **B47.2:** vinculaciones validadas con unidades, identidad, calidad y frescura;
  sin duplicar física.
- **B47.3:** animación determinista, reproducibilidad, pausa/velocidad/avance,
  invariante de no interferencia.
- **B47.4:** composición validada, relaciones explícitas, ciclos y cardinalidad.
- **B47.5:** todas las operaciones por interfaz; indicadores y modos.
- **B47.6:** ocho proyectos, referencias analíticas, persistencia PostgreSQL,
  aislamiento, recuperación y presupuestos medidos.
- **B47.7:** informes con plano, inventario, dimensiones, vinculaciones, gráficas
  y trazabilidad; CSV/PDF coherentes; 25 tipos preservados.

B47 queda aceptada formalmente en alcance técnico de software y laboratorio
virtual (DEC-B47-002). La revisión manual integral de UX y de los proyectos de
ingeniería permanece pendiente. No se declara seguridad, PL/SIL, conformidad
normativa ni aptitud industrial.

## 16. Referencias

- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md`
- `docs/02-arquitectura/contratos-espaciales-B39.md`
- `docs/02-arquitectura/arquitectura-reportes-B40.md`
- `docs/02-arquitectura/arquitectura-fase-IX.md`
- `docs/04-modulos/biblioteca-B47.md`
- `docs/05-validacion/estrategia-validacion-B47.md`
- `docs/05-validacion/matriz-cumplimiento-B47.md`
- `docs/07-roadmap/plan-maestro.md` v0.54

---

**ControlCore — makeAutomatic**
**Arquitectura B47 — v1.0 — 2026-12-06**
