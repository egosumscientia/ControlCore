#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
PYTHON=${PYTHON:-python3}
LAB_URL=${CONTROLCORE_LAB_URL:-http://127.0.0.1:8000}

cd "$ROOT"

echo "== B21: validación integral virtual =="
echo "-- comprobando laboratorio"
"$PYTHON" - <<PY
import httpx, sys
response = httpx.get("${LAB_URL}/api/v1/health", timeout=5)
response.raise_for_status()
health = response.json()
if health.get("api") != "online" or health.get("control") != "online":
    print("laboratorio no operativo", health, file=sys.stderr)
    sys.exit(1)
print("laboratorio operativo:", health.get("postgres"), health.get("status"))
PY

echo "-- extensión pybind11"
PYTHON="$PYTHON" ./api/build_extension.sh

echo "-- UI build"
(cd ui && npm run build)

echo "-- C++ B6-B19 y PostgreSQL B18"
make test

echo "-- API B20/B21"
CONTROLCORE_API_AUTOSTEP=0 PYTHONPATH=api "$PYTHON" -m pytest -q \
    api/tests/test_api.py api/tests/test_b21.py

echo "-- PostgreSQL API/auth"
PYTHON="$PYTHON" ./api/run_postgres_test.sh

echo "-- UI Vitest"
(cd ui && npm test)

echo "-- Playwright"
(cd ui && npx playwright test)

echo "-- autonomía y recuperación PostgreSQL"
"$PYTHON" validation/postgres_autonomy_check.py

echo "-- matriz de cumplimiento"
"$PYTHON" validation/check_compliance.py

echo "== B21 FINAL REGRESSION PASSED =="
