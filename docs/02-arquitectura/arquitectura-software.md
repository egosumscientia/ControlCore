# Arquitectura de software — ControlCore

**Versión:** 1.8 · **Estado:** Aprobado — línea base de arquitectura; B39.0 aceptado y B39.1–B39.7 completados técnicamente, pendientes de aceptación formal; B40.0–B40.6 completados técnicamente, pendientes de aceptación formal; Fase VIII cerrada técnicamente; B41.0 aceptado formalmente; B41.1–B46.4 completados técnicamente, pendientes de aceptación formal; Fase IX cerrada técnicamente · **Fase:** B3; Fase VII (B39.0–B39.7); Fase VIII (B40.0–B40.6); Fase IX (B41.0–B46.4) · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033; DEC-B39-001 (B39.0 aceptado; B39.1–B39.7 pendientes); DEC-B40-001 (B40.0–B40.6 pendientes); DEC-B41-001 (B41.0 aceptado; B41.1–B46.4 completados técnicamente); DEC-B46-001
**Decisiones:** ADR-001; ADR-002; ADR-006; ADR-007; P-B35-14 a P-B35-20; DEC-B40-001; DEC-B41-001

## 1. Procesos

| Artefacto | Lenguaje | Responsabilidad |
|---|---|---|
| `core` | C++20 | Núcleo y bindings |
| `api` | Python/FastAPI | REST/WS, autenticación, persistencia |
| `ui` | React/TypeScript | Operación, configuración, diagnóstico |
| `ui/spatial` (B39) | React/TypeScript | Estación espacial 2D: representación, edición y vínculos declarativos; sin control directo |
| `api/reporting` (B40) | Python/FastAPI | Adquisición histórica desacoplada, consultas, agregación, indicadores, composición de informes y exportaciones |
| `ui/reports` (B40) | React/TypeScript | Sección «Reportes e históricos»: filtros, KPI, gráficas, tablas y exportación; sin cálculo propio |
| `api/engineering` (Fase IX) | Python/FastAPI | Proyectos, revisiones, dimensionamiento, aplicaciones, sintonización, compilación de secuencias, protocolos y evidencia |
| `ui/engineering` (Fase IX) | React/TypeScript | Espacio de ingeniería: proyectos, cálculos, aplicaciones, sintonización, editor SFC/GRAFCET y puesta en marcha |
| `core/sequence` (B45, previsto) | C++20 | Runtime determinista de secuencia compilada; comandos solo por B16 y protecciones B15 |
| `emulator` | C++20 | Planta y periféricos emulados |
| `db` | PostgreSQL | Configuración, auditoría, eventos, resultados, históricos, informes, ingeniería y evidencias (servidor local) |

Integración en proceso (pybind11) o separada por contrato local. Modo por defecto: B13.

## 2. Dependencias

`UI → API → núcleo`; `API → PostgreSQL`; `núcleo → HAL → dispositivos/emulador`; `emulador → HAL emulada`; `UI espacial → UI → API → núcleo`; `adquisición B40 → runtime (solo lectura) → PostgreSQL`; `UI reportes → API → motor de reportes → PostgreSQL`; `UI ingeniería → API ingeniería → PostgreSQL`; `API ingeniería → referencias B7/B22/B39/B40`; `runtime de secuencia B45 → B16/B15 → núcleo`.

La UI no accede a la base de datos ni al núcleo. La estación espacial no accede directamente a la API, a PostgreSQL ni al núcleo: recibe datos y emite intenciones a través del host de la UI. La API no implementa control. El núcleo no accede a PostgreSQL ni a red, no conoce escenas, símbolos, históricos, informes, proyectos ni secuencias fuente y opera sin base de datos. La adquisición B40 solo lee el runtime, escribe en una cola acotada y nunca bloquea el control. Los servicios de ingeniería B41–B44 y B46 son de diseño y evidencia; no forman parte del lazo determinista. El runtime B45 consume solo el artefacto compilado y aprobado y manda únicamente por B16, con B15 como prioridad. El emulador no depende del núcleo. Sin nube ni IA.

## 3. Servicio y seguridad

REST/WS en `/api/v1` y `/ws/v1`; validación de formato en API y de dominio en núcleo; persistencia propiedad de la API; límites de tamaño y frecuencia; errores con correlación. Enlace local; autenticación local; sesiones con expiración; contraseñas derivadas; registro de accesos. Los controles de acceso no sustituyen protecciones industriales.

