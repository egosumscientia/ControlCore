# Auditoría del Fundamento V — Integridad, persistencia y gestión de datos

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Base:** `640ad76` · **Intervención:** V (apertura)  
**Método:** auditoría estática de código, esquemas y pruebas existentes. **No** se ejecutaron pruebas, benchmarks, despliegues AWS ni máquinas virtuales. No se modificó código de producción.

## 1. Resumen ejecutivo

Se inventariaron 14 componentes de persistencia y se revisaron los esquemas, transacciones, consultas, migraciones, permisos y recuperación. Resultado inicial: **19 hallazgos** (8 altos, 8 medios, 3 bajos). Los altos afectan atomicidad de instalación/importación, permisos revocados, verificación de auditoría, sincronización de configuration/audit/events, concurrencia global y representación numérica de históricos.

**Estado V-A:** resueltos V-F01, V-F02, V-F03, V-F04, V-F05, V-F06, V-F08, V-F09, V-F10 y V-F13.
**Estado V-B:** resueltos V-F07, V-F11, V-F12, V-F14, V-F15 y V-F16.
**Estado V-C:** resueltos V-F17, V-F18 y V-F19; V-F12 completó la restauración de informes. Los 19 hallazgos quedan técnicamente resueltos; V-C.1 completó las validaciones de pool, restauración, spool, portafolio 100 y respaldo local. Evidencia en [`validacion-fundamento-v-a.md`](validacion-fundamento-v-a.md), [`validacion-fundamento-v-b.md`](validacion-fundamento-v-b.md) y [`validacion-fundamento-v-c.md`](validacion-fundamento-v-c.md).

La aceptación formal del Fundamento V corresponde a makeAutomatic; la propuesta técnica consolidada está en [`ACEPTACION_FUNDAMENTO_V.md`](ACEPTACION_FUNDAMENTO_V.md). Las conclusiones de rendimiento son locales y estructurales; no hay mediciones AWS.

### 1.1 Estado de hallazgos tras V-A/V-B/V-C

| Hallazgo | Severidad | Estado V-A |
| --- | --- | --- |
| V-F01 | Alta | Resuelto: transacción de instalación. |
| V-F02 | Alta | Resuelto: proyecto/hijos/importación atómicos. |
| V-F03 | Alta | Resuelto: sync en una transacción. |
| V-F04 | Alta | Resuelto: desactivación atómica. |
| V-F05 | Alta | Resuelto: reemplazo de permisos. |
| V-F06 | Alta | Resuelto: auditoría completa >1000. |
| V-F07 | Alta | Resuelto V-B: advisory lock sólo en append. |
| V-F08 | Alta | Resuelto: `value_numeric NUMERIC`. |
| V-F09 | Media | Resuelto: FKs validadas. |
| V-F10 | Media | Resuelto: migraciones 4–5. |
| V-F11 | Media | Resuelto V-B: append-only + hash chain. |
| V-F12 | Media | Resuelto V-B: retención por categorías y restore local. |
| V-F13 | Media | Resuelto: sesión activa/rol vigente. |
| V-F14 | Media | Resuelto V-B: pool acotado. |
| V-F15 | Media | Resuelto V-B: integridad documental. |
| V-F16 | Media | Resuelto V-B: listado agrupado. |
| V-F17 | Baja | Resuelto V-C: identificadores autorizados. |
| V-F18 | Baja | Resuelto V-C: métricas y spool duradero. |
| V-F19 | Baja | Resuelto V-C: restricciones de dominio. |

## 2. Inventario y cobertura

| Componente | Función | V.1 | V.2 | V.3 | V.4 | V.5 |
| --- | --- | --- | --- | --- | --- | --- |
| `include/controlcore/api/postgres_schema.hpp` | Esquema base B17/B18 | Auditado | Parcial | Parcial | Parcial | Parcial |
| `include/controlcore/api/postgres_session.hpp` | Interfaz de sesión | Auditado | Parcial | — | — | Parcial |
| `postgres_configuration_repository.hpp` | Configuración/auditoría | Auditado | Auditado | Parcial | Parcial | Parcial |
| `postgres_diagnostics_repository.hpp` | Eventos/alarmas | Auditado | Auditado | Parcial | Parcial | Parcial |
| `api/persistence.py` | Espejo configuración/eventos | Auditado | Auditado | Parcial | Parcial | Parcial |
| `api/auth_store.py` | Usuarios/sesiones | Auditado | Auditado | Parcial | Parcial | Auditado |
| `api/engineering_store.py` | Revisiones/cabezas/auditoría | Auditado | Auditado | Parcial | Parcial | Parcial |
| `api/engineering_service.py` | Proyectos/artefactos/bundles | Auditado | Auditado | Parcial | Parcial | Parcial |
| `api/portfolio_service.py` | Instalación/restauración | Auditado | Auditado | Auditado | Parcial | Parcial |
| `api/spatial_store.py` | Planos/revisiones | Auditado | Auditado | Parcial | Parcial | Parcial |
| `api/history_store.py` | Históricos/informes/archivo | Auditado | Auditado | Auditado | Auditado | Parcial |
| `api/history_acquisition.py` | Cola/lotes | Auditado | Auditado | Parcial | Parcial | Parcial |
| `api/report_*.py` | Informes/exportación | Auditado | Parcial | Parcial | Parcial | Parcial |
| Pruebas PostgreSQL existentes | Evidencia funcional | Auditado | Parcial | Parcial | Parcial | Parcial |

