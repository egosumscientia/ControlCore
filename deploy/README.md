# Despliegue de producción — ControlCore

**Estado:** artefactos preparados y validados localmente. **No se aprovisionó ningún recurso facturable ni se desplegó públicamente.**

## 1. Arquitectura

```
Internet ──443/80──► Caddy (TLS, cabeceras) ──► API uvicorn :8000
                                                   │
                                                   ├─ PostgreSQL 18.7 (RDS privado, TLS obligatorio)
                                                   ├─ S3 (backups lógicos nocturnos)
                                                   ├─ Secrets Manager (contraseñas y token de métricas)
                                                   ├─ CloudWatch Logs (API y proxy)
                                                   └─ Prometheus (red interna, 7 días / 1 GB)
Administración: SSM Session Manager (sin SSH, sin puerto 22)
```

Una instancia Graviton `t4g.small` ejecuta la API, Caddy y Prometheus en contenedores. RDS
vive en subredes privadas sin ruta a Internet. No hay NAT gateway. El bucket S3
bloquea acceso público, usa SSE y versionado. Terraform no crea usuarios ni
claves SSH.

## 2. Construcción y publicación de la imagen

```sh
docker build -f deploy/docker/Dockerfile -t controlcore-api:<tag> .
aws ecr get-login-password --region us-east-1 \
  | docker login --username AWS --password-stdin <cuenta>.dkr.ecr.us-east-1.amazonaws.com
docker tag controlcore-api:<tag> <cuenta>.dkr.ecr.us-east-1.amazonaws.com/controlcore/api:<tag>
docker push <cuenta>.dkr.ecr.us-east-1.amazonaws.com/controlcore/api:<tag>
```

La imagen compila el núcleo C++20 con pybind11, construye la UI con Node y
ejecuta como usuario `controlcore` (UID 10001), raíz de solo lectura, sin
capacidades y con `no-new-privileges`.

## 3. Aprovisionamiento

```sh
cd deploy/aws
cp terraform.tfvars.example terraform.tfvars   # editar dominio y correo
terraform init
terraform plan -out=plan.tfplan                # revisar 47 recursos y costos
terraform apply plan.tfplan                    # solo con autorización expresa
```

Variables relevantes: `domain_name` (DNS A hacia la IP elástica; sin dominio
Caddy sirve HTTP), `alarm_email`, `deletion_protection`, `instance_type` y
`db_instance_class`. La contraseña de administrador y el token de métricas se
leen con `terraform output` y `aws secretsmanager get-secret-value`.

Primer arranque: la API crea el esquema y el usuario administrador desde
`CONTROLCORE_ADMIN_PASSWORD`. Técnico y operador se crean después con
`POST /api/v1/users` (rol administrador).

## 4. Operación

| Comprobación | Comando / endpoint | Criterio |
| --- | --- | --- |
| Proceso vivo | `GET /api/v1/health` | `api=online` |
| Listo para tráfico | `GET /api/v1/ready` | 200; 503 si PostgreSQL no responde |
| Métricas | `GET /api/v1/metrics` con `Authorization: Bearer <token>` | Formato Prometheus |
| Logs | CloudWatch `/controlcore/api` | JSON por línea, 30 días |
| Alarmas | SNS `${project}-alarms` | Estado EC2, CPU API/RDS, almacenamiento y conexiones |
| Sesión administrativa | `aws ssm start-session --target <id>` | Sin SSH |

`/api/v1/ready` es público y solo revela disponibilidad. `/api/v1/metrics`
exige el token dedicado (`CONTROLCORE_METRICS_TOKEN`) o sesión de
administrador. Las etiquetas usan la plantilla de ruta, nunca identificadores.

### Actualización

1. Construir y publicar la imagen con un tag nuevo.
2. `terraform apply -var image_tag=<tag>` (reemplaza `user_data` y recrea la
   instancia; RDS y S3 no se tocan).
3. Verificar `/api/v1/ready`, login y una lectura de estado.
4. Si falla, repetir con el tag anterior. Los datos permanecen en RDS.

### Rollback de base de datos

RDS conserva 7 días de backups automáticos con PITR. Para un error lógico:

```sh
aws rds restore-db-instance-to-point-in-time \
  --source-db-instance-identifier controlcore-pg \
  --target-db-instance-identifier controlcore-pg-restore \
  --restore-time 2026-12-11T03:00:00Z
```

Validar el destino, cambiar `db_host`/ secreto y repetir el despliegue. No se
sobrescribe la instancia original.

### Respaldo lógico y restauración

Cron diario 02:17 UTC: `pg_dump -Fc` desde un contenedor PostgreSQL 18.7 hacia
`s3://<bucket>/postgres/<timestamp>.dump` con SSE AES256. Restauración:

```sh
aws s3 cp s3://<bucket>/postgres/<stamp>.dump - | \
  docker run --rm -i -e PGPASSWORD=<pass> postgres:18.7-alpine \
  pg_restore -h <host> -U controlcore -d controlcore --clean --if-exists
```

