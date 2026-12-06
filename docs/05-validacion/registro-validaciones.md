# Registro de validaciones — ControlCore

**Versión:** 0.16 · **Estado:** Validación virtual multifamilia B14–B21/B33–B38; Fase III-B cerrada en alcance virtual; sin validación física · **Fase:** Fase III-B (DEC-B21-002) · **Fecha:** 2026-12-06

## 1. Estado

No se ha ejecutado ninguna validación física. B6–B21 disponen de pruebas de simulación reproducibles y B17/B18/B20/B21 de integración PostgreSQL real aislada. La Fase III original se conserva como evidencia; DEC-B21-002 reabrió el alcance multifamilia y la Fase III-B, que se cierra en alcance virtual tras resolver las brechas documentadas. No existe banco físico autorizado ni declaración de aptitud industrial.

## 2. Formato

`T-<REQUISITO>-<NN>`: fecha, tipo, nivel, requisitos, riesgos, commit, hash de configuración, semilla, entorno, procedimiento, resultado, mediciones, anomalías, evidencia, limitaciones, responsable y cierre.

## 3. Registros

| ID | Fecha | Tipo | Requisitos | Resultado | Evidencia |
|---|---|---|---|---|---|
| T-B21-002 | 2026-12-06 | Integral virtual | B14–B21; B33–B38 | Superado: microstepping 2 fases, inducción/síncrona/SRM ≤5 %, PROFINET (DCP/GSDML/diagnóstico/watchdog/RT-IRT) y OPC UA (sesiones/roles/suscripciones/eventos/métodos); suite completa sin fallos | `tests/`; `make test`; `validacion-virtual-integral-B21-002.md`; `matriz-cobertura-virtual-integral.md` |
| T-B8-001 | 2026-12-06 | Unitaria e integración virtual | B8 P01–P07; B7 | Superado: 29 casos, 177 comprobaciones, 0 fallos | `tests/test_power.cpp`; `make test`; `docs/04-modulos/electronica-potencia-B8.md` |
| T-B9-001 | 2026-12-06 | Unitaria e integración virtual | B9; B6–B8 | Superado: 15 casos, 110 comprobaciones, 0 fallos | `tests/test_emulation.cpp`; `make test`; `docs/04-modulos/emulacion-B9.md` |
| T-B10-001 | 2026-12-06 | Unitaria e integración virtual | B10; B6/B8/B9 | Superado: 13 casos, 108 comprobaciones, 0 fallos | `tests/test_peripherals.cpp`; `make test`; `docs/04-modulos/perifericos-B10.md` |
| T-B15-001 | 2026-12-06 | Unitaria, integración de lazo cerrado y reutilización B12 | RF-002, RF-011–RF-022; SR-001, SR-003, SR-005, SR-006, SR-008–SR-012; RNF-005 | Superado: 19 casos, 330 comprobaciones, 0 fallos; incluye observabilidad térmica, frescura/coherencia/plausibilidad, inhibición de habilitación y restablecimiento condicionado | `tests/test_protection.cpp`; `make test`; `docs/04-modulos/proteccion-B15.md` |
| T-B16-001 | 2026-12-06 | Unitaria e integración con HAL simulado | RF-001–RF-004, RF-022; SR-001–SR-004 | Superado: 12 casos, 133 comprobaciones, 0 fallos; estados, comandos, habilitación efectiva, atascada baja/alta, prioridad B15 y reset condicionado; suite B6–B16 154 casos, 1563 comprobaciones | `tests/test_state.cpp`; `make test`; `docs/04-modulos/estados-comandos-B16.md` |
| T-B17-001 | 2026-12-06 | Unitaria, integración B13–B16 y persistencia simulada | RF-023–RF-026; RNF-002–RNF-004 | Superado: 17 casos, 178 comprobaciones, 0 fallos; SHA-256, doble ranura, recuperación y escritura parcial, matriz C1/C2/C3, roles, auditoría anual, reversión, degradación central y adaptador PostgreSQL simulado; suite completa sin regresiones | `tests/test_config.cpp`; `make test`; `docs/04-modulos/configuracion-B17.md` |
| T-B18-001 | 2026-12-06 | Unitaria e integración B13–B17 | RF-027; RNF-003 | Superado: 4 casos, 85 comprobaciones, 0 fallos; eventos, fallas, alarmas, transiciones, retención, integridad, acceso, reconocimiento sin anulación de protecciones e indisponibilidad/reconexión | `tests/test_diagnostics.cpp`; `make test`; `docs/04-modulos/diagnostico-B18.md` |
| T-B19-001 | 2026-12-06 | Unitaria, integración virtual y reutilización B12 | RF-014; SR-007; SS-06; RF-002; RF-023–RF-027 | Superado: 15 casos, 127 comprobaciones, 0 fallos; integridad de mensajes, pérdida, inválidos, duplicados, obsoletos, fuera de secuencia, reconexión y resincronización, comandos B16, configuración B17, alarmas B18, respuesta segura sin reanudación y Modbus RTU con escenarios B12 | `tests/test_communication.cpp`; `make test`; `docs/04-modulos/comunicaciones-B19.md` |
| T-B20-001 | 2026-12-06 | Funcional de API y UI; integración PostgreSQL real aislada | RF-002; RF-014; RF-023–RF-027; RNF-004; P-B35-18 | Superado: 12 pruebas API, 1 prueba de integración PostgreSQL 18.7 y 6 pruebas de UI, 0 fallos; autenticación, roles, sesiones, bloqueo, comandos por etapas, configuración, auditoría, alarmas, eventos, navegación, mediciones válidas/obsoletas/inválidas/desconocidas, pérdida de comunicación y degradación; append-only verificado | `api/tests/test_api.py`; `api/tests/test_postgres_api.py`; `ui/src/__tests__/`; `docs/04-modulos/aplicacion-B20.md` |
| T-B21-001 | 2026-12-06 | Validación integral virtual extremo a extremo | RF-001–RF-027; RNF-001–RNF-005; SR-001–SR-014; RES-001–RES-007; P-B35-18 | Superado: 190 casos/1953 comprobaciones C++, 42 PostgreSQL B18, 15 API B20/B21, 1 PostgreSQL API/auth, 6 UI y 4 Playwright; autonomía PostgreSQL, determinismo, prioridad de protecciones, sin reanudación automática; matriz de 53 requisitos; anomalías corregidas | `validation/run_b21.sh`; `docs/05-validacion/matriz-cumplimiento-B21.md`; `docs/05-validacion/validacion-integral-B21.md` |
| T-B14-002 | 2026-12-06 | Control multifamilia en banco virtual | RF-005–RF-011; RNF-001 | Superado: 19 casos/77 comprobaciones de control y 5 casos/92 comprobaciones de catálogo; 16 variantes en RUNNING; bandas por familia; posición, multieje, guarda y determinismo | `tests/test_control.cpp`; `tests/test_family_runtime.cpp`; `docs/04-modulos/control-multifamilia-B14-002.md` |
| T-B19-002 | 2026-12-06 | Protocolos industriales en proceso | RF-014; SR-007 | Superado: 7 casos/61 comprobaciones; Ethernet/FCS, IPv4/UDP, Modbus TCP, PROFINET RT/DCP, OPC UA Read/Write/Browse; excepciones y watchdog | `tests/test_protocols.cpp`; `docs/04-modulos/protocolos-B19-002.md` |
| T-B19-003 | 2026-12-06 | Plataformas ESP32/PLC A/B/C | RF-014; RF-002; SR-007 | Superado: 5 casos/34 comprobaciones; Modbus/OPC UA/PROFINET, watchdog y heartbeat híbrido | `tests/test_platform.cpp`; `docs/04-modulos/plataformas-B19-003.md` |
| T-B21-002 | 2026-12-06 | Validación virtual integral multifamilia | RF-001–RF-027; RNF-001–RNF-005 | Superado en alcance ejecutado: 229 casos/2255 comprobaciones C++, 42 PostgreSQL, 18 API, 7 UI y 5 Playwright; fase no cerrada por microstepping de 2 fases, precisión de inducción/síncrona/SRM y pilas completas PROFINET/OPC UA | `make test`; `api/tests`; `ui/e2e`; `docs/05-validacion/validacion-virtual-integral-B21-002.md` |
| T-B17-002 | 2026-12-06 | Configuración multifamilia persistente | RF-023–RF-026; RNF-002–RNF-004 | Superado: parámetros familiares validados, autorizados, aplicados, auditados y recuperados desde PostgreSQL; 2 pruebas API/PostgreSQL; API degradada rechaza el cambio | `api/tests/test_postgres_api.py`; `tests/test_config.cpp`; `docs/04-modulos/control-multifamilia-B14-002.md` |
| T-B18-002 | 2026-12-06 | Diagnóstico de familia persistido | RF-027; RNF-003 | Superado: eventos/alarmas de familia en `event_log`/`alarm_state`, visibles en API/UI y reconocibles; consulta SQL verificada | `api/tests/test_postgres_api.py`; `api/persistence.py` |
| T-B19-004 | 2026-12-06 | Transporte TCP real e interoperabilidad PROFINET | RF-014; SR-007 | Superado: Modbus TCP y OPC UA sobre socket POSIX loopback; PROFINET controlador-dispositivo con IO/DCP/watchdog; 10 casos/87 comprobaciones | `tests/test_protocols.cpp`; `docs/04-modulos/protocolos-B19-002.md` |
| T-PG-001 | 2026-12-06 | Integración PostgreSQL real aislada | RF-023–RF-027; RNF-002–RNF-004 | Superado: 42 comprobaciones en PostgreSQL 18.7; migraciones 1/2, transacciones y rollback, append-only, configuración/auditoría/eventos/alarmas, desconexión y reconexión idempotente | `tests/test_postgres.cpp`; `tests/run_postgres_test.sh`; `make test-postgres` |

