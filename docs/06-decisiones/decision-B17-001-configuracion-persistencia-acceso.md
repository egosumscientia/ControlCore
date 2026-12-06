# DEC-B17-001 — Configuración, persistencia y acceso

**Fecha:** 2026-12-06 · **Bloque:** B17 · **Estado:** Implementada en B17; sujeta a aprobación formal del responsable.

## 1. Contexto

RF-023–RF-026 y RNF-002–RNF-004 exigen configuración validada y versionada, integridad SHA-256, dos ranuras no volátiles, escritura atómica, recuperación de la última configuración válida, clasificación por criticidad, aplicación verificada y reversión, control de acceso por roles y auditoría append-only con retención de un año. P-B35-14 a P-B35-16 y P-B35-19 fijan el mecanismo y la persistencia central PostgreSQL propiedad de la API. B13–B16 aportan kernel, regulación, protecciones, estados y comandos.

## 2. Decisión

- Implementar un conjunto completo y canónico de 15 parámetros con esquema, versión, instante y SHA-256; los frames incompletos, desconocidos, duplicados o fuera de rango se rechazan.
- Persistir en dos ranuras del controlador: escribir siempre la inactiva, releer, comparar y conservar la anterior. La carga selecciona la versión válida mayor y detecta corrupción, ambigüedad y escritura interrumpida.
- Clasificar C1 seguridad, C2 proceso y C3 sintonía. C1 solo en `DISABLED`; C2 en `DISABLED`/`READY`; C3 en `DISABLED`/`READY` o en operación solo con autorización operativa expresa. Todo cambio exige identidad, sesión vigente, autorización, identificador y motivo.
- Aplicar en el orden: validación, disponibilidad central, aplicación/verificación, commit de ranura, persistencia central transaccional y auditoría. Cualquier fallo restaura la configuración anterior en ejecución y en ranuras.
- Implementar reprovisión controlada por Administrador cuando ninguna ranura es válida, sin habilitar potencia.
- Implementar auditoría append-only encadenada por SHA-256 con campos completos, detección de alteraciones, acceso Técnico/Administrador y retención de un año mediante purga con ancla verificable.
- Mantener la persistencia central detrás de un puerto de la API. El núcleo no incluye ni enlaza PostgreSQL; el adaptador API usa transacciones y un esquema versionado con trigger append-only.
- Ante indisponibilidad central, rechazar cambios y conservar la operación con la configuración validada; la base no participa del control ni de la recuperación.
- Integrar B13–B16: tarea de configuración de 100 ms, aplicación de umbrales y sintonía, propagación de validez y bloqueo de habilitación sin configuración válida.

## 3. Consecuencias

- `tests/test_config.cpp`: 17 casos y 178 comprobaciones, 0 fallos. `make test` conserva B6–B16 sin regresiones. B18 completa la verificación PostgreSQL real (18.7 aislado, 42 comprobaciones).
- Se cubren RF-023–RF-026 y RNF-002–RNF-004 en simulación. Persisten la validación física del almacenamiento (B22), la autenticación de API (B20) y la ejecución contra PostgreSQL real.
- B18 fija PostgreSQL 18.7 y verifica el adaptador contra una instancia real aislada; el despliegue de producción sigue pendiente.
- Sin B18–B38, hardware, validación física, PL/SIL, evaluación o aceptación de riesgos. No se declara aptitud industrial.

## 4. Referencias

- `docs/04-modulos/configuracion-B17.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/01-requisitos/requisitos-no-funcionales.md`
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md`
- `docs/02-arquitectura/arquitectura-software.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §7, §9, §10 y §13
