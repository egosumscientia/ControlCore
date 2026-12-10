# Validación RMC — Oleada 02.1

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `7405f9e`
**Fecha:** 2026-12-10
**Alcance:** RMC-R05.1, RMC-R08.1 y RMC-R08.2. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R05.1 — Bloqueo de reanudación automática

**Hallazgo:** recuperación automática descrita en `CC-RMC-00-DIAGNOSIS.md` F-05 tras R05.
**Causa demostrada:** al volver `mechanical_angle_valid`, el sembrado del perfil y la actualización de la referencia permitían continuar automáticamente hacia el objetivo conservado, sin separar recuperación de medición, rearme, habilitación y autorización de movimiento.
**Corrección mínima:** `MotorController` enclava `position_resume_inhibited_` al perder el ángulo mecánico. Con la inhibición activa, la salida es neutra e inválida, la referencia es cero y el perfil no avanza, aunque la habilitación permanezca o se recicle. El sembrado desde la posición medida solo ocurre tras `authorize_position_resume()` o una nueva orden `set_position_reference_rad`. El rearme de B15/B16 y las protecciones R03 no se modifican. `ControllerSnapshot` expone el estado de inhibición.
**Ecuaciones y convenciones:** error de posición `e=θ_ref−θ_med`; perfil trapezoidal con límites de velocidad/aceleración; siembra en la posición medida vigente. Referencia: `ME-LYNCH-PARK` §9.2.2; separación de rearme/habilitación/autorización conforme a `AGENTS.md` §8.
**Evidencia:** `tests/test_control.cpp`: siete familias en `position_mode_requires_valid_mechanical_angle` y DC/PMSM en `position_feedback_loss_requires_explicit_authorization`. Se cubren pérdida total, NaN con bandera válida, habilitación mantenida, orden anterior, autorización prematura con realimentación inválida, pérdidas repetidas, nueva orden y autorización explícita. Resultado: **35 casos, 4 396 comprobaciones, 0 fallos**.
**Antes/después:** antes, la realimentación válida reanudaba automáticamente; después, la recuperación solo habilita la posibilidad de reanudar y exige una autorización explícita.
**Impacto:** I corrección funcional; VI seguridad y resiliencia (sin rearranque automático).
**Limitaciones:** una nueva `set_position_reference_rad` se considera autorización explícita; una orden de posición transmitida de forma continua autoriza en cada actualización. No se ejecutó HIL ni banco físico.

## RMC-R08.1 — Estabilidad numérica de MTPA

**Hallazgo:** cancelación numérica de la forma `λ/(2s) − √(λ²/(4s²)+iq²)` y de `r²−λ²` en la intersección con el círculo.
**Causa demostrada:** para `iq` pequeño o `λ/|s|` grande, la diferencia de cantidades casi iguales pierde dígitos; para saliencia muy pequeña, `r²−λ²` puede colapsar a cero y devolver una referencia ficticia nula.
**Corrección mínima:** se usa la forma estable `id = −2·s·iq²/(λ + √(λ²+4·s²·iq²))`, con `hypot` para el radicando. La frontera usa `r = 0,5·(λ + √(λ²+8·s²·Imax²))`, `id = −s·Imax²/r` y `iq = Imax·√((r+λ)/(2r))`, evitando `r²−λ²` y `λ−r`. `CurrentLoopConfig` exige parámetros finitos y flujo no negativo; `ControllerConfig` exige flujo positivo en PMSM/síncrona. No se generan referencias para parámetros inválidos.
**Ecuaciones y convenciones:** `s=Lq−Ld`; `λ>0` para PMSM/síncrona; `iq` en A; `id` en A. La forma es continua en `s→0` (`id→0`) y en `λ→0` para `iq>0` (`id→−signo(s)·|iq|`). Referencias: `EM-KIRTLEY` ch. 7 ecs. (17)–(19); `M-FNC` §3.2/§6.2 para condicionamiento y estabilidad numérica; `CONSOLIDATION` §4.
**Evidencia:** `tests/test_control.cpp`, caso `mtpa_numerical_stability_near_degenerate_parameters`: saliencia positiva/negativa cercana a cero (`s=±1e-9`), saliencia nula, flujo pequeño (`1e-9`), frontera con `r²−λ²` degenerado, flujo cero/negativo rechazado e inductancia infinita rechazada. Comparación con referencia `long double`; error absoluto ≤1e-18 en los casos cercanos a cero y ≤1e-15 en la frontera. Resultado: **36 casos, 4 420 comprobaciones, 0 fallos**.
**Antes/después:** antes, la forma con cancelación podía devolver 0 o perder la frontera; después, `id` conserva el signo y la magnitud, y la frontera permanece en `|idq|=Imax`.
**Impacto:** I corrección numérica; IV estabilidad del método; II coste O(1) (sin bisección).
**Limitaciones:** esta etapa conserva la semántica de demanda de corriente por eje q; R08.2 sustituye la asignación por una demanda de par. No se modela saturación magnética; no se ejecutó HIL.

