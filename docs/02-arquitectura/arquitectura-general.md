# Arquitectura general — ControlCore

**Versión:** 1.4 · **Estado:** Aprobado — línea base de arquitectura; B39.0 aceptado y B39.1–B39.7 completados técnicamente, pendientes de aceptación formal; B40.0–B40.6 completados técnicamente, pendientes de aceptación formal; Fase VIII cerrada técnicamente; B41.0 aceptado formalmente; B41.1–B46.4 completados técnicamente, pendientes de aceptación formal; Fase IX cerrada técnicamente · **Fase:** B3; Fase VII; Fase VIII; Fase IX · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033; DEC-B39-001; DEC-B40-001; DEC-B41-001
**Decisiones:** ADR-001 a ADR-008; P-B35-01 a P-B35-23; DEC-B39-001; DEC-B40-001; DEC-B41-001

## 1. Alcance

Arquitectura de referencia aprobada del primer incremento. Núcleo portable, independiente del emulador, SO e interfaz. Acceso al hardware solo por interfaces de dispositivo. No selecciona hardware físico (B22) ni autoriza implementación o pruebas.

## 2. Capas

| Capa | Responsabilidad |
|---|---|
| L4 | UI React/TypeScript local, incluida la estación espacial, la sección de reportes y el espacio de ingeniería de la Fase IX |
| L3 | API FastAPI, REST/WS, autenticación, PostgreSQL, motor determinista de reportes e históricos y servicios de ingeniería de la Fase IX |
| L2 | Núcleo C++20: estados, comandos, control, PI, supervisión, protecciones, configuración y runtime determinista de secuencias (B45, previsto) |
| L1 | HAL, drivers y Modbus RTU |
| L0 | Periféricos emulados o físicos; planta |

Dependencias: L4→L3→L2→L1→L0. El núcleo no depende de L3/L4; el emulador no depende del controlador. La UI de ingeniería → API de ingeniería → PostgreSQL; el artefacto de secuencia aprobado → runtime L2 → B16/B15, sin acceso a PostgreSQL ni a la UI.

PostgreSQL es responsabilidad de L3. El núcleo no accede a la base de datos ni a la red y opera sin ella. El módulo B40 (adquisición, históricos, informes y exportaciones) es un consumidor de solo lectura del runtime y propiedad de L3/L4; no forma parte del lazo determinista ni del núcleo. La Fase IX (proyectos, dimensionamiento, aplicaciones, sintonización, compilación de secuencias y puesta en marcha) se implementó como servicios de L3/L4 y no forma parte del lazo determinista. Solo el runtime de secuencia aprobado se ejecuta en L2, por la vía B16/B15.

## 3. Componentes

| ID | Componente | Requisitos |
|---|---|---|
| CMP-001 | Núcleo | RF-001–RF-027 |
| CMP-002 | Árbitro de comandos | RF-002 |
| CMP-003 | Máquina de estados | RF-001; RF-003; RF-022 |
| CMP-004 | Movimiento | RF-005–RF-008 |
| CMP-005 | PI | RF-009; RF-010 |
| CMP-006 | Medición | RF-011–RF-013 |
| CMP-007 | Protecciones | RF-003; RF-012–RF-020 |
| CMP-008 | Configuración | RF-023–RF-025 |
| CMP-009 | Auditoría | RF-026; RF-027 |
| CMP-010 | Reloj y planificador | RNF-001; RNF-005 |
| CMP-011–014 | Motor, potencia, sensores, periféricos | RF-011–RF-019 |
| CMP-015 | Modbus RTU | RF-014 |
| CMP-016–018 | API, UI, persistencia | RF-002; RF-023–RF-027 |
| CMP-019–020 | Pruebas y fallas | RES-005; RF-012–RF-021 |
| CMP-021 | Adquisición histórica desacoplada | B40; RNF-001 |
| CMP-022 | Consultas, agregación e indicadores | B40; RNF-002/RNF-005 |
| CMP-023 | Composición de informes y exportaciones CSV/PDF | B40 |
| CMP-024 | Interfaz «Reportes e históricos» | B40; B20 |
| CMP-025 | Gestión de proyectos, instalaciones, equipos, revisiones y permisos | B41; B17; B22; B39 |
| CMP-026 | Motor de dimensionamiento electromecánico, térmico y de selección | B42; B7; B8; B9; B22 |
| CMP-027 | Biblioteca de aplicaciones industriales parametrizables | B43; B7; B9; B12; B14 |
| CMP-028 | Motor de identificación y sintonización automática | B44; B13; B14; B15; B17 |
| CMP-029 | Autoría, validación y compilación de secuencias SFC/GRAFCET | B45; B16; B20 |
| CMP-030 | Runtime determinista de secuencia y supervisión | B45; B13; B15; B16; B18 |
| CMP-031 | Protocolos, ejecución y evidencia de puesta en marcha virtual | B46; B12; B21; B39; B40 |
| CMP-032 | Evidencia, trazabilidad y artefactos de ingeniería | B41; B46; B40 |

CMP-011–014 y CMP-020: B6–B12. CMP-001–010 y CMP-015–019: B13–B20. CMP-021–024: B40. CMP-025–032: Fase IX, **previstos y no implementados en B41.0**. La adquisición, los reportes y los servicios de ingeniería no modifican CMP-001–010 ni el lazo de control; solo CMP-030 se ejecuta en L2 por la vía B16/B15.

## 4. Ejecución y tiempo

Conjunto en proceso o separado por contrato local; UI/API local. Modos: tiempo real, acelerado, pausado y paso a paso.

