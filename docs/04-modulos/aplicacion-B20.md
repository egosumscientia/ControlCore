# Aplicación e interfaz gráfica — B20

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B20
**Decisiones:** ADR-001; ADR-002; ADR-006; P-B35-14 a P-B35-19; DEC-B17-001; DEC-B18-001; DEC-B19-001; DEC-B20-001
**Límites:** API local FastAPI, interfaz React/TypeScript y persistencia PostgreSQL propiedad de la API sobre B13–B19. Sin B21–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.

## 1. Alcance

- `api/`: API Python/FastAPI, autenticación local, sesiones, roles, WebSocket, persistencia PostgreSQL 18.7 y servicio de aplicación.
- `ui/`: interfaz React/TypeScript con Vite; supervisión, control, tendencias, alarmas, eventos, configuración, auditoría y usuarios.
- `bindings/controlcore_py.cpp` y `include/controlcore/api/runtime.hpp`: adaptador pybind11 y banco virtual determinista que compone B13–B19.
- `api/tests/`: pruebas funcionales de API, permisos, comandos, configuración, alarmas, degradación y PostgreSQL real aislado.
- `ui/src/__tests__/`: pruebas de formato y navegación/estados de interfaz.

La UI no accede a PostgreSQL ni al núcleo. La API no implementa control. El núcleo no accede a la red ni a la base de datos.

## 2. Arquitectura implementada

```
React/TypeScript (L4)
        │ REST /api/v1 · WebSocket /ws/v1
FastAPI (L3) — sesiones, roles, persistencia
        │ pybind11
Runtime B20 — composición B13–B19 sobre banco virtual
        │ contratos existentes
B16 comandos · B17 configuración · B18 diagnóstico · B19 comunicaciones
```

El runtime reutiliza `ControlTask`, `ConfigurationManager`, `DiagnosticsTask` y `CommunicationTask`. No duplica validación, arbitraje, matriz de criticidad, alarmas ni supervisión de enlace. `MeasurementSnapshot` expone valores y estados de B14/B15 sin autoridad de control.

## 3. API

REST en `/api/v1`:

| Método | Ruta | Rol mínimo |
|---|---|---|
| POST | `/auth/login`, `/auth/logout` | local |
| GET | `/auth/me` | Operador |
| GET | `/health` | público |
| GET | `/state` | Operador |
| POST | `/commands` | Operador |
| GET | `/config` | Operador |
| POST | `/config/validate`, `GET /config/versions` | Técnico |
| PUT | `/config` | Técnico; B17 exige Administrador para C1 |
| GET | `/events` | Técnico |
| GET | `/alarms`, POST `/alarms/{id}/ack` | Operador |
| GET | `/audit` | Técnico |
| GET/POST | `/users`, DELETE `/users/{name}` | Administrador |
| GET | `/access` | Administrador |
| POST | `/lab/communication` | Administrador |

WebSocket: `/ws/v1/telemetry` a 10 Hz y `/ws/v1/events`. Errores con `code`, `message`, `correlation_id` y `details`. Comando ≤100 ms, estado ≤50 ms, telemetría 10 Hz y eventos ≤200 ms se conservan como criterios de la API; no se miden plazos físicos.

## 4. Autenticación y autorización

- Credenciales locales con PBKDF2-HMAC-SHA256, sal por usuario y 260 000 iteraciones.
- Token aleatorio con expiración (1800 s por defecto) y revocación en cierre de sesión.
- Bloqueo temporal tras cinco intentos fallidos.
- Roles Operador, Técnico y Administrador técnico. La API aplica el mínimo; B17 vuelve a aplicar rol, autorización explícita, motivo, criticidad y estado.
- Registro de accesos en memoria con usuario, acción, resultado y correlación.
- La autenticación local no sustituye protecciones industriales. TLS, proxy inverso y despliegue de producción permanecen fuera de B20.

## 5. Interfaz

