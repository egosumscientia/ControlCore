# Validación RMC — Verificación residual de la oleada 02.1

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `382f598`
**Fecha:** 2026-12-10
**Alcance:** RMC-R05.2 y RMC-R08.3. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R05.2 — Seguridad de reanudación

**Causa demostrada:** en R05.1, `authorize_position_resume()` y `set_position_reference_rad()` limpiaban la inhibición sin comprobar que la realimentación fuera válida. Si la autorización se emitía con realimentación inválida y no se ejecutaba una actualización inválida intermedia, la inhibición podía desaparecer y la reanudación ocurrir al recuperarse la medida, sin autorización posterior a la recuperación.
**Corrección mínima:** cada actualización registra `last_position_feedback_valid_` a partir de `mechanical_angle_valid && isfinite(mechanical_angle_rad)`, incluso si el controlador está deshabilitado. `authorize_position_resume()` devuelve `false` y conserva la inhibición si la última medida no era válida. `set_position_reference_rad()` solo autoriza si la última medida era válida. El perfil sigue sembrándose únicamente tras una actualización con realimentación válida y autorización aceptada. No se habilita potencia, no se limpian protecciones y no se reinicia el eje.
**Ecuaciones y convenciones:** error de posición `e=θ_ref−θ_med`; siembra en la posición medida vigente; separación recuperación–rearme–habilitación–autorización conforme a `AGENTS.md` §8; perfil trapezoidal de `ME-LYNCH-PARK` §9.2.2.
**Evidencia:** `tests/test_control.cpp`, caso `position_feedback_loss_requires_explicit_authorization` (DC y PMSM) y `position_mode_requires_valid_mechanical_angle` (siete familias). Se cubren autorización prematura sin actualización inválida intermedia, nueva orden con realimentación inválida, recuperación sin autorización, habilitación mantenida, pérdidas repetidas y autorización posterior a una actualización válida. Resultado: **37 casos, 4 631 comprobaciones, 0 fallos**.
**Antes/después:** antes una autorización prematura podía sobrevivir hasta la recuperación; después es rechazada y la reanudación exige una autorización posterior a una medida válida.
**Impacto:** I corrección funcional; VI seguridad y resiliencia.
**Limitaciones:** `last_position_feedback_valid_` refleja la última actualización; si el controlador está deshabilitado y no se actualiza, no hay evidencia nueva. Cualquier actualización posterior con realimentación inválida vuelve a enclavar antes de generar movimiento. No se ejecutó HIL ni banco físico.

## RMC-R08.3 — Eficiencia computacional

Pendiente de cierre en esta oleada.
