# Arquitectura de software — ControlCore

**Versión:** 0.1 · **Estado:** Propuesta · **Fase:** B3 · **Fecha:** 2026-12-06 · **Aprobación:** Pendiente
**Decisiones:** ADR-001; ADR-002; ADR-006; ADR-007

## 1. Procesos

| Artefacto | Lenguaje | Responsabilidad |
|---|---|---|
| `core` | C++20 | Núcleo y bindings |
| `api` | Python/FastAPI | REST/WS, autenticación, persistencia |
| `ui` | React/TypeScript | Operación, configuración, diagnóstico |
| `emulator` | C++20 | Planta y periféricos emulados |
| `db` | SQLite | Configuración, auditoría, eventos, resultados |

Integración en proceso (pybind11) o separada por contrato local. Modo por defecto: B13.

## 2. Dependencias

`UI → API → núcleo`; `API → SQLite`; `núcleo → HAL → dispositivos/emulador`; `emulador → HAL emulada`.

La UI no accede a SQLite ni al núcleo. La API no implementa control. El núcleo no accede a SQLite ni a red. El emulador no depende del núcleo. Sin nube ni IA.

## 3. Servicio y seguridad

REST/WS en `/api/v1` y `/ws/v1`; validación de formato en API y de dominio en núcleo; persistencia propiedad de la API; límites de tamaño y frecuencia; errores con correlación. Enlace local; autenticación local; sesiones con expiración; contraseñas derivadas; registro de accesos. Los controles de acceso no sustituyen protecciones industriales.

Roles: Operador; Técnico; Administrador técnico. Matriz: P-B35-15/16.

## 4. Persistencia y despliegue

SQLite; escrituras atómicas; checksum; esquema versionado; auditoría append-only; consultas paginadas; respaldo documentado. macOS ARM64 y Debian ARM64/x86-64; configuración local; rutas relativas; versión y hash en telemetría.

## 5. Pruebas

Unidad, contrato, integración, determinismo, UI y extremo a extremo; GoogleTest, pytest, Vitest y Playwright. Detalle en `docs/05-validacion/estrategia-pruebas.md`. Sin pruebas ejecutadas.

## 6. Pendientes

Integración por defecto, autenticación (P-B35-16), retención (P-B35-15), esquema (P-B35-19), latencias (P-B35-18).

## 7. Historial

- 0.1 — 2026-12-06 — B3.
