# Validación V-C — robustez residual y aceptación del Fundamento V

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Base:** `a0d505b` · **Alcance:** V-F17, V-F18, V-F19 y restauración integral de V-F12.  
**Entorno:** PostgreSQL 18.7 local en macOS, bases aisladas; sin AWS, RDS, S3, máquinas virtuales ni servicios contratados.

## 1. Resultado

Se resolvieron V-F17, V-F18 y V-F19 y se completó la restauración de todas las categorías de V-F12. Los 19 hallazgos del Fundamento V quedan técnicamente resueltos. makeAutomatic otorgó la aceptación formal condicionada el 2026-12-07 en `ACEPTACION_FUNDAMENTO_V.md`.

**Pruebas:** 4 pruebas V-C nuevas; 36 PostgreSQL totales y 26 no-PostgreSQL afectadas, 0 fallos. Las métricas de V-A/V-B se conservan; no se extrapolan a AWS.

## 2. V-F17 — identificadores SQL

- **Causa:** `_select` y el archivado componían tablas/ordenamientos con f-strings; los llamadores actuales eran constantes, pero la API aceptaba identificadores no validados.
- **Corrección:** `HISTORY_TABLES`, `SELECT_ORDERS` y `ARCHIVE_TIME_SQL` son listas autorizadas. `_select` rechaza tabla/orden fuera de la lista; `_archive_table` exige tabla y predicado exactos; `retention_status` valida tablas; `restore_archive` conserva su lista blanca. Los valores siguen parametrizados; las consultas estáticas seguras no se modificaron.
- **Evidencia:** `test_dynamic_sql_identifiers_are_rejected`; tabla `evil`, orden `id; DROP...` y archivo no autorizado son rechazados.

## 3. V-F18 — métricas y gaps duraderos

- **Causa:** `append_*` devolvía el tamaño del lote aunque `ON CONFLICT` omitiera duplicados; si PostgreSQL estaba indisponible, `_record_gap` fallaba y el gap se perdía.
- **Corrección:** `append_samples`/`append_events` devuelven `cursor.rowcount`; la adquisición distingue `written`, `duplicates`, `rejected`, `dropped`, `spool_pending` y `spool_lost`. Los gaps llevan `gap_id` único (migración 10). Si la BD falla, el gap se guarda en un JSONL local con `fsync`, límite `CONTROLCORE_HISTORY_GAP_SPOOL_MAX` (10 000 por defecto), recarga al iniciar y descarga idempotente al recuperar la conexión. Al superar el límite se descarta el más antiguo y se incrementa `spool_lost` (no silencioso).
- **Evidencia:** `test_gap_spool_is_durable_idempotent_and_restart_safe`; fallo simulado de BD, archivo local, nueva instancia que recupera, inserción del gap, duplicado idempotente y lote con muestra duplicada (`duplicates=1`).
- **Límite:** el límite es acotado; no se probó muerte abrupta del proceso ni un disco lleno.

## 4. V-F19 — restricciones de dominio

- **Causa:** estados, roles, severidades y tipos aceptaban valores arbitrarios.
- **Corrección:** migración 9 valida y añade CHECK para `engineering_project.status`, `record_type` de revisión/cabeza (patrón), `api_user/api_session.role` (1–3), `event_log`/`alarm_state` (tipo, severidad, fuente, estado) y dominios de `history_session`/`history_sample`. Antes de crear cada restricción se detectan valores históricos inválidos y se aborta la migración; no se borran ni corrigen en silencio. Los estados heterogéneos de revisión (p. ej. `validado`) se conservan mediante el patrón de tipo, no una lista de estados de proyecto.
- **Evidencia:** `test_domain_constraints_reject_invalid_values`; estado de proyecto, rol y dominio de sesión inválidos rechazados. La migración 9 falla de forma transaccional ante datos históricos inválidos.
- **Límite:** no se probó una base histórica real con valores inválidos; la detección está en la migración.

## 5. V-F12 — restauración integral

- **Causa:** la restauración sólo se había probado para muestras; informes/exportaciones y corrupción no estaban cubiertos.
- **Corrección:** `restore_archive` verifica SHA-256, usa la lista blanca de tablas, restaura con JSONB adaptado, respeta el orden informes→exportaciones, reajusta secuencias y rechaza archivos corruptos. Las restauraciones repetidas no duplican datos (la fila no se inserta de nuevo), aunque el retorno informa las filas leídas.
- **Evidencia:** `test_report_restore_respects_dependencies_and_rejects_corruption`; restaura documento y exportación, repite sin duplicar y detecta archivo corrupto.
- **Límite:** no se probó S3 ni recuperación de un fallo parcial entre documento y exportación; el archivo local persistente es la opción validada.

## 6. Migraciones

- **9:** restricciones de dominio con prevalidación y transacción.
- **10:** `history_gap.gap_id` e índice único para idempotencia.
- Checksums SHA-256, advisory lock y rollback de V-A se conservan; las migraciones 4–10 se aplican en orden.

## 7. Pruebas y métricas

| Suite | Resultado |
| --- | --- |
| `test_v_c_postgres.py` | 4 pasadas |
| PostgreSQL existentes + V-A + V-B + V-C + B47 | **36 pasadas, 0 fallos** |
| No-PostgreSQL afectadas | **26 pasadas** |

Las métricas de V-B se mantienen: V-F07 866,8 op/s y p95 26,7 ms; pool 3932 op/s y p95 3,6 ms; portafolio 2,03 ms. No se repitieron campañas ni se midió AWS.

## 8. Limitaciones y aceptación

- **Aceptación:** 19/19 hallazgos técnicamente resueltos; aceptación formal condicionada otorgada por makeAutomatic el 2026-12-07. No se declara aceptación plena, conformidad normativa ni rendimiento AWS.
- **Spool:** acotado a 10 000 entradas; no se probó caída abrupta del proceso ni disco lleno.
- **Restauración:** local; S3 y fallo parcial entre informes/exportaciones no verificados.
- **Datos históricos:** la migración 9 detecta y aborta ante valores inválidos, pero no se ensayó con una base histórica real.
- **Pool:** propio, no PgBouncer; no se probaron fallos de red prolongados.
- **V-F17–V-F19:** resueltos; no se inicia un fundamento posterior.
