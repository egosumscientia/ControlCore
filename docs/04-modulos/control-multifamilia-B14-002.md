# Control multifamilia — B14-002

**Versión:** 1.1 · **Estado:** Implementado y validado en simulación; fase abierta por brechas — 2026-12-06 · **Fase:** B14–B21 reabiertos (DEC-B21-002)
**Límites:** Parámetros reference-virtual. Sin datos de fabricante, hardware, PL/SIL, validación física ni aptitud industrial.

## 1. Alcance

Capa de control que cubre las siete familias de B7 y sus variantes, sobre la planta B6–B9 y la etapa de potencia B8. Reutiliza el PI, el perfil de referencia y la envolvente de B14, el supervisor B15, la máquina de estados y el árbitro B16, y la estructura de configuración y diagnóstico B17/B18. No crea un segundo árbitro, validador ni almacén de alarmas.

| Familia | Variantes | Estrategia implementada |
|---|---|---|
| DC | PMDC, excitación independiente, shunt, serie | Lazo de velocidad/posición/par; tensión de armadura; campo independiente o derivación; serie sin campo separado. |
| BLDC | Trapezoidal | Conmutación de seis pasos a 120° eléctricos, amplitud de modulación y control de par/velocidad. |
| PMSM | SPM, IPM | FOC con Clarke/Park, lazos dq, id=0 para SPM y MTPA para IPM, modulación vectorial. |
| Inducción | Jaula, rotor bobinado | V/f con refuerzo, compensación de deslizamiento, ángulo de estator integrado; rotor bobinado sin tensión de rotor. |
| Síncrona | Saliente, cilíndrica | V/f, control de corriente de campo, corrección de frecuencia por error de velocidad. |
| Paso a paso | PM, reluctancia variable, híbrido | Microstepping sinusoidal (≥3 fases), secuencia de paso completo para 2 fases, control de corriente por fase. |
| SRM | Mapa analítico, mapa tabulado | Conmutación por ángulo de rotor, excitación en inductancia creciente y corte por histéresis de corriente. |

## 2. Contratos

- `control::FamilyFeedback`: velocidad, ángulo mecánico/eléctrico, corrientes de fase, dq, campo, bus y temperaturas. Cada canal tiene validez explícita; no se inventan valores.
- `control::DriveOutput`: duty DC, modulación+ángulo o duties de fase según familia; referencias de velocidad, par, corriente y posición; estado válido/saturado.
- `control::MotorController`: modos Idle/Speed/Position/Torque, límites, anti-windup, perfiles trapezoidales y transición segura a neutro ante realimentación inválida.
- `protection::FamilyGuard`: pérdida/desequilibrio de fase (RMS), sobreevelocidad y pérdida de campo. Complementa, no sustituye, al supervisor B15.
- `config::Configuration`: parámetros familiares (motor, variante, modo, límites, ganancias, perfil, V/f, campo, SRM) validados, versionados, autorizados, aplicados y auditados por B17; persistencia y recuperación desde PostgreSQL.
- Diagnóstico de familia: eventos y alarmas del banco se publican por API y se persisten en `event_log`/`alarm_state` con identificadores propios.
- `integration::FamilyBench`: compone planta B7, etapa B8, controlador, B15, guarda de familia y B16; inyección de fallas y registro de eventos/ alarmas.
- `integration::MultiAxisGroup`: coordinación de ejes sobre bancos independientes, relación/offset, error de seguimiento, parada del grupo ante falla.

## 3. Algoritmos relevantes

- **DC:** `u = PI(ω_ref−ω)`; en par, `u=(i·R+Ke·ω)/Vbus`; campo separado `Vf=If_ref·Rf`; shunt `Vf=u·Vbus`.
- **BLDC:** sector = 60°; fase alta/baja según tabla; amplitud = demanda; inversión por complemento de duties.
- **PMSM:** `iq_ref = demanda·Imax`; `id_ref` MTPA si IPM; PI dq con desacoplo y límite vectorial; SVM.
- **Inducción:** `f = −(p·ω_ref + k_slip·i_ref)`; `m = boost+(1−boost)·min(1,|f|/f_nom)`; ángulo de estator integrado.
- **Síncrona:** V/f, campo PI, corrección de frecuencia `k·(ω_ref−ω)`; se limita la modulación.
- **Paso a paso:** 3+ fases usan `i_k=I·cos(θ_e−offset)` con PI por fase; 2 fases usan paso completo porque el modelo B7 distribuye sus fases a 2π/N (180° eléctricos).
- **SRM:** ventana `[π, 1.95π]` de inductancia creciente; duty 1/0 por histéresis de corriente.

