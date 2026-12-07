# Presupuestos de rendimiento Fase IX — p95

**Fecha:** 2026-12-06 · **Método:** 5–100 repeticiones por operación, percentil 95 por rango más cercano; entorno local; no sustituye una prueba de producción.

| Operación | Repeticiones | p50 (ms) | p95 (ms) | Máximo (ms) | Presupuesto (ms) |
|---|---:|---:|---:|---:|---:|
| B41 abrir proyecto 1.000 equipos | 30 | 30.243 | 48.042 | 59.602 | 500 |
| B41 guardar revisión 100 equipos | 20 | 3.18 | 3.326 | 3.409 | 1000 |
| B41 bundle 50 MB | 5 | 157.609 | 164.757 | 164.757 | 10000 |
| B42 10.000 puntos de ciclo | 20 | 48.07 | 86.425 | 88.748 | 2000 |
| B43 validación de aplicación | 100 | 0.17 | 0.186 | 0.219 | 100 |
| B43 10.000 pasos | 20 | 47.961 | 52.236 | 53.932 | 1000 |
| B44 identificación 10.000 muestras | 10 | 22.307 | 59.668 | 59.668 | 30000 |
| B44 ajuste 100 iteraciones | 20 | 44.121 | 44.974 | 47.289 | 5000 |
| B45 compilación 500/1.000 | 10 | 13.104 | 13.532 | 13.532 | 2000 |
| B45 1.000 scans | 20 | 111.745 | 114.895 | 115.053 | 1000 |
| B46 100 casos virtuales | 5 | 95.033 | 99.401 | 99.401 | 600000 |
| B46 informe B40 | 10 | 0.062 | 0.287 | 0.287 | 30000 |

Los resultados completos están en `validation/phase_ix_p95.json`. Las mediciones usan dobles en memoria; la persistencia PostgreSQL se verifica en `api/tests/test_engineering_postgres.py`.
