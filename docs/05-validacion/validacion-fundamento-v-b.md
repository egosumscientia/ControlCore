# Validación V-B — concurrencia, persistencia y eficiencia PostgreSQL

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Base:** `a53e531` · **Alcance:** V-F07, V-F11, V-F12, V-F14, V-F15 y V-F16.  
**Entorno:** PostgreSQL 18.7 local en macOS, bases aisladas temporales; sin AWS, RDS, S3, máquinas virtuales ni servicios contratados.

## 1. Resultado

Se resolvieron los seis hallazgos V-B. Se preservaron las garantías de V-A: transacciones compartidas, atomicidad engineering+spatial, auditoría completa, permisos y sesiones, `value_numeric` y FKs. Permanecen V-F17–V-F19 para V-C.

**Pruebas:** 6 pruebas V-B nuevas; 32 pruebas PostgreSQL totales y 26 no-PostgreSQL afectadas, 0 fallos. Las métricas son locales y acotadas; no se extrapolan a AWS.

## 2. V-F07 — concurrencia de auditoría

- **Causa:** cada transacción de ingeniería tomaba `LOCK TABLE engineering_audit IN SHARE ROW EXCLUSIVE MODE` al inicio, serializando todas las escrituras.
- **Corrección:** se eliminó el lock de tabla; la cadena global se serializa con `pg_advisory_xact_lock(hashtext('controlcore.engineering.audit'))` sólo al leer/insertar el tail de auditoría. El lock es transaction-scoped y se libera en commit/rollback. La secuencia, orden de confirmación y cadena SHA-256 se conservan; no se introducen secuencias ni cadenas independientes.
- **Antes:** 20 escritores × 25 operaciones: 0,697 s, **717,8 op/s**, p95 **32,8 ms**, máximo 35,9 ms.
- **Después:** 0,577 s, **866,8 op/s**, p95 **26,7 ms**, máximo 29,1 ms; 500 entradas, cadena verificada, sin deadlocks ni bifurcaciones.
- **Prueba:** `test_audit_chain_survives_20_concurrent_writers` (200 entradas, 20 hilos). El bloqueo residual se justifica porque la cadena global exige un único orden de confirmación.

## 3. V-F11 — inmutabilidad de auditoría espacial

- **Causa:** `spatial_audit` era mutable; `import_revision` actualizaba `detail`.
- **Corrección:** migración 6 añade `previous_entry_hash`, `entry_hash`, `chain_version` y trigger append-only; las filas nuevas (versión 2) se encadenan por `spatial_id` con SHA-256 y lock asesor; las históricas quedan `chain_version=0` y se preservan. `import_revision` ya no actualiza la auditoría; el detalle va en la inserción.
- **Evidencia:** `test_spatial_audit_is_append_only_and_detects_tamper`; UPDATE/DELETE rechazados; una fila insertada con hash inválido hace `verify_audit()` falso. Los históricos no se reescriben.

## 4. V-F12 — retención y archivado

- **Causa:** sólo se archivaban muestras; agregados, eventos e informes no aplicaban política; el archivo era local sin restauración.
- **Corrección:** `apply_retention` aplica las políticas a `samples`, `aggregates` (intervalos de estado), `events` (proyección y gaps) y `reports` (exportaciones e informes). Cada tabla usa lectura por cursor de servidor, archivo JSONL, fsync, SHA-256 verificado, fila `history_archive.table_name`, borrado por lotes y transacción. `restore_archive` verifica hash, restaura con `ON CONFLICT DO NOTHING` y reajusta la secuencia. El almacenamiento local persistente sigue siendo la opción implementada; no se impone S3 ni se verificó un adaptador externo.
- **Evidencia:** `test_retention_archives_all_categories_and_restores_samples`; archiva 1 muestra, 1 intervalo, 1 evento y 2 filas de informe; restaura la muestra y conserva SHA-256. Los informes se archivan exportaciones antes que documentos para respetar la FK.
- **Límite:** no se probó restauración de informes ni un backend S3; quedan como integración externa no verificada.

## 5. V-F14 — pool de conexiones

