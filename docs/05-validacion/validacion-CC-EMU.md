# Validación CC-EMU — Emulación integral de plantas

**Base:** `fbeab4c` · **Fecha:** 2026-12-11 · **Alcance:** virtual; sin hardware, HIL ni perfil de producción.

## 1. Cobertura

Siete familias y dieciséis variantes emuladas, con modelo eléctrico, mecánico y térmico:

| Familia | Variantes | Prueba |
| --- | --- | --- |
| DC | PM, excitación independiente, shunt, serie | `dc_*` (4) en `test_motors` |
| BLDC | trapezoidal de seis pasos / fase flotante | `bldc_*` (3) |
| PMSM | SPM, IPM | `pmsm_saliency_and_reluctance_torque` |
| Inducción | jaula, rotor bobinado | `induction_*` (4) |
| Síncrona | saliente, cilíndrica (Ld/Lq y campo) | `synchronous_*` (2) |
| Paso a paso | PM, reluctancia variable, híbrido (2 y 3 fases) | `stepper_*` (2) |
| SRM | mapa analítico y tabulado | `srm_*` (3) |

Actuadores (freno, actuador lineal), cargas, sensores (analógico, encoder), bus DC e integración motor-sensor-carga se cubren en `test_emulation` (17 pruebas, 118 comprobaciones). No se modificó ningún modelo fuera de las pérdidas comunes.

## 2. Hallazgo demostrado F-EMU-01

**Causa:** las pérdidas de hierro y de ventilación se inyectaban en la red térmica pero no se restaban del par en el eje. Con coeficientes no nulos, el modelo creaba energía: el rotor aceleraba como el modelo sin pérdidas y, además, el calor aparecía sin trabajo mecánico que lo justificara. La matriz científica M13 dejaba esta verificación pendiente. No se modificó el mapa SRM ni la investigación sensorless.

**Demostración numérica (DC PM):** `ia = 2 A`, `ω = 100 rad/s`, `h = 0,01`, `e = 0,001`, `c = 0,002`. Antes: 31 W térmicos y la misma aceleración que sin pérdidas. Después: par resistente `T = P/ω = 0,31 N·m`, calor de frame `31 W = T·ω` y aceleración menor que la del modelo ideal.

## 3. Corrección

En `motors/common/losses.hpp` se añaden `mechanical_loss_torque` (`T = c·ω`) e `iron_loss_torque` (`T = [h|ωe| + e·ωe²]·tanh(ω/ε)/max(|ω|,ε)`). Los siete modelos restan ambos pares del eje y calculan las pérdidas térmicas como `T·ω`. En el estacionamiento `T = 0` (regularización suave), de modo que nunca se genera calor sin fuente de energía. La corrección es disipativa: `T·ω ≥ 0` y solo resta energía cinética; no añade estados, memoria ni asignaciones. Coste: dos `tanh`, dos divisiones y dos productos por derivada.

## 4. Evidencia científica

- **EM-KIRTLEY**, Class Notes 9 §3, ecs. (13)–(20): `P = Te·ω/p + dW/dt`; Class Notes 6 §1, pp. 2–3: `Kt = Ke` y balance de potencia; Class Notes 3: pérdidas por corrientes parásitas. Consulta registrada el 2026-12-07 en `AUTHORIZED_SOURCES.md`; formulación contrastada en EV01, EV02 y EV06.
- **ME-LYNCH-PARK** §8.9.1, ec. (8.102): igualdad de potencia electromagnética; EV02.
- **TH-DOE-HDBK** vol. 2, ec. (2-6): balance nodal RC; **TH-DOE-MOTOR** cap. 8, ec. (8-6): distribución de pérdidas. Copias incorporadas en `docs/scientific/sources/`; consulta registrada en EV12 y D-11.
- **M-FNC:** no aplicable; no se modificó el integrador ni el método numérico.
- Coeficientes `h`, `e`, `c` siguen siendo parámetros declarados a identificar (D-11); no se inventan valores.

## 5. Resultados

- `test_motors`: **174 comprobaciones, 0 fallos** (antes 156); nueva prueba `loss_torques_are_drawn_from_the_shaft_and_balance_heat`, identidad de calor verificada a `1e-12`.
- Resto de suites: core 57; state 133; config 178; diagnostics 85; communication 131; control 61 486; protocols 202; platform 38; family 134; firmware 484; link 114; robustness 49; emulation 118; simulation 53; power 190; peripherals 108; drivers 145; scenarios 272; motion 97; protection 359. **0 fallos.**
- Sin cambios de interfaz, estados, memoria (0 bytes) ni dependencias.

## 6. Limitaciones residuales

- El calor de la fricción viscosa/seca de `MechanicalParameters` sigue sin inyectarse en la red térmica; es una omisión de calor, no una creación de energía. Se registra como mejora pendiente.
- Las pérdidas de hierro se suprimen en el estacionamiento mediante la regularización; es una aproximación declarada del modelo concentrado.
- Sin validación física, HIL ni conformidad normativa. Mando físico, energización y perfil de producción permanecen bloqueados.
