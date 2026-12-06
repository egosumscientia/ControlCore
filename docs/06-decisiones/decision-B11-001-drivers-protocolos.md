# DEC-B11-001 — Drivers y protocolos sobre dispositivos emulados

**Fecha:** 2026-12-06 · **Bloque:** B11 · **Estado:** Implementada en B11; sujeta a aprobación formal del responsable.

## 1. Contexto

B7–B10 aportan modelos de motor, potencia, sensores/actuadores y periféricos/buses registrados. ADR-004 aprueba Modbus RTU sobre RS-485 y drivers/perfiles antes de la transición física; ADR-002 exige separar HAL, drivers, transportes y dispositivos mediante contratos versionados. B11 debe ejecutar drivers y protocolos sobre lo emulado sin introducir hardware ni control.

## 2. Decisión

- Biblioteca header-only en `controlcore::drivers`, dividida en núcleo independiente de simulación y adaptadores B10.
- Interfaces de driver: `ByteChannel`, `RegisterChannel`, `PwmOutput`, `DigitalLine` y `RegisterBus`; errores alineados con IF-*.
- Modbus RTU maestro y esclavo: CRC-16/0xA001, funciones 0x03/0x04/0x06/0x10, 50 ms, 3 intentos, silencio RTU de 1,750 ms configurable, excepciones 01–04, broadcast y filtro de unidad.
- Mapa de registros ControlCore de 9 entradas y 5 holding, con signo en complemento a dos.
- Drivers de etapa de potencia con estado seguro y enclavamiento local, encoder con integridad, sensor analógico con timeout/escala y dispositivo de registros SPI/I2C.
- Adaptadores B10 para UART/RS-485, SPI, I2C, ADC, decoder, PWM y GPIO; los drivers no incluyen cabeceras de simulación.
- Perfiles numéricos virtuales; no seleccionan fabricante ni componente (B22).

## 3. Consecuencias

- Los drivers son reutilizables en B24 sustituyendo únicamente los adaptadores.
- Comportamiento determinista a tiempo virtual; sin demostración de jitter ni plazos físicos.
- Sin B12 (fallas sistemáticas), B13/B14 (núcleo/control), B15 (protecciones) ni B19 (comunicaciones industriales).
- El enclavamiento de la etapa es local del driver y no constituye una función de seguridad.
- Sin validación física ni declaración de aptitud industrial.

## 4. Referencias

- `docs/04-modulos/drivers-B11.md`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/06-decisiones/registro-decisiones.md` — ADR-002, ADR-004
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §9 y §10
