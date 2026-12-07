# Firmware B24 — ESP32-S3 y PLC

**Estado:** código implementado; puerto host compilado y verificado; **firmware
completo compilado y enlazado para ESP32-S3** con ESP-IDF v5.4.5. SCL no
compilado: TIA Portal propietario ausente. Sin flasheo, energización ni
validación física.

## Estructura

| Ruta | Contenido |
|---|---|
| `include/controlcore/firmware/hardware_profile.hpp` | Asignaciones paramétricas de GPIO, PWM, ADC, encoder, UART, SPI, I²C, Ethernet, tiempos y watchdog. |
| `include/controlcore/firmware/runtime.hpp` | Aplicación portable: adquisición, ejecución del kernel C++20, estado seguro, watchdog y configuración local. |
| `include/controlcore/firmware/scan_engine.hpp` | Regla portable de supervisión de enlace y enclavamiento del estado seguro. |
| `include/controlcore/firmware/transport_governor.hpp` | Única regla de watchdog de enlace; compartida con el controlador virtual. |
| `include/controlcore/firmware/control_task.hpp` | Reutilización del controlador B14 sobre las medidas del firmware (perfil DC de puente único). |
| `include/controlcore/firmware/host_hal.hpp` | Adaptadores host y dobles de falla para ejecutar el mismo firmware en pruebas. |
| `firmware/esp32s3/` | Proyecto ESP-IDF: adaptadores GPIO, MCPWM, ADS8688/SPI, PCNT, UART, SPI, I²C, W5500, NVS y watchdog. |
| `firmware/plc-scl/` | Puerto funcional SCL equivalente. |

## Compilación

- Host (verificado): `make build/test_firmware build/test_integration_link build/test_robustness`.
- ESP32-S3 (verificado): ESP-IDF v5.4.5, `idf.py -C firmware/esp32s3 set-target esp32s3`
  y `idf.py -C firmware/esp32s3 build`. Artefacto principal:
  `build/controlcore_esp32s3.bin` (679 248 B, SHA-256
  `4697c6a2…ef0e56`).
- PLC (bloqueado): requiere TIA Portal (Windows, licencia propietaria) o una
  estación licenciada; no hay compilador SCL autónomo en macOS arm64. No se
  sustituye por un parser ST genérico.

## Límites

- Las asignaciones de pines son valores paramétricos de referencia, no
  documentación eléctrica aprobada (B23 suspendido). Se corrigieron GPIO 22–23,
  inexistentes en ESP32-S3.
- La compilación no aporta WCET, jitter, consumo ni validación eléctrica.
- El perfil físico implementado es un eje DC de puente único (VNH5019). Las
  etapas multifase requieren el diseño electrónico de B23.
- No se declaran WCET, jitter ni determinismo físico. Las métricas de
  `test_robustness` son de host y simulación.
- La cadena de habilitación, el watchdog externo y la persistencia NVS/FRAM
  requieren verificación no energizada y luego física en B24/B26.

## Seguridad de producción (pendiente de autorización)

El perfil de desarrollo **no** habilita Secure Boot, cifrado de flash ni
cifrado de NVS. `sdkconfig.production.defaults` documenta las opciones
requeridas y no se aplica automáticamente. Su activación exige autorización de
makeAutomatic, custodia de la clave de firma, aprovisionamiento de eFuse y
validación física; es irreversible en el dispositivo. Hasta entonces, el
firmware no debe declararse protegido frente a lectura o reflasheo físico.