## RMC-R08.2 — Coherencia entre demanda de par y optimalidad MTPA

**Hallazgo:** la demanda normalizada se interpretaba como corriente q y la optimalidad MTPA para una corriente no demostraba el cumplimiento de un par solicitado.
**Causa demostrada:** `speed_demand()` y `current_from_demand()` confundían demanda normalizada, referencia de corriente y par; `allocate_mtpa_current()` limitaba la corriente pero no resolvía el par pedido.
**Corrección mínima:** para PMSM, la demanda normalizada se interpreta como par relativo al máximo disponible en el círculo de corriente. `maximum_pmsm_torque()` calcula `Tmax` sobre la frontera MTPA; `allocate_mtpa_torque()` invierte la función monótona `T_mtpa(iq)` por bisección (40 iteraciones) para demandas alcanzables, minimizando `id²+iq²`; para demandas inalcanzables devuelve la frontera que maximiza el par en el sentido solicitado. `torque_reference_nm` es el par solicitado/comandado y `torque_estimate_nm` el par electromagnético estimado a partir de `(id,iq)`; no es una medida física. `FamilyBenchSnapshot` y la API exponen ambos. No se implementa debilitamiento de campo ni se declara factibilidad bajo restricción de tensión.
**Ecuaciones:** `Te=1,5·p·[λiq+(Ld−Lq)idiq]`; locus MTPA estable de R08.1; `T_mtpa(iq)=Te(id_mtpa(iq),iq)`; frontera `|idq|=Imax` de R08.1. Condición de optimalidad KKT: `d·∂Te/∂iq − q·∂Te/∂id = 0` para mínimo de corriente a par dado y para máximo de par en la circunferencia. Referencias: `EM-KIRTLEY` ch. 7 ecs. (17)–(19); `M-FNC` §3.2/§4.2/§6.2 para resolución y condicionamiento; `CONSOLIDATION` §4.
**Evidencia:** `tests/test_control.cpp`, caso `torque_demand_mtpa_optimality_and_saturation`: SPM, IPM con saliencia positiva y negativa; fracciones de par 0, 0,1, 0,5, 0,9, 1,0 y 1,2; par positivo/negativo; demanda alcanzable e inalcanzable; frontera `|idq|=Imax`; residuo KKT relativo <1e-8 y resolución Newton independiente del sistema de optimalidad con error <1e-8. Resultado: **37 casos, 4 627 comprobaciones, 0 fallos**; `family_runtime` 6/134, `platform` 6/38 e `integration_link` 9/114, 0 fallos. Se actualiza el caso R08.1 para comparar la forma estable con la `iq` efectivamente asignada.
**Antes/después:** antes una demanda de par podía asignar una corriente q arbitraria y no había estimación explícita; después el par alcanzable se cumple, el inalcanzable satura en `Tmax`, y solicitado/estimado son campos distintos.
**Impacto:** I corrección funcional; IV coherencia con el par electromagnético; II coste acotado (40 evaluaciones de `Te`, sin malla en tiempo de ejecución).
**Limitaciones:** no se considera la restricción de tensión ni field weakening (R07); el par estimado es de modelo, no medido; la optimalidad es sobre el círculo de corriente, no sobre el mapa de tensión; no se ejecutó HIL ni banco físico.