Roles: Operador; Técnico; Administrador técnico. Matriz: P-B35-15/16. En B40, el Operador consulta su instalación y turno; el Técnico compara y exporta; el Administrador archiva, configura retención y audita. La API autoriza cada consulta y exportación; la UI solo oculta acciones no permitidas.

En la Fase IX se mantienen los roles existentes y se añaden capacidades por proyecto/instalación: el Operador consulta y ejecuta secuencias aprobadas; el Técnico crea proyectos, estudios, aplicaciones, sintonizaciones y secuencias y ejecuta puesta en marcha virtual; el Administrador revisa, aprueba, archiva, aplica sintonizaciones por B17 y audita. Ningún rol anula protecciones ni fuerza habilitación. La separación autor/aprobador queda sujeta a aprobación.

## 4. Persistencia y despliegue

PostgreSQL local 18.7 (línea verificada en B18); transacciones; esquema versionado con migraciones 1/2; auditoría y eventos append-only; alarmas con estado persistido; consultas paginadas; respaldo documentado. B17/B18 definen el esquema `config_version`, `config_audit`, `event_log` y `alarm_state`, y los adaptadores de la API; el núcleo usa solo los puertos `CentralPersistence` y `DiagnosticsPersistence`. La configuración vigente reside en dos ranuras del controlador, no en la base: sin PostgreSQL el núcleo opera con la configuración validada, la API informa degradación y no se aplican cambios.

B40 añade, de forma aditiva, `history_session`, `history_sample`, `history_state_interval`, `history_event_projection`, `history_coverage`, `report_document`, `report_export`, `history_retention_policy` y `history_archive`. La proyección de eventos referencia `event_log`; las alarmas siguen en `alarm_state`. Los históricos aplican retención por categoría y archivo verificado antes de retirar; nunca se borra en silencio. El núcleo no conoce estas tablas.

La Fase IX añade, también de forma aditiva, `engineering_project`, `engineering_installation`, `engineering_asset`, `engineering_revision`, `engineering_document`, `engineering_permission`, `engineering_audit`, `sizing_study`, `sizing_case`, `sizing_result`, `sizing_selection`, `sizing_evidence`, `application_model`, `application_instance`, `application_parameter`, `application_envelope`, `tuning_study`, `tuning_experiment`, `tuning_result`, `tuning_comparison`, `sequence_document`, `sequence_revision`, `sequence_compiled`, `sequence_execution`, `commissioning_protocol`, `commissioning_case`, `commissioning_run`, `commissioning_result` y `commissioning_evidence`. Las revisiones aprobadas son inmutables; la auditoría es append-only; las evidencias tienen SHA-256. El núcleo no conoce estas tablas.

macOS ARM64 y Debian ARM64/x86-64; configuración local; rutas relativas; versión y hash en telemetría.

## 5. Pruebas

Unidad, contrato, integración, determinismo, UI y extremo a extremo; GoogleTest, pytest, Vitest y Playwright. Detalle en `docs/05-validacion/estrategia-pruebas.md`. B6–B21 disponen de pruebas de simulación; B17/B18/B20/B21 se verifican además contra PostgreSQL 18.7 real aislado. La API, la UI y los flujos Playwright de B20/B21 tienen pruebas funcionales. B40 deberá añadir pruebas de no bloqueo de adquisición, cobertura y huecos, fórmulas y validez, retención/archivo, permisos, exportación CSV/PDF y reconciliación UI/CSV/PDF. La Fase IX deberá añadir pruebas de revisiones inmutables y concurrencia, cálculo con referencia numérica, validez e incertidumbre, selección B22, aplicaciones y envolventes, identificación y estabilidad, semántica SFC/GRAFCET, no elusión de B16/B15, reproducción de escenarios, evidencia y permisos. Despliegue de producción y validación física siguen pendientes.

## 6. Pendientes

