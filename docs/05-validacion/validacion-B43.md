# Validación B43 — Aplicaciones industriales

**Fecha:** 2026-12-06 · **Estado:** B43.1 completado técnicamente; B43.2–B43.4 en ejecución

## B43.1 — Catálogo, contratos y leyes de carga

**Implementación:** `api/application_engine.py`, contrato `controlcore.application/1`, servicio y rutas `/api/v1/engineering/applications`.

- Ocho tipos aprobados con esquema propio y unidades obligatorias: transportador, bomba, ventilador, compresor, elevación, posicionamiento, bobinado y multieje.
- Cada parámetro exige valor decimal, unidad, clase y fuente; un parámetro ausente impide validar.
- Ley de carga determinista por tipo, con referencia de fórmula y rango de velocidad.
- Vínculo de simulación con modelo, escenario, semilla y dominio de reloj; un escenario simulado sin semilla se rechaza.
- Envolvente declarada que no sustituye B15/B22; vínculo obligatorio a proyecto, instalación y equipo existentes.
- Tipos no aprobados y parámetros inválidos se rechazan con códigos propios.

**Pruebas:** `api/tests/test_engineering_applications.py` — 2 pruebas superadas (contrato, catálogo, tipo no admitido, parámetro ausente, semilla ausente).

**Límites:** sin PostgreSQL real; sin UI; modelos declarativos, no medidos; sin aptitud física.
