# Observabilidad — Prometheus

El recolector es Prometheus, compatible con el endpoint Prometheus existente
`GET /api/v1/metrics`. No se añade ningún servicio facturable de AWS: el mismo
contenedor se ejecuta en el host de la API y conserva los datos en un volumen
acotado.

## Local (Compose)

```sh
cd deploy/docker
cp ../observability/metrics-token.example ../observability/metrics-token
# Pegar el valor de CONTROLCORE_METRICS_TOKEN en metrics-token
chmod 644 ../observability/metrics-token
docker compose up -d
curl -s http://127.0.0.1:9090/api/v1/targets | jq '.data.activeTargets[0].health'
```

Prometheus escucha solo en `127.0.0.1:9090`. La configuración está en
`prometheus.yml`; las reglas en `alerts.yml`.

## AWS

El rol Ansible `app` copia `prometheus.yml` y `alerts.yml` a
`/etc/controlcore/prometheus/`, escribe el token en
`/etc/controlcore/prometheus/metrics-token` (UID 65534) y Prometheus se ejecuta
en el stack `deploy/docker/compose.aws.yaml`. No publica el puerto 9090 en la
interfaz pública: escucha en `127.0.0.1:9090` y se consulta con un túnel SSM. No
se aprovisiona ningún servicio facturable nuevo; usa el volumen EBS de datos.

## Límites de almacenamiento

`--storage.tsdb.retention.time=7d` y `--storage.tsdb.retention.size=1GB`. Al
llegar a cualquiera de los dos límites, Prometheus elimina las series más
antiguas. El volumen local `prometheus-data` o el directorio
`/srv/controlcore/prometheus` del volumen EBS de datos acota el crecimiento.

## Alertas representativas

`ControlCoreTargetDown`, `ControlCorePostgresDown`, `ControlCoreErrorRate`,
`ControlCoreLatencyP95`, `ControlCoreRateLimited` y `ControlCoreHighMemory`.
Prometheus evalúa las reglas cada 15 s. La infraestructura actual no configura
Alertmanager ni SNS/CloudWatch: las alertas se consultan en Prometheus o por
túnel SSM y no hay notificación push externa.

## Costo

- Medido localmente: **18,45 MiB** de RSS, **0,02 %** de CPU en reposo, 49
  series y 40 KB de disco tras varios minutos. Presupuesto: 150 MB de RAM y
  1 GB de disco para 7 días.
- AWS: reutiliza la instancia `t4g.small`; reservar 150 MB de RAM y hasta 1 GB
  del volumen EBS de datos de 50 GB. Costo incremental de almacenamiento: hasta
  1 GB × 0,08 USD/GB-mes ≈ **0,08 USD/mes**; sin cargos de servicio nuevos.
