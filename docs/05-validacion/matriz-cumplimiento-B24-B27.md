# Matriz de cumplimiento software — B24, B25 y B27

**Versión:** 1.1 · **Fecha:** 2026-12-06
**Estado:** alcances software B24/B25/B27 implementados, compilados en host y
verificados virtualmente; firmware ESP32-S3 compilado y enlazado con ESP-IDF
v5.4.5; SCL bloqueado por herramienta propietaria; alcances físicos pendientes.
B22 v0.3 aceptado.
**Decisiones:** mandato del responsable 2026-12-06; DEC-B21-002; DEC-B22-001.

## 1. Estados

| Código | Significado |
|---|---|
| **I** | Implementado en código |
| **C** | Compilado en el entorno disponible (host u objetivo) |
| **V** | Verificado virtualmente con evidencia ejecutable |
| **N** | No ejecutado por falta de herramienta/hardware |
| **P** | Pendiente físico, sujeto a B23/B26 y autorización |

Ningún estado **V** implica validación física, WCET, jitter, PL/SIL ni
conformidad industrial.

## 2. B24 — Firmware y drivers

| Capacidad | I | C | V | N | P |
|---|---|---|---|---|---|
| Firmware portable ESP32 sobre núcleo C++20 | ✔ | ✔ host | ✔ | ESP-IDF | B23/B26 |
| HAL GPIO, PWM, ADC, encoder, UART, SPI, I²C | ✔ | ✔ host | ✔ | ESP-IDF | B23 |
| HAL Ethernet W5500 y watchdog externo | ✔ | ✔ host | ✔ host | ESP-IDF | B23 |
| Persistencia dos ranuras y recuperación | ✔ | ✔ | ✔ | NVS real | B24/B26 |
| Equivalente funcional PLC en SCL | ✔ | — | — | TIA Portal propietario | B24/B26 |
| Asignaciones paramétricas dependientes del hardware | ✔ | ✔ | ✔ | — | Confirmar B23 |
| Compilación y enlace ESP32-S3 | ✔ | ✔ objetivo (IDF v5.4.5) | — | — | B24 |
| Pruebas no energizadas y de adaptación | — | — | — | — | B24 |

Evidencia: `tests/test_firmware.cpp` (10 casos/147 comprobaciones), `make test`;
ESP32-S3: `controlcore_esp32s3.bin` 679 248 B (SHA-256 `4697c6a2…ef0e56`) y
`.elf` 11 791 340 B, compilados con ESP-IDF v5.4.5 / xtensa-esp-elf-gcc 14.2.0.
Limitación: el SCL no fue compilado; TIA Portal no está disponible en macOS arm64.

## 3. B25 — Integración software

| Capacidad | I | C | V | N | P |
|---|---|---|---|---|---|
| Integración firmware–banco virtual | ✔ | ✔ | ✔ | — | B25 físico |
| Frontera de dispositivo preparada para HIL/real | ✔ | ✔ | ✔ (doble no disponible) | HIL real | B25 |
| Equivalencia funcional con plataforma virtual | ✔ | ✔ | ✔ | — | B25 |
| Comunicaciones, adquisición, actuación y comandos | ✔ | ✔ | ✔ | — | B25 |
| Configuración y protecciones por la misma vía | ✔ | ✔ | ✔ | — | B25 |
| Siete familias y 16 variantes sin duplicar algoritmos | ✔ | ✔ | ✔ | — | B25 |

Evidencia: `tests/test_integration_link.cpp` (6 casos/100 comprobaciones).
Limitación: el backend conectado es el banco virtual; no hay dispositivo real ni
HIL.

## 4. B27 — Robustez y rendimiento software

| Capacidad | I | C | V | N | P |
|---|---|---|---|---|---|
| Consumo de memoria (asignaciones en control) | ✔ | ✔ | ✔ host: 0 | RAM objetivo | B27 |
| Recursos y tamaño | ✔ | ✔ | ✔ host ABI | Medición objetivo | B27 |
| Concurrencia (aislamiento de instancias) | ✔ | ✔ | ✔ | FreeRTOS/doble núcleo | B27 |
| Temporización virtual y estabilidad prolongada | ✔ | ✔ | ✔ 10 min virtuales | WCET/jitter reales | B27 |
| Recuperación y watchdog | ✔ | ✔ | ✔ | Hardware | B27 |
| Degradación por comunicaciones/periféricos/persistencia | ✔ | ✔ | ✔ | Hardware | B27 |
| Corrección de deficiencias demostradas | ✔ | ✔ | ✔ (STOPPING) | — | B27 |
| Separación métricas virtuales/estimaciones/mediciones reales | ✔ | — | ✔ | — | — |

Evidencia: `tests/test_robustness.cpp` (6 casos/49 comprobaciones). Métricas:
0 asignaciones, ≈30,2 ns/ciclo host, 600 000 ciclos, 1000/104 bytes host.
Limitación: ninguna cifra es WCET, jitter ni consumo del objetivo.

## 5. Requisitos y seguridad

| Referencia | Evidencia software | Límite |
|---|---|---|
| RNF-001 desempeño | B24/B27 host; B14 virtual | Sin medición física |
| RNF-002 configuración íntegra | Dos ranuras en firmware; fallo de escritura | NVS/FRAM reales pendientes |
| RNF-005 detección de fallas internas | Watchdog, estado seguro, enclavamiento | Cadena física pendiente |
| SR-001 habilitación condicionada | Estado seguro y bloqueo por fallas | Cadena de habilitación física |
| SR-006 realimentación inválida | Encoder inválido → estado seguro | Sensor físico |
| SR-007 pérdida de comunicación | Watchdog y banda de enlace; sin reanudación | Enlace físico |
| SR-012 alimentación/arranque | Sin reanudación automática; watchdog | Reinicio eléctrico real |
| SR-013 configuración inválida | Bloqueo por persistencia/configuración | Medio físico |
| SR-014 compuerta física | No se energizó ni flasheó | Autorización B24/B26 |

## 6. Conclusión

Los alcances software autorizados están implementados, compilados en host y
verificados en simulación; el firmware ESP32-S3 está compilado y enlazado para
el objetivo. El SCL sigue bloqueado por la herramienta propietaria. **No existe
validación física.** B23, B26, B28–B32 y los alcances físicos de B24/B25/B27
permanecen suspendidos.
