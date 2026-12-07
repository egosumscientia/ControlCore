"""Persistencia espacial propiedad de la API (B39.6).

Revisiones inmutables, cabeza de concurrencia optimista y auditoría. El núcleo
C++ no enlaza PostgreSQL; esta capa es la única autoridad de persistencia.
"""

from __future__ import annotations

import hashlib
import json
import threading
from contextlib import contextmanager, nullcontext
from typing import Any

from memory_transaction import synchronized

try:
    import psycopg
    from psycopg.types.json import Jsonb
except ImportError:  # pragma: no cover
    psycopg = None
    Jsonb = None


def _jsonb(value):
    return Jsonb(value) if Jsonb is not None else json.dumps(value, ensure_ascii=False)


def _audit_hash(body: dict[str, Any]) -> str:
    return hashlib.sha256(canonical_json(body).encode("utf-8")).hexdigest()

from pg_pool import get_pool
from spatial_contract import SpatialConflict, canonical_json, seal_document

SPATIAL_SCHEMA_SQL = """
CREATE TABLE IF NOT EXISTS spatial_document (
    spatial_id TEXT PRIMARY KEY,
    title TEXT NOT NULL DEFAULT '',
    created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    updated_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS spatial_revision (
    spatial_id TEXT NOT NULL,
    revision INTEGER NOT NULL,
    digest TEXT NOT NULL,
    payload JSONB NOT NULL,
    catalog JSONB NOT NULL,
    created_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    actor TEXT NOT NULL,
    operation TEXT NOT NULL,
    PRIMARY KEY (spatial_id, revision)
);
CREATE TABLE IF NOT EXISTS spatial_head (
    spatial_id TEXT PRIMARY KEY,
    revision INTEGER NOT NULL,
    digest TEXT NOT NULL,
    updated_at TIMESTAMPTZ NOT NULL DEFAULT now()
);
CREATE TABLE IF NOT EXISTS spatial_audit (
    id BIGSERIAL PRIMARY KEY,
    spatial_id TEXT NOT NULL,
    revision INTEGER NOT NULL,
    actor TEXT NOT NULL,
    operation TEXT NOT NULL,
    result TEXT NOT NULL,
    digest TEXT NOT NULL,
    occurred_at TIMESTAMPTZ NOT NULL DEFAULT now(),
    detail JSONB NOT NULL DEFAULT '{}'::jsonb,
    previous_entry_hash TEXT NOT NULL DEFAULT '',
    entry_hash TEXT NOT NULL DEFAULT '',
    chain_version SMALLINT NOT NULL DEFAULT 0
);
CREATE INDEX IF NOT EXISTS spatial_revision_document ON spatial_revision (spatial_id, revision DESC);
ALTER TABLE spatial_audit ADD COLUMN IF NOT EXISTS previous_entry_hash TEXT NOT NULL DEFAULT '';
ALTER TABLE spatial_audit ADD COLUMN IF NOT EXISTS entry_hash TEXT NOT NULL DEFAULT '';
ALTER TABLE spatial_audit ADD COLUMN IF NOT EXISTS chain_version SMALLINT NOT NULL DEFAULT 0;
"""


