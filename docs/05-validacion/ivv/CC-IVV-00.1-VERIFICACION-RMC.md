# CC-IVV-00.1 — Verificación de vigencia de RMC-F01, RMC-F02 y RMC-F03

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Verificación focalizada de hallazgos P0 y refinamientos posteriores

**Versión:** 0.1

**Estado:** Completado documentalmente — pendiente de aprobación

**Línea base documental:** `c9e9f312d2b2ef53e5954a5ee20c8a4f7132fc1c`

**Línea base del diagnóstico RMC:** `275cb941d08757ac6235b2f0a86ee75c49ac3949`

**Fecha:** 2026-12-12

---

## 1. Método

Se verificó la vigencia de RMC-F01, RMC-F02 y RMC-F03 mediante:

1. `git log 275cb94..HEAD` sobre los archivos citados por el diagnóstico.
2. Inspección focalizada del código actual en la línea base `c9e9f31`.
3. Lectura de las pruebas existentes que cubren cada corrección.
4. Revisión de los mensajes de los refinamientos RMC-R01 a RMC-R24.

No se modificó código, no se ejecutaron pruebas y no se reabrieron hallazgos
resueltos. Las pruebas citadas son evidencia E2 registrada en el repositorio; no
se presentan como ejecutadas en esta intervención.

## 2. RMC-F01 — Saturación operativa y habilitación de potencia

**Estado:** resuelto por `948cb02 RMC-R01`.

**Código actual.** `include/controlcore/firmware/control_task.hpp:150-160`
declara explícitamente que la saturación es un límite operativo, no una falla:

```cpp
// Saturation is an operational limit of the regulator, not a fault:
// the bridge must stay enabled and apply the limited duty. Power is
// removed only when the controller is disabled/invalid, the scan has
// an invalid input, or the commanded duty is not a finite number.
const bool numerically_valid = std::isfinite(output.duty);
const bool enabled = output.enabled && output.valid &&
                     frame.inputs_valid && numerically_valid;
```

La condición ya no incluye `!output.saturated`. El duty se limita a `[-1, 1]` y
la etapa permanece habilitada durante la saturación.

**Prueba existente.** `tests/test_firmware.cpp:390`
`firmware_control_keeps_power_on_operational_saturation` verifica saturación
positiva y negativa con `pwm_output().enabled()` y `enable().active()`; también
verifica que una entrada inválida deshabilita la etapa y que la recuperación
posterior la rehabilita.

**Conclusión:** RMC-F01 no está vigente. La saturación ya no desenergiza la
etapa. La verificación independiente del comportamiento completo corresponde a
CC-IVV-13 y CC-IVV-16.

## 3. RMC-F02 — Límite dq frente al límite lineal SVM

**Estado:** resuelto por `12a0bf0 RMC-R02`.

**Código actual.** `include/controlcore/control/current_loop.hpp:76-91` calcula
el límite efectivo como el mínimo entre la tensión configurada y la capacidad
lineal SVM:

```cpp
const double linear_modulation =
    std::min(modulation_limit, kSvmLinearLimit);
const double svm_voltage_limit =
    0.5 * bus_voltage_v * linear_modulation;
...
return update_with_limit(..., std::min(config_.maximum_voltage_v,
                                       svm_voltage_limit), ...);
```

`include/controlcore/control/controller.hpp:1051-1053` aplica la misma
intersección en `pmsm_voltage_limit`. El límite de 20 V se conserva como techo
configurado, pero ya no puede exceder `Vbus/√3` ni el techo de modulación.

**Pruebas existentes.** `tests/test_control.cpp:4655`
`current_loop_dynamic_voltage_limit_matches_svm` y `:4781`
`dq_current_loop_uses_dynamic_svm_limit_for_pmsm_and_synchronous` verifican que
el límite dinámico coincide con la capacidad SVM para PMSM y síncrona.

**Conclusión:** RMC-F02 no está vigente. El lazo dq y el SVM comparten el mismo
límite efectivo. La verificación independiente de la interacción completa
corresponde a CC-IVV-11, CC-IVV-13 y CC-IVV-16.

## 4. RMC-F03 — Rearme de la guarda de familia

**Estado:** resuelto por `38183dd RMC-R03`.

**Código actual.** `include/controlcore/protection/family_guard.hpp:170-176`
condiciona el rearme a `reset_conditions_clear` antes de borrar el latch:

```cpp
if (!latched_) return true;
if (!reset_conditions_clear(feedback, enabled, field_expected,
                            continuous_phase_supply)) {
    return false;
}
latched_ = false;
```

`reset_conditions_clear` (`:241-291`) verifica pérdida/desequilibrio de fase,
sobrevelocidad, pérdida de campo y pérdida de paso, y rechaza el reset mientras
la condición persista o la evidencia sea insuficiente.

