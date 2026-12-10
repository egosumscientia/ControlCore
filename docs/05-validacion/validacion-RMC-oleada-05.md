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
