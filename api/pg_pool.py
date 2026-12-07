"""Small bounded psycopg pool (no external dependency).

Connections are reused per (URI, autocommit) and reset with ROLLBACK plus
pg_advisory_unlock_all() before returning to the pool. Broken connections are
discarded. The pool is intentionally small and configurable for economical
PostgreSQL deployments.
"""

from __future__ import annotations

import os
import queue
import threading
from contextlib import contextmanager
from typing import Any

try:
    import psycopg
except ImportError:  # pragma: no cover
    psycopg = None


class _Pool:
    def __init__(self, uri: str, autocommit: bool, row_factory=None) -> None:
        self.uri = uri
        self.autocommit = autocommit
        self.row_factory = row_factory
        self.max_size = max(1, int(os.environ.get("CONTROLCORE_PG_POOL_MAX", "10")))
        self.timeout = max(0.1, float(os.environ.get("CONTROLCORE_PG_POOL_TIMEOUT", "5")))
        self._available: queue.LifoQueue[Any] = queue.LifoQueue()
        self._lock = threading.Lock()
        self._created = 0
        self._closed = False

    def _new(self):
        if psycopg is None:
            raise RuntimeError("psycopg is not installed")
        if not self.uri:
            raise RuntimeError("CONTROLCORE_PG_URI is not configured")
        return psycopg.connect(
            self.uri, autocommit=self.autocommit, connect_timeout=2,
            row_factory=self.row_factory,
        )

    def _acquire(self):
        while True:
            with self._lock:
                if self._closed:
                    raise RuntimeError("connection pool is closed")
                try:
                    connection = self._available.get_nowait()
                    create = False
                except queue.Empty:
                    if self._created < self.max_size:
                        self._created += 1
                        create = True
                    else:
                        create = False
                        connection = None
            if create:
                try:
                    return self._new()
                except Exception:
                    with self._lock:
                        self._created -= 1
                    raise
            if connection is None:
                try:
                    connection = self._available.get(timeout=self.timeout)
                except queue.Empty as error:
                    raise TimeoutError("PostgreSQL connection pool timeout") from error
            try:
                if connection.closed or connection.broken:
                    raise RuntimeError("stale connection")
                connection.execute("SELECT 1")
                if not self.autocommit:
                    connection.rollback()
                return connection
            except Exception:
                try:
                    connection.close()
                finally:
                    with self._lock:
                        self._created -= 1
                continue

    def _release(self, connection, healthy: bool) -> None:
        if self._closed or not healthy or connection.closed:
            try:
                connection.close()
            finally:
                with self._lock:
                    self._created -= 1
            return
        try:
            if not self.autocommit:
                connection.rollback()
            connection.execute("SELECT pg_advisory_unlock_all()")
            if not self.autocommit:
                connection.commit()
        except Exception:
            try:
                connection.close()
            finally:
                with self._lock:
                    self._created -= 1
            return
        self._available.put(connection)

    @contextmanager
    def connection(self):
        connection = self._acquire()
        healthy = True
        try:
            yield connection
            if not self.autocommit:
                connection.commit()
        except BaseException:
            healthy = False
            try:
                connection.rollback()
            except Exception:
                pass
            raise
        finally:
            self._release(connection, healthy)

    def stats(self) -> dict[str, int]:
        return {
            "created": self._created,
            "available": self._available.qsize(),
            "max_size": self.max_size,
        }

    def close(self) -> None:
        with self._lock:
            self._closed = True
            self._created = 0
        while True:
            try:
                connection = self._available.get_nowait()
            except queue.Empty:
                break
            try:
                connection.close()
            except Exception:
                pass


_pools: dict[tuple[str, bool, int], _Pool] = {}
_pools_lock = threading.Lock()


def get_pool(uri: str, *, autocommit: bool = False, row_factory=None) -> _Pool:
    key = (uri, autocommit, id(row_factory))
    with _pools_lock:
        pool = _pools.get(key)
        if pool is None:
            pool = _Pool(uri, autocommit, row_factory)
            _pools[key] = pool
        return pool