| Tarea | Periodo propuesto |
|---|---:|
| Integración eléctrica | 100 µs |
| Control, medición y protecciones | 1 ms |
| Supervisión | 10 ms |
| Configuración y telemetría | 100 ms |
| Ejecución de secuencia (B45, previsto) | 1 ms, dentro del ciclo de control/scan |
| Watchdog | 10 ms |

Reloj virtual único; misma compilación, configuración y semilla → mismo resultado. Periodos: P-B35-03/04, aprobados. Los servicios de ingeniería de B41–B44 y B46 no se ejecutan en el lazo determinista; la compilación es fuera de línea y el runtime de secuencia es la única incorporación prevista a L2.

## 5. Flujo y seguridad

`UI/API → árbitro → estados → movimiento → PWM → potencia → motor`; `encoder/sensores → medición → control y supervisión`; `protecciones → cadena de habilitación`.

Control, supervisión y protección separados. La protección no depende del lazo de control; los comandos ordinarios no la anulan. Restablecimiento con falla eliminada, condiciones verificadas y autorización. El software no es protección de seguridad suficiente.

La Fase IX añade una vía de mando única para secuencias: `secuencia compilada → runtime L2 → B16 → B14/B13 → planta`; B15 conserva prioridad absoluta. La sintonización no aplica parámetros directamente: propone y sigue B17. La puesta en marcha virtual no sustituye la operación ni la validación física. Ningún servicio de ingeniería escribe comandos, habilita potencia ni anula protecciones.

## 6. Contratos

`IF-*` versionados `MAJOR.MINOR`; unidades SI; escalado explícito; errores declarados; sin valores ficticios. Detalle en `interfaces-comunicaciones.md`.

B40 añade cuatro contratos de datos propios: `controlcore.history/1` (registro y consulta), `controlcore.report/1` (documento canónico), `controlcore.report.template/1` (catálogo y plantilla) y `controlcore.report.export/1` (manifiesto). No sustituyen `IF-*` ni los contratos espaciales; se detallan en `contratos-reportes-B40.md`.

La Fase IX añade seis contratos de datos propios: `controlcore.project/1` (proyecto, instalación, equipos, revisiones y permisos), `controlcore.sizing/1` (dimensionamiento), `controlcore.application/1` (aplicaciones), `controlcore.tuning/1` (sintonización), `controlcore.sequence/1` (SFC/GRAFCET y artefacto compilado) y `controlcore.commissioning/1` (protocolos y evidencia). No sustituyen `IF-*`, los contratos espaciales ni los de reportes; se detallan en `contratos-fase-IX.md`. Una versión mayor desconocida se rechaza.

## 7. Trazabilidad

| Grupo | Requisitos |
|---|---|
| Habilitación/comandos | RF-001; RF-002 |
| Movimiento/regulación | RF-005–RF-011 |
| Fallas/protecciones | RF-003; RF-004; RF-012–RF-021 |
| Configuración/auditoría | RF-022–RF-027 |
| Proyectos e ingeniería | B41–B46; REQ-B41-001–REQ-B46-012 |
| Verificación/calidad | RES-001–RES-007; RNF-001–RNF-005 |

## 8. Límites

Sin valores aprobados, sin hardware seleccionado, sin conformidad, sin pruebas. La Fase IX no declara PL/SIL, seguridad funcional, conformidad normativa ni aptitud industrial; sus resultados son calculados, simulados o estimados, no mediciones físicas. Pendientes en `docs/06-decisiones/decisiones-tecnicas-pendientes.md`.

## 9. Fase IX (B41.0)

La Fase IX se formaliza en `docs/02-arquitectura/arquitectura-fase-IX.md`, `docs/02-arquitectura/contratos-fase-IX.md`, `docs/04-modulos/fase-IX-B41-B46.md`, `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md` y `docs/05-validacion/estrategia-validacion-fase-IX.md`.

Comprende seis bloques: B41 gestión de proyectos, B42 dimensionamiento, B43 aplicaciones industriales, B44 sintonización automática, B45 secuencias SFC/GRAFCET y B46 puesta en marcha virtual. Los servicios de ingeniería residen en L3/L4 y no forman parte del lazo determinista. El runtime de secuencia (B45) es la única incorporación prevista a L2 y se ejecuta por la vía B16/B15. La sintonización no aplica parámetros directamente: propone y sigue B17. La puesta en marcha es virtual; la validación física requiere autorización separada.

**B41.1–B46.4 y la Fase IX quedan completados técnicamente, pendientes de aceptación formal; B41.0 aceptado.** La Fase IX no modifica las aceptaciones de B1–B40 ni declara seguridad, PL/SIL o aptitud industrial.

## 10. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — Persistencia central PostgreSQL; independencia del núcleo.
- 1.1 — 2026-12-06 — B40.0: adquisición histórica desacoplada, motor de consultas e indicadores, informes y exportaciones; capas L3/L4 y cuatro contratos propios; el núcleo no depende del módulo. Completado técnicamente, pendiente de aceptación formal.
- 1.2 — 2026-12-06 — B40.1–B40.6 implementados y Fase VIII cerrada técnicamente: adquisición, PostgreSQL, indicadores, UI, CSV/PDF, integración espacial y validación; el núcleo permanece independiente. Pendiente de aceptación formal.
- 1.4 — 2026-12-06 — Fase IX implementada y cerrada técnicamente: B41.1–B46.4, seis contratos, UI y PostgreSQL real aislado; pendiente de aceptación formal.
- 1.3 — 2026-12-06 — B41.0: Fase IX con seis bloques; capas L3/L4 para servicios de ingeniería, runtime de secuencia previsto en L2; seis contratos propios; vía única de mando y separación de sintonización/puesta en marcha; el núcleo permanece independiente. Completado técnicamente, pendiente de aceptación formal.
