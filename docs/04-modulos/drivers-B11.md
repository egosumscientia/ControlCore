# Drivers y protocolos — B11

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B11
**Decisiones:** ADR-002; ADR-004; P-B35-10; P-B35-17
**Límites:** Drivers y Modbus RTU sobre dispositivos, periféricos y transportes emulados de B7–B10. Sin hardware, validación física, B12, control B13/B14, protecciones B15 ni declaración industrial.

## 1. Alcance

Biblioteca C++20 header-only en `include/controlcore/drivers/` que implementa:

- Modbus RTU maestro y esclavo sobre UART/RS-485 B10.
- Perfil de registros ControlCore aprobado (9 entradas y 5 holding).
- Drivers de etapa de potencia, encoder, sensor analógico y dispositivo de registros SPI/I2C.
- Adaptadores B10 que separan los drivers del entorno de simulación.

Los perfiles numéricos son valores virtuales de referencia; no seleccionan fabricante, componente ni límite industrial (B22).

## 2. Separación arquitectónica

- **Núcleo de drivers:** `common/transport.hpp` define `ByteChannel`, `RegisterChannel`, `PwmOutput`, `DigitalLine` y `RegisterBus`, además del vocabulario de errores IF-*.
- **Independencia de simulación:** las cabeceras de `drivers/common/`, `drivers/modbus/` y `drivers/devices/` no incluyen B6 ni B10. La temporización se recibe como nanosegundos enteros cuando el protocolo la necesita.
- **Adaptadores:** `adapters/b10_adapters.hpp` enlaza los drivers con UART/RS-485, SPI, I2C, ADC, decoder, PWM y GPIO de B10. B24 podrá sustituirlos por un HAL físico sin modificar los drivers.
- **Sin duplicación B10:** los adaptadores usan los contratos existentes; no reproducen registros, FIFO, temporización ni transacciones.

## 3. Modbus RTU

Parámetros implementados conforme a `docs/02-arquitectura/interfaces-comunicaciones.md`:

| Parámetro | Valor |
|---|---|
| Modo | RTU sobre RS-485, 115 200 8E1 |
| Esclavo | 1 |
| Integridad | CRC-16/MODBUS, polinomio 0xA001, inicial 0xFFFF, byte bajo primero |
| Funciones | 0x03, 0x04, 0x06, 0x10 |
| Timeout de respuesta | 50 ms |
| Intentos | 3 (150 ms) |
| Silencio de trama | 1,750 ms (>19 200 baudios), configurable |
| Entradas (0x04) | 0 estado; 1 falla; 2 rpm; 3 referencia; 4 corriente 0,01 A; 5 tensión 0,01 V; 6 temperatura 0,1 °C; 7 duty 0,01 %; 8 secuencia |
| Holding (0x03/0x06/0x10) | 0 comando; 1 referencia rpm; 2 aceleración; 3 desaceleración; 4 modo |
| Signo | Complemento a dos de 16 bits |

**Maestro.** Máquina de estados `Sending → Waiting → Complete/Failed`. Transmite la trama por streaming si el canal devuelve `Busy`; el timeout de 50 ms se cuenta desde el fin de la transmisión (`tx_idle`), no desde la aceptación en FIFO; reintenta ante timeout, CRC inválido, error de transporte o respuesta mal formada. Una respuesta de excepción es una respuesta válida: finaliza sin reintento y se informa como `ExceptionResponse`. La CRC, la unidad, la función, el conteo, el eco de escritura y la longitud se validan antes de aceptar datos.

**Esclavo.** Enmarca por longitud esperada las funciones conocidas y por silencio RTU las desconocidas. Descarta silenciosamente CRC inválido y tramas de otra unidad; aplica escrituras broadcast sin responder; responde excepciones 01 (función), 02 (dirección), 03 (valor) y 04 (fallo del esclavo). Las escrituras múltiples se validan completas antes de aplicar cualquier registro.

