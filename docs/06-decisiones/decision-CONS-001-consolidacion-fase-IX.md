# DEC-CONS-001 — Consolidación C01–C09

**Fecha:** 2026-12-06 · **Línea base:** `88a103d` · **Estado:** consolidación parcial; C05.2/C05.3 y C06 bloqueados; Fase IX pendiente de aceptación formal

## 1. Resultados

| Etapa | Resultado | Evidencia |
|---|---|---|
| C01 | Alternativa maxon EC 45 flat verificada y comparada; no se inventaron parámetros; aprobación B22 pendiente | `api/engineering_contract.py`; `docs/04-modulos/bom-B22/alternativas-ingenieria.csv`; `api/tests/test_engineering_sizing.py` |
| C02 | Grupo multiaje C++ real expuesto y ejecutado con ratios, seguimiento y fallas; parcial por visualización B39 y validación analítica ampliada | `include/controlcore/api/multi_axis_runtime.hpp`; `api/tests/test_engineering_applications.py` |
| C03 | Ocho aplicaciones ejecutan sobre `controlcore_core` | `api/application_engine.py`; prueba de ocho tipos |
| C04 | Experimento B44 limitado por envolvente B43 y referencia B15 | `api/engineering_service.py`; prueba dedicada |
| C05.1 | Arquitectura L2 formalizada | `docs/02-arquitectura/runtime-sfc-L2-C05.md` |
| C05.2/C05.3 | Bloqueados: requieren modificar el ciclo L2, parser/bytecode C++ y garantías de memoria/tiempo | DEC-AUD-001 |
| C06 | Bloqueado: no existe API B18 para inyectar eventos desde el runtime sin modificar el núcleo | — |
| C07 | Familia `R-ING-01`, nueve secciones, CSV/PDF sobre B40 | `api/report_contract.py`; `api/engineering_service.py`; prueba de exportación |
| C08 | Formularios y acciones integradas; permanecen editores JSON avanzados | UI y E2E |
| C09 | 69/72 requisitos; tres parciales y dos bloqueos | `docs/05-validacion/matriz-cumplimiento-fase-IX.md` |

## 2. Requisitos parciales

- **REQ-B43-008:** acoplamiento multiaje ejecutado; falta visualización B39 y validación analítica de seguimiento.
- **REQ-B45-006:** runtime SFC sigue en L3 virtual; C05.2 bloqueado.
- **REQ-B45-010:** eventos B18 no integrados; C06 bloqueado.

## 3. Decisiones que requieren al responsable

1. Autorizar la modificación del ciclo L2/B15/B16 para C05.2, con análisis de impacto y presupuesto temporal.
2. Autorizar una API de eventos B18 o la modificación del núcleo para C06.
3. Aprobar la alternativa maxon en una revisión formal de B22.
4. Definir el alcance de visualización B39 para multiaje.

## 4. Cierre

No se declara 72/72 ni aceptación formal. Se preservan las aceptaciones anteriores, no se realizaron actividades físicas y los repositorios fuente permanecen intactos.

## 5. Addendum — Resolución P01–P05 (2026-12-06)

| Etapa | Resultado actualizado | Evidencia |
|---|---|---|
| C02 | Completado técnicamente: multieje acoplado, relaciones, perturbaciones, fallas, persistencia y visualización B39 | `api/tests/test_engineering_multiaxis.py`; `tests/test_integration_link.cpp`; E2E |
| C06 | Completado técnicamente: puente desacoplado B45→B18 sin modificar el ciclo crítico | `decision-B45-002-runtime-sfc-b18.md`; `test_engineering_sequences.py` |
| C07 | Completado técnicamente: nueve informes individuales R-ING-01, almacenamiento y exportación | `api/tests/test_engineering_reports.py`; E2E |
| C08 | Completado técnicamente: formularios estructurados, editor SFC y constructor de protocolos; sin JSON operativo | UI; E2E sin `textarea` |
| C09 | 71/72; solo REQ-B45-006 parcial por runtime L2 no autorizado; C05.2/C05.3 bloqueados | matriz y auditoría actualizadas |

Decisiones que siguen requiriendo al responsable: autorizar C05.2/C05.3 y aprobar formalmente la alternativa B22. La Fase IX permanece pendiente de aceptación formal.

## 6. Addendum R06 — cierre técnico 72/72

- **C05.2/C05.3:** completados técnicamente con el intérprete SFC C++20 en L2, plan nativo, watchdog, saturación y estado seguro. El runtime L3 se conserva como referencia y no puede ejecutarse simultáneamente.
- **REQ-B45-006:** cumplido; evidencia `validacion-C05.3-runtime-L2.md` y `test_sequence_l2.py`.
- **R05:** corregida la prueba de límite de cuerpo (80 MB contractual); alternativa maxon verificada con ciclo de vida NRND y aceptación pendiente; nueve informes medidos individualmente.
- **Estado:** 72/72 requisitos cumplidos técnicamente. Fase IX pendiente de aceptación formal y revisión manual integral.
- **Límites:** sin PL/SIL, conformidad normativa, aptitud industrial ni validación física.