## 4. Reglas

Toda falla se registra y gestiona. Sin evidencia no hay prueba superada. La simulación no es medición física. Toda prueba física requiere RES-003.

## 5. Historial

- 0.1 — 2026-12-06 — B5: plantilla.
- 0.2 — 2026-12-06 — Cierre documental B2–B5; sin validaciones ejecutadas.
- 0.3 — 2026-12-06 — B8: evidencia de pruebas de simulación; sin validación física.
- 0.4 — 2026-12-06 — B9: evidencia de pruebas de simulación; sin validación física.
- 0.5 — 2026-12-06 — B10: evidencia de pruebas de simulación; sin validación física.
- 0.6 — 2026-12-06 — B15: evidencia de supervisión, protecciones, enclavamiento, parada y restablecimiento en simulación; sin validación física ni aceptación de riesgos.
- 0.7 — 2026-12-06 — B15: observabilidad térmica de motor y potencia, inhibición inmediata de habilitación y restablecimiento condicionado; 17 casos y 212 comprobaciones; sin validación física ni aceptación de riesgos.
- 0.8 — 2026-12-06 — B15 diagnóstico y B16: frescura, coherencia y plausibilidad; estados y comandos; habilitación efectiva y atascada baja/alta; B15 19 casos y 330 comprobaciones; B16 12 casos y 133 comprobaciones; sin validación física ni aceptación de riesgos.
- 0.9 — 2026-12-06 — B17: configuración, persistencia, recuperación, criticidad, acceso y auditoría en simulación; 17 casos y 178 comprobaciones; sin PostgreSQL real ni validación física.
- 0.10 — 2026-12-06 — B18 y PostgreSQL real: eventos, fallas, alarmas, retención e integridad; integración B13–B17; PostgreSQL 18.7 aislado con migraciones, transacciones, append-only y reconexión; 4 casos/85 comprobaciones de núcleo y 42 comprobaciones de integración; sin validación física.
- 0.11 — 2026-12-06 — B19: comunicaciones e integración industrial; integridad de mensajes, supervisión de enlace, pérdida, duplicados, obsoletos, fuera de secuencia, reconexión y resincronización, comandos B16, configuración B17, alarmas B18, respuesta segura sin reanudación y Modbus RTU con escenarios B12; 15 casos y 127 comprobaciones; sin validación física.
- 0.12 — 2026-12-06 — B20: API FastAPI y UI React/TypeScript; autenticación local, sesiones, roles, comandos por etapas, configuración, auditoría, alarmas, eventos, navegación, mediciones con estado, pérdida de comunicación y degradación; 12 pruebas API, 1 de integración PostgreSQL 18.7 aislado y 6 de UI; sin validación física.
- 0.13 — 2026-12-06 — B21: validación integral virtual y cierre de Fase III en simulación; Playwright, persistencia de usuarios/sesiones, autonomía e indisponibilidad PostgreSQL, determinismo, prioridad de protecciones y ausencia de reanudación; anomalías corregidas; regresión final y matriz de 53 requisitos; sin validación física.
- 0.14 — 2026-12-06 — Fase III-B (DEC-B21-002): control multifamilia, multieje, protocolos y plataformas; 226 casos/2217 comprobaciones C++, 42 PostgreSQL, 18 API, 7 UI y 5 Playwright; fase virtual integral abierta por brechas documentadas; sin validación física.
- 0.15 — 2026-12-06 — B17/B18/B19: configuración multifamilia persistente, diagnóstico de familia en PostgreSQL/UI, TCP real y PROFINET virtual; 229 casos/2255 comprobaciones C++, 18 API, 7 UI, 5 Playwright; fase abierta por brechas de microstepping de 2 fases, precisión y pilas completas.
- 0.16 — 2026-12-06 — Cierre virtual de Fase III-B: correcciones demostradas de modelos/reguladores (paso a paso 2 fases, signo de par de inducción, síncrona en marco del rotor, amortiguamiento SRM); precisión ≤5 %; PROFINET y OPC UA ampliados; suite completa sin fallos; brechas físicas/normativas separadas; sin validación física.
