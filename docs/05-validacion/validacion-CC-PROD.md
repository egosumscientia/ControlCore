# Validación CC-PROD — Preparación para producción

**Base:** `964b3e9` · **Fecha:** 2026-12-11 · **Alcance:** software, entorno local aislado y artefactos AWS. Sin despliegue público, sin recursos facturables, sin pruebas físicas ni HIL. Mando físico, energización y perfil de producción permanecen bloqueados.

## 1. Cobertura

| Área | Verificación | Resultado |
| --- | --- | --- |
| Seguridad informática | Cabeceras, CSP en navegador, CORS, autenticación, bloqueo, sesiones, roles, cuerpo y tasa, dependencias, secretos | Brechas F-PROD-01…05 corregidas |
| Rendimiento | Carga sostenida 30 s, concurrencia 10 y 40, latencia, RSS, límite de tasa | 898 rps p99 74,7 ms; 482 rps p99 503 ms |
| Resiliencia | Parada y caída SIGKILL de PostgreSQL, reinicio de API, sesión persistente, estado seguro | Sin corrupción; RTO API 0,66 s |
| Persistencia | pg_dump/pg_restore, PITR con archivo WAL, integridad y auditoría | Restauración 0,097 s; PITR 0,245 s |
| AWS | Terraform validate/plan, red, IAM, secretos, RDS, S3, alarmas, costos | 47 recursos planificados; sin apply |
| Observabilidad | `/ready`, `/metrics`, logs JSON, alarmas, crecimiento acotado | Implementado y probado |

## 2. Hallazgos y correcciones

### F-PROD-01 — UI servida truncada (crítico)

**Causa demostrada:** el middleware de correlación sustituía `request._receive` y devolvía `http.disconnect` al agotar el cuerpo. `FileResponse` escucha ese mensaje mientras transmite; al recibirlo abortaba el cuerpo pero mantenía `Content-Length`. Resultado: `GET /` devolvía 200 con 0 bytes y `h11` registraba `Too little data for declared Content-Length`. La interfaz no cargaba.

**Corrección:** tras reproducir los mensajes originales, `replay_receive()` espera la recepción real en lugar de fabricar una desconexión (`api/main.py`). Verificado: `/` devuelve 621 bytes y el activo principal 282 510 bytes. Prueba `test_static_ui_is_served_without_truncation` y suite Playwright completa.

### F-PROD-02 — Exportación de informes 503 con PostgreSQL

**Causa:** `report_export` inserta en `report_export`, que tiene FK a `report_document`, pero la previsualización exportada no se archivaba. En modo memoria funcionaba; con PostgreSQL devolvía `REPORT_EXPORT_UNAVAILABLE` (503) por violación de FK.

**Corrección:** `report_export`, `report_export_document` y `spatial_report_export` archivan el documento antes de exportar. El archivado es idempotente (`ON CONFLICT DO NOTHING`). Prueba `test_exports.py` ejecutada con PostgreSQL: 3/3.

### F-PROD-03 — Alarma de comunicación no persistida

**Causa:** `RuntimeService.set_communication()` cambiaba la alarma y el evento en el runtime pero no llamaba a `sync_persistence()`; `alarm_state` quedaba desactualizado hasta otra operación.

**Corrección:** sincronización inmediata tras el cambio. Prueba PostgreSQL `test_postgres_health_config_audit_events_alarms_and_append_only`: 2/2.

### F-PROD-04 — CSP y cabeceras

**Causa:** `connect-src 'self' ws: wss:` permitía conexiones WebSocket a cualquier origen. Faltaban COOP/CORP, HSTS condicional y política de caché para API.

**Corrección:** `connect-src 'self'`; `Cross-Origin-Opener-Policy: same-origin`; `Cross-Origin-Resource-Policy: same-origin`; `X-Permitted-Cross-Domain-Policies: none`; `Cache-Control: no-store` solo en `/api/`; `Strict-Transport-Security` cuando el esquema es HTTPS o `X-Forwarded-Proto: https` (`CONTROLCORE_HSTS=0` lo desactiva). Prueba de navegador: un `<script>` en línea es bloqueado, no hay violaciones al operar la UI y la política se sirve con `connect-src 'self'`.

### F-PROD-05 — Enumeración de cuentas por mensaje de bloqueo

**Causa:** el login devolvía «account temporarily locked» para una cuenta existente bloqueada e «invalid credentials» para una inexistente, revelando el estado de la cuenta.

**Corrección:** mensaje y código genéricos; el motivo real se registra solo en el log estructurado. Prueba `test_login_failures_do_not_reveal_account_or_lockout_state`.

