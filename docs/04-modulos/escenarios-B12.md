# Inyección de fallas y escenarios de prueba — B12

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B12
**Decisiones:** ADR-002; ADR-003; ADR-004; P-B35-03; P-B35-10
**Límites:** Escenarios virtuales deterministas sobre B6–B11. Sin control B13/B14, protecciones B15, B21, hardware, validación física ni aceptación de riesgos.

## 1. Alcance

Biblioteca C++20 header-only en `include/controlcore/scenarios/`:

- Vocabulario común de escenarios, fallas, estímulos, criterios y evidencias.
- Plan de fallas que agrupa los mecanismos existentes de B8, B9 y B10 sin crear modelos nuevos.
- Ejecutor determinista de modelos B6–B10 con captura de evidencias y SHA-256.
- Ejecutor de escenarios Modbus/UART B10–B11 con reintentos y fallas transitorias.
- Biblioteca de 17 escenarios nominales y de falla.
- Catálogo de cobertura de los 50 tipos de falla expuestos por B8–B10.

No implementa detección, diagnóstico ni respuesta de protección; aporta condiciones, estímulos y evidencia para B13–B15 y B21.

## 2. Separación e integración

- **Fallas:** `FaultEvent` es una variante de `power::FaultSpec`, `emulation::FaultWindow` y `peripherals::FaultWindow`. `fault_plan.hpp` las agrupa en las schedules originales; no duplica su lógica.
- **Modelos:** `run_scenario` construye un `sim::SimulationEngine` B6 con un `PhysicalModel` B7–B10 y aplica condiciones iniciales, estímulos y capturas mediante las interfaces existentes.
- **Comunicaciones:** `run_communication_scenario` usa UART B10, esclavo/maestro Modbus B11 y el adaptador existente; no crea un transporte ni un protocolo alternativo.
- **Evidencia:** cada muestra contiene tiempo, etiquetas, valores y hash SHA-256. El registro incluye criterios, requisitos, peligros y un digest determinista.

## 3. Biblioteca de escenarios

| ID | Categoría | Condición | Criterio principal |
|---|---|---|---|
| `nominal_dc_motor` | Nominal | Escalón de tensión y retorno a cero | Velocidad y corriente nominales; temperatura estable |
| `electrical_switch_short_transient` | Eléctrica | Dos interruptores de la misma rama en cortocircuito, 10 ms | `shoot_through` detectado y eliminado |
| `electrical_power_loss_persistent` | Eléctrica | Pérdida de fuente permanente a 5 ms | Colapso de bus y subtensión |
| `mechanical_load_jam_transient` | Mecánica | Atasco de carga, 20 ms | `load_jammed` activo y luego nulo |
| `mechanical_load_loss_persistent` | Mecánica | Pérdida de carga permanente | `load_lost` y par de carga nulo |
| `mechanical_brake_stuck` | Mecánica | Freno atascado aplicado | `brake_stuck`, sin liberación |
| `mechanical_actuator_stuck` | Mecánica | Actuador lineal bloqueado | Falla señalizada y velocidad nula |
| `thermal_overload_high_ambient` | Térmica | Motor bloqueado a 12 V, ambiente 60 °C, 2 s | Aumento de temperatura de devanado |
| `thermal_cooling_degraded` | Térmica | Conductancia ambiente reducida, 24 V, 4 s | Aumento de temperatura de devanado |
| `sensory_encoder_disconnect` | Sensorial | Encoder desconectado | Realimentación inválida y falla |
| `sensory_sensor_stuck_and_out_of_range` | Sensorial | Corriente atascada y tensión fuera de rango | Ambas condiciones señalizadas |
| `sensory_sensor_disconnected` | Sensorial | Sensor de corriente desconectado | Medida inválida y falla |
| `comm_modbus_nominal` | Comunicación | Lectura Modbus sin fallas | Respuesta correcta, un intento |
| `comm_uart_disconnect_transient` | Comunicación | Desconexión de enlace, 0,3 ms | Reintento y transacción completa |
| `comm_uart_disconnect_persistent` | Comunicación | Enlace caído permanente | Tres intentos y falla |
| `comm_uart_parity_transient` | Comunicación | Paridad corrupta, 0,3 ms | Reintento y transacción completa |
| `comm_uart_framing_transient` | Comunicación | Error de trama, 0,3 ms | Reintento y transacción completa |

Los escenarios eléctricos usan fallas combinadas de dos interruptores; los sensoriales combinan dos fallas. Las fallas transitorias y persistentes se seleccionan con `duration_s` (cero = permanente). La activación temporal usa los schedules originales.

## 4. Cobertura de fallas