**Cobertura:** esquemas y consultas principales, 100 % de los componentes prioritarios; transacciones y recuperación, parcial; rendimiento y AWS, sólo estructural. No se revisaron logs ni volúmenes reales.

## 3. Hallazgos

### V-F01 — Instalación de portafolio no atómica (Alta)

- **Ubicación:** `api/portfolio_service.py:81-222` (`install`, `_install_one`).
- **Causa:** crea plano, proyecto, dimensionamiento, aplicación, secuencia, protocolos, simulación, puesta en marcha e informe mediante llamadas independientes; no hay una transacción común.
- **Consecuencia:** un fallo intermedio deja un proyecto parcial; `install` posterior lo considera “existing” y no repara los artefactos faltantes.
- **Evidencia:** flujo secuencial sin `transaction` ni compensación; `existing` sólo comprueba la cabeza del proyecto.
- **Corrección mínima:** transacción única engineering+spatial o saga con compensación idempotente; estado `installing` y reintento.
- **Verificación:** inyección de fallo en cada paso; 0 filas huérfanas y reintento converge.

### V-F02 — Proyecto, hijos e importación sin atomicidad (Alta)

- **Ubicación:** `api/engineering_service.py:163-190, 192-237, 273-280, 327-363`.
- **Causa:** `create_project`/`save_project` graban la revisión y luego documentos/permisos; `clone_project` e `import_bundle` crean proyecto y artefactos por separado.
- **Consecuencia:** proyecto aprobado sin documentos/permisos, importación parcial o artefactos de un bundle sin proyecto.
- **Evidencia:** `_persist_project_children` y bucles `store.create` fuera de transacción.
- **Corrección mínima:** una transacción por operación lógica; inserciones por lote y rollback.
- **Verificación:** fallo simulado tras la primera inserción; base sin residuos.

### V-F03 — `sync` con autocommit y sin transacción de lote (Alta)

- **Ubicación:** `api/persistence.py:25-30, 109-233`.
- **Causa:** `_connect` usa `autocommit=True`; `sync` inserta configuraciones, auditoría, eventos y alarmas en sentencias separadas.
- **Consecuencia:** un fallo intermedio deja espejos parciales y rompe la correspondencia evento/auditoría; no hay rollback.
- **Evidencia:** `autocommit=True` y ausencia de `connection.transaction()`.
- **Corrección mínima:** `autocommit=False`, una transacción por lote, upserts idempotentes.
- **Verificación:** fallo tras la primera inserción; 0 filas del lote.

### V-F04 — Desactivación de usuario no atómica (Alta)

- **Ubicación:** `api/auth_store.py:134-150`.
- **Causa:** `UPDATE api_user` y `DELETE api_session` se ejecutan en autocommit separado.
- **Consecuencia:** si el segundo falla, el usuario queda inactivo pero sus sesiones siguen válidas hasta expirar.
- **Evidencia:** dos `execute` sin transacción.
- **Corrección mínima:** transacción única; `lookup_session` debe unir `api_user.active`.
- **Verificación:** fallo between statements; token rechazado.

### V-F05 — Permisos revocados permanecen (Alta)

- **Ubicación:** `api/engineering_store.py:538-548`; `api/engineering_service.py:409-415`.
- **Causa:** `set_permissions` sólo hace upsert de la lista recibida; no elimina sujetos ausentes.
- **Consecuencia:** un usuario retirado conserva capabilities en `engineering_permission`.
- **Evidencia:** ausencia de `DELETE ... WHERE subject NOT IN (...)`.
- **Corrección mínima:** reemplazo transaccional del conjunto; auditoría del cambio.
- **Verificación:** conceder A/B, revocar A; A recibe 403.

