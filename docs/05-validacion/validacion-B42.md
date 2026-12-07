# Validación B42 — Dimensionamiento

**Fecha:** 2026-12-06 · **Estado:** B42.1 completado técnicamente; B42.2–B42.4 en ejecución

## B42.1 — Fundamentos y cálculo electromecánico

**Implementación:** `api/sizing_engine.py`, `controlcore.sizing/1`, servicio y rutas `/api/v1/engineering/sizing`.

- Entradas con valor decimal, unidad, clase, fuente y validez; rechazo de unidad vacía o fuente ausente.
- Fórmulas versionadas `controlcore.sizing.formula/*@1`: inercia reflejada, aceleración, par de aceleración, par de carga, par total, potencia y pérdida de transmisión.
- Transmisión con relación positiva y eficiencia en `(0,1]`; ciclo con segmentos positivos.
- Cálculos con `data_class=calculado`, unidad y validez; resultados conservan trazabilidad a entradas.
- Vínculo obligatorio al proyecto, instalación y equipo existentes.

**Pruebas:** `api/tests/test_engineering_sizing.py` — referencia numérica de par, potencia e inercia; rechazo de unidad; creación y duplicado; aprobación y sensibilidad (3 pruebas, algunas cubren etapas posteriores).

**Presupuesto:** 10.000 puntos de ciclo calculados en 0,045 s (límite ≤ 2 s); punto de operación muy por debajo de 50 ms en la misma medición local. No se declara un p95 estadístico.

**Límites:** sin PostgreSQL real; sin UI; resultados calculados, no medidos; sin aptitud física.

## B42.2 — Frenado, régimen térmico y ciclo de trabajo

- Energía de frenado `½·J_ref·(ω₁²−ω₂²)` y tiempo `J_ref·Δω/T_freno`.
- Par eficaz `T_rms = √(ΣTₖ²·tₖ/Σtₖ)` con conversión por relación y eficiencia.
- Pérdida y elevación térmica de primer orden declarada (`P_pérdida·R_th·(1−e^(−t/τ))`).
- Límites declarados de velocidad, par, potencia y temperatura ambiente; fuera de dominio se conserva el resultado marcado y la selección pasa a `no_cumple`.

**Pruebas:** 1 prueba nueva (4 acumuladas) — valores de referencia de frenado 5,2 J / 0,26 s, `T_rms` 0,063169 N·m, elevación térmica positiva y rechazo de selección fuera de dominio.

**Límites:** modelo térmico de primer orden declarado; no es un modelo térmico validado ni una medición.

**Actualización IV-B (2026-12-07):** pérdida de transmisión por sentido de flujo; límite de velocidad por magnitud; frenado por energía cinética con cruce por cero condicional; pérdida de cobre en retención por familia declarada (dc/bldc/pmsm) y RC por tramos con régimen periódico. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-b`.

## B42.3 — Selección, márgenes, alternativas y comparación

- Selección declarada desde B22 con comprobaciones de par, `T_rms`, velocidad, potencia y corriente; el par requerido se convierte con `Kt` declarado.
- Margen calculado en cada comprobación; cualquier `no_cumple` impide declarar la selección como válida.
- Alternativas evaluadas solo si el catálogo declara candidatos compatibles; el catálogo B22 actual no declara un segundo motor completo, por lo que la lista queda vacía y no se inventan componentes.
- Comparación de estudios con diferencias numéricas y declaración de si las entradas son idénticas.

**Pruebas:** 1 prueba nueva (5 acumuladas) — comprobaciones, márgenes, ausencia justificada de alternativas, `no_cumple` y comparación.

## B42.4 — Sensibilidad, incertidumbre, dominio y validación B42

- Sensibilidad local por diferencias finitas centradas sobre entradas declaradas.
- Propagación de incertidumbre declarada por suma cuadrática para par y potencia.
- Repetibilidad bit a bit del cálculo con las mismas entradas y versión de método.
- Dominio explícito; un resultado fuera de dominio no se usa para selección.
- UI de dimensionamiento integrada en la pestaña «Ingeniería», con cálculo previo, guardado, tabla de resultados, comprobaciones, alternativas y sensibilidad.

**Pruebas:** 1 prueba nueva de API (6 acumuladas), prueba de componente/build y comparación de referencia. Sensibilidad y repetibilidad verificadas.

**Límites:** incertidumbre solo cuando se declara; sin PostgreSQL real; sin UI de edición de equipos; sin actividades físicas. B42 queda completado técnicamente y pendiente de aceptación formal.


**Actualización IV-B.1 (2026-12-07):** cobertura de pérdida en retención para inducción, síncrona, paso a paso y SRM con parámetros electromagnéticos declarados; se distingue reposo desenergizado, retención energizada y operación bajo carga. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-b1`.

**Actualización IV-C (2026-12-07) — F08:** el Jacobiano cubre las nueve entradas físicas frente a par, potencia, pérdida de transmisión y velocidad. Las perturbaciones se evalúan sin cuantización de presentación; la incertidumbre distingue nula, desconocida, parcial, completa e inválida, y admite correlaciones declaradas. Caso `[0,1]` con `u=0,01` en par estático y fricción, `ρ=1`: incertidumbre combinada de par `0,0111111 N·m` (RSS independiente `0,0078567`). Derivadas contrastadas con el Jacobiano analítico; error <0,2 %. Pruebas `test_sensitivity_complete_jacobian_convergence_and_uncertainty_status` y `test_sensitivity_unknown_is_indeterminate_not_zero`. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-c`.