| Familia | Tipos | Con escenario B12 | Solo mecanismo |
|---|---:|---:|---:|
| B8 potencia | 6 | 2 | 4 |
| B9 emulación | 24 | 8 | 16 |
| B10 periféricos | 20 | 3 | 17 |
| **Total** | **50** | **13** | **37** |

Con escenario: `ShortedSwitch`, `PowerLoss`, `SensorDisconnected`, `SensorStuck`, `SensorOutOfRange`, `EncoderDisconnected`, `LoadJam`, `LoadLossOfLoad`, `BrakeStuckEngaged`, `ActuatorStuck`, `UartFraming`, `UartParity`, `UartDisconnected`.

Los 37 restantes están disponibles mediante el mismo `FaultEvent` y su mecanismo está verificado en las pruebas de B8–B10, pero no cuentan con un escenario de sistema B12. Los huecos principales son fallas de diodo/fase/rama, sensores de ganancia/offset/ruido, encoder A/B/índice, actuadores abiertos/cortos, GPIO, ADC, PWM, watchdog y buses SPI/I2C. Se documentan como pendientes; no se declaran cubiertos.

## 5. Trazabilidad a requisitos y riesgos

| Requisito | Escenarios B12 | Límite |
|---|---|---|
| RF-005, RF-007, RF-011 | `nominal_dc_motor`, mecánicos | Comportamiento de planta, no control B14 |
| RF-011–RF-013 | Escenarios sensoriales | Inyecta fallas; no implementa detección B15 |
| RF-014 | Escenarios de comunicación | Inyecta pérdida/corrupción; no implementa supervisión B13/B19 |
| RF-015, RF-019 | `electrical_switch_short_transient` | No hay protección ni SOA físico |
| RF-016 | Escenarios térmicos | Condición térmica parametrizada; no protección térmica |
| RF-017 | Escenarios mecánicos | No hay detección de bloqueo/pérdida B15 |
| RF-021 | `electrical_power_loss_persistent` | No hay recuperación ni reanudación condicionada |

Peligros referenciados: HZ-004, HZ-007, HZ-008, HZ-009, HZ-011, HZ-012, HZ-013, HZ-014 y HZ-018. La evidencia demuestra la inyección y el comportamiento observable de la planta; no demuestra la eficacia de una función de protección.

## 6. Verificación ejecutada

`make test` ejecuta B6 (13 casos, 53 comprobaciones), B7 (16, 117), B8 (29, 177), B9 (15, 110), B10 (13, 108), B11 (13, 145) y B12 (8, 141): **851 comprobaciones, 0 fallos**.

B12 cubre: agrupación y temporización de fallas; catálogo y resumen de cobertura; 17 escenarios con criterios de aceptación; repetición de cada escenario con digest idéntico; fallas combinadas; transitorias y persistentes; condiciones iniciales y estímulos; captura de evidencias; Modbus nominal, reintento exitoso y agotamiento de intentos; validación de definiciones inválidas.

La corrección del adaptador UART de B11 que impedía transmitir tras una desconexión latente se detectó mediante el escenario transitorio y se corrigió de forma mínima; las pruebas B11 siguen superadas.

## 7. Límites y pendientes

- Sin control B13/B14 ni protecciones B15: los escenarios no incluyen lazos cerrados ni respuestas de seguridad.
- Sin B21: no hay validación integral virtual ni aceptación de evidencias por el responsable.
- 37 de 50 tipos de falla carecen de escenario de sistema; su cobertura es solo de mecanismo.
- La categoría térmica usa condiciones parametrizadas (ambiente, conductancia, sobrecarga); B7 no define un tipo de falla térmica.
- La recuperación de fallas transitorias en el trayecto de respuesta puede verse limitada por el reintento inmediato y la colisión half-duplex de B10/B11; se documenta para revisión en B13/B19.
- La identidad del digest aplica dentro de la misma compilación, plataforma y semilla; no demuestra plazos ni jitter físicos.
- Sin hardware, validación física, validación industrial ni aceptación de riesgos.

## 8. Cierre de Fase II

Con B12 se cumplen los criterios de los bloques B6–B12 en alcance de simulación: motor determinista, modelos de motor, potencia, emulación, periféricos, drivers/protocolos y escenarios reproducibles con cobertura documentada. **La Fase II — Laboratorio virtual queda completada en simulación.** Ello no autoriza B13–B38, pruebas físicas ni declara aptitud industrial.

## 9. Referencias

- `include/controlcore/scenarios/`
- `tests/test_scenarios.cpp`
- `docs/04-modulos/motor-simulacion-B6.md`
- `docs/04-modulos/modelos-motores-B7.md`
- `docs/04-modulos/electronica-potencia-B8.md`
- `docs/04-modulos/emulacion-B9.md`
- `docs/04-modulos/perifericos-B10.md`
- `docs/04-modulos/drivers-B11.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/07-roadmap/plan-maestro.md`
