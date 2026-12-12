# Validación local — Infraestructura Terraform + Ansible

**Fecha:** 2026-12-11 · **Alcance:** preparación local; **cero llamadas a AWS**. No se ejecutó `terraform plan`, `apply`, aprovisionamiento, ni se consultaron credenciales o servicios AWS.

## 1. Entorno

| Herramienta | Versión |
| --- | --- |
| Terraform | 1.17.3 (darwin_arm64) |
| Ansible core | 2.22.1 |
| Docker client | 29.10.1 |
| promtool | disponible |
| Host | macOS arm64 |

`ansible-lint`, `shellcheck`, `yamllint` y el plugin `docker compose` no están instalados. No se instalaron dependencias nuevas.

## 2. Terraform

Comando: `deploy/aws/validate-offline.sh`.

| Comprobación | Resultado |
| --- | --- |
| `terraform fmt -check -recursive` | Correcto |
| `terraform init -backend=false` | Correcto; proveedores locales reutilizados |
| `terraform validate` | Correcto |
| `terraform test` con `mock_provider` | **7/7 superadas, 0 fallos** |
| Prohibición de RDS/NAT/ALB/CloudFront | Sin recursos de esos tipos |
| Fuentes `data` de descubrimiento AWS | Ausentes |
| `prevent_destroy` en volumen de datos | Presente |
| IMDSv2 y hop limit 1 | Verificado por prueba |
| Cifrado y tipo gp3 de ambos volúmenes | Verificado por prueba |
| Sin ingreso SSH (puerto 22) | Verificado por prueba |
| Solo 80/443 de entrada | Verificado por prueba |

Pruebas negativas superadas: AMI inválida, AZ fuera de región, volumen de datos
demasiado pequeño y dominio inseguro.

## 3. Ansible

Comando: `deploy/ansible/validate-offline.sh`.

| Comprobación | Resultado |
| --- | --- |
| `bash -n` de backup/restore | Correcto |
| `py_compile` de scripts Python | Correcto |
| Estructura, nombres y guardas de idempotencia | Correcto |
| Plugins `amazon.aws.aws_ssm`, `community.docker.docker_compose_v2`, `community.general.filesystem`, `ansible.posix.mount` | Disponibles |
| `--syntax-check` de `site.yml`, `verify.yml`, `tests/contracts.yml` | Correcto |
| Play de contratos en localhost | **19 tareas, 0 fallos** |
| Inventario dinámico desde fixture Terraform | Contrato válido |
| `promtool check rules alerts.yml` | 6 reglas válidas |
| `promtool check config` | Configuración válida |
| Compose, Caddy y plantillas | Contratos estáticos correctos |

El play de contratos verifica: variables del entorno, unidades systemd,
directorios y permisos declarados, arquitectura Compose (PostgreSQL 18.7,
Prometheus v3.5.0, Caddy 2.9, API de solo lectura, sin `privileged`, puertos
ligados a loopback), Caddyfile, 6 reglas Prometheus, propiedades de seguridad de
backup/restore, inventario Terraform→Ansible y reglas de auditoría.

## 4. Idempotencia

Verificada de forma **estática**, no mediante dos ejecuciones consecutivas en un
host Debian:

- `filesystem` con `force: false` y comprobación previa de particiones: no
  reformatea datos existentes.
- Montaje por UUID con `state: mounted`.
- Comandos de inspección con `changed_when: false`.
- `docker pull` reporta cambio solo cuando descarga.
- `docker_compose_v2` recrea únicamente servicios afectados.
- Módulos idempotentes para paquetes, ficheros, plantillas, servicios y systemd.

## 5. Limitaciones

- No se ejecutaron los roles en Debian 13 arm64 real; systemd, EBS, SSM, Docker
  y TLS no se validaron en su entorno objetivo.
- No se ejecutó `docker compose config` porque el host no tiene el plugin; el
  playbook remoto lo ejecuta antes de `up`.
- No hay prueba de dos pasadas Ansible sobre el mismo host.
- No se validaron DNS, certificado ACME, latencia, throughput ni recuperación
  ante fallo de instancia/AZ.
- No se probó la restauración desde S3 ni la política IAM en AWS.
- Los costos son una estimación basada en precios de CC-PROD, no revalidados.

## 6. Confirmación

**Cero llamadas a AWS.** Los validadores eliminan las variables `AWS_*`,
desactivan IMDS y utilizan proveedores simulados o estado local. No se ejecutó
`plan`/`apply` contra AWS, no se consultaron recursos ni credenciales y no se
generó cargo alguno. Resumen legible por máquina: `validation/infra_local.json`.
