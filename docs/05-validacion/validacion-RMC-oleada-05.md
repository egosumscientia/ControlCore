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
