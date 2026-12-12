# Despliegue de producción — ControlCore

**Estado:** infraestructura Terraform + Ansible preparada y validada **exclusivamente en local**. No se aprovisionó ningún recurso, no se ejecutó `plan`/`apply` contra AWS y no se realizó ninguna llamada a la API de AWS.

## 1. Arquitectura

```
Internet ──80/443──► Caddy (TLS, cabeceras) ──► API uvicorn 127.0.0.1:8000
                                                   │
                                                   ├─ PostgreSQL 18.7 (contenedor)
                                                   ├─ Prometheus (red interna, 127.0.0.1:9090)
                                                   └─ /srv/controlcore (volumen EBS de datos)
                                                        ├─ postgres/
                                                        ├─ state/ (incluye archive/)
                                                        ├─ prometheus/
                                                        ├─ backups/
                                                        └─ restore/
Administración: SSM Session Manager (sin SSH, sin puerto 22)
```

Una única instancia Graviton `t4g.small` ejecuta Caddy, la API, PostgreSQL 18.7 y
Prometheus en Docker Compose. PostgreSQL sustituye a RDS para este piloto
económico. No hay NAT Gateway, base de datos gestionada, balanceador ni multi-AZ.

**Volúmenes EBS gp3 cifrados:**

| Volumen | Tamaño inicial | Contenido | Conservación |
| --- | --- | --- | --- |
| Sistema (root) | 30 GiB | Debian 13, Docker, imágenes | Se elimina con la instancia |
| Datos | 50 GiB | PostgreSQL, históricos, Prometheus, backups | `prevent_destroy`; sobrevive a la instancia |

El volumen de datos es un recurso Terraform independiente y se adjunta con
`aws_volume_attachment`. Reemplazar o terminar la instancia no lo elimina.

## 2. Terraform

`deploy/aws/` define:

- VPC, una subred pública, Internet Gateway, tabla de rutas y Elastic IP.
- Security Group con solo 80/443 de entrada; sin SSH.
- IAM de mínimo privilegio: SSM, pull de ECR, lectura de secretos y S3 acotado.
- EC2 ARM64 con AMI Debian 13 suministrada explícitamente; sin consultas de AMI.
- IMDSv2 obligatorio (`http_tokens = "required"`, hop limit 1).
- Dos volúmenes EBS gp3 cifrados; el de datos con `prevent_destroy = true`.
- ECR para la imagen, S3 para backups y staging de Ansible, Secrets Manager.
- Versiones de proveedor fijadas (`aws = 5.100.0`, `random = 3.9.1`).
- Salidas para Ansible: instancia, IP, volúmenes, imagen, bucket, secretos y región.

La AMI **no** se resuelve con `data "aws_ami"` ni SSM: `debian_ami_id` es una
variable obligatoria. Esto evita llamadas a AWS durante la preparación.

### Validación local (sin AWS)

```sh
cd deploy/aws
./validate-offline.sh
```

El script elimina credenciales AWS del entorno, desactiva IMDS y ejecuta
`terraform fmt -check`, `terraform init -backend=false`, `terraform validate` y
`terraform test` con `mock_provider`. También comprueba estáticamente la
ausencia de RDS/NAT/ALB, de fuentes de datos de descubrimiento AWS y la presencia
de `prevent_destroy` en el volumen de datos.

Resultado: **7/7 pruebas Terraform superadas**, configuración válida y formateada.

### Ejecución futura (no ejecutada)

```sh
cd deploy/aws
cp terraform.tfvars.example terraform.tfvars   # fijar AMI, dominio y tamaños
terraform init                                  # configurar backend remoto cifrado antes de producción
terraform plan -out=plan.tfplan                 # revisar recursos y costos
terraform apply plan.tfplan                     # SOLO con autorización expresa
```

El estado local contiene contraseñas generadas (`random_password`). Antes de un
`apply` real debe configurarse un backend remoto cifrado y con bloqueo; el
estado no se versiona.

## 3. Ansible

`deploy/ansible/` configura y despliega el host:

| Rol | Responsabilidad |
| --- | --- |
| `base` | Debian 13, actualizaciones, chrony, unattended-upgrades, sysctl, journald, SSH hardening, auditd, `python3-debian`, AWS CLI |
| `data_volume` | Localiza el EBS por `vol-id`, exige ext4, crea FS solo si está vacío, monta por UUID en `/srv/controlcore`, crea directorios y nunca reformatea datos |
| `docker` | Repositorio oficial Docker, Docker Engine + Compose plugin, daemon con `live-restore` y rotación de logs |
| `app` | Login ECR, pull de imagen, secretos desde Secrets Manager, compose de producción, Caddyfile, Prometheus y arranque con `docker compose` |
| `backup` | `pg_dump` + históricos + `SHA256SUMS` a S3, retención local, timer systemd y restauración segura a una base no productiva |
| `verify` | Volumen montado, cuatro servicios activos, PostgreSQL, `/ready`, UI, `/metrics`, Prometheus y timer |

Reutiliza sin duplicar:

- `deploy/docker/Dockerfile` para construir la imagen.
- `deploy/docker/Caddyfile` para TLS y cabeceras.
- `deploy/observability/prometheus.yml` y `alerts.yml` (6 reglas).
- `deploy/docker/compose.aws.yaml`: variante de producción del stack existente,
  con PostgreSQL local y bind mounts en el volumen de datos.
- El procedimiento de respaldo/restauración de
  `docs/operaciones/respaldo-restauracion-debian13.md`.

El acceso administrativo usa `amazon.aws.aws_ssm`; no hay claves SSH ni puerto
22. El plugin de conexión requiere un bucket S3 de staging, creado por Terraform
(`ansible_transfer_bucket`), y credenciales del operador con permisos SSM/S3. El
controlador necesita `boto3`/`botocore`, AWS CLI y `session-manager-plugin`; la
instancia recibe el agente SSM en `user_data`.

### Integración Terraform → Ansible

```sh
ansible-inventory -i deploy/ansible/scripts/terraform_inventory.py --list
```

El script lee únicamente el estado local de Terraform, nunca AWS. Genera
`ansible_connection: amazon.aws.aws_ssm`, el ID de instancia como `ansible_host`,
región, bucket de staging y todos los contratos (imagen, volumen, secretos,
dominio, bucket de backups).

### Validación local (sin AWS)

```sh
cd deploy/ansible
./validate-offline.sh
```

Ejecuta comprobaciones estáticas de estructura e idempotencia, `bash -n` de los
scripts, `py_compile`, disponibilidad de plugins, `--syntax-check` de los tres
playbooks, un play de contratos en `localhost` que renderiza plantillas y valida
Compose/Caddy/Prometheus/backup, inventario dinámico desde un fixture de salidas
Terraform y `promtool check config`/`check rules`.

Resultado: **19 tareas de contrato correctas, 0 fallos; 6 reglas Prometheus
válidas; inventario Terraform→Ansible válido.**

### Despliegue futuro (no ejecutado)

```sh
cd deploy/ansible
ansible-galaxy collection install -r requirements.yml
ansible-playbook site.yml
ansible-playbook verify.yml
```

Antes del despliegue: DNS A del dominio hacia la Elastic IP, imagen publicada en
ECR y credenciales AWS del operador con permisos SSM/S3. El playbook exige
Debian 13 arm64 y un dominio cuando `controlcore_require_https` es verdadero.

## 4. Respaldos y restauración

- Timer diario `02:17` (UTC del host) más retardo aleatorio; `Persistent=true`.
- `pg_dump -Fc` desde el contenedor, copia de `state/archive/`, manifiesto
  `SHA256SUMS` y subida a `s3://<bucket>/postgres/<stamp>/` con SSE AES256.
- Retención local acotada por `controlcore_backup_retention_days`; S3 lifecycle
  conserva 365 días por defecto.
- Restauración por defecto a `controlcore_restore`, nunca sobre producción sin
  `CONTROLCORE_RESTORE_ALLOW_PRODUCTION=yes`. Verifica `SHA256SUMS`, usa
  `--exit-on-error` y deja el histórico en `restore/<stamp>/archive` para revisión.

