# Validación C05.3 — Runtime SFC nativo L2

**Fecha:** 2026-12-06 · **Línea base:** `de101ee` · **Estado:** C05.2/C05.3 implementados y medidos en laboratorio; Fase IX pendiente de aceptación formal; sin garantía de tiempo real industrial

## 1. Alcance

Validación focalizada del intérprete SFC C++20 integrado en `Runtime::step_once`, del plan nativo derivado del artefacto `controlcore.sfc.compiled/1`, y de las integraciones B13/B15/B16/B18/B45. No se ejecutó la regresión general ni pruebas físicas.

## 2. Equivalencia semántica L2/L3

`api/tests/test_sequence_l2.py::test_l2_matches_l3_semantics_on_same_artifact` ejecuta el mismo artefacto en L2 y L3 durante 15 scans con entradas idénticas. Cubre:

- etapa inicial y etapa terminal;
- temporizador de 2 ms y transición por comparación de entrada numérica;
- divergencia a dos etapas (`s2→{s3,s4}`) y convergencia posterior;
- dos temporizadores de rama (2 ms y 3 ms);
- acciones `N`, salidas simbólicas y transiciones por scan.

Resultado: 15/15 scans con etapas activas, salidas y transiciones idénticas; 5 transiciones totales en ambos runtimes.

## 3. Seguridad y condiciones de error

- `tests/test_sfc_runtime.cpp` verifica watchdog, regresión temporal, pérdida de condiciones B15, rechazo de capacidad y reinicio explícito tras parada.
- `test_l2_safe_state_on_b15_protection_and_b18_alarm` inyecta una falla de sobrecorriente, ejecuta L2 y verifica estado `seguro`, motivo `protection` y alarma B18 `B45_L2_PROTECTION`.
- `test_l2_transition_is_registered_in_b18_in_the_same_scan` verifica que la transición queda registrada en B18 en el mismo scan y con correlación `b45-l2:<run_id>`.
- La saturación de la cola B16 y los errores de expresión llevan a estado seguro; no hay reintento indefinido ni reinicio automático.

## 4. Exclusión L2/L3

`test_l2_and_l3_are_mutually_exclusive` demuestra rechazo `SEQUENCE_L3_ACTIVE` al iniciar L2 con L3 activo y `SEQUENCE_L2_ACTIVE` al iniciar L3 con L2 activo.

## 5. Temporización y memoria

Entorno: macOS ARM64 local, `-O2`, una hebra, sin instrumentación de hardware. Las cifras son de laboratorio, no WCET ni garantía sobre hardware industrial.

### 5.1 Scan SFC aislado (512 etapas, 512 transiciones, 1.000.000 scans)

Comando: `./build/bench_sfc_l2 1000000`. La sonda sustituye `operator new` y cuenta asignaciones solo durante `SfcRuntime::scan`.

| Ejecución | Media (µs) | p50 (µs) | p95 (µs) | p99 (µs) | Máximo (µs) | Asignaciones |
|---|---:|---:|---:|---:|---:|---:|
| 1 | 0,877 | 0,875 | 1,041 | 1,208 | 63,208 | 0 |
| 2 | 0,858 | 0,834 | 0,916 | 1,167 | 24,125 | 0 |
| 3 | 0,867 | 0,834 | 0,959 | 1,208 | 15,750 | 0 |

### 5.2 Ciclo L2 completo con SFC deshabilitado/habilitado (1.000.000 ciclos)

Comando: `./build/bench_runtime_cycle 1000000 [sfc]`.

| Modo | Media (µs) | p50 (µs) | p95 (µs) | p99 (µs) | Máximo (µs) |
|---|---:|---:|---:|---:|---:|
| SFC deshabilitado | 0,802 | 0,208 | 0,292 | 40,583 | 139,334 |
| SFC habilitado (512/512) | 1,616 | 1,042 | 1,375 | 41,458 | 88,708 |

La diferencia de p99 es aproximadamente 0,9 µs; el p99 del scan SFC aislado es ≈1,2 µs. Los máximos reflejan interrupciones del sistema operativo, no el coste determinista del intérprete.

### 5.3 Memoria

`sizeof(SfcRuntime) = 563.240 bytes` y `sizeof(Runtime) = 569.872 bytes` en esta compilación. Toda la memoria del intérprete se fija en carga; no hay crecimiento por scan ni por transición. El historial de transiciones está acotado a 512 entradas.

## 6. Criterios B45-002

| Criterio | Exigencia | Resultado |
|---|---|---|
| Scan nominal | 1 ms, presupuesto del núcleo | p99 aislado 1,2 µs; ciclo completo p99 41,5 µs |
| Validación temporal | 1.000.000 scans | 1.000.000 ejecutados en los tres casos |
| Asignaciones durante scan | 0 | 0 en las tres ejecuciones |
| Jitter p99 | ≤50 µs | 1,2 µs aislado; 41,5 µs ciclo completo |
| Watchdog | Estado seguro ≤1 scan | Verificado en `test_sfc_runtime.cpp` |
| Latencia de registro B18 | ≤1 scan | Evento/alarma en el mismo `step_once`; verificado por API |
| Equivalencia L2/L3 | Comportamiento equivalente | 15/15 scans idénticos en el escenario diferencial |

## 7. Limitaciones

- Medición en macOS local, no en RTOS ni hardware industrial; no constituye WCET ni certificación temporal.
- El máximo observado incluye planificación del sistema operativo; el criterio aplicado es p99.
- El escenario de carga usa 512 etapas/512 transiciones; planes mayores se rechazan por capacidad.
- La persistencia PostgreSQL de B18 ocurre en su tick de 10 ms; el registro en el log de B18 es del mismo scan.
- El protocolo de comandos SFC mapea únicamente `cmd-enable/start/stop/disable/reset`; referencias no reconocidas son observacionales y no generan mando.
- No se declara aptitud industrial, PL/SIL, conformidad normativa ni aceptación formal.

## 8. Reproducción

```sh
make test-sfc-runtime
make bench-sfc-l2
make bench-runtime
./build/bench_runtime_cycle 1000000
./build/bench_runtime_cycle 1000000 sfc
PYTHONPATH=api .venv/bin/python -m pytest -q api/tests/test_sequence_l2.py
```
