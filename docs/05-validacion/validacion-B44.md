# Validación B44 — Sintonización automática

**Fecha:** 2026-12-06 · **Estado:** B44.1 completado técnicamente; B44.2–B44.4 en ejecución

## B44.1 — Identificación de modelos, experimentos y límites

**Implementación:** `api/tuning_engine.py`, contrato `controlcore.tuning/1`, servicio y rutas `/api/v1/engineering/tuning`.

- Identificación ARX de primer orden por mínimos cuadrados sobre muestras declaradas; recupera ganancia y constante de tiempo, residual RMSE y validez limitada a la región excitada.
- Modos `offline`, `virtual_bench` y `commissioning`; `production` rechazado con `TUNING_UNSAFE_MODE`.
- Experimento con amplitud, duración, período, semilla y límites de velocidad, corriente y temperatura obligatorios.
- Modelo con unidad, fuente, estructura, orden y dominio; la identificación no se presenta como modelo físico validado.
- Estudio vinculado a proyecto, instalación y equipo existentes.

**Pruebas:** `api/tests/test_engineering_tuning.py` — 2 pruebas superadas: recuperación de K≈2 y τ≈0,5 s; rechazo de producción y de experimento sin límites.

**Límites:** sin PostgreSQL real; sin UI; identificación limitada a la excitación declarada; sin actividades físicas.

## B44.2 — Ajuste determinista PI/PID

- Inicialización IMC y búsqueda coordinada acotada; máximo 100 iteraciones, tolerancia declarada y parada por ausencia de mejora.
- Restricciones de ganancia, actuador, sobreimpulso y asentamiento; una violación impide publicar la propuesta (`TUNING_UNSTABLE`).
- Estructura PI/PID; para el modelo de primer orden el término derivativo se mantiene en cero y se declara.
- Resultados con `kp`, `ki`, `kd`, unidad, clase calculada y número de iteraciones.
- Repetibilidad bit a bit del resultado con las mismas entradas y versión de método.

**Pruebas:** 1 prueba nueva (3 acumuladas) — convergencia, restricciones, margen de fase ≥30°, repetibilidad y duplicado.
**Presupuesto:** ajuste con 26 iteraciones en 0,105 s (límite 100 iteraciones ≤ 5 s, medición local).

**Límites:** el PID no se aplica al núcleo; solo se propone. Sin PostgreSQL real; sin UI.

## B44.3 — Estabilidad, transitorios y perturbaciones

- Margen de fase por barrido frecuencial y margen de ganancia cuando existe cruce de −180°; se declara cuando no existe, sin inventar un valor.
- Sobreimpulso, asentamiento y tiempo de subida calculados sobre respuesta al escalón.
- Rechazo a perturbación con pico de desviación y tiempo de recuperación.
- Rechazo de propuestas con margen de fase insuficiente o restricciones transitorias inalcanzables.

**Pruebas:** 2 pruebas nuevas (5 acumuladas) — margen 30–180°, métricas transitorias, perturbación y rechazo de restricciones inalcanzables.

**Límites:** márgenes calculados sobre el modelo identificado; no son una garantía de estabilidad física ni una certificación.
