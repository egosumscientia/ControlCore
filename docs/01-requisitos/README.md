# Índice y convenciones de requisitos — ControlCore

**Versión:** 1.0 · **Estado:** Aprobado — línea base de requisitos · **Fecha:** 2026-12-06
**Aprobación:** DEC-GOB-010 a DEC-GOB-016; DEC-GOB-031; DEC-GOB-033

## 1. Alcance

Este documento establece las convenciones comunes y el índice de la línea base. Los requisitos se registran en:

- `docs/01-requisitos/requisitos-funcionales.md` — `RF-###`.
- `docs/01-requisitos/requisitos-no-funcionales.md` — `RNF-###`.
- `docs/01-requisitos/restricciones-sistema.md` — `RES-###`.
- `docs/03-seguridad-industrial/requisitos-seguridad.md` — `SR-###`.

La línea base aprobada por DEC-GOB-033 comprende 27 RF, 5 RNF, 7 RES y 14 SR. No quedan candidatos. La aprobación no declara conformidad industrial ni autoriza implementación o pruebas físicas.

## 2. Identificadores

| Prefijo | Tipo | Registro |
|---|---|---|
| `RF-###` | Requisito funcional | `requisitos-funcionales.md` |
| `RNF-###` | Requisito no funcional | `requisitos-no-funcionales.md` |
| `RES-###` | Restricción | `restricciones-sistema.md` |
| `SR-###` | Requisito de seguridad | `docs/03-seguridad-industrial/requisitos-seguridad.md` |

Reglas: identificador único, estable y no reutilizable; la versión del contenido es independiente del identificador; no se asigna identificador sin requisito definido; las referencias usan rutas relativas y los identificadores `DEC-GOB-###`, `ADR-###`, `D##`, `B2.5-##` o `P-B35-##` según su origen.

## 3. Versiones, estados y prioridad

| Versión | Uso |
|---|---|
| `0.x` | Propuesto o en evaluación; no aprobado. |
| `1.0` | Primera versión aprobada. |
| `1.1`, `1.2`… | Revisiones aprobadas posteriores. |

Estados: `Propuesto`, `En evaluación`, `Aprobado`, `Revisión de requisito aprobado`, `Sustituido`, `Rechazado`, `Retirado`. Una modificación de un requisito aprobado exige evaluación de impacto y nueva aprobación.

Prioridad (DEC-GOB-013): **Crítica** — seguridad, cumplimiento obligatorio o viabilidad esencial; **Alta** — objetivos principales; **Media** — aplazable sin comprometer lo esencial; **Baja** — complementaria. P-B35-21 asigna: Crítica a peligros y protecciones (incluidos RNF-005 y SR-001 a SR-014); Alta a configuración, auditoría y comunicaciones críticas; Media a diagnóstico. La prioridad de las restricciones permanece pendiente.

## 4. Atributos y trazabilidad

Atributos: identificador, título, descripción verificable, tipo, justificación, origen, prioridad, estado, versión, dependencias, riesgos, criterio de aceptación, método y evidencia de verificación, decisiones relacionadas y responsable de aprobación. La descripción y el criterio deben ser objetivos; no se aprueba un requisito no verificable.

La trazabilidad sigue necesidad–requisito–decisión–arquitectura–prueba–evidencia. Los vínculos pueden ser `Existente`, `Pendiente` o `No aplica`. No se inventan artefactos futuros. Los criterios cuantitativos aprobados se consolidan en `docs/05-validacion/criterios-aceptacion.md`.

## 5. Contexto aprobado

Necesidades `NEC-P-01`–`NEC-P-10` (DEC-GOB-016): control de motores; supervisión; diagnóstico; configuración y puesta en servicio; mantenimiento y actualización; integración; operación confiable; seguridad y responsabilidades; confiabilidad y recuperación; documentación, verificación y soporte.

Actores `ACT-P-01`–`ACT-P-07`: integrador; ingenieros y técnicos; operador de planta; responsable de producción; responsable de mantenimiento; equipo de makeAutomatic; aliados especializados. No equivalen a los perfiles funcionales de acceso.

Escenarios `ESC-P-01`–`ESC-P-10`: puesta en servicio; configuración inicial; operación normal; supervisión; diagnóstico de fallas; respuesta ante condiciones anormales; mantenimiento; integración con otros sistemas; recuperación tras interrupciones; actualización o modificación controlada.

Estos identificadores son base conceptual aprobada; no constituyen requisitos concretos ni autorizan implementación.

## 6. Línea base y pendientes

- RF-001–RF-027 aprobados; RF-001, RF-002, RF-022, RF-023, RF-024 y RF-026 en v1.1; el resto en v1.0.
- RNF-001–RNF-005 aprobados en v1.0.
- RES-001–RES-007 conservadas en v1.0.
- SR-001–SR-014 aprobados en v1.0, sin atribución PL/SIL.
- Evidencia de verificación pendiente; no se ha ejecutado ninguna prueba.
- Pendientes: hardware (B22), cobertura diagnóstica, PL/SIL, evaluación de riesgos y validación física.

## 7. Referencias

`AGENTS.md`; `docs/06-decisiones/registro-decisiones.md`; `docs/06-decisiones/decisiones-tecnicas-pendientes.md`; `docs/05-validacion/criterios-aceptacion.md`; `docs/07-roadmap/plan-maestro.md`.