### V-F06 — `verify_audit` sólo verifica 1000 entradas (Alta)

- **Ubicación:** `api/engineering_store.py:502-510`; `api/engineering_service.py:309-311`.
- **Causa:** `audit_entries(limit=1000)` y `previous=""`; con más de 1000 filas el primer `previous_entry_hash` no es vacío y la verificación falla; las anteriores no se comprueban.
- **Consecuencia:** falsa alarma de corrupción o tampering antiguo no detectado.
- **Evidencia:** límite fijo y reinicio de cadena en el sufijo.
- **Corrección mínima:** paginación keyset por `id` ascendente sin límite; verificar toda la cadena.
- **Verificación:** 1001+ entradas válidas → true; alterar una antigua → false.

### V-F07 — Bloqueo global de auditoría serializa escrituras (Alta)

- **Ubicación:** `api/engineering_store.py:347-354`.
- **Causa:** cada transacción toma `LOCK TABLE engineering_audit IN SHARE ROW EXCLUSIVE MODE`.
- **Consecuencia:** todas las escrituras de ingeniería se serializan; contención y riesgo de espera/latencia en AWS económico.
- **Evidencia:** lock de tabla completa en `transaction()`.
- **Corrección mínima:** secuencia/cadena por registro o cola de auditoría append-only con `INSERT ... RETURNING`; evitar lock global.
- **Verificación:** 20 escritores concurrentes sin deadlock; throughput medido.

### V-F08 — Históricos numéricos almacenados como texto (Alta)

- **Ubicación:** `api/history_store.py:125-143, 1233-1300`.
- **Causa:** `history_sample.value TEXT`; las consultas hacen `value::numeric` sin CHECK ni tipo numérico.
- **Consecuencia:** un valor no numérico rompe estadísticas; no hay orden/índice numérico; precisión dependiente del texto.
- **Evidencia:** columna TEXT y casts en `minimum/maximum/mean/p50/p95`.
- **Corrección mínima:** columna `NUMERIC`/`DOUBLE PRECISION` validada, conservando texto de procedencia; CHECK.
- **Verificación:** inserción inválida rechazada; estadísticas sobre 1M filas.

### V-F09 — Integridad referencial incompleta (Media)

- **Ubicación:** `api/engineering_store.py:37-107`; `api/spatial_store.py:28-64`; `api/history_store.py:107-258`.
- **Causa:** no hay FK entre revisión/cabeza/documento/permiso, plano/revisión/auditoría, sesión/muestra/intervalo/evento/gap, informe/exportación.
- **Consecuencia:** filas huérfanas, restauraciones incompletas y cabezas que apuntan a revisiones inexistentes.
- **Evidencia:** DDL sin `REFERENCES`.
- **Corrección mínima:** FK con `ON DELETE RESTRICT`/`CASCADE` según ciclo de vida; validación de cabezas.
- **Verificación:** inserciones huérfanas rechazadas; consulta de huérfanos = 0.

### V-F10 — Migraciones no versionadas ni ordenadas (Media)

- **Ubicación:** `include/controlcore/api/postgres_schema.hpp:6-18`; `api/auth_store.py:20-44`; inicializadores de engineering/spatial/history.
- **Causa:** cada módulo aplica `CREATE TABLE IF NOT EXISTS`; sólo core/auth insertan `schema_migration`.
- **Consecuencia:** deriva de esquema, upgrades no reproducibles, imposibilidad de rollback ordenado.
- **Evidencia:** múltiples `initialize()` independientes y DDL ad hoc.
- **Corrección mínima:** runner único con versiones/checksums y transacción por migración.
- **Verificación:** base vacía, upgrade y downgrade; drift check.

### V-F11 — Auditoría espacial mutable y sin cadena (Media)

- **Ubicación:** `api/spatial_store.py:46-64, 318-333`.
- **Causa:** `spatial_audit` no tiene trigger append-only ni hash encadenado; `import_revision` actualiza `detail`.
- **Consecuencia:** la auditoría del plano puede alterarse sin evidencia.
- **Evidencia:** `UPDATE spatial_audit` y ausencia de `previous_hash`.
- **Corrección mínima:** append-only + hash chain; detalle en tabla separada.
- **Verificación:** UPDATE/DELETE rechazados; verificación de cadena.

### V-F12 — Retención parcial y archivo local (Media)

