# DEC-B18-001 — Diagnóstico, eventos y alarmas

**Fecha:** 2026-12-06 · **Bloque:** B18 · **Estado:** Implementada en B18; sujeta a aprobación formal del responsable.

## 1. Contexto

RF-027 exige registrar eventos operativos, fallas, alarmas y activaciones de protección con tiempo, tipo, severidad, estado, causa, contexto y correlación, permitiendo reconstruir incidentes. RNF-003 exige integridad y trazabilidad; P-B35-15 fija retención de 90 días para eventos y un año para fallas, alarmas y auditoría; P-B35-19 exige persistencia central PostgreSQL fuera del camino de control. B13–B17 aportan kernel, regulación, protecciones, estados y configuración. B17 dejó pendiente la verificación contra PostgreSQL real.

## 2. Decisión

- Implementar un `Event` con identificación, tiempo, tipo, severidad, origen, estado, código, causa, contexto, correlación y hash encadenado.
- Mantener `EventLog` append-only con SHA-256, verificación de alteraciones, consulta cronológica autorizada y retención diferenciada de 90 días y un año.
- Implementar `AlarmManager` con activación, reconocimiento, resolución y persistencia. El reconocimiento exige actor autenticado y no tiene acceso a protecciones, habilitación ni estados: no puede anular un enclavamiento B15 ni rearmar B16.
- Integrar `DiagnosticsTask` a 100 ms con B13–B17: transiciones, comandos, protecciones, fallas, configuración y autodiagnóstico. El diagnóstico es pasivo.
- Persistir localmente sin bloquear el control; sincronizar a PostgreSQL de forma idempotente y reintentar al reconectar.
- Fijar PostgreSQL 18.7 como línea verificada y esquema con migraciones explícitas 1 y 2, tablas de configuración, auditoría, eventos y alarmas, y triggers append-only.
- Mantener los adaptadores PostgreSQL en la API sobre el contrato `PostgresSession`; el núcleo no incluye ni enlaza libpq.
- Completar la verificación real de B17 conjuntamente con B18, sin cierre administrativo intermedio.

## 3. Consecuencias

- `tests/test_diagnostics.cpp`: 4 casos y 85 comprobaciones, 0 fallos.
- `tests/test_postgres.cpp`: 42 comprobaciones sobre PostgreSQL 18.7 aislado, 0 fallos, incluyendo migraciones, transacciones, rollback, append-only, indisponibilidad y reconexión.
- La suite B6–B17 se conserva sin regresiones.
- Persisten la validación física, el despliegue de producción, el respaldo operativo, la autenticación de API (B20) y la interfaz (B20). No se declara aptitud industrial.

## 4. Referencias

- `docs/04-modulos/diagnostico-B18.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/01-requisitos/requisitos-no-funcionales.md`
- `docs/06-decisiones/decision-B17-001-configuracion-persistencia-acceso.md`
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md`
- `docs/02-arquitectura/arquitectura-software.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §7, §9, §10 y §13
