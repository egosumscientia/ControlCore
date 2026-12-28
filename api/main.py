"""ControlCore B20 local API.

FastAPI owns transport, sessions, authorization and PostgreSQL persistence.
The control, protection, command, configuration, diagnostics and communication
logic remains in the B13-B19 core exposed by the pybind11 runtime.
"""

from __future__ import annotations

import asyncio
import hmac
import json
import os
import threading
import time
import uuid
from contextlib import asynccontextmanager
from datetime import datetime, timezone
from pathlib import Path
from typing import Any, Literal

from fastapi import (
    Depends,
    FastAPI,
    HTTPException,
    Query,
    Request,
    WebSocket,
    WebSocketDisconnect,
    status,
)
from fastapi.responses import JSONResponse, Response
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel, Field

from auth_store import PostgresAuthStore
from security import (
    ROLE_LEVEL,
    PersistenceError,
    AccessEntry,
    access_log,
    session_store,
    require_role,
    user_directory,
)
from engineering_contract import EngineeringError
from observability import RequestMetrics, log_event
from report_contract import ReportValidationError, validate_report
from service import RuntimeService
from spatial_contract import SpatialConflict, SpatialValidationError


class LoginRequest(BaseModel):
    username: str = Field(max_length=128)
    password: str = Field(max_length=1024)


class CommandRequest(BaseModel):
    type: Literal["enable", "start", "stop", "disable", "reset"]
    reference_rpm: float = 0.0


class ConfigValidateRequest(BaseModel):
    updates: dict[str, float] = Field(default_factory=dict)


class ConfigChangeRequest(BaseModel):
    updates: dict[str, float] = Field(default_factory=dict)
    reason: str = ""
    authorization_id: str = ""
    operational: bool = False


class UserCreateRequest(BaseModel):
    username: str
    role: Literal["operator", "technician", "admin"]
    password: str


class LabCommunicationRequest(BaseModel):
    available: bool


class FamilySelectRequest(BaseModel):
    family: str
    variant: str
    reason: str = ""
    authorization_id: str = ""


class FamilyCommandRequest(BaseModel):
    type: Literal["enable", "start", "stop", "disable", "reset"]
    reference_rpm: float = 0.0


class FamilyAdvanceRequest(BaseModel):
    milliseconds: int = Field(ge=0, le=60_000)


class FamilySpeedRequest(BaseModel):
    rpm: float


class FamilyPositionRequest(BaseModel):
    position_rad: float


class FamilyTorqueRequest(BaseModel):
    torque_nm: float


class FamilyFaultRequest(BaseModel):
    fault: Literal[
        "bus_undervoltage",
        "bus_overvoltage",
        "motor_overtemperature",
        "phase_loss",
        "encoder_loss",
    ]
    active: bool


class SpatialCreateRequest(BaseModel):
    document: dict[str, Any]
    catalog: dict[str, Any]


class SpatialSaveRequest(BaseModel):
    document: dict[str, Any]
    catalog: dict[str, Any]
    expected_revision: int = Field(ge=1)


class SpatialImportRequest(BaseModel):
    bundle_base64: str


class LabFaultRequest(BaseModel):
    fault: Literal[
        "overcurrent",
        "overvoltage",
        "undervoltage",
        "motor_overtemperature",
        "power_overtemperature",
        "encoder_loss",
    ]
    active: bool


class HistoryArchiveRequest(BaseModel):
    before_ns: int
    reason: str = ""


class ReportPreviewRequest(BaseModel):
    families: list[str] = Field(default_factory=list)
    scope: dict[str, Any]
    period: dict[str, Any]
    options: dict[str, Any] = Field(default_factory=dict)
    template: str | dict[str, Any] | None = None


class ReportArchiveRequest(BaseModel):
    document: dict[str, Any]
    reason: str = ""


class ReportExportRequest(ReportPreviewRequest):
    format: Literal["csv", "pdf"] = "csv"


class PortfolioInstallItem(BaseModel):
    code: str
    document: dict[str, Any]
    catalog: dict[str, Any]


class PortfolioInstallRequest(BaseModel):
    projects: list[PortfolioInstallItem]


class PortfolioSimulateRequest(BaseModel):
    seed: int | None = Field(default=None, ge=0)


class PortfolioCloneRequest(BaseModel):
    code: str
    name: str


class SpatialReportRequest(BaseModel):
    options: dict[str, Any] = Field(default_factory=dict)


class SpatialReportExportRequest(SpatialReportRequest):
    format: Literal["csv", "pdf"] = "csv"


class EngineeringProjectCreateRequest(BaseModel):
    document: dict[str, Any]
    references: dict[str, Any] | None = None


class EngineeringProjectSaveRequest(BaseModel):
    document: dict[str, Any]
    expected_revision: int = Field(ge=1)
    references: dict[str, Any] | None = None


class EngineeringStatusRequest(BaseModel):
    status: Literal["en_revision", "borrador", "aprobado", "obsoleto", "archivado"]


class EngineeringRollbackRequest(BaseModel):
    target_revision: int = Field(ge=1)


class EngineeringSizingRequest(BaseModel):
    study: dict[str, Any]
    inputs: dict[str, Any]


class EngineeringSizingSaveRequest(BaseModel):
    document: dict[str, Any]
    expected_revision: int = Field(ge=1)


class EngineeringSizingCompareRequest(BaseModel):
    left: str
    right: str


class EngineeringApplicationRequest(BaseModel):
    application: dict[str, Any]
    parameters: dict[str, Any]
    operating_envelope: dict[str, Any]
    simulation_binding: dict[str, Any]
    constraints: dict[str, Any] | None = None
    interface: dict[str, Any] | None = None


class EngineeringApplicationSaveRequest(BaseModel):
    document: dict[str, Any]
    expected_revision: int = Field(ge=1)


class EngineeringApplicationEvaluateRequest(BaseModel):
    speed_rad_s: str


class EngineeringApplicationSimulateRequest(BaseModel):
    steps: int = Field(default=10000, ge=0, le=1_000_000)
    dt_s: str = "0.0001"
    speed_rad_s: str = "0"
    motor_torque_nm: str | None = None


class EngineeringApplicationCoreSimulateRequest(BaseModel):
    steps: int = Field(default=1000, ge=1, le=1_000_000)
    dt_s: str = "0.001"


class EngineeringApplicationMultiaxisRequest(BaseModel):
    master_rpm: str = "100"
    duration_ms: int = Field(default=1000, ge=1, le=60_000)
    fault_axis: int | None = Field(default=None, ge=0, le=7)
    fault: str = ""
    master_position_rad: str | None = None
    disturbance_axis: int | None = Field(default=None, ge=0, le=7)
    disturbance_torque_nm: str | None = None
    coupling: bool = True
    seed: int = Field(default=0, ge=0)


class EngineeringIdentifyRequest(BaseModel):
    samples: list[dict[str, Any]]
    sample_period_s: str
    seed: int | None = None


class EngineeringTuningRequest(BaseModel):
    study: dict[str, Any]
    plant_model: dict[str, Any]
    experiment: dict[str, Any]
    algorithm: dict[str, Any]


class EngineeringTuningSaveRequest(BaseModel):
    document: dict[str, Any]
    expected_revision: int = Field(ge=1)


class EngineeringTuningCompareRequest(BaseModel):
    left: str
    right: str


class EngineeringTuningApplyRequest(BaseModel):
    authorization_id: str


class EngineeringTuningRollbackRequest(BaseModel):
    previous: dict[str, float]
    authorization_id: str


class EngineeringSequenceRequest(BaseModel):
    sequence: dict[str, Any]
    interface: dict[str, Any]
    steps: list[dict[str, Any]]
    transitions: list[dict[str, Any]]
    timing: dict[str, Any]
    semantics: dict[str, Any]
    branches: list[dict[str, Any]] | None = None


class EngineeringSequenceSaveRequest(BaseModel):
    document: dict[str, Any]
    expected_revision: int = Field(ge=1)


class EngineeringSequenceScanRequest(BaseModel):
    inputs: dict[str, Any] = Field(default_factory=dict)
    now_ms: int = Field(default=0, ge=0)
    protection_trip: bool = False
    command_channel_enabled: bool = True


class EngineeringSequenceL2AdvanceRequest(BaseModel):
    milliseconds: int = Field(default=1, ge=1, le=10_000)
    inputs: dict[str, Any] = Field(default_factory=dict)


class EngineeringCommissioningRequest(BaseModel):
    protocol: dict[str, Any]
    preconditions: list[dict[str, Any]]
    cases: list[dict[str, Any]]


