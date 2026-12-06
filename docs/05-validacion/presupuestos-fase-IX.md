# Presupuestos de rendimiento Fase IX — p95

**Fecha:** 2026-12-06 · **Método:** 5–100 repeticiones por operación, percentil 95 por rango más cercano; entorno local; no sustituye una prueba de producción.

| Operación | Repeticiones | p50 (ms) | p95 (ms) | Máximo (ms) | Presupuesto (ms) |
|---|---:|---:|---:|---:|---:|
| B41 abrir proyecto 1.000 equipos | 30 | 30.24 | 53.376 | 54.321 | 500 |
| B41 guardar revisión 100 equipos | 20 | 3.173 | 3.329 | 3.726 | 1000 |
| B41 bundle 50 MB | 5 | 148.866 | 159.879 | 159.879 | 10000 |
| B42 10.000 puntos de ciclo | 20 | 44.717 | 76.164 | 111.951 | 2000 |
| B43 validación de aplicación | 100 | 0.169 | 0.183 | 0.205 | 100 |
| B43 10.000 pasos | 20 | 47.59 | 48.355 | 51.527 | 1000 |
| B44 identificación 10.000 muestras | 10 | 19.469 | 52.81 | 52.81 | 30000 |
| B44 ajuste 100 iteraciones | 20 | 44.123 | 45.518 | 47.621 | 5000 |
| B45 compilación 500/1.000 | 10 | 13.191 | 14.199 | 14.199 | 2000 |
| B45 1.000 scans | 20 | 111.474 | 114.516 | 115.663 | 1000 |
| B46 100 casos virtuales | 5 | 92.602 | 93.298 | 93.298 | 600000 |
| B46 informe B40 | 10 | 0.057 | 0.268 | 0.268 | 30000 |

Los resultados completos están en `validation/phase_ix_p95.json`. Las mediciones usan dobles en memoria; la persistencia PostgreSQL se verifica en `api/tests/test_engineering_postgres.py`.
