# Firmware y adaptadores HAL — B24 (alcance software)

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Bloque:** B24 — Firmware y drivers · **Fase:** software previa a B23
**Versión:** 0.1 · **Fecha:** 2026-12-06
**Estado:** alcance software implementado y verificado en host. **Sin compilación para ESP32-S3, sin compilación SCL, sin flasheo, sin energización y sin validación física.**
**Mandato:** finalización de alcances software B24/B25/B27 antes de toda actividad física.

## 1. Alcance y separación

| Alcance | Estado |
|---|---|
| Núcleo portable C++20 reutilizado (B13–B18 y B14) | Implementado; ejecutado en host |
| Adaptadores HAL ESP-IDF (GPIO, MCPWM, ADS8688/SPI, PCNT, UART, SPI, I²C, W5500, NVS, watchdog) | Implementados como fuente; **no compilados** (ESP-IDF ausente) |
| Puerto funcional SCL | Implementado como fuente; **no compilado** (TIA Portal ausente) |
| Compilación host del firmware portable | Ejecutada y superada |
| Flasheo, cableado, energización, WCET/jitter físico | **No realizados; prohibidos en este mandato** |

## 2. Arquitectura implementada

`firmware::FirmwareRuntime` es la aplicación portable. No contiene regulación,
protección ni máquina de estados: esas responsabilidades siguen en el núcleo. El
runtime posee:

1. Adquisición de tensión de bus, corriente, temperatura, encoder y línea de falla.
2. Ejecución del `core::Kernel` y de las tareas de control registradas.
3. Estado seguro forzado ante adquisición inválida, falla de persistencia, falla
   de enlace, watchdog expirado o error de actuación.
4. Enclavamiento del estado seguro sin reanudación automática; la liberación exige
   `acknowledge_safe_state()` y ningún fallo presente.
5. Configuración local por `config::DualSlotStore` sobre la ranura no volátil.
6. Watchdog expuesto por `WatchdogTimer`; solo se alimenta tras un ciclo completo
   y válido.

La regla de vigilancia de enlace es única (`firmware::TransportGovernor`) y la
comparte el controlador virtual B19. El mapa de proceso también es único
(`communication/process_image.hpp`) y lo comparten firmware, PLC y plataforma
virtual. La extensión `Actuation::direction_line()` es opcional y no altera a los
adaptadores existentes.

## 3. Adaptadores

| Contrato HAL | ESP32-S3 | Host de prueba |
|---|---|---|
| Reloj | `esp_timer` | `HostClock` / `StepClock` |
| GPIO | `driver/gpio` | `HostDigitalLine` |
| PWM | MCPWM 20 kHz | `HostPwmOutput` |
| ADC | ADS8688 por SPI, 16 bits | `HostAnalogInput` |
| Encoder | PCNT cuadratura | `HostEncoderInput` |
| UART/RS-485 | UART 115200 8E1 | `HostByteChannel` |
| SPI | `spi_master` | `HostRegisterBus` |
| I²C | `i2c` maestro | `HostRegisterBus` |
| Ethernet | W5500 + `esp_eth` | `HostNetwork` |
| Persistencia | NVS dos ranuras | `config::MemoryNvStorage` |
| Watchdog | task WDT + TPS3823 | `HostWatchdog` |

Las asignaciones de pines, canales, ganancias, tiempos y watchdog son
paramétricas (`HardwareProfile`). Los perfiles de referencia son valores de
trabajo, no documentación eléctrica aprobada.

## 4. PLC

`firmware/plc-scl/FB_ControlCoreAxis.scl` reproduce exclusivamente las reglas del
`ScanEngine`: observación, watchdog, enclavamiento y serialización. No reproduce
control ni protecciones. La equivalencia SCL↔C++ requiere TIA Portal o PLC/PLCSIM
y permanece pendiente; no se declara superada.

## 5. Verificación ejecutada

| Evidencia | Resultado |
|---|---|
| `tests/test_firmware.cpp` | 10 casos, 147 comprobaciones, 0 fallos |
| Compilación host (`clang++ -std=c++20 -Wall -Wextra -Wpedantic`) | Superada |
| Compilación ESP-IDF | **No ejecutada**: `idf.py` y toolchain ausentes |
| Compilación SCL | **No ejecutada**: TIA Portal ausente |

Las pruebas cubren perfiles y conflictos de pines, governor, watchdog, ausencia
de reanudación, enclavamiento, carga y escritura de configuración, fallo de
persistencia, pérdida de enlace híbrido, mapeo DC de puente único y fallas de los
adaptadores host.

## 6. Límites y pendientes físicos

- Confirmar pines, niveles activos, ADC, encoder y buses contra el esquemático B23.
- Compilar y revisar el proyecto ESP-IDF con la versión objetivo y medir WCET,
  jitter, pila y consumo reales.
- Verificar la cadena de habilitación, el watchdog externo y la persistencia sin
  energización y después con autorización física.
- Implementar y validar el puente multifase cuando B23 lo defina; el perfil
  físico actual es un eje DC de puente único.
- Ejecutar la prueba de equivalencia SCL.
- No se declara aptitud industrial, PL/SIL ni conformidad.

## 7. Calidad y reutilización

- Reutilizados: `core::Kernel`, `config::DualSlotStore`, `MemoryNvStorage`,
  `control::MotorController`, contratos HAL B13 y mapa de proceso B19.
- Nuevos: `HardwareProfile`, `StepClock`, `TransportGovernor`, `ScanEngine`,
  `FirmwareRuntime`, `FirmwareControl`, servicios de watchdog/enlace y adaptadores
  host/ESP32/SCL. Se justifican por la frontera física y no duplican control,
  protección ni estado.
- Duplicación eliminada: watchdog y aplicación de comandos ahora son reglas
  únicas compartidas por plataforma virtual y firmware.
- Refactorizaciones: extracción de `TransportGovernor` y
  `ProcessImageApplier`; extensión opcional de `Actuation`. Regresión B19/B21 sin
  fallos.
- Riesgo pendiente: los adaptadores ESP32/SCL no han sido compilados en su
  toolchain; su corrección de API queda sujeta a la primera compilación real.
