# Validación RMC — Oleada 02

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `38183dd`
**Fecha:** 2026-12-10
**Alcance:** RMC-R25, RMC-R04, RMC-R05 y RMC-R08. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R25 — Fallos preexistentes de electrónica de potencia

**Hallazgo:** F-25 de `CC-RMC-00-DIAGNOSIS.md`.
**Causa demostrada 1 (modelo):** `leg_gates` comparaba `carrier > low_threshold`. Con `duty=0` y `carrier=0` la compuerta baja quedaba abierta; con `duty=1` y `carrier=1` la compuerta baja quedaba cerrada y la alta abierta. En el escenario explícito, los instantes de evidencia caen en el cruce del carrier, produciendo un intervalo de rueda libre espurio. La recuperación del interruptor abierto daba 0 V en lugar de la tensión de bus.
**Causa demostrada 2 (expectativas):** con la etapa deshabilitada y corriente positiva A→B, el camino normal de rueda libre es diodo bajo de A / diodo alto de B, por lo que `Vout = −Vbus`. Al abrir el diodo bajo de A, A queda flotante en `Vbus/2` y B sigue en `+Vbus`: `Vout = −Vbus/2`. Las expectativas `open_diode_voltage ≥ +10 V` y `open_diode_recovery ≈ 0 V` tenían el signo y la referencia incorrectos; no describían el camino físico.
**Corrección mínima:** en `leg_gates`, los extremos `duty<=0` y `duty>=1` asignan explícitamente el dispositivo activo; para `0<duty<1` la frontera del carrier pertenece al dispositivo bajo, preservando el blanking cuando `dead_time>0`. Las expectativas del escenario se corrigen a `−Vbus/2` y `−Vbus` con tolerancia 0,5 V, justificada por dispositivos ideales y una variación de bus inferior a 0,1 V. Se añade la prueba de regresión `explicit_gate_extremes_keep_the_active_device_on`.
**Ecuaciones y convenciones:** KVL en el puente H; `Vout=VA−VB`; corriente positiva A→B; diodos ideales; `Vbus≈24 V`. Para el diodo bajo de A abierto, `VA=Vbus/2`, `VB=Vbus`, `Vout=−Vbus/2`. Para el camino normal, `VA=0`, `VB=Vbus`, `Vout=−Vbus`. Referencias: `PE-PERREAULT` lecs. 5–8, 15–17, 20 y 23; `CONSOLIDATION` §5; filas P05–P07.
**Evidencia:** `tests/test_scenarios.cpp` (272 comprobaciones, 0 fallos) y `tests/test_power.cpp` (190 comprobaciones, 0 fallos). Valores: interruptor abierto 0 V y recuperación 23,79 V; diodo abierto −11,999 V; recuperación −23,999 V. El digest del escenario cambia de `b2acee…` a `841d3e…` por la corrección de compuertas; la prueba de reproducibilidad ejecuta el escenario dos veces con el mismo digest.
**Antes/después:** antes, 3 fallos en `electrical_open_switch_diode`; después, 0. No se relajaron tolerancias ni se eliminaron pruebas.
**Impacto:** I corrección del modelo y de la evidencia; IV coherencia física; VI señalización de falla de electrónica de potencia.
**Limitaciones:** dispositivos ideales; sin recuperación inversa, capacidades parásitas ni validación física.

## RMC-R04 — Anti-windup integral ante límites externos

Pendiente de cierre en esta oleada.

## RMC-R05 — Integridad de la realimentación de posición

Pendiente de cierre en esta oleada.

## RMC-R08 — Limitación vectorial de corriente compatible con MTPA

Pendiente de cierre en esta oleada.
