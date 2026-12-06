# Arquitectura de software — ControlCore

**Versión:** 1.4 · **Estado:** Aprobado — línea base de arquitectura; B39.0 aceptado y B39.1–B39.7 completados técnicamente, pendientes de aceptación formal; Fase VII cerrada técnicamente · **Fase:** B3; Fase VII (B39.0–B39.7) · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033; DEC-B39-001 (B39.0 aceptado; B39.1–B39.7 pendientes)
**Decisiones:** ADR-001; ADR-002; ADR-006; ADR-007; P-B35-14 a P-B35-20

## 1. Procesos

| Artefacto | Lenguaje | Responsabilidad |
|---|---|---|
| `core` | C++20 | Núcleo y bindings |
| `api` | Python/FastAPI | REST/WS, autenticación, persistencia |
| `ui` | React/TypeScript | Operación, configuración, diagnóstico |
| `ui/spatial` (B39) | React/TypeScript | Estación espacial 2D: representación, edición y vínculos declarativos; sin control directo |
| `emulator` | C++20 | Planta y periféricos emulados |
| `db` | PostgreSQL | Configuración, auditoría, eventos, resultados (servidor local) |

Integración en proceso (pybind11) o separada por contrato local. Modo por defecto: B13.

## 2. Dependencias

`UI → API → núcleo`; `API → PostgreSQL`; `núcleo → HAL → dispositivos/emulador`; `emulador → HAL emulada`; `UI espacial → UI → API → núcleo`.

La UI no accede a la base de datos ni al núcleo. La estación espacial no accede directamente a la API, a PostgreSQL ni al núcleo: recibe datos y emite intenciones a través del host de la UI. La API no implementa control. El núcleo no accede a PostgreSQL ni a red, no conoce escenas ni símbolos y opera sin base de datos. El emulador no depende del núcleo. Sin nube ni IA.

## 3. Servicio y seguridad

REST/WS en `/api/v1` y `/ws/v1`; validación de formato en API y de dominio en núcleo; persistencia propiedad de la API; límites de tamaño y frecuencia; errores con correlación. Enlace local; autenticación local; sesiones con expiración; contraseñas derivadas; registro de accesos. Los controles de acceso no sustituyen protecciones industriales.

Roles: Operador; Técnico; Administrador técnico. Matriz: P-B35-15/16.

## 4. Persistencia y despliegue

PostgreSQL local 18.7 (línea verificada en B18); transacciones; esquema versionado con migraciones 1/2; auditoría y eventos append-only; alarmas con estado persistido; consultas paginadas; respaldo documentado. B17/B18 definen el esquema `config_version`, `config_audit`, `event_log` y `alarm_state`, y los adaptadores de la API; el núcleo usa solo los puertos `CentralPersistence` y `DiagnosticsPersistence`. La configuración vigente reside en dos ranuras del controlador, no en la base: sin PostgreSQL el núcleo opera con la configuración validada, la API informa degradación y no se aplican cambios. macOS ARM64 y Debian ARM64/x86-64; configuración local; rutas relativas; versión y hash en telemetría.

## 5. Pruebas

Unidad, contrato, integración, determinismo, UI y extremo a extremo; GoogleTest, pytest, Vitest y Playwright. Detalle en `docs/05-validacion/estrategia-pruebas.md`. B6–B21 disponen de pruebas de simulación; B17/B18/B20/B21 se verifican además contra PostgreSQL 18.7 real aislado. La API, la UI y los flujos Playwright de B20/B21 tienen pruebas funcionales. Despliegue de producción y validación física siguen pendientes.

## 6. Pendientes

Integración por defecto, autenticación (P-B35-16), política de retención de la API (P-B35-15), despliegue y respaldo de PostgreSQL de producción (P-B35-19), latencias (P-B35-18).

## 7. Estación espacial 2D (B39.0)

La estación espacial 2D se formaliza en `docs/02-arquitectura/arquitectura-espacial-2d-B39.md` y `docs/02-arquitectura/contratos-espaciales-B39.md`. Se separa en cuatro capas: geometría (`controlcore.spatial/1`), topología funcional (referencias, sin duplicación), simulación (B6–B12/B33–B38) y control (B13–B21). La escena resuelta (`controlcore.scene/1`) es derivada y no fuente de verdad; el catálogo (`controlcore.symbols/1`) es declarativo; el bundle (`controlcore.spatial.bundle/1`) es portátil y validado.

El componente `ControlCoreSpatial2D` se integra en React/TypeScript y consume la API existente mediante el host de la UI. Se apoya en un núcleo gráfico propio de makeAutomatic que B39.1 incorporó y adaptó selectivamente (geometría, escena, renderizado SVG, componente, símbolos, estilos y actualización incremental); se renombró y desacopló, sin dependencia entre productos. Solo se reimplementó lo técnicamente incompatible o ausente.

**B39.1–B39.7 implementados:** `ui/src/spatial/vendor/` (núcleo adaptado), `scene-builder.ts`, `contracts.ts`, `validation.ts`, `catalog.ts` (66 entradas), `generation.ts`, `editor.ts`, `connectivity.ts`, `dynamics.ts`, `SpatialWorkspace.tsx`, `ControlCoreSpatial2D.tsx`, demostrador y pruebas; API `api/spatial_contract.py` y `api/spatial_store.py` con PostgreSQL, revisiones y bundles. La persistencia es propiedad de la API; el núcleo C++20 no depende de la estación. **B39.1–B39.7 pendientes de aceptación formal; Fase VII cerrada técnicamente.**

## 8. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — PostgreSQL; configuración en ranuras del controlador.
- 0.3 — 2026-12-06 — B17: esquema y adaptador PostgreSQL de la API; puerto del núcleo; pruebas de simulación B6–B17.
- 0.4 — 2026-12-06 — B18: eventos y alarmas, PostgreSQL 18.7 real aislado, migraciones 1/2 y reconexión; puertos de persistencia separados del núcleo.
- 0.5 — 2026-12-06 — B20: API FastAPI y UI React/TypeScript sobre runtime pybind11; autenticación local, sesiones, roles, REST/WS y persistencia PostgreSQL propiedad de la API; laboratorio local y pruebas focalizadas.
- 0.6 — 2026-12-06 — B21: validación integral virtual, Playwright, persistencia de usuarios/sesiones, autonomía e indisponibilidad PostgreSQL y matriz de cumplimiento; Fase III cerrada en simulación.
- 0.7 — 2026-12-06 — B39.0: estación espacial 2D documental; componente aislado, contratos espaciales, separación geometría/topología/simulación/control y persistencia propiedad de la API; sin código funcional ni autorización de B39.1.
- 0.8 — 2026-12-06 — Corrección B39.0: reutilización efectiva y adaptación selectiva del núcleo gráfico propio; B39.1 incorpora geometría, escena, SVG, componente, símbolos, estilos y parcheo, renombrados y desacoplados; sin reimplementar módulos compatibles y con desarrollo nuevo solo de capacidades ausentes.
- 1.0 — 2026-12-06 — B39.2–B39.7: modelo, catálogo, editor, conectividad, dinámica, persistencia PostgreSQL y validación integral; Fase VII cerrada técnicamente, pendiente de aceptación formal.
- 0.9 — 2026-12-06 — B39.1: núcleo adaptado, constructor de escena, componente React/TypeScript, demostrador aislado, pruebas y presupuestos S1/S2; B39.0 aceptado; B39.1 pendiente de aceptación formal.
