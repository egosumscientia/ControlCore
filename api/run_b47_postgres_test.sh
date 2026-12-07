#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
PYTHON=${PYTHON:-python3}
TMP=$(mktemp -d "${TMPDIR:-/tmp}/controlcore-b47-pg.XXXXXX")
PORT=${CONTROLCORE_PG_PORT:-$((62000 + ($$ % 3000)))}
SOCK="$TMP/socket"
DATA="$TMP/data"
mkdir -p "$SOCK"

cleanup() {
    pg_ctl -D "$DATA" -m immediate stop >/dev/null 2>&1 || true
    rm -rf "$TMP"
}
trap cleanup EXIT INT TERM

initdb -D "$DATA" -A trust -U postgres --encoding=UTF8 --locale=C >"$TMP/initdb.log" 2>&1
pg_ctl -D "$DATA" -o "-p $PORT -k $SOCK" -l "$TMP/postgres.log" -w start
createdb -h "$SOCK" -p "$PORT" -U postgres controlcore_b47
URI="postgresql://postgres@/controlcore_b47?host=$SOCK&port=$PORT"

cd "$ROOT"
CONTROLCORE_PG_URI="$URI" CONTROLCORE_API_AUTOSTEP=0 PYTHONPATH="$ROOT/api" \
    "$PYTHON" -m pytest -q api/tests/test_b47_persistence.py api/tests/test_portfolio_postgres.py
