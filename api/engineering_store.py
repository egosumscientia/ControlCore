"""API-owned persistence for Phase IX engineering artifacts.

PostgreSQL 18.7 is the production store. The C++ core never links this module.
The schema is additive and stores typed immutable revisions, one mutable head
pointer per logical record, project identity mirrors and an append-only audit
chain. A record's approved revision is never overwritten.
"""

from __future__ import annotations

import hashlib
import json
import threading
from contextlib import contextmanager, nullcontext
from typing import Any

from memory_transaction import revision_transaction, synchronized

try:
    import psycopg
    from psycopg.types.json import Jsonb
except ImportError:  # pragma: no cover
    psycopg = None
    Jsonb = None

from pg_pool import get_pool
from engineering_contract import (
    EngineeringConflict,
    EngineeringError,
    canonical_json,
    content_hash,
    sha256_hex,
)


def _jsonb(value):
    return Jsonb(value) if Jsonb is not None else json.dumps(value, ensure_ascii=False)


ENGINEERING_SCHEMA_SQL = """
CREATE TABLE IF NOT EXISTS engineering_project (
    project_id TEXT PRIMARY KEY,
    code TEXT NOT NULL,
    name TEXT NOT NULL,
    timezone TEXT NOT NULL,
    status TEXT NOT NULL,
    created_by TEXT NOT NULL,
    created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    updated_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS engineering_revision (
    record_type TEXT NOT NULL,
    record_id TEXT NOT NULL,
    revision INTEGER NOT NULL CHECK (revision >= 1),
    previous_revision INTEGER,
    status TEXT NOT NULL,
    digest TEXT NOT NULL,
    content_hash TEXT NOT NULL,
    payload JSONB NOT NULL,
    created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    actor TEXT NOT NULL,
    operation TEXT NOT NULL,
    PRIMARY KEY (record_type, record_id, revision)
);
CREATE TABLE IF NOT EXISTS engineering_head (
    record_type TEXT NOT NULL,
    record_id TEXT NOT NULL,
    revision INTEGER NOT NULL,
    digest TEXT NOT NULL,
    status TEXT NOT NULL,
    updated_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    PRIMARY KEY (record_type, record_id)
);
CREATE TABLE IF NOT EXISTS engineering_document (
    project_id TEXT NOT NULL,
    document_id TEXT NOT NULL,
    revision INTEGER NOT NULL,
    sha256 TEXT NOT NULL,
    bytes BIGINT NOT NULL CHECK (bytes >= 0),
    media_type TEXT NOT NULL DEFAULT 'application/octet-stream',
    name TEXT NOT NULL DEFAULT '',
    content BYTEA,
    PRIMARY KEY (project_id, document_id, revision)
);
ALTER TABLE engineering_document ADD COLUMN IF NOT EXISTS content BYTEA;
CREATE TABLE IF NOT EXISTS engineering_permission (
    project_id TEXT NOT NULL,
    subject TEXT NOT NULL,
    capabilities JSONB NOT NULL,
    granted_by TEXT NOT NULL,
    granted_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    PRIMARY KEY (project_id, subject)
);
CREATE TABLE IF NOT EXISTS engineering_audit (
    id BIGSERIAL PRIMARY KEY,
    record_type TEXT NOT NULL,
    record_id TEXT NOT NULL,
    revision INTEGER NOT NULL,
    actor TEXT NOT NULL,
    operation TEXT NOT NULL,
    result TEXT NOT NULL,
    digest TEXT NOT NULL,
    previous_entry_hash TEXT NOT NULL DEFAULT '',
    entry_hash TEXT NOT NULL,
    occurred_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    detail JSONB NOT NULL DEFAULT '{}'::jsonb
);
CREATE INDEX IF NOT EXISTS engineering_revision_record ON engineering_revision (record_type, record_id, revision DESC);
CREATE INDEX IF NOT EXISTS engineering_project_status ON engineering_project (status);
"""


