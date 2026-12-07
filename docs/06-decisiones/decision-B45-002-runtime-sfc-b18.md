# Decisión B45-002 — Runtime SFC L2 y transferencia B45→B18

**Fecha:** 2026-12-06 · **Línea base:** `046b8c0` · **Estado:** decisión actualizada; alternativa híbrida C autorizada e implementada en R02–R04; C05.2/C05.3 completados técnicamente; puente B45→B18 validado; Fase IX pendiente de aceptación formal

## 1. Objeto

Resolver los bloqueos de C05.2, C05.3 y C06 (REQ-B45-006 y REQ-B45-010) contrastando C05.1 con la implementación real del núcleo C++20, el ciclo L2, el arbitraje B16, las protecciones B15 y el diagnóstico B18, y determinar si la integración B45–B18 puede completarse con independencia del runtime L2.

## 2. Contraste con el núcleo implementado

| Elemento C05.1 | Implementación real | Consecuencia |
|---|---|---|
| Runtime SFC en L2, scan 1 ms | `SequenceRuntime` vive en Python (`api/sequence_engine.py`) y expone `start/scan/stop` por API. | No existe slot de ejecución SFC en `Runtime::advance_ms` ni en `ControlTask`. |
| Artefacto inmutable `controlcore.sfc.compiled/1` | `compile_sequence` produce artefacto y SHA-256; el runtime L3 consume el artefacto verificado. | El compilador y el artefacto son reutilizables; falta el intérprete C++ de bytecode. |
| Orden B15→watchdog→transiciones→B16→B18 | El L3 comprueba B15 mediante `RuntimeService.state()` antes del scan y publica intenciones simbólicas; no participa del orden interno de `ControlTask`. | La prioridad B15 se respeta por rechazo previo, no por ejecución dentro del ciclo. |
| Estado SFC propiedad de L2 | El estado (etapas activas, temporizadores, watchdog) es propiedad del objeto Python por `run_id`. | No hay propiedad única dentro del núcleo ni garantía de una sola hebra sobre L2. |
| Colas B16/B18 acotadas sin espera | No existen colas SFC dentro del núcleo; la API es el límite de transporte. | Integrarlo exige interfaces nuevas en el ciclo crítico y presupuesto temporal verificado. |

## 3. Causa técnica exacta del bloqueo

1. **No existe punto de ejecución L2 para SFC.** `Runtime::advance_ms` avanza planta, control, protección, máquina de estados y diagnóstico; no hay tarea SFC ni fase de scan declarativa.
2. **El artefacto SFC no tiene intérprete C++ aprobado.** El bytecode se interpreta en Python; portarlo exige un intérprete sin asignación dinámica, con memoria fija y errores acotados, no verificado en el alcance actual.
3. **La frontera B16 actual no admite intención SFC dentro del mismo scan.** `CommandArbiter` recibe comandos tipados; introducir intenciones SFC exige orden, deduplicación, prioridad y presupuesto de cola dentro del ciclo.
4. **La transferencia B18 desde el núcleo no existía.** B18 registraba eventos y alarmas de B13–B19, pero no de un runtime externo. Esta era una dependencia real y separada del bloqueo L2.

## 4. Garantías afectadas por un runtime L2 nativo

- Determinismo estricto del scan y del orden de transiciones.
- Presupuesto temporal acotado de `advance_ms` (scan nominal 1 ms).
- Prioridad absoluta de B15 y del arbitraje B16.
- Ausencia de asignación dinámica y de bloqueos en el ciclo.
- Orden y no duplicación de eventos B18.
- Recuperación segura ante watchdog, artefacto inválido o regresión temporal.

Ninguna de estas garantías puede declararse preservada sin análisis de impacto, pruebas de tiempo y autorización expresa del responsable.

## 5. Alternativas

### A — Intérprete SFC nativo dentro de L2

- **Ventajas:** cumple C05.1; determinismo y presupuesto dentro del ciclo; estado único.
- **Desventajas/riesgos:** modifica el ciclo crítico, añade parser/VM C++, exige memoria fija, pruebas de jitter y revalidación B13/B15/B16/B18.
- **Consecuencia:** es la única alternativa que podría cerrar REQ-B45-006 en sentido L2. Requiere aprobación posterior y análisis de impacto; **no se implementa en esta etapa**.

### B — Runtime L3 desacoplado con transferencia B16/B18 en frontera

- **Ventajas:** no modifica el ciclo crítico; reutiliza artefacto, compilador y runtime actuales; B15 se consulta antes del scan; B18 recibe eventos y alarmas por API desacoplada.
- **Desventajas/riesgos:** no satisface el determinismo interno de L2; la latencia depende del llamador; el estado SFC no es propiedad del núcleo.
- **Consecuencia:** mantiene REQ-B45-006 como parcial, pero permite completar REQ-B45-010 y C06 sin ampliar el alcance del núcleo.

### C — Híbrido por etapas

- **Ventajas:** B18 y observabilidad se resuelven ya; el intérprete L2 se incorpora después como bytecode estático opcional, con el L3 como banco virtual.
- **Desventajas/riesgos:** dos rutas de ejecución que deben compartir artefacto y semántica; exige pruebas de equivalencia.
- **Consecuencia:** recomendada como objetivo de evolución tras A.

## 6. Decisión