**Prueba existente.** `tests/test_protection.cpp:956`
`reset_requires_cleared_conditions_and_stays_latched` verifica que el reset se
rechaza con la condición activa y solo se acepta cuando desaparece.

**Conclusión:** RMC-F03 no está vigente. El rearme ya no borra el latch con una
falla presente. La verificación independiente de la ruta completa de reset
corresponde a CC-IVV-16.

## 5. Refinamientos posteriores al diagnóstico

El diagnóstico RMC se emitió sobre `275cb94`. Desde entonces, los commits
RMC-R01 a RMC-R24 abordan los hallazgos restantes. La tabla siguiente registra la
correspondencia declarada por los mensajes de commit; **solo F01–F03 se
verificaron en esta intervención**. El resto se verificará en las oleadas
indicadas y no se declara resuelto por este documento.

| Hallazgo | Refinamiento declarado | Tema | Verificación en CC-IVV |
| --- | --- | --- | --- |
| RMC-F01 | RMC-R01 | Saturación operativa vs. falla | Verificado aquí; repetir en 13/16 |
| RMC-F02 | RMC-R02 | Límite dq = SVM | Verificado aquí; repetir en 11/13/16 |
| RMC-F03 | RMC-R03 | Reset condicionado de guarda | Verificado aquí; repetir en 16 |
| RMC-F04 | RMC-R04 | Anti-windup ante envolvente y B15 | 13/16 |
| RMC-F05 | RMC-R05, R05.1, R05.2 | Ángulo válido y reanudación de posición | 10/16 |
| RMC-F06 | RMC-R06 | Lazo de corriente DC y BLDC | 11/16 |
| RMC-F07 | RMC-R07, R07.1–R07.3 | Debilitamiento de campo y MTPV | 09/12 |
| RMC-F08 | RMC-R08, R08.1–R08.3 | MTPA limitado al círculo de corriente | 12 |
| RMC-F09 | RMC-R09 | Frenado regenerativo y chopper | 15 |
| RMC-F10 | RMC-R10 | Algoritmos de sintonización declarados | 10/17 |
| RMC-F11 | RMC-R11 | Par por cuadrante energético en dimensionamiento | 17 |
| RMC-F12 | RMC-R15 | Mapa SRM validado y sin cuadratura numérica | 06 |
| RMC-F13 | RMC-R12 | Histéresis SRM y demanda nula | 11 |
| RMC-F14 | RMC-R16 | Desbordamiento del contador M/T | 10 |
| RMC-F15 | RMC-R13 | Pérdida de alimentación confirmada por tensión | 16 |
| RMC-F16 | RMC-R17 | Inicio de cada canal ADC | 16 |
| RMC-F17 | RMC-R14 | Separación adquisición/consulta en firmware | 16 |
| RMC-F18 | RMC-R20 | RMS real de fase | 16 |
| RMC-F19 | RMC-R18 | Anti-windup de sintonía alineado con runtime | 10/17 |
| RMC-F20 | RMC-R19 | Pérdida de encoder invalida velocidad y ángulo | 16 |
| RMC-F21 | RMC-R21 | Lado de referencia del par de carga | 04 |
| RMC-F22 | RMC-R22 | Entradas SVM no finitas | 13 |
| RMC-F23 | RMC-R23 | Perfil S con jerk limitado | 10 |
| RMC-F24 | RMC-R24, R24.1–R24.11 | Observadores y control sensorless | 11/16 |
| RMC-F25 | RMC-R25 | Compuertas en extremos de duty | 07/08 |

## 6. Impacto sobre CC-IVV

1. **Se retira la precondición P0.** RMC-F01, RMC-F02 y RMC-F03 no bloquean HIL
   ni las afirmaciones de seguridad por sí mismos. HIL sigue bloqueado por la
   ausencia de hardware, banco e autorización física.
2. **Se conserva una prueba de regresión.** CC-IVV-16 repetirá las tres pruebas
   focalizadas para detectar regresiones; no se reabren los hallazgos.
3. **Se actualiza el inventario.** Las capacidades antes declaradas ausentes
   (debilitamiento de campo, observadores, lazo de corriente DC/BLDC, límite de
   MTPA, actuación de frenado, RMS real, jerk) se registran como incorporadas por
   los refinamientos, con verificación independiente pendiente.
4. **No se declara cierre científico.** La existencia de código y pruebas E2 no
   sustituye el contraste E3-C ni la validación experimental.

## 7. Limitaciones

- No se ejecutaron las pruebas; se citan como evidencia registrada.
- No se revisaron todos los diffs de R04–R24; solo se leyó su mensaje y se
  verificó el código de F01–F03.
- No se declara que los 25 hallazgos estén resueltos sin la verificación de las
  oleadas correspondientes.
- No se declara validación física, HIL, conformidad normativa ni aptitud
  industrial.
