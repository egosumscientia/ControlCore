# DEC-B14-001 — Control de movimiento y regulación

**Fecha:** 2026-12-06 · **Bloque:** B14 · **Estado:** Implementada en B14; sujeta a aprobación formal del responsable.

## 1. Contexto

El diseño técnico aprobado fija PI Kp 0,0150 / Ki 0,0785, anti-windup Tt 3,3 ms, filtro Butterworth 20 Hz, referencias ±3000 rpm, rampas 100–6000 rpm/s, medición M/T y estrategias de frenado. B13 aporta núcleo, ejecutor y HAL. B14 debe implementar la regulación sobre esos contratos, sin protecciones B15 ni estados B16.

## 2. Decisión

- PI con anti-windup por recálculo y saturación ±1.
- Filtro Butterworth 2.º orden 20 Hz bilineal con prewarping a 1 ms.
- Rampa bidireccional por cero, saturada por la envolvente electromecánica de par y corriente.
- Medición M/T ventaneada (5 ms), con resolución, validez, baja resolución y obsolescencia a 20 ms.
- Política de frenado libre/dinámico/regenerativo; regenerativo solo con absorbedor.
- `MotionTask` de 1 ms sobre `core::Kernel` y HAL; escribe duty y no habilita potencia.
- Cruce por cero y arranque con duty acotado en lazo abierto cuando la medición no es resoluble; no se declara velocidad cero.
- Sin detección, protección, habilitación, estados, configuración ni comunicaciones de aplicación.

## 3. Consecuencias

- Se cumplen MF 61,6°, MG 11,3 dB, sobreimpulso ≤10 %, establecimiento ≤2 s y error ≤1 % en las condiciones ensayadas.
- La envolvente y el duty neutro son limitadores de mando, no protecciones; B15 conserva la respuesta de seguridad.
- La medición virtual no demuestra resolución, base temporal ni jitter físicos.
- Sin B15–B19, hardware, B21, validación física, validación industrial ni aceptación de riesgos.

## 4. Referencias

- `docs/04-modulos/control-movimiento-B14.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/04-modulos/nucleo-B13.md`
- `docs/04-modulos/escenarios-B12.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §9 y §10
