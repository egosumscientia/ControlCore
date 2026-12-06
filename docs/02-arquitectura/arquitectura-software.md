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

PostgreSQL local (versión y despliegue pendientes de la API); transacciones; esquema versionado con migraciones; auditoría append-only; consultas paginadas; respaldo documentado. B17 define el esquema `config_version`/`config_audit` y el adaptador de la API; el núcleo usa solo el puerto `CentralPersistence`. La configuración vigente reside en dos ranuras del controlador, no en la base: sin PostgreSQL el núcleo opera con la configuración validada, la API informa degradación y no se aplican cambios. macOS ARM64 y Debian ARM64/x86-64; configuración local; rutas relativas; versión y hash en telemetría.

## 5. Pruebas

Unidad, contrato, integración, determinismo, UI y extremo a extremo; GoogleTest, pytest, Vitest y Playwright. Detalle en `docs/05-validacion/estrategia-pruebas.md`. B6–B17 disponen de pruebas de simulación; UI, extremo a extremo y validación física siguen pendientes.

## 6. Pendientes

Integración por defecto, autenticación (P-B35-16), retención (P-B35-15), ejecución contra PostgreSQL real (P-B35-19), latencias (P-B35-18).

## 7. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — PostgreSQL; configuración en ranuras del controlador.
- 0.3 — 2026-12-06 — B17: esquema y adaptador PostgreSQL de la API; puerto del núcleo; pruebas de simulación B6–B17.
