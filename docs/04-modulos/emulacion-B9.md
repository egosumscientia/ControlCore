# Sensores, cargas y actuadores emulados — B9

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B9
**Límites:** Emulación física determinista; sin B10 (periféricos/buses), B12 (escenarios), B14 (control), B15 (protecciones), hardware ni validación física.

## 1. Alcance

Biblioteca C++20 header-only en `include/controlcore/emulation/` para sensores, cargas eléctricas y mecánicas y actuadores. Se integra con B6, B7 y B8 mediante modelos compuestos que implementan `controlcore::sim::PhysicalModel`; no modifica sus contratos.

## 2. Estructura

| Ruta | Responsabilidad |
|---|---|
| `common/` | Parámetros, ruido determinista, ventanas de falla y resolución de puertos. |
| `sensors/` | Sensor analógico genérico y encoder incremental A/B/Z. |
| `loads/` | Carga eléctrica (resistiva, corriente constante, potencia constante) y carga mecánica. |
| `actuators/` | Freno de retención y actuador lineal. |
| `integration/` | Motor B7 + sensores, motor B7 + cargas/freno, enlace B8 + carga B9. |

## 3. Sensores

**Sensor analógico.** Corriente, tensión, temperatura o velocidad. Parámetros: ganancia, offset, ancho de banda de primer orden, rango, ruido determinista, semilla y ventanas de falla. Salidas: valor medido, válido, saturado, fuera de rango, bloqueado y falla. La saturación y el fuera de rango invalidan la medida para control; el ruido es una perturbación determinista, no aleatoria. Fallas: desconexión, bloqueo con valor configurado, error de ganancia, error de offset, ruido adicional y fuera de rango forzado.

**Encoder incremental.** Resolución configurable (referencia 4000 cuentas/vuelta), cuadratura A/B, pulso Z, dirección, estado de cuadratura y validez. El conteo se integra desde la velocidad del eje; el pulso Z se emite en una ventana de cuentas. `validate_step()` exige que el paso muestree la ventana a la velocidad máxima. Fallas: desconexión, bloqueo, pérdida de A, pérdida de B y ausencia de índice.

## 4. Cargas

**Eléctrica.** Modos resistivo, corriente constante y potencia constante. Límites de tensión, corriente y potencia; banderas de sobrecarga, sobretensión, apertura y cortocircuito. La carga de corriente/potencia constante no inventa corriente si la tensión no alcanza el cumplimiento.

**Mecánica.** Reutiliza la ley de carga aprobada de B7 (`MechanicalParameters::resisting_torque`) mediante un adaptador; no se duplica la fórmula. Incluye par constante, viscoso, cuadrático, dependiente de posición y relación de transmisión. Fallas: bloqueo (par de jam), pérdida de carga y carga atascada con par configurado.

## 5. Actuadores

**Freno de retención.** Par nominal, tiempos de atraque/liberación, alimentación mínima, resistencia de bobina y comportamiento fail-safe. Estado: par aplicado con dinámica de primer orden. Salida de par con signo opuesto al movimiento. Fallas: atascado aplicado, atascado liberado, bobina abierta y bobina en cortocircuito.

**Actuador lineal.** Carrera, velocidad máxima, constante de tiempo, banda muerta y límites de carrera. Estado: posición; salida de velocidad, límites y fallas. Fallas: atascado, abierto, cortocircuito y degradación de velocidad.

## 6. Integración

- `MotorSensorSuiteModel`: motor B7 sin modificar; sensores de corriente, tensión, temperatura y encoder. Los puertos se resuelven por nombre (armadura/fase A, corriente de armadura/fase A/q, temperatura de devanado/estator/bastidor, velocidad de rotor). Salidas `motor_*`, `encoder_*`, `current_*`, `voltage_*`, `temperature_*`.
- `MotorWithLoadsModel`: motor B7 + carga mecánica B9 + freno opcional. El par de carga y el par de freno se suman a la entrada `external_load_torque` del motor; el usuario puede añadir su propio par externo. Salidas `motor_*`, `load_*`, `brake_*`.
- `DcBusLoadModel`: enlace DC B8 + carga eléctrica B9; resuelve el lazo tensión/corriente por iteración determinista y expone potencia, energía, pérdidas y banderas.

El ruido se genera con una suma de senos dependiente de semilla y tiempo: misma configuración, semilla y tiempos producen el mismo valor. No se usa aleatoriedad no reproducible.

## 7. Verificación ejecutada

`make test` ejecuta B6 (13 casos, 53 comprobaciones), B7 (16 casos, 117), B8 (29 casos, 177) y B9 (15 casos, 110): **457 comprobaciones, 0 fallos**.

B9 cubre: sensor analógico nominal, filtro, ruido determinista, saturación y fallas; validación de paso por ancho de banda; encoder, cuadratura, índice, dirección, fallas y validación de paso; carga eléctrica en sus tres modos, límites y fallas; carga mecánica contrastada con la ley B7 y fallas; freno (dinámica, signo, fail-safe y fallas); actuador lineal (límites y fallas); suites de sensores con motores DC y BLDC, fallas y determinismo bit a bit; cargas y freno sobre motor DC; enlace B8 con carga B9, balance energético y falla de apertura; validación de parámetros.

No se contrastaron hojas de datos, mediciones físicas ni normas.

## 8. Límites y pendientes

- Sin validación física, datos de fabricante ni declaración de aptitud industrial.
- Sin B10: no hay registros, buses, temporización de periféricos ni protocolos.
- Sin B12/B15: las fallas se representan y señalizan; no hay arquitectura de diagnóstico ni respuesta de protección.
- El sensor analógico exige rango finito; el encoder exige que el paso resuelva la ventana de índice.
- En máquinas dq sin salida de corriente de fase, el sensor de corriente usa la corriente q; no sustituye una medida de fase.
- El freno no genera par con velocidad exactamente cero; la retención a velocidad nula depende del modelo mecánico del motor.
- La carga mecánica bloqueada se representa por un par dependiente del signo de la velocidad; no modela deformación ni fricción de contacto.
- Los parámetros de referencia son virtuales; no son límites industriales.

## 9. Referencias

- `include/controlcore/emulation/`
- `tests/test_emulation.cpp`
- `docs/04-modulos/motor-simulacion-B6.md`
- `docs/04-modulos/modelos-motores-B7.md`
- `docs/04-modulos/electronica-potencia-B8.md`
- `docs/07-roadmap/plan-maestro.md`