- **Ubicación:** `api/history_store.py:1459-1550`; `api/service.py:608-616`.
- **Causa:** `archive_and_purge` sólo procesa `history_sample`; las políticas de aggregates/events/reports no se aplican; el archivo se guarda en disco local.
- **Consecuencia:** crecimiento no acotado de eventos/informes; pérdida de archivos al reemplazar la instancia AWS.
- **Evidencia:** categoría fija `"samples"` y `Path(archive_dir)` local.
- **Corrección mínima:** archivado por categoría; objeto S3 con checksum; restauración verificada.
- **Verificación:** job de retención por categoría; restore desde S3.

### V-F13 — Sesión conserva rol y no comprueba usuario activo (Media)

- **Ubicación:** `api/auth_store.py:33-47, 176-205`.
- **Causa:** `api_session.role` duplica el rol y `lookup_session` no une `api_user.active`; un cambio de rol no revoca sesiones.
- **Consecuencia:** privilegios obsoletos hasta la expiración.
- **Evidencia:** consulta sólo a `api_session`.
- **Corrección mínima:** derivar rol de `api_user`, comprobar `active`, revocar al cambiar rol.
- **Verificación:** rol cambiado/deactivado; token antiguo rechazado.

### V-F14 — Conexión nueva por operación (Media)

- **Ubicación:** `api/persistence.py:25-30`; `api/engineering_store.py:307-312`; `api/spatial_store.py:166-171`; `api/auth_store.py:54-60`.
- **Causa:** no hay pool; cada operación abre/cierra psycopg.
- **Consecuencia:** latencia y consumo de conexiones en AWS; agotamiento bajo carga.
- **Evidencia:** `psycopg.connect` por llamada.
- **Corrección mínima:** pool acotado con timeout y reciclado; reutilizar en lecturas.
- **Verificación:** carga concurrente; backends ≤ límite y p95.

### V-F15 — Documento y contenido separados (Media)

- **Ubicación:** `api/engineering_service.py:366-407`; `api/engineering_store.py:512-522`.
- **Causa:** `add_document` guarda primero la revisión del proyecto y luego el contenido; el `ON CONFLICT` actualiza contenido sin verificar el hash en DB.
- **Consecuencia:** proyecto referencia un documento cuyo contenido falta o no coincide.
- **Evidencia:** dos commits separados; `sha256` no es CHECK.
- **Corrección mínima:** transacción única; verificar `sha256`/`bytes` en inserción; almacenamiento content-addressed.
- **Verificación:** fallo entre pasos; hash/size verificados.

### V-F16 — N+1 en listado de portafolio (Media)

- **Ubicación:** `api/portfolio_service.py:35-72`.
- **Causa:** por cada proyecto se consultan cabeza, aplicación, secuencia, todos los commissioning y todos los simulation_run; los listados completos se repiten.
- **Consecuencia:** O(P·N) y transferencia creciente con históricos.
- **Evidencia:** bucles con `store.get`/`store.list` dentro de `list`.
- **Corrección mínima:** consultas agregadas por proyecto/ids o vista materializada.
- **Verificación:** número de queries constante; p95 con 100 proyectos.

### V-F17 — SQL construido con f-strings (Baja)

- **Ubicación:** `api/history_store.py:1055-1072, 1441-1443`.
- **Causa:** `table`/`order` y nombres de tabla se interpolan; hoy son constantes.
- **Consecuencia:** riesgo de inyección si un llamador futuro pasa entrada no confiable.
- **Evidencia:** `f"SELECT * FROM {table}"`.
- **Corrección mínima:** enum/whitelist de tablas y columnas.
- **Verificación:** intento con identificador no permitido rechazado.

### V-F18 — Métricas y gaps de históricos imprecisos (Baja)

- **Ubicación:** `api/history_acquisition.py:389-408`; `api/history_store.py:930-1000`.
- **Causa:** `append_*` devuelve `len(batch)` aunque `ON CONFLICT DO NOTHING` omita duplicados; si la BD cae, `_record_gap` también falla y el gap no queda registrado.
- **Consecuencia:** `written` sobreestima y la pérdida durante indisponibilidad no siempre es visible.
- **Evidencia:** retorno fijo y gap en el mismo store caído.
- **Corrección mínima:** contar `rowcount` real; spool local durable para gaps.
- **Verificación:** duplicados y caída; contadores y gaps exactos.

### V-F19 — Restricciones de dominio ausentes (Baja)