- **Causa:** una conexión nueva por operación.
- **Corrección:** `api/pg_pool.py`, pool acotado sin dependencias externas, clave `(URI, autocommit, row_factory)`, máximo y timeout configurables (`CONTROLCORE_PG_POOL_MAX`, `CONTROLCORE_PG_POOL_TIMEOUT`), ROLLBACK + `pg_advisory_unlock_all()` al devolver, descarte de conexiones defectuosas y cierre ordenado. Compatible con transacciones compartidas de V-A.
- **Métrica:** 20 escritores × 25 operaciones: 0,127 s, **3932,4 op/s**, p95 **3,6 ms**, pool `created=10`, `available=10`, `max_size=10`; 12 backends en `pg_stat_activity`.
- **Evidencia:** `test_pool_is_bounded_and_reuses_connections`; 30 operaciones, `created ≤ max_size`, cadena verificada.

## 6. V-F15 — integridad documental

- **Causa:** el upsert permitía sustituir metadatos/contenido de una revisión.
- **Corrección:** el store verifica `sha256` y `bytes` contra el contenido, bloquea la fila existente, rechaza cualquier sustitución de hash/tamaño/contenido y sólo completa contenido ausente. Migración 7 añade CHECK de formato SHA-256 y de tamaño de contenido. Las revisiones históricas no se sobrescriben.
- **Evidencia:** `test_document_hash_is_enforced_and_not_substituted`; contenido alterado en la misma revisión → `EngineeringConflict`; los documentos históricos conservan su revisión.

## 7. V-F16 — consultas N+1

- **Causa:** `portfolio.list` consultaba por proyecto y repetía listados completos de commissioning y runs.
- **Corrección:** `PostgresEngineeringStore.portfolio_records()` obtiene cabezas/revisiones de los cinco tipos en una consulta; `PostgresSpatialStore.get_many()` obtiene los planos en otra; `PortfolioService._list_batched` reconstruye la misma semántica y orden. El camino en memoria conserva el comportamiento anterior.
- **Métrica:** 8 proyectos (catálogo real), 100 commissioning y 100 simulation runs: antes **16,03 ms**, después **2,03 ms** (−87,3 %); consultas de listado **2** (una engineering, una spatial) en lugar de N+1.
- **Evidencia:** `test_portfolio_list_uses_constant_queries` verifica `records=1`, `spatial=1` y resultados equivalentes. El catálogo de portafolio está limitado a 8 proyectos; no se inventaron 100 proyectos de producto.

## 8. Pruebas y métricas

| Suite | Resultado |
| --- | --- |
| `test_v_b_postgres.py` | 6 pasadas |
| Suites PostgreSQL existentes + V-A + V-B + B47 | 32 pasadas, 0 fallos |
| `test_api.py`, `test_history.py`, `test_portfolio_api.py`, `test_spatial_api.py` | 26 pasadas |

Benchmarks: 500 operaciones/20 hilos para V-F07/V-F14; 10 repeticiones para V-F16. Entorno local macOS/PostgreSQL 18.7, sin AWS. No se midieron RDS, S3, latencia de red ni costos.

## 9. Referencias

- PostgreSQL 18, §13.2 Transaction Isolation: https://www.postgresql.org/docs/18/transaction-iso.html
- PostgreSQL 18, §13.3 Explicit Locking (advisory locks): https://www.postgresql.org/docs/18/explicit-locking.html
- PostgreSQL 18, §19.4 Resource Consumption: https://www.postgresql.org/docs/18/runtime-config-resource.html
- PostgreSQL 18, §24.1 Routine Vacuuming: https://www.postgresql.org/docs/18/routine-vacuuming.html
- PostgreSQL 18, §25.3 Continuous Archiving and PITR: https://www.postgresql.org/docs/18/continuous-archiving.html
- PostgreSQL 18, §32.1 Connection Control: https://www.postgresql.org/docs/18/libpq-connect.html
- PostgreSQL 18, §41.10 Trigger Functions y `CREATE TRIGGER`: https://www.postgresql.org/docs/18/plpgsql-trigger.html

## 10. Limitaciones y bloqueos

- **V-F07:** la serialización del append de auditoría es residual e indispensable para la cadena global; su alcance se redujo, no se eliminó. En transacciones con varios registros el lock se mantiene desde el primer append hasta el commit; la medición usa una operación por transacción.
- **V-F12:** no se verificó S3 ni restauración de informes; el archivo local persistente es la opción validada.
- **V-F14:** pool propio, no PgBouncer; no se probaron fallos de red ni campañas largas.
- **V-F16:** el catálogo real tiene 8 proyectos; el benchmark no usa 100 proyectos de producto.
- **V-F17–V-F19:** abiertos para V-C.
- No se declara aceptación del Fundamento V ni rendimiento AWS.
