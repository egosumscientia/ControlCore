# Validación B45 — Secuencias industriales

**Fecha:** 2026-12-06 · **Estado:** B45.1–B45.6 completados técnicamente; runtime L2 nativo validado; pendiente de aceptación formal

## B45.1 — Lenguaje, modelo y validación estructural SFC/GRAFCET

**Implementación:** `api/sequence_engine.py`, contrato `controlcore.sequence/1`, servicio y rutas `/api/v1/engineering/sequences`.

- Documento SFC con perfil `controlcore.sfc/1`, referencia declarativa a IEC 61131-3/IEC 60848 sin afirmar conformidad.
- Interfaz tipada: entradas con unidad y fuente B16/B19/B39, salidas simbólicas con `command_ref` B16, variables internas, acoplamientos y ejes.
- Etapas, acciones con cualificadores `N,S,R,L,D,P,SD,DS,SL`, transiciones con expresión declarativa y subconjunto de operadores permitido.
- Exactamente una etapa inicial, etapas únicas, referencias de transición existentes, conflicto S/R rechazado.
- Rechazo de claves de acceso directo a hardware, elusión de protecciones, SQL, `eval`/`exec` y contenido ejecutable.
- Rama paralela/simultánea con sincronización obligatoria.

**Pruebas:** `api/tests/test_engineering_sequences.py` — 2 pruebas superadas (estructura, etapa inicial, alcanzabilidad, elusión y expresión no admitida; compilación determinista preliminar).

**Límites:** sin UI todavía; sin PostgreSQL real; sin actividades físicas.

## B45.2 — Validación estática y compilación

- Alcanzabilidad desde la etapa inicial, conflicto de transiciones con el mismo origen, referencias y sincronización.
- Compilación canónica a `controlcore.sfc.compiled/1` con `source_hash`, `compiler_version`, `bytecode_version`, validación y SHA-256.
- El artefacto se almacena como revisión inmutable y se verifica antes de ejecutar.
- Rechazo de artefactos manipulados mediante SHA-256.

**Pruebas:** 1 prueba nueva (3 acumuladas) — grafo de 500 etapas y 1.000 transiciones compilado por debajo de 2 s (0,03 s en la prueba local), artefacto validado y hash reproducible.

**Límites:** compilador propio, sin declaración de conformidad IEC; sin UI todavía.

## B45.3 — Ejecución determinista y supervisión

- Runtime que consume exclusivamente el artefacto compilado y aprobado; toda salida es una intención simbólica `command_ref` para B16.
- Política de disparo determinista, máximo de transiciones por scan y orden declarado.
- B15 conserva prioridad: `protection_trip` o canal de mando deshabilitado llevan a estado seguro, sin reinicio automático.
- Watchdog por tiempo virtual suministrado; una regresión temporal también lleva a estado seguro.
- Entradas ausentes o inválidas no se interpretan como verdaderas.
- Historial de scans y evidencia de ejecución almacenada e inmutable.

**Pruebas:** 1 prueba nueva (4 acumuladas) — transición s0→s1→s0, salida simbólica, protección, watchdog, ejecución registrada y 1.000 scans por debajo de 1 ms/scan.

**Límites:** el runtime no accede a hardware; no sustituye B15 ni B16; sin UI todavía.

## B45.4 — Temporización, paralelismo, sincronización, multieje y validación B45

- Temporizadores declarativos evaluados sobre tiempo virtual del scan, sin reloj de pared.
- Transiciones con múltiples orígenes y destinos: arranque paralelo y sincronización `all` por conjunto de etapas activas.
- Referencias de ejes B37/B39 declaradas en la interfaz; no hay acceso directo a ejes ni a hardware.
- Editor gráfico SVG integrado en «Ingeniería»: etapas arrastrables, transiciones, condiciones, creación, guardado, revisión, aprobación, compilación, runtime, scan y detención.
- Estados de etapa activa y salidas simbólicas visibles; el runtime se detiene y limpia ante protección o watchdog.

