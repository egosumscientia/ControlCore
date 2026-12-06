# DEC-B13-001 — Núcleo y abstracción de hardware

**Fecha:** 2026-12-06 · **Bloque:** B13 · **Estado:** Implementada en B13; sujeta a aprobación formal del responsable.

## 1. Contexto

B3/B4/B5 definen un núcleo C++20 portable, separado del simulador y con HAL, drivers, transportes y dispositivos mediante contratos. B6–B12 aportan el laboratorio virtual, B11 los drivers y Modbus. B13 debe iniciar la Fase III con el esqueleto del núcleo y los contratos HAL, sin implementar control, protección ni estados.

## 2. Decisión

- HAL en `controlcore::hal`: `Clock`, `AnalogInput`, `EncoderInput`, `Actuation`, `Communication` y `HardwareContext`; reutiliza los contratos de actuación/comunicación de B11.
- Núcleo en `controlcore::core`: `Executor` determinista de paso fijo con orden `(prioridad, registro)` y rechazo de deriva; `Kernel` que enlaza HAL y ejecutor sin decidir control ni protección.
- Independencia: `hal/` y `core/` no incluyen B6 ni B10/B11; los adaptadores viven en `integration/`.
- Adaptadores B10/B11 (`EngineClock`, `AdcInput`, `EncoderInput`, actuación, comunicación) y enganche `attach_kernel_to_engine`.
- `run_scenario` de B12 acepta un observador opcional para ejecutar el núcleo dentro de escenarios aceptados sin modificar la evidencia.
- Sin máquina de estados, comandos, PI, medición, supervisión, protecciones, configuración, diagnóstico ni comunicaciones de aplicación.

## 3. Consecuencias

- El núcleo es sustituible de virtual a físico mediante adaptadores HAL.
- La ejecución virtual es determinista y rechaza saltos de reloj; la política de falla en operación queda para B15.
- La integración no altera los escenarios B12: los digest con y sin núcleo coinciden.
- Sin B14–B19, hardware, B21, validación física, validación industrial ni aceptación de riesgos.

## 4. Referencias

- `docs/04-modulos/nucleo-B13.md`
- `docs/02-arquitectura/arquitectura-firmware.md`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/04-modulos/escenarios-B12.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §9 y §10
