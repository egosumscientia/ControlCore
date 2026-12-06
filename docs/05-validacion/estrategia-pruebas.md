# Estrategia de pruebas — ControlCore

**Versión:** 1.0 · **Estado:** Aprobado — línea base de validación · **Fase:** B5 · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033
**Decisiones:** ADR-007; ADR-008; P-B35-20

## 1. Niveles

| Nivel | Objetivo | Herramienta/entorno |
|---|---|---|
| V0 | Análisis y revisión documental | Inspección |
| V1 | Unitaria | GoogleTest/pytest/Vitest |
| V2 | Contrato de interfaces | Arnés de contratos |
| V3 | Integración núcleo+emulador+API+PostgreSQL | Host |
| V4 | Escenarios y fallas | Emulador |
| V5 | Extremo a extremo | Playwright |
| V6 | Física | Solo con autorización RES-003 |

Plataformas: macOS ARM64; Debian ARM64/x86-64. Versiones: B13. Sin nube.

## 2. Determinismo

Configuración y semilla fijas; registrar commit, compilación y plataforma; ejecutar dos veces; comparar SHA-256 de estado. Identidad bit a bit en misma plataforma; equivalencia entre plataformas con tolerancia.

## 3. Escenarios de falla

F-01 encoder; F-02 ruido; F-03 subtensión; F-04 sobretensión; F-05 sobrecorriente; F-06 cortocircuito; F-07 circuito abierto; F-08 bloqueo; F-09 pérdida de carga; F-10 timeout; F-11 corrupción; F-12 pérdida de alimentación.

Cada escenario declara respuesta esperada, tiempo de detección y requisito.

## 4. Evidencia

Registro `T-<REQUISITO>-<NN>` con: fecha, commit, hash de configuración, semilla, escenario, entorno, resultado, mediciones, anomalías, evidencia, limitaciones y responsable. Formato y retención: P-B35-15/20.

Toda prueba fallida: no conformidad, causa, impacto, corrección y regresión. No se declara prueba superada sin evidencia.

## 5. Compuertas

B6: determinismo y estabilidad. B12: escenarios reproducibles. B21: validación virtual. B26: validación física. Cualquier prueba física: RES-003 y autorización expresa. B6 está preparado y no autorizado; su inicio requiere decisión expresa.

## 6. Cobertura

100 % de requisitos aprobados con al menos una prueba; cobertura de ramas reportada, umbral por aprobar; fallas críticas con escenario y evidencia.

## 7. Límites

Sin pruebas ejecutadas, sin implementación y sin banco autorizado. La validación virtual no sustituye la física ni la conformidad.

## 8. Historial

- 0.1 — 2026-12-06 — B5.
- 1.0 — 2026-12-06 — Aprobación de la estrategia (DEC-GOB-033); B6 preparado y no autorizado.
