#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
TMP=$(mktemp -d "${TMPDIR:-/tmp}/controlcore-pg.XXXXXX")
PORT=${CONTROLCORE_PG_PORT:-$((55000 + ($$ % 4000)))}
SOCK="$TMP/socket"
DATA="$TMP/data"
mkdir -p "$SOCK"

cleanup() {
    pg_ctl -D "$DATA" -m immediate stop >/dev/null 2>&1 || true
    rm -rf "$TMP"
}
trap cleanup EXIT INT TERM

initdb -D "$DATA" -A trust -U postgres --no-locale >"$TMP/initdb.log" 2>&1
pg_ctl -D "$DATA" -o "-p $PORT -k $SOCK" -l "$TMP/postgres.log" -w start
createdb -h "$SOCK" -p "$PORT" -U postgres controlcore_test
URI="postgresql://postgres@/controlcore_test?host=$SOCK&port=$PORT"
CONTROLCORE_PG_URI="$URI" "$ROOT/build/test_postgres"
