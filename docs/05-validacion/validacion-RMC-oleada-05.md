# Validación RMC — Oleada 05

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `09edfd6`
**Fecha:** 2026-12-10
**Alcance:** RMC-R15 a RMC-R22. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R15 — Modelo electromagnético SRM

**Causa:** `TabulatedFluxMap` admitía tablas con `ψ(0,θ)≠0`, lo que sesga la coenergía y el par; la coenergía se integraba con 64 pasos de trapecio y el par llamaba dos veces a la coenergía (≈132 evaluaciones de flujo por fase y par); las derivadas se calculaban por diferencias finitas con deltas heurísticos.
**Corrección:** el constructor exige `|ψ(0,θ)|≤10⁻⁹·máx|ψ|` en toda la rejilla de ángulos, bajo la hipótesis de ausencia de remanencia (una tabla con imán debe declararlo en otro modelo y no usa esta clase). Las derivadas son exactas para el interpolante bilineal: en los nodos se promedia la pendiente izquierda y derecha (derivada central de segundo orden de la muestra suave). La coenergía integra el interpolante lineal en corriente con trapecio exacto por intervalo; el par integra `∂ψ/∂θ`, también lineal en corriente, con el mismo esquema. El coste pasa de 64 pasos fijos a O(número de intervalos hasta la corriente).
**Referencias:** `EM-SRM-AUTOMATIKA` ecs. (3)–(5) (`W'=∫ψdi`, `T=∂W'/∂θ`); `M-FNC` §5.2 (interpolación lineal a trozos); `M-DLMF` §3.3; filas M11 y F15 de `TRACEABILITY.md`.
**Evidencia:** `tests/test_control.cpp`, casos `srm_tabulated_flux_map_rejects_remanence` y `srm_tabulated_flux_map_bilinear_oracle`. Oráculo independiente: mapa analítico `L(θ)·i_sat·tanh(i/i_sat)` muestreado en 41 corrientes (−10…10 A, Δi=0,5 A) y 120 ángulos (Δθ=3°). Error máximo referido al pico: par 1,69 % (≤2 %), coenergía 0,058 % (≤1 %), `∂ψ/∂i` 0,73 % (≤1 %), `∂ψ/∂θ` 1,64 % (≤2 %). En celdas intermedias: flujo 0,54 % y par 0,45 % del pico. Simetría `ψ(−i)=−ψ(i)`, `W'(−i)=W'(i)`, `T(−i)=T(i)` y `W'≥0` verificadas; nodos reproducidos con error ≤10⁻¹². Coste medido en host (Apple Silicon, `-O2`): 4 942,93 ns → 128,75 ns por llamada conjunta (par+coenergía+`∂ψ/∂i`+`∂ψ/∂θ`), factor 38,4; el acumulador numérico coincide en 4·10⁻⁵ relativo. Resultado: control 49 casos/30 448 comprobaciones; `test_motors` 146, `test_family_runtime` 6/134, `test_integration_link` 9/114 y `test_power` 190 comprobaciones; 0 fallos.
**Limitaciones:** el presupuesto de tiempo real debe fijarse en el hardware objetivo (no disponible); la resolución del oráculo (0,5 A/3°) no es una tabla de fabricante; una remanencia real requiere un modelo explícito; no se ejecutó HIL ni hardware.

## RMC-R16 — Estimación de velocidad M/T

**Causa:** `last_count_ - first_count_` restaba dos `int32_t`; al cruzar `INT32_MAX→INT32_MIN` la diferencia era desbordamiento firmado (UB) y podía invertir el signo. Además `edge_events_` era `uint32_t` y podía envolver tras varias horas, alterando la detección de “al menos dos flancos”.
**Corrección:** la diferencia se forma en `uint32_t` (módulo 2³²) y se mapea explícitamente al rango firmado `[−2³¹, 2³¹−1]` en `int64_t`, sin conversiones implementación-dependientes. La envolvente es `|Δ| < 2³¹` cuentas: a 3300 rpm y 4000 cuentas/vuelta se alcanza en ≈2,7 h, muy por encima de la ventana de 5 ms; el rechazo existente por `1,2·ωmax` sigue siendo la guarda física. El contador de flancos se satura en 2 (solo se distingue 0/1/≥2) y una ventana con delta neto nulo informa dirección 0 en lugar de −1.
**Referencias:** `MT-MT-KTU` (método M/T, 2020); filas C01, F30 y F38 de `TRACEABILITY.md`.
**Evidencia:** `tests/test_motion.cpp`, casos `mt_measurement_wraps_signed_counter_over_three_hours` y `mt_measurement_reversal_and_zero_net_window`. Tres horas simuladas a 3000 rpm (2,16·10⁹ cuentas) cruzan el límite firmado; la velocidad se mantiene en 3000 ±2 % con dirección +1. La reversión a −1000 rpm da dirección −1; una reversión intra-ventana con delta neto positivo conserva el signo; delta neto cero da 0 rpm y dirección 0. Resultado: motion **97 comprobaciones, 0 fallos**.
**Limitaciones:** el contador sigue siendo de 32 bits modular; el estimador usa marcas de muestreo virtuales, no captura de flancos por hardware; no se ejecutó HIL.

