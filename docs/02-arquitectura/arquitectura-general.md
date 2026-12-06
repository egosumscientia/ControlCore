# Arquitectura general — ControlCore

**Versión:** 1.2 · **Estado:** Aprobado — línea base de arquitectura; B39.0 aceptado y B39.1–B39.7 completados técnicamente, pendientes de aceptación formal; B40.0–B40.6 completados técnicamente, pendientes de aceptación formal; Fase VIII cerrada técnicamente · **Fase:** B3; Fase VII; Fase VIII · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033; DEC-B39-001; DEC-B40-001
**Decisiones:** ADR-001 a ADR-008; P-B35-01 a P-B35-23; DEC-B39-001; DEC-B40-001

## 1. Alcance

Arquitectura de referencia aprobada del primer incremento. Núcleo portable, independiente del emulador, SO e interfaz. Acceso al hardware solo por interfaces de dispositivo. No selecciona hardware físico (B22) ni autoriza implementación o pruebas.

## 2. Capas

| Capa | Responsabilidad |
|---|---|
| L4 | UI React/TypeScript local, incluida la estación espacial y la sección de reportes |
| L3 | API FastAPI, REST/WS, autenticación, PostgreSQL y motor determinista de reportes e históricos |
| L2 | Núcleo C++20: estados, comandos, control, PI, supervisión, protecciones, configuración |
| L1 | HAL, drivers y Modbus RTU |
| L0 | Periféricos emulados o físicos; planta |

Dependencias: L4→L3→L2→L1→L0. El núcleo no depende de L3/L4; el emulador no depende del controlador.

PostgreSQL es responsabilidad de L3. El núcleo no accede a la base de datos ni a la red y opera sin ella. El módulo B40 (adquisición, históricos, informes y exportaciones) es un consumidor de solo lectura del runtime y propiedad de L3/L4; no forma parte del lazo determinista ni del núcleo.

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

CMP-011–014 y CMP-020: B6–B12. CMP-001–010 y CMP-015–019: B13–B20. CMP-021–024: B40. La adquisición y los reportes no modifican CMP-001–010 ni el lazo de control.

## 4. Ejecución y tiempo

Conjunto en proceso o separado por contrato local; UI/API local. Modos: tiempo real, acelerado, pausado y paso a paso.

| Tarea | Periodo propuesto |
|---|---:|
| Integración eléctrica | 100 µs |
| Control, medición y protecciones | 1 ms |
| Supervisión | 10 ms |
| Configuración y telemetría | 100 ms |
| Watchdog | 10 ms |

Reloj virtual único; misma compilación, configuración y semilla → mismo resultado. Periodos: P-B35-03/04, aprobados.

## 5. Flujo y seguridad

`UI/API → árbitro → estados → movimiento → PWM → potencia → motor`; `encoder/sensores → medición → control y supervisión`; `protecciones → cadena de habilitación`.

Control, supervisión y protección separados. La protección no depende del lazo de control; los comandos ordinarios no la anulan. Restablecimiento con falla eliminada, condiciones verificadas y autorización. El software no es protección de seguridad suficiente.

## 6. Contratos

`IF-*` versionados `MAJOR.MINOR`; unidades SI; escalado explícito; errores declarados; sin valores ficticios. Detalle en `interfaces-comunicaciones.md`.

B40 añade cuatro contratos de datos propios: `controlcore.history/1` (registro y consulta), `controlcore.report/1` (documento canónico), `controlcore.report.template/1` (catálogo y plantilla) y `controlcore.report.export/1` (manifiesto). No sustituyen `IF-*` ni los contratos espaciales; se detallan en `contratos-reportes-B40.md`.

## 7. Trazabilidad

| Grupo | Requisitos |
|---|---|
| Habilitación/comandos | RF-001; RF-002 |
| Movimiento/regulación | RF-005–RF-011 |
| Fallas/protecciones | RF-003; RF-004; RF-012–RF-021 |
| Configuración/auditoría | RF-022–RF-027 |
| Verificación/calidad | RES-001–RES-007; RNF-001–RNF-005 |

## 8. Límites

Sin valores aprobados, sin hardware seleccionado, sin conformidad, sin pruebas. Pendientes en `docs/06-decisiones/decisiones-tecnicas-pendientes.md`.

## 9. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — Persistencia central PostgreSQL; independencia del núcleo.
- 1.1 — 2026-12-06 — B40.0: adquisición histórica desacoplada, motor de consultas e indicadores, informes y exportaciones; capas L3/L4 y cuatro contratos propios; el núcleo no depende del módulo. Completado técnicamente, pendiente de aceptación formal.
- 1.2 — 2026-12-06 — B40.1–B40.6 implementados y Fase VIII cerrada técnicamente: adquisición, PostgreSQL, indicadores, UI, CSV/PDF, integración espacial y validación; el núcleo permanece independiente. Pendiente de aceptación formal.