class InMemorySpatialStore:
    """Implementación de prueba; no se usa en producción."""

    available = True

    def __init__(self) -> None:
        self.documents: dict[str, dict[str, Any]] = {}
        self.revisions_by_id: dict[str, list[dict[str, Any]]] = {}
        self.audit: list[dict[str, Any]] = []

    def initialize(self) -> bool:
        return True

    @synchronized
    def list(self) -> list[dict[str, Any]]:
        return [
            {
                "spatial_id": spatial_id,
                "title": entry.get("title", ""),
                "revision": entry["head"]["revision"],
                "digest": entry["head"]["digest"],
                "updated_at": entry["head"].get("updated_at", ""),
            }
            for spatial_id, entry in sorted(self.documents.items())
        ]

    @synchronized
    def get(self, spatial_id: str) -> dict[str, Any] | None:
        entry = self.documents.get(spatial_id)
        if not entry:
            return None
        revision = next((item for item in self.revisions_by_id[spatial_id] if item["revision"] == entry["head"]["revision"]), None)
        return revision

    def revisions(self, spatial_id: str, limit: int = 50) -> list[dict[str, Any]]:
        return [
            {key: item[key] for key in ("revision", "digest", "actor", "operation", "created_at")}
            for item in sorted(self.revisions_by_id.get(spatial_id, []), key=lambda item: item["revision"], reverse=True)[:limit]
        ]

    @synchronized
    def get_revision(self, spatial_id: str, revision: int) -> dict[str, Any] | None:
        return next((item for item in self.revisions_by_id.get(spatial_id, []) if item["revision"] == revision), None)

    @synchronized
    def create(self, document: dict[str, Any], catalog: dict[str, Any], actor: str) -> dict[str, Any]:
        spatial_id = document["spatial_id"]
        if spatial_id in self.documents:
            raise SpatialConflict(f"'{spatial_id}' ya existe")
        sealed = seal_document({**document, "revision": 1})
        record = {"revision": 1, "digest": sealed["integrity"]["digest"], "payload": sealed, "catalog": catalog,
                  "actor": actor, "operation": "create", "created_at": "2026-12-06T00:00:00Z"}
        self.documents[spatial_id] = {"title": document.get("title", ""), "head": {"revision": 1, "digest": record["digest"], "updated_at": record["created_at"]}}
        self.revisions_by_id.setdefault(spatial_id, []).append(record)
        body = {"spatial_id": spatial_id, "revision": 1, "actor": actor,
                "operation": "create", "result": "accepted",
                "digest": record["digest"], "detail": {},
                "previous_entry_hash": next((item["entry_hash"] for item in reversed(self.audit) if item["spatial_id"] == spatial_id), "")}
        self.audit.append({**body, "entry_hash": _audit_hash(body), "chain_version": 2})
        return record

    @synchronized
    def save(self, document: dict[str, Any], catalog: dict[str, Any], expected_revision: int, actor: str) -> dict[str, Any]:
        spatial_id = document["spatial_id"]
        entry = self.documents.get(spatial_id)
        if not entry:
            raise SpatialConflict(f"'{spatial_id}' no existe")
        if entry["head"]["revision"] != expected_revision:
            raise SpatialConflict(f"revisión esperada {expected_revision}, cabeza {entry['head']['revision']}")
        revision = expected_revision + 1
        sealed = seal_document({**document, "revision": revision})
        record = {"revision": revision, "digest": sealed["integrity"]["digest"], "payload": sealed, "catalog": catalog,
                  "actor": actor, "operation": "save", "created_at": "2026-12-06T00:00:00Z"}
        self.revisions_by_id.setdefault(spatial_id, []).append(record)
        entry["head"] = {"revision": revision, "digest": record["digest"], "updated_at": record["created_at"]}
        entry["title"] = document.get("title", entry.get("title", ""))
        body = {"spatial_id": spatial_id, "revision": revision, "actor": actor,
                "operation": "save", "result": "accepted",
                "digest": record["digest"], "detail": {},
                "previous_entry_hash": next((item["entry_hash"] for item in reversed(self.audit) if item["spatial_id"] == spatial_id), "")}
        self.audit.append({**body, "entry_hash": _audit_hash(body), "chain_version": 2})
        return record

    @synchronized
    def import_revision(self, document: dict[str, Any], catalog: dict[str, Any], actor: str, detail: dict[str, Any]) -> dict[str, Any]:
        spatial_id = document["spatial_id"]
        entry = self.documents.get(spatial_id)
        if entry:
            return self.save(document, catalog, entry["head"]["revision"], actor)
        return self.create(document, catalog, actor)

    @synchronized
    def audit_entries(self, spatial_id: str | None = None, limit: int = 100) -> list[dict[str, Any]]:
        entries = [entry for entry in self.audit if spatial_id is None or entry["spatial_id"] == spatial_id]
        return list(reversed(entries[-limit:]))

    @synchronized
    def verify_audit(self) -> bool:
        previous_by_scope: dict[str, str] = {}
        for row in self.audit:
            if row.get("chain_version", 0) < 2:
                continue
            scope = row["spatial_id"]
            body = {key: row[key] for key in (
                "spatial_id", "revision", "actor", "operation", "result",
                "digest", "detail", "previous_entry_hash")}
            if row["previous_entry_hash"] != previous_by_scope.get(scope, "") or row["entry_hash"] != _audit_hash(body):
                return False
            previous_by_scope[scope] = row["entry_hash"]
        return True


