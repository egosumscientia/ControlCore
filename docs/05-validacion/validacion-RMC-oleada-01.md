# Validación RMC — Oleada 01

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `481fb14`
**Fecha:** 2026-12-10
**Alcance:** RMC-R01, RMC-R02 y RMC-R03. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R01 — Saturación operativa frente a falla

**Hallazgo:** F-01 de `CC-RMC-00-DIAGNOSIS.md`.
**Causa demostrada:** `FirmwareControl::step` incluía `!output.saturated` en la condición de habilitación. Una saturación normal del PI o del duty desenergizaba la etapa.
**Corrección mínima:** la habilitación depende de `output.enabled && output.valid && frame.inputs_valid` y de un duty finito; la saturación se conserva como diagnóstico y el duty se limita a `[-1,1]`. No se modifican protecciones, watchdog, interlocks ni parada.
**Fundamento:** la saturación del actuador es una condición operativa que debe resolverse limitando la actuación, no retirando potencia; el anti-windup y la limitación se documentan en `CT-ASTROM-MURRAY` §11.3–§11.5, ecs. (11.16)–(11.18), y en `CT-BONGIORNO` §3.2.4, ecs. (3.38)–(3.41). La separación falla/operación sigue `AGENTS.md` §8.
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_control_keeps_power_on_operational_saturation`: saturación positiva, saturación negativa, entrada inválida con desenergización, recuperación y deshabilitación. Resultado de la suite de firmware: **12 casos, 471 comprobaciones, 0 fallos**.
**Antes/después:** antes, la etapa quedaba deshabilitada al saturar; después permanece habilitada con duty limitado y solo se desenergiza por invalidez, falla o deshabilitación.
**Impacto:** I corrección funcional; VI seguridad y resiliencia (la saturación no enmascara una entrada inválida); III contrato de habilitación explícito.
**Limitaciones:** no se ejecutó HIL ni banco físico; la prueba es de firmware host.

## RMC-R02 — Coherencia dq/SVM

**Hallazgo:** F-02 de `CC-RMC-00-DIAGNOSIS.md`.
**Causa demostrada:** `CurrentLoopConfig::maximum_voltage_v` valía 20 V mientras el SVM lineal de un bus de 24 V admite `Vbus/√3 = 13,856 V` de fase pico. El SVM recortaba la tensión, pero el anti-windup dq solo se corregía con el límite de 20 V.
**Corrección mínima:** se añadió una sobrecarga de `CurrentLoop::update` que recibe el bus DC y el techo de modulación; el límite efectivo es `min(maximum_voltage_v, 0,5·Vbus·min(m, 2/√3))`. PMSM y síncrona pasan `bus_voltage_v` y `maximum_modulation`. La limitación vectorial y la corrección externa de ambos integradores usan ese límite. La sobrecarga anterior conserva el límite configurado para pruebas directas.
**Ecuaciones y convenciones:** Park de amplitud invariante (`T = 1,5 p[λiq+(Ld−Lq)idiq]`); índice de modulación `m=|v_dq|/(Vbus/2)`; límite lineal SVM `m=2/√3`, equivalente a `|v_dq|=Vbus/√3`; anti-windup `I += (u_sat−u)·dt/Tt` aplicado a la tensión efectivamente limitada. Referencias: `CT-BONGIORNO` §3.2.4 ecs. (3.38)–(3.41); `CT-ASTROM-MURRAY` §11.3–§11.5 ecs. (11.16)–(11.18); `PE-PERREAULT` lecs. 20 y 23; `EM-KIRTLEY` ch. 7 ecs. (17)–(19).
**Evidencia:** `tests/test_control.cpp`, casos `current_loop_dynamic_voltage_limit_matches_svm`, `current_loop_recovers_after_prolonged_voltage_saturation` y `dq_current_loop_uses_dynamic_svm_limit_for_pmsm_and_synchronous`. Se verifican 24 V y 32 V, techo senoidal 1,0, techo SVM 2/√3, saturación simultánea d/q, recuperación tras 2 s de saturación y consumo en PMSM/síncrona. Resultado al cierre de R02: **30 casos, 4 147 comprobaciones, 0 fallos**.
**Antes/después:** a 24 V el vector dq aplicado pasa de poder solicitar 20 V a 13,856 V; a 32 V, a 18,475 V. Por debajo del límite el comportamiento no cambia. La recuperación deja los integradores finitos y acotados.
**Impacto:** I corrección del lazo; IV coherencia con la modulación; II reducción de windup y pérdidas.
**Limitaciones:** la tensión es la ideal representada por la modulación; no incluye caída de dispositivos, dead time ni sobremodulación. No se ejecutó HIL ni medición física. Sin debilitamiento de campo (F-07).

## RMC-R03 — Rearme condicionado

**Hallazgo:** F-03 de `CC-RMC-00-DIAGNOSIS.md`.
**Causa demostrada:** `FamilyGuard::reset()` borraba el enclavamiento sin recibir realimentación ni comprobar que la causa hubiera desaparecido. `FamilyBench` lo invocaba de forma incondicional; entre el rearme y la nueva confirmación de 100 ms podía existir una ventana de habilitación.
**Corrección mínima:** `reset` recibe la realimentación actual, el estado de habilitación, la expectativa de campo y el tipo de suministro de fase. Verifica la causa enclavada y las fallas simultáneas verificables; si la evidencia es insuficiente, conserva el enclavamiento. La fase exige habilitación, suministro continuo, al menos tres fases y corriente por encima del mínimo activo; la sobrevelocidad exige velocidad válida; la pérdida de campo exige campo válido y corriente suficiente; la pérdida de paso exige error de seguimiento válido. El filtro de fase se actualiza también durante el enclavamiento para que el rearme use evidencia actual. `FamilyBench` pasa la última realimentación de la guarda, el estado de etapa y la expectativa de campo, y no limpia el estado si el rearme se rechaza.
**Fundamento:** separación entre rearme, habilitación y orden de movimiento; prohibición de rearranque automático y conservación del bloqueo ante incertidumbre, conforme a `AGENTS.md` §8 y a los requisitos RF-001/RF-022. Las familias IEC 61800/61508/61131-3 siguen sin edición registrada; no se usa ninguna como cláusula de conformidad.
**Evidencia:** `tests/test_control.cpp`, casos `family_guard_reset_requires_evidence_and_clearance` y `bench_phase_loss_reset_requires_verified_clearance`: pérdida de paso persistente/transitoria, pérdida de fase con y sin habilitación, sobrevelocidad, fallas simultáneas, pérdida de campo, error de seguimiento inválido y rearme prematuro. Resultado: **32 casos, 4 169 comprobaciones, 0 fallos**. En el banco de inducción, el rearme con pérdida de fase persistente se rechaza y el estado permanece en `Fault`; tras retirar la inyección, el rearme sigue rechazado mientras la etapa está desenergizada porque no hay evidencia de continuidad de fase.
**Antes/después:** antes, `reset()` limpiaba el latch sin condiciones; después, solo lo limpia con evidencia válida y suficiente, y conserva el bloqueo en caso contrario.
**Impacto:** VI seguridad y resiliencia; I corrección funcional del rearme.
**Limitaciones:** no existe aún un procedimiento de mantenimiento/verificación que permita demostrar continuidad de fase con el eje desenergizado; el bloqueo seguro permanece y debe resolverse con una autorización y un modo de prueba específicos. No se ejecutó HIL ni banco físico. No se declara conformidad normativa.

## Regresión de la oleada

- `make test` completo: las suites de movimiento, control, potencia, emulación, firmware, protección, familia e integración se compilan y ejecutan; `test_scenarios` conserva **3 fallos preexistentes** en `electrical_open_switch_diode` (mismo digest `b2acee28c86761bf6a36daed1231cd0dd1ad12c00951fed406e0056426d79cd1` en `481fb14` y en la oleada). No fueron introducidos por RMC-R01–RMC-R03 y quedan fuera del alcance autorizado.
- Suites focalizadas de la oleada: firmware 12/471, control 32/4169, protección 20/334, family_runtime 6/134, integration_link 9/114, platform 6/38, power 182 comprobaciones, motion 61 comprobaciones; **0 fallos** en todas ellas.
- No se ejecutó HIL, banco físico ni perfil de producción. No se declara conformidad normativa ni aptitud industrial.
