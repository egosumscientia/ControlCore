# DEC-B10-001 — Periféricos, buses e interfaces virtuales

**Fecha:** 2026-12-06 · **Bloque:** B10 · **Estado:** Implementada en B10; sujeta a aprobación formal del responsable.

## 1. Contexto

B6 aporta tiempo entero y tareas periódicas; B8/B9 aportan etapas y sensores. B10 debe representar registros, periféricos y buses sin introducir drivers o protocolos de aplicación (B11) ni dependencias de hardware.

## 2. Decisión

- Biblioteca header-only en `controlcore::peripherals`.
- `VirtualDevice` como contrato de dispositivo registrado; `RegisterBank` con reset, máscaras, W1C, lectura que limpia y errores.
- Periféricos: GPIO, ADC, PWM, decoder de cuadratura y watchdog.
- Transportes: UART/RS-485, SPI e I2C, con temporización entera en nanosegundos, transacciones, ocupado, errores y fallas configurables.
- Interfaces de registro sobre bus (`RegisterSpiSlave`, `RegisterI2cSlave`) separadas de los transportes.
- `PeripheralScheduler` engancha los `tick` a una tarea B6; no modifica el paso ni el reloj.
- Integración verificada con B9 (sensor/encoder) y B8 (PWM/puente); B6–B9 no se modifican.

## 3. Consecuencias

- Comportamiento determinista y reproducible; la temporización es virtual.
- Sin interrupciones, DMA, NVIC, arbitraje multi-maestro ni clock stretching.
- Sin drivers ni protocolos B11.
- Los mapas físicos, niveles eléctricos, aislamiento y terminación pertenecen a B22/B23.
- Sin validación física ni declaración industrial.

## 4. Referencias

- `docs/04-modulos/perifericos-B10.md`
- `docs/04-modulos/motor-simulacion-B6.md`
- `docs/04-modulos/electronica-potencia-B8.md`
- `docs/04-modulos/emulacion-B9.md`
- `AGENTS.md` §5, §9 y §10