## 4. Correcciones B7 demostradas

1. **SRM — doble aplicación del ángulo eléctrico.** El modelo pasaba `θ_e−offset` a un mapa que multiplica de nuevo por el número de dientes. Se corrigió a `θ−offset/N_r`. Evidencia: excitación de fase con 5 V produce par y movimiento; antes el par era incorrecto.
2. **SRM tabulado — ángulo no envuelto.** La interpolación usaba el ángulo sin envolver mientras el bracket sí lo envolvía, extrapolando fuera de la rejilla. Se corrigió a ángulo envuelto. Evidencia: el mapa tabulado ejecuta el banco sin excepción de inductancia incremental.

Ambas correcciones son mínimas, conservan las interfaces y están cubiertas por `test_family_runtime` y las pruebas B7/B8 existentes.

## 5. Verificación

`tests/test_control.cpp` (24 casos/111 comprobaciones), `tests/test_family_runtime.cpp` (6/102), `tests/test_motors.cpp`, `tests/test_protocols.cpp` y `tests/test_platform.cpp`. Velocidad media en ventana de 200 ms tras 3 s (referencia 500 rpm; paso a paso 60; SRM 90):

| Variante | Velocidad media (rpm) | Error |
|---|---:|---:|
| dc/pmdc, separately_excited, shunt, series | 500,00 | <0,0001 % |
| bldc/trapezoidal | 499,98 | 0,004 % |
| pmsm/spm, ipm | 500,00 | 0 % |
| induction/squirrel_cage, wound_rotor | 503,54 | 0,71 % |
| synchronous/salient, cylindrical | 500,21 | 0,043 % |
| stepper/hybrid, permanent_magnet | 60,00 | <0,0001 % |
| stepper/variable_reluctance | 60,00 | <0,0001 % |
| srm/analytic_map / tabulated_map | 91,55 / 92,63 | 1,72 % / 2,92 % |
| paso a paso 2 fases (banco dedicado) | 57,98 | 3,36 % |

Además: posición de 1,0 rad en paso a paso de 2 fases con error ≤0,05 rad y resolución relativa de 0,01 rad; posición de 2 rad en DC/PMSM con error ≤0,05 rad; carga de 0,03 N·m en inducción/síncrona, 0,005 N·m en SRM y 0,01 N·m en paso a paso de 2 fases; inversión de inducción y síncrona; pérdida de fase en inducción enclava en ≤0,4 s; StepLoss confirmado por guarda; parada de grupo multieje ante falla; determinismo 1e-9; protección B15 prioritaria.

## 6. Correcciones y límites

Correcciones demostradas: desplazamiento en cuadratura del paso a paso de 2 fases y microstepping cerrado sobre el ángulo medido; signo del par de inducción y ajuste PI de frecuencia; modelo síncrono en el marco del rotor con FOC; amortiguamiento y filtrado del lazo SRM; siembra del perfil de posición desde la posición medida.

Límites: BLDC sigue usando amplitud de modulación sin lazo de corriente de fase (mejora no bloqueante); no hay datos de fabricante, identificación experimental, límites térmicos reales ni validación física. Las envolventes de 20–25 % quedaron sustituidas por la banda de precisión de 5 % en los regímenes evaluados.

## 7. Calidad y reutilización

- Reutilizado: B6 `PhysicalModel`/`SimulationEngine`, B7 modelos, B8 drives/puentes/inversores, B14 PI/perfil/envolvente, B15 supervisor, B16 estados/arbitraje, B18 EventLog/AlarmManager.
- Nuevo: `control/` (types, modulation, position_profile, current_loop, controller), `protection/family_guard.hpp`, `integration/family_bench.hpp`, `integration/multi_axis.hpp`, `api/family_runtime.hpp`.
- Sin duplicación de árbitro, supervisor, almacén de alarmas ni mapas de registros.
- B17 integra los parámetros familiares con autorización, aplicación verificada, auditoría y recuperación PostgreSQL. B18 persiste eventos y alarmas de familia. Riesgos pendientes: límites físicos/normativos y mejora opcional del lazo de corriente BLDC.
