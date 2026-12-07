"""Isolation and rollback for the engineering and spatial in-memory stores."""

from contextlib import contextmanager
from copy import copy
from functools import wraps
from threading import RLock

_lock = RLock()


def synchronized(method):
    @wraps(method)
    def call(*args, **kwargs):
        with _lock:
            return method(*args, **kwargs)
    return call


@contextmanager
def revision_transaction(key, *tables, audit):
    # Copy only the affected rows. Readers and writers use the same lock.
    with _lock:
        previous = [copy(table.get(key)) for table in tables]
        audit_length = len(audit)
        try:
            yield
        except BaseException:
            for table, value in zip(tables, previous):
                if value is None:
                    table.pop(key, None)
                else:
                    table[key] = value
            del audit[audit_length:]
            raise
