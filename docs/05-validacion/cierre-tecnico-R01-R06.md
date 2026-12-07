# Cierre técnico R01–R06 — Runtime SFC L2 y Fase IX

**Fecha:** 2026-12-06 · **Estado:** 72/72 requisitos cumplidos técnicamente; Fase IX pendiente de aceptación formal y revisión manual integral

## 1. Resultado

| Etapa | Resultado | Evidencia |
|---|---|---|
| R01 | Análisis de impacto, orden L2, memoria, interfaces y baseline del ciclo | `runtime-sfc-L2-R01-impacto.md`; `bench_runtime_cycle` |
| R02 | Intérprete SFC C++20 de memoria fija y plan nativo indexado | `sfc_runtime.hpp`; `build_native_plan`; `test_sfc_runtime.cpp`; `bench_sfc_l2` |
| R03 | Integración en `Runtime::step_once`, API y UI; B15/B16/B18 | `runtime.hpp`; `test_sequence_l2.py`; `SequencePanel` |
| R04 | Equivalencia L2/L3, 1.000.000 scans, jitter, asignaciones y watchdog | `validacion-C05.3-runtime-L2.md` |
| R05 | Límite de cuerpo, maxon, nueve informes y operación gráfica sin JSON | `validacion-R05-desviaciones.md`; `presupuestos-informes-ingenieria.md` |
| R06 | Cierre documental y evidencia integrada | este documento |

## 2. Runtime L2

- Intérprete después de B15/B16 y antes de B19; B15 mantiene prioridad absoluta.
- Comandos solo por B16 (`cmd-enable/start/stop/disable/reset`); sin acceso directo a actuadores.
- Eventos y alarmas B18 en el mismo `step_once`, correlación `b45-l2:<run_id>`.
- Estado único, watchdog, regresión temporal, saturación B16, error de expresión y aborto llevan a estado seguro sin reinicio automático.
- L2 y L3 mutuamente excluyentes; L3 conservado como referencia.
- Memoria fija: 563.240 B; sin asignaciones en scan; capacidades acotadas.

## 3. Equivalencia y mediciones

- Equivalencia L2/L3: 15/15 scans idénticos en etapas, salidas y transiciones (temporizadores, comparación, divergencia y convergencia).
- 1.000.000 scans: 0 asignaciones; p99 1,208 µs; p95 0,959 µs.
- Ciclo L2 completo: p99 41,458 µs con SFC y 40,583 µs sin SFC.
- Watchdog: estado seguro en el siguiente scan; B18 registrado en el mismo scan.
- Los máximos incluyen planificación del sistema operativo; no son WCET.

## 4. Persistencia y navegador

- PostgreSQL 18.7 aislado: `test_engineering_postgres.py` verifica creación, compilación, ejecución L2, avance, detención, registro histórico y recuperación tras reinicio del servicio.
- Playwright real sobre API + PostgreSQL aislado: proyecto → artefactos → secuencia → compilación → L2 → avance → supervisión → detención → historial → nueve informes → multieje/B39, sin `textarea` de ingeniería.
- Resultado: 1/1 prueba Playwright superada.

## 5. Requisitos

- **REQ-B45-006:** cumplido técnicamente; evidencia L2 y equivalencia.
- Los otros 71 requisitos preservan su evidencia; las integraciones afectadas B13/B15/B16/B18/B45 se revalidaron con pruebas focalizadas.
- **B22:** alternativa maxon verificada, NRND; aceptación formal pendiente; no se recomienda como selección por defecto.
- **C05.2/C05.3:** completados técnicamente.
- **C06:** completado técnicamente.
- **C09:** 72/72 técnico; aceptación formal pendiente.

## 6. Límites y declaraciones

- No se declara PL/SIL, conformidad normativa, aptitud industrial ni validación física.
- Las mediciones son de laboratorio macOS; no sustituyen WCET ni pruebas en hardware industrial.
- El perfil de comandos SFC se limita a cinco órdenes B16; planes fuera de capacidad se rechazan.
- La Fase IX **no se declara aceptada**. Requiere revisión manual integral y decisión del responsable.
MD