# Matriz de cumplimiento y cierre virtual — B21

**Versión:** 1.1 · **Fecha:** 2026-12-06 · **Fase:** B21 / III-B
**Estado:** Validación integral virtual ejecutada; Fase III-B cerrada en alcance virtual tras DEC-B21-002. Sin validación física, industrial, PL/SIL ni aceptación de riesgos.
**Decisiones:** DEC-GOB-033; P-B35-01 a P-B35-23; DEC-B14-001 a DEC-B20-001; DEC-B21-002.

## 0. Ampliación 2026-12-06 — Fase III-B

La validación virtual se amplió a las dieciséis variantes, microstepping de 2 fases, precisión estacionaria ≤5 % con transitorios acotados y asentados, PROFINET (DCP, GSDML, diagnóstico, watchdog, RT/IRT temporal), OPC UA (sesiones, roles, suscripciones, eventos, métodos) y cifrado OPC UA Basic256Sha256 mediante asyncua, multieje y plataformas ESP32/PLC. Las evidencias están en `validacion-virtual-integral-B21-002.md` y `matriz-cobertura-virtual-integral.md`. La Fase III-B se cierra en alcance virtual; los límites físicos/normativos se mantienen separados.

## 1. Criterio de cierre

B21 se cierra en alcance virtual porque:

- La regresión integral final B6–B21 se ejecuta una vez y termina sin fallos.
- Todos los requisitos aprobados disponen de evidencia virtual o documental; los residuales físicos están identificados y no se declaran cumplidos.
- La interfaz, API, núcleo, planta virtual, comunicaciones y PostgreSQL se verifican de extremo a extremo.
- Las anomalías demostradas dentro del alcance virtual se corrigieron y quedaron cubiertas por pruebas.
- No existe evidencia de validación física ni autorización de energización.

## 2. Evidencias utilizadas

| Evidencia | Alcance | Resultado |
|---|---|---|
| `tests/test_simulation.cpp` … `test_communication.cpp` | B6–B19: simulación, modelos, potencia, periféricos, drivers, escenarios, núcleo, movimiento, protecciones, estados, configuración, diagnóstico y comunicaciones | 190 casos y 1953 comprobaciones, 0 fallos |
| `tests/test_postgres.cpp` | B18 sobre PostgreSQL 18.7 real aislado | 42 comprobaciones, 0 fallos |
| `tests/test_config.cpp` | Incluye corrupción de ranuras, recuperación y auditoría B17 | 17 casos, 178 comprobaciones |
| `tests/test_scenarios.cpp` | 35 escenarios B12 y cobertura 50/50 | 11 casos, 272 comprobaciones |
| `api/tests/test_api.py` | API, autenticación, roles, comandos, configuración, alarmas, degradación | 12 pruebas |
| `api/tests/test_b21.py` | Prioridad de protección, pérdida de encoder, determinismo y ausencia de reanudación | 3 pruebas |
| `api/tests/test_postgres_api.py` | Persistencia de configuración, auditoría, eventos, alarmas, usuarios y sesiones | 1 prueba |
| `ui/src/__tests__/` | Formato, estados, navegación por rol, comandos y degradación | 6 pruebas |
| `ui/e2e/` (Playwright/Chromium) | Flujos operativos críticos de interfaz | 4 pruebas |
| `validation/postgres_autonomy_check.py` | Autonomía del controlador, indisponibilidad y recuperación de PostgreSQL | 6 comprobaciones |
| Laboratorio | `http://127.0.0.1:8000/`, PostgreSQL 18.7 aislado, enlace loopback | Operativo |

## 3. Matriz de requisitos funcionales

