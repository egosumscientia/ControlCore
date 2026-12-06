"""Local authentication, sessions and role authorization (B20).

Credentials and sessions live in the API process. Passwords use PBKDF2-HMAC-
SHA256 with a per-user salt; tokens are random and expire. Lockout is applied
after repeated failures. These controls do not replace industrial protections.
"""

from __future__ import annotations

import hashlib
import hmac
import os
import secrets
import time
from dataclasses import dataclass, field
from threading import Lock
from typing import Any

from fastapi import Depends, HTTPException, status
from fastapi.security import HTTPAuthorizationCredentials, HTTPBearer

ROLE_LEVEL = {"operator": 1, "technician": 2, "admin": 3}
ROLE_LABEL = {1: "Operador", 2: "Técnico", 3: "Administrador técnico"}


class PersistenceError(RuntimeError):
    pass

PBKDF2_ITERATIONS = 260_000
LOCKOUT_FAILURES = 5
LOCKOUT_SECONDS = 60
TOKEN_TTL_SECONDS = int(os.environ.get("CONTROLCORE_TOKEN_TTL", "1800"))


def _hash_password(password: str, salt: bytes) -> str:
    return hashlib.pbkdf2_hmac(
        "sha256", password.encode("utf-8"), salt, PBKDF2_ITERATIONS
    ).hex()


@dataclass
class User:
    username: str
    role: str
    password_salt: bytes = field(repr=False)
    password_hash: str = field(repr=False)
    active: bool = True

    def to_public(self) -> dict[str, Any]:
        return {
            "username": self.username,
            "role": self.role,
            "role_label": ROLE_LABEL[ROLE_LEVEL[self.role]],
            "active": self.active,
        }


class UserDirectory:
    def __init__(self, store=None) -> None:
        self._lock = Lock()
        self._users: dict[str, User] = {}
        self._failures: dict[str, int] = {}
        self._locked_until: dict[str, float] = {}
        self._store = store
        self._seed_defaults()

    def attach_store(self, store) -> None:
        self._store = store
        self.load_from_store()

    def load_from_store(self) -> None:
        if self._store is None or not self._store.available():
            return
        rows = self._store.load_users()
        if not rows:
            with self._lock:
                existing = list(self._users.values())
            if existing:
                for user in existing:
                    self._store.create_user(
                        user.username,
                        ROLE_LEVEL[user.role],
                        user.password_salt,
                        user.password_hash,
                    )
            else:
                self._seed_defaults(persist=True)
            return
        with self._lock:
            self._users.clear()
            for row in rows:
                role = {1: "operator", 2: "technician", 3: "admin"}.get(
                    row["role"], "operator"
                )
                self._users[row["username"]] = User(
                    username=row["username"],
                    role=role,
                    password_salt=row["salt"],
                    password_hash=row["password_hash"],
                    active=row["active"],
                )

    def _seed_defaults(self, persist: bool = False) -> None:
        defaults = [
            ("admin", "admin", os.environ.get("CONTROLCORE_ADMIN_PASSWORD", "admin-local")),
            (
                "technician",
                "technician",
                os.environ.get("CONTROLCORE_TECHNICIAN_PASSWORD", "technician-local"),
            ),
            (
                "operator",
                "operator",
                os.environ.get("CONTROLCORE_OPERATOR_PASSWORD", "operator-local"),
            ),
        ]
        for username, role, password in defaults:
            try:
                self.create(username, role, password, persist=persist)
            except ValueError:
                continue

    def create(
        self, username: str, role: str, password: str, persist: bool = True
    ) -> User:
        if role not in ROLE_LEVEL:
            raise ValueError("unknown role")
        if len(password) < 8:
            raise ValueError("password must contain at least 8 characters")
        with self._lock:
            if username in self._users:
                raise ValueError("user already exists")
            salt = secrets.token_bytes(16)
            password_hash = _hash_password(password, salt)
            if persist and self._store is not None and getattr(
                self._store, "uri", ""
            ):
                if not self._store.available():
                    raise PersistenceError("user persistence unavailable")
                if not self._store.create_user(
                    username, ROLE_LEVEL[role], salt, password_hash
                ):
                    raise PersistenceError(
                        self._store.last_error or "user persistence failed"
                    )
            user = User(
                username=username,
                role=role,
                password_salt=salt,
                password_hash=password_hash,
            )
            self._users[username] = user
            return user

    def authenticate(self, username: str, password: str) -> User:
        now = time.monotonic()
        with self._lock:
            locked = self._locked_until.get(username, 0.0)
            if locked > now:
                raise PermissionError("account temporarily locked")
            user = self._users.get(username)
            if user is None and self._store is not None:
                self._lock.release()
                try:
                    self.load_from_store()
                finally:
                    self._lock.acquire()
                user = self._users.get(username)
            if user is None or not user.active:
                self._register_failure(username, now)
                raise PermissionError("invalid credentials")
            candidate = _hash_password(password, user.password_salt)
            if not hmac.compare_digest(candidate, user.password_hash):
                self._register_failure(username, now)
                raise PermissionError("invalid credentials")
            self._failures.pop(username, None)
            self._locked_until.pop(username, None)
            return user

    def _register_failure(self, username: str, now: float) -> None:
        count = self._failures.get(username, 0) + 1
        self._failures[username] = count
        if count >= LOCKOUT_FAILURES:
            self._locked_until[username] = now + LOCKOUT_SECONDS
            self._failures[username] = 0

    def list(self) -> list[dict[str, Any]]:
        with self._lock:
            return [user.to_public() for user in self._users.values()]

    def reset(self) -> None:
        with self._lock:
            self._users.clear()
            self._failures.clear()
            self._locked_until.clear()
        self._seed_defaults()

    def deactivate(self, username: str) -> None:
        with self._lock:
            user = self._users.get(username)
            if user is None:
                raise KeyError(username)
            if self._store is not None and getattr(self._store, "uri", ""):
                if not self._store.available():
                    raise PersistenceError("user persistence unavailable")
                if not self._store.deactivate_user(username):
                    raise PersistenceError(
                        self._store.last_error or "user persistence failed"
                    )
            user.active = False


