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

**Hallazgo:** F-04 de `CC-RMC-00-DIAGNOSIS.md`.
**Causa demostrada:** `SpeedLoop` aplicaba la envolvente después del PI sin corregir el integrador, y `SupervisedMotionTask::apply_status` recortaba el duty con los límites de B15 sin informar al PI. El integrador acumulaba la diferencia entre la salida solicitada y la finalmente autorizada.
**Corrección mínima:** `SpeedLoop` corrige el integrador con la diferencia entre el duty de envolvente y la salida del PI, usando el mismo `Tt` del anti-windup. `MotionTask` expone el enganche y `SupervisedMotionTask` lo invoca con el duty finalmente escrito tras B15. La corrección se aplica una sola vez por límite: PI interno, envolvente y B15 son etapas distintas; no se duplica la misma saturación.
**Ecuaciones y discretización:** PI incremental `I_{k+1}=I_k+ki·e_k·dt`; recálculo `I += (u_sat−u)·dt/Tt`; para límites en cascada, la corrección usa `u_aplicado−u_solicitado` en la etapa correspondiente. Referencias: `CT-ASTROM-MURRAY` §11.3–§11.5 ecs. (11.16)–(11.18); `CT-BONGIORNO` §3.2.4 ecs. (3.38)–(3.41) para el límite vectorial ya usado en R02. La saturación operativa se distingue de la inhibición por protección: esta última usa `force_reference` y no una corrección de integrador.
**Evidencia:** `tests/test_motion.cpp`, caso `envelope_and_supervisor_limits_correct_speed_integrator`: saturación de envolvente durante 1 s, integrador −4,156 (sin corrección quedaría en el límite interno ≈−3,71), liberación y asentamiento en |I|≤0,6, duty ≤0,5, y corrección del enganche B15. Resultado: **67 comprobaciones, 0 fallos**. `tests/test_protection.cpp`: **20 casos, 334 comprobaciones, 0 fallos**.
**Antes/después:** antes el integrador conservaba la diferencia no aplicada; después converge al duty autorizado y se recupera al liberar la restricción sin salto de referencia.
**Impacto:** I corrección del lazo; IV coherencia con anti-windup trazado; VI evitación de acumulación que podría producir movimiento brusco al liberar una protección.
**Limitaciones:** la corrección B15 se aplica en el ciclo siguiente al recorte, porque el supervisor evalúa después de la tarea de movimiento; no se ejecutó HIL ni medición física.

## RMC-R05 — Integridad de la realimentación de posición

**Hallazgo:** F-05 de `CC-RMC-00-DIAGNOSIS.md`.
**Causa demostrada:** en modo posición, `update_speed_reference` reiniciaba el perfil con `feedback.mechanical_angle_rad` aunque `mechanical_angle_valid` fuera falso y calculaba el error contra ese valor. Además, `DriveOutput::neutral()` exigía 0,5 en todas las familias multiphase, mientras SRM usa 0,0 como estado apagado.
**Corrección mínima:** el modo posición exige `mechanical_angle_valid && isfinite(mechanical_angle_rad)`. Si no se cumple, la salida es neutra e inválida, la referencia de velocidad es cero, el perfil no avanza y se conserva el objetivo pendiente; al recuperar la medida, el perfil se siembra desde la posición medida y luego avanza hacia el objetivo. No se usa ningún valor ficticio. `neutral()` distingue SRM (0,0) de BLDC/paso a paso (0,5).
**Ecuaciones y convenciones:** error de posición `e=θ_ref−θ_med`; perfil trapezoidal con límites de velocidad/aceleración; la siembra evita un escalón de referencia. Referencia: `ME-LYNCH-PARK` §9.2.2; fila C05. No se introduce fuente nueva.
**Evidencia:** `tests/test_control.cpp`, caso `position_mode_requires_valid_mechanical_angle`: siete familias, ángulo inválido con valor 0,7, ángulo NaN con bandera válida, recuperación a 0,2 rad y objetivo 1,0 rad; la referencia sembrada queda en 0,2 ±0,01 y la velocidad de referencia <100 rpm. Resultado: **33 casos, 4 239 comprobaciones, 0 fallos**.
**Antes/después:** antes el perfil podía reiniciarse en 0 y comandarse movimiento hacia una posición falsa; después la salida es neutra, el perfil se conserva y la recuperación es sembrada.
**Impacto:** I corrección funcional; VI seguridad (ninguna posición inválida origina orden de movimiento).
**Limitaciones:** la reanudación es automática hacia el objetivo conservado cuando vuelve la medida válida, pero no habilita potencia ni reinicia el eje; no se ejecutó HIL ni banco físico.

## RMC-R08 — Limitación vectorial de corriente compatible con MTPA

**Hallazgo:** F-08 de `CC-RMC-00-DIAGNOSIS.md`.
**Causa demostrada:** `update_pmsm` calculaba `q_reference = current_from_demand(demand)` y añadía `d_reference = mtpa_d_current(q_reference)` sin comprobar `id²+iq²`. Con saliencia, la magnitud podía superar `maximum_current_a` (p. ej. 4,03 A para Imax=4 A en el caso de referencia).
**Corrección mínima:** se implementa una asignación MTPA restringida. Si el vector MTPA de la demanda cabe en el círculo, se usa; si no, se toma la intersección de la locus MTPA con `id²+iq²=Imax²`, no una proyección radial. La expresión es válida para saliencia cero, positiva y negativa. El par de referencia se calcula con la expresión dq completa. No se implementa debilitamiento de campo; la asignación queda preparada para añadir después la restricción de tensión.
**Ecuaciones y convenciones:** Park de amplitud invariante; `T=1,5·p·[λiq+(Ld−Lq)idiq]`; `s=Lq−Ld`; locus MTPA `id=(λ−√(λ²+4s²iq²))/(2s)` (para `s=0`, `id=0`). En la frontera, con `r=√(λ²+8s²Imax²)`, `id=(λ−r)/(2s)` y `iq=signo·√((r²−λ²)/(4s²))`. Referencias: `EM-KIRTLEY` ch. 7 ecs. (17)–(19); `CONSOLIDATION` §4; fila C08. La convención de signos es la del modelo PMSM de B7 y del lazo dq de R02.
**Evidencia:** `tests/test_control.cpp`, caso `mtpa_current_allocation_respects_vector_limit_and_optimality`: SPM, IPM con saliencia positiva y negativa, par positivo/negativo/nulo, demanda alcanzable e inalcanzable, frontera del círculo y optimalidad numérica frente a una rejilla de 36 000 puntos sobre la circunferencia de corriente. Resultado: **34 casos, 4 288 comprobaciones, 0 fallos**. La magnitud en la frontera es 4,000000 A (tolerancia 1e-9); el par saturado coincide con el máximo de la rejilla dentro de 1e-4.
**Antes/después:** antes `|idq|` podía exceder Imax; después `id²+iq²≤Imax²` en todas las demandas, con continuidad y sin recortes independientes por eje.
**Impacto:** I corrección del lazo; IV coherencia con el par electromagnético y MTPA; II coste despreciable (fórmula cerrada, sin bisección).
**Limitaciones:** no se modela saturación magnética ni debilitamiento de campo; la saliencia negativa se valida como caso matemático del controlador, no como variante física admitida por `PmsmParameters::validate`; no se ejecutó HIL ni banco físico.
