# Metodología de diseño e ingeniería — ControlCore

**Versión:** 1.0 · **Estado:** Aprobado — resumen normativo canónico · **Fecha:** 2026-12-06
**Aprobación:** DEC-GOB-009; resumen sin cambio de decisiones

## 1. Principio fundamental

Diseño antes de implementación. Una funcionalidad requiere propósito, requisitos, entradas, salidas, interfaces, comportamiento, errores, restricciones y criterios de aceptación suficientemente definidos. Las propuestas no son decisiones aprobadas.

## 2. Autoridad

El responsable del proyecto decide alcance, arquitectura, tecnologías, prioridades, riesgos y aprobaciones. Los agentes de IA investigan, proponen, comparan y documentan; no aprueban por iniciativa propia ni consideran aprobada su recomendación.

## 3. Decisiones A/B/C

Las decisiones relevantes se presentan preferentemente como tres alternativas con ventajas, desventajas, riesgos y recomendación. Se respeta la alternativa seleccionada y se registran las no seleccionadas como historial.

## 4. Interacción

Salvo solicitud contraria, se presenta una decisión por vez. No se impone un número máximo de preguntas; la profundidad depende de complejidad, riesgo e incertidumbre. Se evitan preguntas redundantes y se recomienda cerrar un bloque cuando existen criterios suficientes.

## 5. Estados de decisión

`Propuesta`, `Aprobada`, `Rechazada`, `Sustituida`. Toda decisión aprobada registra contenido, justificación, fecha, autoridad, referencias y límites. Una decisión no aprobada no se usa como base de implementación.

## 6. Registro

- `DEC-GOB`: gobierno, gestión de requisitos, alcance y comportamiento conceptual.
- `ADR`: decisiones arquitectónicas y técnicas.
- Las consolidaciones B2.4 (`D01`–`D60`) y B2.5 (`B2.5-01`–`B2.5-79`) conservan sus identificadores y su registro canónico.
- Las decisiones técnicas de B3–B5 se registran como `P-B35-01` a `P-B35-23`.

El registro formal es `docs/06-decisiones/registro-decisiones.md`.

## 7. Madurez del diseño

Un diseño es suficientemente maduro cuando cubre el alcance, es coherente, implementable, verificable y sus riesgos están identificados. La evaluación periódica puede recomendar el cierre de un bloque, sin declararlo automáticamente.

## 8. Cierre de bloques

Un bloque cierra cuando su entregable es verificable, sus criterios se cumplen, la evidencia está registrada y el siguiente paso está autorizado. Un bloque no se cierra por existencia de código o documentos.

## 9. Incertidumbres y contradicciones

Toda incertidumbre relevante se registra con impacto y condición de resolución. Las contradicciones documentales se señalan y resuelven por la autoridad; no se elige silenciosamente una interpretación.

## 10. Diseño e implementación

La ingeniería de diseño define requisitos, arquitectura, interfaces, comportamiento y aceptación. La implementación construye y verifica conforme a lo aprobado. La implementación no redefine silenciosamente el diseño.

## 11. Preparación de implementación

Antes de implementar deben existir alcance, requisitos, interfaces, criterios de aceptación, pruebas y autorización. Los cambios de arquitectura, contratos, protocolos, formatos o seguridad requieren análisis, evidencia, alternativas y aprobación.

## 12. Calidad de implementación

Se aplican DRY, SRP, KISS, YAGNI, reutilización, separación de responsabilidades, interfaces explícitas, gestión de errores y pruebas reproducibles. La calidad estructural forma parte de la aceptación.

## 13. Repositorio y continuidad

El repositorio es la fuente de verdad. Al iniciar una sesión se consultan los documentos vigentes y se recupera el estado real; no se depende de conversaciones anteriores. Al cerrar se registra trabajo, decisiones, documentos afectados, pendientes, riesgos y próximo paso, y se publica conforme a autorización.

## 14. Consulta por agentes de IA

El agente debe consultar el repositorio actualizado mediante el mecanismo disponible, informar limitaciones de acceso, no inventar archivos, clases, métodos, endpoints o funcionalidades y no declarar pruebas no ejecutadas.

## 15. Control documental

Estados: `Propuesta`, `En revisión`, `Aprobado`, `Sustituido`, `Retirado`. La aprobación requiere acto expreso, fecha, autoridad y registro. La incorporación al repositorio no constituye aprobación. Los documentos aprobados se versionan y conservan historial; las correcciones editoriales no cambian decisiones.

## 16. Gestión de requisitos

Los requisitos se identifican, versionan, priorizan, trazan y aprueban conforme a `docs/01-requisitos/README.md`. La línea base solo incluye versiones aprobadas. Un requisito aprobado se modifica con evaluación de impacto y nueva aprobación.

## 17. Criterio rector

El éxito se mide por cumplimiento del alcance aprobado, corrección técnica, seguridad, evidencia de verificación y ausencia de riesgos o cambios ocultos. No se declara aptitud industrial sin evaluación y evidencia.

## 18. Puerta bibliográfica

Antes de aprobar una formulación científica, el diseño debe identificar fuente autorizada, edición, sección/ecuación, hipótesis, unidades y dominio. Si la biblioteca es insuficiente, el trabajo se detiene y se solicita autorización; no se completa con otra fuente ni con suposiciones. La trazabilidad se mantiene en `docs/scientific/TRACEABILITY.md` y las discrepancias en `docs/scientific/DISCREPANCIES.md`.