## RMC-R17 — Adquisición ADC multicanal

**Causa:** `SupervisedMotionTask::start_sampling` iniciaba un solo canal (el primero configurado) y `build_inputs` leía bus, corriente y ambas temperaturas. Con un adaptador que exige una conversión por canal, tres de las cuatro lecturas no tenían conversión nueva y podían devolver la muestra anterior como fresca.
**Corrección:** cada canal configurado se inicia explícitamente una vez por ciclo con `start_conversion(channel)`; el resultado del inicio se guarda por sensor. Un canal compartido por dos sensores se convierte una sola vez y ambos consumen la misma muestra. En el ciclo siguiente solo se lee el canal cuyo inicio se completó; un inicio fallido o un canal ausente se entrega al monitor de salud como `read_ok=false`, que lo marca `Invalid`/`Stale` sin leer el valor retenido por el adaptador. La salud, la antigüedad y la respuesta de protección existentes no se sustituyen por valores sintéticos.
**Referencias:** `AGENTS.md` §8 (pérdida de realimentación) y §10.9 (errores explícitos); contrato `hal::AnalogInput` de `hal/hardware.hpp`.
**Evidencia:** `tests/test_protection.cpp`, caso `multichannel_acquisition_starts_each_channel_and_rejects_missing`: con cuatro canales únicos, cinco ciclos producen exactamente cinco inicios por canal; al forzar el fallo de inicio del canal 2, el ciclo siguiente no invoca `read(2)` y `motor_temperature_valid=false`, mientras bus y corriente siguen válidos. Resultado: protection **22 casos/347 comprobaciones, 0 fallos**.
**Limitaciones:** el modelo HAL es inicio→lectura diferida de un ciclo; no hay IRQ de fin de conversión, ni DMA, ni validación de sobreescritura en hardware real. No se ejecutó HIL.

## RMC-R18 — Coherencia entre sintonización y ejecución

**Causa:** la simulación de `api/tuning_engine.py` corregía el anti-windup con el factor ZOH `1−exp(−dt/Tt)`, mientras `motion/pi.hpp` usa la corrección explícita `(u_sat−u)·dt/Tt`. Con `dt=1 ms` y `Tt=3,3 ms` la simulación corregía un 13,9 % menos y su trayectoria no reproducía el runtime.
**Corrección:** la simulación usa exactamente la recurrencia del runtime: integrador en unidades de salida, `I += ki·e·dt`, saturación a `[−u_max,u_max]` y, si satura, `I += (u_sat−u)·dt/Tt`. Se retiró la equivalencia ZOH continua, que no corresponde a la ley ejecutada.
**Referencias:** `CT-ASTROM-MURRAY` §10.3 y ecs. (11.16)–(11.18) (anti-windup por back-calculation); fila T02 de `TRACEABILITY.md`.
**Evidencia:** `api/tests/test_engineering_tuning.py::test_simulator_matches_runtime_antwindup_trajectory` compara con una referencia independiente que implementa la recurrencia documentada de `motion/pi.hpp` sobre la misma planta ZOH, con estímulo idéntico (`kp=10`, `ki=5`, `dt=1 ms`, `Tt=3,3 ms`, saturación 1). IAE 0,1593355, SSE 0,1273759 y salida final 0,2511141 coinciden dentro de 10⁻⁹. La corrección ZOH anterior produce un IAE 1,29 % distinto, por lo que la prueba distingue ambas leyes. Resultado: **14 pruebas aprobadas, 0 fallos**.
**Limitaciones:** la referencia es una reimplementación en Python de la ley del runtime, no una ejecución del binario C++; el modelo sigue siendo FOPDT identificado, sin no linealidades, fricción ni cuantización de ADC/PWM. No se ejecutó hardware.