**Pruebas:** 1 prueba nueva (5 acumuladas) — temporizador de 100 ms, paralelo s0→{s1,s2}, sincronización {s1,s2}→s3, ejes declarados; prueba de componente/build.

**Límites:** el editor no sustituye una herramienta certificada; sin conformidad IEC; sin PostgreSQL real; sin actividades físicas. B45 completado técnicamente y pendiente de aceptación formal.

## B45.5 — Transferencia B45→B18 y decisión del runtime L2

**Implementación:** `api/engineering_service.py` — `_forward_sequence_diagnostics`; `include/controlcore/api/runtime.hpp` — `record_external_event`, `record_external_alarm`, `resolve_external_alarm`; `include/controlcore/diagnostics/alarm.hpp` — causa en `activate`.

- Eventos de transición `B45_TRANSITION` y alarmas `B45_<motivo>` se publican a B18 con correlación `b45:<run_id>`.
- B18 conserva el ciclo de vida, reconocimiento, resolución y persistencia; el puente no altera B15, B16 ni el ciclo de control.
- Al detener la ejecución se resuelven únicamente las alarmas correlacionadas.
- La UI muestra correlación, alarmas y resoluciones devueltas por B18.

**Pruebas ejecutadas:** `api/tests/test_engineering_sequences.py::test_sequence_events_and_alarms_are_transferred_to_b18` — evento de transición, alarma de watchdog activa, correlación, reconocimiento y resolución. PostgreSQL real verifica la persistencia del resto de B18 en `test_engineering_postgres.py`.

**Decisión:** `docs/06-decisiones/decision-B45-002-runtime-sfc-b18.md`. El runtime L3 no se declara L2; C05.2/C05.3 permanecen bloqueados hasta autorización expresa. REQ-B45-006 sigue parcial; REQ-B45-010 queda cubierto por la transferencia desacoplada.

**Límites:** la sincronización temporal del scan L3 no satisface el determinismo interno de L2; no se declara cumplimiento de C05.2/C05.3, conformidad IEC ni aptitud industrial.

## B45.6 — Runtime SFC C++20 integrado en L2 (C05.2/C05.3)

**Implementación:** `include/controlcore/sequence/sfc_runtime.hpp`; `include/controlcore/api/runtime.hpp` — `scan_sfc`; `api/sequence_engine.py` — `build_native_plan`; API/UI L2 en `SequencePanel`.

- Intérprete determinista del artefacto compilado, con plan nativo indexado y revalidado por el núcleo.
- Integración después de B15/B16 y antes de B19; comandos exclusivamente por B16 y eventos/alarmas B18 en el mismo scan.
- Memoria fija: 1.024 etapas, 4.096 transiciones, 4.096 acciones, 256 variables/salidas, 8.192 nodos, historial 512; sin asignaciones en scan.
- Watchdog, regresión temporal, B15 activo, saturación B16, error de expresión o aborto llevan a estado seguro sin reinicio automático.
- L2 y L3 son mutuamente excluyentes; L3 se conserva como referencia.

**Pruebas:** `api/tests/test_sequence_l2.py` (equivalencia L2/L3, exclusión, protección B15, B18 en el mismo scan); `tests/test_sfc_runtime.cpp` (watchdog, regresión, capacidad, reinicio); `tests/bench_sfc_l2.cpp` (1.000.000 scans, 0 asignaciones, p99 1,2 µs); `tests/bench_runtime_cycle.cpp` (ciclo completo p99 41,5 µs); PostgreSQL aislado y Playwright.

**Límites:** mediciones de laboratorio, no WCET ni garantía de tiempo real industrial; perfil de comandos limitado a las cinco órdenes B16; planes fuera de capacidad se rechazan. No se declara conformidad IEC, PL/SIL ni aptitud industrial.

**Actualización IV-D (2026-12-07):** F29 corrigió la activación de un paso SFC ya activo (auto-lazo o convergencia): no reinicia `entered_` ni vuelve a pulsar el paso, por lo que una acción D alcanza su duración. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-d`.
