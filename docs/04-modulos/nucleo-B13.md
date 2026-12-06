# Núcleo de control y abstracción de hardware — B13

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B13
**Decisiones:** ADR-002; ADR-003; ADR-005
**Límites:** Esqueleto del núcleo y contratos HAL. Sin control B14, protección B15, estados/comandos B16, configuración B17, diagnóstico B18, comunicaciones B19, hardware ni validación física.

## 1. Alcance

Biblioteca C++20 header-only:

- `include/controlcore/hal/`: contratos de reloj, adquisición analógica, encoder, actuación y comunicaciones.
- `include/controlcore/core/`: ejecutor determinista y esqueleto del núcleo.
- `include/controlcore/integration/`: adaptadores B10/B11 y enganche al motor B6.
- `run_scenario` de B12 acepta un observador opcional para integrar el núcleo sin alterar la evidencia.

No implementa máquina de estados, árbitro de comandos, control, PI, medición, supervisión, protecciones, configuración, diagnóstico ni comunicaciones de aplicación. Esas responsabilidades pertenecen a B14–B19.

## 2. Arquitectura

**HAL.** `hal::Clock`, `hal::AnalogInput`, `hal::EncoderInput`, `hal::Actuation` y `hal::Communication`; `hal::HardwareContext` agrupa punteros opcionales. La actuación y las comunicaciones reutilizan los contratos de B11 (`PwmOutput`, `DigitalLine`, `ByteChannel`, `RegisterBus`); no se duplican transportes. B24 añadió `Actuation::direction_line()` opcional (por defecto `nullptr`) para el puente único DC, sin romper los adaptadores B10 existentes; ver DEC-B24-001.

**Núcleo.** `core::Executor` ejecuta tareas periódicas con paso fijo, orden `(prioridad, registro)`, periodos y offsets alineados al paso y sin asignación dinámica en `tick`. Un salto de reloj o una secuencia incorrecta se rechaza; no se corrige silenciosamente. `core::Kernel` enlaza el contexto HAL con el ejecutor, inicializa en el instante de arranque y expone `step()`. No decide control ni protecciones.

**Independencia del simulador.** `hal/` y `core/` no incluyen B6 ni B10/B11. Los adaptadores de `integration/` son los únicos que conocen el simulador, los periféricos B10 y los drivers B11.

**Integración B6–B12.** `integration::EngineClock` toma el tiempo del motor B6; `attach_kernel_to_engine` registra el núcleo en el paso del motor; los adaptadores B10 exponen ADC, decoder, PWM/GPIO y UART/registros. El observador de `run_scenario` permite ejecutar el núcleo dentro de un escenario B12 sin modificar el modelo ni la evidencia.

## 3. Contratos de ejecución

| Contrato | Comportamiento |
|---|---|
| Tarea | Periodo y offset múltiplos del paso; offset menor que el periodo; registro antes del primer `tick` |
| Orden | `(prioridad ascendente, orden de registro)` |
| Tiempo | `tick` debe coincidir exactamente con la siguiente frontera; un salto lanza error |
| Inicialización | `Kernel::initialize` en el instante de arranque del reloj; una sola vez |
| HAL | Operaciones devuelven `DriverError`; el HAL no decide protecciones |
| Sustitución | Un HAL físico puede reemplazar los adaptadores sin cambiar `core/` |

Los errores de configuración y de secuencia temporal lanzan excepciones controladas en B13. La política de falla en operación y el estado seguro corresponden a B15; B13 no los declara.

## 4. Integración verificada con B12

- `nominal_dc_motor` se ejecuta con un núcleo B13, ADC/decoder/PWM/GPIO B10, UART B10 y Modbus B11. El digest del escenario coincide con la ejecución sin núcleo: la integración no altera la planta.
- `sensory_encoder_disconnect` se ejecuta alimentando un decoder B10 desde las salidas del encoder B9. Tras la falla, el conteo leído por una tarea del núcleo se congela; el digest coincide con la ejecución sin núcleo.
- Tareas de 1 ms sobre un paso B6 de 100 µs y de 10 µs verifican el orden y la sincronización.

## 5. Verificación ejecutada

`make test` ejecuta B6 (13 casos, 53 comprobaciones), B7 (16, 117), B8 (29, 177), B9 (15, 110), B10 (13, 108), B11 (13, 145), B12 (11, 272) y B13 (6, 57): **116 casos y 1039 comprobaciones, 0 fallos**.

B13 cubre: orden determinista y validación del ejecutor; inicialización y paso del núcleo; rechazo de saltos de reloj y de registro tardío; contratos HAL con dobles de prueba; adaptadores ADC y encoder con rango/falla; enganche al motor B6; escenario nominal B12 con núcleo y Modbus B11; propagación de la falla de encoder B12 al HAL del núcleo; digest idéntico con y sin observador.

## 6. Límites y pendientes

- Sin B14: no hay control de movimiento, PI, rampas ni medición M/T.
- Sin B15: no hay supervisión, protecciones, estado seguro ni política de fallas; el rechazo de deriva del ejecutor no sustituye una protección.
- Sin B16–B19: no hay estados/comandos, configuración, diagnóstico ni comunicaciones de aplicación.
- Sin hardware: no se demuestran plazos, jitter, niveles eléctricos, aislamiento ni watchdog físico.
- El contexto HAL de B13 contiene una instancia de cada interfaz; la ampliación a múltiples ejes o buses pertenece a B14/B19/B24.
- Sin B21, validación física, validación industrial ni aceptación de riesgos.

## 7. Trazabilidad

| Requisito | Aporte B13 | Límite |
|---|---|---|
| RF-011–RF-014 | Contratos de adquisición y comunicación | No valida, detecta ni protege |
| RF-015, RF-019 | Contratos de actuación y etapa | No implementa protecciones ni SOA |
| RNF-001 | Ejecución determinista de paso fijo | No demuestra plazos físicos |
| RNF-005 | Esqueleto de ejecución y contratos | Watchdog y diagnóstico en B15/B18 |
| HZ-013, HZ-014, HZ-016 | Interfaces para integrar medición/comunicaciones/controlador | Sin mitigación ni eficacia protectora |

## 8. Referencias

- `include/controlcore/hal/`
- `include/controlcore/core/`
- `include/controlcore/integration/`
- `tests/test_core.cpp`
- `docs/02-arquitectura/arquitectura-firmware.md`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/04-modulos/escenarios-B12.md`
- `docs/07-roadmap/plan-maestro.md`
