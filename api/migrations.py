"""Ordered, transactional PostgreSQL migrations for ControlCore V-A.

The legacy B17/B18/B21 schemas insert versions 1-3 directly. Versions 4+
are managed here with a SHA-256 checksum, an advisory lock to serialize
concurrent runners, and one transaction per migration. Destructive
conversions are rejected: orphan/invalid legacy rows abort the migration.
"""

from __future__ import annotations

import hashlib
import os
from typing import Iterable

try:
    import psycopg
except ImportError:  # pragma: no cover
    psycopg = None

MIGRATION_LOCK = "controlcore.migrations"


HISTORY_NUMERIC_SQL = r"""
ALTER TABLE history_sample ADD COLUMN IF NOT EXISTS value_numeric NUMERIC;

DO $$
BEGIN
    IF EXISTS (
        SELECT 1 FROM history_sample
        WHERE value IS NOT NULL
          AND value !~ '^-?(0|[1-9][0-9]*)(\.[0-9]+)?$'
    ) THEN
        RAISE EXCEPTION 'history_sample.value contains non-numeric legacy values';
    END IF;
END $$;

UPDATE history_sample
SET value_numeric = value::numeric
WHERE value IS NOT NULL AND value_numeric IS NULL;

ALTER TABLE history_sample DROP CONSTRAINT IF EXISTS history_sample_value_numeric_check;
ALTER TABLE history_sample
    ADD CONSTRAINT history_sample_value_numeric_check
    CHECK (value IS NULL OR value_numeric IS NOT NULL);
"""


REFERENTIAL_SQL = r"""
DO $$
BEGIN
    IF EXISTS (
        SELECT 1 FROM engineering_document d
        LEFT JOIN engineering_project p USING (project_id)
        WHERE p.project_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan engineering_document.project_id'; END IF;
    IF EXISTS (
        SELECT 1 FROM engineering_permission d
        LEFT JOIN engineering_project p USING (project_id)
        WHERE p.project_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan engineering_permission.project_id'; END IF;
    IF EXISTS (
        SELECT 1 FROM engineering_head h
        LEFT JOIN engineering_revision r
          ON r.record_type=h.record_type AND r.record_id=h.record_id
         AND r.revision=h.revision
        WHERE r.revision IS NULL
    ) THEN RAISE EXCEPTION 'orphan engineering_head revision'; END IF;
    IF EXISTS (
        SELECT 1 FROM spatial_revision r
        LEFT JOIN spatial_document d USING (spatial_id)
        WHERE d.spatial_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan spatial_revision.spatial_id'; END IF;
    IF EXISTS (
        SELECT 1 FROM spatial_head h
        LEFT JOIN spatial_revision r
          ON r.spatial_id=h.spatial_id AND r.revision=h.revision
        WHERE r.revision IS NULL
    ) THEN RAISE EXCEPTION 'orphan spatial_head revision'; END IF;
    IF EXISTS (
        SELECT 1 FROM spatial_audit a
        LEFT JOIN spatial_document d USING (spatial_id)
        WHERE d.spatial_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan spatial_audit.spatial_id'; END IF;
    IF EXISTS (
        SELECT 1 FROM history_sample s
        LEFT JOIN history_session h USING (session_id)
        WHERE h.session_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan history_sample.session_id'; END IF;
    IF EXISTS (
        SELECT 1 FROM history_state_interval s
        LEFT JOIN history_session h USING (session_id)
        WHERE h.session_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan history_state_interval.session_id'; END IF;
    IF EXISTS (
        SELECT 1 FROM history_event_projection s
        LEFT JOIN history_session h USING (session_id)
        WHERE h.session_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan history_event_projection.session_id'; END IF;
    IF EXISTS (
        SELECT 1 FROM history_gap g
        LEFT JOIN history_session h USING (session_id)
        WHERE h.session_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan history_gap.session_id'; END IF;
    IF EXISTS (
        SELECT 1 FROM report_export e
        LEFT JOIN report_document d
          ON d.report_id=e.report_id AND d.revision=e.revision
        WHERE d.report_id IS NULL
    ) THEN RAISE EXCEPTION 'orphan report_export report revision'; END IF;
END $$;

ALTER TABLE engineering_document
    ADD CONSTRAINT engineering_document_project_fk
    FOREIGN KEY (project_id) REFERENCES engineering_project(project_id)
    ON DELETE RESTRICT;
ALTER TABLE engineering_permission
    ADD CONSTRAINT engineering_permission_project_fk
    FOREIGN KEY (project_id) REFERENCES engineering_project(project_id)
    ON DELETE RESTRICT;
ALTER TABLE engineering_head
    ADD CONSTRAINT engineering_head_revision_fk
    FOREIGN KEY (record_type, record_id, revision)
    REFERENCES engineering_revision(record_type, record_id, revision)
    DEFERRABLE INITIALLY DEFERRED;
ALTER TABLE engineering_revision
    ADD CONSTRAINT engineering_revision_previous_fk
    FOREIGN KEY (record_type, record_id, previous_revision)
    REFERENCES engineering_revision(record_type, record_id, revision)
    DEFERRABLE INITIALLY DEFERRED;
ALTER TABLE spatial_revision
    ADD CONSTRAINT spatial_revision_document_fk
    FOREIGN KEY (spatial_id) REFERENCES spatial_document(spatial_id)
    DEFERRABLE INITIALLY DEFERRED;
ALTER TABLE spatial_head
    ADD CONSTRAINT spatial_head_revision_fk
    FOREIGN KEY (spatial_id, revision)
    REFERENCES spatial_revision(spatial_id, revision)
    DEFERRABLE INITIALLY DEFERRED;
ALTER TABLE spatial_audit
    ADD CONSTRAINT spatial_audit_document_fk
    FOREIGN KEY (spatial_id) REFERENCES spatial_document(spatial_id)
    ON DELETE RESTRICT;
ALTER TABLE history_sample
    ADD CONSTRAINT history_sample_session_fk
    FOREIGN KEY (session_id) REFERENCES history_session(session_id)
    ON DELETE RESTRICT;
ALTER TABLE history_state_interval
    ADD CONSTRAINT history_state_session_fk
    FOREIGN KEY (session_id) REFERENCES history_session(session_id)
    ON DELETE RESTRICT;
ALTER TABLE history_event_projection
    ADD CONSTRAINT history_event_session_fk
    FOREIGN KEY (session_id) REFERENCES history_session(session_id)
    ON DELETE RESTRICT;
ALTER TABLE history_gap
    ADD CONSTRAINT history_gap_session_fk
    FOREIGN KEY (session_id) REFERENCES history_session(session_id)
    ON DELETE RESTRICT;
ALTER TABLE report_export
    ADD CONSTRAINT report_export_document_fk
    FOREIGN KEY (report_id, revision)
    REFERENCES report_document(report_id, revision)
    ON DELETE RESTRICT;
"""


