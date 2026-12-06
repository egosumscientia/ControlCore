# Matriz de cumplimiento — Fase IX (B41.1–B46.4)

**Fecha:** 2026-12-06 · **Estado:** Fase IX completada técnicamente; pendiente de aceptación formal

Los 72 requisitos derivados se verifican con pruebas focalizadas por bloque. La evidencia detallada está en `validacion-B41.md` a `validacion-B46.md`, en las pruebas de `api/tests/test_engineering_*.py` y en la validación integrada `test_engineering_integration.py`. PostgreSQL real aislado se verificó con `test_engineering_postgres.py`.

| Requisito | Estado | Evidencia |
|---|---|---|
| REQ-B41-001 | Cubierto | B41.1; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-002 | Cubierto | B41.1; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-003 | Cubierto | B41.1/B41.2; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-004 | Cubierto | B41.2; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-005 | Cubierto | B41.2; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-006 | Cubierto | B41.3; `docs/05-validacion/validacion-B41.md`; Metadatos y hash; el contenido documental no se almacena en B41. |
| REQ-B41-007 | Cubierto | B41.3; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-008 | Cubierto | B41.3; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-009 | Cubierto | B41.3; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-010 | Cubierto | B41.4; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-011 | Cubierto | Todas; `docs/05-validacion/validacion-B41.md` |
| REQ-B41-012 | Cubierto | B41.4; `docs/05-validacion/validacion-B41.md` |
| REQ-B42-001 | Cubierto | B42.1; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-002 | Cubierto | B42.1; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-003 | Cubierto | B42.1; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-004 | Cubierto | B42.2; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-005 | Cubierto | B42.2; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-006 | Cubierto | B42.3; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-007 | Cubierto | B42.3; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-008 | Cubierto | B42.1–B42.3; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-009 | Cubierto | B42.4; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-010 | Cubierto | B42.1–B42.4; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-011 | Cubierto | Todas; `docs/05-validacion/validacion-B42.md` |
| REQ-B42-012 | Cubierto | B42.4; `docs/05-validacion/validacion-B42.md`; El estudio canónico conserva entradas, fórmulas y selección B22. |
| REQ-B43-001 | Cubierto | B43.1; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-002 | Cubierto | B43.1; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-003 | Cubierto | B43.1; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-004 | Cubierto | B43.2; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-005 | Cubierto | B43.2; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-006 | Cubierto | B43.3; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-007 | Cubierto | B43.3; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-008 | Cubierto | B43.3/B43.4; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-009 | Cubierto | B43.4; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-010 | Cubierto | B43.1–B43.4; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-011 | Cubierto | B43.4; `docs/05-validacion/validacion-B43.md` |
| REQ-B43-012 | Cubierto | B43.4; `docs/05-validacion/validacion-B43.md` |
| REQ-B44-001 | Cubierto | B44.1; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-002 | Cubierto | B44.1; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-003 | Cubierto | B44.1; `docs/05-validacion/validacion-B44.md`; Límites de seguridad declarados y obligatorios; no sustituyen B15. |
| REQ-B44-004 | Cubierto | B44.1; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-005 | Cubierto | B44.1; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-006 | Cubierto | B44.2; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-007 | Cubierto | B44.3; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-008 | Cubierto | B44.3; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-009 | Cubierto | B44.2/B44.3; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-010 | Cubierto | B44.4; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-011 | Cubierto | B44.4; `docs/05-validacion/validacion-B44.md` |
| REQ-B44-012 | Cubierto | B44.4; `docs/05-validacion/validacion-B44.md` |
| REQ-B45-001 | Cubierto | B45.1; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-002 | Cubierto | B45.1; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-003 | Cubierto | B45.1; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-004 | Cubierto | B45.2; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-005 | Cubierto | B45.2; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-006 | Cubierto | B45.3; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-007 | Cubierto | B45.3; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-008 | Cubierto | B45.3; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-009 | Cubierto | B45.4; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-010 | Cubierto | B45.3/B45.4; `docs/05-validacion/validacion-B45.md`; Estado, transiciones y watchdog; alarmas de seguridad devueltas por el runtime. |
| REQ-B45-011 | Cubierto | B45.2; `docs/05-validacion/validacion-B45.md` |
| REQ-B45-012 | Cubierto | B45.4; `docs/05-validacion/validacion-B45.md` |
| REQ-B46-001 | Cubierto | B46.1; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-002 | Cubierto | B46.1; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-003 | Cubierto | B46.2; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-004 | Cubierto | B46.2; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-005 | Cubierto | B46.3; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-006 | Cubierto | B46.3; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-007 | Cubierto | B46.2; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-008 | Cubierto | B46.2; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-009 | Cubierto | B46.3; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-010 | Cubierto | B46.4; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-011 | Cubierto | B46.1–B46.4; `docs/05-validacion/validacion-B46.md` |
| REQ-B46-012 | Cubierto | B46.4; `docs/05-validacion/validacion-B46.md` |
