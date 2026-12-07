# Respaldo y restauración PostgreSQL — Debian 13

**Ámbito:** PostgreSQL 18.x + archivos de histórico en `history_archive.path` (JSONL).  
**Principio:** una copia sólo es válida si se restaura y se verifican esquema, restricciones, secuencias, registros, documentos, históricos y cadenas criptográficas.

## 1. Variables

```sh
export PGHOST=/var/run/postgresql
export PGUSER=controlcore_backup
export PGDATABASE=controlcore
export BACKUP_DIR=/srv/controlcore/backups
export ARCHIVE_DIR=/srv/controlcore/history
```

Las credenciales se guardan en `~/.pgpass` con permisos `0600`; no se escriben en scripts ni en el repositorio. La cuenta debe tener `CONNECT`, `SELECT` y permisos de lectura; para restaurar se usa una cuenta administrativa separada.

## 2. Copia

```sh
set -eu
stamp=$(date -u +%Y%m%dT%H%M%SZ)
mkdir -p "$BACKUP_DIR/$stamp"
pg_dump -Fc --no-owner --no-privileges -f "$BACKUP_DIR/$stamp/controlcore.dump"
# Archivos externos referenciados por history_archive.path
psql -Atc "SELECT path FROM history_archive" > "$BACKUP_DIR/$stamp/archives.list"
rsync -a --files-from="$BACKUP_DIR/$stamp/archives.list" / "$BACKUP_DIR/$stamp/files/" 2>/dev/null || true
(cd "$BACKUP_DIR/$stamp" && find . -type f -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
```

La copia de `history_archive.path` es obligatoria: la base conserva la ruta y el SHA-256, pero no el contenido del archivo.

## 3. Restauración verificada

```sh
createdb "$PGDATABASE_restore"
pg_restore --exit-on-error --no-owner --no-privileges \
  -d "$PGDATABASE_restore" "$BACKUP_DIR/$stamp/controlcore.dump"
# Copiar los archivos a la misma ruta registrada (o actualizar history_archive.path)
rsync -a "$BACKUP_DIR/$stamp/files/" /
```

Verificar:

```sql
SELECT max(version) FROM schema_migration;                 -- esperado 10
SELECT count(*) FROM pg_constraint WHERE contype='f';      -- 13 en la línea base
SELECT count(*) FROM engineering_project;
SELECT count(*) FROM engineering_revision;
SELECT count(*) FROM engineering_audit;
SELECT count(*) FROM history_archive;
SELECT last_value FROM engineering_audit_id_seq;
```

En aplicación: `PostgresEngineeringStore.verify_audit()`, `PostgresSpatialStore.verify_audit()`, `restore_archive()` para una muestra y `PostgresHistoryStore.retention_status()`. Un hash distinto o una FK rota aborta la restauración.

## 4. RPO/RTO

- **RPO con `pg_dump` programado:** intervalo entre copias. Propuesta económica: cada 1 h; para 5 min se requiere WAL/PITR (`archive_mode=on`, `archive_command`, retención WAL) o snapshots del proveedor.
- **RTO local medido:** 0,079 s para 86 165 B/19 revisiones en PostgreSQL 18.7 macOS; no extrapolable a Debian/RDS. El RTO real incluye copia de archivos, verificación y conmutación.
- **RPO del ensayo:** 0 en el instante del `pg_dump`; no se midió recuperación a un punto arbitrario.
- **Objetivo propuesto:** RPO ≤ 5 min con WAL/PITR y RTO ≤ 30 min en Debian 13, sujeto a ensayo en el entorno real.

## 5. Debian 13

Instalar PostgreSQL 18 desde el repositorio oficial de PostgreSQL si Debian 13 no lo incluye; fijar la versión y aplicar actualizaciones de seguridad. Programar con `systemd`:

```ini
[Unit]
Description=ControlCore PostgreSQL backup
[Service]
Type=oneshot
User=controlcore
EnvironmentFile=/etc/controlcore/backup.env
ExecStart=/usr/local/sbin/controlcore-backup
[Install]
WantedBy=multi-user.target
```

`controlcore-backup` debe ejecutar la copia, `SHA256SUMS`, retención local y una verificación de restauración en una base aislada al menos semanalmente. Para PITR, configurar `archive_mode=on`, `archive_command` a un directorio/almacenamiento duradero y `restore_command` documentado; no se validó PITR en esta intervención.

## 6. Limitaciones

- No se usó AWS, RDS, S3 ni almacenamiento externo; el procedimiento es local.
- El ensayo usó datos sintéticos pequeños; no sustituye una prueba de volumen, red o recuperación ante desastre.
- La copia de archivos externos y la base deben ser consistentes; si se restauran en momentos distintos, verificar SHA-256 y `history_archive.path`.
- La aceptación operativa requiere ensayo de restauración completo en Debian 13 con el volumen y RPO/RTO aprobados.
