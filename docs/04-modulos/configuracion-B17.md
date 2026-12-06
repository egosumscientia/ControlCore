# B17 — Configuración, persistencia y acceso

**Bloque:** B17 · **Fecha:** 2026-12-06 · **Estado:** Implementado y verificado en simulación; sujeto a aprobación formal del responsable.
**Decisiones:** DEC-B17-001; P-B35-14 a P-B35-16; P-B35-19.
**Límites:** Configuración, almacenamiento, acceso y auditoría sobre B13–B16. Verificación PostgreSQL real completada en B18. Sin B19–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.

## 1. Alcance

B17 implementa RF-023–RF-026 y RNF-002–RNF-004:

- configuración completa, versionada y validada;
- integridad SHA-256 y esquema versionado;
- dos ranuras no volátiles, escritura atómica y recuperación de la última configuración válida;
- clasificación C1 seguridad, C2 proceso y C3 sintonía, con restricciones por estado, rol y autorización;
- aplicación verificada, reversión y recuperación ante corrupción o escritura interrumpida;
- control de acceso Operador/Técnico/Administrador y auditoría append-only íntegra con retención de un año;
- frontera de persistencia central PostgreSQL propiedad de la API, sin dependencia del núcleo;
- bloqueo de cambios ante indisponibilidad central, conservando la operación con la configuración validada.

No implementa autenticación de red, API REST/WS, comunicaciones, diagnóstico de eventos, interfaz gráfica ni almacenamiento físico. Esos límites pertenecen a B18–B22. La ejecución contra PostgreSQL real se completó en B18 (18.7, instancia aislada).

## 2. Matriz de parámetros

La tabla es única y reside en `include/controlcore/config/parameter.hpp`; la serialización conserva su orden.

| Clase | Parámetros | Rol mínimo | Estados permitidos |
|---|---|---|---|
| C1 seguridad | `oc_preventive_a`, `oc_timed_a`, `oc_instantaneous_a`, `overvoltage_v`, `undervoltage_v`, `motor_warning_c`, `motor_stop_c`, `power_warning_c`, `power_stop_c` | Administrador | Solo `DISABLED` |
| C2 proceso | `max_reference_rpm`, `default_ramp_rpm_s` | Técnico | `DISABLED`, `READY` |
| C3 sintonía | `speed_kp`, `speed_ki`, `antiwindup_s`, `filter_cutoff_hz` | Técnico | `DISABLED`, `READY`; `ENABLED`/`RUNNING` solo con autorización operativa expresa |

Todo cambio exige además identidad autenticada, sesión vigente, autorización explícita, identificador de autorización y motivo. El rol es necesario pero no suficiente. Los parámetros críticos C1 no se modifican en operación; C2 tampoco. C3 en operación se aplica y verifica con reversión disponible.

Las validaciones incluyen finitud, rango, orden de sobrecorriente, subtensión menor que sobretensión y avisos térmicos menores que sus umbrales de parada. No se completan valores ausentes con defectos: una configuración incompleta se rechaza.

## 3. Formato e integridad

Cada configuración contiene `schema=1`, versión positiva, instante de creación y los 15 parámetros. La serialización canónica usa precisión 17 y orden fijo. El frame añade `sha256` sobre el payload canónico; cualquier alteración o truncamiento se detecta antes de usar el contenido.

`Configuration::parse_frame` rechaza magic o esquema desconocidos, metadatos ausentes, parámetros desconocidos, duplicados, ausentes, no finitos o fuera de rango.

## 4. Almacenamiento de doble ranura

`NonVolatileStorage` es el contrato portable; `MemoryNvStorage` permite inyectar escritura rechazada y escritura parcial en simulación.

`DualSlotStore` siempre escribe la ranura inactiva, la relee y compara versión, SHA-256 y valores. La ranura anterior no se toca. Si la escritura se interrumpe, el frame parcial no supera la verificación y la carga selecciona la otra ranura. Con dos frames válidos se elige la versión mayor; versiones iguales con digest distinto se consideran ambiguas y se rechazan.

La recuperación es local: la base de datos no participa. Si ninguna ranura es válida, la configuración se declara inválida y B16 impide la habilitación.

## 5. Aplicación, verificación y reversión

`ConfigurationManager::change` ejecuta, en orden:

1. autenticación, autorización, motivo, rol y matriz estado/criticidad;
2. validación del conjunto completo;
3. comprobación de disponibilidad central;
4. aplicación al objetivo de ejecución y verificación por lectura;
5. commit atómico en ranura y verificación de lectura;
6. persistencia central transaccional de configuración y auditoría;
7. aceptación y actualización de la configuración activa.

Ante fallo de aplicación, verificación, ranura o persistencia central, se restaura la configuración anterior en ejecución y se invalida la ranura recién escrita. El resultado y la reversión se auditan.

`commission` permite una reprovisión controlada por Administrador cuando ninguna ranura es válida; solo en `DISABLED` o `FAULT`, con validación completa y auditoría. No habilita potencia ni sustituye el reset de B16.