MIGRATIONS = (
    (4, "v-a-history-numeric", HISTORY_NUMERIC_SQL),
    (5, "v-a-referential-integrity", REFERENTIAL_SQL),
    (6, "v-b-spatial-audit-integrity", r"""CREATE OR REPLACE FUNCTION controlcore_reject_append_only()
RETURNS trigger AS $$
BEGIN
    RAISE EXCEPTION '% is append-only', TG_TABLE_NAME;
END;
$$ LANGUAGE plpgsql;

ALTER TABLE spatial_audit ADD COLUMN IF NOT EXISTS previous_entry_hash text NOT NULL DEFAULT '';
ALTER TABLE spatial_audit ADD COLUMN IF NOT EXISTS entry_hash text NOT NULL DEFAULT '';
ALTER TABLE spatial_audit ADD COLUMN IF NOT EXISTS chain_version smallint NOT NULL DEFAULT 0;
DROP TRIGGER IF EXISTS spatial_audit_append_only ON spatial_audit;
CREATE TRIGGER spatial_audit_append_only
    BEFORE UPDATE OR DELETE ON spatial_audit
    FOR EACH ROW EXECUTE FUNCTION controlcore_reject_append_only();"""),
    (7, "v-b-document-integrity", r"""DO $$
BEGIN
    IF EXISTS (
        SELECT 1 FROM engineering_document
        WHERE sha256 !~ '^(sha256:)?[0-9a-f]{64}$'
           OR (content IS NOT NULL AND octet_length(content) <> bytes)
    ) THEN
        RAISE EXCEPTION 'engineering_document has invalid sha256/bytes/content';
    END IF;
END $$;

ALTER TABLE engineering_document
    ADD CONSTRAINT engineering_document_sha256_check
    CHECK (sha256 ~ '^(sha256:)?[0-9a-f]{64}$');
ALTER TABLE engineering_document
    ADD CONSTRAINT engineering_document_content_size_check
    CHECK (content IS NULL OR octet_length(content) = bytes);"""),
    (8, "v-b-archive-table", r"""ALTER TABLE history_archive ADD COLUMN IF NOT EXISTS table_name text NOT NULL DEFAULT 'history_sample';"""),
    (9, "v-c-domain-constraints", r"""DO $$
BEGIN
    IF EXISTS (SELECT 1 FROM engineering_project WHERE status NOT IN ('borrador','en_revision','aprobado','obsoleto','archivado')) THEN
        RAISE EXCEPTION 'engineering_project.status out of domain';
    END IF;
    IF EXISTS (SELECT 1 FROM engineering_revision WHERE record_type !~ '^[a-z][a-z0-9_]{0,63}$') THEN
        RAISE EXCEPTION 'engineering_revision record_type domain violation';
    END IF;
    IF EXISTS (SELECT 1 FROM engineering_head WHERE record_type !~ '^[a-z][a-z0-9_]{0,63}$') THEN
        RAISE EXCEPTION 'engineering_head record_type domain violation';
    END IF;
    IF EXISTS (SELECT 1 FROM api_user WHERE role NOT BETWEEN 1 AND 3) THEN
        RAISE EXCEPTION 'api_user.role out of domain';
    END IF;
    IF EXISTS (SELECT 1 FROM api_session WHERE role NOT BETWEEN 1 AND 3) THEN
        RAISE EXCEPTION 'api_session.role out of domain';
    END IF;
    IF EXISTS (SELECT 1 FROM event_log WHERE type NOT BETWEEN 0 AND 9 OR severity NOT BETWEEN 0 AND 3 OR source NOT BETWEEN 0 AND 5 OR state NOT BETWEEN 0 AND 3) THEN
        RAISE EXCEPTION 'event_log domain violation';
    END IF;
    IF EXISTS (SELECT 1 FROM alarm_state WHERE severity NOT BETWEEN 0 AND 3 OR source NOT BETWEEN 0 AND 5 OR state NOT BETWEEN 0 AND 3) THEN
        RAISE EXCEPTION 'alarm_state domain violation';
    END IF;
    IF EXISTS (SELECT 1 FROM history_session WHERE clock_domain NOT IN ('real','simulated','accelerated','paused') OR origin NOT IN ('real','simulado','banco','importado')) THEN
        RAISE EXCEPTION 'history_session domain violation';
    END IF;
    IF EXISTS (SELECT 1 FROM history_sample WHERE sample_status NOT IN ('valid','stale','invalid','absent') OR quality NOT IN ('valida','parcial','no_valida','no_calculable') OR data_mode NOT IN ('fisico','simulado','desconocido')) THEN
        RAISE EXCEPTION 'history_sample domain violation';
    END IF;
END $$;

ALTER TABLE engineering_project ADD CONSTRAINT engineering_project_status_check CHECK (status IN ('borrador','en_revision','aprobado','obsoleto','archivado'));
ALTER TABLE engineering_revision ADD CONSTRAINT engineering_revision_type_check CHECK (record_type ~ '^[a-z][a-z0-9_]{0,63}$');
ALTER TABLE engineering_head ADD CONSTRAINT engineering_head_type_check CHECK (record_type ~ '^[a-z][a-z0-9_]{0,63}$');
ALTER TABLE api_user ADD CONSTRAINT api_user_role_check CHECK (role BETWEEN 1 AND 3);
ALTER TABLE api_session ADD CONSTRAINT api_session_role_check CHECK (role BETWEEN 1 AND 3);
ALTER TABLE event_log ADD CONSTRAINT event_log_domain_check CHECK (type BETWEEN 0 AND 9 AND severity BETWEEN 0 AND 3 AND source BETWEEN 0 AND 5 AND state BETWEEN 0 AND 3);
ALTER TABLE alarm_state ADD CONSTRAINT alarm_state_domain_check CHECK (severity BETWEEN 0 AND 3 AND source BETWEEN 0 AND 5 AND state BETWEEN 0 AND 3);
ALTER TABLE history_session ADD CONSTRAINT history_session_domain_check CHECK (clock_domain IN ('real','simulated','accelerated','paused') AND origin IN ('real','simulado','banco','importado'));
ALTER TABLE history_sample ADD CONSTRAINT history_sample_domain_check CHECK (sample_status IN ('valid','stale','invalid','absent') AND quality IN ('valida','parcial','no_valida','no_calculable') AND data_mode IN ('fisico','simulado','desconocido'));"""),
    (10, "v-c-gap-idempotency", r"""ALTER TABLE history_gap ADD COLUMN IF NOT EXISTS gap_id text;
CREATE UNIQUE INDEX IF NOT EXISTS history_gap_gap_id ON history_gap (gap_id);"""),
)

