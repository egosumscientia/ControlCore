# Periféricos, buses e interfaces virtuales — B10

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B10
**Límites:** Interfaces y transportes virtuales; sin B11 (drivers y protocolos), hardware, validación física ni declaración industrial.

## 1. Alcance

Biblioteca C++20 header-only en `include/controlcore/peripherals/` para periféricos registrados, buses virtuales e interfaces de transacción. Se integra con B6 (temporización), B8 (PWM/puente) y B9 (sensores/encoder) sin modificar sus contratos.

## 2. Separación arquitectónica

- **Dispositivo:** `VirtualDevice` con lectura/escritura de registros, `tick(TimeNs)` y presencia. `RegisterDevice` implementa un banco de registros.
- **Transporte:** UART/RS-485, SPI e I2C con temporización, transacciones y errores. No implementan protocolos de aplicación.
- **Interfaz de dispositivo sobre bus:** `RegisterSpiSlave` y `RegisterI2cSlave` traducen transacciones a registros; son interfaces B10, no drivers B11.
- **Scheduler:** `PeripheralScheduler` agrupa tickers y se engancha a una tarea periódica de B6. No modifica el paso de B6.

## 3. Registros

`RegisterBank` soporta valor de reset, máscara de escritura, lectura protegida, lectura que limpia, escritura 1-para-limpiar y errores de acceso (no mapeado, lectura/escritura protegida, escritura enmascarada). Los periféricos exponen índices de registro, no direcciones de memoria físicas.

## 4. Periféricos

- **GPIO:** hasta 32 pines; dirección, dato de entrada/salida, estado de falla. Fallas: atascado alto/bajo y cortocircuito por pin. La lectura aplica la falla; el registro de estado la señaliza.
- **ADC:** 1–32 canales, 8–24 bits, referencia, tiempo de conversión, secuencia automática, resultados, sobrecarga y fuera de rango. Integración verificada con un sensor B9.
- **PWM:** 1–16 canales, frecuencia, ciclo de trabajo (0–10000), habilitación y falla. Salida de un solo extremo; el tiempo muerto complementario pertenece a B8.
- **Decoder de cuadratura:** conteo 4x, dirección, índice, filtro de pulso mínimo y error de salto. Integrado con el encoder B9.
- **Watchdog:** timeout, habilitación, patada y bandera de expiración.

## 5. Buses

**UART / RS-485.** Enlace punto a punto full-duplex o half-duplex. Baudios, datos, paridad, bits de parada, FIFO de TX/RX, tiempo de trama y turnaround. Errores: desbordamiento de TX/RX, framing, paridad, desconexión y colisión RS-485. Registros DATA/STATUS/CONTROL/ERROR. La habilitación de driver RS-485 es parte de CONTROL.

**SPI.** Maestro con reloj, modo 0–3, selección de esclavo, tamaño máximo y transferencia full-duplex. Duración determinista por bits/reloj; errores de ocupado, modo, chip select y desbordamiento. `RegisterSpiSlave` usa dos bytes: dirección (bit 7 = lectura) y dato.

**I2C.** Maestro único, reloj, timeout, direcciones de 7 bits, ACK/NACK, ocupado y error de dirección. `RegisterI2cSlave` implementa puntero de registro con autoincremento. No se modela arbitraje multi-maestro ni clock stretching.

## 6. Integración

- `PeripheralScheduler` ejecuta los `tick` desde una tarea B6; la prueba verifica que un byte UART completo se entrega en la frontera correcta. El scheduler debe sobrevivir al motor de simulación al que se engancha.
- El ADC consume la salida de un sensor B9 y devuelve el código crudo.
- El decoder consume A/B/Z del encoder B9 y reproduce el conteo.
- El PWM se usa como ciclo de trabajo de un puente H B8; la salida promediada coincide con la relación del puente.

## 7. Verificación ejecutada

`make test` ejecuta B6 (13 casos, 53 comprobaciones), B7 (16, 117), B8 (29, 177), B9 (15, 110) y B10 (13, 108): **565 comprobaciones, 0 fallos**.

B10 cubre: registros, máscaras, W1C, lectura que limpia y errores; GPIO y falla atascada; ADC temporización, resultados, overrun, overrange y sensor B9; PWM temporización, saturación, falla y puente B8; decoder cuadratura, índice, glitch y encoder B9; watchdog; UART temporización, FIFO, framing, paridad, desconexión y formato incompatible; colisión RS-485; SPI registro, ocupado, modo, CS y overrun; I2C registro, NACK, dirección, ocupado y timeout; scheduler B6; repetición determinista; validación de configuraciones.

No se contrastaron hojas de datos, instrumentos físicos ni normas.

## 8. Límites y pendientes

- Sin B11: no hay drivers de protocolo, pilas de aplicación ni adaptación a hardware real.
- Sin interrupciones, DMA, NVIC ni arbitraje multi-maestro; las transacciones son síncronas o tick-based.
- I2C sin clock stretching ni multi-maestro; SPI sin colas DMA; UART punto a punto.
- La temporización es virtual y no demuestra jitter ni plazos de un controlador físico.
- Los registros usan índices internos; el mapa de direcciones físico, niveles eléctricos, aislamiento y terminación pertenecen a B22/B23.
- Sin validación física ni declaración de aptitud industrial.

## 9. Referencias

- `include/controlcore/peripherals/`
- `tests/test_peripherals.cpp`
- `docs/04-modulos/motor-simulacion-B6.md`
- `docs/04-modulos/electronica-potencia-B8.md`
- `docs/04-modulos/emulacion-B9.md`
- `docs/07-roadmap/plan-maestro.md`
