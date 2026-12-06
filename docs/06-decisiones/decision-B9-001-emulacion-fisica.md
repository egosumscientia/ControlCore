# DEC-B9-001 — Emulación de sensores, cargas y actuadores

**Fecha:** 2026-12-06 · **Bloque:** B9 · **Estado:** Implementada en B9; sujeta a aprobación formal del responsable.

## 1. Contexto

B6 ejecuta modelos `PhysicalModel`; B7 aporta motores y su ley mecánica; B8 aporta la etapa de potencia. B9 debe añadir sensores, cargas y actuadores sin duplicar esos contratos ni introducir dependencias de interfaz o control.

## 2. Decisión

- Biblioteca header-only en `controlcore::emulation`.
- Sensor analógico único para corriente, tensión, temperatura y velocidad, con ganancia, offset, filtro, rango, ruido determinista y fallas.
- Encoder incremental A/B/Z con conteo, cuadratura, índice y validación de paso.
- Carga eléctrica con modos resistivo, corriente constante y potencia constante.
- Carga mecánica mediante adaptador a `motors::MechanicalParameters::resisting_torque`, reutilizando la ley B7.
- Freno de retención y actuador lineal con dinámica de primer orden, límites y fallas.
- Composites `MotorSensorSuiteModel`, `MotorWithLoadsModel` y `DcBusLoadModel` para B7/B8; B6, B7 y B8 no se modifican.

## 3. Consecuencias

- Determinismo: el ruido es una suma de senos dependiente de semilla y tiempo.
- Las fallas son físicas y reproducibles; la detección y la protección quedan en B12/B15.
- El encoder exige que el paso resuelva la ventana de índice; el sensor analógico exige resolver su ancho de banda.
- En máquinas dq sin corriente de fase disponible, el sensor usa la corriente q; es una limitación documentada.
- Sin validación física ni datos de fabricante.

## 4. Referencias

- `docs/04-modulos/emulacion-B9.md`
- `docs/04-modulos/modelos-motores-B7.md`
- `docs/04-modulos/electronica-potencia-B8.md`
- `AGENTS.md` §5, §9 y §10
