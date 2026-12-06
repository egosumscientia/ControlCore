# Requisitos de seguridad — ControlCore

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Tipo de proyecto:** Desarrollo de producto industrial comercial
**Documento:** Requisitos de seguridad candidatos
**Versión:** 0.1
**Estado:** Propuesta para revisión — requisitos candidatos, no aprobados
**Fase:** B5 — Seguridad industrial
**Fecha de revisión:** 2026-12-06
**Aprobación:** Pendiente — responsable del proyecto

---

## 1. Propósito

Este documento propone requisitos de seguridad candidatos derivados del análisis preliminar de riesgos y de las funciones de protección `PF-001` a `PF-014`.

Los identificadores `SR-###` son locales de este documento. No constituyen una familia formal de requisitos aprobada, no sustituyen `RF-###`, `RNF-###` o `RES-###` y no autorizan implementación ni pruebas físicas.

## 2. Alcance

Los requisitos cubren el primer incremento y el banco de pruebas:

- habilitación y arranque;
- parada y verificación;
- limitación de movimiento;
- supervisión de realimentación y sensores;
- comunicaciones;
- protecciones eléctricas, térmicas y mecánicas;
- recuperación y restablecimiento;
- configuración y auditoría;
- compuerta de pruebas.

No sustituyen las protecciones de la máquina, del banco ni del sistema de seguridad de la instalación.

## 3. Requisitos candidatos

| ID | Requisito | Función | Peligros | Requisitos relacionados | Verificación |
|---|---|---|---|---|---|
| SR-001 | La etapa de potencia solo se habilitará con condiciones verificadas y sin fallas latcheadas. | PF-001 | HZ-001; HZ-002; HZ-020; HZ-021 | RF-001; RF-002 | Inspección y prueba |
| SR-002 | Todo comando se validará, arbitrará y registrará antes de ejecutarse; los inválidos no se ejecutarán. | PF-001 | HZ-001; HZ-021 | RF-002 | Prueba e inspección |
| SR-003 | La parada de protección prevalecerá sobre cualquier orden ordinaria. | PF-002 | HZ-003; HZ-018; HZ-020 | RF-003; RF-022 | Prueba e inspección |
| SR-004 | Una parada no se declarará completada sin verificar velocidad y ausencia de energía motriz. | PF-002 | HZ-003; HZ-018 | RF-004 | Prueba |
| SR-005 | Las referencias, rampas y velocidad se limitarán a los valores aprobados. | PF-003 | HZ-004; HZ-005; HZ-006; HZ-008 | RF-005–RF-007; RF-018 | Análisis y prueba |
| SR-006 | La pérdida o invalidez de realimentación producirá una respuesta segura y registrada. | PF-004; PF-005 | HZ-004; HZ-013 | RF-008; RF-011–RF-013 | Análisis y prueba |
| SR-007 | La pérdida de comunicación producirá la respuesta definida según criticidad, sin reanudación automática. | PF-006 | HZ-014 | RF-014 | Prueba |
| SR-008 | La sobrecorriente, sobretensión y subtensión se detectarán y actuarán dentro de los umbrales aprobados. | PF-007 | HZ-007; HZ-009; HZ-010; HZ-019 | RF-015 | Análisis y prueba |
| SR-009 | La sobretemperatura del motor y de la etapa de potencia producirá la respuesta aprobada. | PF-008 | HZ-012 | RF-016 | Análisis y prueba |
| SR-010 | El bloqueo y la pérdida de carga se detectarán y discriminarán de transitorios. | PF-009 | HZ-007; HZ-008 | RF-017 | Simulación y prueba |
| SR-011 | La pérdida de control y las fallas de potencia observables se detectarán y responderán. | PF-010 | HZ-015; HZ-016 | RF-019; RF-020; RNF-005 | Análisis y prueba |
| SR-012 | La pérdida de alimentación no permitirá un arranque inesperado; la recuperación será verificada. | PF-011 | HZ-011; HZ-018 | RF-021; RF-022 | Simulación y prueba |
| SR-013 | La configuración inválida o no autorizada no habilitará el motor y quedará registrada. | PF-012; PF-013 | HZ-017; HZ-023 | RF-023–RF-027 | Inspección y prueba |
| SR-014 | La energización y las pruebas físicas requerirán la compuerta documental y la autorización expresa. | PF-014 | HZ-002; HZ-019; HZ-022 | RES-003; RES-004 | Inspección documental |

## 4. Estados seguros propuestos

| ID | Escenario | Estado seguro |
|---|---|---|
| SS-01 | Falla de realimentación | Parada controlada y deshabilitación |
| SS-02 | Sobrecorriente | Deshabilitación inmediata y falla latcheada |
| SS-03 | Sobretensión o subtensión | Deshabilitación y espera de bus estable |
| SS-04 | Sobretemperatura | Parada controlada y bloqueo térmico |
| SS-05 | Bloqueo mecánico | Deshabilitación y falla latcheada |
| SS-06 | Pérdida de comunicación | Parada controlada según criticidad |
| SS-07 | Pérdida de alimentación | Deshabilitación; sin reanudación automática |
| SS-08 | Falla interna del controlador | Deshabilitación por watchdog y estado seguro |

Los estados seguros son propuestas (P-B35-12). No se asume que detener el motor sea siempre la respuesta adecuada; la decisión depende del análisis de riesgos y de la carga.

## 5. Condiciones de aprobación

Un requisito `SR-###` solo podrá aprobarse cuando:

1. Exista una escala y criterios de aceptación de riesgos aprobados (B2.5-77).
2. Los valores cuantitativos aplicables estén aprobados (B2.5-76).
3. La independencia de protecciones esté decidida (P-B35-13).
4. Exista trazabilidad a peligros, funciones de protección y verificación.
5. El responsable del proyecto apruebe su incorporación formal.

## 6. Límites

- Los requisitos son candidatos y no están aprobados.
- No declaran conformidad con ISO 12100, ISO 13849-1, IEC 62061 ni otras normas.
- No atribuyen nivel de integridad de seguridad.
- No sustituyen las protecciones de la máquina.
- No autorizan energización ni pruebas físicas.

## 7. Referencias

- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/03-seguridad-industrial/normas-aplicables.md`
- `docs/05-validacion/criterios-aceptacion.md`
- `docs/05-validacion/estrategia-pruebas.md`
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md`

## 8. Historial de cambios

- **0.1 — 2026-12-06 — B5:** propuesta de 14 requisitos de seguridad candidatos y estados seguros. Sin aprobación, conformidad ni autorización de pruebas.