1. **No se modifica el ciclo crítico ni se altera garantía alguna del núcleo en esta etapa.** C05.2/C05.3 permanecen bloqueados y REQ-B45-006 sigue parcial.
2. **Se adopta la alternativa B para la integración B45–B18**, por ser independiente del runtime L2 y no alterar B15/B16.
3. **La alternativa A/C queda como propuesta implementable sujeta a aprobación expresa**, con los criterios cuantitativos de §8.

## 7. Transferencia desacoplada B45→B18 implementada

- **Interfaz de entrada:** `Runtime::record_external_event`, `Runtime::record_external_alarm` y `Runtime::resolve_external_alarm` (pybind11). Solo escriben en el `EventLog` y el `AlarmManager` de B18; no tocan control, protección, habilitación ni máquina de estados.
- **Propiedad del estado:** B45 conserva etapas, temporizadores y watchdog; B18 conserva ciclo de vida, reconocimiento, resolución y persistencia de alarmas/eventos.
- **Correlación:** `b45:<run_id>`; código de alarma `B45_<motivo>`; eventos de transición `B45_TRANSITION`.
- **Orden:** el scan L3 evalúa B15 y produce el resultado; después publica eventos/alarmas. B18 nunca participa del scan ni lo bloquea.
- **Acknowledgment:** se realiza por el endpoint B18 existente; el puente no reconoce ni resuelve por sí solo.
- **Resolución:** al detener la ejecución se resuelven únicamente las alarmas correlacionadas con ese `run_id`.
- **Memoria/tiempo:** el puente añade una operación acotada por scan y por transición; no reserva estructuras no acotadas en el núcleo.
- **Prueba:** `api/tests/test_engineering_sequences.py::test_sequence_events_and_alarms_are_transferred_to_b18` verifica evento de transición, alarma de watchdog, correlación, reconocimiento por B18 y resolución al detener.

## 8. Criterios cuantitativos propuestos para la alternativa A/C

Estos criterios son **propuesta de aceptación**, no mediciones ejecutadas:

| Criterio | Valor propuesto | Evidencia requerida |
|---|---|---|
| Scan SFC | 1 ms nominal, sin sobrepasar el presupuesto de `advance_ms` | p95 y máximo en banco, 10⁶ scans |
| Transiciones por scan | ≤ máximo declarado en el artefacto | Prueba de saturación |
| Memoria del runtime | Fija, calculada en carga; 0 asignaciones en scan | Instrumentación de asignador |
| Jitter | ≤ 50 µs p99 dentro del ciclo | Arnés de tiempo |
| Latencia B18 | ≤ 1 scan desde la emisión | Marca de tiempo de origen y de registro |
| Watchdog | Estado seguro en ≤ 1 scan; sin auto-reinicio | Inyección de bloqueo |
| Equivalencia | Mismo artefacto produce la misma secuencia L2/L3 | Prueba diferencial |

## 9. Estrategia de validación

1. Prueba unitaria del puente B45→B18 (ejecutada).
2. Prueba de no interferencia: B15 libre, B16 conserva arbitraje y las alarmas B45 no modifican protecciones.
3. Análisis de impacto del núcleo antes de C05.2: interfaces, orden, memoria y tiempo.
4. Prueba diferencial L2/L3 con el mismo artefacto antes de declarar REQ-B45-006 cumplido.
5. Medición de los criterios de §8 en entorno aislado y registro en `docs/05-validacion/`.

## 10. Consecuencia sobre requisitos

- **REQ-B45-006:** parcial; el runtime L3 no se declara L2.
- **REQ-B45-010:** eventos y alarmas B45 se transfieren a B18 de forma desacoplada y verificable; el estado y watchdog siguen en B45/L3. La integración B45–B18 queda completada sin L2, con la limitación declarada.
- **C05.2/C05.3:** bloqueados hasta aprobación expresa.
- **C06:** puente B18 resuelto; no se declara runtime L2 ni aptitud industrial.

## 11. Referencias

- `docs/02-arquitectura/runtime-sfc-L2-C05.md`
- `include/controlcore/api/runtime.hpp` — `record_external_event/alarm`, `resolve_external_alarm`
- `include/controlcore/diagnostics/alarm.hpp` — `AlarmManager::activate` con causa
- `api/engineering_service.py` — `_forward_sequence_diagnostics`
- `api/tests/test_engineering_sequences.py`

## 12. Addendum R06 — alternativa híbrida C implementada

El responsable autorizó la intervención controlada del núcleo. Se implementó la alternativa C con estas consecuencias:

- **C05.2 completado técnicamente:** intérprete nativo C++20 (`sfc_runtime.hpp`) integrado en `Runtime::step_once`, con memoria fija, sin asignaciones en scan, watchdog, saturación explícita y estado único.
- **C05.3 completado técnicamente:** equivalencia L2/L3 15/15 scans, 1.000.000 scans, 0 asignaciones, p99 1,2 µs aislado / 41,5 µs en ciclo completo, watchdog y B18 en el mismo scan. Evidencia: `validacion-C05.3-runtime-L2.md`.
- **Riesgos residuales:** mediciones de laboratorio macOS, no WCET ni garantía sobre hardware industrial; el perfil de comandos se limita a las cinco órdenes B16; los planes que exceden capacidad se rechazan.
- **Aceptación:** no se declara PL/SIL, conformidad normativa ni aptitud industrial. La Fase IX permanece pendiente de aceptación formal y revisión manual integral del responsable.
- **B22:** la alternativa maxon verificada está NRND; su aceptación formal sigue pendiente y no se recomienda como selección por defecto.
