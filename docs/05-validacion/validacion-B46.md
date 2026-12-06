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
