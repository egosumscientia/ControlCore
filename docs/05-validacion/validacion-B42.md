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
