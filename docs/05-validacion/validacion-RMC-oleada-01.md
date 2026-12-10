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

Pendiente de cierre en esta oleada.

## RMC-R03 — Rearme condicionado

Pendiente de cierre en esta oleada.
