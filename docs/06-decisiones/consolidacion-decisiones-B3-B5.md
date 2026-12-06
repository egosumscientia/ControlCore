# Consolidación de decisiones B3–B5 — ControlCore

**Versión:** 1.0 · **Estado:** Aprobado — cierre documental B2–B5 · **Fecha:** 2026-12-06
**Aprobación:** Responsable del proyecto — DEC-GOB-033 · **Autoridad de las ADR:** Responsable del proyecto

## 1. Decisiones aprobadas

| ID | Decisión | Límites |
|---|---|---|
| ADR-001 | C++20/CMake/pybind11; Python/FastAPI/REST/WS; React/TS; PostgreSQL (sustituye a SQLite); GoogleTest/pytest/Vitest/Playwright; macOS ARM64 y Debian ARM64/x86-64; operación local sin nube ni IA. | Versiones, dependencias y hardware físico pendientes. No autoriza implementación. |
| ADR-002 | Capas L0–L4; núcleo portable; HAL, drivers, transportes y dispositivos separados por contratos versionados; acceso exclusivo por interfaces; ejecución conjunta o separada. | No implementa ni selecciona componentes. |
| ADR-003 | Reloj virtual determinista; RK4 de paso fijo con estabilidad y convergencia verificadas; planificación multirritmo; SI y semillas reproducibles; tiempo real, acelerado, pausado y paso a paso. | Periodos y tolerancias: P-B35-03/04. |
| ADR-004 | Emulación de GPIO, PWM, ADC, encoder, UART, SPI e I²C; Modbus RTU sobre RS-485; perfiles de fabricante; motor DC con escobillas con dinámica eléctrica, mecánica y térmica. | Sin selección de periféricos, motores ni componentes. |
| ADR-005 | Control, supervisión y protecciones independientes; máquina de estados determinista; prioridades por riesgo; protecciones no anulables; restablecimiento condicionado. | El software no es protección suficiente ni tiene nivel de integridad atribuido. |
| ADR-006 | Configuración versionada y validada; permisos; auditoría; integridad y recuperación; pérdida de alimentación sin arranques inesperados. | Mecanismos concretos: P-B35-14 a P-B35-16. |
| ADR-007 | Verificación automatizada; escenarios reproducibles; trazabilidad requisito-prueba-evidencia; separación virtual/física; evidencia conforme a RES-005. | No autoriza pruebas físicas ni declara pruebas ejecutadas. |
| ADR-008 | Resolución integrada G1–G9 conforme a la tabla siguiente. | Valores, escala e independencia aprobados por DEC-GOB-033; hardware físico pendiente (B22). |

## 2. Resolución G1–G9

| Grupo | Resolución | Documento |
|---|---|---|
| G1 | Perfiles físicos de fabricante | `diseno-tecnico.md`; `decisiones-tecnicas-pendientes.md` |
| G2 | PI con anti-windup, rampas, encoder y muestreo configurable | `diseno-tecnico.md` |
| G3 | Umbrales, histéresis y tiempos parametrizables | `diseno-tecnico.md`; `criterios-aceptacion.md` |
| G4 | Máquina de estados y prioridades por riesgo | `arquitectura-firmware.md`; `analisis-riesgos.md` |
| G5 | Control, supervisión y protecciones independientes | `arquitectura-firmware.md` |
| G6 | Comunicaciones con temporización, errores y desconexiones emuladas | `interfaces-comunicaciones.md` |
| G7 | Configuración versionada, permisos, auditoría, integridad y recuperación | `interfaces-comunicaciones.md` |
| G8 | Pérdida y recuperación de alimentación sin arranques inesperados | `diseno-tecnico.md` |
| G9 | Verificación automatizada, escenarios reproducibles y trazabilidad | `estrategia-pruebas.md` |

## 3. Requisitos

Línea base aprobada por DEC-GOB-033: 27 RF (seis en v1.1 y 21 en v1.0), 5 RNF en v1.0, 7 RES conservadas en v1.0 y 14 SR en v1.0. Las 23 decisiones P-B35-01 a P-B35-23 están aprobadas. Los criterios están en `docs/05-validacion/criterios-aceptacion.md`.

## 4. Cierre de B2–B5

Condiciones formales cumplidas el 2026-12-06: arquitectura de referencia ADR-001 a ADR-008 y diseño técnico aprobados mediante sus decisiones; escala y criterios de riesgo aprobados (P-B35-11); estrategia de validación (ADR-007) y criterios de aceptación aprobados; valores aprobados (B2.5-76); escala aprobada (B2.5-77); 23 decisiones resueltas; coherencia documental verificada.

El cierre es documental. No autoriza implementación, energización ni pruebas físicas. Se conservan pendientes de hardware (B22), cobertura diagnóstica, PL/SIL, evaluación inicial y residual de riesgos y validación física (B22–B27). B6 queda preparado y no autorizado.

## 5. Referencias

`docs/06-decisiones/decisiones-tecnicas-pendientes.md`; `docs/02-arquitectura/`; `docs/04-modulos/diseno-tecnico.md`; `docs/03-seguridad-industrial/`; `docs/05-validacion/`.

## 6. Historial

- 0.1 — 2026-12-06 — B3–B5: consolidación de ADR-001 a ADR-008 y G1–G9.
- 1.0 — 2026-12-06 — Aprobación de P-B35-01 a P-B35-23, requisitos, criterios y escala (DEC-GOB-033); cierre documental B2–B5; B6 preparado y no autorizado.
