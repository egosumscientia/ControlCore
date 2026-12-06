"""API-owned PostgreSQL 18.7 persistence for B17/B18 data (B20).

The C++ core never links PostgreSQL. This module is the L3 boundary: it applies
the approved schema exported by the core, mirrors configuration versions,
audit entries, events and alarms, and reports unavailability so the API can
degrade without touching control.
"""

from __future__ import annotations

import os
from typing import Any

try:
    import psycopg
except ImportError:  # pragma: no cover - exercised when dependency is absent
    psycopg = None


class PostgresStore:
    def __init__(self, uri: str | None = None) -> None:
        self.uri = uri or os.environ.get("CONTROLCORE_PG_URI", "")
        self.last_error = ""

    def _connect(self):
        if psycopg is None:
            raise RuntimeError("psycopg is not installed")
        if not self.uri:
            raise RuntimeError("CONTROLCORE_PG_URI is not configured")
        return psycopg.connect(self.uri, autocommit=True, connect_timeout=2)

    def available(self) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute("SELECT 1")
                    cursor.fetchone()
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return False

    def initialize(self, schema_sql: str) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(schema_sql)
                    cursor.execute("SELECT current_setting('server_version')")
                    version = cursor.fetchone()[0]
                    if isinstance(version, bytes):
                        version = version.decode("utf-8")
                    if not str(version).startswith("18."):
                        self.last_error = f"unsupported PostgreSQL {version}"
                        return False
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return False

    def latest_configuration_frame(self) -> str:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        """
                        SELECT payload, sha256 FROM config_version
                        ORDER BY version DESC LIMIT 1
                        """
                    )
                    row = cursor.fetchone()
                    if row is None:
                        return ""
                    payload, sha256 = row
                    if isinstance(payload, bytes):
                        payload = payload.decode("utf-8")
                    if isinstance(sha256, bytes):
                        sha256 = sha256.decode("utf-8")
                    return f"{payload}sha256={sha256}\n"
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return ""

    def configuration_versions(self, limit: int = 50) -> list[dict[str, Any]]:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    cursor.execute(
                        """
                        SELECT version, sha256, created_ns, recorded_at
                        FROM config_version ORDER BY version DESC LIMIT %s
                        """,
                        (limit,),
                    )
                    return [
                        {
                            "version": row[0],
                            "sha256": row[1],
                            "created_ns": row[2],
                            "recorded_at": row[3].isoformat(),
                        }
                        for row in cursor.fetchall()
                    ]
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return []

    def sync(self, data: dict[str, list[dict[str, Any]]]) -> bool:
        try:
            with self._connect() as connection:
                with connection.cursor() as cursor:
                    for frame in data.get("configurations", []):
                        cursor.execute(
                            """
                            INSERT INTO config_version
                                (version, schema_version, created_ns, sha256,
                                 payload)
                            VALUES (%s, %s, %s, %s, %s)
                            ON CONFLICT (version) DO NOTHING
                            """,
                            (
                                int(frame["version"]),
                                int(frame["schema_version"]),
                                int(frame["created_ns"]),
                                frame["sha256"],
                                frame["payload"],
                            ),
                        )
                    for record in data.get("audit", []):
                        cursor.execute(
                            """
                            INSERT INTO config_audit
                                (sequence, kind, occurred_ns, change_id, actor,
                                 role, authorization_id, reason, parameter,
                                 criticality, has_values, previous_value,
                                 new_value, previous_version, new_version,
                                 config_sha256, validation, application,
                                 result, rejection, previous_hash, entry_hash)
                            VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,
                                    %s,%s,%s,%s,%s,%s,%s)
                            ON CONFLICT (sequence) DO NOTHING
                            """,
                            (
                                int(record["sequence"]),
                                int(record["kind"]),
                                int(record["timestamp_ns"]),
                                int(record.get("change_id", 0)),
                                record["actor"],
                                int(record["role"]),
                                record["authorization_id"],
                                record["reason"],
                                record["parameter"],
                                int(record["criticality"]),
                                record.get("has_values") == "true",
                                float(record["previous_value"]),
                                float(record["new_value"]),
                                int(record["previous_version"]),
                                int(record["new_version"]),
                                record["configuration_hash"],
                                int(record["validation"]),
                                int(record["application"]),
                                int(record["result"]),
                                record["rejection"],
                                record["previous_hash"],
                                record["entry_hash"],
                            ),
                        )
                    for event in data.get("events", []):
                        cursor.execute(
                            """
                            INSERT INTO event_log
                                (id, occurred_ns, type, severity, source, state,
                                 code, cause, context, correlation,
                                 previous_hash, entry_hash)
                            VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)
                            ON CONFLICT (id) DO NOTHING
                            """,
                            (
                                int(event["id"]),
                                int(event["timestamp_ns"]),
                                int(event["type"]),
                                int(event["severity"]),
                                int(event["source"]),
                                int(event["state"]),
                                event["code"],
                                event["cause"],
                                event["context"],
                                event["correlation"],
                                event["previous_hash"],
                                event["entry_hash"],
                            ),
                        )
                    for alarm in data.get("alarms", []):
                        cursor.execute(
                            """
                            INSERT INTO alarm_state
                                (id, code, severity, source, state,
                                 activated_ns, acknowledged_ns, resolved_ns,
                                 correlation, updated_ns)
                            VALUES (%s,%s,%s,%s,%s,%s,%s,%s,%s,%s)
                            ON CONFLICT (id) DO UPDATE SET
                                code = EXCLUDED.code,
                                severity = EXCLUDED.severity,
                                source = EXCLUDED.source,
                                state = EXCLUDED.state,
                                acknowledged_ns = EXCLUDED.acknowledged_ns,
                                resolved_ns = EXCLUDED.resolved_ns,
                                correlation = EXCLUDED.correlation,
                                updated_ns = EXCLUDED.updated_ns
                            """,
                            (
                                alarm["id"],
                                alarm["code"],
                                int(alarm["severity"]),
                                int(alarm["source"]),
                                int(alarm["state"]),
                                int(alarm["activated_ns"]),
                                int(alarm["acknowledged_ns"]),
                                int(alarm["resolved_ns"]),
                                alarm["correlation"],
                                max(
                                    int(alarm["activated_ns"]),
                                    int(alarm["acknowledged_ns"]),
                                    int(alarm["resolved_ns"]),
                                ),
                            ),
                        )
            self.last_error = ""
            return True
        except Exception as error:  # pragma: no cover - environment dependent
            self.last_error = str(error)
            return False