## RMC-R19 — Inyección de pérdida de encoder

**Causa:** `FamilyBench::read_feedback` fijaba `speed_valid = !bench_encoder_loss_` pero mantenía `mechanical_angle_valid` y `electrical_angle_valid` en `true` para todas las familias. La inyección simulaba perder la velocidad, no el encoder, y no ejercitaba la inhibición de reanudación de R05.2.
**Corrección:** una única condición `encoder_valid = !bench_encoder_loss_` gobierna la velocidad y ambos ángulos en DC, PMSM/BLDC, inducción, síncrona, SRM y paso a paso. El modelo sigue calculando su estado interno, pero la realimentación declara inválidos velocidad, ángulo mecánico y ángulo eléctrico; el controlador responde con salida neutra y la supervisión retira la habilitación.
**Referencias:** `AGENTS.md` §8 (pérdida de realimentación); RMC-R05/R05.2; filas C13 y F30 de `TRACEABILITY.md`.
**Evidencia:** `tests/test_control.cpp`, caso `bench_encoder_loss_invalidates_speed_and_angles`, con PMSM, SRM y paso a paso híbrido. Antes de la inyección la velocidad es válida; tras la pérdida, `speed_valid`, `mechanical_angle_valid` y `electrical_angle_valid` son falsos, la actuación queda neutra (0,5 en máquinas de excitación continua, 0 en SRM/paso a paso), el estado abandona `Running`, la escritura se deshabilita y `protection().speed_known=false`. Resultado: control **50 casos/30 489 comprobaciones, 0 fallos**.
**Limitaciones:** el banco conserva internamente el ángulo verdadero para calcular el modelo y reconstruir corrientes de protección; no modela ruido, desalineación ni pérdida intermitente. No se ejecutó hardware ni HIL.

## RMC-R20 — Cálculo RMS efectivo

**Causa:** `FamilyGuard` filtraba `|i|` con un promedio exponencial y lo llamaba `phase_rms`. Para una sinusoide la media absoluta es `2/π·I≈0,637·I`, no `I/√2≈0,707·I` (11 % menor); los umbrales de pérdida y desequilibrio se aplicaban a esa métrica.
**Corrección:** se filtra el cuadrado de la corriente por fase y se extrae la raíz: `s_k ← α·i_k²+(1−α)·s_k`, `I_rms,k=√s_k`. Con muestreo de 1 ms y `α=0,1`, la constante de tiempo es `τ=−1 ms/ln(0,9)=9,49 ms`; la ventana es exponencial y no requiere almacenar muestras. La inicialización es cero (sin evidencia de corriente no se declara RMS) y la confirmación por defecto de 100 ms cubre la convergencia. Una muestra no finita se descarta y conserva el estimador anterior, que nunca se contamina con NaN. `phase_loss_fraction` y `imbalance_fraction` son cocientes entre fases y no requieren recalibración; `minimum_active_current_a` pasa a ser un umbral RMS (11 % más alto que la media absoluta de una sinusoide).
**Referencias:** `TRACEABILITY.md` D02 (`X_rms=√(Σx²Δt/ΣΔt)`, norma L², no desviación estándar); `CONSOLIDATION` §1; `AGENTS.md` §2/§6.1 para la definición interna ya contrastada.
**Evidencia:** `tests/test_control.cpp`, casos `family_guard_true_rms_estimator` y `family_guard_rms_phase_loss_detection`. Sinusoide de 2 A: media del estimador 1,4142 A (error <0,01 %); onda pulsante 2 A al 20 %: 0,8944 A (error <0,01 %); escalón 0→2 A alcanza 2 A ±1 % en 5τ y decae; NaN no altera el estado. Con tres fases equilibradas no hay disparo; al anular la fase A se dispara `PhaseLoss` tras la confirmación. Resultado: control **52 casos/30 501 comprobaciones, 0 fallos**.
**Limitaciones:** la ventana exponencial no es una ventana RMS de duración fija; el ripple instantáneo depende de `α` y de la frecuencia de la señal (la media temporal sí converge al RMS). No se validó con corrientes reales, armónicos ni saturación de sensores.