- **Ubicación:** `api/engineering_store.py:48-104`; `api/auth_store.py:24-40`.
- **Causa:** `status`, `record_type`, `role`, `severity`, `state` son TEXT/smallint sin CHECK; `revision` INTEGER sin cota.
- **Consecuencia:** estados y roles inválidos; desbordamiento futuro.
- **Evidencia:** DDL sin CHECK/ENUM.
- **Corrección mínima:** CHECK/ENUM y límites; migración validada.
- **Verificación:** inserciones inválidas rechazadas.

## 4. Plan priorizado

| Prioridad | Hallazgos | Objetivo |
| --- | --- | --- |
| P0 — antes de producción/AWS | V-F01–V-F06, V-F08, V-F09, V-F10, V-F13 | Atomicidad, permisos, auditoría, tipos, FK, migraciones y sesiones. |
| P1 — antes de carga real | V-F07, V-F11, V-F12, V-F14, V-F15, V-F16 | Concurrencia, auditoría espacial, retención/S3, pool, documento, N+1. |
| P2 — mejora continua | V-F17–V-F19 | Defensa de consultas, métricas y dominios. |

No se implementan correcciones en esta intervención.

## 5. Criterios cuantitativos de aceptación

1. **Atomicidad:** inyección de fallo en cada paso de install/import/save/deactivate/sync deja 0 filas parciales; reintento converge.
2. **Permisos:** revocación efectiva en la siguiente petición; 0 concesiones obsoletas.
3. **Auditoría:** verificación de todas las entradas (no 1000) y detección de alteración antigua; 0 falsos positivos.
4. **Integridad referencial:** 0 filas huérfanas en las relaciones declaradas; FK aplicadas.
5. **Migraciones:** base vacía, upgrade y downgrade reproducibles; checksum sin drift.
6. **Concurrencia:** 20 escritores concurrentes sin deadlock; p95 de escritura definido y medido.
7. **Consultas:** listado de portafolio con número constante de queries; históricos con p95 objetivo (p. ej. 500 ms a 1M filas) medido antes de aceptar.
8. **Conexiones:** pool acotado; backends ≤ límite configurado; sin agotamiento bajo carga.
9. **Recuperación:** RPO/RTO declarados y simulacro de restauración; archivos y BD consistentes.
10. **Retención:** todas las categorías con política aplicada; archivo en almacenamiento duradero.

Los valores de p95/RPO/RTO son objetivos propuestos; no se midieron en esta auditoría.

## 6. Riesgos y limitaciones residuales

- **Estático:** no se ejecutaron pruebas, benchmarks, `EXPLAIN`, AWS ni PostgreSQL real en esta intervención.
- **Volumen:** no se dispone de datos de producción; los hallazgos de rendimiento son estructurales, no mediciones.
- **AWS:** no se auditó una cuenta, VPC, RDS, S3, IAM ni costos reales; sólo el código.
- **Normativo:** no se declara conformidad de seguridad, protección de datos ni residencia.
- **Backup:** no hay procedimiento documentado de PITR/restauración en el repositorio; se propone RDS PITR + S3 + simulacro.
- **Dependencias:** `psycopg`/`psycopg_pool` no se evaluaron por versión ni CVEs en esta auditoría.

## 7. Dictamen

El dictamen inicial mantenía abierto el Fundamento V: existían 8 hallazgos altos y no había evidencia AWS. Tras V-A/V-B/V-C/V-C.1, los **19/19 hallazgos están técnicamente resueltos** y makeAutomatic otorgó **aceptación formal condicionada** el 2026-12-07, limitada al alcance local y sujeta a las obligaciones de validación experimental, normativa, operativa y AWS. No se declara aceptación plena ni rendimiento AWS.

## 8. Referencias

- PostgreSQL 18, §5.5 Constraints: https://www.postgresql.org/docs/18/ddl-constraints.html
- PostgreSQL 18, §13.2 Transaction Isolation: https://www.postgresql.org/docs/18/transaction-iso.html
- PostgreSQL 18, §19.4 Resource Consumption: https://www.postgresql.org/docs/18/runtime-config-resource.html
- PostgreSQL 18, §24.1 Routine Vacuuming: https://www.postgresql.org/docs/18/routine-vacuuming.html
- PostgreSQL 18, §25.3 Continuous Archiving and PITR: https://www.postgresql.org/docs/18/continuous-archiving.html
- PostgreSQL 18, §32.1 Connection Control: https://www.postgresql.org/docs/18/libpq-connect.html
- Código y pruebas citados en cada hallazgo; pruebas PostgreSQL existentes en `api/tests/test_*postgres*.py`.
