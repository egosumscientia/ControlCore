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

- La fricción viscosa/seca ya se inyecta en el nodo de frame (sección 7); queda resuelta.
- Las pérdidas de hierro bajo excitación eléctrica con rotor detenido no se representan: no existe rama de pérdidas en el modelo (sección 7.2). Con los coeficientes declarados a identificar (D-11) el dominio validado usa `h = e = 0`; la limitación se conserva justificada.
- Sin validación física, HIL ni conformidad normativa. Mando físico, energización y perfil de producción permanecen bloqueados.

## 7. Resolución residual (base `f4d38aa`)

### 7.1 Fricción mecánica — viable, corregida

La fricción ya frenaba el eje mediante una fórmula interna de `MechanicalParameters`. Se expone `friction_torque(ω)` y `friction_power(ω) = friction_torque(ω)·ω`, y `derivative()` usa la misma función: una sola formulación, sin doble contabilización. Los siete modelos suman `friction_power` al nodo de frame, única ubicación mecánica de la red térmica (rodamientos, retenes y tapas). El calor es no negativo, nulo y continuo en reposo, y par en la inversión. Coste: un `tanh` adicional por derivada cuando `dry_friction ≠ 0`; 0 bytes de estado.

### 7.2 Pérdidas de hierro con rotor detenido — no viable, conservada

Los coeficientes `h` y `e` son pérdidas concentradas dependientes de la frecuencia. En inducción y síncrona la frecuencia de estator `ω_s` es una entrada independiente y sigue existiendo con `ω = 0`. La pérdida sería real y la suministraría el estator, pero el modelo no tiene rama de pérdidas en el núcleo ni estado de flujo del entrehierro con el que debitarla: el reparto por una resistencia equivalente exigiría un parámetro o una hipótesis de dependencia con la corriente, y referirla al eje daría `P/ω` sin trabajo mecánico disponible. Por tanto, no se corrige: se conserva el modelo, el calor es `T·ω = 0` en reposo y la pérdida queda fuera del dominio validado (`h = e = 0`, D-11). Aplicabilidad efectiva: la ec. (2-6) de DOE vol. 2 describe el balance nodal RC empleado; la ec. (8-6) de DOE motor sitúa fricción y ventilación como pérdidas que calientan la máquina; Kirtley CN6/CN9 y Lynch-Park §8.9.1 sostienen `T = P/ω` en el eje. Ninguna fuente permite atribuir la pérdida de núcleo a un estado inexistente.

### 7.3 Validación

- Conservación: calor de fricción = par de fricción × ω, idéntico al usado en la ecuación mecánica; prueba `mechanical_friction_heat_is_injected_once` (identidad a `1e-12`, aceleración `-6,5/0,0005`).
- Disipación no negativa y continuidad: `friction_power(±3) = 19,5 W`, `friction_power(0) = 0`; pérdida de hierro impar, continua y `T·ω ≥ 0` (`iron_loss_torque_is_odd_continuous_and_dissipative`).
- Respuesta térmica: nodo de frame `3,9 K/s` con `19,5 W` y `C = 5 J/K`; nodo de devanado sin pérdida de cobre en el caso de prueba.
- `test_motors`: **202 comprobaciones, 0 fallos** (antes 174). Resto de suites sin regresiones: control 61 486; protección 359; family 134; emulación 118; simulación 53; potencia 190; escenarios 272; total 0 fallos.
- Sin cambios de interfaz, estados, memoria ni dependencias.

## 8. Verificación integral de cobertura (base `23fe811`)

### 8.1 Matriz por elemento