### Observabilidad añadida

- `GET /api/v1/ready`: público, 200/503 según PostgreSQL, sin detalles sensibles.
- `GET /api/v1/metrics`: Prometheus; token dedicado `CONTROLCORE_METRICS_TOKEN` o sesión de administrador; etiquetas por plantilla de ruta (sin identificadores).
- Logs JSON por línea en stdout para arranque, parada y login aceptado/rechazado.
- `CONTROLCORE_MAX_RPS` y `CONTROLCORE_LOGIN_RPS` configurables (200 y 10 por defecto).

## 3. Seguridad

- **Autenticación:** PBKDF2-HMAC-SHA256, 260 000 iteraciones, sal por usuario, comparación constante, token aleatorio de 32 bytes, TTL 1800 s, revocación individual y por usuario, bloqueo 5 fallos/60 s y ventana de fallos 300 s.
- **Autorización:** roles operador/técnico/administrador; endpoints de escritura y administración restringidos; objetos engineering/spatial aislados por instalación y comprobaciones de rol existentes.
- **CSRF:** no aplica: no hay cookies de sesión; el token va en `Authorization` o en el subprotocolo WebSocket, nunca en la URL.
- **CORS:** no se registra middleware CORS; una petición con `Origin` externo no recibe `Access-Control-Allow-Origin`.
- **Cuerpo y tasa:** límite por `Content-Length` y por lectura real de bloques; 413 y 429 con cabeceras de seguridad.
- **Dependencias:** `npm audit --omit=dev`: 0 vulnerabilidades; `pip-audit -r api/requirements.txt`: ninguna conocida.
- **Secretos:** `git grep` de claves privadas y tokens AWS en archivos versionados: sin hallazgos. Las credenciales de producción viven en Secrets Manager.
- **Inyección:** consultas parametrizadas; listas de identificadores SQL autorizadas ya existentes; pruebas de restauración rechazan identificadores no permitidos.
- **XSS:** CSP bloquea scripts en línea; React escapa por defecto; exportaciones CSV neutralizan fórmulas (`'=`, `+`, `-`, `@`).
- **Cabeceras WebSocket:** token por subprotocolo; no se acepta en query string (prueba existente).

## 4. Rendimiento medido

Servidor: una instancia uvicorn, un worker, PostgreSQL local en socket, endpoints autenticados de lectura (`state`, `health`, `alarms`, `events`). Medición reproducible con `validation/cc_prod_load.py`.

| Concurrencia | RPS | p50 | p95 | p99 | Errores | RSS |
| --- | --- | --- | --- | --- | --- | --- |
| 10 | 897,6 | 6,8 ms | 34,1 ms | 74,7 ms | 0 | +13,7 MB transitorio |
| 40 | 482,5 | 47,2 ms | 267,7 ms | 503,2 ms | 0 | +11,9 MB transitorio |

- Arranque en frío de endpoints: 1,5–2,6 ms.
- La memoria volvió a 64 MB entre ejecuciones: el crecimiento es transitorio, no una fuga monotónica.
- A 40 conexiones el `threadpool` de endpoints síncronos se satura y la latencia crece; 10 conexiones es el punto dulce medido.
- Límite de tasa con `CONTROLCORE_MAX_RPS=50`: 99 respuestas 200 y 301 respuestas 429 en 0,945 s; recuperación 200 tras 3,2 s. Falla de forma segura.
- **No extrapolar:** no se midió generación de informes, PDF, exportaciones ni escritura concurrente.

## 5. Resiliencia y recuperación

| Prueba | Resultado |
| --- | --- |
| Parada limpia de PostgreSQL con API viva | `/health` degradado en < 0,01 s; `/ready` 503; `/state` sigue desde memoria; cambio de configuración rechazado 409 «central repository unavailable» (fail-closed) |
| Reinicio de PostgreSQL | `/ready` 200 en < 0,01 s; datos y sesión intactos; cambio de configuración aceptado |
| `SIGKILL` al postmaster | API degradada; reinicio con recuperación WAL; conteos intactos; `pg_dump` correcto |
| Reinicio de API | 0,661 s hasta health; token persistido sigue válido; estado `READY`, sin arranque ni energización automática |
| Repetición de comandos/configuración | Rechazo por «values did not change»; auditoría sin duplicados (pruebas existentes) |

Ninguna recuperación habilita mando físico, movimiento ni energización. El estado tras reinicio es `READY`, no `RUNNING`.

## 6. Persistencia, respaldo y PITR