REQUIRED_COLUMNS = {
    "history_sample": {"value_numeric"},
    "spatial_audit": {"previous_entry_hash", "entry_hash", "chain_version"},
    "history_archive": {"table_name"},
    "history_gap": {"gap_id"},
}
REQUIRED_CONSTRAINTS = {
    "engineering_document_project_fk",
    "engineering_permission_project_fk",
    "engineering_head_revision_fk",
    "engineering_revision_previous_fk",
    "spatial_revision_document_fk",
    "spatial_head_revision_fk",
    "spatial_audit_document_fk",
    "history_sample_session_fk",
    "history_state_session_fk",
    "history_event_session_fk",
    "history_gap_session_fk",
    "report_export_document_fk",
    "engineering_document_sha256_check",
    "engineering_document_content_size_check",
    "engineering_project_status_check",
    "engineering_revision_type_check",
    "engineering_head_type_check",
    "api_user_role_check",
    "api_session_role_check",
    "event_log_domain_check",
    "alarm_state_domain_check",
    "history_session_domain_check",
    "history_sample_domain_check",
}

REQUIRED_TRIGGERS = {"spatial_audit_append_only"}


def _checksum(sql: str) -> str:
    return hashlib.sha256(sql.strip().encode("utf-8")).hexdigest()


def _ensure_ledger(connection) -> None:
    connection.execute(
        """
        CREATE TABLE IF NOT EXISTS schema_migration (
            version integer PRIMARY KEY,
            applied_at timestamptz NOT NULL DEFAULT now(),
            name text,
            checksum text
        )
        """
    )
    connection.execute("ALTER TABLE schema_migration ADD COLUMN IF NOT EXISTS name text")
    connection.execute("ALTER TABLE schema_migration ADD COLUMN IF NOT EXISTS checksum text")