Integración por defecto, autenticación (P-B35-16), política de retención de la API (P-B35-15), despliegue y respaldo de PostgreSQL de producción (P-B35-19), latencias (P-B35-18). B40 mantiene abiertas la versión de la dependencia PDF, la cadencia por familia/magnitud, las fórmulas AC de potencia/energía, la retención exacta, el archivo cifrado, la generación programada, la comparación multiinstalación y PDF/UA. La Fase IX mantiene abiertas la asignación de capacidades y separación autor/aprobador, la ubicación del runtime de secuencia, el perfil SFC/GRAFCET, la fuente de catálogo, las fórmulas AC/térmicas, los márgenes de estabilidad, el alcance de puesta en marcha física, la retención/cifrado de evidencias, el bundle de proyecto y el tratamiento de multieje/bobinado.

## 7. Estación espacial 2D (B39.0)

La estación espacial 2D se formaliza en `docs/02-arquitectura/arquitectura-espacial-2d-B39.md` y `docs/02-arquitectura/contratos-espaciales-B39.md`. Se separa en cuatro capas: geometría (`controlcore.spatial/1`), topología funcional (referencias, sin duplicación), simulación (B6–B12/B33–B38) y control (B13–B21). La escena resuelta (`controlcore.scene/1`) es derivada y no fuente de verdad; el catálogo (`controlcore.symbols/1`) es declarativo; el bundle (`controlcore.spatial.bundle/1`) es portátil y validado.

El componente `ControlCoreSpatial2D` se integra en React/TypeScript y consume la API existente mediante el host de la UI. Se apoya en un núcleo gráfico propio de makeAutomatic que B39.1 incorporó y adaptó selectivamente (geometría, escena, renderizado SVG, componente, símbolos, estilos y actualización incremental); se renombró y desacopló, sin dependencia entre productos. Solo se reimplementó lo técnicamente incompatible o ausente.

**B39.1–B39.7 implementados:** `ui/src/spatial/vendor/` (núcleo adaptado), `scene-builder.ts`, `contracts.ts`, `validation.ts`, `catalog.ts` (66 entradas), `generation.ts`, `editor.ts`, `connectivity.ts`, `dynamics.ts`, `SpatialWorkspace.tsx`, `ControlCoreSpatial2D.tsx`, demostrador y pruebas; API `api/spatial_contract.py` y `api/spatial_store.py` con PostgreSQL, revisiones y bundles. La persistencia es propiedad de la API; el núcleo C++20 no depende de la estación. **B39.1–B39.7 pendientes de aceptación formal; Fase VII cerrada técnicamente.**

## 8. Reportes e históricos (B40.0)

El módulo B40 se formaliza en `docs/02-arquitectura/arquitectura-reportes-B40.md`, `docs/02-arquitectura/contratos-reportes-B40.md`, `docs/04-modulos/reportes-B40.md` y `docs/02-arquitectura/matriz-reutilizacion-B40.md`.

**B40.0–B40.6 implementados.** Cuatro contratos propios: `controlcore.history/1` (registro y consulta), `controlcore.report/1` (documento canónico), `controlcore.report.template/1` (catálogo y plantilla) y `controlcore.report.export/1` (manifiesto). La arquitectura separa adquisición, persistencia, consultas/estadística, composición, exportación y presentación. La adquisición solo lee el runtime, usa una cola acotada y escribe por lotes; el control nunca se bloquea. PostgreSQL es propiedad de la API y el núcleo no conoce históricos, informes ni exportaciones.

Implementación: `api/history_contract.py`, `api/history_store.py`, `api/history_acquisition.py`, `api/report_contract.py`, `api/report_engine.py`, `api/report_export.py`, rutas `/api/v1/history/*` y `/api/v1/reports/*`, y `ui/src/reports.tsx` con filtros, KPI, series SVG, tablas, estados vacíos, exportaciones y contexto espacial B39. Los 16 informes, 40 requisitos y cuatro contratos están cubiertos; la evidencia está en `docs/05-validacion/validacion-B40.1.md` a `validacion-B40.6.md` y `matriz-cumplimiento-B40.md`.

La reutilización efectiva se evaluó sobre tres implementaciones propias de makeAutomatic en modo de solo lectura; la procedencia, commits y checksums se conservan en la matriz interna y en `DEC-B40-001` §5. Se adaptaron patrones de contrato, agregación, consultas, retención, CSV y PDF; se desarrolló lo ausente (estados, sesiones, indicadores de accionamiento, integración B39). **B40.0–B40.6 completados técnicamente, pendientes de aceptación formal; Fase VIII cerrada técnicamente.**

