"""PostgreSQL-backed user and session persistence for B21.

Migration 3 extends the approved B17/B18 schema with local API users and
sessions. Passwords remain PBKDF2-derived; session tokens are stored as
SHA-256 hashes so a database read cannot reconstruct a bearer token.
"""

from __future__ import annotations

import hashlib
import os
import time
from typing import Any

try:
    import psycopg
except ImportError:  # pragma: no cover
    psycopg = None

from pg_pool import get_pool

MIGRATION_SQL = """
CREATE TABLE IF NOT EXISTS schema_migration (
    version integer PRIMARY KEY,
    applied_at timestamptz NOT NULL DEFAULT now()
);
INSERT INTO schema_migration (version) VALUES (3)
    ON CONFLICT (version) DO NOTHING;

CREATE TABLE IF NOT EXISTS api_user (
    username text PRIMARY KEY,
    role smallint NOT NULL,
    salt bytea NOT NULL,
    password_hash text NOT NULL,
    active boolean NOT NULL DEFAULT true,
    created_at timestamptz NOT NULL DEFAULT now()
);

CREATE TABLE IF NOT EXISTS api_session (
    token_hash char(64) PRIMARY KEY,
    username text NOT NULL REFERENCES api_user(username),
    role smallint NOT NULL,
    expires_at timestamptz NOT NULL,
    created_at timestamptz NOT NULL DEFAULT now()
);
CREATE INDEX IF NOT EXISTS api_session_user_idx
    ON api_session (username);
"""


def token_hash(token: str) -> str:
    return hashlib.sha256(token.encode("utf-8")).hexdigest()


class PostgresAuthStore:
    def __init__(self, uri: str | None = None) -> None:
        self.uri = uri or os.environ.get("CONTROLCORE_PG_URI", "")
        self.last_error = ""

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
                    cursor.execute(MIGRATION_SQL)
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return False

    def available(self) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute("SELECT 1")
                    cursor.fetchone()
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return False

    def load_users(self) -> list[dict[str, Any]]:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        "SELECT username, role, salt, password_hash, active "
                        "FROM api_user ORDER BY username"
                    )
                    result = []
                    for row in cursor.fetchall():
                        username = row[0]
                        password_hash = row[3]
                        if isinstance(username, bytes):
                            username = username.decode()
                        if isinstance(password_hash, bytes):
                            password_hash = password_hash.decode()
                        result.append(
                            {
                                "username": username,
                                "role": int(row[1]),
                                "salt": bytes(row[2]),
                                "password_hash": password_hash,
                                "active": bool(row[4]),
                            }
                        )
                    return result
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return []

    def create_user(
        self, username: str, role: int, salt: bytes, password_hash: str
    ) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        """
                        INSERT INTO api_user
                            (username, role, salt, password_hash, active)
                        VALUES (%s, %s, %s, %s, true)
                        """,
                        (username, role, salt, password_hash),
                    )
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return False

    def deactivate_user(self, username: str) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        "UPDATE api_user SET active = false WHERE username = %s",
                        (username,),
                    )
                    cursor.execute(
                        "DELETE FROM api_session WHERE username = %s",
                        (username,),
                    )
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return False

    def save_session(
        self, token: str, username: str, role: int, expires_epoch: float
    ) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        """
                        INSERT INTO api_session
                            (token_hash, username, role, expires_at)
                        VALUES (%s, %s, %s, to_timestamp(%s))
                        ON CONFLICT (token_hash) DO UPDATE SET
                            username = EXCLUDED.username,
                            role = EXCLUDED.role,
                            expires_at = EXCLUDED.expires_at
                        """,
                        (token_hash(token), username, role, expires_epoch),
                    )
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return False

    def lookup_session(self, token: str) -> dict[str, Any] | None:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        """
                        SELECT u.username, u.role, extract(epoch FROM s.expires_at)
                        FROM api_session s
                        JOIN api_user u ON u.username = s.username
                        WHERE s.token_hash = %s AND s.expires_at > now()
                          AND u.active
                        """,
                        (token_hash(token),),
                    )
                    row = cursor.fetchone()
                    if row is None:
                        return None
                    username = row[0]
                    if isinstance(username, bytes):
                        username = username.decode()
                    return {
                        "username": username,
                        "role": int(row[1]),
                        "expires_epoch": float(row[2]),
                    }
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return None

    def revoke_session(self, token: str) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        "DELETE FROM api_session WHERE token_hash = %s",
                        (token_hash(token),),
                    )
            return True
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return False

    def revoke_user_sessions(self, username: str) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        "DELETE FROM api_session WHERE username = %s",
                        (username,),
                    )
            return True
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)
            return False

    def cleanup_expired(self) -> None:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute("DELETE FROM api_session WHERE expires_at <= now()")
        except Exception as error:  # pragma: no cover
            self.last_error = str(error)


def epoch_now() -> float:
    return time.time()