class InMemoryEngineeringStore:
    """Test and degraded-mode store. It keeps the same semantics as PostgreSQL."""

    available = True

    def __init__(self) -> None:
        self.records: dict[tuple[str, str], list[dict[str, Any]]] = {}
        self.heads: dict[tuple[str, str], dict[str, Any]] = {}
        self.projects: dict[str, dict[str, Any]] = {}
        self.audit: list[dict[str, Any]] = []
        self.documents: list[dict[str, Any]] = []
        self.permissions: dict[str, dict[str, list[str]]] = {}

    def initialize(self) -> bool:
        return True

    def available_check(self) -> bool:
        return True

    @contextmanager
    def project_transaction(self, project_id):
        with revision_transaction(project_id, self.projects, audit=self.audit):
            with revision_transaction(("project", project_id), self.records, self.heads, audit=self.audit):
                yield

    @synchronized
    def create(self, record_type: str, document: dict[str, Any], actor: str) -> dict[str, Any]:
        key = (record_type, document["record_id"])
        if key in self.heads:
            raise EngineeringConflict("PROJECT_REFERENCE_DUPLICATE", f"'{document['record_id']}' ya existe")
        revision = 1
        payload = {**document, "revision": revision, "previous_revision": None}
        record = self._record(record_type, payload, actor, "create")
        self.records[key] = [record]
        self.heads[key] = {"revision": revision, "digest": record["digest"], "status": payload["status"]}
        if record_type == "project":
            self._mirror_project(payload)
        self._audit(record_type, payload["record_id"], revision, actor, "create", "accepted", record["digest"], {})
        return record

    @synchronized
    def save(self, record_type: str, document: dict[str, Any], expected_revision: int, actor: str) -> dict[str, Any]:
        key = (record_type, document["record_id"])
        head = self.heads.get(key)
        if head is None:
            raise EngineeringConflict("PROJECT_REFERENCE_MISSING", f"'{document['record_id']}' no existe")
        if head["revision"] != expected_revision:
            raise EngineeringConflict("PROJECT_REVISION_CONFLICT", f"Revisión esperada {expected_revision}, cabeza {head['revision']}")
        if head["status"] in {"aprobado", "archivado"}:
            raise EngineeringConflict("PROJECT_IMMUTABLE", "La revisión aprobada o archivada es inmutable")
        revision = expected_revision + 1
        payload = {**document, "revision": revision, "previous_revision": expected_revision}
        record = self._record(record_type, payload, actor, "save")
        self.records[key].append(record)
        self.heads[key] = {"revision": revision, "digest": record["digest"], "status": payload["status"]}
        if record_type == "project":
            self._mirror_project(payload)
        self._audit(record_type, payload["record_id"], revision, actor, "save", "accepted", record["digest"], {})
        return record

    @synchronized
    def branch(self, record_type: str, record_id: str, document: dict[str, Any], actor: str) -> dict[str, Any]:
        key = (record_type, record_id)
        head = self.heads.get(key)
        if head is None:
            raise EngineeringConflict("PROJECT_REFERENCE_MISSING", f"'{record_id}' no existe")
        revision = head["revision"] + 1
        payload = {**document, "revision": revision, "previous_revision": head["revision"]}
        record = self._record(record_type, payload, actor, "branch")
        self.records[key].append(record)
        self.heads[key] = {"revision": revision, "digest": record["digest"], "status": payload["status"]}
        if record_type == "project":
            self._mirror_project(payload)
        self._audit(record_type, record_id, revision, actor, "branch", "accepted", record["digest"], {})
        return record

    @synchronized
    def status(self, record_type: str, record_id: str, document: dict[str, Any], actor: str, operation: str) -> dict[str, Any]:
        key = (record_type, record_id)
        head = self.heads.get(key)
        if head is None:
            raise EngineeringConflict("PROJECT_REFERENCE_MISSING", f"'{record_id}' no existe")
        revision = head["revision"] + 1
        payload = {**document, "revision": revision, "previous_revision": head["revision"]}
        record = self._record(record_type, payload, actor, operation)
        self.records[key].append(record)
        self.heads[key] = {"revision": revision, "digest": record["digest"], "status": payload["status"]}
        if record_type == "project":
            self._mirror_project(payload)
        self._audit(record_type, record_id, revision, actor, operation, "accepted", record["digest"], {})
        return record

    def _record(self, record_type: str, payload: dict[str, Any], actor: str, operation: str) -> dict[str, Any]:
        digest = sha256_hex(canonical_json({key: value for key, value in payload.items() if key != "integrity"}))
        return {
            "record_type": record_type,
            "record_id": payload["record_id"],
            "revision": payload["revision"],
            "digest": digest,
            "content_hash": content_hash(payload),
            "status": payload["status"],
            "payload": json.loads(json.dumps(payload, ensure_ascii=False)),
            "actor": actor,
            "operation": operation,
            "created_at": payload.get("created_at", ""),
        }

    def _mirror_project(self, payload: dict[str, Any]) -> None:
        project = payload["project"]
        self.projects[payload["record_id"]] = {
            "project_id": payload["record_id"],
            "code": project["code"],
            "name": project["name"],
            "timezone": project["timezone"],
            "status": payload["status"],
            "created_by": payload["created_by"],
            "updated_at": payload.get("created_at", ""),
        }

    def _audit(self, record_type: str, record_id: str, revision: int, actor: str, operation: str, result: str, digest: str, detail: dict[str, Any]) -> None:
        previous = self.audit[-1]["entry_hash"] if self.audit else ""
        body = {"record_type": record_type, "record_id": record_id, "revision": revision, "actor": actor, "operation": operation, "result": result, "digest": digest, "detail": detail, "previous_entry_hash": previous}
        self.audit.append({**body, "entry_hash": sha256_hex(canonical_json(body))})

    @synchronized
    def get(self, record_type: str, record_id: str) -> dict[str, Any] | None:
        head = self.heads.get((record_type, record_id))
        if head is None:
            return None
        return self.get_revision(record_type, record_id, head["revision"])

    @synchronized
    def get_revision(self, record_type: str, record_id: str, revision: int) -> dict[str, Any] | None:
        return next((item for item in self.records.get((record_type, record_id), []) if item["revision"] == revision), None)

    @synchronized
    def list(self, record_type: str, *, status: str | None = None) -> list[dict[str, Any]]:
        entries = []
        for (kind, record_id), head in sorted(self.heads.items()):
            if kind != record_type or (status is not None and head["status"] != status):
                continue
            record = self.get(record_type, record_id)
            if record is not None:
                entries.append(record)
        return entries

    def revisions(self, record_type: str, record_id: str, limit: int = 50) -> list[dict[str, Any]]:
        rows = sorted(self.records.get((record_type, record_id), []), key=lambda item: item["revision"], reverse=True)
        return [{key: row[key] for key in ("revision", "digest", "content_hash", "status", "actor", "operation", "created_at")} for row in rows[:limit]]

    @synchronized
    def audit_entries(self, record_id: str | None = None, limit: int = 100) -> list[dict[str, Any]]:
        rows = [row for row in self.audit if record_id is None or row["record_id"] == record_id]
        return list(reversed(rows[-max(1, min(limit, 1000)):]))

    @synchronized
    def audit_count(self) -> int:
        return len(self.audit)

    @synchronized
    def verify_audit(self) -> bool:
        previous = ""
        for row in self.audit:
            body = {key: row[key] for key in ("record_type", "record_id", "revision", "actor", "operation", "result", "digest", "detail", "previous_entry_hash")}
            if row["previous_entry_hash"] != previous or row["entry_hash"] != sha256_hex(canonical_json(body)):
                return False
            previous = row["entry_hash"]
        return True

    def add_document(self, project_id: str, document: dict[str, Any], content: bytes | None = None) -> None:
        previous = next(
            (item for item in reversed(self.documents)
             if item["project_id"] == project_id and item["document_id"] == document["document_id"]),
            None,
        )
        stored_content = content if content is not None else (previous or {}).get("content")
        entry = {"project_id": project_id, **document, "content": stored_content}
        self.documents = [
            item for item in self.documents
            if not (item["project_id"] == project_id and item["document_id"] == document["document_id"])
        ]
        self.documents.append(entry)

    def get_document(self, project_id: str, document_id: str) -> dict[str, Any] | None:
        return next(
            (item for item in reversed(self.documents)
             if item["project_id"] == project_id and item["document_id"] == document_id),
            None,
        )

    def set_permissions(self, project_id: str, permissions: list[dict[str, Any]], actor: str) -> None:
        self.permissions[project_id] = {item["subject"]: list(item["capabilities"]) for item in permissions}


