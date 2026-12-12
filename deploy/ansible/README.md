# Ansible — ControlCore

Configuración y despliegue del host Debian 13 arm64. La visión de arquitectura,
costos y limitaciones está en [`../README.md`](../README.md).

## Orden de ejecución

```sh
ansible-galaxy collection install -r requirements.yml
ansible-inventory --list          # usa ansible.cfg -> scripts/terraform_inventory.py
ansible-playbook site.yml
ansible-playbook verify.yml
```

`site.yml` aplica, en orden: `base`, `data_volume`, `docker`, `app`, `backup` y
`verify`. El acceso es SSM (`amazon.aws.aws_ssm`); no se abre el puerto 22.

**Requisitos del controlador:** credenciales AWS con permisos SSM y S3,
`boto3`/`botocore`, AWS CLI y el binario `session-manager-plugin`. El plugin de
conexión usa S3 para transferir módulos y archivos; el bucket de staging lo crea
Terraform y no tiene versionado. La instancia ejecuta el agente SSM instalado en
`user_data`. Los playbooks usan `become: true`; el usuario remoto efectivo lo
determina SSM y debe poder elevar a root.

## Contrato de entrada

El inventario generado desde Terraform aporta:

- `ansible_aws_ssm_instance_id`, `ansible_aws_ssm_region`,
  `ansible_aws_ssm_bucket_name`.
- `controlcore_image`, `controlcore_domain`, `controlcore_aws_region`.
- `controlcore_data_volume_id`.
- ARN de los secretos de base de datos, administrador y métricas.
- Buckets de backups y de staging Ansible.

No se escriben secretos en el inventario: se leen en el host con el rol de
instancia y se escriben en `/etc/controlcore/production.env` (`0600`).

## Montaje del volumen de datos

El rol `data_volume` localiza el dispositivo por el serial NVMe
(`vol-id` sin guiones) y, como respaldo, por `/dev/disk/by-id`. Si no encuentra
el volumen, se detiene; no adivina. Verifica que el disco no tenga particiones,
crea ext4 solo si no existe sistema de archivos (`force: false`), monta por UUID
y escribe `/etc/controlcore` y `/srv/controlcore`. **Nunca reformatea un volumen
con datos.**

## Idempotencia

- Módulos `apt`, `filesystem`, `mount`, `copy`, `template`, `systemd` y
  `docker_compose_v2`.
- Comandos de solo lectura con `changed_when: false`.
- `docker pull` reporta cambio solo si descarga una imagen nueva.
- `docker compose up` recrea únicamente lo que cambió.
- El timer y la rotación de logs están acotados.

La validación local comprueba estas guardas de forma estática; no sustituye dos
ejecuciones consecutivas en un host Debian real, que sigue pendiente.

## Validación offline

```sh
./validate-offline.sh
```

No contacta hosts ni AWS. Revisa sintaxis, estructura, contratos de plantillas,
Compose, Caddy, Prometheus, inventario y scripts.

## Operación

```sh
# Estado del stack
docker compose --project-directory /etc/controlcore \
  --env-file /etc/controlcore/production.env \
  -f /etc/controlcore/compose.yaml ps

# Salud
curl -fsS http://127.0.0.1:8000/api/v1/ready
curl -fsS http://127.0.0.1:9090/-/ready

# Sesión administrativa
aws ssm start-session --target <instance-id> --region <region>
```
