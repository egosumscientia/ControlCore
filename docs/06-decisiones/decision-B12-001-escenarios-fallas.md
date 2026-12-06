# DEC-B12-001 — Inyección de fallas y escenarios de prueba

**Fecha:** 2026-12-06 · **Bloque:** B12 · **Estado:** Implementada en B12; sujeta a aprobación formal del responsable.

## 1. Contexto

B6 aporta el motor determinista; B7–B9 los modelos de motor, potencia, sensores y actuadores; B10 los periféricos y buses; B11 los drivers y Modbus. B8–B10 ya definen schedules de falla. B12 debe aportar escenarios reproducibles sin duplicar modelos, transportes ni mecanismos de falla, y cerrar la Fase II en alcance virtual.

## 2. Decisión

- Biblioteca header-only en `controlcore::scenarios`.
- `FaultEvent` como variante de `power::FaultSpec`, `emulation::FaultWindow` y `peripherals::FaultWindow`; el plan de fallas solo agrupa y valida.
- Ejecutor B6 genérico con condiciones iniciales, estímulos, criterios, capturas y digest SHA-256.
- Ejecutor de comunicación Modbus/UART sobre B10–B11 con fallas transitorias y persistentes.
- Biblioteca de 35 escenarios nominales y de falla: 22 de planta, 5 de comunicación y 8 de periféricos.
- Catálogo de cobertura de los 50 tipos de falla de B8–B10: 50 con escenario de sistema, agrupados por compatibilidad y con criterios observables individuales.
- Trazabilidad por escenario a RF-005/007/011–017/019/020/021, RNF-005 y HZ-004/007/008/009/011/012/013/014/015/016/018.
- Corrección mínima del adaptador UART B11: una bandera de recepción latcheada ya no bloquea la transmisión local.

## 3. Consecuencias

- Reproducibilidad verificada por digest idéntico en dos ejecuciones de cada escenario.
- Fallas individuales y combinadas, transitorias y persistentes, con activación temporal de B8–B10.
- Sin B13/B14/B15: no hay control, diagnóstico ni respuesta de protección; la evidencia es de planta, no de eficacia protectora.
- La cobertura 50/50 acredita inyección, efecto observable y reproducibilidad; no acredita eficacia protectora.
- Sin hardware, validación física, B21, validación industrial ni aceptación de riesgos.
- B12 completa la Fase II — Laboratorio virtual en simulación; no autoriza la Fase III.

## 4. Referencias

- `docs/04-modulos/escenarios-B12.md`
- `docs/07-roadmap/plan-maestro.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/06-decisiones/registro-decisiones.md` — ADR-002, ADR-003, ADR-004
- `AGENTS.md` §5, §9 y §10
