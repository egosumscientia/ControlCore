# Validación B46 — Puesta en marcha virtual

**Fecha:** 2026-12-06 · **Estado:** B46.1 completado técnicamente; B46.2–B46.4 en ejecución

## B46.1 — Protocolos, catálogo de casos, precondiciones y roles

**Implementación:** `api/commissioning_engine.py`, contrato `controlcore.commissioning/1`, servicio y rutas `/api/v1/engineering/commissioning`.

- Protocolo con objetivo, alcance, roles, modo `virtual` y seguridad `sin_energizacion`; cualquier modo físico se rechaza con `COMMISSIONING_PHYSICAL_UNAUTHORIZED`.
- Precondiciones verificables de proyecto o de artefacto aprobado.
- Casos con escenario versionado, expectativa, unidad, tolerancia, condiciones de aborto y evidencia mínima.
- Simulación declarada de primer orden; fallas solo dentro del modelo virtual.
- Modo aprobado, borrador y transiciones; el protocolo aprobado es inmutable.

**Pruebas:** `api/tests/test_engineering_commissioning.py` — 1 prueba superada (estructura, rechazo físico, tolerancia ausente y evidencia ausente).

**Límites:** sin PostgreSQL real; sin UI; sin actividades físicas; sin aceptación industrial.

## B46.2 — Ejecución automatizada, evidencia y resultados

- Ejecución virtual determinista con semilla y dominio de reloj `simulated`.
- Resultados por caso con valor observado, esperado, desviación, referencia de evidencia y estado.
- Evidencia de traza canónica con SHA-256, tamaño y número de muestras; almacenada de forma inmutable.
- Las mismas entradas y semilla producen el mismo hash de evidencia.
- Una precondición no cumplida deja el caso en `not_run` y el veredicto en `inconclusive`; no se convierte en `pass`.

**Pruebas:** 2 pruebas nuevas (3 acumuladas) — ejecución conforme, evidencia reproducible, historial de ejecuciones y precondición fallida.

**Límites:** la ejecución usa un doble de prueba de primer orden, no B7/B9; sin PostgreSQL real; sin UI.

## B46.3 — Inyección de fallas, tolerancias, veredicto y cobertura

- Inyección virtual de pérdida de sensor, pérdida de actuador y sesgo de salida, solo en el doble de simulación.
- Comparación cuantitativa contra tolerancia; desviación calculada, no estimada.
- `pass` exige evidencia y tolerancia; `fail` conserva desviación; una condición de aborto produce `inconclusive`.
- Cobertura por total, ejecutados, conformes y fallidos; un caso no ejecutado no se cuenta como conforme.
- Un protocolo con fallas no se convierte en aceptación industrial.

**Pruebas:** 2 pruebas nuevas (5 acumuladas) — pérdida de sensor con veredicto `fail`, aborto por sesgo con `inconclusive` y cobertura; 100 casos virtuales en 0,19 s (límite ≤ 10 min).

**Límites:** fallas simuladas, no físicas; sin PostgreSQL real; sin UI.

## B46.4 — Informe B40, trazabilidad y validación integral de la Fase IX

- Informe canónico `controlcore.report/1` generado desde la ejecución, con familias, métricas, cobertura, procedencia y limitaciones; almacenado por el motor B40.
- Trazabilidad del protocolo a casos, ejecuciones, evidencia y último veredicto.
- Recorrido integrado proyecto → dimensionamiento → aplicación → sintonización → secuencia → puesta en marcha → informe, en una sola prueba.
- PostgreSQL 18.7 real aislado: revisiones, cabeza, auditoría encadenada, artefactos compilados, ejecuciones, evidencias e informe; aplicación y reversión de sintonización por B17 real.
- UI de puesta en marcha integrada en «Ingeniería».

**Pruebas:** 2 pruebas nuevas (6 acumuladas) — informe B40 validado y ejecución rápida; 1 prueba integrada de extremo a extremo; 1 prueba PostgreSQL real. Total Fase IX: 39 pruebas de API/dominio y 1 prueba de componente UI.

**Presupuestos:** B41 bundle 50 MB 0,16 s; B42 10.000 puntos 0,045 s; B43 validación <100 ms y 10.000 pasos <1 s; B44 identificación de 10.000 muestras 0,024 s y ajuste de 26 iteraciones 0,105 s; B45 compilación 500/1.000 0,03 s y scan <1 ms; B46 100 casos 0,19 s e informe <30 s.

**Límites:** resultados virtuales; sin validación física; sin declaración de PL/SIL, conformidad normativa ni aptitud industrial. **B46 y la Fase IX quedan completados técnicamente, pendientes de aceptación formal.**

**Actualización IV-C (2026-12-07) — F11:** la muestra inicial se toma en `t=0` antes de integrar; la respuesta sintética usa la solución exponencial exacta por tramo; el horizonte termina exactamente en `duration_ms`, con paso final parcial si no es múltiplo, y no se avanza después de la última muestra. Un aborto detiene la ejecución antes del siguiente avance y sella causa, instante y estado final. La unidad esperada se coteja con la magnitud (`rpm`, `A`, `rad`, `V`, `degC`) y la regla de decisión se declara explícitamente. Pruebas `test_commissioning_abort_is_immediate_and_sealed`, `test_commissioning_initial_sample_horizon_and_analytic_response` y `test_commissioning_rejects_incompatible_expected_unit`. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-c`.