@dataclass
class Session:
    token: str
    username: str
    role: str
    expires_at: float


class SessionStore:
    def __init__(self, store=None) -> None:
        self._lock = Lock()
        self._sessions: dict[str, Session] = {}
        self._store = store

    def attach_store(self, store) -> None:
        self._store = store

    def create(self, user: User) -> Session:
        token = secrets.token_urlsafe(32)
        expires_epoch = time.time() + TOKEN_TTL_SECONDS
        session = Session(
            token=token,
            username=user.username,
            role=user.role,
            expires_at=time.monotonic() + TOKEN_TTL_SECONDS,
        )
        if self._store is not None and self._store.available():
            (self._store.save_session(
                token, user.username, ROLE_LEVEL[user.role], expires_epoch
            ))
        with self._lock:
            self._sessions[token] = session
        return session

    def resolve(self, token: str) -> Session:
        with self._lock:
            session = self._sessions.get(token)
            if session is not None and session.expires_at > time.monotonic():
                return session
            self._sessions.pop(token, None)
        if self._store is not None and self._store.available():
            row = self._store.lookup_session(token)
            if row is not None:
                remaining = row["expires_epoch"] - time.time()
                if remaining > 0:
                    session = Session(
                        token=token,
                        username=row["username"],
                        role={1: "operator", 2: "technician", 3: "admin"}.get(
                            row["role"], "operator"
                        ),
                        expires_at=time.monotonic() + remaining,
                    )
                    with self._lock:
                        self._sessions[token] = session
                    return session
        raise PermissionError("session expired")

    def revoke(self, token: str) -> None:
        with self._lock:
            self._sessions.pop(token, None)
        if self._store is not None and self._store.available():
            self._store.revoke_session(token)

    def revoke_user(self, username: str) -> None:
        with self._lock:
            for token, session in list(self._sessions.items()):
                if session.username == username:
                    self._sessions.pop(token, None)
        if self._store is not None and self._store.available():
            self._store.revoke_user_sessions(username)

    def clear(self) -> None:
        with self._lock:
            self._sessions.clear()


@dataclass
class AccessEntry:
    timestamp: float
    username: str
    action: str
    result: str
    correlation_id: str


class AccessLog:
    def __init__(self, limit: int = 500) -> None:
        self._lock = Lock()
        self._entries: list[AccessEntry] = []
        self._limit = limit

    def append(self, entry: AccessEntry) -> None:
        with self._lock:
            self._entries.append(entry)
            if len(self._entries) > self._limit:
                del self._entries[: len(self._entries) - self._limit]

    def list(self) -> list[dict[str, Any]]:
        with self._lock:
            return [
                {
                    "timestamp": entry.timestamp,
                    "username": entry.username,
                    "action": entry.action,
                    "result": entry.result,
                    "correlation_id": entry.correlation_id,
                }
                for entry in reversed(self._entries)
            ]

    def clear(self) -> None:
        with self._lock:
            self._entries.clear()


user_directory = UserDirectory()
session_store = SessionStore()
access_log = AccessLog()
bearer = HTTPBearer(auto_error=False)


def require_role(minimum: str):
    minimum_level = ROLE_LEVEL[minimum]

    def dependency(
        credentials: HTTPAuthorizationCredentials | None = Depends(bearer),
    ) -> dict[str, Any]:
        if credentials is None:
            raise HTTPException(
                status_code=status.HTTP_401_UNAUTHORIZED,
                detail={"code": "UNAUTHENTICATED", "message": "token required"},
                headers={"WWW-Authenticate": "Bearer"},
            )
        try:
            session = session_store.resolve(credentials.credentials)
        except PermissionError as error:
            raise HTTPException(
                status_code=status.HTTP_401_UNAUTHORIZED,
                detail={"code": "SESSION_EXPIRED", "message": str(error)},
            ) from error
        if ROLE_LEVEL[session.role] < minimum_level:
            raise HTTPException(
                status_code=status.HTTP_403_FORBIDDEN,
                detail={"code": "FORBIDDEN", "message": "role not authorized"},
            )
        return {
            "username": session.username,
            "role": session.role,
            "role_level": ROLE_LEVEL[session.role],
            "token": session.token,
        }

    return dependency
