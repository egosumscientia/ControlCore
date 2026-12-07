# Presupuestos de los nueve informes R-ING-01

**Fecha:** 2026-12-06 · **Método:** 10 repeticiones por operación; p95 por rango más cercano; motor B40 y almacén en memoria; entorno local. No sustituye una prueba de producción.

| Informe | Secciones | Tablas | Vista previa p95 (ms) | Generación p95 (ms) | CSV p95 (ms) | PDF p95 (ms) | Presupuesto (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Expediente técnico del proyecto | 2 | 1 | 0.3 | 0.142 | 0.14 | 5.647 | 30000 |
| Memoria de cálculo electromecánico | 1 | 1 | 0.22 | 0.346 | 0.522 | 4.508 | 30000 |
| Selección y comparación de componentes | 1 | 1 | 0.245 | 0.14 | 0.415 | 4.488 | 30000 |
| Caracterización de aplicaciones industriales | 1 | 1 | 0.462 | 0.181 | 0.571 | 6.4 | 30000 |
| Identificación de modelos dinámicos | 1 | 1 | 0.18 | 0.111 | 0.091 | 3.72 | 30000 |
| Sintonización, estabilidad y respuesta de controladores | 1 | 0 | 0.184 | 0.138 | 0.076 | 3.475 | 30000 |
| Validación de secuencias SFC/GRAFCET | 1 | 1 | 0.179 | 0.145 | 0.122 | 4.074 | 30000 |
| Protocolo e informe de puesta en marcha virtual | 1 | 1 | 0.183 | 0.131 | 0.091 | 4.14 | 30000 |
| Informe consolidado de ingeniería | 5 | 3 | 0.366 | 0.457 | 0.624 | 8.108 | 30000 |

Los resultados completos están en `validation/engineering_reports_p95.json`.
La generación incluye el almacenamiento en el historial en memoria; la persistencia PostgreSQL se verifica en `api/tests/test_engineering_postgres.py`.