## 6. Acceso y auditoría

Roles: Operador (sin cambios ni lectura de auditoría), Técnico (C2/C3 y lectura de auditoría) y Administrador (C1, C2, C3, reprovisión y auditoría). La sesión debe estar vigente.

Cada intento aceptado o rechazado genera registros con: secuencia, instante, identificador de cambio, identidad, rol, autorización, motivo, parámetro, criticidad, valores anterior y nuevo, versiones, hash de configuración, validación, aplicación, resultado y causa de rechazo.

La auditoría es append-only y encadenada por SHA-256; cada entrada incluye el hash anterior. `verify_audit_chain` detecta alteraciones, reordenamientos o eliminaciones. La retención es de un año: la purga elimina solo entradas antiguas y avanza el ancla, conservando verificable el tramo restante. La consulta exige rol Técnico o Administrador con sesión vigente.

## 7. Persistencia central PostgreSQL

P-B35-19 se implementa como frontera de puerto/proveedor:

- `CentralPersistence` es el contrato usado por el núcleo.
- `MemoryCentralPersistence` verifica persistencia y degradación en simulación.
- `api::PostgresConfigurationRepository` implementa el adaptador propiedad de la API sobre `PostgresSession`; el núcleo no incluye ni enlaza un cliente PostgreSQL.
- El esquema versionado define `config_version`, `config_audit`, `event_log` y `test_run`, con auditoría append-only protegida por trigger.
- Configuración y auditoría se escriben en una única transacción.

Si el repositorio no está disponible, `ConfigurationManager` rechaza todo cambio, conserva la configuración validada y la operación continúa. La base no está en el camino de control.

## 8. Integración B13–B16

- B13: `ConfigurationTask` se registra como tarea de 100 ms en el kernel.
- B14: aplica `speed_kp`, `speed_ki`, `antiwindup_s`, `filter_cutoff_hz`, referencia máxima y rampa por defecto.
- B15: aplica umbrales C1 al supervisor.
- B16: propaga validez y consulta el estado real; una configuración inválida impide `READY` y toda habilitación.
- Los cambios C1/C2 se rechazan en operación; C3 en operación exige autorización operativa y verificación.

## 9. Verificación

`tests/test_config.cpp` aporta 17 casos y 178 comprobaciones, 0 fallos:

- round-trip, esquema, rangos, relaciones y SHA-256;
- doble ranura, recuperación y escritura parcial;
- aceptación, aplicación, persistencia y auditoría;
- matriz de criticidad, roles, sesión y autorizaciones;
- indisponibilidad central sin pérdida de operación;
- reversión por fallo de aplicación, verificación o ranura;
- integridad, retención y acceso de auditoría;
- transacciones y esquema PostgreSQL sobre sesión simulada;
- integración real con B13–B16: habilitación bloqueada sin configuración y parámetros aplicados en caliente.

La suite completa `make test` conserva B6–B16 sin regresiones. La verificación real de PostgreSQL se completó en B18 con 42 comprobaciones adicionales.

## 10. Limitaciones

- La verificación PostgreSQL real se completó en B18 sobre 18.7 aislado; el despliegue de producción y el respaldo operativo pertenecen a la API/B20.
- El almacenamiento físico, su resistencia a cortes y su vida útil pertenecen a B22/B24.
- La autenticación se modela como identidad, rol y expiración de sesión; credenciales, tokens y bloqueo por intentos corresponden a la API (P-B35-16/B20).
- No se implementan B19–B38, hardware ni validación física.
- La evidencia es de simulación; no declara conformidad industrial, PL/SIL ni aptitud para uso industrial.

## 11. Trazabilidad

| Requisito | Cobertura B17 | Pendiente |
|---|---|---|
| RF-023 | Validación, SHA-256, dos ranuras, esquema, aplicación verificada y reversión | Verificación física del almacenamiento (B22) |
| RF-024 | Recuperación local, bloqueo de habilitación sin respaldo y reprovisión controlada | Validación física y condiciones de seguridad B22 |
| RF-025 | Matriz C1/C2/C3, estados, roles, autorización, aplicación y reversión | Validación física de parámetros |
| RF-026 | Campos completos, append-only, hash, acceso por rol y retención anual | Autenticación/API B20 y validación física |
| RNF-002 | Integridad y recuperabilidad verificadas en simulación | Medio físico |
| RNF-003 | Integridad y trazabilidad de auditoría | Persistencia PostgreSQL real |
| RNF-004 | Control de acceso y condiciones operativas | Autenticación de API |

## 12. Historial

- 1.0 — 2026-12-06 — Implementación B17: configuración versionada, doble ranura, SHA-256, criticidad, acceso por roles, auditoría append-only, frontera PostgreSQL, integración B13–B16 y 17 casos/178 comprobaciones.
- 1.1 — 2026-12-06 — B18 completa la verificación PostgreSQL real (18.7 aislado, 42 comprobaciones).
