# Registro de validaciones — ControlCore

**Versión:** 0.4 · **Estado:** Evidencia de simulación B8–B9; sin validación física · **Fase:** B9 · **Fecha:** 2026-12-06

## 1. Estado

No se ha ejecutado ninguna validación física. B6–B8 disponen de pruebas de simulación reproducibles; B8 se registra aquí. No existe banco físico autorizado ni declaración de aptitud industrial.

## 2. Formato

`T-<REQUISITO>-<NN>`: fecha, tipo, nivel, requisitos, riesgos, commit, hash de configuración, semilla, entorno, procedimiento, resultado, mediciones, anomalías, evidencia, limitaciones, responsable y cierre.

## 3. Registros

| ID | Fecha | Tipo | Requisitos | Resultado | Evidencia |
|---|---|---|---|---|---|
| T-B8-001 | 2026-12-06 | Unitaria e integración virtual | B8 P01–P07; B7 | Superado: 29 casos, 177 comprobaciones, 0 fallos | `tests/test_power.cpp`; `make test`; `docs/04-modulos/electronica-potencia-B8.md` |
| T-B9-001 | 2026-12-06 | Unitaria e integración virtual | B9; B6–B8 | Superado: 15 casos, 110 comprobaciones, 0 fallos | `tests/test_emulation.cpp`; `make test`; `docs/04-modulos/emulacion-B9.md` |

## 4. Reglas

Toda falla se registra y gestiona. Sin evidencia no hay prueba superada. La simulación no es medición física. Toda prueba física requiere RES-003.

## 5. Historial

- 0.1 — 2026-12-06 — B5: plantilla.
- 0.2 — 2026-12-06 — Cierre documental B2–B5; sin validaciones ejecutadas.
- 0.3 — 2026-12-06 — B8: evidencia de pruebas de simulación; sin validación física.
- 0.4 — 2026-12-06 — B9: evidencia de pruebas de simulación; sin validación física.
