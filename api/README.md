# ControlCore B20 — API y interfaz local

**Estado:** Implementado y probado en simulación. Sin validación física ni industrial.

La API FastAPI (L3) y la interfaz React/TypeScript (L4) operan sobre un runtime
pybind11 que compone B13–B19. La API no implementa control, protección,
configuración, diagnóstico ni comunicaciones: los delega en el núcleo. El núcleo
no accede a PostgreSQL ni a la red.

## Requisitos

- Python 3.15 con las dependencias de `api/requirements.txt`; ReportLab 4.4.4 y Pillow 13.0.0 para PDF.
- Node.js 26 y `ui/package.json`.
- PostgreSQL 18.7 (`pg_config`) para persistencia central.

## Construcción y ejecución

```sh
python3 -m venv /tmp/controlcore-b20
. /tmp/controlcore-b20/bin/activate
pip install -r api/requirements.txt
PYTHON=python3 api/build_extension.sh
(cd ui && npm install && npm run build)
CONTROLCORE_PG_URI='postgresql://...' PYTHONPATH=api \
  python -m uvicorn main:app --host 127.0.0.1 --port 8000
```

La interfaz compilada se sirve en `http://127.0.0.1:8000/`; la API en
`http://127.0.0.1:8000/api/v1`. Sin PostgreSQL la API arranca degradada y B17
bloquea cambios de configuración; el control continúa.

En macOS ARM64, el ciclo de vida local se gestiona desde la raíz del repositorio:

```sh
make start
make status
make restart
make stop
```

`scripts/controlcore.sh` usa `.venv/bin/python`, verifica la extensión pybind11 y
`ui/dist`, escribe PID y logs en `.controlcore/` (excluido de Git) y solo detiene
la instancia propia. No instala dependencias, no recompila, no usa `sudo` y no
detiene PostgreSQL. Consulte la sección «Ciclo de vida local» del README raíz.

Variables:

- `CONTROLCORE_PG_URI`: URI de PostgreSQL. Sin ella, modo degradado.
- `CONTROLCORE_ADMIN_PASSWORD`, `CONTROLCORE_TECHNICIAN_PASSWORD`,
  `CONTROLCORE_OPERATOR_PASSWORD`: contraseñas locales (mínimo 8 caracteres).
  `CONTROLCORE_ADMIN_PASSWORD` es obligatoria en el primer arranque si la base
  no contiene usuarios; sin ella la API no inicia. Las cuentas de técnico y
  operador solo se crean si se define su variable.
- `CONTROLCORE_MAX_BODY_BYTES`: límite del cuerpo de solicitud (80 000 000 por
  defecto), aplicado también a cuerpos por bloques.
- `CONTROLCORE_TOKEN_TTL`: duración del token en segundos (1800 por defecto).
- `CONTROLCORE_API_AUTOSTEP`: `0` desactiva el avance automático del banco
  virtual; útil en pruebas.
- `CONTROLCORE_MAX_RPS` y `CONTROLCORE_LOGIN_RPS`: límites por cliente y
  segundo (200 y 10 por defecto).
- `CONTROLCORE_METRICS_TOKEN`: token dedicado para `GET /api/v1/metrics`; sin
  él se exige sesión de administrador.
- `CONTROLCORE_LOG_LEVEL`: nivel de los logs JSON (`INFO` por defecto).
- `CONTROLCORE_HSTS`: `0` desactiva `Strict-Transport-Security`; se emite solo
  cuando la petición es HTTPS o llega con `X-Forwarded-Proto: https`.
- `CONTROLCORE_STATE_DIR` y `CONTROLCORE_HISTORY_ARCHIVE_DIR`: rutas de estado
  y archivo histórico para contenedores de solo lectura.

La API ya no crea contraseñas fijas ni cuentas sin secreto del operador. Si
la base no contiene usuarios y falta `CONTROLCORE_ADMIN_PASSWORD`, la API no
inicia. La autenticación es local y no sustituye protecciones industriales.

## Pruebas