class PostgresEngineeringStore:
    def __init__(self, uri: str | None = None) -> None:
        self.uri = uri or ""
        self.last_error = ""
        self._initialized = False
        self._local = threading.local()

    def _connect(self):
        if psycopg is None:
            raise RuntimeError("psycopg is not installed")
        if not self.uri:
            raise RuntimeError("CONTROLCORE_PG_URI is not configured")
        return get_pool(self.uri).connection()

    def initialize(self) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(ENGINEERING_SCHEMA_SQL)
                connection.commit()
            self._initialized = True
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return False

    @property
    def available(self) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute("SELECT 1")
                    cursor.fetchone()
            return True
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return False

    def create(self, record_type: str, document: dict[str, Any], actor: str) -> dict[str, Any]:
        payload = {**document, "revision": 1, "previous_revision": None}
        return self._insert(record_type, payload, actor, "create", expected=None)

    def save(self, record_type: str, document: dict[str, Any], expected_revision: int, actor: str) -> dict[str, Any]:
        payload = {**document, "revision": expected_revision + 1, "previous_revision": expected_revision}
        return self._insert(record_type, payload, actor, "save", expected=expected_revision)

    @contextmanager
    def _connection(self, connection=None):
        if connection is not None:
            yield connection
            return
        bound = getattr(self._local, "connection", None)
        if bound is not None:
            yield bound
            return
        with self._connect() as owned:
            yield owned

    @contextmanager
    def transaction(self):
        bound = getattr(self._local, "connection", None)
        if bound is not None:
            yield bound
            return
        with self._connect() as connection:
            connection.isolation_level = psycopg.IsolationLevel.READ_COMMITTED
            # The audit chain is serialized only at append time by the
            # transaction-scoped advisory lock in _insert. Record/head writes
            # proceed concurrently; the lock lasts until commit.
            self._local.connection = connection
            try:
                yield connection
            finally:
                self._local.connection = None

    def branch(self, record_type: str, record_id: str, document: dict[str, Any], actor: str, *, connection=None) -> dict[str, Any]:
        return self._advance(record_type, record_id, document, actor, "branch", connection)

    def status(self, record_type: str, record_id: str, document: dict[str, Any], actor: str, operation: str) -> dict[str, Any]:
        return self._advance(record_type, record_id, document, actor, operation)

    def _advance(self, record_type, record_id, document, actor, operation, connection=None):
        with self.transaction() if connection is None else nullcontext(connection) as connection:
            row = connection.execute(
                "SELECT revision FROM engineering_head WHERE record_type=%s AND record_id=%s FOR UPDATE",
                (record_type, record_id),
            ).fetchone()
            if row is None:
                raise EngineeringConflict("PROJECT_REFERENCE_MISSING", f"'{record_id}' no existe")
            payload = {**document, "revision": row[0] + 1, "previous_revision": row[0]}
            return self._insert(record_type, payload, actor, operation, expected=row[0], connection=connection)

    def _insert(self, record_type: str, payload: dict[str, Any], actor: str, operation: str, *, expected: int | None, connection=None) -> dict[str, Any]:
        digest = sha256_hex(canonical_json({key: value for key, value in payload.items() if key != "integrity"}))
        content = content_hash(payload)
        try:
            with self.transaction() if connection is None else nullcontext(connection) as connection:
                with connection.cursor() as cursor:
                    cursor.execute("SELECT revision, status FROM engineering_head WHERE record_type=%s AND record_id=%s FOR UPDATE", (record_type, payload["record_id"]))
                    head = cursor.fetchone()
                    if expected is None and head is not None:
                        raise EngineeringConflict("PROJECT_REFERENCE_DUPLICATE", f"'{payload['record_id']}' ya existe")
                    if expected is not None:
                        if head is None:
                            raise EngineeringConflict("PROJECT_REFERENCE_MISSING", f"'{payload['record_id']}' no existe")
                        if head[0] != expected:
                            raise EngineeringConflict("PROJECT_REVISION_CONFLICT", f"Revisión esperada {expected}, cabeza {head[0]}")
                        if head[1] in {"aprobado", "archivado"}:
                            raise EngineeringConflict("PROJECT_IMMUTABLE", "La revisión aprobada o archivada es inmutable")
                    cursor.execute(
                        """INSERT INTO engineering_revision
                        (record_type, record_id, revision, previous_revision, status, digest, content_hash, payload, actor, operation)
                        VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)
                        RETURNING record_type, record_id, revision, previous_revision, status, digest, content_hash, payload, created_at, actor, operation""",
                        (record_type, payload["record_id"], payload["revision"], payload.get("previous_revision"), payload["status"], digest, content, _jsonb(payload), actor, operation),
                    )
                    record = self._row(cursor.fetchone())
                    cursor.execute(
                        """INSERT INTO engineering_head (record_type, record_id, revision, digest, status)
                        VALUES (%s,%s,%s,%s,%s)
                        ON CONFLICT (record_type, record_id) DO UPDATE SET revision=EXCLUDED.revision, digest=EXCLUDED.digest, status=EXCLUDED.status, updated_at=now()""",
                        (record_type, payload["record_id"], payload["revision"], digest, payload["status"]),
                    )
                    if record_type == "project":
                        project = payload["project"]
                        cursor.execute(
                            """INSERT INTO engineering_project (project_id, code, name, timezone, status, created_by)
                            VALUES (%s,%s,%s,%s,%s,%s)
                            ON CONFLICT (project_id) DO UPDATE SET code=EXCLUDED.code, name=EXCLUDED.name, timezone=EXCLUDED.timezone, status=EXCLUDED.status, updated_at=now()""",
                            (payload["record_id"], project["code"], project["name"], project["timezone"], payload["status"], payload["created_by"]),
                        )
                    # Serialize only the global audit tail, not the whole
                    # engineering write transaction. The advisory lock is
                    # transaction-scoped and released on commit/rollback.
                    cursor.execute(
                        "SELECT pg_advisory_xact_lock(hashtext('controlcore.engineering.audit'))"
                    )
                    cursor.execute("SELECT entry_hash FROM engineering_audit ORDER BY id DESC LIMIT 1")
                    previous = cursor.fetchone()
                    previous_hash = previous[0] if previous else ""
                    body = {"record_type": record_type, "record_id": payload["record_id"], "revision": payload["revision"], "actor": actor, "operation": operation, "result": "accepted", "digest": digest, "detail": {}, "previous_entry_hash": previous_hash}
                    cursor.execute(
                        """INSERT INTO engineering_audit
                        (record_type, record_id, revision, actor, operation, result, digest, previous_entry_hash, entry_hash, detail)
                        VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)""",
                        (record_type, payload["record_id"], payload["revision"], actor, operation, "accepted", digest, previous_hash, sha256_hex(canonical_json(body)), _jsonb({})),
                    )
                return record
        except EngineeringError:
            raise
        except Exception as error:
            self.last_error = str(error)
            raise

    @staticmethod
    def _row(row) -> dict[str, Any]:
        return {
            "record_type": row[0], "record_id": row[1], "revision": row[2], "previous_revision": row[3],
            "status": row[4], "digest": row[5], "content_hash": row[6], "payload": row[7],
            "created_at": row[8].isoformat() if hasattr(row[8], "isoformat") else row[8],
            "actor": row[9], "operation": row[10],
        }

    def get(self, record_type: str, record_id: str, *, connection=None) -> dict[str, Any] | None:
        with self._connection(connection) as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    """SELECT record_type, record_id, revision, previous_revision, status, digest, content_hash, payload, created_at, actor, operation
                    FROM engineering_revision WHERE record_type=%s AND record_id=%s ORDER BY revision DESC LIMIT 1""",
                    (record_type, record_id),
                )
                row = cursor.fetchone()
        return self._row(row) if row else None

    def get_revision(self, record_type: str, record_id: str, revision: int, *, connection=None) -> dict[str, Any] | None:
        with self._connection(connection) as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    """SELECT record_type, record_id, revision, previous_revision, status, digest, content_hash, payload, created_at, actor, operation
                    FROM engineering_revision WHERE record_type=%s AND record_id=%s AND revision=%s""",
                    (record_type, record_id, revision),
                )
                row = cursor.fetchone()
        return self._row(row) if row else None

    def list(self, record_type: str, *, status: str | None = None) -> list[dict[str, Any]]:
        with self._connection() as connection:
            with connection.cursor() as cursor:
                if status is None:
                    cursor.execute(
                        """SELECT r.record_type, r.record_id, r.revision, r.previous_revision, r.status, r.digest, r.content_hash, r.payload, r.created_at, r.actor, r.operation
                        FROM engineering_head h JOIN engineering_revision r
                        ON r.record_type=h.record_type AND r.record_id=h.record_id AND r.revision=h.revision
                        WHERE h.record_type=%s ORDER BY h.record_id""", (record_type,))
                else:
                    cursor.execute(
                        """SELECT r.record_type, r.record_id, r.revision, r.previous_revision, r.status, r.digest, r.content_hash, r.payload, r.created_at, r.actor, r.operation
                        FROM engineering_head h JOIN engineering_revision r
                        ON r.record_type=h.record_type AND r.record_id=h.record_id AND r.revision=h.revision
                        WHERE h.record_type=%s AND h.status=%s ORDER BY h.record_id""", (record_type, status))
                return [self._row(row) for row in cursor.fetchall()]

    @synchronized
    def portfolio_records(self) -> list[dict[str, Any]]:
        """One bounded query for portfolio listings (V-F16)."""
        with self._connection() as connection:
            rows = connection.execute(
                """
                SELECT h.record_type, h.record_id, h.revision, h.status, r.payload
                FROM engineering_head h
                JOIN engineering_revision r
                  ON r.record_type=h.record_type AND r.record_id=h.record_id
                 AND r.revision=h.revision
                WHERE h.record_type = ANY(%s)
                ORDER BY h.record_type, h.record_id
                """,
                (["project", "application", "sequence", "commissioning",
                  "simulation_run"],),
            ).fetchall()
        return [
            {"record_type": row[0], "record_id": row[1], "revision": row[2],
             "status": row[3], "payload": row[4]}
            for row in rows
        ]

    def revisions(self, record_type: str, record_id: str, limit: int = 50) -> list[dict[str, Any]]:
        with self._connection() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    """SELECT revision, digest, content_hash, status, actor, operation, created_at
                    FROM engineering_revision WHERE record_type=%s AND record_id=%s ORDER BY revision DESC LIMIT %s""",
                    (record_type, record_id, limit),
                )
                return [
                    {"revision": row[0], "digest": row[1], "content_hash": row[2], "status": row[3], "actor": row[4], "operation": row[5], "created_at": row[6].isoformat()}
                    for row in cursor.fetchall()
                ]

    def audit_entries(self, record_id: str | None = None, limit: int = 100) -> list[dict[str, Any]]:
        with self._connection() as connection:
            with connection.cursor() as cursor:
                if record_id is None:
                    cursor.execute("SELECT record_type, record_id, revision, actor, operation, result, digest, previous_entry_hash, entry_hash, occurred_at, detail FROM engineering_audit ORDER BY id DESC LIMIT %s", (limit,))
                else:
                    cursor.execute("SELECT record_type, record_id, revision, actor, operation, result, digest, previous_entry_hash, entry_hash, occurred_at, detail FROM engineering_audit WHERE record_id=%s ORDER BY id DESC LIMIT %s", (record_id, limit))
                return [
                    {"record_type": row[0], "record_id": row[1], "revision": row[2], "actor": row[3], "operation": row[4], "result": row[5], "digest": row[6], "previous_entry_hash": row[7], "entry_hash": row[8], "occurred_at": row[9].isoformat(), "detail": row[10]}
                    for row in cursor.fetchall()
                ]

    def verify_audit(self) -> bool:
        with self._connection() as connection:
            connection.isolation_level = psycopg.IsolationLevel.REPEATABLE_READ
            with connection.cursor(name="engineering_audit_verify") as cursor:
                cursor.execute(
                    "SELECT record_type, record_id, revision, actor, operation, "
                    "result, digest, previous_entry_hash, entry_hash, detail "
                    "FROM engineering_audit ORDER BY id ASC"
                )
                previous = ""
                while True:
                    rows = cursor.fetchmany(500)
                    if not rows:
                        break
                    for row in rows:
                        body = {
                            "record_type": row[0], "record_id": row[1],
                            "revision": row[2], "actor": row[3],
                            "operation": row[4], "result": row[5],
                            "digest": row[6], "detail": row[9],
                            "previous_entry_hash": row[7],
                        }
                        if row[7] != previous or row[8] != sha256_hex(canonical_json(body)):
                            return False
                        previous = row[8]
                return True

    def audit_count(self) -> int:
        with self._connection() as connection:
            row = connection.execute("SELECT count(*) FROM engineering_audit").fetchone()
            return int(row[0])

    def add_document(self, project_id: str, document: dict[str, Any], content: bytes | None = None) -> None:
        if content is not None:
            actual = "sha256:" + hashlib.sha256(content).hexdigest()
            if document["sha256"] != actual or int(document["bytes"]) != len(content):
                raise EngineeringConflict(
                    "PROJECT_DOCUMENT_INTEGRITY",
                    "El contenido no coincide con sha256/bytes declarados",
                )
        with self._connection() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    "SELECT sha256, bytes, content FROM engineering_document "
                    "WHERE project_id=%s AND document_id=%s AND revision=%s FOR UPDATE",
                    (project_id, document["document_id"],
                     int(document.get("revision", 1))),
                )
                existing = cursor.fetchone()
                if existing is not None:
                    existing_content = bytes(existing[2]) if existing[2] is not None else None
                    if (existing[0] != document["sha256"] or
                            int(existing[1]) != int(document["bytes"]) or
                            (content is not None and existing_content is not None
                             and existing_content != content)):
                        raise EngineeringConflict(
                            "PROJECT_DOCUMENT_CONFLICT",
                            "No se sustituye el contenido de una revisión documental",
                        )
                    if content is not None and existing_content is None:
                        cursor.execute(
                            "UPDATE engineering_document SET content=%s "
                            "WHERE project_id=%s AND document_id=%s AND revision=%s",
                            (content, project_id, document["document_id"],
                             int(document.get("revision", 1))),
                        )
                    return
                cursor.execute(
                    """INSERT INTO engineering_document
                    (project_id, document_id, revision, sha256, bytes, media_type, name, content)
                    VALUES (%s,%s,%s,%s,%s,%s,%s,%s)""",
                    (project_id, document["document_id"], int(document.get("revision", 1)), document["sha256"], int(document["bytes"]), document.get("media_type", "application/octet-stream"), document.get("name", ""), content),
                )

    def get_document(self, project_id: str, document_id: str) -> dict[str, Any] | None:
        with self._connection() as connection:
            with connection.cursor() as cursor:
                cursor.execute(
                    """SELECT document_id, revision, sha256, bytes, media_type, name, content
                    FROM engineering_document WHERE project_id=%s AND document_id=%s
                    ORDER BY revision DESC LIMIT 1""", (project_id, document_id),
                )
                row = cursor.fetchone()
        if row is None:
            return None
        return {"document_id": row[0], "revision": row[1], "sha256": row[2], "bytes": row[3],
                "media_type": row[4], "name": row[5], "content": bytes(row[6]) if row[6] is not None else None}

    def set_permissions(self, project_id: str, permissions: list[dict[str, Any]], actor: str) -> None:
        with self._connection() as connection:
            with connection.cursor() as cursor:
                # Replace the whole set: omitted subjects are revoked.
                subjects = [item["subject"] for item in permissions]
                if subjects:
                    cursor.execute(
                        "DELETE FROM engineering_permission WHERE project_id=%s "
                        "AND NOT (subject = ANY(%s))",
                        (project_id, subjects),
                    )
                else:
                    cursor.execute(
                        "DELETE FROM engineering_permission WHERE project_id=%s",
                        (project_id,),
                    )
                for item in permissions:
                    cursor.execute(
                        """INSERT INTO engineering_permission (project_id, subject, capabilities, granted_by)
                        VALUES (%s,%s,%s,%s) ON CONFLICT (project_id, subject)
                        DO UPDATE SET capabilities=EXCLUDED.capabilities, granted_by=EXCLUDED.granted_by, granted_at=now()""",
                        (project_id, item["subject"], _jsonb(item["capabilities"]), actor),
                    )