class EngineeringCommissioningSaveRequest(BaseModel):
    document: dict[str, Any]
    expected_revision: int = Field(ge=1)


class EngineeringCommissioningRunRequest(BaseModel):
    seed: int = Field(ge=0, default=0)


class EngineeringCloneRequest(BaseModel):
    project_id: str
    code: str
    name: str


class EngineeringImportRequest(BaseModel):
    bundle_base64: str = Field(max_length=120_000_000)


class EngineeringReportRequest(BaseModel):
    report_type: str = "consolidated"
    asset_id: str | None = None


class EngineeringDocumentRequest(BaseModel):
    document: dict[str, Any]


class EngineeringPermissionRequest(BaseModel):
    permissions: list[dict[str, Any]]


SECURITY_HEADERS = {
    "Content-Security-Policy": (
        "default-src 'self'; script-src 'self'; style-src 'self' 'unsafe-inline'; "
        "img-src 'self' data: blob:; connect-src 'self'; "
        "font-src 'self' data:; object-src 'none'; base-uri 'none'; "
        "frame-ancestors 'none'; form-action 'self'"
    ),
    "X-Content-Type-Options": "nosniff",
    "X-Frame-Options": "DENY",
    "Referrer-Policy": "no-referrer",
    "Permissions-Policy": "camera=(), microphone=(), geolocation=()",
    "Cross-Origin-Opener-Policy": "same-origin",
    "Cross-Origin-Resource-Policy": "same-origin",
    "X-Permitted-Cross-Domain-Policies": "none",
}


def _apply_security_headers(response):
    for name, value in SECURITY_HEADERS.items():
        response.headers.setdefault(name, value)
    return response


def _login_attempt_allowed(
    window: dict[tuple[int, str], int],
    lock: threading.Lock,
    client: str,
    now_second: int,
    limit: int,
) -> bool:
    with lock:
        for key in tuple(window):
            if key[0] < now_second - 2:
                del window[key]
        key = (now_second, client)
        count = window.get(key, 0) + 1
        window[key] = count
    return count <= limit


def _websocket_credentials(websocket: WebSocket) -> tuple[str, str | None]:
    """Read the bearer token from the WebSocket subprotocol list.

    Browsers cannot set an Authorization header on WebSocket, so the client
    offers ``["controlcore", token]`` and the server selects ``controlcore``.
    The token never appears in the URL or in access logs.
    """
    header = websocket.headers.get("sec-websocket-protocol", "")
    parts = [part.strip() for part in header.split(",") if part.strip()]
    if len(parts) >= 2 and parts[0] == "controlcore":
        return parts[1], "controlcore"
    return "", None


@asynccontextmanager
async def _lifespan(app: FastAPI):
    app.state.service.history_start()
    log_event(
        "api.start",
        version=app.version,
        postgres=app.state.service.db_available,
    )
    try:
        yield
    finally:
        app.state.service.history_stop()
        log_event("api.stop")


