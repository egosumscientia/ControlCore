# Registro de validaciones — ControlCore

**Versión:** 0.6 · **Estado:** Evidencia de simulación B8–B10 y B15; sin validación física · **Fase:** B15 · **Fecha:** 2026-12-06

## 1. Estado

No se ha ejecutado ninguna validación física. B6–B8 disponen de pruebas de simulación reproducibles; B8 se registra aquí. No existe banco físico autorizado ni declaración de aptitud industrial.

## 2. Formato

`T-<REQUISITO>-<NN>`: fecha, tipo, nivel, requisitos, riesgos, commit, hash de configuración, semilla, entorno, procedimiento, resultado, mediciones, anomalías, evidencia, limitaciones, responsable y cierre.

## 3. Registros

| ID | Fecha | Tipo | Requisitos | Resultado | Evidencia |
|---|---|---|---|---|---|
| T-B8-001 | 2026-12-06 | Unitaria e integración virtual | B8 P01–P07; B7 | Superado: 29 casos, 177 comprobaciones, 0 fallos | `tests/test_power.cpp`; `make test`; `docs/04-modulos/electronica-potencia-B8.md` |
| T-B9-001 | 2026-12-06 | Unitaria e integración virtual | B9; B6–B8 | Superado: 15 casos, 110 comprobaciones, 0 fallos | `tests/test_emulation.cpp`; `make test`; `docs/04-modulos/emulacion-B9.md` |
| T-B10-001 | 2026-12-06 | Unitaria e integración virtual | B10; B6/B8/B9 | Superado: 13 casos, 108 comprobaciones, 0 fallos | `tests/test_peripherals.cpp`; `make test`; `docs/04-modulos/perifericos-B10.md` |
| T-B15-001 | 2026-12-06 | Unitaria, integración de lazo cerrado y reutilización B12 | RF-011–RF-022; SR-003, SR-005, SR-006, SR-008–SR-012; RNF-005 | Superado: 15 casos, 171 comprobaciones, 0 fallos; suite B6–B15 138 casos, 1271 comprobaciones | `tests/test_protection.cpp`; `make test`; `docs/04-modulos/proteccion-B15.md` |

## 4. Reglas

Toda falla se registra y gestiona. Sin evidencia no hay prueba superada. La simulación no es medición física. Toda prueba física requiere RES-003.

## 5. Historial

- 0.1 — 2026-12-06 — B5: plantilla.
- 0.2 — 2026-12-06 — Cierre documental B2–B5; sin validaciones ejecutadas.
- 0.3 — 2026-12-06 — B8: evidencia de pruebas de simulación; sin validación física.
- 0.4 — 2026-12-06 — B9: evidencia de pruebas de simulación; sin validación física.
- 0.5 — 2026-12-06 — B10: evidencia de pruebas de simulación; sin validación física.
- 0.6 — 2026-12-06 — B15: evidencia de supervisión, protecciones, enclavamiento, parada y restablecimiento en simulación; sin validación física ni aceptación de riesgos.
