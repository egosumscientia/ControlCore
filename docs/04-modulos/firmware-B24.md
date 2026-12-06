# Firmware y adaptadores HAL — B24 (alcance software)

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Bloque:** B24 — Firmware y drivers · **Fase:** software previa a B23
**Versión:** 0.2 · **Fecha:** 2026-12-06
**Estado:** alcance software implementado y verificado en host; **firmware completo compilado y enlazado para ESP32-S3 con ESP-IDF v5.4.5**. SCL no compilado por bloqueo de herramienta propietaria. **Sin flasheo, sin energización y sin validación física.**
**Mandato:** finalización de alcances software B24/B25/B27 antes de toda actividad física.

## 1. Alcance y separación

| Alcance | Estado |
|---|---|
| Núcleo portable C++20 reutilizado (B13–B18 y B14) | Implementado; ejecutado en host |
| Adaptadores HAL ESP-IDF (GPIO, MCPWM, ADS8688/SPI, PCNT, UART, SPI, I²C, W5500, NVS, watchdog) | Implementados, **compilados y enlazados** para ESP32-S3 con ESP-IDF v5.4.5 |
| Puerto funcional SCL | Implementado como fuente; **no compilado** (TIA Portal ausente) |
| Compilación host del firmware portable | Ejecutada y superada |
| Compilación y enlace ESP32-S3 (imagen completa) | **Ejecutada y superada** (IDF v5.4.5) |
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
| Compilación ESP32-S3 | **Ejecutada**: ver §5.1 |
| Compilación SCL | **Bloqueada**: TIA Portal propietario ausente (ver §5.2) |

Las pruebas cubren perfiles y conflictos de pines, governor, watchdog, ausencia
de reanudación, enclavamiento, carga y escritura de configuración, fallo de
persistencia, pérdida de enlace híbrido, mapeo DC de puente único y fallas de los
adaptadores host.

## 5.1. Compilación ESP32-S3

| Elemento | Valor |
|---|---|
| ESP-IDF | v5.4.5 |
| Toolchain | xtensa-esp-elf-gcc 14.2.0 (crosstool-NG esp-14.2.0_20260121) |
| CMake / Ninja / Python | 4.5.1 / 1.13.2 / 3.12.16 |
| Target | esp32s3 |
| Comandos | `. $HOME/esp/esp-idf/export.sh`; `idf.py -C firmware/esp32s3 set-target esp32s3`; `idf.py -C firmware/esp32s3 build` |
| Resultado | `build-exit=0`; sin errores de compilación ni enlace |
| Imagen | `build/controlcore_esp32s3.bin`, 679 248 bytes, SHA-256 `4697c6a271740fea867165ed2154e801695928e7a63e13d16c63415077ef0e56` |
| ELF | `build/controlcore_esp32s3.elf`, 11 791 340 bytes, SHA-256 `89884b79e259652e3908050d8da3b2ff985c701d6562e8e93c33f13b09cca754` |
| Mapa | `build/controlcore_esp32s3.map`, 11 390 994 bytes |
| Bootloader / tabla | 20 976 / 3 072 bytes |
| Tamaño (`idf.py size`) | Flash Code 423 994 B; Flash Data 164 688 B; DIRAM 81 019/341 760 B (23,71 %); IRAM 16 383/16 384 B (99,99 %); imagen 679 136 B |
| Configuración | `CONFIG_ETH_SPI_ETHERNET_W5500=y`, `CONFIG_COMPILER_CXX_EXCEPTIONS=y`, `CONFIG_FREERTOS_HZ=1000`, target esp32s3 |

Correcciones demostradas por el compilador: tipo `mcpwm_cmpr_handle_t` (era
`mcpwm_cmp_handle_t`) y conversión explícita de `counts_per_revolution` a
`double`. No se modificó nada más. Los artefactos no se flashearon.

## 5.2. Bloqueo SCL

El SCL de Siemens se compila con TIA Portal (Windows, licencia propietaria) o su
toolchain de ingeniería; no existe compilador SCL autónomo distribuido. El
entorno es macOS arm64 sin TIA Portal, Wine ni licencia. Sustituirlo por un
parser ST genérico no compilaría `FUNCTION_BLOCK`, `S7_Optimized_Access`, `TON`
ni los tipos Siemens, y no produciría artefactos para S7-1200 G2; por eso no se
declara compilado ni se simula la compilación. Se requiere TIA Portal o una
estación Windows licenciada para continuar.

## 6. Límites y pendientes físicos

- Confirmar pines, niveles activos, ADC, encoder y buses contra el esquemático B23.
- Medir WCET, jitter, pila y consumo reales sobre la imagen compilada; la
  compilación no aporta esas mediciones.
- Verificar la cadena de habilitación, el watchdog externo y la persistencia sin
  energización y después con autorización física.
- Implementar y validar el puente multifase cuando B23 lo defina; el perfil
  físico actual es un eje DC de puente único.
- Resolver el bloqueo de herramienta SCL y ejecutar la prueba de equivalencia.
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
- Riesgo pendiente: el adaptador SCL no ha sido compilado; el adaptador ESP32 sí,
  pero su comportamiento eléctrico y temporal no se ha validado.