## RMC-R21 — Contrato del lado de carga

**Causa:** los comentarios declaraban `constant_load_torque` y `external_torque` como “lado motor”, pero `resisting_torque` sumaba ambos y dividía todo por `gear_ratio`. Un par externo aplicado en el eje motor se reflejaba por error; los coeficientes lineal y cuadrático tampoco declaraban su lado de referencia.
**Corrección:** se fija y documenta una convención única: la carga constante, los coeficientes lineal/cuadrático (evaluados a velocidad de carga) y la carga de posición (evaluada a ángulo de carga) están en el eje de carga y se reflejan al motor por `1/r`, con `r=ω_motor/ω_load` (potencia conservada, engranaje ideal); la fricción viscosa/seca y `external_torque` actúan directamente en el eje motor y no se reflejan. El par externo es firmado: positivo se opone al movimiento, negativo lo asiste.
**Referencias:** `ME-LYNCH-PARK` §8.9.1 (inercia y par reflejados por la relación de engranaje); filas F01, F02, F07 y F41 de `TRACEABILITY.md`. R11 no se modifica.
**Evidencia:** `tests/test_motors.cpp`, caso `mechanical_load_side_reference_and_energy_conservation`: con `r=2`, carga de 1,6 N·m en el eje de carga, la componente reflejada es 0,8 N·m y el par externo motor de 0,1 N·m no se divide; total 0,9 N·m. La potencia reflejada coincide (`0,8·10 = 1,6·5 = 8 W`), la reversión conserva la antisimetría y un par externo negativo asiste. Resultado: `test_motors` **150 comprobaciones, 0 fallos**.
**Limitaciones:** engranaje ideal sin pérdidas, holgura ni elasticidad; `external_torque` es constante y no depende de la velocidad. No se ejecutó hardware.

## RMC-R22 — Robustez numérica SVM

**Causa:** `voltage_to_svm` calculaba primero `atan2(beta,alpha)`; con `alpha`/`beta` NaN o infinitos, `angle_rad` quedaba NaN y `limited` no se activaba porque el índice se quedaba en el valor por defecto 0. El consumidor podía recibir un ángulo no finito y la invalidez numérica era indistinguible de una saturación física.
**Corrección:** se validan `alpha`, `beta`, tensión de bus y límite antes de calcular módulo y ángulo; si alguno no es finito, o si `hypot` desborda, se devuelve índice 0, ángulo 0, `limited=true` y el nuevo `valid=false`. El recorte al límite lineal conserva `valid=true`: saturación física y entrada inválida quedan separadas. Los consumidores PMSM y síncrona devuelven un vector neutro con `output.valid=false` y `saturated=false` cuando `!svm.valid`, en lugar de tratarlo como saturación (se preservan R01 y R02).
**Referencias:** `AGENTS.md` §8 (respuesta segura ante fallas) y §10.9 (errores explícitos, sin valores ficticios); `POLICY.md` (trazabilidad de la validación numérica).
**Evidencia:** `tests/test_control.cpp`, caso `svm_rejects_non_finite_inputs_and_separates_saturation`: NaN en `alpha`, `beta`, bus o límite, infinito y desbordamiento de `hypot` producen índice 0, ángulo 0, `limited=true`, `valid=false`; una entrada finita saturada (20 V sobre bus de 24 V) produce `2/√3`, `limited=true`, `valid=true`; una entrada lineal produce `valid=true`, `limited=false`. Resultado: control **53 casos/30 526 comprobaciones, 0 fallos**.
**Limitaciones:** la prueba es unitaria de la conversión y de los consumidores; no se inyectaron NaN en el lazo cerrado completo ni se ejecutó hardware.

## Cierre de la oleada 05

Las ocho etapas se ejecutaron secuencialmente con pruebas focalizadas: control 53 casos/30 526 comprobaciones, motion 97, protection 22/347, motors 150, family-runtime 6/134, integration-link 9/114 y power 190, sin fallos. No se ejecutó `make test` completo ni pruebas de hardware: no se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET. El mando físico, la energización y el perfil de producción permanecen bloqueados. La oleada 06 no se inicia.