class PostgresSpatialStore:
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
    def bind_connection(self, connection):
        previous = getattr(self._local, "connection", None)
        self._local.connection = connection
        try:
            yield
        finally:
            self._local.connection = previous

    def initialize(self) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(SPATIAL_SCHEMA_SQL)
                connection.commit()
            self._initialized = True
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover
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

    def list(self) -> list[dict[str, Any]]:
        with self._connection() as connection:
            with connection.cursor() as cursor:
                cursor.execute("SELECT d.spatial_id, d.title, h.revision, h.digest, d.updated_at FROM spatial_document d JOIN spatial_head h USING (spatial_id) ORDER BY d.spatial_id")
                return [{"spatial_id": row[0], "title": row[1], "revision": row[2], "digest": row[3], "updated_at": row[4].isoformat()} for row in cursor.fetchall()]

    def get(self, spatial_id: str, *, connection=None) -> dict[str, Any] | None:
        with self._connection(connection) as connection:
            connection.execute("SELECT revision FROM spatial_head WHERE spatial_id=%s FOR UPDATE", (spatial_id,))
            with connection.cursor() as cursor:
                cursor.execute("SELECT revision, digest, payload, catalog, actor, operation, created_at FROM spatial_revision WHERE spatial_id=%s ORDER BY revision DESC LIMIT 1", (spatial_id,))
                row = cursor.fetchone()
                return self._record(row) if row else None

    @synchronized
    def get_many(self, spatial_ids: list[str]) -> dict[str, dict[str, Any]]:
        if not spatial_ids:
            return {}
        with self._connection() as connection:
            rows = connection.execute(
                """
                SELECT h.spatial_id, r.revision, r.digest, r.payload, r.catalog,
                       r.actor, r.operation, r.created_at
                FROM spatial_head h
                JOIN spatial_revision r
                  ON r.spatial_id=h.spatial_id AND r.revision=h.revision
                WHERE h.spatial_id = ANY(%s)
                """,
                (spatial_ids,),
            ).fetchall()
        return {row[0]: self._record(row[1:]) for row in rows}

    def revisions(self, spatial_id: str, limit: int = 50) -> list[dict[str, Any]]:
        with self._connection() as connection:
            with connection.cursor() as cursor:
                cursor.execute("SELECT revision, digest, actor, operation, created_at FROM spatial_revision WHERE spatial_id=%s ORDER BY revision DESC LIMIT %s", (spatial_id, limit))
                return [{"revision": row[0], "digest": row[1], "actor": row[2], "operation": row[3], "created_at": row[4].isoformat()} for row in cursor.fetchall()]

    def get_revision(self, spatial_id: str, revision: int, *, connection=None) -> dict[str, Any] | None:
        with self._connection(connection) as connection:
            with connection.cursor() as cursor:
                cursor.execute("SELECT revision, digest, payload, catalog, actor, operation, created_at FROM spatial_revision WHERE spatial_id=%s AND revision=%s", (spatial_id, revision))
                row = cursor.fetchone()
                return self._record(row) if row else None

    @staticmethod
    def _record(row) -> dict[str, Any]:
        return {"revision": row[0], "digest": row[1], "payload": row[2], "catalog": row[3], "actor": row[4], "operation": row[5], "created_at": row[6].isoformat()}

    def _insert(self, cursor, document: dict[str, Any], catalog: dict[str, Any], revision: int, actor: str, operation: str, detail: dict[str, Any] | None = None) -> dict[str, Any]:
        sealed = seal_document({**document, "revision": revision})
        digest = sealed["integrity"]["digest"]
        cursor.execute(
            "INSERT INTO spatial_revision (spatial_id, revision, digest, payload, catalog, actor, operation) VALUES (%s,%s,%s,%s,%s,%s,%s)",
            (sealed["spatial_id"], revision, digest, _jsonb(sealed), _jsonb(catalog), actor, operation),
        )
        cursor.execute(
            "INSERT INTO spatial_document (spatial_id, title) VALUES (%s,%s) ON CONFLICT (spatial_id) DO UPDATE SET title=EXCLUDED.title, updated_at=now()",
            (sealed["spatial_id"], sealed.get("title", "")),
        )
        cursor.execute(
            "INSERT INTO spatial_head (spatial_id, revision, digest) VALUES (%s,%s,%s) ON CONFLICT (spatial_id) DO UPDATE SET revision=EXCLUDED.revision, digest=EXCLUDED.digest, updated_at=now()",
            (sealed["spatial_id"], revision, digest),
        )
        cursor.execute(
            "SELECT pg_advisory_xact_lock(hashtext('controlcore.spatial.audit'), hashtext(%s))",
            (sealed["spatial_id"],),
        )
        previous_row = cursor.execute(
            "SELECT entry_hash FROM spatial_audit WHERE spatial_id=%s "
            "AND chain_version >= 2 ORDER BY id DESC LIMIT 1",
            (sealed["spatial_id"],),
        ).fetchone()
        previous = previous_row[0] if previous_row else ""
        body = {"spatial_id": sealed["spatial_id"], "revision": revision,
                "actor": actor, "operation": operation, "result": "accepted",
                "digest": digest, "detail": detail or {},
                "previous_entry_hash": previous}
        cursor.execute(
            "INSERT INTO spatial_audit (spatial_id, revision, actor, operation, "
            "result, digest, detail, previous_entry_hash, entry_hash, chain_version) "
            "VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,2)",
            (sealed["spatial_id"], revision, actor, operation, "accepted", digest,
             _jsonb(detail or {}), previous, _audit_hash(body)),
        )
        return {"revision": revision, "digest": digest, "payload": sealed, "catalog": catalog, "actor": actor, "operation": operation}

    def create(self, document: dict[str, Any], catalog: dict[str, Any], actor: str, *, connection=None) -> dict[str, Any]:
        with self._connection(connection) as connection:
            with connection.cursor() as cursor:
                cursor.execute("SELECT 1 FROM spatial_head WHERE spatial_id=%s", (document.get("spatial_id"),))
                if cursor.fetchone():
                    raise SpatialConflict("documento existente")
                result = self._insert(cursor, document, catalog, 1, actor, "create")
            return result

    def save(self, document: dict[str, Any], catalog: dict[str, Any], expected_revision: int, actor: str, *, connection=None) -> dict[str, Any]:
        with self._connection(connection) as connection:
            with connection.cursor() as cursor:
                cursor.execute("SELECT revision FROM spatial_head WHERE spatial_id=%s FOR UPDATE", (document.get("spatial_id"),))
                row = cursor.fetchone()
                if row is None:
                    raise SpatialConflict("documento inexistente")
                if row[0] != expected_revision:
                    raise SpatialConflict(f"revisión esperada {expected_revision}, cabeza {row[0]}")
                result = self._insert(cursor, document, catalog, expected_revision + 1, actor, "save")
            return result

    def import_revision(self, document: dict[str, Any], catalog: dict[str, Any], actor: str, detail: dict[str, Any], *, connection=None) -> dict[str, Any]:
        with self._connection(connection) as connection:
            with connection.cursor() as cursor:
                cursor.execute("SELECT revision FROM spatial_head WHERE spatial_id=%s FOR UPDATE", (document.get("spatial_id"),))
                row = cursor.fetchone()
                revision = (row[0] + 1) if row else 1
                result = self._insert(cursor, document, catalog, revision, actor, "import", detail)
            return result

    def audit_entries(self, spatial_id: str | None = None, limit: int = 100) -> list[dict[str, Any]]:
        with self._connection() as connection:
            with connection.cursor() as cursor:
                if spatial_id:
                    cursor.execute("SELECT spatial_id, revision, actor, operation, result, digest, occurred_at, detail, previous_entry_hash, entry_hash, chain_version FROM spatial_audit WHERE spatial_id=%s ORDER BY id DESC LIMIT %s", (spatial_id, limit))
                else:
                    cursor.execute("SELECT spatial_id, revision, actor, operation, result, digest, occurred_at, detail, previous_entry_hash, entry_hash, chain_version FROM spatial_audit ORDER BY id DESC LIMIT %s", (limit,))
                return [{"spatial_id": row[0], "revision": row[1], "actor": row[2], "operation": row[3], "result": row[4], "digest": row[5], "occurred_at": row[6].isoformat(), "detail": row[7], "previous_entry_hash": row[8], "entry_hash": row[9], "chain_version": row[10]} for row in cursor.fetchall()]

    def verify_audit(self) -> bool:
        with self._connection() as connection:
            connection.isolation_level = psycopg.IsolationLevel.REPEATABLE_READ
            with connection.cursor(name="spatial_audit_verify") as cursor:
                cursor.execute(
                    "SELECT spatial_id, revision, actor, operation, result, digest, "
                    "detail, previous_entry_hash, entry_hash FROM spatial_audit "
                    "WHERE chain_version >= 2 ORDER BY spatial_id, id ASC"
                )
                previous_by_scope: dict[str, str] = {}
                while True:
                    rows = cursor.fetchmany(500)
                    if not rows:
                        break
                    for row in rows:
                        scope = row[0]
                        previous = previous_by_scope.get(scope, "")
                        body = {"spatial_id": scope, "revision": row[1],
                                "actor": row[2], "operation": row[3],
                                "result": row[4], "digest": row[5],
                                "detail": row[6],
                                "previous_entry_hash": row[7]}
                        if row[7] != previous or row[8] != _audit_hash(body):
                            return False
                        previous_by_scope[scope] = row[8]
                return True