| Elemento | Implementación | Fundamento / contraste | Evidencia | Resultado |
| --- | --- | --- | --- | --- |
| Freno de retención | `holding_brake.hpp` | ME-LYNCH-PARK §8.9.1; par resistente y retención estática | `holding_brake_dynamics_sign_and_faults`, `holding_brake_static_hold...` | Conforme; bobina abierta/cortada, atascos, fail-safe |
| Actuador lineal | `linear_actuator.hpp` | ME-LYNCH-PARK §§3.3.1, 5.2; cinemática y límites | `linear_actuator_limits_and_faults` | Conforme; carrera, velocidad, fuerza-velocidad, fallos |
| Mecánica, transmisión | `mechanical.hpp` | ME-LYNCH-PARK §8.9.1, ec. (8.102) | `mechanical_load_side_reference_and_energy_conservation`, `mechanical_friction_heat_is_injected_once` | Conforme; potencia de engranaje conservada |
| Cargas mecánicas | `mechanical_load.hpp` | Reutiliza la ley B7; ME-LYNCH-PARK §8.9.1 | `mechanical_load_reuses_b7_law_and_faults` | Conforme; jam/stuck/loss de carga |
| Sensor analógico | `analog_sensor.hpp` | SP-GUBNER §§7.1, 7.3, ecs. (7.2), (7.7)–(7.11) | `analog_sensor_*`, `sensor_bandwidth_step_validation` | Conforme; filtro, ruido, saturación, fallos |
| Encoder | `encoder.hpp` | MT-MT-KTU métodos M/T; SP-GUBNER §7.1 | `encoder_*` | Conforme; cuadratura, índice, fallos, paso |
| Suite motor-sensor | `motor_sensor_suite.hpp` | Integración B7/B9 | `motor_sensor_suite_*` | Conforme; determinismo y fallos propagados |
| Fuentes DC/AC | `sources.hpp` | PE-PERREAULT lecs. 5–8, 21; P01 | `dc_source_*`, `source_foldback_loss...`, `ac_source_*` | **Brecha F-EMU-02 corregida** |
| Inductancia/resistencia serie | `series.hpp` | PE-PERREAULT lecs. 5–6; P02 | `series_inductance_and_precharge_resistance` | Conforme; E=½Li², P=I²R |
| Bus DC | `dc_link.hpp` | TH-DOE-HDBK vol. 2 ec. (2-6); PE-PERREAULT | `dc_link_charge_discharge_esr_and_bank`, `precharge_*` | Conforme; balance exacto C/ESR/bleed |
| Rectificador | `rectifier.hpp` | PE-PERREAULT lec. 20; P04 | `rectifier_*` | Conforme; medio/explícito, pérdidas |
| DC-DC | `dc_dc.hpp` | PE-PERREAULT lecs. 15–17, 20; F26 | `dc_dc_*` | Conforme; buck/boost/buck-boost, CCM/DCM, pérdidas |
| Puente H / inversor | `h_bridge.hpp`, `inverter.hpp`, `multiphase_bridge.hpp` | PE-PERREAULT lecs. 17, 23; P07 | `h_bridge_*`, `inverter_*`, drives B7 | Conforme; cuatro cuadrantes, dead time, PWM explícito |
| Frenado | `braking.hpp` | PE-RATA ecs. (1)–(6); ME-LYNCH-PARK §8.9.1 | `braking_modes_and_overvoltage`, `regenerative_link_chopper_absorbs_energy` | Conforme; resistor, chopper, regenerativo |
| Térmica | `thermal.hpp` | TH-DOE-HDBK vol. 2 ec. (2-6); TH-DOE-MOTOR cap. 8 ec. (8-6) | `dc_thermal_loss_is_coupled_to_winding`, pruebas de pérdidas | Conforme; RC nodal y calor trazable |
| Integración | `motor_with_loads.hpp`, `dc_bus_load.hpp`, `family_bench.hpp` | M-FNC §§4.2, 5.2; CT-ASTROM-MURRAY §§5.3, 11.3–11.5 | `motor_with_loads_*`, `dc_bus_load_energy_and_faults`, `test_family_runtime` (134) | Conforme; punto fijo determinista, residual de energía |
| Hidráulica/neumática | No existe en el repositorio | TH-DOE-HDBK vols. 1/3, TH-NASA | — | No aplicable; no se inventan modelos |

### 8.2 Brecha F-EMU-02 — pérdida de foldback de la fuente

**Causa demostrada:** la caída de foldback vale `sign(I)·R_fb·excess`; su potencia es `R_fb·excess·|I|`. El modelo usaba `R_fb·excess²` en tres sitios (`DcSourceModel`, `solve_dc_front_end`, rama DC de `three_phase_drive`), subestimando la pérdida. Con `Voc=24 V`, `Rs=0,1 Ω`, `I=12 A`, límite `10 A`, `R_fb=0,5 Ω`: terminal `21,8 V`, salida `261,6 W`, pérdida correcta `26,4 W` (antes `16,4 W`); `Voc·I = 288 W = salida + pérdida`.

**Corrección:** los tres sitios usan `excess·|I|`. Pruebas `source_foldback_loss_matches_terminal_power_balance` (DC y AC, ambos signos) y `dc_front_end_foldback_loss_matches_source_power`. Fundamento: balance de potencia de la fuente (PE-PERREAULT lecs. 5–8, 21) y consistencia dimensional (MT-BIPM-SI §§2.3.3–2.3.4; MT-NIST-SP811 §§7.3–7.9).

### 8.3 Métricas

- `test_power`: **203 comprobaciones, 0 fallos** (antes 190).
- `test_emulation`: 118; `test_motors`: 202; `control`: 61 486; `protección`: 359; `family_runtime`: 134; `integration_link`: 114; `simulation`: 53; `scenarios`: 272; resto sin cambios. **0 fallos.**
- Sin estados, memoria ni dependencias nuevas. La corrección no altera topologías ni contratos.

### 8.4 Limitaciones justificadas

- Sin validación física, HIL ni conformidad normativa.
- Temperatura de semiconductores y de la bobina del freno no modelada; no hay parámetros identificados ni red térmica asociada.
- El límite de corriente de la fuente solo actúa como foldback cuando `R_fb > 0`; sin él queda como indicador, porque la corriente es una entrada algebraica.
- Coeficientes de pérdida y parámetros térmicos siguen siendo declarados a identificar (D-11).
- No existen modelos hidráulicos/neumáticos en el alcance; sus referencias no se aplican.
