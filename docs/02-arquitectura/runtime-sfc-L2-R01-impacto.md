# R01 — Análisis de impacto del runtime SFC nativo en L2

**Fecha:** 2026-12-06 · **Línea base:** `f38c279` · **Estado:** análisis ejecutado; sin modificación del ciclo todavía · **Autorización:** intervención controlada del núcleo para C05.2/C05.3

## 1. Punto de ejecución

El ciclo L2 real es `Runtime::step_once()`:

1. `advance_plant()` — evolución de la planta virtual.
2. `control_.update(now_ns_)` — B14/B15, B16 (`state_.update`, `commands_.process_next`, habilitación).
3. **nuevo:** `sfc_.scan(...)` — intérprete SFC, solo si está armado y ejecutando.
4. `service_communication()` / `communication_.tick` — B19.
5. Cada 10 ms: configuración y diagnóstico B18.

El SFC se ejecuta **después** de B15/B16 y **antes** de B19. No sustituye ninguna fase existente. Las intenciones de mando que produzca se encolan en B16 y se ejecutan en el siguiente ciclo de `control_.update` (latencia acotada de 1 ms), preservando el arbitraje y la verificación de B16. Cuando el SFC no está armado, el único coste es una comprobación booleana; el comportamiento previo no cambia.

## 2. Orden, propiedad y semántica temporal

- **Propietario único:** un `SfcRuntime` dentro de `Runtime`, accedido por una sola hebra bajo el bloqueo de `RuntimeService`.
- **Tiempo:** exclusivamente `now_ns_` del ciclo. Prohibido `system_clock`, aleatoriedad, espera o E/S dentro del scan.
- **Orden por scan:** comprobar condiciones habilitantes (B15/B16) → watchdog/regresión temporal → evaluar transiciones en el orden declarado → actualizar etapas y temporizadores → resolver acciones/latches → publicar salidas simbólicas → encolar comandos B16 → registrar eventos/alarmas B18.
- **Política:** `deterministic_single_scan`; máximo de transiciones por scan declarado en el artefacto. Sin disparo múltiple implícito.
- **Inicio/detención:** explícitos por API; un watchdog o pérdida de condiciones habilitantes lleva a estado seguro sin reinicio automático.
- **L3:** permanece como banco virtual de referencia. El servicio impide ejecutar L2 y L3 simultáneamente sobre la misma secuencia/equipo.

## 3. Interfaces

| Interfaz | Propietario | Regla L2 |
|---|---|---|
| `SfcProgram` (plan nativo) | L3 → L2 en carga | Derivado del artefacto compilado verificado; índices y capacidades validados antes de armar |
| Entradas declaradas | B16/B19/B39 | Índices fijados en carga; valor inválido nunca se interpreta como verdadero |
| Salidas simbólicas | SFC | Nunca escriben hardware; se publican como bits de estado |
| Intención de mando | B16 | Solo `cmd-enable/start/stop/disable/reset`; cola B16 acotada; saturación explícita |
| Protección | B15 | Prioridad absoluta; el SFC no altera latches ni habilitación |
| Eventos/alarmas | B18 | Append al `EventLog`/`AlarmManager` en el mismo scan; correlación `b45-l2:<run_id>` |

## 4. Artefacto y representación nativa

El artefacto canónico sigue siendo `controlcore.sfc.compiled/1` con `sha256`. En carga, L3 construye un **plan nativo** determinista:

- etapas con índice, marca inicial, acciones (cualificador, índice de salida, duración);
- transiciones con índices de origen/destino y expresión aplanada en nodos;
- variables declaradas (entrada, salida, interna) con índices estables;
- temporización, watchdog y máximo de transiciones;
- mapa de salidas a comandos B16 reconocidos.

El plan no reinterpreta el documento fuente ni ejecuta código. El intérprete C++ solo evalúa nodos numéricos/booleanos y transiciones. La integridad SHA-256 del artefacto se verifica antes de construir el plan; el plan declara la referencia y el hash de origen. Capacidades propuestas:

| Recurso | Límite |
|---|---:|
| Etapas | 1.024 |
| Transiciones | 4.096 |
| Acciones | 4.096 |
| Variables | 256 |
| Salidas | 256 |
| Nodos de expresión | 8.192 |
| Profundidad de expresión | 32 |
| Historial de transiciones | 512 |

El plan que exceda una capacidad se rechaza en carga; no se degrada silenciosamente.

## 5. Memoria, concurrencia y saturación

- Toda la memoria del intérprete se asigna y valida en carga; el scan usa arrays de tamaño fijo e índices.
- Sin `new`, `malloc`, `std::string`, contenedores dinámicos, `std::function`, bloqueos ni E/S dentro del scan.
- Una sola hebra propietaria; las llamadas API se serializan con el bloqueo del servicio.
- La cola B16 es acotada (8). Si una intención no puede encolarse, el SFC registra saturación y pasa a estado seguro; no reintenta indefinidamente.
- Eventos y alarmas B18 se registran en el mismo scan. La persistencia PostgreSQL depende del tick de B18 (10 ms); la latencia de registro en el log es 0 scans.

## 6. Condiciones de error y comportamiento seguro

| Condición | Respuesta |
|---|---|
| Plan inválido, hash no verificado o capacidad excedida | Rechazo en carga; no se arma |
| Protección B15 activa/latcheada o estado Fault/E-Stop | Salidas a falso, sin comandos, estado seguro y evento B18 |
| Watchdog vencido | Estado seguro, alarma B18, sin reinicio automático |
| Regresión temporal | Estado seguro |
| Cola B16 saturada o comando rechazado | Saturation explícita, estado seguro |
| Transición sin origen activo | No dispara |
| Etapa inexistente o índice inválido | Rechazo en carga |
| Detención/aborto por API | Limpieza de etapas/latches/salidas, comando de parada si corresponde, evidencia |

## 7. Presupuesto y criterios (B45-002)

| Criterio | Exigencia |
|---|---|
| Scan nominal | 1 ms, sin exceder el presupuesto del núcleo |
| Validación temporal | 1.000.000 scans |
| Asignaciones dinámicas durante scan | 0 |
| Jitter p99 | ≤50 µs |
| Watchdog | Estado seguro en ≤1 scan |
| Latencia de registro B18 | ≤1 scan |
| Equivalencia L2/L3 | Misma semántica con mismo artefacto, entradas y dominio temporal |

## 8. Medición de referencia previa (SFC deshabilitado)

Entorno: macOS ARM64 local, `-O2`, una hebra, sin instrumentación adicional. Comando: `./build/bench_runtime_cycle 1000000` (20.000 ciclos de calentamiento). Tres ejecuciones:

| Ejecución | Media (µs) | p50 (µs) | p95 (µs) | p99 (µs) | Máximo (µs) |
|---|---:|---:|---:|---:|---:|
| 1 | 0,742 | 0,208 | 0,250 | 40,625 | 94,667 |
| 2 | 0,725 | 0,208 | 0,250 | 33,375 | 90,417 |
| 3 | 0,738 | 0,208 | 0,250 | 40,625 | 79,875 |

Estas cifras son una referencia de laboratorio del ciclo completo sin SFC; no son una garantía de tiempo real sobre hardware industrial. La medición con SFC habilitado se repetirá en R04 con el mismo arnés y carga.

## 9. Compatibilidad y no regresión

- SFC deshabilitado: no se modifica el orden B15/B16/B19, la configuración, la protección, la máquina de estados ni la persistencia.
- Contratos B13/B15/B16/B18/B45 existentes se preservan; las nuevas rutas son aditivas.
- Las pruebas focalizadas de B13/B15/B16/B18/B45 se ejecutan antes y después.
- No se declara PL/SIL, conformidad normativa, aptitud industrial ni aceptación formal.