```sh
# En el host, con autorización:
/usr/local/sbin/controlcore-backup
/usr/local/sbin/controlcore-restore s3://<bucket>/postgres/<stamp>/ controlcore_restore
```

## 5. Seguridad

- Sin SSH: SSM Session Manager e IAM acotado.
- IMDSv2 obligatorio y hop limit 1; contenedores no acceden al rol de instancia.
- Secretos solo en Secrets Manager; `production.env` en modo `0600`.
- Docker: `read_only`, `cap_drop: ALL`, `no-new-privileges`, límites de log.
- PostgreSQL, archivos históricos y Prometheus en el volumen cifrado de datos.
- S3 con acceso público bloqueado, SSE, versionado y política que exige TLS.
- Caddy termina TLS, HSTS y cabeceras; la API solo escucha en `127.0.0.1:8000`.
- **Salvaguarda local:** los validadores eliminan credenciales AWS, desactivan
  IMDS y solo permiten `fmt`, `init -backend=false`, `validate`, `test` y pruebas
  en `localhost`. No exponen una ruta `plan`/`apply`.

## 6. Costos estimados (referencia, no revalidados en esta intervención)

Precios de `us-east-1` tomados del expediente CC-PROD del 2026-12-11. 730 h/mes.

| Recurso | USD/mes |
| --- | --- |
| EC2 `t4g.small` | 12,26 |
| EBS gp3 80 GB (30 + 50) | 6,40 |
| S3 backups (≤5 GB) | 0,12 |
| Secrets Manager (3) | 1,20 |
| ECR (≤1 GB) | 0,10 |
| **Total aproximado** | **≈20,08** |

No hay RDS, NAT Gateway, ALB, CloudWatch Logs ni SNS. La Elastic IP no genera
cargo mientras está asociada. Verificar precios antes de autorizar un `apply`.

## 7. Limitaciones y pendientes de validación real

- **No hay despliegue AWS, ni `plan`/`apply`, ni llamada alguna a la API AWS.**
- **No se ejecutaron los roles sobre Debian 13 real.** La idempotencia se verificó
  mediante guardas estáticas (`changed_when`, `creates`, módulos idempotentes,
  `filesystem force: false`, `mount state: mounted`), no mediante dos ejecuciones
  consecutivas en un host.
- El host no dispone del plugin `docker compose`; `compose.aws.yaml` se validó por
  contrato YAML y el playbook remoto ejecuta `docker compose config --quiet`.
- Una sola instancia y una sola AZ: sin alta disponibilidad. Una caída de EC2
  interrumpe el servicio hasta su recuperación.
- Sin WAF, sin ALB, sin PITR/WAL: RPO limitado al intervalo de `pg_dump` diario.
  La restauración se prueba en una base separada; no se sobrescribe producción.
- Sin CloudWatch/SNS: las 6 reglas de Prometheus se consultan en el host o por
  túnel SSM; no hay notificación push externa configurada.
- TLS automático de Caddy requiere dominio y puertos 80/443 alcanzables.
- La AMI Debian 13 ARM64 debe fijarse con el ID autorizado para la cuenta.
- El repositorio oficial de Docker debe publicar paquetes para `trixie`
  (Debian 13). Si no lo hace en la fecha de ejecución, debe fijarse una suite
  compatible de forma explícita y documentada, sin mezclar repositorios.
- Mando físico, energización y perfil de producción del firmware siguen bloqueados.

## 8. Evidencia local

- `deploy/aws/validate-offline.sh`: fmt, init sin backend, validate y 5 pruebas
  mock superadas.
- `deploy/ansible/validate-offline.sh`: 19 tareas de contrato sin fallos,
  sintaxis de 3 playbooks, inventario Terraform→Ansible y Prometheus válidos.
- `docs/05-validacion/validacion-infraestructura-local.md`: registro de comandos,
  resultados y limitaciones.
- **Cero llamadas a AWS:** no se usaron credenciales, IMDS, `data` AWS de
  descubrimiento, `plan` real, `apply` ni servicios gestionados.
