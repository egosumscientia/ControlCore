# Validación V-C.1 — validaciones pendientes del Fundamento V

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Base:** `a81d750` · **Alcance:** pool, restauración, spool, portafolio 100 y respaldo integral.  
**Entorno:** PostgreSQL 18.7 local/macOS, bases aisladas y datos sintéticos; sin AWS, S3, máquinas virtuales ni costos.

## 1. Resultado

Se completaron las cinco validaciones omitidas por el truncamiento de V-C. No se repitieron las 62 pruebas aprobadas. Los 19 hallazgos siguen técnicamente resueltos; la aceptación formal del Fundamento V corresponde a makeAutomatic.

## 2. Pool PostgreSQL

- **Límites y timeout:** pool de 2 conexiones; la tercera espera 0,2 s y lanza `TimeoutError`.
- **Terminación activa:** se termina el backend en uso; la liberación descarta la conexión y la siguiente operación obtiene una nueva.
- **Terminación inactiva:** se termina una conexión devuelta al pool; el health-check `SELECT 1` de adquisición la descarta y la siguiente operación se recupera.
- **Fuga/contaminación:** 20 ciclos no superan el máximo; una transacción fallida no deja la fila insertada ni contaminación en la siguiente conexión.
- **Métrica posterior al health-check:** 20 escritores × 25 operaciones: 0,187 s, **2670 op/s**, p95 **5,1 ms**, pool `created=10`, `available=10`. El health-check añade un viaje por adquisición; sigue muy por encima del baseline 717,8 op/s/p95 32,8 ms de V-B.
- **Prueba:** `test_pool_limits_timeout_termination_and_rollback`.

## 3. Restauración

- **Atomicidad:** `restore_archives` valida todos los archivos/hash antes de insertar, ordena informes antes de exportaciones y ejecuta todas las inserciones en una transacción. Un fallo de FK intermedio revierte también el documento ya insertado.
- **Idempotencia:** repetir la restauración no duplica; una identidad existente con contenido distinto lanza `ValueError` en vez de ocultarse con `ON CONFLICT`.
- **Corrupción:** un archivo alterado se rechaza por SHA-256 antes de cualquier inserción.
- **Prueba:** `test_restore_archives_is_atomic_between_documents_and_exports`; fallo FK entre documento y exportación deja 0 filas en ambas tablas.

## 4. Spool

- **Saturación:** con `CONTROLCORE_HISTORY_GAP_SPOOL_MAX=3`, cinco gaps dejan 3 pendientes y `spool_lost=2`.
- **Disco lleno simulado:** `_write_spool` con `OSError` incrementa `spool_lost` y `last_error`; no hay pérdida silenciosa.
- **Reinicio:** una nueva instancia de `HistoryAcquisition` carga el archivo y descarga los gaps al recuperar PostgreSQL; `gap_id` hace la inserción idempotente.
- **Límite:** el spool es acotado; no se probó muerte abrupta del proceso ni un disco físico lleno.

## 5. Portafolio 100

- **Datos sintéticos aislados:** 100 proyectos, 100 aplicaciones, 100 secuencias, 1000 commissioning y 1000 simulation runs; sin alterar `PROJECT_IDS` ni el catálogo comercial.
- **Consulta agrupada:** 2300 registros en **28,6 ms**, **1 consulta** engineering, pico **2,8 MiB** (`tracemalloc`).
- **Patrón N+1 anterior:** **1214,7 ms** para los mismos 100 proyectos (consultas por proyecto y listados completos).
- **Prueba funcional:** `test_portfolio_list_uses_constant_queries` (V-B) conserva el catálogo real de 8.
- **Límite:** el benchmark de 100 es sintético; no representa 100 proyectos comerciales ni una carga AWS.

## 6. Respaldo integral local

- **Copia:** `pg_dump -Fc` de una base con 1 proyecto, 19 revisiones, 19 auditorías, 1 sesión, 10 migraciones y 13 FKs: **86 165 B**, **0,069 s**.
- **Restauración:** `pg_restore --exit-on-error` en base nueva: **0,079 s**; counts idénticos, `schema_migration=10`, 13 FKs, secuencia `engineering_audit_id_seq=19`.
- **Cadenas:** `PostgresEngineeringStore.verify_audit()` y `PostgresSpatialStore.verify_audit()` devuelven `True` tras restaurar.
- **Archivos:** el archivo de histórico se copió y su SHA-256 (`e13574…dbd8`) coincidió; la fila `history_archive` se restauró.
- **RPO/RTO:** RPO del ensayo = 0 en el instante del dump; con dumps programados el RPO es el intervalo (propuesta 1 h; 5 min exige WAL/PITR). RTO local 0,079 s para 86 KB; no extrapolable a Debian/RDS. Objetivo propuesto: RPO ≤5 min con PITR y RTO ≤30 min, sujeto a ensayo real.
- **Procedimiento:** [`docs/operaciones/respaldo-restauracion-debian13.md`](../operaciones/respaldo-restauracion-debian13.md).

## 7. Pruebas

| Suite | Resultado |
| --- | --- |
| `test_v_c1_postgres.py` | 3 pasadas |
| PostgreSQL V-A/V-B/V-C + V-C.1 + B47 | 39 pasadas (3 nuevas; no se repitieron las 62 previas de otras suites) |
| No-PostgreSQL afectadas | 26 pasadas |

## 8. Limitaciones

- Sin AWS/RDS/S3 ni PITR real; RPO/RTO son objetivos y mediciones locales pequeñas.
- Terminación de conexión simulada con `pg_terminate_backend`; no se probó caída de red prolongada.
- Spool acotado; no se probó muerte abrupta del proceso ni disco físico lleno.
- Portafolio de 100 sintético; el catálogo comercial sigue en 8.
- Restauración local; la copia de archivos y base debe ser consistente.

## 9. Dictamen

Las validaciones V-C.1 están completas. El Fundamento V mantiene **19/19 hallazgos técnicamente resueltos**, con las limitaciones declaradas; la propuesta de aceptación condicionada está en `ACEPTACION_FUNDAMENTO_V.md`. La aceptación formal no se declara.
