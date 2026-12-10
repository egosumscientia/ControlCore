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

Pendiente de cierre en esta oleada.

## RMC-R08.2 — Coherencia entre demanda de par y optimalidad MTPA

Pendiente de cierre en esta oleada.