## 9. Fase IX (B41.0)

La Fase IX añade los procesos previstos `api/engineering`, `ui/engineering` y `core/sequence`, y los servicios de proyectos, dimensionamiento, aplicaciones, sintonización, compilación de secuencias, puesta en marcha y evidencia. Se formaliza en `docs/02-arquitectura/arquitectura-fase-IX.md`, `docs/02-arquitectura/contratos-fase-IX.md`, `docs/04-modulos/fase-IX-B41-B46.md`, `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md` y `docs/05-validacion/estrategia-validacion-fase-IX.md`.

**Diseño y ejecución separados.** B41–B44 y B46 son servicios de L3/L4 que producen artefactos versionados y evidencia; no forman parte del lazo determinista. B45 compila fuera de línea y ejecuta en L2 un artefacto aprobado; sus comandos pasan exclusivamente por B16 y B15 conserva prioridad. La sintonización propone y aplica solo por B17. La puesta en marcha es virtual; la física requiere autorización separada.

**B41.1–B46.4 y la Fase IX completados técnicamente, pendientes de aceptación formal; B41.0 aceptado.** El núcleo C++20 permanece independiente de PostgreSQL, red, UI, proyectos y secuencias fuente.

## 10. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — PostgreSQL; configuración en ranuras del controlador.
- 0.3 — 2026-12-06 — B17: esquema y adaptador PostgreSQL de la API; puerto del núcleo; pruebas de simulación B6–B17.
- 0.4 — 2026-12-06 — B18: eventos y alarmas, PostgreSQL 18.7 real aislado, migraciones 1/2 y reconexión; puertos de persistencia separados del núcleo.
- 0.5 — 2026-12-06 — B20: API FastAPI y UI React/TypeScript sobre runtime pybind11; autenticación local, sesiones, roles, REST/WS y persistencia PostgreSQL propiedad de la API; laboratorio local y pruebas focalizadas.
- 0.6 — 2026-12-06 — B21: validación integral virtual, Playwright, persistencia de usuarios/sesiones, autonomía e indisponibilidad PostgreSQL y matriz de cumplimiento; Fase III cerrada en simulación.
- 0.7 — 2026-12-06 — B39.0: estación espacial 2D documental; componente aislado, contratos espaciales, separación geometría/topología/simulación/control y persistencia propiedad de la API; sin código funcional ni autorización de B39.1.
- 0.8 — 2026-12-06 — Corrección B39.0: reutilización efectiva y adaptación selectiva del núcleo gráfico propio; B39.1 incorpora geometría, escena, SVG, componente, símbolos, estilos y parcheo, renombrados y desacoplados; sin reimplementar módulos compatibles y con desarrollo nuevo solo de capacidades ausentes.
- 1.0 — 2026-12-06 — B39.2–B39.7: modelo, catálogo, editor, conectividad, dinámica, persistencia PostgreSQL y validación integral; Fase VII cerrada técnicamente, pendiente de aceptación formal.
- 0.9 — 2026-12-06 — B39.1: núcleo adaptado, constructor de escena, componente React/TypeScript, demostrador aislado, pruebas y presupuestos S1/S2; B39.0 aceptado; B39.1 pendiente de aceptación formal.
- 1.5 — 2026-12-06 — B40.0: procesos `api/reporting` y `ui/reports`; adquisición desacoplada; consultas, indicadores, informes y exportaciones; cuatro contratos; tablas aditivas y retención; el núcleo no depende del módulo. Completado técnicamente, pendiente de aceptación formal.
- 1.6 — 2026-12-06 — B40.1–B40.6 implementados: adquisición y PostgreSQL, 16 informes, UI operativa, CSV/PDF, alcance espacial y validación integral; Fase VIII cerrada técnicamente. Pendiente de aceptación formal.
- 1.8 — 2026-12-06 — Fase IX implementada: procesos de ingeniería, UI, runtime de secuencia, persistencia normalizada y pruebas integradas; pendiente de aceptación formal.
- 1.7 — 2026-12-06 — B41.0: Fase IX con `api/engineering`, `ui/engineering` y `core/sequence` previstos; contratos propios, tablas aditivas, capacidades y separación diseño/ejecución; runtime de secuencia por B16/B15; sintonización por B17; puesta en marcha virtual. Completado técnicamente, pendiente de aceptación formal.
