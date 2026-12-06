# Control de movimiento y regulación — B14

**Versión:** 1.1 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B14
**Decisiones:** ADR-003; ADR-005; P-B35-03 a P-B35-10
**Límites:** Regulación de velocidad virtual. Sin protecciones B15, estados/comandos B16, configuración B17, diagnóstico B18, comunicaciones B19, hardware ni validación física.

## 1. Alcance

Biblioteca C++20 en `include/controlcore/motion/` y `include/controlcore/integration/motion_task.hpp`:

- PI de velocidad con anti-windup por recálculo.
- Filtro Butterworth de segundo orden a 20 Hz.
- Referencias de ±3000 rpm, rampas de 100–6000 rpm/s, inversión por cero y limitación por envolvente.
- Medición M/T ventaneada con validez, resolución y obsolescencia.
- Política de frenado libre, dinámico y regenerativo con disponibilidad de absorbedor.
- Tarea de control de 1 ms sobre el núcleo y HAL B13.

No implementa habilitación, estados, protecciones, configuración ni comunicaciones de aplicación.

## 2. Parámetros aprobados

| Parámetro | Valor |
|---|---:|
| Kp | 0,0150 duty/(rad/s) |
| Ki | 0,0785 duty/rad |
| Anti-windup | recálculo con Tt = 3,3 ms |
| Filtro | Butterworth 2.º orden, 20 Hz, 1 ms |
| Referencia | ±3000 rpm |
| Rampas | 100–6000 rpm/s; defecto 1000 |
| Salida | duty con signo ±1; 500 permille = neutro B8 |
| Límite de corriente de envolvente | 10 A |
| Medición | ventana M/T 5 ms; obsolescencia 20 ms; N = 4000 cuentas/vuelta |

La envolvente limita la rampa por par disponible y el duty por corriente; es un limitador de movimiento, no una protección B15.

## 3. Componentes

- `filter.hpp`: Butterworth bilineal con prewarping.
- `pi.hpp`: PI con anti-windup y saturación ±1.
- `envelope.hpp`: aceleración, deceleración y duty admisibles.
- `reference.hpp`: rampa bidireccional, inversión por cero y límites.
- `measurement.hpp`: M/T ventaneado con estados `Ok`, `NoEdges`, `BelowResolution`, `Stale` e `Invalid`.
- `braking.hpp`: política de frenado; regenerativo solo con absorbedor, si no libre y `UNSUPPORTED`.
- `speed_loop.hpp`: composición filtro–rampa–PI–envolvente.
- `integration/motion_task.hpp`: tarea de 1 ms sobre `core::Kernel` y HAL; escribe duty y no habilita potencia.

Durante baja resolución o ausencia de flancos, la tarea aplica un duty acotado en lazo abierto hacia la referencia para arranque y cruce por cero; no declara velocidad cero ni sustituye una medición válida. Una medición obsoleta o inválida produce duty neutro y error.

## 4. Verificación ejecutada

`make test` ejecuta B6–B14: **123 casos y 1100 comprobaciones, 0 fallos**; B14 aporta 7 casos y 61 comprobaciones.

Condiciones: perfil DC de referencia B7, 24 V, carga 0,1 N·m, control 1 ms, medición M/T 5 ms. Escalón +100 rpm con rampa 1000 rpm/s; escalón +2000 rpm con rampa 6000 rpm/s; inversión +1000 → −1000 rpm con 6000 rpm/s.

| Ensayo | Resultado |
|---|---:|
| Margen de fase | 61,6° (≥45°) |
| Margen de ganancia | 11,3 dB (≥6 dB) |
| +100 rpm: sobreimpulso / establecimiento / error | 5,1 % / 0,091 s / 0,007 % |
| +2000 rpm: sobreimpulso / establecimiento / error | 0,04 % / 0,351 s / 0,005 % |
| Inversión: sobreimpulso / establecimiento / error | 0,04 % / 0,531 s / 0,0092 % |

B14 verifica además: fase del filtro a 43 rad/s (−28,7°), anti-windup, límites de rampa y duty, inversión sin salto directo de signo, M/T positivo/negativo, baja resolución, obsolescencia, política de frenado y propagación de la desconexión de encoder del escenario B12 a la medición M/T. Los digest de B12 con y sin observador coinciden.

## 5. Límites y pendientes

- Sin B15: la envolvente y el duty neutro no son protecciones, no declaran estado seguro ni sustituyen la supervisión.
- Sin B16: no hay habilitación, árbitro de comandos ni máquina de estados; la tarea no habilita potencia.
- Sin B17–B19: configuración, diagnóstico y comunicaciones de aplicación pendientes.
- El arnés de ensayo aplica duty·Vbus al motor B7; la dinámica de fuente y enlace B8 no forma parte de las métricas B14.
- Sin hardware: la base temporal de flancos es la marca de muestreo virtual; la captura física, el jitter y los plazos pertenecen a B22/B24.
- Sin B21, validación física, validación industrial ni aceptación de riesgos.
- La medición usa una ventana de 5 ms; el límite de 1 % se cumple en las condiciones ensayadas, no se extrapola a otras resoluciones o bases temporales.

## 6. Trazabilidad

| Requisito | Aporte B14 | Límite |
|---|---|---|
| RF-005–RF-010 | Rampas, referencias, PI y anti-windup | Sin estados/comandos B16 ni protecciones B15 |
| RF-011–RF-013 | Medición M/T con validez y obsolescencia | Detección y respuesta de protección en B15 |
| RF-017, RF-018 | Inversión y limitación de movimiento | Sin protección de bloqueo/aceleración B15 |
| RF-019 | Envolvente de corriente de mando | No es protección de sobrecorriente |
| RNF-001 | Control determinista de 1 ms | Sin plazos/jitter físicos |
| HZ-004, HZ-005, HZ-006, HZ-013 | Ensayos de lazo, aceleración, inversión y realimentación | Sin mitigación ni eficacia protectora |

## 7. Adición B15

`ReferenceRamp`, `SpeedLoop` y `MotionTask` exponen el método aditivo `force_reference(rpm)`. B15 lo usa para fijar referencia y objetivo a cero y reiniciar el integrador del PI cuando retira potencia o restablece, evitando que una referencia o un integrador residual reinicien movimiento al recuperar realimentación. El método no se usa en B14, no altera sus contratos previos ni sus métricas verificadas.

## 8. Referencias

- `include/controlcore/motion/`
- `include/controlcore/integration/motion_task.hpp`
- `tests/test_motion.cpp`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/04-modulos/nucleo-B13.md`
- `docs/04-modulos/escenarios-B12.md`
- `docs/07-roadmap/plan-maestro.md`
