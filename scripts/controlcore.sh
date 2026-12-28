#!/bin/sh
# ControlCore local lifecycle for macOS ARM64.
# Usage: scripts/controlcore.sh start|restart|status|stop
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
STATE_DIR=${CONTROLCORE_STATE_DIR:-"$ROOT/.controlcore"}
case "$STATE_DIR" in
    /*) ;;
    *) STATE_DIR="$ROOT/$STATE_DIR" ;;
esac
RUN_DIR="$STATE_DIR/run"
LOG_DIR="$STATE_DIR/logs"
LOCK_DIR="$STATE_DIR/lock"
STATE_FILE="$RUN_DIR/state"
PG_URI_FILE="$RUN_DIR/pg_uri"
LOG_FILE="$LOG_DIR/controlcore.log"
ENV_FILE=${CONTROLCORE_ENV_FILE:-"$STATE_DIR/controlcore.env"}
case "$ENV_FILE" in
    /*) ;;
    *) ENV_FILE="$ROOT/$ENV_FILE" ;;
esac
PYTHON_BIN=${CONTROLCORE_PYTHON:-"$ROOT/.venv/bin/python"}
HOST=${CONTROLCORE_HOST:-127.0.0.1}
PORT=${CONTROLCORE_PORT:-8000}
START_TIMEOUT=${CONTROLCORE_START_TIMEOUT:-30}
STOP_TIMEOUT=${CONTROLCORE_STOP_TIMEOUT:-15}

umask 077

die() {
    printf 'ControlCore: %s\n' "$*" >&2
    exit 1
}

info() {
    printf 'ControlCore: %s\n' "$*"
}

load_env_file() {
    if [ -f "$ENV_FILE" ]; then
        set -a
        # The file is local, ignored by Git and owned by the operator.
        . "$ENV_FILE"
        set +a
        HOST=${CONTROLCORE_HOST:-$HOST}
        PORT=${CONTROLCORE_PORT:-$PORT}
        PYTHON_BIN=${CONTROLCORE_PYTHON:-$PYTHON_BIN}
        START_TIMEOUT=${CONTROLCORE_START_TIMEOUT:-$START_TIMEOUT}
        STOP_TIMEOUT=${CONTROLCORE_STOP_TIMEOUT:-$STOP_TIMEOUT}
    fi
}

resolve_python() {
    case "$PYTHON_BIN" in
        /*) ;;
        *) PYTHON_BIN="$ROOT/$PYTHON_BIN" ;;
    esac
}

load_pg_uri() {
    if [ -z "${CONTROLCORE_PG_URI:-}" ] && [ -f "$PG_URI_FILE" ]; then
        CONTROLCORE_PG_URI=$(sed -n '1p' "$PG_URI_FILE")
        export CONTROLCORE_PG_URI
    fi
}

save_pg_uri() {
    if [ -n "${CONTROLCORE_PG_URI:-}" ]; then
        ensure_dirs
        printf '%s\n' "$CONTROLCORE_PG_URI" > "$PG_URI_FILE"
        chmod 600 "$PG_URI_FILE"
    fi
}

validate_host() {
    case "$HOST" in
        127.0.0.1|localhost|::1) ;;
        *) die "host no permitido: use 127.0.0.1, localhost o ::1" ;;
    esac
}

validate_port() {
    case "$PORT" in
        ''|*[!0-9]*) die "puerto inválido: $PORT" ;;
    esac
    if [ "$PORT" -lt 1 ] || [ "$PORT" -gt 65535 ]; then
        die "puerto fuera de rango: $PORT"
    fi
}

url_host() {
    case "$HOST" in
        *:*) printf '[%s]' "$HOST" ;;
        *) printf '%s' "$HOST" ;;
    esac
}

base_url() {
    printf 'http://%s:%s' "$(url_host)" "$PORT"
}

ensure_dirs() {
    mkdir -p "$RUN_DIR" "$LOG_DIR"
    chmod 700 "$STATE_DIR" "$RUN_DIR" "$LOG_DIR" 2>/dev/null || true
}

acquire_lock() {
    ensure_dirs
    if mkdir "$LOCK_DIR" 2>/dev/null; then
        printf '%s\n' "$$" > "$LOCK_DIR/shell.pid"
        trap 'release_lock' EXIT
        trap 'exit 130' INT
        trap 'exit 143' TERM
        return 0
    fi
    other=$(sed -n '1p' "$LOCK_DIR/shell.pid" 2>/dev/null || true)
    if [ -n "$other" ] && kill -0 "$other" 2>/dev/null; then
        die "hay otra operación de ControlCore en curso (PID $other)"
    fi
    rm -rf "$LOCK_DIR"
    mkdir "$LOCK_DIR" 2>/dev/null || die "no se pudo adquirir el bloqueo"
    printf '%s\n' "$$" > "$LOCK_DIR/shell.pid"
    trap 'release_lock' EXIT
    trap 'exit 130' INT
    trap 'exit 143' TERM
}

release_lock() {
    if [ -d "$LOCK_DIR" ] && [ "$(sed -n '1p' "$LOCK_DIR/shell.pid" 2>/dev/null || true)" = "$$" ]; then
        rm -rf "$LOCK_DIR"
    fi
}

state_value() {
    [ -f "$STATE_FILE" ] || return 1
    sed -n "s/^$1=//p" "$STATE_FILE" | sed -n '1p'
}

write_state() {
    pid=$1
    ensure_dirs
    {
        printf 'pid=%s\n' "$pid"
        printf 'host=%s\n' "$HOST"
        printf 'port=%s\n' "$PORT"
        printf 'started=%s\n' "$(date -u '+%Y-%m-%dT%H:%M:%SZ')"
        printf 'root=%s\n' "$ROOT"
    } > "$STATE_FILE"
    chmod 600 "$STATE_FILE"
}

clear_state() {
    rm -f "$STATE_FILE"
}

state_pid() {
    state_value pid 2>/dev/null || true
}

state_host() {
    state_value host 2>/dev/null || true
}

state_port() {
    state_value port 2>/dev/null || true
}

apply_state_network() {
    saved_host=$(state_host)
    saved_port=$(state_port)
    if [ -n "${saved_host:-}" ]; then HOST=$saved_host; fi
    if [ -n "${saved_port:-}" ]; then PORT=$saved_port; fi
}

process_command() {
    ps -p "$1" -o command= 2>/dev/null || true
}

process_cwd() {
    lsof -a -p "$1" -d cwd -Fn 2>/dev/null | sed -n 's/^n//p' | sed -n '1p' || true
}

owns_process() {
    pid=$1
    [ -n "$pid" ] || return 1
    kill -0 "$pid" 2>/dev/null || return 1
    cmd=$(process_command "$pid")
    cwd=$(process_cwd "$pid")
    case "$cmd" in
        *uvicorn*|*main:app*) ;;
        *) return 1 ;;
    esac
    if [ "$cwd" = "$ROOT" ]; then return 0; fi
    case "$cmd" in
        *"$ROOT"*) return 0 ;;
        *) return 1 ;;
    esac
}

port_listener_pids() {
    lsof -nP -iTCP:"$PORT" -sTCP:LISTEN -t 2>/dev/null | sort -u || true
}

port_has_listener() {
    [ -n "$(port_listener_pids)" ]
}

health_code() {
    curl -s -o /dev/null -w '%{http_code}' --max-time 2 "$(base_url)/api/v1/health" 2>/dev/null || true
}

health_summary() {
    body=$(curl -fsS --max-time 2 "$(base_url)/api/v1/health" 2>/dev/null) || return 1
    printf '%s' "$body" | "$PYTHON_BIN" -c '
import json, sys
try:
    data = json.load(sys.stdin)
except Exception:
    sys.exit(1)
print("%s|%s" % (data.get("status", "desconocido"), data.get("postgres", "desconocido")))
'
}

postgres_state() {
    if [ -z "${CONTROLCORE_PG_URI:-}" ]; then
        printf 'no_configurado'
        return 0
    fi
    "$PYTHON_BIN" - <<'PY' 2>/dev/null || printf 'no_disponible'
import os
import sys
try:
    import psycopg
    with psycopg.connect(os.environ["CONTROLCORE_PG_URI"], connect_timeout=2) as connection:
        with connection.cursor() as cursor:
            cursor.execute("SELECT 1")
            cursor.fetchone()
    print("online")
except Exception:
    print("no_disponible")
PY
}

check_dependencies() {
    case "$START_TIMEOUT" in ''|*[!0-9]*) die "CONTROLCORE_START_TIMEOUT debe ser un entero";; esac
    case "$STOP_TIMEOUT" in ''|*[!0-9]*) die "CONTROLCORE_STOP_TIMEOUT debe ser un entero";; esac
    [ -x "$PYTHON_BIN" ] || die "Python no encontrado en $PYTHON_BIN. Cree .venv o defina CONTROLCORE_PYTHON."
    "$PYTHON_BIN" -c 'import sys; raise SystemExit(0 if sys.version_info >= (3, 15) else 1)' \
        || die "se requiere Python 3.15 o superior"
    PYTHONPATH="$ROOT/api" "$PYTHON_BIN" -c 'import fastapi, uvicorn, psycopg, reportlab, controlcore_core' \
        || die "faltan dependencias. Ejecute: .venv/bin/pip install -r api/requirements.txt && make b20-extension"
    ls "$ROOT"/api/controlcore_core*.so >/dev/null 2>&1 || die "extensión pybind11 ausente. Ejecute: make b20-extension"
    PYTHONPATH="$ROOT/api" "$PYTHON_BIN" -c 'from extension_build import verify_extension; verify_extension()' \
        || die "extensión pybind11 desactualizada respecto a las fuentes. Ejecute: make b20-extension"
    [ -f "$ROOT/ui/dist/index.html" ] || die "frontend compilado ausente. Ejecute: (cd ui && npm run build)"
    for tool in curl lsof ps; do
        command -v "$tool" >/dev/null 2>&1 || die "herramienta requerida no encontrada: $tool"
    done
    if [ -n "${CONTROLCORE_PG_URI:-}" ]; then
        pg_state=$(postgres_state)
        if [ "$pg_state" = "online" ]; then
            info "PostgreSQL: online"
        else
            info "PostgreSQL: no disponible; la API arrancará en modo degradado"
        fi
    else
        info "PostgreSQL: no configurado; la API arrancará en modo degradado"
    fi
}

print_status_line() {
    pid=$1
    pid_state=$2
    http_state=$3
    pg_state=$4
    info "estado: $pid_state"
    info "PID: $pid"
    info "URL: $(base_url)/"
    info "HTTP: $http_state"
    info "PostgreSQL: $pg_state"
    info "log: $LOG_FILE"
}

do_start() {
    ensure_dirs
    validate_host
    validate_port

    existing=$(state_pid)
    if [ -n "${existing:-}" ] && kill -0 "$existing" 2>/dev/null; then
        if owns_process "$existing"; then
            apply_state_network
            code=$(health_code)
            if [ "$code" = "200" ]; then
                summary=$(health_summary || true)
                pg_state=${summary#*|}
                pg_state=${pg_state:-desconocido}
                info "ya está en ejecución (PID $existing, $(base_url)/, PostgreSQL ${pg_state:-desconocido})"
                return 0
            fi
            die "ya existe una instancia (PID $existing) pero no responde. Use make status o make restart."
        fi
        info "PID $existing no pertenece a ControlCore; se descarta el estado obsoleto"
        clear_state
    elif [ -n "${existing:-}" ]; then
        info "PID $existing obsoleto; se descarta el estado"
        clear_state
    fi

    check_dependencies
    save_pg_uri

    if port_has_listener; then
        listeners=$(port_listener_pids | tr '\n' ' ')
        die "puerto $PORT ocupado por otro proceso (PID: ${listeners:-desconocido}); no se detiene"
    fi

    cd "$ROOT"
    printf '\n[%s] start host=%s port=%s\n' "$(date -u '+%Y-%m-%dT%H:%M:%SZ')" "$HOST" "$PORT" >> "$LOG_FILE"
    PYTHONPATH="$ROOT/api" CONTROLCORE_PG_URI="${CONTROLCORE_PG_URI:-}" \
        nohup "$PYTHON_BIN" -m uvicorn main:app --host "$HOST" --port "$PORT" \
        >> "$LOG_FILE" 2>&1 &
    server_pid=$!
    write_state "$server_pid"

    deadline=$(( $(date +%s) + START_TIMEOUT ))
    while [ "$(date +%s)" -lt "$deadline" ]; do
        if ! kill -0 "$server_pid" 2>/dev/null; then
            clear_state
            printf '%s\n' "ControlCore: el proceso terminó durante el arranque" >&2
            tail -n 20 "$LOG_FILE" >&2 || true
            exit 1
        fi
        code=$(health_code)
        if [ "$code" = "200" ]; then
            summary=$(health_summary || true)
            pg_state=${summary#*|}
            pg_state=${pg_state:-desconocido}
            info "iniciado (PID $server_pid, $(base_url)/, PostgreSQL ${pg_state:-desconocido})"
            info "log: $LOG_FILE"
            return 0
        fi
        sleep 0.5
    done

    info "timeout de arranque; se detiene la instancia propia"
    do_stop_locked || true
    printf '%s\n' "ControlCore: no respondió en ${START_TIMEOUT}s" >&2
    tail -n 20 "$LOG_FILE" >&2 || true
    exit 1
}

do_stop_locked() {
    pid=$(state_pid)
    if [ -z "${pid:-}" ]; then
        info "detenido"
        return 0
    fi
    if ! kill -0 "$pid" 2>/dev/null; then
        clear_state
        info "detenido (PID $pid obsoleto; estado eliminado)"
        return 0
    fi
    if ! owns_process "$pid"; then
        clear_state
        info "no se detiene el PID $pid: no pertenece a ControlCore; estado eliminado"
        return 0
    fi
    info "deteniendo PID ${pid}…"
    kill -TERM "$pid" 2>/dev/null || true
    deadline=$(( $(date +%s) + STOP_TIMEOUT ))
    while [ "$(date +%s)" -lt "$deadline" ]; do
        if ! kill -0 "$pid" 2>/dev/null; then
            clear_state
            info "detenido"
            return 0
        fi
        sleep 0.2
    done
    if owns_process "$pid"; then
        info "no terminó en ${STOP_TIMEOUT}s; se envía SIGKILL al PID propio $pid"
        kill -KILL "$pid" 2>/dev/null || true
    fi
    clear_state
    info "detenido"
}

do_status() {
    if [ ! -f "$STATE_FILE" ]; then
        info "estado: detenido"
        info "URL: $(base_url)/"
        info "PID: —"
        info "HTTP: —"
        info "PostgreSQL: $(postgres_state)"
        if port_has_listener; then
            listeners=$(port_listener_pids | tr '\n' ' ')
            info "puerto: ocupado por PID ${listeners% } (no gestionado)"
        else
            info "puerto: libre"
        fi
        return 0
    fi
    apply_state_network
    pid=$(state_pid)
    if [ -z "${pid:-}" ] || ! kill -0 "$pid" 2>/dev/null; then
        print_status_line "${pid:-—}" "detenido (PID obsoleto)" "—" "$(postgres_state)"
        return 0
    fi
    if ! owns_process "$pid"; then
        print_status_line "$pid" "no saludable (PID ajeno)" "—" "$(postgres_state)"
        return 0
    fi
    code=$(health_code)
    if [ "$code" = "200" ]; then
        summary=$(health_summary || true)
        status=${summary%%|*}
        pg_state=${summary#*|}
        status=${status:-desconocido}
        pg_state=${pg_state:-desconocido}
        if [ "$status" = "ok" ] && [ "$pg_state" = "online" ]; then
            label="operativo"
        else
            label="degradado"
        fi
        print_status_line "$pid" "$label" "200" "$pg_state"
    else
        print_status_line "$pid" "no saludable" "${code:-sin respuesta}" "$(postgres_state)"
    fi
}

do_restart() {
    saved_host=$(state_host)
    saved_port=$(state_port)
    do_stop_locked || true
    if [ -n "${saved_host:-}" ]; then HOST=$saved_host; fi
    if [ -n "${saved_port:-}" ]; then PORT=$saved_port; fi
    do_start
}

command=${1:-}
load_env_file
resolve_python
load_pg_uri
case "$command" in
    start)
        acquire_lock
        do_start
        ;;
    restart)
        acquire_lock
        do_restart
        ;;
    status)
        do_status
        ;;
    stop)
        acquire_lock
        do_stop_locked
        ;;
    *)
        printf 'Uso: %s start|restart|status|stop\n' "$0" >&2
        exit 2
        ;;
esac
