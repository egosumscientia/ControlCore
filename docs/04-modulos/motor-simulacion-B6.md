# Motor de simulación determinista — B6

**Versión:** 1.0 · **Estado:** Implementado y probado — 2026-12-06 · **Fase:** B6
**Límites:** Núcleo genérico; sin modelos de motor, hardware ni pruebas físicas.

## 1. Alcance

Núcleo C++20 header-only para simulación electromecánica acoplada. No contiene ecuaciones de motor ni depende de una familia concreta. Los modelos eléctricos, mecánicos y térmicos se incorporan implementando `PhysicalModel`.

## 2. Estructura

`include/controlcore/sim/`:

| Archivo | Responsabilidad |
|---|---|
| `time.hpp` | Tiempo entero en nanosegundos y alineación. |
| `physical_model.hpp` | Contrato de modelo, estados, entradas, salidas y esquema SI. |
| `rk4.hpp` | Integrador RK4 de paso fijo. |
| `scheduler.hpp` | Tareas periódicas multirritmo sin deriva. |
| `event_queue.hpp` | Eventos one-shot con orden determinista. |
| `sha256.hpp` | Hash SHA-256 de captura. |
| `simulation_engine.hpp` | Reloj, ejecución, eventos, tareas, captura y reinicio. |

## 3. Contrato de modelo

`PhysicalModel` declara `schema()` con nombres y unidades SI de estados, entradas y salidas; `initialize()`; `derivative(time_s, state, inputs, derivative)`; y `outputs(time_s, state, inputs, outputs)`. El número de estados, entradas y salidas es arbitrario. El motor pre-dimensiona los vectores y rechaza cambios de tamaño o valores no finitos.

## 4. Tiempo, tareas y eventos

- Reloj virtual entero (`TimeNs`, nanosegundos): no acumula deriva.
- Paso de integración fijo; tareas y eventos deben ser múltiplos del paso.
- Orden en cada frontera: eventos vencidos → tareas vencidas → paso RK4.
- Eventos: orden `(tiempo, prioridad, secuencia)`; menor prioridad primero.
- Tareas: orden `(prioridad, registro)`; `next_due` se incrementa por periodo exacto.
- `start`, `pause`, `step`, `advance`, `reset`; `reset` restaura estado, reloj, tareas y cola de eventos.

## 5. Determinismo y captura

Misma compilación, plataforma, configuración, entradas y semilla producen el mismo resultado. `capture()` devuelve tiempo, semilla, estado, entradas, salidas y SHA-256 canónico. No hay nube, IA, base de datos, red ni servicios externos en el ciclo.

## 6. Uso

```cpp
auto model = std::make_shared<MyModel>();
SimulationEngine engine({0, 100'000, 42}, model);
engine.add_periodic_task("control", 1'000'000, 0, 1, [](SimulationEngine& e) { /* ... */ });
engine.start();
engine.advance(1'000'000'000);
auto snapshot = engine.capture();
```

## 7. Verificación

`make test` compila y ejecuta 13 pruebas, 53 comprobaciones: SHA-256 conocido, RK4 frente a solución analítica, orden de convergencia, reloj exacto, multirritmo, orden de eventos, rechazo de configuraciones inválidas, reinicio, repetibilidad bit a bit, modelo acoplado de dos estados y captura reproducible. CMake y GoogleTest no estaban disponibles en el entorno; se incluye `CMakeLists.txt`, pero la verificación se ejecutó con el Makefile y el compilador del sistema.

## 8. Límites

No implementa B7–B12, controladores, drivers, electrónica de potencia ni hardware. La identidad bit a bit aplica al entorno virtual; no demuestra plazos ni jitter del controlador físico. El motor no es una función de seguridad ni autoriza pruebas físicas.
