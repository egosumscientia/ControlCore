# Validación V-A — integridad transaccional, seguridad y esquemas

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Base:** `f4323b0` · **Alcance:** V-F01–V-F06, V-F08–V-F10 y V-F13.  
**Entorno:** PostgreSQL 18.7 local en macOS, base aislada temporal; sin AWS, máquinas virtuales ni pruebas físicas.

## 1. Resultado

Se resolvieron **10 hallazgos P0**: siete altos (V-F01–V-F06, V-F08) y tres medios (V-F09, V-F10, V-F13). Persisten V-F07 (bloqueo global, expresamente preservado para V-B), V-F11, V-F12 y V-F14–V-F19.

**Evidencia:** 10 pruebas PostgreSQL nuevas, 23 pruebas PostgreSQL totales (incluidas las existentes) y 28 pruebas no-PostgreSQL afectadas; 0 fallos. No se declaran métricas de rendimiento AWS.

## 2. Correcciones por hallazgo

### V-F10 — migraciones

- **Causa:** inicializadores independientes con `CREATE TABLE IF NOT EXISTS`; sólo core/auth registraban versión.
- **Corrección:** `api/migrations.py` con versiones 4 y 5, checksum SHA-256, `pg_advisory_lock`, una transacción por migración y verificación de columnas/FKs. Las versiones 1–3 se conservan como legado sin checksum; 4–5 son verificables.
- **No destructivo:** las migraciones abortan si detectan valores no numéricos u orphans; no borran ni convierten en silencio.
- **Evidencia:** `test_migrations_are_idempotent_and_checksum_verified`, `test_failed_migration_rolls_back_and_preserves_data`; base vacía y base con legado; checksum alterado → rechazo; migración fallida → rollback y datos preservados.

### V-F01/V-F02 — atomicidad de proyectos

- **Causa:** instalación, creación, guardado, clonación e importación ejecutaban escrituras independientes.
- **Corrección:** `PostgresEngineeringStore` usa una conexión de transacción por hilo y anida operaciones; `EngineeringService` decora create/save/clone/import/add_document/set_permissions con una transacción; `PortfolioService` comparte la conexión engineering+spatial (`bind_connection`).
- **Evidencia:** `test_project_create_and_portfolio_install_roll_back` inyecta fallos en documento y aplicación; no quedan proyecto ni plano. `test_install_survives_restart...` conserva idempotencia/restart.

### V-F03 — sincronización

- **Causa:** `PostgresStore` usaba `autocommit=True`; el lote no era atómico.
- **Corrección:** conexión sin autocommit; `sync` ejecuta config/audit/events/alarms en una transacción.
- **Evidencia:** `test_sync_rolls_back_whole_batch` fuerza un evento inválido; la configuración previa no queda insertada.

### V-F04/V-F13 — usuarios y sesiones

- **Causa:** desactivación en dos sentencias autocommit; `lookup_session` no comprobaba `api_user.active` ni el rol vigente.
- **Corrección:** conexión transaccional; `deactivate_user` actualiza usuario y borra sesiones en una transacción; `lookup_session` une `api_user`, exige `active` y devuelve el rol actual.
- **Evidencia:** `test_permission_replacement_and_session_revocation` cambia rol y desactiva; `test_deactivate_rolls_back_if_session_delete_fails` usa un trigger que bloquea el DELETE y verifica rollback del UPDATE.

### V-F05 — permisos

- **Causa:** sólo upsert; los sujetos omitidos conservaban capacidades.
- **Corrección:** `set_permissions` elimina los sujetos ausentes y upserta el conjunto dentro de la transacción del proyecto.
- **Evidencia:** prueba de reemplazo A/B→A; la tabla contiene sólo A.

### V-F06 — auditoría

- **Causa:** `verify_audit` leía 1000 entradas y reiniciaba la cadena.
- **Corrección:** cursor servidor en `REPEATABLE READ`, lectura ascendente por lotes de 500, sin límite; `audit_count` informa el total.
- **Evidencia:** 1005 entradas válidas → `True`; alteración de la entrada 1 → `False`. El lock global se conserva (V-F07).

### V-F08 — históricos numéricos

- **Causa:** `value TEXT` y casts repetidos; sin dominio tipado.
- **Corrección:** `value_numeric NUMERIC` (precisión arbitraria), CHECK `value IS NULL OR value_numeric IS NOT NULL`, backfill validado; las consultas usan `value_numeric` y conservan `value` original.
- **Evidencia:** migración 4; `test_history_numeric_domain_and_rejection` verifica `1.25`, rechazo de `1,25` y CHECK; pruebas existentes de percentiles/potencia conservan resultados.

### V-F09 — integridad referencial

- **Causa:** sin FKs en engineering/spatial/history/report.
- **Corrección:** migración 5 con FKs y políticas RESTRICT; cabezas/revisiones con FKs diferidas; detección previa de orphans que aborta la migración.
- **Evidencia:** `test_foreign_keys_reject_orphans`; suites de persistencia existentes pasan con datos válidos.

## 3. Pruebas ejecutadas

| Suite | Resultado |
| --- | --- |
| `api/tests/test_v_a_postgres.py` | 10 pasadas |
| `test_postgres_api.py`, `test_engineering_postgres.py`, `test_portfolio_postgres.py`, `test_spatial_postgres.py`, `test_reporting_postgres.py` | 13 pasadas |
| Total PostgreSQL | 23 pasadas, 0 fallos |
| `test_api.py`, `test_b47_persistence.py`, `test_history.py`, `test_portfolio_api.py`, `test_spatial_api.py` | 28 pasadas, 1 omitida |

No se ejecutaron pruebas C++: no se modificó código C++. No se midieron latencias, throughput ni costos AWS.

## 4. Migraciones

- **Versión 4:** `value_numeric`, backfill validado y CHECK de dominio.
- **Versión 5:** FKs de documentos/permisos/cabezas/revisiones, planos, históricos e informes/exportaciones.
- **Requisitos:** base con esquemas 1–3; `schema_migration` recibe `name`/`checksum`; el runner detecta checksum divergente, serializa con advisory lock y revierte cada migración fallida.
- **Recuperación:** si falla una migración, la transacción revierte; los datos previos permanecen. La base no se marca como migrada.

## 5. Limitaciones residuales

- **V-F07:** el lock global de `engineering_audit` se conserva; su optimización es V-B.
- **V-F11/V-F12/V-F14–V-F19:** fuera de alcance; no se modificaron.
- **Rendimiento:** sin benchmarks; las pruebas son funcionales. No se extrapolan cifras locales a AWS.
- **Datos reales:** no se probaron volúmenes de producción ni recuperación PITR/S3.
- **Dependencia:** PostgreSQL 18.7 local; el código conserva la comprobación de versión 18.x.

## 6. Calidad y reutilización

- Se reutilizan `PostgresEngineeringStore.transaction`, `PostgresSpatialStore.save/get`, `EngineeringService._transactional` y el esquema existente; no se añadieron dependencias.
- La conexión compartida usa `threading.local` y `bind_connection`, sin duplicar lógica de pooling.
- Los cambios son mínimos: migraciones 4–5, una columna tipada, FKs, transacciones y comprobaciones de sesión/permisos.
- No se implementaron correcciones de V-B ni refactorizaciones generales.
