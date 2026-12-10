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

**Causa demostrada:** cada actualización PMSM recalculaba `maximum_pmsm_torque()` y la frontera varias veces y ejecutaba 40 iteraciones fijas de bisección aunque la tolerancia de par se alcanzara antes.
**Optimización aplicada:** `pmsm_maximum_torque_` y `pmsm_positive_boundary_` se calculan una vez en construcción y se refrescan en `apply_config`; `allocate_mtpa_torque` reutiliza la frontera positiva/negativa cacheada. La bisección termina por tolerancia: `q_tolerance = Imax·1e-10`, `torque_tolerance = Tmax·1e-10`, con un máximo de 40 iteraciones como cota de seguridad. No cambia la formulación MTPA ni la optimalidad; solo el criterio de terminación y el precálculo de invariantes.
**Medición:** `tests/bench_mtpa.cpp`, PMSM IPM de referencia, período de control 1 ms, 100 000 actualizaciones por muestra, 5 repeticiones, mínimo, host macOS arm64, `-O2`. Antes de la optimización: ~1,20 µs/actualización. Después: **0,934 µs** con demanda alcanzable (bisección) y **0,064 µs** con demanda saturada (frontera cacheada); coste estimado de la bisección ~0,870 µs, coherente con ~34 iteraciones a ~25 ns/iteración. Mejora aproximada del 22 % en la ruta con bisección.
**Compatibilidad temporal:** 0,934 µs sobre un período de 1 ms es ~0,093 % del presupuesto; la ruta saturada es ~0,006 %. La medición es de CPU host, no WCET ni jitter; no se extrapola a hardware objetivo.
**Precisión y optimalidad:** las pruebas R08.2 siguen exigiendo `|Te−Treq| ≤ 1e-9·Tmax` y residuo KKT <1e-8; resultado **37 casos, 4 631 comprobaciones, 0 fallos**. `family_runtime` 6/134, `platform` 6/38 e `integration_link` 9/114, 0 fallos.
**Fundamento:** `M-FNC` §3.2/§6.2 para condicionamiento y terminación de métodos numéricos; `EM-KIRTLEY` ch. 7 para el par; no se introduce fuente nueva.
**Impacto:** II eficiencia computacional; I/IV sin cambio de resultados; III precálculo localizado sin duplicar la asignación.
**Limitaciones:** la medición es local y no constituye WCET; no se midió en el hardware objetivo ni con HIL. La cota de 40 iteraciones se conserva aunque la tolerancia suele terminar antes.
