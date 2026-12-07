# Presupuestos de rendimiento Fase IX — p95

**Fecha:** 2026-12-06 · **Método:** 5–100 repeticiones por operación, percentil 95 por rango más cercano; entorno local; no sustituye una prueba de producción.

| Operación | Repeticiones | p50 (ms) | p95 (ms) | Máximo (ms) | Presupuesto (ms) |
|---|---:|---:|---:|---:|---:|
| B41 abrir proyecto 1.000 equipos | 30 | 30.523 | 48.282 | 55.817 | 500 |
| B41 guardar revisión 100 equipos | 20 | 3.182 | 3.286 | 3.354 | 1000 |
| B41 bundle 50 MB | 5 | 151.242 | 172.803 | 172.803 | 10000 |
| B42 10.000 puntos de ciclo | 20 | 45.726 | 78.283 | 81.347 | 2000 |
| B43 validación de aplicación | 100 | 0.169 | 0.191 | 0.271 | 100 |
| B43 10.000 pasos | 20 | 49.199 | 50.708 | 51.066 | 1000 |
| B43 multieje 500 ms acoplado | 10 | 604.257 | 626.676 | 626.676 | 60000 |
| B44 identificación 10.000 muestras | 10 | 18.601 | 52.415 | 52.415 | 30000 |
| B44 ajuste 100 iteraciones | 20 | 44.04 | 46.736 | 46.849 | 5000 |
| B45 compilación 500/1.000 | 10 | 13.159 | 13.555 | 13.555 | 2000 |
| B45 1.000 scans | 20 | 111.532 | 117.235 | 118.284 | 1000 |
| B46 100 casos virtuales | 5 | 93.722 | 96.46 | 96.46 | 600000 |
| B46 informe B40 | 10 | 0.065 | 0.308 | 0.308 | 30000 |

Los resultados completos están en `validation/phase_ix_p95.json`. Las mediciones usan dobles en memoria; la persistencia PostgreSQL se verifica en `api/tests/test_engineering_postgres.py`.

## Runtime SFC L2 (R04)

Entorno local macOS ARM64, `-O2`, una hebra; no es WCET ni garantía industrial.

| Operación | Iteraciones | p50 (µs) | p95 (µs) | p99 (µs) | Máximo (µs) | Presupuesto p99 |
|---|---:|---:|---:|---:|---:|---:|
| Scan SFC 512/512 | 1.000.000 | 0,834 | 0,959 | 1,208 | 63,208 | 50 µs |
| Ciclo L2 completo con SFC | 1.000.000 | 1,042 | 1,375 | 41,458 | 88,708 | 1.000 µs |
| Ciclo L2 completo sin SFC | 1.000.000 | 0,208 | 0,292 | 40,583 | 139,334 | 1.000 µs |

Asignaciones durante el scan SFC: 0. Memoria: `sizeof(SfcRuntime) = 563.240 B`. Detalle y limitaciones en `validacion-C05.3-runtime-L2.md`.
