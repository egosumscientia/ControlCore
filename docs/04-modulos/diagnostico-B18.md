# B18 — Diagnóstico, eventos y alarmas

**Bloque:** B18 · **Fecha:** 2026-12-06 · **Estado:** Implementado y verificado en simulación y PostgreSQL 18.7 aislado; sujeto a aprobación formal del responsable.
**Decisiones:** DEC-B18-001; RF-027; RNF-003; P-B35-15; P-B35-19.
**Límites:** Diagnóstico, eventos y alarmas sobre B13–B17. Sin B19–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.

## 1. Alcance

B18 implementa RF-027 y completa la persistencia central iniciada en B17:

- eventos operativos, fallas, alarmas, activaciones de protección y transiciones de estado;
- identificación, tiempo, tipo, severidad, origen, estado, código, causa, contexto, correlación e integridad;
- ciclo de alarma con activación, reconocimiento, resolución y persistencia;
- reconstrucción cronológica y consulta autorizada;
- retención de 90 días para eventos operativos y un año para fallas, protecciones, alarmas y recuperación;
- adaptador PostgreSQL 18.7, esquema versionado (migraciones 1 y 2), transacciones y pruebas sobre una instancia real aislada;
- indisponibilidad y reconexión sin detener el control ni perder el registro local.

No implementa comunicaciones de aplicación, interfaz gráfica, diagnóstico físico de componentes, almacenamiento físico ni validación industrial. Esos límites pertenecen a B19–B24.

## 2. Modelo de eventos

`Event` contiene:

| Campo | Contenido |
|---|---|
| `id` | Secuencia monotónica append-only |
| `timestamp_ns` | Referencia temporal |
| `type` | Transición, comando, protección, falla, alarma, configuración, autodiagnóstico o recuperación |
| `severity` | `Info`, `Warning`, `Trip`, `Critical` (B15) |
| `source` | Núcleo, máquina de estados, árbitro, protección, configuración o diagnóstico |
| `state` | Activo, reconocido, resuelto o registrado |
| `code` | Código estable de falla, protección o evento |
| `cause` | Causa observable |
| `context` | Origen/destino, etapas del comando, versión y validez de configuración |
| `correlation` | Correlación de transición, comando, protección, configuración o alarma |
| `previous_hash`, `entry_hash` | Cadena SHA-256 de integridad |

`EventLog` es append-only. `verify_event_chain` detecta alteración, eliminación o reordenamiento. La consulta exige rol Técnico o Administrador con sesión vigente, filtra por intervalo y correlación, y devuelve orden cronológico.

La purga elimina solo el prefijo vencido y avanza el ancla de integridad. Un evento operativo retiene 90 días; fallas, protecciones, alarmas y recuperación retienen un año.

## 3. Alarmas

`AlarmManager` mantiene alarmas con código, severidad, origen, estado, instantes de activación, reconocimiento y resolución, y correlación. Una activación duplicada de la misma alarma activa no genera un registro nuevo.

El reconocimiento exige actor autenticado y solo cambia el estado de la alarma. **No tiene acceso a protecciones, habilitación ni máquina de estados**, por lo que no puede liberar un enclavamiento B15, rearmar potencia ni provocar una transición B16. La resolución se produce cuando el origen declara la condición eliminada; el reset de protección sigue siendo una acción B15/B16 independiente y condicionada.

Cada activación, reconocimiento y resolución genera eventos y se replica al repositorio central. La tabla `alarm_state` conserva el último estado y es actualizada por upsert; el historial completo permanece en `event_log`.

## 4. Integración B13–B17

`DiagnosticsTask` se registra como tarea de 100 ms en el kernel B13 y observa:

- transiciones B16 con origen, destino, causa e instante;
- resultados de comando con etapas recepción/validación/aceptación/ejecución/verificación y causa de rechazo;
- activaciones, disparos, avisos, enclavamientos y recuperación B15;
- versión, validez y degradación de configuración B17;
- autodiagnóstico explícito.

El diagnóstico es pasivo: no escribe habilitación, no ejecuta resets y no altera el control. Los eventos se registran localmente aunque PostgreSQL no esté disponible.

## 5. Persistencia PostgreSQL real

Se fija como línea de verificación **PostgreSQL 18.7**. El esquema explícito incorpora:

- `schema_migration` con migraciones 1 (B17) y 2 (B18);
- `config_version`, `config_audit`, `event_log`, `alarm_state` y `test_run`;
- triggers append-only sobre `config_audit` y `event_log`;
- escritura transaccional de configuración/auditoría y de eventos/alarmas.

`PostgresConfigurationRepository` y `PostgresDiagnosticsRepository` son propiedad de la API y usan el contrato `PostgresSession`; el núcleo no incluye ni enlaza libpq. La prueba real usa una sesión libpq únicamente en el arnés de pruebas.

Ante indisponibilidad, `DiagnosticsTask` acumula eventos y alarmas localmente y mantiene el control. Al reconectar, `sync` reenvía; los eventos usan `ON CONFLICT (id) DO NOTHING` para repetición idempotente y las alarmas se upsert. Si la tabla de eventos es inmutable, una actualización o borrado es rechazado por trigger.

## 6. Verificación

`tests/test_diagnostics.cpp`: 4 casos y 85 comprobaciones, 0 fallos:

- integridad, retención, acceso y reconstrucción cronológica;
- activación, reconocimiento y resolución de alarmas;
- el reconocimiento no libera protección ni habilita potencia;
- integración B13–B17 con transiciones, comandos, configuración, protección, falla y autodiagnóstico;
- indisponibilidad y reconexión del repositorio;
- reutilización de la clase de falla del escenario B12 `electrical_power_loss_persistent`.

`tests/test_postgres.cpp` sobre PostgreSQL 18.7 aislado: 42 comprobaciones, 0 fallos:

- versión del servidor y migraciones 1/2;
- configuración, auditoría, eventos y alarmas reales;
- transacción con rollback;
- triggers append-only en auditoría y eventos;
- desconexión, indisponibilidad y reconexión con repetición idempotente.

La suite núcleo completa conserva B6–B17 sin regresiones.

## 7. Limitaciones

- La instancia PostgreSQL real es aislada y de prueba; no se declara despliegue de producción, respaldo operativo ni alta disponibilidad.
- La autenticación de API y la interfaz pertenecen a B20.
- La retención en la base central requiere una política operativa de purga de la API; el núcleo implementa la retención local.
- No se implementan B19–B38, hardware ni validación física.
- La evidencia es de simulación y prueba de integración; no declara conformidad industrial, PL/SIL ni aptitud para uso industrial.

## 8. Trazabilidad

| Requisito | Cobertura B18 | Pendiente |
|---|---|---|
| RF-027 | Eventos, fallas, alarmas, protecciones, transiciones, campos, correlación, integridad y consulta | Validación física |
| RNF-003 | Cadena SHA-256, append-only, acceso y retención | Política de purga de API |
| RF-026 | Persistencia y auditoría central verificadas en PostgreSQL real | Operación de producción |
| RF-003/RF-004 | Trazabilidad de protecciones y fallas integrada | Validación física |
| P-B35-15 | Retención 90 días/año y roles | Despliegue |
| P-B35-19 | Esquema versionado, transacciones, modo degradado y reconexión | Respaldo operativo |

## 9. Historial

- 1.0 — 2026-12-06 — Implementación B18: eventos, alarmas, diagnóstico B13–B17, persistencia PostgreSQL 18.7 real, retención, integridad y reconexión; 4 casos/85 comprobaciones y 42 comprobaciones de integración.