```sh
PYTHONPATH=api python -m pytest -q api/tests/test_api.py
(cd ui && npm test)
PYTHON=python3 api/run_postgres_test.sh   # PostgreSQL 18.7 aislado
PYTHON=python3 api/run_reporting_postgres_test.sh  # B40 PostgreSQL aislado
PYTHONPATH=api python -m pytest -q api/tests/test_reports.py api/tests/test_exports.py
(cd ui && npx playwright test)             # B21, laboratorio en ejecución
PYTHON=python3 validation/run_b21.sh       # regresión integral B21
```

`api/tests/test_postgres_api.py` verifica el esquema, configuración, auditoría,
eventos, alarmas, usuarios, sesiones y el trigger append-only. Las pruebas
Playwright cubren operador, técnico, administrador, permisos, comunicación y
protección. `run_postgres_test.sh` crea una
instancia temporal aislada.

## Endpoints

`POST /api/v1/auth/login|logout`, `GET /api/v1/auth/me`, `GET /api/v1/health`,
`GET /api/v1/health/details`, `GET /api/v1/ready`, `GET /api/v1/metrics`,
`GET /api/v1/state`, `POST /api/v1/commands`, `GET /api/v1/config`,
`POST /api/v1/config/validate`, `PUT /api/v1/config`, `GET /api/v1/config/versions`,
`GET /api/v1/events`, `GET /api/v1/alarms`, `POST /api/v1/alarms/{id}/ack`,
`GET /api/v1/audit`, `GET|POST /api/v1/users`, `DELETE /api/v1/users/{name}`,
`GET /api/v1/access`, `POST /api/v1/lab/communication`, `POST /api/v1/lab/fault`,
`POST /api/v1/lab/clear-faults`,
`GET /api/v1/history/status|sessions|samples|states|events|coverage|retention`,
`POST /api/v1/history/archive`, `GET /api/v1/history/export.csv`,
`GET /api/v1/reports/catalog|templates|archive`, `POST /api/v1/reports/preview|export|archive`,
`GET /api/v1/engineering/*`, `POST /api/v1/engineering/sequences/{id}/runtime/l2/start`,
`POST /api/v1/engineering/sequences/runtime/l2/{run}/advance|stop|abort`,
`GET /api/v1/engineering/sequences/runtime/l2/status|{run}/history`,
`GET /ws/v1/telemetry`, `GET /ws/v1/events`.

## Límites

- Usuarios y sesiones se persisten en PostgreSQL (migración 3); los tokens se
  almacenan como SHA-256 y se revocan al desactivar un usuario. Sin PostgreSQL
  se conserva una caché en memoria y la API informa degradación.
- TLS, proxy inverso, autenticación de red y despliegue de producción pertenecen
  a la operación; este incremento usa enlace local.
- El banco virtual no es una planta física ni valida plazos, jitter, aislamiento,
  CEM o protecciones independientes.
- B40 es observación: no crea comandos, no altera el control y no declara seguridad, PL/SIL ni aptitud industrial.
- Sin B22–B38, PL/SIL, evaluación o aceptación de riesgos.

## OPC UA seguro (biblioteca madura)

`opcua_secure.py` expone un endpoint OPC UA con **Basic256Sha256
SignAndEncrypt**, certificados X.509 de aplicación, clave privada, trust store
y validación de certificados mediante **asyncua 2.2.0** (sobre
`cryptography`). No implementa criptografía propia. El perfil OPC UA C++
embebido sigue siendo funcional y sin cifrado; la exposición segura se
realiza en la capa API.

Verificación: `make test-opcua-secure` (requiere las dependencias de
`api/requirements.txt`). Comprueba conexión cifrada y firmada, lectura y
escritura, rechazo de un certificado no incluido en el trust store y rechazo
de un cliente sin seguridad. La conformidad formal OPC UA y la
interoperabilidad con pilas de terceros no se declaran.

### Marca de observación opcional

GET /api/v1/state?include_observation_time=true conserva los permisos y el estado virtual e incorpora observed_at en UTC cuando la API termina de observar la instantánea. No representa la hora de una transición, medición física ni el reloj de simulación time_ns. Sin el parámetro se mantiene la respuesta anterior.
