# Arquitectura de software — ControlCore

**Versión:** 1.0 · **Estado:** Aprobado — línea base de arquitectura · **Fase:** B3 · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033
**Decisiones:** ADR-001; ADR-002; ADR-006; ADR-007; P-B35-14 a P-B35-20

## 1. Procesos

| Artefacto | Lenguaje | Responsabilidad |
|---|---|---|
| `core` | C++20 | Núcleo y bindings |
| `api` | Python/FastAPI | REST/WS, autenticación, persistencia |
| `ui` | React/TypeScript | Operación, configuración, diagnóstico |
| `emulator` | C++20 | Planta y periféricos emulados |
| `db` | PostgreSQL | Configuración, auditoría, eventos, resultados (servidor local) |

Integración en proceso (pybind11) o separada por contrato local. Modo por defecto: B13.

## 2. Dependencias

`UI → API → núcleo`; `API → PostgreSQL`; `núcleo → HAL → dispositivos/emulador`; `emulador → HAL emulada`.

La UI no accede a la base de datos ni al núcleo. La API no implementa control. El núcleo no accede a PostgreSQL ni a red y opera sin base de datos. El emulador no depende del núcleo. Sin nube ni IA.

## 3. Servicio y seguridad

REST/WS en `/api/v1` y `/ws/v1`; validación de formato en API y de dominio en núcleo; persistencia propiedad de la API; límites de tamaño y frecuencia; errores con correlación. Enlace local; autenticación local; sesiones con expiración; contraseñas derivadas; registro de accesos. Los controles de acceso no sustituyen protecciones industriales.

Roles: Operador; Técnico; Administrador técnico. Matriz: P-B35-15/16.

## 4. Persistencia y despliegue

PostgreSQL local 18.7 (línea verificada en B18); transacciones; esquema versionado con migraciones 1/2; auditoría y eventos append-only; alarmas con estado persistido; consultas paginadas; respaldo documentado. B17/B18 definen el esquema `config_version`, `config_audit`, `event_log` y `alarm_state`, y los adaptadores de la API; el núcleo usa solo los puertos `CentralPersistence` y `DiagnosticsPersistence`. La configuración vigente reside en dos ranuras del controlador, no en la base: sin PostgreSQL el núcleo opera con la configuración validada, la API informa degradación y no se aplican cambios. macOS ARM64 y Debian ARM64/x86-64; configuración local; rutas relativas; versión y hash en telemetría.

## 5. Pruebas

Unidad, contrato, integración, determinismo, UI y extremo a extremo; GoogleTest, pytest, Vitest y Playwright. Detalle en `docs/05-validacion/estrategia-pruebas.md`. B6–B21 disponen de pruebas de simulación; B17/B18/B20/B21 se verifican además contra PostgreSQL 18.7 real aislado. La API, la UI y los flujos Playwright de B20/B21 tienen pruebas funcionales. Despliegue de producción y validación física siguen pendientes.

## 6. Pendientes

Integración por defecto, autenticación (P-B35-16), política de retención de la API (P-B35-15), despliegue y respaldo de PostgreSQL de producción (P-B35-19), latencias (P-B35-18).

## 7. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — PostgreSQL; configuración en ranuras del controlador.
- 0.3 — 2026-12-06 — B17: esquema y adaptador PostgreSQL de la API; puerto del núcleo; pruebas de simulación B6–B17.
- 0.4 — 2026-12-06 — B18: eventos y alarmas, PostgreSQL 18.7 real aislado, migraciones 1/2 y reconexión; puertos de persistencia separados del núcleo.
- 0.5 — 2026-12-06 — B20: API FastAPI y UI React/TypeScript sobre runtime pybind11; autenticación local, sesiones, roles, REST/WS y persistencia PostgreSQL propiedad de la API; laboratorio local y pruebas focalizadas.
- 0.6 — 2026-12-06 — B21: validación integral virtual, Playwright, persistencia de usuarios/sesiones, autonomía e indisponibilidad PostgreSQL y matriz de cumplimiento; Fase III cerrada en simulación.
