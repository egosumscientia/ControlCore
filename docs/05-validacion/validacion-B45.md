# Validación B45 — Secuencias industriales

**Fecha:** 2026-12-06 · **Estado:** B45.1 completado técnicamente; B45.2–B45.4 en ejecución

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
