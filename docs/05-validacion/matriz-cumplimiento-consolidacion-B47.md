# Matriz de cumplimiento — Consolidación B47 (C01–C05)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06

| Etapa | Criterio | Evidencia | Estado |
|---|---|---|---|
| C01 | Ocho proyectos diferenciados con requisitos, parámetros, dimensionamiento, selección, plano, modelos, controladores, secuencias, escenarios, perturbaciones, protocolos e informes | `portfolio_definitions.py`, `portfolio_service.py`, `test_portfolio_install.py`, `validacion-C01.md` | Aceptado formalmente |
| C01 | Idempotencia y no sobrescritura | Instalación repetida devuelve `existing`; prueba dedicada | Aceptado formalmente |
| C02 | Biblioteca permanente accesible desde la interfaz | `PortfolioPanel`, API `/api/v1/portfolio`, instalación operativa PostgreSQL y Playwright | Aceptado formalmente |
| C03 | Fidelidad gráfica y dinámica individual | `portfolio-fidelity.test.ts` (8/8) y `test_portfolio_fidelity.py` con referencias analíticas | Aceptado formalmente |
| C04 | R-ESP-01 integrado y PDF fiel | Catálogo 18/8, evidencia persistida, plano vectorial SVG/PDF y sección `spatial-evidence` en ingeniería | Aceptado formalmente |
| C05 | Validación final con navegador y PostgreSQL operativo | 8/8 proyectos en navegador, PostgreSQL aislado 4/4, 8 PDF inspeccionados, archivado UI corregido y presupuestos medidos | Aceptado formalmente |

---

**ControlCore — makeAutomatic**
**Matriz consolidación B47 — v1.0 — 2026-12-06**
