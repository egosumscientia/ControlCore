# Matriz de cumplimiento — Fase X (B47)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06

| ID | Requisito | Evidencia | Estado |
|---|---|---|---|
| REQ-B47-001 | Conservar los 66 símbolos y contratos existentes. | `catalog-b47.test.ts`; `catalogCoverage.base_total = 66`; símbolos y puertos intactos | Cumplido técnicamente |
| REQ-B47-002 | Añadir componentes de ocho grupos con puertos y partes móviles. | 32 componentes nuevos; `catalog-b47.test.ts`; `meetsIndustrialMinimum` | Cumplido técnicamente |
| REQ-B47-003 | Vincular propiedades visuales con magnitudes reales. | `physical-bindings.ts`; `bindings.visual[]`; registro de 14 magnitudes | Cumplido técnicamente |
| REQ-B47-004 | Validar unidades, dominio, identidad, calidad y frescura. | `validateVisualBindings`; `physical-bindings.test.ts`; validación API | Cumplido técnicamente |
| REQ-B47-005 | Animar rotación, traslación, flujo, bobinas y multieje con tiempo de simulación. | `animation.ts`; `animation.test.ts`; proyectos P1–P8 | Cumplido técnicamente |
| REQ-B47-006 | No alterar física ni control desde la animación. | Prueba de documento inmutable; sin escrituras API; núcleo/runtime sin cambios | Cumplido técnicamente |
| REQ-B47-007 | Componer máquinas con puertos y relaciones explícitas. | `composition.ts`; `composition.test.ts`; proyectos con `relations[]` | Cumplido técnicamente |
| REQ-B47-008 | Diferenciar conexiones gráficas de relaciones funcionales. | `graphical_routes` vs `functional_relations`; `source: explicit_model` | Cumplido técnicamente |
| REQ-B47-009 | Ofrecer biblioteca, inserción, inspector y modos por interfaz gráfica. | `SpatialWorkspace.tsx`; `workspace-b47.test.tsx`; sin JSON ni terminal | Cumplido técnicamente |
| REQ-B47-010 | Persistir configuraciones, conexiones y vinculaciones por proyecto. | `spatial_store`; `test_b47_persistence.py`; PostgreSQL aislado 3/3 | Cumplido técnicamente |
| REQ-B47-011 | Construir ocho proyectos demostrativos reproducibles. | `industrial-projects.ts`; `projects-b47.test.ts`; ocho digests estables | Cumplido técnicamente |
| REQ-B47-012 | Validar movimientos contra referencias analíticas independientes. | `projects-b47.test.ts`; tolerancia < 1×10⁻³ | Cumplido técnicamente |
| REQ-B47-013 | Medir p95/p99, memoria, frecuencia gráfica y telemetría concurrente. | `rendimiento-B47.json`; pruebas de rendimiento | Cumplido técnicamente |
| REQ-B47-014 | Preservar presupuestos B39 y el ciclo de control de 1 ms. | C05: p95 escena 4,32 ms; frame 0,40 ms; patch 6,13 ms; 163 fps; SFC L2 p99 1,167 µs; núcleo sin cambios | Cumplido técnicamente |
| REQ-B47-015 | Añadir evidencia gráfica preservando los 25 tipos B40. | Familia `R-ESP-01`; 25 tipos B40 intactos; CSV/PDF | Cumplido técnicamente |
| REQ-B47-016 | Mantener coherencia vista previa–documento–exportaciones. | Mismo documento canónico y hash; figura derivada del documento | Cumplido técnicamente |
| REQ-B47-017 | No declarar PL/SIL, conformidad ni aptitud industrial. | Avisos en UI, documentos e informes; sin declaraciones | Cumplido técnicamente |

## Resumen

- Requisitos cumplidos técnicamente: **17/17**.
- Requisitos parciales o bloqueados: **0**.
- Aceptación formal: **registrada (DEC-B47-002), alcance técnico de software y laboratorio virtual**.
- Actividades físicas, energización, compras y declaraciones PL/SIL: **no realizadas**.

---

**ControlCore — makeAutomatic**
**Matriz B47 — v1.0 — 2026-12-06**