| Requisito | Evidencia virtual | Estado | Límite residual |
|---|---|---|---|
| RF-001 | B16 133; B21 E2E; B15/B16 suite | Cumplido | Cadena física B22–B27 |
| RF-002 | B16; B19; API 12; Playwright | Cumplido | Autenticación de transporte/TLS de despliegue |
| RF-003 | B15/B16; Playwright parada | Cumplido | Tiempos y frenado físico |
| RF-004 | B15/B16 parada confirmada | Cumplido | Evidencia eléctrica física |
| RF-005 | B14/B15 rampas y frenado | Cumplido | SOA y absorbedor B22 |
| RF-006 | B14/B15 aceleración | Cumplido | Corriente física |
| RF-007 | B14 referencia ±3000 rpm; UI inversión | Cumplido | Calibración física |
| RF-008 | B14 transición con realimentación | Cumplido | Encoder físico |
| RF-009 | B14 PI y márgenes | Cumplido | Parámetros de fabricante B22 |
| RF-010 | B14 anti-windup y signo | Cumplido | Saturación física |
| RF-011 | B14/B15 medición M/T y estados | Cumplido | Resolución real |
| RF-012 | B15/B21 pérdida de encoder | Cumplido | Detección eléctrica de cero |
| RF-013 | B15 sensores y plausibilidad | Cumplido | Sensores reales |
| RF-014 | B19 127; B21 autonomía; Playwright pérdida | Cumplido | Enlace RS-485 físico |
| RF-015 | B15/B21 sobrecorriente y tensión | Cumplido | SOA física |
| RF-016 | B15/B21 temperatura | Cumplido | Clase térmica física |
| RF-017 | B15 bloqueo/pérdida de carga | Cumplido | Carga real |
| RF-018 | B15 aceleración/inversión | Cumplido | Mecánica real |
| RF-019 | B8/B15 fallas de potencia observables | Parcial | B22 propone VNH5019/INA240/ADS8688; cobertura física B24/B25 |
| RF-020 | B15 falla interna; API degradada | Parcial | B22 propone TPS3823/watchdog; verificación B24/B25 |
| RF-021 | B8/B13/B15 pérdida de alimentación | Cumplido | Fuente física |
| RF-022 | B15/B16/B21 reset condicionado | Cumplido | Autorizaciones de planta |
| RF-023 | B17/B20/PG configuración versionada | Cumplido | NV físico B22 |
| RF-024 | B17 recuperación de ranura válida | Cumplido | Corrupción física |
| RF-025 | B17/B20/Playwright criticidad y roles | Cumplido | Matriz de usuarios de planta |
| RF-026 | B17/B18/B20/PG auditoría append-only | Cumplido | Retención operativa real |
| RF-027 | B18/B20/B21 eventos, fallas y alarmas | Cumplido | Cobertura diagnóstica completa |

## 4. Matriz de requisitos no funcionales

| Requisito | Evidencia virtual | Estado | Límite residual |
|---|---|---|---|
| RNF-001 | B14 métricas MF/MG/sobreimpulso/establecimiento | Cumplido | Jitter y plazos físicos |
| RNF-002 | B17 corrupción, recuperación y bloqueo | Cumplido | Almacenamiento físico |
| RNF-003 | B18/B20/PG integridad y trazabilidad | Cumplido | Despliegue y respaldo productivo |
| RNF-004 | B17/B20/B21 roles, sesiones y bloqueo | Cumplido | TLS/proxy y política de planta |
| RNF-005 | B15 falla interna; watchdog virtual | Parcial | B22 propone watchdog físico y cadena independiente; PL/SIL pendiente |

## 5. Matriz de requisitos de seguridad

| Requisito | Evidencia virtual | Estado | Límite residual |
|---|---|---|---|
| SR-001 | B16/B21 habilitación condicionada | Cumplido | Independencia física |
| SR-002 | B16/B19/API comandos validados | Cumplido | Autenticación de red |
| SR-003 | B15/B16/B21 prioridad de protección | Cumplido | Independencia eléctrica |
| SR-004 | B15/B16 parada con evidencia | Cumplido | Medición eléctrica |
| SR-005 | B14/B15 límites de referencia y rampa | Cumplido | Envolvente física |
| SR-006 | B15/B21 realimentación inválida | Cumplido | Encoder y cableado |
| SR-007 | B19/Playwright pérdida de comunicación | Cumplido | Enlace físico |
| SR-008 | B15/B21 OC/OV/UV | Cumplido | SOA y protecciones físicas |
| SR-009 | B15/B21 sobretemperatura | Cumplido | Sensores y clase térmica |
| SR-010 | B15 bloqueo/pérdida de carga | Cumplido | Carga real |
| SR-011 | B15 falla interna; cobertura parcial | Parcial | B22 define medidas y plan; cobertura y PL/SIL pendientes |
| SR-012 | B8/B15/B16 pérdida de alimentación | Cumplido | Fuente física |
| SR-013 | B17/B20 configuración inválida/no autorizada | Cumplido | Almacenamiento físico |
| SR-014 | Documentación, RES-003 y ausencia de energización | Cumplido documental | Autorización física futura |

## 6. Restricciones del sistema

| Requisito | Evidencia | Estado |
|---|---|---|
| RES-001 | Análisis de riesgos B5 y evaluación pendiente | Cumplido documental; evaluación residual pendiente |
| RES-002 | Jerarquía de reducción B5 | Cumplido documental |
| RES-003 | Compuerta de pruebas y autorización | Cumplido documental; no se energizó |
| RES-004 | Sin declaración de conformidad sin evidencia | Cumplido |
| RES-005 | Registro de validaciones y anomalías | Cumplido |
| RES-006 | Límites trazables a decisiones | Cumplido |
| RES-007 | Alcance del banco cubierto | Cumplido documental |

