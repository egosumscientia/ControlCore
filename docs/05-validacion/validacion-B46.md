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
