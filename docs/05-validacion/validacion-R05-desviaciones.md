# Validación R05 — Desviaciones pendientes

**Fecha:** 2026-12-06 · **Línea base:** `9456bd8` · **Estado:** desviaciones diagnosticadas; sin ampliación de alcance

## 1. `test_body_size_limit` (422 frente a 413)

**Causa demostrada:** el middleware aplica el límite contractual de 80 MB (`max_body_bytes = 80_000_000`), necesario para bundles B41 de hasta 50 MB. La prueba enviaba 1.000.001 bytes, por debajo del límite; la petición llegaba al modelo de login y fallaba con 422 por JSON inválido. El 413 esperado solo se produce si la longitud declarada supera el límite.

**Corrección mínima:** la prueba declara `Content-Length: 80000001` con un cuerpo mínimo y verifica 413/`BODY_TOO_LARGE`. No se modificó el contrato ni el límite de producción. `api/tests/test_api.py` — 13 pruebas superadas.

## 2. Alternativa maxon B22

- Procedencia y especificaciones verificadas contra la ficha pública 397172 el 2026-12-06.
- Datos concordantes: 24 V, 3,21 A, 4.860 rpm, 128 mN·m, 36,9 mN·m/A, 181 g·cm², 70 W.
- Límites publicados: 10.000 rpm, −40…+100 °C, bobina +125 °C.
- **Hallazgo relevante:** la página marca el producto como **NRND** (no recomendado para nuevos proyectos).
- Criterios de incorporación registrados; aceptación formal **pendiente** y no recomendada por ciclo de vida.
- Detalle: `docs/05-validacion/verificacion-alternativa-maxon-B22.md`.
- La selección B22 aprobada no cambia.

## 3. Medición individual de los nueve informes R-ING-01

`validation/measure_engineering_reports.py` mide, para cada tipo, vista previa, generación con almacenamiento, CSV y PDF; 10 repeticiones, p95.

| Informe | Vista previa p95 (ms) | Generación p95 (ms) | CSV p95 (ms) | PDF p95 (ms) |
|---|---:|---:|---:|---:|
| Expediente técnico | 0,300 | 0,142 | 0,140 | 5,647 |
| Memoria electromecánica | 0,220 | 0,346 | 0,522 | 4,508 |
| Selección de componentes | 0,245 | 0,140 | 0,415 | 4,488 |
| Caracterización de aplicaciones | 0,462 | 0,181 | 0,571 | 6,400 |
| Modelos dinámicos | 0,180 | 0,111 | 0,091 | 3,720 |
| Sintonización y estabilidad | 0,184 | 0,138 | 0,076 | 3,475 |
| Secuencias SFC/GRAFCET | 0,179 | 0,145 | 0,122 | 4,074 |
| Puesta en marcha virtual | 0,183 | 0,131 | 0,091 | 4,140 |
| Consolidado | 0,366 | 0,457 | 0,624 | 8,108 |

Todos por debajo del presupuesto B40 de 30.000 ms. Resultados completos en `validation/engineering_reports_p95.json` y `docs/05-validacion/presupuestos-informes-ingenieria.md`.

## 4. Operación gráfica L2 sin JSON

Playwright real, sobre API + PostgreSQL aislado, recorre creación, compilación, ejecución L2, avance, supervisión, detención e historial de ejecuciones. El flujo exige cero `textarea` en el espacio de ingeniería. Sin edición de JSON obligatoria.

## 5. Límites

- Medición en memoria y entorno local; no sustituye producción.
- La alternativa maxon no se aprueba.
- No se modificaron presupuestos ni criterios retroactivamente.
