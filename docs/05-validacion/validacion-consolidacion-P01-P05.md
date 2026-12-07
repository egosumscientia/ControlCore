# Validación P01–P05 — Resolución de pendientes de la Fase IX

**Fecha:** 2026-12-06 · **Línea base:** `d41f3f9` · **Estado:** validación ejecutada; Fase IX pendiente de aceptación formal; runtime L2 no autorizado

## 1. Alcance validado

- P01: operaciones de ingeniería B41–B46 sin edición de JSON.
- P02: nueve informes individuales R-ING-01 sobre B40, con almacenamiento y exportación.
- P03: multieje acoplado, persistencia y publicación en B39.
- P04: decisión SFC L2 y transferencia desacoplada B45→B18.
- P05: PostgreSQL real aislado, navegador real, pruebas analíticas y presupuestos.

## 2. Comandos y resultados

| Validación | Comando | Resultado |
|---|---|---|
| UI unitaria | `cd ui && npx vitest run` | 12 archivos, 63 pruebas superadas |
| Build UI | `cd ui && npm run build` | `tsc -b` y Vite superados |
| API focalizada | `PYTHONPATH=api .venv/bin/python -m pytest -q api/tests ...` | 89 superadas; 1 fallo no relacionado (`test_body_size_limit`, 422 frente a 413) |
| Informes | `pytest api/tests/test_engineering_reports.py` | 2 superadas |
| Multieje | `pytest api/tests/test_engineering_multiaxis.py` | 6 superadas |
| Secuencias/B18 | `pytest api/tests/test_engineering_sequences.py` | 7 superadas |
| PostgreSQL aislado | `test_engineering_postgres.py` con `CONTROLCORE_PG_URI` temporal | 1 superada: persistencia, reinicio, multieje y nueve informes |
| C++ | `make build/test_integration_link && ./build/test_integration_link` | 7 casos, 110 comprobaciones, 0 fallos |
| Navegador real | Playwright `engineering-flow.spec.ts` sobre Vite/API/PostgreSQL aislado | 1 superada: flujo completo, sin `textarea`, nueve informes, multieje y B39 |
| p95 | `validation/benchmark_phase_ix.py` | Presupuestos medidos por debajo del límite; multieje 626,676 ms / 60.000 ms |

El fallo `test_body_size_limit` (422 en lugar de 413) no está relacionado con los cambios P01–P05 y no se corrigió por quedar fuera del alcance autorizado; se registra como desviación abierta.

## 3. Evidencia P01 — interfaz sin JSON operativo

- `EngineeringWorkspace` edita proyecto, alcance, instalaciones, equipos, ejes, escenarios, documentos, permisos y trazabilidad con formularios y tablas.
- `SizingPanel` incluye ciclo de trabajo editable, límites, ambiente y selección/duplicado de estudios.
- `ApplicationPanel` genera campos dinámicos por tipo, envolvente, vínculo B7/B9 y multieje.
- `TuningPanel` usa tabla de muestras y CSV técnico opcional, no JSON.
- `SequencePanel` incluye etapas, acciones, interfaz, condiciones, temporizadores y editor SVG.
- `CommissioningPanel` incluye protocolo, precondiciones, casos, expectativas, abortos, evidencia, comandos y fallas.
- Playwright verifica `workspace.locator("textarea")` con 0 elementos y recorre las operaciones funcionales.

## 4. Evidencia P02 — nueve informes individuales

- `report_engine.py` expone `ENGINEERING_REPORT_TYPES` y `build_engineering_report`.
- `engineering_service.py` ofrece vista previa, generación, listado, recuperación y exportación por informe.
- `api/tests/test_engineering_reports.py` verifica los nueve tipos, identidad única, validación B40, almacenamiento, recuperación y CSV/PDF; las 16 familias previas permanecen.
- Playwright selecciona y genera los nueve informes desde la UI y descarga CSV.

## 5. Evidencia P03 — multieje

- `simulate_multiaxis_core` aplica gearing por ratio/desfase, relaciones cinemáticas, acoplamiento flexible, perturbación y fallas.
- Los resultados incluyen referencias analíticas, error de relación, error de seguimiento, saturación y hash determinista.
- `test_engineering_multiaxis.py` verifica sincronización, determinismo, propagación de perturbaciones, desfase, límite, falla y persistencia.
- Playwright simula multieje y publica tramas en B39; la Estación 2D muestra el mensaje de publicación.

## 6. Evidencia P04 — SFC/B18

- `decision-B45-002-runtime-sfc-b18.md` documenta causa, garantías, alternativas, interfaces, orden, memoria, tiempo y criterios propuestos.
- El puente B45→B18 registra eventos y alarmas, conserva B18 como propietario del ciclo de vida y resuelve al detener.
- `test_sequence_events_and_alarms_are_transferred_to_b18` verifica evento, alarma, correlación, reconocimiento y resolución.
- C05.2/C05.3 permanecen bloqueados; no se modifica el ciclo crítico.

## 7. Presupuestos

Resultados completos en `validation/phase_ix_p95.json` y `docs/05-validacion/presupuestos-fase-IX.md`. La operación nueva de multieje acoplado queda muy por debajo de su presupuesto. No se midió un presupuesto específico de generación de los nueve informes; se reutiliza el presupuesto B40 de informe.

## 8. Límites y declaraciones

- Fase IX **no aceptada formalmente**.
- REQ-B45-006 sigue parcial; C05.2/C05.3 bloqueados.
- No se declara PL/SIL, conformidad normativa, aptitud industrial ni validación física.
- No se realizaron actividades físicas, compras, energización ni programación de hardware.
- Los repositorios fuente y la procedencia se preservan; no se añadieron dependencias cruzadas.