**Registro.** `MemoryRegisterTable` implementa la tabla; las constantes `controlcore_map::Input` y `Holding` fijan el mapa aprobado. Modbus no es función de seguridad; obsolescencia, heartbeat y arbitraje de comandos pertenecen a B13/B19.

## 4. Drivers

**Etapa de potencia (`PowerStageDriver`).** Controla PWM, habilitación de compuerta y línea de falla. Ante falla o error de transporte aplica el estado seguro (PWM deshabilitado, duty 0, enable bajo) y enclava; `clear_fault()` exige línea sana y deja la etapa deshabilitada, sin reanudación automática. Es comportamiento local del driver, no una protección B15.

**Encoder (`EncoderDriver`).** Lee conteo y estado del decoder, calcula delta con aritmética de 32 bits, sentido, índice, posición y validez. Glitch o falla de decoder producen `IntegrityError` y muestra inválida. La medición M/T de velocidad corresponde a B14.

**Sensor analógico (`AnalogSensorDriver`).** Inicia una conversión ADC, sondea estado con timeout, lee el canal, convierte a tensión y aplica ganancia/desplazamiento del perfil. Distingue `Busy`/`NotReady`, `OutOfRange` por sobre-rango y `IntegrityError` por falla o overrun.

**Dispositivo de registros (`RegisterDeviceDriver`).** Lectura/escritura de byte y `update_bits` sobre SPI o I2C; no impone reintentos, que quedan en la capa de control/supervisión.

## 5. Verificación ejecutada

`make test` ejecuta B6 (13 casos, 53 comprobaciones), B7 (16, 117), B8 (29, 177), B9 (15, 110), B10 (13, 108) y B11 (13, 145): **710 comprobaciones, 0 fallos**.

B11 cubre: vectores CRC-16 y mapa de registros; lectura 0x03/0x04 y escritura 0x06/0x10 maestro–esclavo sobre UART B10; excepciones 01/02; broadcast y filtro de dirección; agotamiento de 3 intentos con timeout; reintento y recuperación tras CRC inválido; excepción sin reintento; determinismo de una secuencia; etapa de potencia con habilitación, falla enclavada y recuperación explícita, integrada con PWM/GPIO B10 y puente B8; encoder con delta, sentido, índice, inversión y glitch; sensor B9 → ADC B10 → conversión, sobre-rango y timeout; drivers SPI/I2C, actualización de bits y dispositivo ausente; validación de perfiles.

No se contrastaron hojas de datos, instrumentos físicos ni normas.

## 6. Límites y pendientes

- Sin hardware ni validación física; los adaptadores B10 no demuestran plazos, jitter ni niveles eléctricos reales.
- B12 aporta escenarios reproducibles e inyección de fallas; los escenarios de comunicación se apoyan en este protocolo.
- Sin B13–B15: no hay núcleo, control, supervisión ni protección de sistema; el enclavamiento del driver no sustituye una función de seguridad.
- Modbus implementa 0x03/0x04/0x06/0x10; coils, diagnóstico serie, multi-maestro y pasarelas no están incluidos.
- Sin selección de fabricante ni perfiles definitivos; B22/B24 deberán fijar componentes, calibración, mapas físicos y tiempos.
- El adaptador UART no conmuta la habilitación del transceptor RS-485; debe establecerse como en B10 antes de transmitir.
- La CRC detecta corrupción; no autentica ni protege contra ataques.

## 7. Referencias

- `include/controlcore/drivers/`
- `tests/test_drivers.cpp`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/02-arquitectura/arquitectura-general.md`
- `docs/04-modulos/perifericos-B10.md`
- `docs/04-modulos/escenarios-B12.md`
- `docs/04-modulos/emulacion-B9.md`
- `docs/04-modulos/electronica-potencia-B8.md`
- `docs/07-roadmap/plan-maestro.md`
