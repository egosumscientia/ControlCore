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

`deploy/aws/user_data.sh.tftpl` crea `/etc/controlcore/prometheus.yml` y
`alerts.yml`, escribe el token en `/etc/controlcore/metrics-token` (UID 65534) y
ejecuta `prom/prometheus` en la red Docker `controlcore`. No publica el puerto
9090: se consulta con `aws ssm start-session` y un túnel local. No se aprovisiona
ningún recurso nuevo; usa EBS y RAM de la instancia existente.

## Límites de almacenamiento

`--storage.tsdb.retention.time=7d` y `--storage.tsdb.retention.size=1GB`. Al
llegar a cualquiera de los dos límites, Prometheus elimina las series más
antiguas. El volumen local `prometheus-data` o el volumen Docker
`controlcore-prometheus` acota el crecimiento.

## Alertas representativas

`ControlCoreTargetDown`, `ControlCorePostgresDown`, `ControlCoreErrorRate`,
`ControlCoreLatencyP95`, `ControlCoreRateLimited` y `ControlCoreHighMemory`.
Prometheus evalúa las reglas cada 15 s. La notificación se enlaza con el canal
operativo existente (SNS/CloudWatch o Alertmanager); no se añadió un servicio de
notificación nuevo.

## Costo

- Medido localmente: **18,45 MiB** de RSS, **0,02 %** de CPU en reposo, 49
  series y 40 KB de disco tras varios minutos. Presupuesto: 150 MB de RAM y
  1 GB de disco para 7 días.
- AWS: reutiliza la instancia `t4g.small`; reservar 150 MB de RAM y hasta 1 GB
  del volumen EBS de 30 GB. Costo incremental de almacenamiento: hasta
  1 GB × 0,08 USD/GB-mes ≈ **0,08 USD/mes**; sin cargos de servicio nuevos.
