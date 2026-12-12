# DEC-CC-PROD-002 — Infraestructura Terraform + Ansible para instancia única

**Estado:** registrada e implementada en local. **No autorizada para `terraform apply` ni para ningún acceso a AWS.** La validación efectiva en AWS requiere autorización expresa posterior del responsable del proyecto.

**Fecha:** 2026-12-11 · **Base:** `e5f07e0` · **Mandato:** implementación local de infraestructura como código con Terraform y Ansible, validación exclusivamente local y cero llamadas a AWS.

## Contexto

`DEC-CC-PROD-001` registró una propuesta EC2 + RDS privado + S3 + CloudWatch, validada con `plan` y sin `apply`. El mandato de esta intervención exige una arquitectura económica de instancia única con PostgreSQL local sobre un segundo volumen EBS persistente, sin RDS, NAT Gateway ni balanceadores, y añade Ansible para configuración, endurecimiento, despliegue, respaldos y restauración. Los componentes de CC-PROD (imagen Docker, Caddy, Prometheus, procedimiento de respaldo) se reutilizan sin modificarlos.

## Alternativas consideradas

| Alternativa | Evaluación |
| --- | --- |
| A. Conservar RDS de `DEC-CC-PROD-001` | Mayor costo y no satisface la arquitectura de instancia única solicitada |
| B. EC2 ARM64 Debian 13 + PostgreSQL en EBS de datos + Ansible | Costo menor, persistencia independiente, control operativo; sin alta disponibilidad |
| C. ECS/ALB/RDS gestionados | Costo y complejidad superiores al alcance económico autorizado |

Se implementa **B** por mandato del responsable del proyecto. La decisión no reabre el núcleo computacional ni CC-RMC/CC-EMU; sustituye únicamente la topología de despliegue de `DEC-CC-PROD-001` para esta etapa.

## Implementación

- Terraform: VPC, subred pública única, IGW, rutas, EIP, Security Group sin SSH, IAM mínimo, EC2 Debian 13 ARM64, IMDSv2, dos EBS gp3 cifrados y `prevent_destroy` en el de datos, ECR, S3 y Secrets Manager. AMI explícita; sin `data` de descubrimiento AWS.
- Ansible: endurecimiento Debian 13, montaje idempotente por UUID sin reformatear, Docker/Compose, despliegue del stack, HTTPS, secretos, respaldos, restauración y comprobaciones de salud. Acceso por SSM.
- Salvaguardas: validadores que eliminan credenciales AWS, desactivan IMDS y solo ejecutan comprobaciones offline; pruebas Terraform con `mock_provider`.

## Consecuencias

- Costo estimado ≈20,08 USD/mes, inferior a la propuesta con RDS.
- Sin alta disponibilidad: una caída de la instancia o de la AZ interrumpe el servicio.
- RPO sujeto al `pg_dump` programado; no se configuró WAL/PITR.
- El volumen de datos conserva PostgreSQL, históricos, Prometheus y backups locales; su borrado accidental requiere intervención explícita.
- No se ejecutaron roles en Debian real ni se validó TLS/DNS, SSM o EBS en AWS.
- La idempotencia de Ansible se verificó con guardas estáticas, no con dos ejecuciones consecutivas en un host.

## Evidencia

`deploy/aws/`, `deploy/ansible/`, `deploy/docker/compose.aws.yaml`, `deploy/README.md` y `docs/05-validacion/validacion-infraestructura-local.md`. Cero llamadas a AWS.