def _verify_schema(connection) -> None:
    for table, columns in REQUIRED_COLUMNS.items():
        rows = connection.execute(
            "SELECT column_name FROM information_schema.columns WHERE table_name=%s",
            (table,),
        ).fetchall()
        present = {(row[0].decode() if isinstance(row[0], bytes) else row[0])
                   for row in rows}
        missing = columns - present
        if missing:
            raise RuntimeError(f"schema drift: {table} missing {sorted(missing)}")
    rows = connection.execute(
        "SELECT conname FROM pg_constraint WHERE conname = ANY(%s)",
        (list(REQUIRED_CONSTRAINTS),),
    ).fetchall()
    present = {(row[0].decode() if isinstance(row[0], bytes) else row[0])
               for row in rows}
    missing = REQUIRED_CONSTRAINTS - present
    if missing:
        raise RuntimeError(f"schema drift: missing constraints {sorted(missing)}")
    rows = connection.execute(
        "SELECT tgname FROM pg_trigger WHERE NOT tgisinternal AND tgname = ANY(%s)",
        (list(REQUIRED_TRIGGERS),),
    ).fetchall()
    present = {(row[0].decode() if isinstance(row[0], bytes) else row[0])
               for row in rows}
    missing = REQUIRED_TRIGGERS - present
    if missing:
        raise RuntimeError(f"schema drift: missing triggers {sorted(missing)}")


def apply_migrations(uri: str | None = None) -> bool:
    """Apply pending migrations. Returns True; raises on drift/failure."""
    if psycopg is None:
        raise RuntimeError("psycopg is not installed")
    uri = uri or os.environ.get("CONTROLCORE_PG_URI", "")
    if not uri:
        raise RuntimeError("CONTROLCORE_PG_URI is not configured")
    with psycopg.connect(uri, autocommit=True, connect_timeout=2) as connection:
        connection.execute("SELECT pg_advisory_lock(hashtext(%s))", (MIGRATION_LOCK,))
        try:
            _ensure_ledger(connection)
            applied = {
                int(row[0]): (
                    row[1].decode() if isinstance(row[1], bytes) else row[1]
                )
                for row in connection.execute(
                    "SELECT version, checksum FROM schema_migration"
                ).fetchall()
            }
            for version, name, sql in MIGRATIONS:
                checksum = _checksum(sql)
                if version in applied:
                    if applied[version] and applied[version] != checksum:
                        raise RuntimeError(
                            f"migration checksum mismatch for version {version}"
                        )
                    continue
                try:
                    with connection.transaction():
                        connection.execute(sql)
                        connection.execute(
                            "INSERT INTO schema_migration "
                            "(version, name, checksum) VALUES (%s,%s,%s)",
                            (version, name, checksum),
                        )
                except Exception as error:
                    raise RuntimeError(
                        f"migration {version} ({name}) failed: {error}"
                    ) from error
            _verify_schema(connection)
            return True
        finally:
            connection.execute(
                "SELECT pg_advisory_unlock(hashtext(%s))", (MIGRATION_LOCK,)
            )