## 5. Seguridad

- TLS terminado en Caddy; HSTS se emite cuando la petición es HTTPS o llega con
  `X-Forwarded-Proto: https`. Redirigir HTTP→HTTPS es automático con dominio.
- RDS privado, cifrado en reposo, `rds.force_ssl=1`; la URI usa `sslmode=require`.
- Secretos solo en Secrets Manager; nunca en Terraform vars, Git ni user data.
- Sin SSH: SSM con rol mínimo. Security group de base de datos solo acepta el
  grupo de la API.
- Contenedores sin privilegios, sin capacidades, rootfs de solo lectura.
- La API no se publica directamente: en Compose solo usa `expose` y en AWS se
  enlaza a `127.0.0.1:8000`. Uvicorn confía en `X-Forwarded-For` únicamente por
  esa razón, para que el límite de tasa y los logs usen el cliente real.
- Cabeceras: CSP con `connect-src 'self'`, `frame-ancestors 'none'`, COOP/CORP,
  `X-Content-Type-Options`, `Referrer-Policy`.
- Límite de cuerpo y de tasa configurables (`CONTROLCORE_MAX_BODY_BYTES`,
  `CONTROLCORE_MAX_RPS`); bloqueo de login por usuario y cliente.

## 6. Costos estimados (us-east-1, bajo demanda)

Precios consultados con AWS Price List API el 2026-12-11. No incluyen impuestos
ni compromisos. 730 h/mes.

| Recurso | Cantidad | Precio unitario | USD/mes |
| --- | --- | --- | --- |
| EC2 `t4g.small` | 730 h | 0,0168 USD/h | 12,26 |
| EBS gp3 | 30 GB | 0,08 USD/GB-mes | 2,40 |
| RDS `db.t4g.micro` | 730 h | 0,016 USD/h | 11,68 |
| RDS gp3 | 20 GB | 0,115 USD/GB-mes | 2,30 |
| S3 Standard | 5 GB | 0,023 USD/GB-mes | 0,12 |
| Secrets Manager | 3 secretos | 0,40 USD/secreto-mes | 1,20 |
| CloudWatch Logs | 1 GB ingesta + almacenamiento | 0,50 + 0,03 | 0,53 |
| ECR | 1 GB | 0,10 USD/GB-mes | 0,10 |
| Prometheus | 1 GB dentro de EBS | 0,08 USD/GB-mes | ≤ 0,08 |
| **Total** | | | **≤ 30,67** |

Margen operativo recomendado: **33 USD/mes**. Multiaz RDS añade ≈ 13,98
USD/mes. `t4g.medium` añade 12,26 USD/mes. La transferencia saliente tiene 100
GB/mes gratuitos por cuenta; un piloto con 10 GB no incrementa el total.

## 7. Evidencia de validación local

- `terraform init`, `terraform fmt` y `terraform validate`: correctos.
- `terraform plan`: 47 recursos, 0 cambios, **sin apply**.
- Sintaxis del `user_data` (`bash -n`): correcta.
- `compose.yaml`: validado por inspección; el host no tiene plugin Compose.
- Imagen Docker: **construida correctamente** (`controlcore-api:ccprod`).
- Contenedor ejecutado con PostgreSQL 18.7 sobre una red Docker aislada:
  `/api/v1/ready` 200, `/` 621 bytes, login 200, `/state` 200,
  `/metrics` 200, usuario `controlcore` UID 10001, rootfs de solo lectura,
  healthcheck Docker `healthy`.
- Prometheus v3.5.0: `promtool` válido (6 reglas); target autenticado `up`,
  token incorrecto `down` con 401; `ControlCoreTargetDown` en `firing` al
  detener la API y resuelto al reiniciar; 49 series, 40 KB, 18,45 MiB RSS,
  0,02 % CPU; retención 7 días / 1 GB.
- Backups, PITR, caída de PostgreSQL, reinicio de API, carga y métricas: ver
  `docs/05-validacion/validacion-CC-PROD.md` y `validation/cc_prod_residual.json`.

## 8. Limitaciones

- Preparación software y validación local; **no** despliegue AWS efectivo,
  conformidad normativa ni aptitud industrial.
- Una sola instancia de API y RDS Single-AZ: no hay alta disponibilidad. El
  reinicio medido fue de 0,66 s, pero una caída de la instancia deja sin
  servicio hasta que EC2 se recupere.
- Sin WAF ni escudo DDoS; para exposición pública se recomienda AWS WAF y un
  ALB, con costo adicional.
- TLS automático de Caddy requiere dominio y puertos 80/443 alcanzables.
- La capacidad medida (898 rps de lectura) no incluye generación de informes,
  exportaciones PDF ni escritura concurrente.
- El host no tiene el plugin `docker compose`; el stack se validó con
  `docker run` equivalentes sobre una red aislada, no con `compose up`.
