# Validación integral virtual y cierre de Fase III — B21

**Versión:** 1.0 · **Estado:** Ejecutado — Fase III cerrada en simulación · **Fecha:** 2026-12-06
**Decisiones:** DEC-B21-001; RF-001–RF-027; RNF-001–RNF-005; SR-001–SR-014; RES-001–RES-007
**Límites:** Validación virtual. Sin validación física, industrial, PL/SIL ni aceptación de riesgos.

## 1. Objetivo

Validar el sistema completo B6–B20 de extremo a extremo, consolidar la matriz de cumplimiento, corregir anomalías demostradas y ejecutar una única regresión integral final. El cierre de Fase III se limita al alcance virtual.

## 2. Alcance ejecutado

- Núcleo C++ B13–B19, planta virtual, comunicaciones B19 y persistencia PostgreSQL 18.7.
- API FastAPI, autenticación local, sesiones persistentes, roles y WebSocket.
- Interfaz React/TypeScript servida en `http://127.0.0.1:8000/`.
- Flujos Playwright/Chromium: operador, técnico, administrador, permisos y fallas.
- Escenarios B12, corrupción de configuración B17, indisponibilidad y recuperación de PostgreSQL.
- Determinismo del banco virtual, prioridad de protecciones, confirmación de actuaciones y ausencia de reanudación automática.

## 3. Regresión integral final

La regresión se ejecutó una vez con el script `validation/run_b21.sh`:

| Bloque | Resultado |
|---|---|
| C++ B6–B19 | 190 casos, 1953 comprobaciones, 0 fallos |
| PostgreSQL B18 | 42 comprobaciones, 0 fallos |
| API B20 + B21 | 15 pruebas, 0 fallos |
| PostgreSQL API/auth B20–B21 | 1 prueba de integración, 0 fallos |
| UI Vitest | 6 pruebas, 0 fallos |
| Playwright Chromium | 4 pruebas, 0 fallos |
| Autonomía PostgreSQL | 6 comprobaciones superadas |
| Matriz de cumplimiento | 53 requisitos verificados por `validation/check_compliance.py` |

## 4. Verificaciones específicas

- **Extremo a extremo:** UI → API → pybind11 → B16/B17/B18/B19 → planta virtual → PostgreSQL.
- **Autenticación y sesiones:** PBKDF2, token con expiración, bloqueo, roles, persistencia de usuarios y sesiones, revocación al desactivar y recuperación de sesión desde PostgreSQL.
- **Comandos:** etapas solicitada, aceptada, ejecutada y verificada; rechazo visible y auditado.
- **Mediciones:** válidas, obsoletas, inválidas y desconocidas; los valores no válidos no se presentan como cifras y las tendencias muestran huecos.
- **Protecciones:** inyección virtual de sobrecorriente y pérdida de encoder; B15 prevalece y B16 no ejecuta órdenes incompatibles.
- **Recuperación:** reset condicionado, sin reanudación automática; B17 rechaza cambios con PostgreSQL no disponible y los acepta al recuperar.
- **Comunicaciones:** pérdida B19 visible, alarma, reconocimiento, reactivación y resincronización.
- **Determinismo:** dos ejecuciones del mismo escenario virtual producen el mismo estado y los mismos hashes de eventos.
- **B12:** 35 escenarios y cobertura 50/50 reutilizados; escenarios de comunicación y periféricos conservados.

## 5. Anomalías corregidas

1. B14 conservaba la última velocidad como válida tras fallar el encoder; ahora la marca inválida/obsoleta.
2. Usuarios y sesiones vivían solo en memoria; se añadió migración 3, persistencia y revocación de sesiones.
3. Las tendencias podían representar valores inválidos; ahora generan huecos y muestran el estado.
4. La prueba E2E seleccionaba alarmas resueltas duplicadas; ahora identifica la alarma activa y verifica su reconocimiento.

## 6. Matriz de cumplimiento

La matriz completa, con los 27 RF, 5 RNF, 14 SR y 7 RES, evidencias y limitaciones, está en `docs/05-validacion/matriz-cumplimiento-B21.md`.

## 7. Conclusión

**Fase III cerrada en simulación.** B6–B21 cumplen los criterios virtuales y la regresión final. No se declara validación física, industrial, PL/SIL, conformidad normativa ni aceptación de riesgos. B22–B38 permanecen pendientes de autorización expresa.

## 8. Referencias

- `docs/05-validacion/matriz-cumplimiento-B21.md`
- `validation/run_b21.sh`
- `validation/postgres_autonomy_check.py`
- `validation/check_compliance.py`
- `docs/06-decisiones/decision-B21-001-cierre-fase-III.md`
- `docs/07-roadmap/plan-maestro.md`