- Migraciones 1–10 con checksum y advisory lock; restauración valida columnas y orden de FK; auditoría encadenada con SHA-256.
- `pg_dump -Fc`: 69 521 bytes del conjunto de prueba. `pg_restore -j 4`: 0,097 s; la API restaurada acepta login (0,043 s) y devuelve estado 200.
- PITR local: `pg_basebackup` + `archive_command` + `archive_timeout=30` + `recovery_target_time`. Restauración y promoción: 0,245 s. Con objetivo entre dos transacciones, la anterior está presente y la posterior ausente.
- RPO local de la configuración probada: ≤ 30 s por `archive_timeout` (el cambio de WAL archiva de inmediato). En RDS: backups automáticos de 7 días con PITR; granularidad típica de 5 minutos. RTO depende del tamaño; el medido es de 0,1 s para este conjunto y no se extrapola.
- Restauración desde S3 documentada en `deploy/README.md`.

## 7. Preparación AWS

- `terraform fmt` y `terraform validate`: correctos.
- `terraform plan` (solo lectura): **47 recursos a añadir**, 0 a cambiar/destruir; no se ejecutó `apply`.
- Red: VPC 10.40.0.0/16, dos subredes públicas y dos privadas, sin NAT; RDS privado y `publicly_accessible=false`.
- Identidad: rol de instancia con SSM, ECR pull, lectura de tres secretos y escritura de backups; sin SSH ni claves.
- Datos: PostgreSQL 18.7, gp3 cifrado, `rds.force_ssl=1`, backup 7 días, deletion protection, snapshot final.
- Artefactos: ECR con escaneo al publicar y retención de 10 imágenes; S3 versionado, SSE, acceso público bloqueado y ciclo a IA/Glacier; CloudWatch 30 días.
- Alarmas: estado EC2, CPU API y RDS, almacenamiento libre y conexiones; SNS opcional por correo.
- Costo estimado: **30,59 USD/mes** (33 USD con margen); Multi-AZ +13,98; `t4g.medium` +12,26. Precios bajo demanda de us-east-1 consultados con AWS Price List API.
- **No se aprovisionó ni desplegó nada.**

## 8. Pruebas ejecutadas

| Suite | Resultado |
| --- | --- |
| API sin PostgreSQL | 179 pasadas, 39 omitidas, 0 fallos |
| API con PostgreSQL (11 archivos, base nueva por archivo) | 42 pasadas, 0 fallos |
| UI unitarias (Vitest) | 111 pasadas, 0 fallos |
| UI end-to-end (Playwright) | 14 pasadas, 0 fallos |
| Núcleo C++20 | 21 suites, 0 fallos (sin cambios de código C++ en esta oleada) |
| `pip-audit` / `npm audit` | 0 vulnerabilidades conocidas |

La suite PG se ejecuta con una base recién creada por archivo, igual que los scripts del repositorio; mezclar archivos en una sola base produce interferencia de estado y no es un modo válido.

## 9. Limitaciones justificadas

- **Imagen Docker validada:** construida (`controlcore-api:ccprod`) y ejecutada con PostgreSQL 18.7 en red aislada; `/ready` 200, UI completa (621 bytes), login y métricas 200, UID 10001, rootfs de solo lectura y healthcheck `healthy`. El host no dispone del plugin `docker compose`; la pila se ejecutó con `docker run` equivalentes, no con `compose up`.
- **Sin despliegue AWS efectivo:** `plan` no es `apply`; no hay certificado, DNS, RDS ni instancia reales.
- **Alta disponibilidad:** una instancia de API y RDS Single-AZ. Una caída de EC2 deja el servicio inaccesible hasta su recuperación.
- **Sin WAF/ALB:** la protección perimetral es el security group y Caddy. Para exposición pública se recomienda WAF.
- **Métricas:** `/api/v1/metrics` requiere un recolector externo (Prometheus/CloudWatch agent); no se configuró agente.
- **CSP:** `style-src` conserva `'unsafe-inline'` porque React aplica estilos en línea; eliminarlo exige un mecanismo de nonce/hash no incluido en este alcance. `script-src` no lo permite y el navegador bloquea scripts en línea.
- **Capacidad:** las cifras son de lectura con un worker; no cubren informes, PDF ni escritura concurrente.
- **Fase de pérdida en banco multifamilia:** a corriente de vacío la fase por fase queda por debajo del umbral documentado `minimum_active_current_a = 0,25 A`; la prueba e2e verifica que no hay disparo falso y que una sobretemperatura real enclava la protección. No se modificó el núcleo ni la protección.
- **Sin pruebas físicas, HIL, EMC, térmicas reales ni conformidad normativa.** Mando físico, energización y perfil de producción siguen bloqueados.