def create_app(service: RuntimeService | None = None) -> FastAPI:
    app = FastAPI(title="ControlCore API", version="0.40.0", lifespan=_lifespan)
    app.state.service = service or RuntimeService()
    app.state.metrics = RequestMetrics()
    app.state.auth_store = PostgresAuthStore()
    app.state.auth_store.initialize()
    user_directory.attach_store(app.state.auth_store)
    session_store.attach_store(app.state.auth_store)
    app.state.auth_store.cleanup_expired()

    app.state.rate_window = {}  # second -> client -> request count
    app.state.login_window = {}  # (second, client) -> login count
    app.state.login_lock = threading.Lock()
    max_body_bytes = max(1, int(os.environ.get("CONTROLCORE_MAX_BODY_BYTES", "80000000")))
    max_requests_per_second = max(
        1, int(os.environ.get("CONTROLCORE_MAX_RPS", "200"))
    )
    max_login_requests_per_second = max(
        1, int(os.environ.get("CONTROLCORE_LOGIN_RPS", "10"))
    )
    if not user_directory.list():
        raise RuntimeError(
            "No hay usuarios configurados. Defina CONTROLCORE_ADMIN_PASSWORD "
            "(y opcionalmente las contraseñas de técnico y operador) antes de iniciar."
        )

    @app.middleware("http")
    async def correlation_middleware(request: Request, call_next):
        request.state.correlation_id = (
            request.headers.get("X-Correlation-ID") or str(uuid.uuid4())
        )
        try:
            content_length = int(request.headers.get("content-length", "0"))
        except ValueError:
            content_length = 0
        if content_length > max_body_bytes:
            return _apply_security_headers(JSONResponse(
                status_code=status.HTTP_413_REQUEST_ENTITY_TOO_LARGE,
                content={
                    "error": {
                        "code": "BODY_TOO_LARGE",
                        "message": "request body exceeds the API limit",
                        "correlation_id": request.state.correlation_id,
                        "details": {},
                    }
                },
            ))
        client = request.client.host if request.client else "local"
        second = int(time.monotonic())
        windows = app.state.rate_window
        for window_second in tuple(windows):
            if window_second < second - 2:
                del windows[window_second]
        counts = windows.setdefault(second, {})
        count = counts.get(client, 0) + 1
        counts[client] = count
        if count > max_requests_per_second:
            return _apply_security_headers(JSONResponse(
                status_code=status.HTTP_429_TOO_MANY_REQUESTS,
                content={
                    "error": {
                        "code": "RATE_LIMITED",
                        "message": "request rate exceeded",
                        "correlation_id": request.state.correlation_id,
                        "details": {},
                    }
                },
            ))
        # Read the body before FastAPI parses it so the limit applies to
        # chunked requests too, then replay the original messages downstream.
        messages: list[dict[str, Any]] = []
        received = 0
        while True:
            message = await request._receive()
            if message.get("type") == "http.disconnect":
                return _apply_security_headers(JSONResponse(
                    status_code=status.HTTP_400_BAD_REQUEST,
                    content={"error": {
                        "code": "BODY_INCOMPLETE",
                        "message": "request body was interrupted",
                        "correlation_id": request.state.correlation_id,
                        "details": {},
                    }},
                ))
            if message.get("type") != "http.request":
                continue
            received += len(message.get("body", b""))
            if received > max_body_bytes:
                return _apply_security_headers(JSONResponse(
                    status_code=status.HTTP_413_REQUEST_ENTITY_TOO_LARGE,
                    content={"error": {
                        "code": "BODY_TOO_LARGE",
                        "message": "request body exceeds the API limit",
                        "correlation_id": request.state.correlation_id,
                        "details": {},
                    }},
                ))
            messages.append(message)
            if not message.get("more_body", False):
                break
        replayed = 0
        original_receive = request._receive

        async def replay_receive():
            nonlocal replayed
            if replayed < len(messages):
                message = messages[replayed]
                replayed += 1
                return message
            # Do not fabricate a disconnect: FileResponse listens for
            # ``http.disconnect`` while streaming and would truncate the body
            # (including the compiled UI) if one were reported early.
            return await original_receive()

        request._receive = replay_receive
        response = await call_next(request)
        response.headers["X-Correlation-ID"] = request.state.correlation_id
        return _apply_security_headers(response)

    # Registered after the correlation middleware so it is the outermost
    # layer: it times the whole request and sees the resolved route template.
    @app.middleware("http")
    async def observability_middleware(request: Request, call_next):
        started = time.perf_counter()
        app.state.metrics.enter()
        try:
            response = await call_next(request)
        except Exception:
            route = request.scope.get("route")
            app.state.metrics.observe(
                request.method,
                getattr(route, "path", "unmatched"),
                500,
                time.perf_counter() - started,
            )
            app.state.metrics.leave()
            raise
        route = request.scope.get("route")
        app.state.metrics.observe(
            request.method,
            getattr(route, "path", "unmatched"),
            response.status_code,
            time.perf_counter() - started,
        )
        if request.url.path.startswith("/api/"):
            response.headers.setdefault("Cache-Control", "no-store")
        forwarded = request.headers.get("x-forwarded-proto", "")
        forwarded = forwarded.split(",")[0].strip().lower()
        if os.environ.get("CONTROLCORE_HSTS", "1") != "0" and (
            request.url.scheme == "https" or forwarded == "https"
        ):
            response.headers.setdefault(
                "Strict-Transport-Security", "max-age=31536000"
            )
        app.state.metrics.leave()
        return response

    @app.exception_handler(ReportValidationError)
    async def report_error(request: Request, exc: ReportValidationError):
        return JSONResponse(
            status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
            content={"error": {
                "code": exc.code,
                "message": str(exc),
                "correlation_id": getattr(request.state, "correlation_id", ""),
                "details": {"path": exc.path} if exc.path else {},
            }},
        )

    @app.exception_handler(EngineeringError)
    async def engineering_error(request: Request, exc: EngineeringError):
        return JSONResponse(
            status_code=exc.status_code,
            content={"error": {
                "code": exc.code,
                "message": str(exc),
                "correlation_id": getattr(request.state, "correlation_id", ""),
                "details": {"path": exc.path} if exc.path else {},
            }},
        )

    @app.exception_handler(HTTPException)
    async def http_error(request: Request, exc: HTTPException):
        detail = exc.detail
        if isinstance(detail, dict):
            body = {
                "code": detail.get("code", "ERROR"),
                "message": detail.get("message", ""),
                "correlation_id": getattr(
                    request.state, "correlation_id", ""
                ),
                "details": detail.get("details", {key: value for key, value in detail.items() if key not in ("code", "message")}),
            }
        else:
            body = {
                "code": f"HTTP_{exc.status_code}",
                "message": str(detail),
                "correlation_id": getattr(
                    request.state, "correlation_id", ""
                ),
                "details": {},
            }
        return JSONResponse(
            status_code=exc.status_code,
            content={"error": body},
            headers=exc.headers,
        )

    def current_service(request: Request) -> RuntimeService:
        return request.app.state.service

    @app.post("/api/v1/auth/login")
    def login(payload: LoginRequest, request: Request) -> dict[str, Any]:
        correlation = getattr(request.state, "correlation_id", "")
        client = request.client.host if request.client else "local"
        if not _login_attempt_allowed(
            app.state.login_window,
            app.state.login_lock,
            client,
            int(time.monotonic()),
            max_login_requests_per_second,
        ):
            raise HTTPException(
                status_code=status.HTTP_429_TOO_MANY_REQUESTS,
                detail={"code": "LOGIN_RATE_LIMITED", "message": "login rate exceeded"},
            )
        try:
            user = user_directory.authenticate(
                payload.username, payload.password, client=client
            )
        except PermissionError as error:
            access_log.append(
                AccessEntry(
                    time.time(),
                    payload.username,
                    "login",
                    "rejected",
                    correlation,
                )
            )
            log_event(
                "auth.login.rejected",
                username=payload.username,
                client=client,
                reason=str(error),
                correlation_id=correlation,
            )
            # One generic message for every failure: distinguishing an unknown
            # user, a wrong password or a temporary lock leaks account state.
            raise HTTPException(
                status_code=status.HTTP_401_UNAUTHORIZED,
                detail={
                    "code": "INVALID_CREDENTIALS",
                    "message": "invalid credentials",
                },
            ) from error
        try:
            session = session_store.create(user)
        except PersistenceError as error:
            raise HTTPException(
                status_code=status.HTTP_503_SERVICE_UNAVAILABLE,
                detail={
                    "code": "SESSION_PERSISTENCE_UNAVAILABLE",
                    "message": str(error),
                },
            ) from error
        access_log.append(
            AccessEntry(time.time(), user.username, "login", "accepted", correlation)
        )
        log_event(
            "auth.login.accepted",
            username=user.username,
            role=user.role,
            client=client,
            correlation_id=correlation,
        )
        return {
            "token": session.token,
            "expires_in": int(session.expires_at - time.monotonic()),
            "persistent": session.persistent,
            "user": user.to_public(),
        }

    @app.post("/api/v1/auth/logout")
    def logout(
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, bool]:
        session_store.revoke(session["token"])
        access_log.append(
            AccessEntry(time.time(), session["username"], "logout", "recorded", "")
        )
        return {"ok": True}

    @app.get("/api/v1/auth/me")
    def me(
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return {key: session[key] for key in ("username", "role", "role_level")}

    @app.get("/api/v1/health")
    def health(request: Request) -> dict[str, Any]:
        return current_service(request).health()

    @app.get("/api/v1/health/details")
    def health_details(
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        return current_service(request).health_details()

    @app.get("/api/v1/ready")
    def ready(request: Request) -> JSONResponse:
        health_now = current_service(request).health()
        is_ready = health_now["status"] == "ok"
        return JSONResponse(
            status_code=(
                status.HTTP_200_OK if is_ready else status.HTTP_503_SERVICE_UNAVAILABLE
            ),
            content={
                "ready": is_ready,
                "api": "online",
                "postgres": health_now["postgres"],
            },
        )

    @app.get("/api/v1/metrics")
    def metrics(request: Request) -> Response:
        header = request.headers.get("authorization", "")
        token = header[7:].strip() if header.startswith("Bearer ") else ""
        expected = os.environ.get("CONTROLCORE_METRICS_TOKEN", "")
        authorized = bool(expected) and hmac.compare_digest(token, expected)
        if not authorized and token:
            try:
                session = session_store.resolve(token)
                authorized = ROLE_LEVEL[session.role] >= ROLE_LEVEL["admin"]
            except PermissionError:
                authorized = False
        if not authorized:
            raise HTTPException(
                status_code=status.HTTP_401_UNAUTHORIZED,
                detail={"code": "UNAUTHENTICATED", "message": "metrics token required"},
                headers={"WWW-Authenticate": "Bearer"},
            )
        postgres_up = current_service(request).db_available
        return Response(
            app.state.metrics.render(postgres_up),
            media_type="text/plain; version=0.0.4; charset=utf-8",
        )

    @app.get("/api/v1/state")
    def state(
        request: Request,
        include_observation_time: bool = False,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        snapshot = current_service(request).state()
        if include_observation_time:
            return {**snapshot, "observed_at": datetime.now(timezone.utc).isoformat()}
        return snapshot

    @app.post("/api/v1/commands")
    def command(
        payload: CommandRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).command(
            payload.type, payload.reference_rpm
        )

    @app.get("/api/v1/config")
    def configuration(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).parameters()

    @app.post("/api/v1/config/validate")
    def validate_configuration(
        payload: ConfigValidateRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).validate_configuration(payload.updates)
        except ValueError as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": "CONFIG_PARAMETER_UNKNOWN", "message": str(error)},
            ) from error

    @app.put("/api/v1/config")
    def change_configuration(
        payload: ConfigChangeRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        try:
            result = current_service(request).change_configuration(
                payload.updates,
                session["username"],
                ROLE_LEVEL[session["role"]],
                payload.reason,
                payload.authorization_id,
                payload.operational,
            )
        except ValueError as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": "CONFIG_PARAMETER_UNKNOWN", "message": str(error)},
            ) from error
        if not result["accepted"]:
            raise HTTPException(
                status_code=status.HTTP_409_CONFLICT,
                detail={
                    "code": "CONFIG_REJECTED",
                    "message": result["rejection"],
                    "details": result,
                },
            )
        return result

    @app.get("/api/v1/config/versions")
    def configuration_versions(
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> list[dict[str, Any]]:
        return current_service(request).configuration_versions()

    @app.get("/api/v1/events")
    def events(
        request: Request,
        limit: int = 200,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> list[dict[str, Any]]:
        return current_service(request).events(max(1, min(limit, 1000)))

    @app.get("/api/v1/alarms")
    def alarms(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).alarms()

    @app.post("/api/v1/alarms/{alarm_id}/ack")
    def acknowledge_alarm(
        alarm_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, bool]:
        ok = current_service(request).acknowledge_alarm(
            alarm_id, session["username"], ROLE_LEVEL[session["role"]]
        )
        if not ok:
            raise HTTPException(
                status_code=status.HTTP_404_NOT_FOUND,
                detail={"code": "ALARM_NOT_FOUND", "message": "alarm not active"},
            )
        return {"acknowledged": True}

    @app.get("/api/v1/audit")
    def audit(
        request: Request,
        limit: int = 200,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> list[dict[str, Any]]:
        return current_service(request).audit(max(1, min(limit, 1000)))

    @app.get("/api/v1/users")
    def users(
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> list[dict[str, Any]]:
        return user_directory.list()

    @app.post("/api/v1/users")
    def create_user(
        payload: UserCreateRequest,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        try:
            user = user_directory.create(
                payload.username, payload.role, payload.password
            )
        except PersistenceError as error:
            raise HTTPException(
                status_code=status.HTTP_503_SERVICE_UNAVAILABLE,
                detail={"code": "USER_STORE_UNAVAILABLE", "message": str(error)},
            ) from error
        except ValueError as error:
            raise HTTPException(
                status_code=status.HTTP_409_CONFLICT,
                detail={"code": "USER_REJECTED", "message": str(error)},
            ) from error
        return user.to_public()

    @app.delete("/api/v1/users/{username}")
    def deactivate_user(
        username: str,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, bool]:
        if username == session["username"]:
            raise HTTPException(
                status_code=status.HTTP_409_CONFLICT,
                detail={
                    "code": "SELF_DEACTIVATION",
                    "message": "cannot deactivate the active account",
                },
            )
        try:
            user_directory.deactivate(username)
            session_store.revoke_user(username)
        except PersistenceError as error:
            raise HTTPException(
                status_code=status.HTTP_503_SERVICE_UNAVAILABLE,
                detail={"code": "USER_STORE_UNAVAILABLE", "message": str(error)},
            ) from error
        except KeyError as error:
            raise HTTPException(
                status_code=status.HTTP_404_NOT_FOUND,
                detail={"code": "USER_NOT_FOUND", "message": username},
            ) from error
        return {"deactivated": True}

    @app.get("/api/v1/access")
    def access(
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> list[dict[str, Any]]:
        return access_log.list()

    @app.post("/api/v1/lab/communication")
    def lab_communication(
        payload: LabCommunicationRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        current_service(request).set_communication(payload.available)
        return current_service(request).state()

    @app.post("/api/v1/lab/fault")
    def lab_fault(
        payload: LabFaultRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        return current_service(request).inject_fault(payload.fault, payload.active)

    @app.post("/api/v1/lab/clear-faults")
    def lab_clear_faults(
        request: Request,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        with request.app.state.service.lock:
            request.app.state.service.runtime.clear_bench_faults()
            request.app.state.service.sync_persistence()
            return request.app.state.service.state()

    @app.get("/api/v1/lab/families")
    def family_catalog(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).family_catalog()

    @app.get("/api/v1/lab/family")
    def family_state(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).family_state()

    @app.post("/api/v1/lab/family/select")
    def family_select(
        payload: FamilySelectRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        try:
            result = current_service(request).family_select(
                payload.family,
                payload.variant,
                session["username"],
                session["role_level"],
                payload.reason,
                payload.authorization_id,
            )
        except ValueError as error:
            raise HTTPException(
                status_code=status.HTTP_400_BAD_REQUEST,
                detail={"code": "UNKNOWN_FAMILY", "message": str(error)},
            ) from error
        if not result.get("accepted"):
            raise HTTPException(
                status_code=status.HTTP_409_CONFLICT,
                detail={
                    "code": "FAMILY_CHANGE_REJECTED",
                    "message": result.get("rejection", "rejected"),
                },
            )
        return result

    @app.post("/api/v1/lab/family/command")
    def family_command(
        payload: FamilyCommandRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).family_command(
            payload.type, payload.reference_rpm
        )

    @app.post("/api/v1/lab/family/advance")
    def family_advance(
        payload: FamilyAdvanceRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).family_advance(payload.milliseconds)

    @app.post("/api/v1/lab/family/speed")
    def family_speed(
        payload: FamilySpeedRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).family_set_speed(payload.rpm)
        except ValueError as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": "FAMILY_REFERENCE_INVALID", "message": str(error)},
            ) from error

    @app.post("/api/v1/lab/family/position")
    def family_position(
        payload: FamilyPositionRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).family_set_position(payload.position_rad)
        except ValueError as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": "FAMILY_REFERENCE_INVALID", "message": str(error)},
            ) from error

    @app.post("/api/v1/lab/family/torque")
    def family_torque(
        payload: FamilyTorqueRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).family_set_torque(payload.torque_nm)
        except ValueError as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": "FAMILY_REFERENCE_INVALID", "message": str(error)},
            ) from error

    @app.post("/api/v1/lab/family/fault")
    def family_fault(
        payload: FamilyFaultRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        return current_service(request).family_inject_fault(
            payload.fault, payload.active
        )

    @app.post("/api/v1/lab/family/clear-faults")
    def family_clear_faults(
        request: Request,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        return current_service(request).family_clear_faults()

    @app.get("/api/v1/spatial")
    def spatial_list(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        try:
            return current_service(request).spatial_list()
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error

    @app.get("/api/v1/spatial/{spatial_id}")
    def spatial_get(
        spatial_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        try:
            record = current_service(request).spatial_get(spatial_id)
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error
        if record is None:
            raise HTTPException(status_code=404, detail={"code": "SPATIAL_NOT_FOUND", "message": spatial_id})
        return record

    @app.post("/api/v1/spatial", status_code=201)
    def spatial_create(
        payload: SpatialCreateRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).spatial_create(payload.document, payload.catalog, session["username"])
        except SpatialValidationError as error:
            raise HTTPException(status_code=422, detail={"code": "SPATIAL_INVALID", "message": str(error), "issues": error.issues}) from error
        except SpatialConflict as error:
            raise HTTPException(status_code=409, detail={"code": "SPATIAL_CONFLICT", "message": str(error)}) from error
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error

    @app.put("/api/v1/spatial/{spatial_id}")
    def spatial_save(
        spatial_id: str,
        payload: SpatialSaveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).spatial_save(
                spatial_id, payload.document, payload.catalog,
                payload.expected_revision, session["username"],
            )
        except SpatialValidationError as error:
            raise HTTPException(status_code=422, detail={"code": "SPATIAL_INVALID", "message": str(error), "issues": error.issues}) from error
        except SpatialConflict as error:
            raise HTTPException(status_code=409, detail={"code": "SPATIAL_CONFLICT", "message": str(error)}) from error
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error

    @app.get("/api/v1/spatial/{spatial_id}/revisions")
    def spatial_revisions(
        spatial_id: str,
        request: Request,
        limit: int = 50,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        try:
            return current_service(request).spatial_revisions(spatial_id, limit)
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error

    @app.get("/api/v1/spatial/{spatial_id}/revisions/{revision}")
    def spatial_revision(
        spatial_id: str,
        revision: int,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        try:
            record = current_service(request).spatial_revision(spatial_id, revision)
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error
        if record is None:
            raise HTTPException(status_code=404, detail={"code": "SPATIAL_NOT_FOUND", "message": spatial_id})
        return record

    @app.post("/api/v1/spatial/import")
    def spatial_import(
        payload: SpatialImportRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).spatial_import(payload.bundle_base64, session["username"])
        except SpatialValidationError as error:
            raise HTTPException(status_code=422, detail={"code": "SPATIAL_INVALID", "message": str(error), "issues": error.issues}) from error
        except SpatialConflict as error:
            raise HTTPException(status_code=409, detail={"code": "SPATIAL_CONFLICT", "message": str(error)}) from error
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error

    @app.get("/api/v1/spatial/{spatial_id}/export")
    def spatial_export(
        spatial_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).spatial_export(spatial_id, session["username"])
        except KeyError as error:
            raise HTTPException(status_code=404, detail={"code": "SPATIAL_NOT_FOUND", "message": spatial_id}) from error
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error

    @app.get("/api/v1/spatial/{spatial_id}/audit")
    def spatial_audit(
        spatial_id: str,
        request: Request,
        limit: int = 100,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> list[dict[str, Any]]:
        try:
            return current_service(request).spatial_audit(spatial_id, limit)
        except RuntimeError as error:
            raise HTTPException(status_code=503, detail={"code": "SPATIAL_UNAVAILABLE", "message": str(error)}) from error

    @app.post("/api/v1/spatial/{spatial_id}/report")
    def spatial_report(
        spatial_id: str,
        payload: SpatialReportRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        document = current_service(request).spatial_report(spatial_id, payload.options, session["username"])
        if document is None:
            raise HTTPException(status_code=404, detail={"code": "SPATIAL_NOT_FOUND", "message": spatial_id})
        return document

    @app.post("/api/v1/spatial/{spatial_id}/report/export")
    def spatial_report_export(
        spatial_id: str,
        payload: SpatialReportExportRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> Response:
        result = current_service(request).spatial_report_export(spatial_id, payload.format, payload.options, session["username"])
        if result is None:
            raise HTTPException(status_code=404, detail={"code": "SPATIAL_NOT_FOUND", "message": spatial_id})
        data, media, filename, manifest = result
        return Response(
            content=data,
            media_type=media,
            headers={
                "Content-Disposition": f'attachment; filename="{filename}"',
                "X-Report-Id": manifest["report_id"],
                "X-Content-Hash": manifest["content_hash"],
                "X-Export-Id": manifest["export_id"],
            },
        )

    # ---- B47 consolidation: portfolio permanente ------------------------
    @app.get("/api/v1/portfolio")
    def portfolio_list(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).portfolio_list()

    @app.get("/api/v1/portfolio/{code}")
    def portfolio_get(
        code: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        entry = current_service(request).portfolio.get(code)
        if entry is None:
            raise HTTPException(status_code=404, detail={"code": "PORTFOLIO_NOT_FOUND", "message": code})
        return entry

    @app.post("/api/v1/portfolio/install")
    def portfolio_install(
        payload: PortfolioInstallRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        return current_service(request).portfolio_install(
            [item.model_dump() for item in payload.projects], session["username"], session["role"],
        )

    @app.post("/api/v1/portfolio/{code}/simulate")
    def portfolio_simulate(
        code: str,
        payload: PortfolioSimulateRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).portfolio_simulate(code, session["username"], session["role"], payload.seed)

    @app.get("/api/v1/portfolio/{code}/simulation/latest")
    def portfolio_latest(
        code: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        run = current_service(request).portfolio_latest_run(code)
        if run is None:
            raise HTTPException(status_code=404, detail={"code": "PORTFOLIO_SIMULATION_MISSING", "message": code})
        return run

    @app.post("/api/v1/portfolio/{code}/restore")
    def portfolio_restore(
        code: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        return current_service(request).portfolio_restore(code, session["username"], session["role"])

    @app.post("/api/v1/portfolio/{code}/clone")
    def portfolio_clone(
        code: str,
        payload: PortfolioCloneRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        return current_service(request).portfolio_clone(code, payload.code, payload.name, session["username"], session["role"])

    # ---- Fase IX: ingeniería de proyectos (B41) -------------------------
    # ---- B42: dimensionamiento ------------------------------------------
    @app.post("/api/v1/engineering/sizing/preview")
    def engineering_sizing_preview(
        payload: EngineeringSizingRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.preview_sizing(
            payload.study, payload.inputs, actor=session["username"], role=session["role"]
        )

    @app.get("/api/v1/engineering/sizing")
    def engineering_sizing_list(
        request: Request,
        project_id: str | None = Query(default=None),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.list_sizing(role=session["role"], project_id=project_id)

    @app.post("/api/v1/engineering/sizing", status_code=201)
    def engineering_sizing_create(
        payload: EngineeringSizingRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.create_sizing(
            payload.study, payload.inputs, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/sizing/compare")
    def engineering_sizing_compare(
        payload: EngineeringSizingCompareRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.compare_sizing(payload.left, payload.right, role=session["role"])

    @app.get("/api/v1/engineering/sizing/{sizing_id}")
    def engineering_sizing_get(
        sizing_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.get_sizing(sizing_id, role=session["role"])

    @app.put("/api/v1/engineering/sizing/{sizing_id}")
    def engineering_sizing_save(
        sizing_id: str,
        payload: EngineeringSizingSaveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.save_sizing(
            sizing_id, payload.document, expected_revision=payload.expected_revision,
            actor=session["username"], role=session["role"],
        )

    @app.post("/api/v1/engineering/sizing/{sizing_id}/status")
    def engineering_sizing_status(
        sizing_id: str,
        payload: EngineeringStatusRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.sizing_status(
            sizing_id, payload.status, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/sizing/{sizing_id}/sensitivity")
    def engineering_sizing_sensitivity(
        sizing_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.sizing_sensitivity(sizing_id, role=session["role"])

    # ---- B43: aplicaciones industriales ---------------------------------
    @app.post("/api/v1/engineering/applications/preview")
    def engineering_application_preview(
        payload: EngineeringApplicationRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.preview_application(payload.model_dump(), actor=session["username"], role=session["role"])

    @app.get("/api/v1/engineering/applications")
    def engineering_application_list(
        request: Request,
        project_id: str | None = Query(default=None),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.list_applications(role=session["role"], project_id=project_id)

    @app.post("/api/v1/engineering/applications", status_code=201)
    def engineering_application_create(
        payload: EngineeringApplicationRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.create_application(payload.model_dump(), actor=session["username"], role=session["role"])

    @app.get("/api/v1/engineering/applications/{application_id}")
    def engineering_application_get(
        application_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.get_application(application_id, role=session["role"])

    @app.put("/api/v1/engineering/applications/{application_id}")
    def engineering_application_save(
        application_id: str,
        payload: EngineeringApplicationSaveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.save_application(
            application_id, payload.document, expected_revision=payload.expected_revision,
            actor=session["username"], role=session["role"],
        )

    @app.post("/api/v1/engineering/applications/{application_id}/status")
    def engineering_application_status(
        application_id: str,
        payload: EngineeringStatusRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.application_status(
            application_id, payload.status, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/applications/{application_id}/evaluate")
    def engineering_application_evaluate(
        application_id: str,
        payload: EngineeringApplicationEvaluateRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.evaluate_application(application_id, payload.speed_rad_s, role=session["role"])

    @app.post("/api/v1/engineering/applications/{application_id}/simulate-multiaxis")
    def engineering_application_simulate_multiaxis(
        application_id: str,
        payload: EngineeringApplicationMultiaxisRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.simulate_application_multiaxis(
            application_id, master_rpm=payload.master_rpm, duration_ms=payload.duration_ms,
            fault_axis=payload.fault_axis, fault=payload.fault,
            master_position_rad=payload.master_position_rad,
            disturbance_axis=payload.disturbance_axis,
            disturbance_torque_nm=payload.disturbance_torque_nm,
            coupling=payload.coupling, seed=payload.seed, role=session["role"],
        )

    @app.post("/api/v1/engineering/applications/{application_id}/simulate-core")
    def engineering_application_simulate_core(
        application_id: str,
        payload: EngineeringApplicationCoreSimulateRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.simulate_application_core(
            application_id, steps=payload.steps, dt_s=payload.dt_s, role=session["role"]
        )

    @app.post("/api/v1/engineering/applications/{application_id}/simulate")
    def engineering_application_simulate(
        application_id: str,
        payload: EngineeringApplicationSimulateRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.simulate_application(
            application_id, steps=payload.steps, dt_s=payload.dt_s,
            speed_rad_s=payload.speed_rad_s,
            motor_torque_nm=payload.motor_torque_nm, role=session["role"],
        )

    # ---- B44: sintonización ----------------------------------------------
    @app.post("/api/v1/engineering/tuning/identify")
    def engineering_tuning_identify(
        payload: EngineeringIdentifyRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.identify_model(
            payload.samples, sample_period_s=payload.sample_period_s, seed=payload.seed, role=session["role"]
        )

    @app.post("/api/v1/engineering/tuning/preview")
    def engineering_tuning_preview(
        payload: EngineeringTuningRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.preview_tuning(payload.model_dump(), actor=session["username"], role=session["role"])

    @app.get("/api/v1/engineering/tuning")
    def engineering_tuning_list(
        request: Request,
        project_id: str | None = Query(default=None),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.list_tuning(role=session["role"], project_id=project_id)

    @app.post("/api/v1/engineering/tuning", status_code=201)
    def engineering_tuning_create(
        payload: EngineeringTuningRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.create_tuning(payload.model_dump(), actor=session["username"], role=session["role"])

    @app.get("/api/v1/engineering/tuning/{tuning_id}")
    def engineering_tuning_get(
        tuning_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.get_tuning(tuning_id, role=session["role"])

    @app.put("/api/v1/engineering/tuning/{tuning_id}")
    def engineering_tuning_save(
        tuning_id: str,
        payload: EngineeringTuningSaveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.save_tuning(
            tuning_id, payload.document, expected_revision=payload.expected_revision,
            actor=session["username"], role=session["role"],
        )

    @app.post("/api/v1/engineering/tuning/{tuning_id}/status")
    def engineering_tuning_status(
        tuning_id: str,
        payload: EngineeringStatusRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.tuning_status(
            tuning_id, payload.status, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/tuning/compare")
    def engineering_tuning_compare(
        payload: EngineeringTuningCompareRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.compare_tuning(payload.left, payload.right, role=session["role"])

    @app.post("/api/v1/engineering/tuning/{tuning_id}/apply")
    def engineering_tuning_apply(
        tuning_id: str,
        payload: EngineeringTuningApplyRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.apply_tuning(
            tuning_id, authorization_id=payload.authorization_id,
            actor=session["username"], role=session["role"],
        )

    @app.post("/api/v1/engineering/tuning/{tuning_id}/rollback")
    def engineering_tuning_rollback(
        tuning_id: str,
        payload: EngineeringTuningRollbackRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.rollback_tuning(
            tuning_id, payload.previous, authorization_id=payload.authorization_id,
            actor=session["username"], role=session["role"],
        )

    # ---- B45: secuencias SFC/GRAFCET -------------------------------------
    @app.post("/api/v1/engineering/sequences/preview")
    def engineering_sequence_preview(
        payload: EngineeringSequenceRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.preview_sequence(payload.model_dump(), actor=session["username"], role=session["role"])

    @app.get("/api/v1/engineering/sequences")
    def engineering_sequence_list(
        request: Request,
        project_id: str | None = Query(default=None),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.list_sequences(role=session["role"], project_id=project_id)

    @app.post("/api/v1/engineering/sequences", status_code=201)
    def engineering_sequence_create(
        payload: EngineeringSequenceRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.create_sequence(payload.model_dump(), actor=session["username"], role=session["role"])

    @app.post("/api/v1/engineering/sequences/runtime/{run_id}/scan")
    def engineering_sequence_scan(
        run_id: str,
        payload: EngineeringSequenceScanRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.scan_sequence(run_id, payload.model_dump(), role=session["role"])

    @app.post("/api/v1/engineering/sequences/runtime/{run_id}/stop")
    def engineering_sequence_stop(
        run_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.stop_sequence(run_id, actor=session["username"], role=session["role"])

    @app.post("/api/v1/engineering/sequences/{sequence_id}/runtime/l2/start")
    def engineering_sequence_l2_start(
        sequence_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.start_sequence_l2(
            sequence_id, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/sequences/runtime/l2/{run_id}/advance")
    def engineering_sequence_l2_advance(
        run_id: str,
        payload: EngineeringSequenceL2AdvanceRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.advance_sequence_l2(
            run_id, payload.model_dump(), role=session["role"]
        )

    @app.post("/api/v1/engineering/sequences/runtime/l2/{run_id}/stop")
    def engineering_sequence_l2_stop(
        run_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.stop_sequence_l2(
            run_id, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/sequences/runtime/l2/{run_id}/abort")
    def engineering_sequence_l2_abort(
        run_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.abort_sequence_l2(
            run_id, actor=session["username"], role=session["role"]
        )

    @app.get("/api/v1/engineering/sequences/runtime/l2/status")
    def engineering_sequence_l2_status(
        request: Request,
        run_id: str = Query(...),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.sequence_l2_status(run_id, role=session["role"])

    @app.get("/api/v1/engineering/sequences/runtime/l2/{run_id}/history")
    def engineering_sequence_l2_history(
        run_id: str,
        request: Request,
        limit: int = 256,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.sequence_l2_history(
            run_id, role=session["role"], limit=max(1, min(limit, 512))
        )

    @app.get("/api/v1/engineering/sequences/executions")
    def engineering_sequence_executions(
        request: Request,
        sequence_id: str | None = Query(default=None),
        limit: int = 50,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.sequence_executions(sequence_id, role=session["role"], limit=limit)

    @app.get("/api/v1/engineering/sequences/{sequence_id}")
    def engineering_sequence_get(
        sequence_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.get_sequence(sequence_id, role=session["role"])

    @app.put("/api/v1/engineering/sequences/{sequence_id}")
    def engineering_sequence_save(
        sequence_id: str,
        payload: EngineeringSequenceSaveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.save_sequence(
            sequence_id, payload.document, expected_revision=payload.expected_revision,
            actor=session["username"], role=session["role"],
        )

    @app.post("/api/v1/engineering/sequences/{sequence_id}/status")
    def engineering_sequence_status(
        sequence_id: str,
        payload: EngineeringStatusRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.sequence_status(
            sequence_id, payload.status, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/sequences/{sequence_id}/compile")
    def engineering_sequence_compile(
        sequence_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.compile_sequence_document(
            sequence_id, role=session["role"], actor=session["username"]
        )

    @app.post("/api/v1/engineering/sequences/{sequence_id}/runtime/start")
    def engineering_sequence_start(
        sequence_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.start_sequence(
            sequence_id, actor=session["username"], role=session["role"]
        )

    # ---- B46: puesta en marcha virtual ----------------------------------
    @app.post("/api/v1/engineering/commissioning/preview")
    def engineering_commissioning_preview(
        payload: EngineeringCommissioningRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.preview_commissioning(payload.model_dump(), actor=session["username"], role=session["role"])

    @app.get("/api/v1/engineering/commissioning")
    def engineering_commissioning_list(
        request: Request,
        project_id: str | None = Query(default=None),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.list_commissioning(role=session["role"], project_id=project_id)

    @app.post("/api/v1/engineering/commissioning", status_code=201)
    def engineering_commissioning_create(
        payload: EngineeringCommissioningRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.create_commissioning(payload.model_dump(), actor=session["username"], role=session["role"])

    @app.get("/api/v1/engineering/commissioning/runs")
    def engineering_commissioning_runs(
        request: Request,
        protocol_id: str | None = Query(default=None),
        limit: int = 50,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.list_commissioning_runs(protocol_id, role=session["role"], limit=limit)

    @app.get("/api/v1/engineering/commissioning/runs/{run_id}")
    def engineering_commissioning_run_get(
        run_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.get_commissioning_run(run_id, role=session["role"])

    @app.post("/api/v1/engineering/commissioning/runs/{run_id}/report")
    def engineering_commissioning_report(
        run_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.commissioning_report(run_id, actor=session["username"], role=session["role"])

    @app.get("/api/v1/engineering/commissioning/{protocol_id}")
    def engineering_commissioning_get(
        protocol_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.get_commissioning(protocol_id, role=session["role"])

    @app.put("/api/v1/engineering/commissioning/{protocol_id}")
    def engineering_commissioning_save(
        protocol_id: str,
        payload: EngineeringCommissioningSaveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.save_commissioning(
            protocol_id, payload.document, expected_revision=payload.expected_revision,
            actor=session["username"], role=session["role"],
        )

    @app.post("/api/v1/engineering/commissioning/{protocol_id}/status")
    def engineering_commissioning_status(
        protocol_id: str,
        payload: EngineeringStatusRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.commissioning_status(
            protocol_id, payload.status, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/commissioning/{protocol_id}/run")
    def engineering_commissioning_execute(
        protocol_id: str,
        payload: EngineeringCommissioningRunRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.run_commissioning(
            protocol_id, seed=payload.seed, actor=session["username"], role=session["role"]
        )

    @app.get("/api/v1/engineering/commissioning/{protocol_id}/traceability")
    def engineering_commissioning_traceability(
        protocol_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.commissioning_traceability(protocol_id, role=session["role"])

    @app.get("/api/v1/engineering/audit")
    def engineering_audit_all(
        request: Request,
        limit: int = 100,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.audit(None, role=session["role"], limit=limit)

    @app.get("/api/v1/engineering/audit/verify")
    def engineering_audit_verify(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.verify_audit(role=session["role"])

    @app.get("/api/v1/engineering/options")
    def engineering_options(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.project_options()

    @app.get("/api/v1/engineering/projects")
    def engineering_projects(
        request: Request,
        status_filter: str | None = Query(default=None, alias="status"),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.list_projects(role=session["role"], status=status_filter)

    @app.post("/api/v1/engineering/projects", status_code=201)
    def engineering_project_create(
        payload: EngineeringProjectCreateRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.create_project(
            payload.document, actor=session["username"], role=session["role"], references=payload.references
        )

    @app.get("/api/v1/engineering/projects/{project_id}")
    def engineering_project_get(
        project_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.get_project(
            project_id, role=session["role"], subject=session["username"]
        )

    @app.put("/api/v1/engineering/projects/{project_id}")
    def engineering_project_save(
        project_id: str,
        payload: EngineeringProjectSaveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.save_project(
            project_id, payload.document, expected_revision=payload.expected_revision,
            actor=session["username"], role=session["role"], references=payload.references,
        )

    @app.get("/api/v1/engineering/projects/{project_id}/revisions")
    def engineering_project_revisions(
        project_id: str,
        request: Request,
        limit: int = 50,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.revisions(project_id, role=session["role"], limit=limit)

    @app.get("/api/v1/engineering/projects/{project_id}/revisions/{revision}")
    def engineering_project_revision(
        project_id: str,
        revision: int,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.revision(project_id, revision, role=session["role"])

    @app.get("/api/v1/engineering/projects/{project_id}/compare")
    def engineering_project_compare(
        project_id: str,
        request: Request,
        from_revision: int = Query(ge=1),
        to_revision: int = Query(ge=1),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.compare(project_id, from_revision, to_revision, role=session["role"])

    @app.post("/api/v1/engineering/projects/{project_id}/status")
    def engineering_project_status(
        project_id: str,
        payload: EngineeringStatusRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.change_status(
            project_id, payload.status, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/projects/{project_id}/branch")
    def engineering_project_branch(
        project_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.branch_project(
            project_id, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/projects/{project_id}/rollback")
    def engineering_project_rollback(
        project_id: str,
        payload: EngineeringRollbackRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.rollback(
            project_id, payload.target_revision, actor=session["username"], role=session["role"]
        )

    @app.post("/api/v1/engineering/projects/{project_id}/clone", status_code=201)
    def engineering_project_clone(
        project_id: str,
        payload: EngineeringCloneRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.clone_project(
            project_id, project_id_new=payload.project_id, code=payload.code, name=payload.name,
            actor=session["username"], role=session["role"],
        )

    @app.post("/api/v1/engineering/projects/{project_id}/archive")
    def engineering_project_archive(
        project_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.archive_project(
            project_id, actor=session["username"], role=session["role"]
        )

    @app.get("/api/v1/engineering/projects/{project_id}/audit")
    def engineering_project_audit(
        project_id: str,
        request: Request,
        limit: int = 100,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.audit(project_id, role=session["role"], limit=limit)

    @app.get("/api/v1/engineering/projects/{project_id}/traceability")
    def engineering_project_traceability(
        project_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.traceability(project_id, role=session["role"])

    @app.get("/api/v1/engineering/report-types")
    def engineering_report_types(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.engineering_report_types()

    @app.post("/api/v1/engineering/projects/{project_id}/reports/preview")
    def engineering_reports_preview(
        project_id: str,
        payload: EngineeringReportRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.engineering_report_preview(
            project_id, report_type=payload.report_type, asset_id=payload.asset_id,
            actor=session["username"], role=session["role"],
        )

    @app.post("/api/v1/engineering/projects/{project_id}/reports", status_code=201)
    def engineering_reports_generate(
        project_id: str,
        payload: EngineeringReportRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.engineering_report(
            project_id, report_type=payload.report_type, asset_id=payload.asset_id,
            actor=session["username"], role=session["role"],
        )

    @app.get("/api/v1/engineering/projects/{project_id}/reports")
    def engineering_reports_list(
        project_id: str,
        request: Request,
        report_type: str | None = None,
        limit: int = 50,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).engineering.engineering_reports_list(
            project_id, role=session["role"], report_type=report_type, limit=max(1, min(limit, 200))
        )

    @app.get("/api/v1/engineering/projects/{project_id}/reports/{report_id}")
    def engineering_reports_get(
        project_id: str,
        report_id: str,
        request: Request,
        revision: int = 1,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.engineering_report_get(
            project_id, report_id, revision=revision, role=session["role"]
        )

    @app.get("/api/v1/engineering/projects/{project_id}/reports/{report_id}/export")
    def engineering_reports_export(
        project_id: str,
        report_id: str,
        request: Request,
        format: Literal["csv", "pdf"] = "pdf",
        revision: int = 1,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> Response:
        data, media, filename, manifest = current_service(request).engineering.engineering_report_export_stored(
            project_id, report_id, format, revision=revision,
            actor=session["username"], role=session["role"],
        )
        return Response(
            content=data, media_type=media,
            headers={
                "Content-Disposition": f'attachment; filename="{filename}"',
                "X-Report-Id": manifest["report_id"],
                "X-Content-Hash": manifest["content_hash"],
            },
        )

    @app.post("/api/v1/engineering/projects/{project_id}/report")
    def engineering_project_report(
        project_id: str,
        request: Request,
        payload: EngineeringReportRequest | None = None,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.engineering_report(
            project_id, actor=session["username"], role=session["role"],
            report_type=(payload.report_type if payload else "consolidated"),
            asset_id=(payload.asset_id if payload else None),
        )

    @app.get("/api/v1/engineering/projects/{project_id}/report/export")
    def engineering_project_report_export(
        project_id: str,
        request: Request,
        format: Literal["csv", "pdf"] = "pdf",
        report_type: str = "consolidated",
        asset_id: str | None = None,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> Response:
        data, media, filename, manifest = current_service(request).engineering.engineering_report_export(
            project_id, format, actor=session["username"], role=session["role"],
            report_type=report_type, asset_id=asset_id,
        )
        return Response(
            content=data, media_type=media,
            headers={
                "Content-Disposition": f'attachment; filename="{filename}"',
                "X-Report-Id": manifest["report_id"],
                "X-Content-Hash": manifest["content_hash"],
            },
        )

    @app.post("/api/v1/engineering/projects/{project_id}/documents")
    def engineering_project_document(
        project_id: str,
        payload: EngineeringDocumentRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.add_document(
            project_id, payload.document, actor=session["username"], role=session["role"]
        )

    @app.get("/api/v1/engineering/projects/{project_id}/documents/{document_id}")
    def engineering_project_document_get(
        project_id: str,
        document_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.get_document(
            project_id, document_id, role=session["role"], subject=session["username"]
        )

    @app.put("/api/v1/engineering/projects/{project_id}/permissions")
    def engineering_project_permissions(
        project_id: str,
        payload: EngineeringPermissionRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.set_permissions(
            project_id, payload.permissions, actor=session["username"], role=session["role"]
        )

    @app.get("/api/v1/engineering/projects/{project_id}/export")
    def engineering_project_export(
        project_id: str,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).engineering.export_bundle(
            project_id, role=session["role"], subject=session["username"]
        )

    @app.post("/api/v1/engineering/projects/import", status_code=201)
    def engineering_project_import(
        payload: EngineeringImportRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        import base64
        try:
            data = base64.b64decode(payload.bundle_base64, validate=True)
        except Exception as error:
            raise HTTPException(status_code=422, detail={"code": "PROJECT_BUNDLE_INVALID", "message": "Base64 inválido"}) from error
        return current_service(request).engineering.import_bundle(
            data, actor=session["username"], role=session["role"]
        )

    # ---- B40.1: históricos ------------------------------------------------
    def _bounds(
        start: str | None,
        end: str | None,
        start_ns: int | None,
        end_ns: int | None,
    ) -> tuple[str | None, str | None, int | None, int | None]:
        if (start_ns is not None and start_ns < 0) or (end_ns is not None and end_ns < 0):
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": "HISTORY_RANGE_INVALID", "message": "nanoseconds must be non-negative"},
            )
        if start_ns is not None or end_ns is not None:
            if start_ns is not None and end_ns is not None and end_ns < start_ns:
                raise HTTPException(
                    status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                    detail={"code": "HISTORY_RANGE_INVALID", "message": "end_ns must not precede start_ns"},
                )
            return None, None, start_ns, end_ns
        if start is None and end is None:
            return None, None, None, None
        from datetime import datetime

        def parse(value: str | None) -> str | None:
            if value is None:
                return None
            try:
                parsed = datetime.fromisoformat(value.replace("Z", "+00:00"))
            except ValueError as error:
                raise HTTPException(
                    status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                    detail={"code": "HISTORY_INSTANT_INVALID", "message": "invalid instant"},
                ) from error
            if parsed.tzinfo is None:
                raise HTTPException(
                    status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                    detail={"code": "HISTORY_INSTANT_INVALID", "message": "offset required"},
                )
            return parsed.isoformat()

        start_wall = parse(start)
        end_wall = parse(end)
        if start_wall is not None and end_wall is not None:
            if datetime.fromisoformat(end_wall) <= datetime.fromisoformat(start_wall):
                raise HTTPException(
                    status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                    detail={"code": "HISTORY_RANGE_INVALID", "message": "end must be after start"},
                )
        return start_wall, end_wall, None, None

    @app.get("/api/v1/history/status")
    def history_status(
        request: Request,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        return current_service(request).history_status()

    @app.get("/api/v1/history/sessions")
    def history_sessions(
        request: Request,
        limit: int = Query(50, ge=1, le=5000),
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> list[dict[str, Any]]:
        return current_service(request).history_sessions(limit)

    @app.get("/api/v1/history/samples")
    def history_samples(
        request: Request,
        installation_id: str | None = None,
        asset_id: list[str] | None = Query(None),
        axis_id: list[str] | None = Query(None),
        magnitude: list[str] | None = Query(None),
        session_id: str | None = None,
        start: str | None = None,
        end: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        status_filter: list[str] | None = Query(None, alias="status"),
        limit: int = Query(500, ge=1, le=5000),
        cursor: str | None = None,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        start_wall, end_wall, start_value, end_value = _bounds(start, end, start_ns, end_ns)
        return current_service(request).history_samples(
            installation_id=installation_id,
            asset_ids=asset_id,
            axis_ids=axis_id,
            magnitudes=magnitude,
            session_id=session_id,
            start_ns=start_value,
            end_ns=end_value,
            start_wall=start_wall,
            end_wall=end_wall,
            statuses=status_filter,
            limit=limit,
            cursor=cursor,
        )

    @app.get("/api/v1/history/states")
    def history_states(
        request: Request,
        installation_id: str | None = None,
        asset_id: list[str] | None = Query(None),
        axis_id: list[str] | None = Query(None),
        session_id: str | None = None,
        start: str | None = None,
        end: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        limit: int = Query(500, ge=1, le=5000),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        start_wall, end_wall, start_value, end_value = _bounds(start, end, start_ns, end_ns)
        return current_service(request).history_states(
            installation_id=installation_id,
            asset_ids=asset_id,
            axis_ids=axis_id,
            session_id=session_id,
            start_ns=start_value,
            end_ns=end_value,
            start_wall=start_wall,
            end_wall=end_wall,
            limit=limit,
        )

    @app.get("/api/v1/history/events")
    def history_events(
        request: Request,
        installation_id: str | None = None,
        asset_id: list[str] | None = Query(None),
        session_id: str | None = None,
        start: str | None = None,
        end: str | None = None,
        start_ns: int | None = None,
        end_ns: int | None = None,
        event_type: str | None = None,
        severity: str | None = None,
        limit: int = Query(500, ge=1, le=5000),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        start_wall, end_wall, start_value, end_value = _bounds(start, end, start_ns, end_ns)
        return current_service(request).history_events(
            installation_id=installation_id,
            asset_ids=asset_id,
            session_id=session_id,
            start_ns=start_value,
            end_ns=end_value,
            start_wall=start_wall,
            end_wall=end_wall,
            event_type=event_type,
            severity=severity,
            limit=limit,
        )

    @app.get("/api/v1/history/coverage")
    def history_coverage(
        request: Request,
        start_ns: int,
        end_ns: int,
        installation_id: str | None = None,
        asset_id: list[str] | None = Query(None),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        return current_service(request).history_coverage(
            installation_id=installation_id,
            asset_ids=asset_id,
            start_ns=start_ns,
            end_ns=end_ns,
        )

    @app.get("/api/v1/history/retention")
    def history_retention(
        request: Request,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        return current_service(request).history_retention()

    @app.post("/api/v1/history/archive")
    def history_archive(
        payload: HistoryArchiveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        if payload.before_ns < 0:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": "HISTORY_ARCHIVE_RANGE", "message": "before_ns must be non-negative"},
            )
        return current_service(request).history_archive(
            before_ns=payload.before_ns,
            actor=session["username"],
            reason=payload.reason,
        )

    # ---- B40.2: informes --------------------------------------------------
    @app.get("/api/v1/reports/catalog")
    def reports_catalog(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).report_catalog()

    @app.get("/api/v1/reports/templates")
    def reports_templates(
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> list[dict[str, Any]]:
        return current_service(request).report_templates()

    @app.post("/api/v1/reports/preview")
    def reports_preview(
        payload: ReportPreviewRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> dict[str, Any]:
        try:
            return current_service(request).report_preview(payload.model_dump(), session["username"])
        except ReportValidationError as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": error.code, "message": str(error), "path": error.path},
            ) from error

    @app.post("/api/v1/reports/export")
    def reports_export(
        payload: ReportExportRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> Response:
        body = payload.model_dump()
        fmt = body.pop("format")
        try:
            data, media, filename, manifest = current_service(request).report_export(
                body, fmt, session["username"]
            )
        except ReportValidationError as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": error.code, "message": str(error), "path": error.path},
            ) from error
        except Exception as error:
            raise HTTPException(
                status_code=status.HTTP_503_SERVICE_UNAVAILABLE,
                detail={"code": "REPORT_EXPORT_UNAVAILABLE", "message": "export unavailable"},
            ) from error
        return Response(
            content=data,
            media_type=media,
            headers={
                "Content-Disposition": f'attachment; filename="{filename}"',
                "X-Report-Id": manifest["report_id"],
                "X-Content-Hash": manifest["content_hash"],
                "X-Export-Id": manifest["export_id"],
            },
        )

    @app.get("/api/v1/history/export.csv")
    def history_export_csv(
        request: Request,
        installation_id: str | None = None,
        asset_id: list[str] | None = Query(None),
        magnitude: list[str] | None = Query(None),
        start: str | None = None,
        end: str | None = None,
        timezone: str = "UTC",
        limit: int = Query(100000, ge=1, le=100000),
        session: dict[str, Any] = Depends(require_role("operator")),
    ) -> Response:
        from zoneinfo import ZoneInfo, ZoneInfoNotFoundError

        start_wall, end_wall, _, _ = _bounds(start, end, None, None)
        try:
            ZoneInfo(timezone)
        except (ZoneInfoNotFoundError, ValueError) as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": "HISTORY_TIMEZONE_INVALID", "message": "invalid timezone"},
            ) from error
        try:
            data = current_service(request).history_samples_csv(
                installation_id=installation_id,
                asset_ids=asset_id,
                magnitudes=magnitude,
                start=start_wall,
                end=end_wall,
                timezone_name=timezone,
                limit=limit,
            )
        except ValueError as error:
            raise HTTPException(
                status_code=status.HTTP_413_REQUEST_ENTITY_TOO_LARGE,
                detail={"code": "EXPORT_TRUNCATED", "message": str(error)},
            ) from error
        return Response(
            content=data,
            media_type="text/csv; charset=utf-8",
            headers={"Content-Disposition": 'attachment; filename="controlcore-muestras.csv"'},
        )

    @app.post("/api/v1/reports/archive")
    def reports_archive(
        payload: ReportArchiveRequest,
        request: Request,
        session: dict[str, Any] = Depends(require_role("admin")),
    ) -> dict[str, Any]:
        try:
            validate_report(payload.document)
        except ReportValidationError as error:
            raise HTTPException(
                status_code=status.HTTP_422_UNPROCESSABLE_ENTITY,
                detail={"code": error.code, "message": str(error), "path": error.path},
            ) from error
        return current_service(request).report_archive(
            payload.document, session["username"], payload.reason
        )

    @app.get("/api/v1/reports/archive")
    def reports_archive_list(
        request: Request,
        installation_id: str | None = None,
        limit: int = Query(50, ge=1, le=5000),
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> list[dict[str, Any]]:
        return current_service(request).report_list(installation_id, limit)

    @app.get("/api/v1/reports/archive/{report_id}")
    def reports_archive_get(
        report_id: str,
        request: Request,
        revision: int = 1,
        session: dict[str, Any] = Depends(require_role("technician")),
    ) -> dict[str, Any]:
        record = current_service(request).report_get(report_id, revision)
        if record is None:
            raise HTTPException(
                status_code=status.HTTP_404_NOT_FOUND,
                detail={"code": "REPORT_NOT_FOUND", "message": report_id},
            )
        return record

    telemetry_frame = ""
    telemetry_sampled_at = float("-inf")
    telemetry_service = None
    telemetry_interval = 0.1

    @app.websocket("/ws/v1/telemetry")
    async def telemetry_socket(websocket: WebSocket) -> None:
        nonlocal telemetry_frame, telemetry_sampled_at, telemetry_service
        token, subprotocol = _websocket_credentials(websocket)
        try:
            session_store.resolve(token)
        except PermissionError:
            await websocket.close(code=4401)
            return
        await websocket.accept(subprotocol=subprotocol)
        try:
            while True:
                service = websocket.app.state.service
                now = time.monotonic()
                # No await between sampling and publication on this event loop.
                if service is not telemetry_service or now - telemetry_sampled_at >= telemetry_interval:
                    telemetry_frame = json.dumps(
                        service.state(), ensure_ascii=False, allow_nan=False, separators=(",", ":"),
                    )
                    telemetry_sampled_at = now
                    telemetry_service = service
                await websocket.send_text(telemetry_frame)
                await asyncio.sleep(telemetry_interval)
        except (WebSocketDisconnect, RuntimeError):
            return

    @app.websocket("/ws/v1/events")
    async def events_socket(websocket: WebSocket) -> None:
        token, subprotocol = _websocket_credentials(websocket)
        try:
            session_store.resolve(token)
        except PermissionError:
            await websocket.close(code=4401)
            return
        await websocket.accept(subprotocol=subprotocol)
        last_id = 0
        try:
            while True:
                service_instance = websocket.app.state.service
                new_events = [
                    event
                    for event in service_instance.events(500)
                    if event["id"] > last_id
                ]
                if new_events:
                    last_id = new_events[-1]["id"]
                    await websocket.send_json(new_events)
                await asyncio.sleep(0.25)
        except (WebSocketDisconnect, RuntimeError):
            return

    dist = Path(__file__).resolve().parent.parent / "ui" / "dist"
    if dist.is_dir():
        app.mount("/", StaticFiles(directory=str(dist), html=True), name="ui")

    return app


app = create_app()
