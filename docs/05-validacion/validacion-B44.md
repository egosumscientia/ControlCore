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