## 7. Anomalías demostradas y corregidas en B21

1. **Velocidad obsoleta tras pérdida de encoder:** B14 conservaba la última medición como válida. Se marca `Invalid`/`Stale` al fallar la lectura; cubierto por `test_b21.py`.
2. **Usuarios y sesiones en memoria:** se añadió la migración 3 (`api_user`, `api_session`), tokens almacenados como SHA-256, recuperación de sesión desde PostgreSQL y revocación al desactivar un usuario.
3. **Tendencias con valores no válidos:** los puntos inválidos o desconocidos se representan como huecos y no como cifras; la validación y el estado se muestran por serie.
4. **Selección de alarmas de comunicación duplicadas:** la prueba E2E selecciona la alarma activa por identificador y verifica su reconocimiento.

### 7.1. Tratamiento B22 de los requisitos parciales

B22 (`docs/04-modulos/seleccion-componentes-B22.md` §10) propone medidas de diseño para RF-019, RF-020, RNF-005 y SR-011:

- **RF-019:** VNH5019A-E con FAULT/CS, INA240A1 y shunt de 5 mΩ, divisor de bus, coherencia PWM–corriente–tensión, detección de circuito abierto y cortocircuito.
- **RF-020 / RNF-005:** watchdog externo TPS3823, task watchdog, brownout, CRC de configuración, colas y pila acotadas, comprobación de plazo; watchdog y diagnóstico del PLC.
- **SR-011:** cadena de habilitación y parada de emergencia por hardware, disparo de sobrecorriente independiente, registro y estado seguro.

Estas medidas **no cambian el estado parcial** de los cuatro requisitos: no se verificaron físicamente, no hay cobertura demostrada de todas las clases de falla y no se evaluó PL/SIL. La verificación corresponde a B24/B25/B26.

## 8. Limitaciones residuales

- Sin validación física, eléctrica, mecánica, ambiental, CEM ni de seguridad funcional.
- Sin atribución PL/SIL, evaluación inicial/residual de riesgos ni aceptación de riesgos.
- TLS/proxy inverso, despliegue de producción, respaldo y operación 24/7 no forman parte de B21.
- Usuarios y sesiones dependen de PostgreSQL para persistir; sin base se conserva la caché en memoria y se informa degradación.
- El banco virtual no demuestra plazos, jitter, aislamiento, niveles RS-485 ni comportamiento de una planta real.
- Cobertura física de fallas de potencia, watchdog y sensores permanece parcial (B22–B27).
- Playwright se ejecutó en Chromium headless; no hay matriz multi-navegador ni dispositivos reales.

## 9. Conclusión

La Fase III se cierra **en simulación**. B6–B21 satisfacen los criterios virtuales y la regresión integral final. No se declara aptitud industrial, conformidad normativa ni aceptación de riesgos. B22–B38 permanecen pendientes de autorización.

## 8. Ampliación Fase III-B (DEC-B21-002)

La matriz anterior conserva su validez para las evidencias B6–B21. La reapertura añade:

| Requisito | Evidencia adicional | Estado |
|---|---|---|
| RF-005, RF-006, RF-007 | Perfiles, referencias y rampas en las siete familias (`tests/test_control.cpp`) | Cumplido virtual |
| RF-008 | Transición y realimentación por familia | Cumplido virtual |
| RF-009, RF-010 | PI, anti-windup y límites por familia | Cumplido virtual |
| RF-011 | Medición y validación de velocidad/ángulo por familia | Cumplido virtual |
| RF-012, RF-013 | Pérdida de realimentación y fallas de sensores en banco | Cumplido virtual |
| RF-014 | Modbus TCP y OPC UA sobre TCP real; PROFINET controlador-dispositivo virtual; plataformas A/B/C | Cumplido virtual; raw/IRT y pila OPC UA completa pendientes |
| RF-015–RF-019 | Protecciones B15 + guarda de familia | Cumplido virtual |
| RF-001–RF-004, RF-022 | Estados, comandos y parada en bancos multifamilia | Cumplido virtual |
| RF-023–RF-027 | Configuración multifamilia persistente con autorización/auditoría/recuperación; eventos y alarmas de familia persistidos | Cumplido virtual |
| RNF-001 | Márgenes y seguimiento por familia | Cumplido virtual con bandas documentadas |
| RNF-005 | Fallas internas y watchdog | Cumplido virtual |

Las brechas de configuración/diagnóstico persistido, transporte y pila completa mantienen abierta la fase virtual integral. No se modifican los criterios aprobados ni se declaran cumplidos los límites físicos.
