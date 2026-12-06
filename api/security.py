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
    def __init__(self) -> None:
        self._lock = Lock()
        self._users: dict[str, User] = {}
        self._failures: dict[str, int] = {}
        self._locked_until: dict[str, float] = {}
        self._seed_defaults()

    def _seed_defaults(self) -> None:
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
            self.create(username, role, password)

    def create(self, username: str, role: str, password: str) -> User:
        if role not in ROLE_LEVEL:
            raise ValueError("unknown role")
        if len(password) < 8:
            raise ValueError("password must contain at least 8 characters")
        with self._lock:
            if username in self._users:
                raise ValueError("user already exists")
            salt = secrets.token_bytes(16)
            user = User(
                username=username,
                role=role,
                password_salt=salt,
                password_hash=_hash_password(password, salt),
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
            user.active = False


@dataclass
class Session:
    token: str
    username: str
    role: str
    expires_at: float


class SessionStore:
    def __init__(self) -> None:
        self._lock = Lock()
        self._sessions: dict[str, Session] = {}

    def create(self, user: User) -> Session:
        token = secrets.token_urlsafe(32)
        session = Session(
            token=token,
            username=user.username,
            role=user.role,
            expires_at=time.monotonic() + TOKEN_TTL_SECONDS,
        )
        with self._lock:
            self._sessions[token] = session
        return session

    def resolve(self, token: str) -> Session:
        with self._lock:
            session = self._sessions.get(token)
            if session is None or session.expires_at <= time.monotonic():
                self._sessions.pop(token, None)
                raise PermissionError("session expired")
            return session

    def revoke(self, token: str) -> None:
        with self._lock:
            self._sessions.pop(token, None)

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
