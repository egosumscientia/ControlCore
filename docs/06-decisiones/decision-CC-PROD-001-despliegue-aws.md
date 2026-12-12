# DEC-CC-PROD-001 — Despliegue AWS de referencia para ControlCore

**Estado:** propuesta técnica registrada. Los artefactos están preparados y validados con `terraform validate` y `terraform plan`; **no aprobada para `apply`**. El aprovisionamiento requiere autorización expresa del responsable del proyecto.

**Relación posterior:** `DEC-CC-PROD-002` sustituye la topología RDS de esta propuesta para la etapa de infraestructura Terraform + Ansible local (instancia única, PostgreSQL en EBS y Ansible). Este documento se conserva como registro histórico; sus evidencias no se reescriben.

**Fecha:** 2026-12-11 · **Base:** `964b3e9`

## Contexto

El Fundamento V y el cierre parcial del Fundamento VI dejaron pendientes la carga sostenida, el caos, la caída real de PostgreSQL, la CSP en navegador y AWS. CC-PROD debía preparar un despliegue reproducible, económico y con privilegios mínimos sin aprovisionar recursos facturables.

## Alternativas evaluadas

| Alternativa | Ventajas | Desventajas |
| --- | --- | --- |
| A. ECS Fargate + ALB + RDS | Escalado y alta disponibilidad gestionados | Costo base ≈ 60–90 USD/mes; más superficie y complejidad |
| B. EC2 `t4g.small` + Caddy + RDS `db.t4g.micro` | Costo ≈ 30 USD/mes; una sola imagen; TLS automático; SSM sin SSH | Una instancia; sin HA; sin WAF |
| C. Solo documentación, sin artefactos | Costo nulo | No valida reproducibilidad ni IAM, red o secretos |

## Decisión propuesta

Se adopta **B** como despliegue de referencia para piloto y validación:

- VPC con dos subredes públicas y dos privadas; RDS privado sin NAT.
- EC2 Graviton con Docker, Caddy y la imagen multi-stage; SSM como único acceso administrativo.
- RDS PostgreSQL 18.7 cifrado, TLS obligatorio, backups de 7 días y PITR.
- Secrets Manager para credenciales; S3 versionado y cifrado para respaldos lógicos; CloudWatch Logs y alarmas SNS.
- Prometheus en la red interna de la instancia (retención 7 días / 1 GB) para `/api/v1/metrics`, sin servicio facturable adicional; se consulta por SSM.
- Terraform como fuente de verdad; sin claves SSH ni secretos en el repositorio.

## Consecuencias

- Costo estimado de 30,67 USD/mes (33 con margen). Multi-AZ y `t4g.medium` se documentan como ampliaciones.
- La disponibilidad no es de nivel industrial: una caída de EC2 interrumpe el servicio hasta su recuperación. WAF/ALB quedan como propuesta separada.
- `terraform apply`, DNS, certificado y exposición pública no se ejecutaron. La preparación no acredita despliegue efectivo ni aptitud industrial.
- La imagen Docker se construyó y ejecutó correctamente con PostgreSQL 18.7 en una red aislada. Publicar en ECR y aplicar Terraform siguen pendientes de autorización.

## Evidencia

`deploy/README.md`, `deploy/aws/`, `deploy/docker/` y `docs/05-validacion/validacion-CC-PROD.md`.
