# Validación RMC — Oleada 03

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `72a27cc`
**Fecha:** 2026-12-10
**Alcance:** RMC-R06 y RMC-R07. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R06 — Control realimentado de corriente y par en DC y BLDC

**Hallazgo:** F-06. La demanda de par/corriente se convertía en duty o amplitud de modulación sin lazo interno de corriente.
**DC — corrección:** `update_dc` incorpora un PI de corriente en unidades de duty, feedforward de fuerza contraelectromotriz `Ke·φ·ω`, normalización de flujo para PM, excitación independiente/shunt/serie, límite de corriente y anti-windup con la actuación finalmente aplicada. La corriente medida se valida; si falta o no es finita, la salida es neutra e inválida. Se separan par solicitado (`Kt·φ·i_ref`) y par estimado (`Kt·φ·i_medido`), sin presentar el estimado como medición.
**BLDC — corrección:** se proyectan las corrientes de fase sobre las formas trapezoidales `fa,fb,fc` de B7: `i_eq=0,5·(fa·ia+fb·ib+fc·ic)`. El PI regula la magnitud `|i_ref|−|i_eq|` y su salida es la amplitud de seis pasos; el signo de la referencia invierte las compuertas. Esto evita singularidades en velocidad nula y conserva la conmutación durante las transiciones de sector. El par estimado es `2·Kt·i_eq`; el solicitado, `2·Kt·i_ref`.
**Ecuaciones:** `v=R·i+L·di/dt+Ke·φ·ω`; `Te=Kt·φ·i`; `J·dω/dt=Te−TL−B·ω`; BLDC `Te=Kt·Σfk·ik`; seis pasos con dos fases activas. Referencias: `EM-KIRTLEY` notas 6, 7 y 9; `EM-BLDC-ACC` ecs. (1)–(4); `CT-ASTROM-MURRAY` §11.3–§11.5 ecs. (11.16)–(11.18).
**Integración:** se preservan R01, R02 y R04 (límites dq/SVM, anti-windup). En modo par se desactiva la protección de aceleración de B15 en `FamilyBench` porque no existe perfil de velocidad de referencia; sobrecorriente, sobretensión, temperatura, sobrevelocidad y watchdog permanecen activos.
**Evidencia:** `tests/test_control.cpp`: DC con planta `L·di/dt`, seguimiento y reversión, carga; BLDC desde reposo, par positivo/negativo y proyección de fase; rechazo de corriente ausente. Resultado: **40 casos, 4 654 comprobaciones, 0 fallos**. `family_runtime` 6/134, `platform` 6/38 e `integration_link` 9/114, 0 fallos.
**Limitaciones:** el firmware DC de un solo puente conserva su sensor unipolar (F-17); no se validó en hardware. El par estimado es de modelo, no medido. El frenado regenerativo BLDC de alta velocidad depende del camino de potencia/absorción, no de este lazo.

## RMC-R07 — Debilitamiento de campo y envolvente par-velocidad

Pendiente de cierre en esta oleada.