- **Supervisión:** estado, protecciones, falla, enclavamiento, configuración y variables con etiqueta `VÁLIDA`, `OBSOLETA`, `INVÁLIDA` o `DESCONOCIDA`. Los valores inválidos o desconocidos no se representan como cifras.
- **Control:** habilitación, arranque, parada, deshabilitación, restablecimiento y referencia con inversión. Se muestran las etapas solicitada, aceptada, ejecutada y verificada devueltas por B16, además del motivo de rechazo.
- **Tendencias:** series de velocidad, corriente, tensión y temperaturas con línea de 2 px, cruce, tooltip, tabla accesible y color por serie; una serie por gráfico, sin eje dual.
- **Alarmas y eventos:** activación, reconocimiento y resolución; eventos de mando, protección, falla, configuración y recuperación.
- **Configuración:** tabla por criticidad, validación y aplicación con motivo y autorización; C1 restringido a Administrador; B17 bloquea cambios con PostgreSQL no disponible.
- **Auditoría y usuarios:** consulta de auditoría, accesos y gestión local de usuarios.
- **Degradación:** pérdida de comunicación B19 y PostgreSQL no disponible se muestran como avisos; no se inventan estados ni se habilitan controles no disponibles.

## 6. Persistencia PostgreSQL

La API aplica el esquema exportado por B17/B18 (`schema_migration`, `config_version`, `config_audit`, `event_log`, `alarm_state`, `test_run`) sobre PostgreSQL 18.7. Sincroniza de forma incremental versiones, auditoría, eventos y alarmas; los eventos y la auditoría conservan los triggers append-only. La disponibilidad se comprueba al iniciar y en `/health`. Sin base: `status=degraded`, B17 rechaza cambios y el control continúa con la configuración validada.

## 7. Verificación ejecutada

- API: **12 pruebas** con `pytest` sobre FastAPI/TestClient.
- PostgreSQL: **1 prueba de integración** sobre instancia aislada 18.7 con esquema, configuración, auditoría, eventos, alarmas y append-only.
- UI: **6 pruebas** con Vitest/Testing Library sobre formato, estados, navegación por rol, comandos y degradación.
- Núcleo C++: suite B6–B19 sin regresiones; B19 conserva 15 pruebas y 127 comprobaciones.
- Laboratorio local: `http://127.0.0.1:8000/` con API, UI compilada y PostgreSQL 18.7 aislado.

No se ejecutaron pruebas Playwright de extremo a extremo ni validación física. Los tiempos de API no se midieron con instrumentos.

## 8. Trazabilidad

| Requisito | Aporte B20 | Límite |
|---|---|---|
| RF-002 | Órdenes con etapas solicitada/aceptada/ejecutada/verificada | Autenticación de transporte B20; validación física B26 |
| RF-023–RF-026 | Configuración por criticidad, autorización y auditoría desde la UI | Persistencia de usuarios; hardware |
| RF-027 | Eventos, fallas y alarmas visibles y persistidos | Cobertura diagnóstica completa pendiente |
| RF-014; SR-007; SS-06 | Pérdida de comunicación visible y respuesta B16/B19 | Sin validación física ni PL/SIL |
| RNF-004 | Roles, sesiones, bloqueo y autorizaciones | TLS y despliegue de producción |
| P-B35-18 | REST/WS, telemetría 10 Hz y correlación | Latencias no medidas |

## 9. Límites y pendientes

- Usuarios y sesiones en memoria en B20; B21 añadió su persistencia PostgreSQL, tokens SHA-256 y revocación (ver `docs/05-validacion/validacion-integral-B21.md`).
- Sin TLS, proxy inverso, despliegue de producción ni respaldo operativo.
- Banco virtual: no representa una planta física ni demuestra plazos, jitter, aislamiento o CEM.
- Playwright con Chromium headless se ejecutó en B21; no hay matriz multi-navegador ni dispositivos reales.
- Sin B21–B38, PL/SIL, evaluación o aceptación de riesgos. No se declara aptitud industrial.

## 10. Referencias

- `api/README.md`
- `ui/`
- `include/controlcore/api/runtime.hpp`
- `bindings/controlcore_py.cpp`
- `docs/02-arquitectura/arquitectura-software.md`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/06-decisiones/decision-B20-001-aplicacion-interfaz.md`
- `docs/07-roadmap/plan-maestro.md`
