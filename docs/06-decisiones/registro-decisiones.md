# Registro de decisiones — ControlCore

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Documento:** Registro formal de decisiones  
**Versión del documento:** 0.10
**Estado:** Registro de decisiones de gobierno, gestión de requisitos, alcance conceptual, aprobación de requisitos, planificación, comportamiento conceptual y decisiones arquitectónicas — DEC-GOB hasta 032; ADR-001 a ADR-008; decisiones B2.4 y B2.5 en consolidaciones separadas
**Fase:** Gobierno documental e ingeniería de requisitos
**Fecha de incorporación:** 2026-10-19  
**Fecha de actualización:** 2026-12-11

---

## 1. Propósito

Este documento constituye el registro formal de las decisiones de gobierno, de gestión de requisitos, de alcance conceptual y de comportamiento conceptual del producto de ControlCore.

Las decisiones aquí registradas provienen de reglas confirmadas o de decisiones aprobadas por el responsable del proyecto. Su incorporación no crea decisiones nuevas ni modifica su contenido. La aprobación de los documentos sustantivos de gobierno se registra en DEC-GOB-009. Las decisiones DEC-GOB-010 a DEC-GOB-015 aprueban la línea base de gestión de requisitos. DEC-GOB-016 aprueba las necesidades, actores y escenarios del producto. DEC-GOB-017 a DEC-GOB-021 formalizan las respuestas a las preguntas `PREG-P-01` a `PREG-P-15`. DEC-GOB-022 a DEC-GOB-030 consolidan las decisiones conceptuales `D01` a `D63` adoptadas en B2.3, conservando su identificador de origen y sin convertirlas en requisitos, arquitectura o autorización de implementación. DEC-GOB-031 registra la aprobación expresa de 13 requisitos en B2.6. DEC-GOB-032 registra la aprobación del plan maestro de desarrollo B1–B38. ADR-001 a ADR-008 registran las decisiones arquitectónicas y técnicas aprobadas para B3–B5, consolidadas en `docs/06-decisiones/registro-decisiones.md`.

## 2. Convenciones y alcance

- **DEC-GOB-###:** identificador de reglas y decisiones de gobierno, de gestión de requisitos, de alcance conceptual y de comportamiento conceptual del producto, conforme a `docs/00-gobierno/metodologia-diseno.md` (sección 10.1).
- **ADR-###:** identificador de decisiones arquitectónicas y técnicas, conforme al formato completo de `docs/00-gobierno/metodologia-diseno.md` (sección 10.2).
- **Estado:** situación de la regla o decisión en este registro.
  - **Confirmada:** regla previamente confirmada en `docs/07-roadmap/plan-maestro.md`.
  - **Aprobada:** decisión adoptada expresamente por el responsable del proyecto.
  - **Aprobada — alcance conceptual:** decisión adoptada expresamente, limitada a alcance o comportamiento conceptual; no aprueba arquitectura, requisitos concretos ni implementación.
- **Referencia de origen:** documento y sección donde la regla o decisión fue confirmada o aprobada.

La fecha de incorporación al registro no se interpreta como fecha de aprobación original de la decisión.

Este registro contiene decisiones de gobierno, gestión de requisitos, alcance conceptual y comportamiento conceptual del producto. No contiene arquitectura aprobada, selección de componentes, protocolos, lenguajes, herramientas ni tecnologías de implementación. Tampoco sustituye los documentos de requisitos, arquitectura o seguridad industrial.

Las decisiones DEC-GOB-016 a DEC-GOB-021 formalizan aprobaciones y alcances conceptuales del producto; DEC-GOB-022 a DEC-GOB-030 consolidan el alcance y el comportamiento conceptual de B2.3. Se registran en la familia DEC-GOB por autorización expresa del responsable del proyecto. No seleccionan arquitecturas, tecnologías ni componentes concretos y no sustituyen los futuros registros ADR.

Las decisiones DEC-GOB-016 a DEC-GOB-021 conservan su contenido y su estado; B2.3 no las modifica.

Las decisiones DEC-GOB-022 a DEC-GOB-030 se registran con fecha de formalización 2026-10-20. La sesión de B2.3 no consignó una fecha de adopción distinta. Esa fecha de formalización no se interpreta como aprobación de arquitectura, requisitos concretos o implementación.

## 3. Resumen de decisiones registradas

| Identificador | Título | Estado |
|---|---|---|
| DEC-GOB-001 | Naturaleza del producto | Confirmada — regla de gobierno vigente |
| DEC-GOB-002 | Ingeniería antes de implementación | Confirmada — regla de gobierno vigente |
| DEC-GOB-003 | Autoridad sobre el diseño | Confirmada — regla de gobierno vigente |
| DEC-GOB-004 | Evaluación de alternativas | Confirmada — regla de gobierno vigente |
| DEC-GOB-005 | Calidad obligatoria | Confirmada — regla de gobierno vigente |
| DEC-GOB-006 | Repositorio como fuente de referencia | Confirmada — regla de gobierno vigente |
| DEC-GOB-007 | Bitácora al cierre de sesión | Confirmada — regla de gobierno vigente |
| DEC-GOB-008 | Independencia de proveedores y herramientas de IA | Aprobada |
| DEC-GOB-009 | Aprobación de la línea base de gobierno documental | Aprobada |
| DEC-GOB-010 | Esquema de identificación de requisitos | Aprobada |
| DEC-GOB-011 | Versionado de requisitos | Aprobada |
| DEC-GOB-012 | Estados operativos de requisitos | Aprobada |
| DEC-GOB-013 | Escala de prioridad de requisitos | Aprobada |
| DEC-GOB-014 | Trazabilidad de requisitos | Aprobada |
| DEC-GOB-015 | Estructura documental de requisitos | Aprobada |
| DEC-GOB-016 | Aprobación de necesidades, actores y escenarios | Aprobada |
| DEC-GOB-017 | Seguridad industrial, responsabilidades y normativa | Aprobada |
| DEC-GOB-018 | Aplicación objetivo, motores y entorno | Aprobada |
| DEC-GOB-019 | Capacidades y exclusiones de la primera versión | Aprobada |
| DEC-GOB-020 | Integración, perfiles funcionales y registro de información | Aprobada |
| DEC-GOB-021 | Aceptación, validación y documentación | Aprobada |
| DEC-GOB-022 | Alcance, evolución y primer incremento | Aprobada — alcance conceptual |
| DEC-GOB-023 | Control de movimiento y adquisición | Aprobada — alcance conceptual |
| DEC-GOB-024 | Supervisión, fallas, alarmas y recuperación | Aprobada — alcance conceptual |
| DEC-GOB-025 | Operación, mando y estados | Aprobada — alcance conceptual |
| DEC-GOB-026 | Configuración, persistencia, registros y acceso | Aprobada — alcance conceptual |
| DEC-GOB-027 | Diagnóstico, mantenimiento y actualización de firmware | Aprobada — alcance conceptual |
| DEC-GOB-028 | Interfaces, modularidad y simulación | Aprobada — alcance conceptual |
| DEC-GOB-029 | Verificación, evidencia y cierre de incrementos | Aprobada — alcance conceptual |
| DEC-GOB-030 | Cierre de las decisiones conceptuales | Aprobada |
| DEC-GOB-031 | Aprobación de requisitos B2.6 | Aprobada |
| DEC-GOB-032 | Plan maestro de desarrollo | Aprobada |
| ADR-001 | Tecnologías y plataformas de referencia | Aprobada — arquitectura |
| ADR-002 | Arquitectura por capas y contratos versionados | Aprobada — arquitectura |
| ADR-003 | Tiempo virtual determinista y simulación multirritmo | Aprobada — arquitectura |
| ADR-004 | Emulación de periféricos y primer protocolo industrial | Aprobada — arquitectura |
| ADR-005 | Separación control-supervisión-protección y máquina de estados | Aprobada — arquitectura |
| ADR-006 | Configuración versionada, permisos, auditoría e integridad | Aprobada — arquitectura |
| ADR-007 | Estrategia de verificación y trazabilidad | Aprobada — arquitectura |
| ADR-008 | Resolución integrada de dependencias G1–G9 | Aprobada — arquitectura |
| DEC-B22-001 | Selección de plataformas, arquitecturas y componentes físicos | **Aprobada v0.3 — catálogo operativo y validación modular; sin compras ni energización** |
| DEC-B24-001 | Alcance software de firmware e integración y separación de los alcances físicos | Registrada y aplicada — mandato 2026-12-06 |

## 4. Decisiones registradas

### DEC-GOB-001 — Naturaleza del producto

- **Contenido:** ControlCore se desarrollará como producto industrial comercial de makeAutomatic, no como una demostración tecnológica aislada.
- **Justificación documentada:** `README.md` (secciones 1 y 4) define ControlCore como un producto industrial comercial y no como una demostración; `docs/00-gobierno/vision-producto.md` (secciones 1 y 12) orienta el desarrollo a la comercialización profesional y establece que el éxito no se limita a demostrar funcionamiento; `AGENTS.md` (sección 1) prohíbe tratarlo como ejercicio académico o demostración.
- **Estado:** Confirmada — regla de gobierno vigente.
- **Referencia de origen:** `docs/07-roadmap/plan-maestro.md`, sección 8, DEC-GOB-001.

### DEC-GOB-002 — Ingeniería antes de implementación

- **Contenido:** La implementación deberá estar precedida por definiciones suficientes de requisitos, arquitectura, interfaces, comportamiento y aceptación.
- **Justificación documentada:** `README.md` (sección 3) establece un proceso estructurado de ingeniería previo a la implementación; `AGENTS.md` (sección 6) exige definiciones suficientes antes de programar; `docs/00-gobierno/principios-ingenieria.md` (sección 3) establece requisitos antes de implementación; `docs/00-gobierno/metodologia-diseno.md` (sección 2) exige ingeniería estructurada antes de construir.
- **Estado:** Confirmada — regla de gobierno vigente.
- **Referencia de origen:** `docs/07-roadmap/plan-maestro.md`, sección 8, DEC-GOB-002.

### DEC-GOB-003 — Autoridad sobre el diseño

- **Contenido:** Las decisiones relevantes deberán ser aprobadas por el responsable del proyecto. Los agentes de IA no podrán aprobar decisiones por iniciativa propia.
- **Justificación documentada:** `README.md` (secciones 5 y 10) atribuye al responsable del proyecto la selección de alternativas y la aprobación de fases; `AGENTS.md` (sección 2) define la autoridad del responsable y prohíbe la aprobación implícita por parte del agente; `docs/00-gobierno/metodologia-diseno.md` (sección 3.1) enumera las responsabilidades del responsable del proyecto.
- **Estado:** Confirmada — regla de gobierno vigente.
- **Referencia de origen:** `docs/07-roadmap/plan-maestro.md`, sección 8, DEC-GOB-003.

### DEC-GOB-004 — Evaluación de alternativas

- **Contenido:** Las decisiones técnicas relevantes seguirán la metodología de análisis de alternativas establecida en `docs/00-gobierno/metodologia-diseno.md`.
- **Justificación documentada:** `README.md` (sección 5) establece rondas estructuradas de decisiones con alternativas A, B y C; `AGENTS.md` (sección 15) exige presentar preferiblemente tres alternativas con ventajas, desventajas y riesgos; `docs/00-gobierno/metodologia-diseno.md` (secciones 4 y 5) desarrolla el método de análisis y la regla de una decisión por interacción.
- **Estado:** Confirmada — regla de gobierno vigente.
- **Referencia de origen:** `docs/07-roadmap/plan-maestro.md`, sección 8, DEC-GOB-004.

### DEC-GOB-005 — Calidad obligatoria

- **Contenido:** La calidad estructural, la seguridad, la confiabilidad y la verificabilidad serán condiciones fundamentales del desarrollo.
- **Justificación documentada:** `AGENTS.md` (secciones 7 y 10) establece criterios de ingeniería industrial y calidad estructural obligatoria; `docs/00-gobierno/principios-ingenieria.md` (sección 10) exige calidad de firmware y software; `docs/00-gobierno/criterios-calidad.md` (secciones 1 y 2) define la calidad como condición del producto y no como resultado de una funcionalidad aparente; `docs/00-gobierno/metodologia-diseno.md` (sección 18) exige calidad de implementación.
- **Estado:** Confirmada — regla de gobierno vigente.
- **Referencia de origen:** `docs/07-roadmap/plan-maestro.md`, sección 8, DEC-GOB-005.

### DEC-GOB-006 — Repositorio como fuente de referencia

- **Contenido:** La continuidad del proyecto deberá basarse en la documentación vigente del repositorio y no exclusivamente en el historial de conversaciones.
- **Justificación documentada:** `README.md` (sección 8) establece el repositorio como fuente documental de referencia; `AGENTS.md` (secciones 3 y 14) obliga a consultar el repositorio y a no depender de recuerdos de conversaciones; `docs/00-gobierno/metodologia-diseno.md` (secciones 19 y 20) define el repositorio como memoria técnica y la bitácora como punto de recuperación.
- **Estado:** Confirmada — regla de gobierno vigente.
- **Referencia de origen:** `docs/07-roadmap/plan-maestro.md`, sección 8, DEC-GOB-006.

### DEC-GOB-007 — Bitácora al cierre de sesión

- **Contenido:** El estado de continuidad se mantiene en el repositorio y en el plan maestro; la bitácora `ESTADO-ACTUAL.md` fue eliminada en la reducción documental de 2026-12-06.
- **Justificación documentada:** `AGENTS.md` (sección 14) exige recuperar el estado vigente y preparar un resumen estructurado al cierre de sesión; `docs/00-gobierno/metodologia-diseno.md` (sección 22) define el procedimiento de cierre; `docs/00-gobierno/definicion-de-terminado.md` (sección 27) establece la bitácora como registro de continuidad y cierre.
- **Estado:** Confirmada — regla de gobierno vigente.
- **Referencia de origen:** `docs/07-roadmap/plan-maestro.md`, sección 8, DEC-GOB-007.

### DEC-GOB-008 — Independencia de proveedores y herramientas de IA

- **Contenido:** Las instrucciones, procedimientos y reglas de ingeniería de ControlCore deberán ser independientes de proveedores, modelos y herramientas específicas de inteligencia artificial. Cualquier agente que participe en el proyecto deberá cumplir las mismas obligaciones de consulta del repositorio, respeto por las decisiones aprobadas, trazabilidad, seguridad, calidad y autoridad del responsable del proyecto.
- **Justificación documentada:** `README.md` (sección 7) y `AGENTS.md` (secciones 1 y 4) establecen reglas aplicables a cualquier agente, independientemente de su proveedor, modelo o herramienta; `docs/00-gobierno/metodologia-diseno.md` (secciones 3.2, 17, 19, 21 y 23) aplica la misma independencia a los procedimientos de ingeniería.
- **Estado:** Aprobada.
- **Referencia de origen:** Aprobación expresa del responsable del proyecto durante B1.1 y autorización de formalización durante B1.2.

### DEC-GOB-009 — Aprobación de la línea base de gobierno documental

- **Contenido:** El responsable del proyecto aprobó formalmente los cinco documentos sustantivos de gobierno en versión 0.1.
- **Documentos aprobados:** `docs/00-gobierno/vision-producto.md`, `docs/00-gobierno/principios-ingenieria.md`, `docs/00-gobierno/metodologia-diseno.md`, `docs/00-gobierno/criterios-calidad.md` y `docs/00-gobierno/definicion-de-terminado.md`.
- **Versiones:** 0.1 para los cinco documentos.
- **Fecha:** 2026-10-19.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Justificación documentada:** La auditoría B1, versión 0.2, no identificó hallazgos bloqueantes ni pendientes de H-01 a H-06 y recomendó presentar los cinco documentos para aprobación formal.
- **Fundamento de auditoría:** `docs/06-decisiones/registro-decisiones.md`, versión 0.2.
- **Alcance:** Gobierno documental e inicio de la ingeniería de requisitos. No autoriza la implementación de hardware, firmware o software.
- **Condiciones:** Sin condiciones documentales pendientes.
- **Estado:** Aprobada.
- **Referencia de origen:** Aprobación formal del responsable del proyecto durante B1.4.

### DEC-GOB-010 — Esquema de identificación de requisitos

- **Contenido:** Se aprueba el esquema de identificación de requisitos: `RF-###` para requisitos funcionales, `RNF-###` para requisitos no funcionales y `RES-###` para restricciones. Los identificadores son únicos dentro de cada categoría, permanentes y no reutilizables. Las versiones del contenido son independientes de los identificadores.
- **Justificación documentada:** Permite identificar de forma estable y trazable cada requisito, evitar ambigüedades y preservar la trazabilidad cuando cambie su contenido. La metodología aprobada exige un esquema de identificación aprobado al iniciar el bloque de requisitos.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-19.
- **Origen:** Autorización expresa del responsable del proyecto.
- **Referencia:** B2.1.1; `docs/01-requisitos/README.md` (sección 3.1).

### DEC-GOB-011 — Versionado de requisitos

- **Contenido:** Se aprueba el esquema de versionado de requisitos: `0.x` para versiones propuestas no aprobadas; `1.0` para la primera versión aprobada; `1.1`, `1.2`, `1.3` y sucesivas para revisiones posteriores aprobadas. Toda modificación de un requisito aprobado exige evaluación de impacto y nueva aprobación. La conservación del historial es obligatoria. No se utiliza el criterio anterior que diferenciaba versiones mayores y menores según el alcance del cambio.
- **Justificación documentada:** Distingue las propuestas de las versiones aprobadas, asegura que todo cambio aprobado sea evaluado y conserva el historial. La metodología aprobada exige control de cambios y aprobación expresa.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-19.
- **Origen:** Autorización expresa del responsable del proyecto.
- **Referencia:** B2.1.1; `docs/01-requisitos/README.md` (sección 3.2).

### DEC-GOB-012 — Estados operativos de requisitos

- **Contenido:** Se aprueban los estados operativos **En evaluación** y **Retirado**. Se integran con los estados **Propuesto**, **Aprobado**, **Revisión de requisito aprobado**, **Sustituido** y **Rechazado**. Se conservan las reglas de transición, revisión y autoridad establecidas en B2.1. La aprobación no modifica silenciosamente la metodología de gobierno.
- **Justificación documentada:** Permite distinguir la evaluación formal y el retiro de un requisito aprobado sin sustitución, manteniendo la compatibilidad con la metodología aprobada.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-19.
- **Origen:** Autorización expresa del responsable del proyecto.
- **Referencia:** B2.1.1; `docs/01-requisitos/README.md` (sección 5).

### DEC-GOB-013 — Escala de prioridad de requisitos

- **Contenido:** Se aprueba la siguiente escala de prioridad:
  - **Crítica:** indispensable para seguridad, cumplimiento obligatorio o viabilidad esencial del producto.
  - **Alta:** necesaria para cumplir los objetivos principales.
  - **Media:** importante, pero aplazable sin comprometer los objetivos esenciales.
  - **Baja:** complementaria u opcional.

  La prioridad no sustituye la evaluación de riesgos ni la clasificación de seguridad industrial.
- **Justificación documentada:** Proporciona una escala común para ordenar requisitos y apoyar decisiones de alcance, sin reemplazar los análisis de riesgo o seguridad.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-19.
- **Origen:** Autorización expresa del responsable del proyecto.
- **Referencia:** B2.1.1; `docs/01-requisitos/README.md` (sección 3.3).

### DEC-GOB-014 — Trazabilidad de requisitos

- **Contenido:** Se aprueba el siguiente criterio de trazabilidad: las necesidades se referencian mediante documento y sección; los requisitos mediante sus identificadores `RF-###`, `RNF-###` o `RES-###`; las decisiones mediante `DEC-GOB-###` o `ADR-###`; la arquitectura, implementación, pruebas y evidencias mediante identificadores definidos cuando existan sus sistemas documentales. Los estados de vínculo son **Existente**, **Pendiente** y **No aplica**, con justificación cuando corresponda. No se inventan referencias ni artefactos futuros.
- **Justificación documentada:** Permite reconstruir la cadena necesidad-requisito-decisión-arquitectura-implementación-prueba-evidencia sin presuponer artefactos inexistentes.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-19.
- **Origen:** Autorización expresa del responsable del proyecto.
- **Referencia:** B2.1.1; `docs/01-requisitos/README.md` (secciones 3.4 y 7).

### DEC-GOB-015 — Estructura documental de requisitos

- **Contenido:** Se aprueban los siguientes documentos: `docs/01-requisitos/README.md`, `docs/01-requisitos/requisitos-funcionales.md`, `docs/01-requisitos/requisitos-no-funcionales.md` y `docs/01-requisitos/restricciones-sistema.md`. La aprobación comprende estructura, convenciones, atributos y criterios de calidad. No constituye aprobación de requisitos concretos del producto.
- **Justificación documentada:** Establece la línea base documental de gestión de requisitos necesaria para iniciar B2.2 de forma consistente.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-19.
- **Origen:** Autorización expresa del responsable del proyecto.
- **Referencia:** B2.1.1; `docs/01-requisitos/`; `docs/06-decisiones/decisiones-tecnicas-pendientes.md`.

Las decisiones DEC-GOB-010 a DEC-GOB-015 aprueban la línea base de gestión de requisitos. No forman parte de la línea base de gobierno documental aprobada en DEC-GOB-009 y no aprueban requisitos concretos del producto.

### DEC-GOB-016 — Aprobación de necesidades, actores y escenarios

- **Asunto:** Aprobación de las necesidades del producto, los actores y los escenarios de uso identificados en B2.2.1.
- **Contenido aprobado:**
  - Se aprueban las diez necesidades `NEC-P-01` a `NEC-P-10`.
  - Se aprueban los siete actores `ACT-P-01` a `ACT-P-07` y sus responsabilidades generales.
  - Se aprueban los diez escenarios `ESC-P-01` a `ESC-P-10` como base conceptual de ingeniería.
  - La aprobación de necesidades no las convierte en requisitos implementables ni obliga a incluir todas las capacidades en la primera versión.
  - La aprobación de actores no define autenticación ni una matriz detallada de permisos. Los actores organizacionales se distinguen de los perfiles funcionales de acceso de DEC-GOB-020.
  - La aprobación de escenarios no aprueba todos sus detalles, interfaces, protocolos, tiempos, algoritmos ni comportamientos de seguridad.
  - Documentos aprobados: `docs/01-requisitos/README.md`, `docs/01-requisitos/README.md` y `docs/01-requisitos/README.md`, versión 0.2.
- **Justificación documentada:** Las necesidades, actores y escenarios fueron revisados individualmente por el responsable del proyecto y constituyen la base conceptual para derivar requisitos verificables. La aprobación preserva la distinción entre necesidades, hipótesis y requisitos.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-20.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Revisión individual en conversación con el responsable del proyecto; formalización en B2.2.2.
- **Referencias:** `docs/01-requisitos/README.md`; `docs/01-requisitos/README.md`; `docs/01-requisitos/README.md`; DEC-GOB-017 a DEC-GOB-021.
- **Condiciones y límites:** No aprueba requisitos `RF-###`, `RNF-###` o `RES-###`; no aprueba arquitectura, tecnologías, protocolos, prestaciones cuantitativas ni funciones de seguridad certificadas.

### DEC-GOB-017 — Seguridad industrial, responsabilidades y normativa

- **Asunto:** Funciones y responsabilidades de seguridad, proceso de evaluación de riesgos, normativa aplicable y estados seguros.
- **Contenido aprobado:**
  - ControlCore será responsable de las funciones de control y diagnóstico expresamente especificadas y validadas.
  - ControlCore no sustituirá automáticamente los sistemas de protección de las máquinas.
  - Las responsabilidades de makeAutomatic, los fabricantes de máquinas y los integradores deberán delimitarse documentalmente.
  - Se adoptará un proceso documentado de identificación de peligros, evaluación y reducción de riesgos.
  - Las normas aplicables se determinarán según las funciones, aplicaciones y mercados previstos. Se considerarán ISO 12100, IEC 60204-1, ISO 13849-1 e IEC 62061 cuando corresponda.
  - No se declarará conformidad ni certificación sin evidencias.
  - Los estados seguros dependerán del análisis de riesgos de cada aplicación. Deberán definirse las condiciones de transición, responsabilidades, recuperación y reinicio.
  - No se asumirá que detener un motor o cortar su alimentación constituye siempre una condición segura.
- **Justificación documentada:** El control de motores y actuadores puede producir movimiento y condiciones peligrosas. La delimitación de responsabilidades y el análisis de riesgos son condiciones previas para especificar funciones de seguridad y para evitar declaraciones de conformidad sin evidencia.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-20.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Respuestas a `PREG-P-01`, `PREG-P-02` y `PREG-P-03`, revisadas individualmente y formalizadas en B2.2.2.
- **Referencias:** `PREG-P-01`, `PREG-P-02`, `PREG-P-03`; `NEC-P-07`, `NEC-P-08`; `ESC-P-06`, `ESC-P-09`; `docs/03-seguridad-industrial/` (pendiente de desarrollo).
- **Condiciones y límites:** No define la arquitectura de seguridad, las funciones de seguridad concretas, los niveles de integridad o desempeño, los estados seguros de una aplicación específica ni la aplicabilidad definitiva de cada norma. No constituye certificación ni declaración de conformidad.

### DEC-GOB-018 — Aplicación objetivo, motores y entorno

- **Asunto:** Aplicación industrial objetivo, familias de motores y actuadores, y entorno de operación.
- **Contenido aprobado:**
  - ControlCore será una plataforma modular y genérica de control industrial, independiente de una máquina, fabricante o proceso específico.
  - El objetivo es la extensibilidad hacia motores DC, motores paso a paso, servomotores, motores AC y otros actuadores.
  - La extensibilidad no implica implementar ni validar todas las familias en la primera versión. El soporte inicial concreto permanece pendiente de definición.
  - El entorno objetivo es industrial real. El laboratorio podrá utilizarse para desarrollo y validación, pero las pruebas de laboratorio no bastarán por sí solas para autorizar el uso industrial.
  - Las condiciones cuantitativas y las normas aplicables se determinarán posteriormente.
- **Justificación documentada:** Define el contexto de aplicación sin seleccionar una máquina, una familia de motores ni una tecnología concreta, y evita confundir validación de laboratorio con aptitud industrial.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-20.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Respuestas a `PREG-P-04`, `PREG-P-05` y `PREG-P-06`, revisadas individualmente y formalizadas en B2.2.2.
- **Referencias:** `PREG-P-04`, `PREG-P-05`, `PREG-P-06`; `NEC-P-01`, `NEC-P-06`, `NEC-P-07`, `NEC-P-09`; `ESC-P-01`, `ESC-P-03`.
- **Condiciones y límites:** No selecciona la familia de motores o actuadores del primer incremento, las condiciones eléctricas, ambientales o de instalación cuantitativas, ni las normas aplicables.

### DEC-GOB-019 — Capacidades y exclusiones de la primera versión

- **Asunto:** Capacidades funcionales objetivo, exclusiones de la primera versión y nivel funcional inicial.
- **Contenido aprobado:**
  - Capacidades objetivo: control de motores y actuadores; supervisión; diagnóstico; configuración; integración externa; registro de eventos y datos.
  - El desarrollo será incremental, sin obligación de implementar todas las capacidades simultáneamente.
  - Se excluyen de la primera versión:
    - Soporte simultáneo de todas las familias de motores.
    - Control coordinado de múltiples ejes.
    - Algoritmos avanzados de optimización.
    - Integración con múltiples protocolos industriales.
    - Funciones de seguridad certificadas, mientras no exista el proceso de análisis y evaluación de conformidad correspondiente.
  - Las exclusiones no eliminan la obligación de evaluar y tratar los riesgos aplicables.
  - Nivel funcional inicial:
    - Configuración: establecer y consultar parámetros operativos.
    - Supervisión: consultar estados, variables y condiciones anormales.
    - Diagnóstico: identificar fallas detectables y facilitar su investigación.
  - Las interfaces, los algoritmos y las prestaciones permanecen pendientes.
- **Justificación documentada:** Delimita el alcance funcional inicial y evita implementar capacidades no autorizadas o declarar funciones de seguridad sin el proceso de conformidad correspondiente.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-20.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Respuestas a `PREG-P-07`, `PREG-P-08` y `PREG-P-09`, revisadas individualmente y formalizadas en B2.2.2.
- **Referencias:** `PREG-P-07`, `PREG-P-08`, `PREG-P-09`; `NEC-P-01` a `NEC-P-10`; `ESC-P-02`, `ESC-P-04`, `ESC-P-05`.
- **Condiciones y límites:** No define el alcance exacto del primer incremento implementable, las interfaces, los algoritmos ni las prestaciones cuantitativas. Las exclusiones no eliminan la evaluación de riesgos.

### DEC-GOB-020 — Integración, perfiles funcionales y registro de información

- **Asunto:** Integración con sistemas externos, perfiles funcionales de acceso y registro de información.
- **Contenido aprobado:**
  - Se utilizarán interfaces documentadas y una arquitectura independiente de protocolos específicos.
  - La integración con PLC, HMI, SCADA y otros sistemas industriales será progresiva. No implica compatibilidad inmediata con todos ellos.
  - Se aprueban tres perfiles funcionales de acceso:
    - Operador.
    - Técnico/Integrador.
    - Administrador técnico.
  - Los perfiles tendrán responsabilidades diferenciadas.
  - No se selecciona todavía el mecanismo de autenticación ni una matriz detallada de permisos.
  - Los controles de acceso no sustituyen las protecciones industriales.
  - Se registrará la siguiente información:
    - Eventos operativos.
    - Fallas y alarmas.
    - Cambios de configuración.
    - Información de diagnóstico.
  - Se utilizarán referencias temporales apropiadas. La retención, el almacenamiento y los mecanismos técnicos permanecen pendientes.
- **Justificación documentada:** Define el marco de integración y de acceso sin seleccionar protocolos, tecnologías de autenticación ni mecanismos de almacenamiento, y establece la información mínima que deberá poder registrarse.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-20.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Respuestas a `PREG-P-10`, `PREG-P-11` y `PREG-P-12`, revisadas individualmente y formalizadas en B2.2.2.
- **Referencias:** `PREG-P-10`, `PREG-P-11`, `PREG-P-12`; `NEC-P-02`, `NEC-P-03`, `NEC-P-06`, `NEC-P-09`; `ACT-P-01` a `ACT-P-07`; `ESC-P-04`, `ESC-P-05`, `ESC-P-08`.
- **Condiciones y límites:** Los perfiles funcionales son distintos de los actores organizacionales `ACT-P-01` a `ACT-P-07`; su asignación concreta y los permisos están pendientes. No selecciona protocolos, interfaces concretas, autenticación, retención ni almacenamiento.

### DEC-GOB-021 — Aceptación, validación y documentación

- **Asunto:** Criterios de aceptación, niveles de validación y documentación exigible.
- **Contenido aprobado:**
  - Se exigirán criterios objetivos, medibles y verificables para:
    - Funcionamiento.
    - Prestaciones.
    - Comportamiento ante fallas.
    - Reproducibilidad de pruebas.
    - Evidencia documental.
    - Evaluación de riesgos.
  - Los valores cuantitativos y los procedimientos específicos permanecen pendientes.
  - Se distinguen dos niveles de validación:
    - Banco de pruebas de ingeniería.
    - Validación en entorno industrial real.
  - La validación de laboratorio no sustituye la evaluación necesaria para autorizar el uso industrial.
  - Se entregarán cinco conjuntos de documentación:
    - Documentación técnica.
    - Instalación y puesta en servicio.
    - Operación.
    - Mantenimiento y diagnóstico.
    - Validación y conformidad.
  - La documentación será versionada y coherente con las capacidades realmente implementadas y validadas.
- **Justificación documentada:** Establece las condiciones de aceptación y la documentación mínima sin fijar valores, procedimientos ni formatos no definidos, y evita que la validación de laboratorio se presente como autorización industrial.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-20.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Respuestas a `PREG-P-13`, `PREG-P-14` y `PREG-P-15`, revisadas individualmente y formalizadas en B2.2.2.
- **Referencias:** `PREG-P-13`, `PREG-P-14`, `PREG-P-15`; `NEC-P-09`, `NEC-P-10`; todos los escenarios; `docs/05-validacion/` (pendiente de desarrollo).
- **Condiciones y límites:** No define los criterios cuantitativos, los procedimientos de prueba, el banco o máquina de referencia, los formatos documentales ni la aceptación de una aplicación industrial concreta.

Las decisiones DEC-GOB-016 a DEC-GOB-021 formalizan aprobaciones conceptuales. No constituyen requisitos concretos, arquitectura aprobada, selección tecnológica, certificación industrial ni autorización de implementación.

### DEC-GOB-022 — Alcance, evolución y primer incremento

- **Asunto:** Familia inicial de motores, extensibilidad, estrategia incremental y alcance funcional del primer incremento.
- **Contenido aprobado:**
  - **D01 —** La primera familia de motores es la de motores DC con escobillas.
  - **D04 —** La solución deberá ser extensible a varios motores; la implementación inicial considerará un solo motor.
  - **D12 —** La validación se realizará primero en laboratorio y posteriormente mediante un piloto industrial.
  - **D13 —** La implementación será incremental.
  - **D24 —** Se mantendrá el alcance objetivo de la primera versión, distribuido en incrementos verificables.
  - **D25 —** El primer incremento comprenderá un motor DC, arranque y parada, control por PWM, regulación de velocidad, inversión de giro, medición de velocidad y control en lazo abierto y cerrado.
- **Justificación documentada:** Delimita el primer alcance implementable y la estrategia de evolución sin seleccionar hardware, electrónica de potencia, sensores ni prestaciones cuantitativas. Es coherente con `DEC-GOB-018` y `DEC-GOB-019`, que aprobaron la extensibilidad y el desarrollo incremental, y resuelve conceptualmente la familia inicial que `DEC-GOB-018` había dejado pendiente.
- **Estado:** Aprobada — alcance conceptual.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisiones `D01`, `D04`, `D12`, `D13`, `D24` y `D25` adoptadas en la sesión de B2.3 y formalizadas en este bloque.
- **Referencias:** `D01`, `D04`, `D12`, `D13`, `D24`, `D25`; `DEC-GOB-018`, `DEC-GOB-019`, `DEC-GOB-021`; `NEC-P-01`, `NEC-P-04`, `NEC-P-07`; `ESC-P-02`, `ESC-P-03`.
- **Condiciones y límites:** No selecciona modelo de motor, tensión, corriente, potencia, electrónica de potencia, sensor de velocidad, plataforma de control ni parámetros cuantitativos. No define medidas de protección ni estados seguros. La validación en laboratorio y el piloto industrial no autorizan por sí solos el uso industrial. No autoriza la implementación.

### DEC-GOB-023 — Control de movimiento y adquisición

- **Asunto:** Funciones de control, regulación de velocidad, adquisición y ajuste del controlador.
- **Contenido aprobado:**
  - **D02 —** El alcance comprende arranque, parada, PWM, inversión de giro y transiciones controladas.
  - **D03 —** El control podrá operar en lazo abierto y en lazo cerrado.
  - **D05 —** Se supervisarán velocidad, dirección, tensión, corriente, temperatura y anomalías.
  - **D26 —** La estructura de algoritmos será extensible; el primer algoritmo implementado será PI.
  - **D27 —** La salida del PI incorporará limitación y anti-windup.
  - **D28 —** La interfaz de adquisición será compatible con distintos sensores de velocidad.
  - **D29 —** El filtrado de la velocidad medida será configurable.
  - **D31 —** Las rampas de aceleración y desaceleración serán configurables.
  - **D32 —** La inversión de giro será configurable y estará condicionada por la evaluación de riesgos.
  - **D33 —** Los límites de velocidad serán configurables, validados y sujetos a permisos.
  - **D34 —** La transición entre lazo abierto y lazo cerrado será supervisada.
  - **D35 —** El ajuste del PI podrá ser manual y asistido, con validación.
- **Justificación documentada:** Define el comportamiento conceptual de control y adquisición necesario para el primer incremento y para la evolución del producto, sin fijar algoritmos concretos, parámetros ni tecnología. Se apoya en `D25` y en las capacidades aprobadas en `DEC-GOB-019`.
- **Estado:** Aprobada — alcance conceptual.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisiones `D02`, `D03`, `D05`, `D26`, `D27`, `D28`, `D29`, `D31`, `D32`, `D33`, `D34` y `D35` adoptadas en la sesión de B2.3 y formalizadas en este bloque.
- **Referencias:** `D02`, `D03`, `D05`, `D26`, `D27`, `D28`, `D29`, `D31`, `D32`, `D33`, `D34`, `D35`; `DEC-GOB-019`; `DEC-GOB-022`; `NEC-P-01`, `NEC-P-02`; `ESC-P-03`, `ESC-P-04`.
- **Condiciones y límites:** No selecciona tipo de sensor, frecuencia de PWM, frecuencia de muestreo, ganancias, rangos de filtro o de rampa, límites de velocidad, procedimiento de ajuste ni criterios cuantitativos. Las respuestas y transiciones condicionadas por riesgos o permisos permanecen sujetas a las decisiones y análisis correspondientes. No autoriza la implementación.

### DEC-GOB-024 — Supervisión, fallas, alarmas y recuperación

- **Asunto:** Detección de fallas, alarmas, respuestas diferenciadas, supervisión temporal y recuperación.
- **Contenido aprobado:**
  - **D06 —** Se detectarán fallas, se generarán alarmas y se registrarán eventos. El diagnóstico causal automatizado no forma parte del alcance inicial.
  - **D07 —** Las respuestas ante fallas serán diferenciadas según los riesgos identificados.
  - **D11 —** La recuperación después de interrupciones será configurable y estará condicionada por los riesgos.
  - **D17 —** La respuesta ante pérdida de comunicaciones será configurable y estará condicionada por los riesgos.
  - **D30 —** La respuesta ante pérdida de realimentación estará condicionada por los riesgos.
  - **D38 —** Se dispondrá de watchdog, detección de fallas internas y recuperación condicionada por los riesgos.
  - **D46 —** La gestión de errores de comunicación será configurable.
  - **D47 —** La ejecución será determinista, con prioridades y supervisión temporal.
  - **D48 —** Los incumplimientos temporales se tratarán según su criticidad y los riesgos.
  - **D51 —** La recuperación tras pérdida de alimentación será supervisada.
  - **D54 —** Se realizará un autodiagnóstico supervisado antes de habilitar el motor.
  - **D55 —** Los comandos serán validados integralmente.
  - **D56 —** Las alarmas se clasificarán por severidad, con reconocimiento y condiciones de restablecimiento.
  - **D57 —** Se conservará un historial auditable de alarmas.
- **Justificación documentada:** Establece el tratamiento conceptual de condiciones anormales y recuperación, preservando la dependencia del análisis de riesgos y evitando declarar funciones de seguridad o estados seguros no aprobados. Es coherente con `DEC-GOB-017`, `DEC-GOB-019` y `DEC-GOB-021`.
- **Estado:** Aprobada — alcance conceptual.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisiones `D06`, `D07`, `D11`, `D17`, `D30`, `D38`, `D46`, `D47`, `D48`, `D51`, `D54`, `D55`, `D56` y `D57` adoptadas en la sesión de B2.3 y formalizadas en este bloque.
- **Referencias:** `D06`, `D07`, `D11`, `D17`, `D30`, `D38`, `D46`, `D47`, `D48`, `D51`, `D54`, `D55`, `D56`, `D57`; `DEC-GOB-017`, `DEC-GOB-019`, `DEC-GOB-021`; `NEC-P-03`, `NEC-P-07`, `NEC-P-08`; `ESC-P-06`, `ESC-P-09`.
- **Condiciones y límites:** No define estados seguros, umbrales, tiempos de reacción, prioridades de parada, niveles de integridad o desempeño, algoritmos de diagnóstico, cobertura diagnóstica ni procedimientos de recuperación. No se asume que detener el motor o cortar su alimentación sea siempre seguro. Las respuestas condicionadas por riesgos permanecen abiertas hasta el análisis correspondiente. No autoriza la implementación.

### DEC-GOB-025 — Operación, mando y estados

- **Asunto:** Controles locales, interfaz desde computador, operación autónoma, supervisión remota, arranque y arbitraje de comandos.
- **Contenido aprobado:**
  - **D08 —** Se dispondrá de controles físicos locales y de una interfaz desde computador.
  - **D18 —** Se contempla operación autónoma y supervisión remota, con arbitraje de comandos.
  - **D37 —** El arranque será supervisado.
  - **D49 —** El comportamiento se organizará mediante una máquina de estados supervisada.
  - **D50 —** Los comandos serán arbitrados de forma supervisada.
- **Justificación documentada:** Define el marco conceptual de operación y mando sin seleccionar interfaces, tecnologías ni políticas de prioridad. Se relaciona con los perfiles funcionales de `DEC-GOB-020` y con el tratamiento de fallas de `DEC-GOB-024`.
- **Estado:** Aprobada — alcance conceptual.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisiones `D08`, `D18`, `D37`, `D49` y `D50` adoptadas en la sesión de B2.3 y formalizadas en este bloque.
- **Referencias:** `D08`, `D18`, `D37`, `D49`, `D50`; `DEC-GOB-020`, `DEC-GOB-024`; `NEC-P-02`, `NEC-P-07`; `ESC-P-03`, `ESC-P-04`, `ESC-P-09`.
- **Condiciones y límites:** No define tipos de controles locales, interfaz de computador, protocolos, prioridades de mando, política de arbitraje, estados, transiciones ni funciones de seguridad. No autoriza la implementación.

### DEC-GOB-026 — Configuración, persistencia, registros y acceso

- **Asunto:** Configuración validada, persistencia de parámetros, eventos y registros, tiempo, retención, integridad, auditoría, acceso y exportación.
- **Contenido aprobado:**
  - **D09 —** Se conservarán eventos y variables operativas.
  - **D14 —** La configuración avanzada de parámetros será validada.
  - **D15 —** Se dispondrá de perfiles de operador, técnico/integrador y administrador, con autenticación y auditoría.
  - **D36 —** Los parámetros se conservarán con integridad y recuperación.
  - **D39 —** Los registros diagnósticos incluirán contexto e historial.
  - **D40 —** Se dispondrá de reloj interno, con sincronización externa opcional y detección de cambios horarios.
  - **D41 —** La retención será configurable y se gestionará el almacenamiento lleno.
  - **D42 —** Los registros contarán con integridad, auditoría y control de acceso.
  - **D43 —** La exportación será manual y automática, mediante formatos documentados.
- **Justificación documentada:** Define la información y las condiciones de acceso que deben conservarse para operación, diagnóstico y auditoría, sin seleccionar mecanismos técnicos. Es coherente con `DEC-GOB-020` y `DEC-GOB-021`.
- **Estado:** Aprobada — alcance conceptual.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisiones `D09`, `D14`, `D15`, `D36`, `D39`, `D40`, `D41`, `D42` y `D43` adoptadas en la sesión de B2.3 y formalizadas en este bloque.
- **Referencias:** `D09`, `D14`, `D15`, `D36`, `D39`, `D40`, `D41`, `D42`, `D43`; `DEC-GOB-020`, `DEC-GOB-021`; `NEC-P-03`, `NEC-P-05`, `NEC-P-09`; `ESC-P-05`, `ESC-P-07`, `ESC-P-10`.
- **Condiciones y límites:** No selecciona mecanismo de autenticación, matriz de permisos, períodos de retención, tecnología de almacenamiento, formatos de registro o exportación, fuente de reloj ni protocolo de sincronización. Los controles de acceso no sustituyen las protecciones industriales. No autoriza la implementación.

### DEC-GOB-027 — Diagnóstico, mantenimiento y actualización de firmware

- **Asunto:** Diagnóstico, mantenimiento, actualización verificable y recuperación del firmware.
- **Contenido aprobado:**
  - **D16 —** Se contemplan diagnóstico, mantenimiento y actualizaciones controladas y recuperables.
  - **D52 —** La actualización del firmware será verificable y recuperable.
  - **D53 —** Se dispondrá de diagnóstico integral del firmware.
- **Justificación documentada:** Define las condiciones conceptuales de mantenibilidad y actualización sin seleccionar mecanismos ni tecnologías. Se relaciona con la detección de fallas de `DEC-GOB-024` y con la documentación de `DEC-GOB-021`.
- **Estado:** Aprobada — alcance conceptual.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisiones `D16`, `D52` y `D53` adoptadas en la sesión de B2.3 y formalizadas en este bloque.
- **Referencias:** `D16`, `D52`, `D53`; `DEC-GOB-020`, `DEC-GOB-021`, `DEC-GOB-024`; `NEC-P-05`, `NEC-P-10`; `ESC-P-07`, `ESC-P-10`.
- **Condiciones y límites:** No define transporte de actualización, gestor de arranque, firma, verificación criptográfica, mecanismo de reversión, cobertura diagnóstica ni procedimientos de mantenimiento. El diagnóstico causal automatizado continúa excluido del alcance inicial conforme a `D06`. No autoriza la implementación.

### DEC-GOB-028 — Interfaces, modularidad y simulación

- **Asunto:** Interfaces externas, separación entre control y potencia, modularidad, simulación y versionado de interfaces.
- **Contenido aprobado:**
  - **D10 —** Las interfaces externas estarán documentadas; la integración industrial funcional no será obligatoria inicialmente.
  - **D19 —** Se separarán la lógica de control y la electrónica de potencia; los parámetros eléctricos quedan por definir.
  - **D20 —** Se podrá simular el motor, las variables físicas, las anomalías y las interfaces.
  - **D21 —** El simulador será independiente y dispondrá de interfaces equivalentes a las del hardware físico.
  - **D44 —** Las interfaces serán desacopladas, documentadas y verificables.
  - **D45 —** Las interfaces dispondrán de versionado y compatibilidad.
- **Justificación documentada:** Establece principios conceptuales de modularidad, simulación y evolución de interfaces sin aprobar una arquitectura ni seleccionar protocolos. Se relaciona con `DEC-GOB-020` y con la estrategia de verificación de `DEC-GOB-029`.
- **Estado:** Aprobada — alcance conceptual.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisiones `D10`, `D19`, `D20`, `D21`, `D44` y `D45` adoptadas en la sesión de B2.3 y formalizadas en este bloque.
- **Referencias:** `D10`, `D19`, `D20`, `D21`, `D44`, `D45`; `DEC-GOB-017`, `DEC-GOB-019`, `DEC-GOB-020`; `NEC-P-04`, `NEC-P-06`, `NEC-P-10`; `ESC-P-01`, `ESC-P-02`, `ESC-P-08`.
- **Condiciones y límites:** No aprueba arquitectura de hardware, firmware o software, ni protocolos, capas físicas, formatos de datos, tecnología de simulación o criterios de equivalencia. La separación de `D19` es conceptual y no define aislamiento, protecciones ni parámetros eléctricos. No autoriza la implementación.

### DEC-GOB-029 — Verificación, evidencia y cierre de incrementos

- **Asunto:** Pruebas, validación, cobertura, trazabilidad de evidencias y gestión de cambios.
- **Contenido aprobado:**
  - **D22 —** Se realizarán pruebas unitarias, de integración y de sistema, incluyendo simulación de fallas.
  - **D23 —** El cierre de cada incremento requerirá implementación, documentación, trazabilidad, riesgos, pruebas, evidencias y aprobación.
  - **D58 —** Se realizarán pruebas automatizadas en simulación y pruebas físicas controladas.
  - **D59 —** La validación será automática, con evidencias trazables y revisión de anomalías.
  - **D60 —** La cobertura de pruebas se basará en requisitos y riesgos.
  - **D61 —** Se mantendrá trazabilidad entre requisitos, riesgos, pruebas, resultados y evidencias.
  - **D62 —** La gestión de cambios incluirá análisis de impacto, riesgos y regresión.
- **Justificación documentada:** Define el marco conceptual de verificación y cierre sin fijar herramientas, procedimientos ni umbrales. Es coherente con `DEC-GOB-021` y con la metodología de definición de terminado.
- **Estado:** Aprobada — alcance conceptual.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisiones `D22`, `D23`, `D58`, `D59`, `D60`, `D61` y `D62` adoptadas en la sesión de B2.3 y formalizadas en este bloque.
- **Referencias:** `D22`, `D23`, `D58`, `D59`, `D60`, `D61`, `D62`; `DEC-GOB-021`; `NEC-P-09`, `NEC-P-10`; todos los escenarios aprobados en `DEC-GOB-016`.
- **Condiciones y límites:** No define herramientas, umbrales de cobertura, procedimientos de prueba, valores de aceptación, banco o máquina de referencia, formatos de evidencia ni criterios de aprobación de una aplicación industrial concreta. La aprobación de cierre de cada incremento corresponde al responsable del proyecto. No autoriza la implementación.

### DEC-GOB-030 — Cierre de las decisiones conceptuales

- **Asunto:** Cierre de la fase de decisiones conceptuales, revisión de coherencia y preparación de la formalización documental.
- **Contenido aprobado:**
  - **D63 —** Se cierran las decisiones conceptuales, se revisan su coherencia y redundancias y se prepara su formalización documental.
- **Justificación documentada:** La consolidación permite preservar la trazabilidad de las 63 decisiones, evitar duplicaciones y establecer una base documental revisable antes de derivar requisitos concretos. No crea decisiones técnicas nuevas.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-10-20 — fecha de formalización.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Decisión `D63` adoptada en la sesión de B2.3; formalización documental en este bloque.
- **Referencias:** `D01` a `D63`; `DEC-GOB-022` a `DEC-GOB-029`; `docs/06-decisiones/registro-decisiones.md`.
- **Condiciones y límites:** El cierre es documental y conceptual. No aprueba arquitectura, requisitos concretos, tecnologías, protocolos ni implementación. No resuelve las cuestiones técnicas que permanecen abiertas. La formalización documental queda sujeta a revisión y aprobación del responsable del proyecto.

Las decisiones DEC-GOB-022 a DEC-GOB-030 consolidan decisiones conceptuales. No constituyen requisitos concretos, arquitectura aprobada, selección tecnológica, certificación industrial ni autorización de implementación. Su matriz completa de correspondencia con `D01` a `D63` se encuentra en `docs/06-decisiones/registro-decisiones.md`.

### DEC-GOB-031 — Aprobación de requisitos B2.6

- **Asunto:** Aprobación expresa de los 13 requisitos clasificados como listos en B2.5.
- **Contenido aprobado:**
  - Se aprueban en versión 1.0 los requisitos `RF-001`, `RF-002`, `RF-022`, `RF-023`, `RF-024`, `RF-026` y `RES-001` a `RES-007`.
  - La aprobación se basa en la consolidación B2.5 y en la revisión de los 39 candidatos.
  - Se conservan los pendientes técnicos registrados en cada ficha.
  - La prioridad permanece **Pendiente de determinar** conforme a B2.4-D03 y B2.5-77; esta aprobación no la asigna.
  - Los 26 requisitos restantes permanecen en estado **Propuesto**.
- **Justificación documentada:** Los 13 requisitos disponen de descripción y criterio de aceptación objetivos en el nivel cualitativo. La revisión B2.5 los clasificó como listos para revisión formal. El responsable del proyecto aprobó expresamente su uso como base de diseño y verificación.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Aprobación expresa durante B2.6; consolidación previa en `docs/06-decisiones/consolidacion-decisiones-B2.5.md`.
- **Referencias:** `docs/01-requisitos/requisitos-funcionales.md` (v0.4); `docs/01-requisitos/restricciones-sistema.md` (v0.4); `docs/06-decisiones/consolidacion-decisiones-B2.5.md`; `docs/06-decisiones/decisiones-tecnicas-pendientes.md`.
- **Condiciones y límites:** La aprobación conserva los pendientes técnicos y la prioridad pendiente. No declara conformidad industrial, no acepta riesgos y no autoriza energización, pruebas físicas ni implementación de hardware, firmware o software.

### DEC-GOB-032 — Plan maestro de desarrollo

- **Asunto:** Plan maestro de desarrollo de ControlCore.
- **Contenido aprobado:**
  - Se aprueban las seis fases y los 38 bloques B1–B38 definidos en `docs/07-roadmap/plan-maestro.md`, con objetivo, dependencias, entregable y criterio de cierre.
  - Se aprueba el desarrollo virtual primero, con emulación física determinista, parametrizable y reproducible.
  - Se aprueban la separación entre controlador, drivers, transportes y dispositivos, y la reutilización de lógica y drivers compatibles en la transición física.
  - La seguridad, la trazabilidad y la verificación son transversales.
  - Los parámetros virtuales no constituyen límites industriales aprobados y la validación virtual no sustituye la validación física.
  - B1 queda completado; B2 continúa en curso con 13 requisitos aprobados y 26 candidatos. (Actualizado por DEC-GOB-033: B2–B5 cerrados y 39 requisitos aprobados.)
- **Justificación documentada:** El plan ordena el desarrollo incremental, permite concurrencia según dependencias y conserva los pendientes técnicos agrupados G1–G9.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Origen:** Aprobación expresa del plan maestro durante B2.6/planificación.
- **Referencias:** `docs/07-roadmap/plan-maestro.md`; `docs/07-roadmap/plan-maestro.md`; `docs/06-decisiones/decisiones-tecnicas-pendientes.md`.
- **Condiciones y límites:** No selecciona tecnologías, componentes, protocolos ni plataformas. No autoriza implementación, energización ni pruebas físicas. No declara conformidad industrial.

### DEC-GOB-033 — Formalización de aprobaciones y cierre documental B2–B5

- **Asunto:** Aprobación del conjunto técnico y de requisitos de B2–B5 y cierre documental de los bloques.
- **Contenido aprobado:**
  - Se aprueban P-B35-01 a P-B35-23, incluidas las propuestas cuantitativas, la escala 4 × 4, los mecanismos de configuración, acceso, persistencia, comunicaciones y evidencia, y la aprobación en un acto de P-B35-22. P-B35-23 conserva el hardware físico para B22.
  - Se aprueban RF-001 a RF-027 y RNF-001 a RNF-005 en el nivel y versión registrados. La consolidación técnica de RF-001, RF-002, RF-022, RF-023, RF-024 y RF-026 se aprueba en versión 1.1.
  - Se incorporan formalmente SR-001 a SR-014 en versión 1.0 como requisitos de seguridad aprobados, sin atribución PL/SIL.
  - Se conservan las siete restricciones RES-001 a RES-007 en versión 1.0.
  - Se aprueban los criterios de aceptación y la estrategia de validación.
  - Se declaran cumplidas las condiciones formales y cerrados documentalmente B2–B5. B6 queda preparado y no autorizado.
- **Justificación documentada:** Los valores aprobados son parámetros del banco virtual configurable; las decisiones resuelven las 23 entradas pendientes; los requisitos disponen de criterios verificables y trazabilidad. La aprobación no sustituye la verificación ni la evaluación de riesgos.
- **Estado:** Aprobada.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Referencias:** `docs/06-decisiones/decisiones-tecnicas-pendientes.md` (v1.0); `docs/05-validacion/criterios-aceptacion.md` (v1.0); `docs/03-seguridad-industrial/requisitos-seguridad.md` (v1.0); registros de requisitos.
- **Condiciones y límites:** PostgreSQL permanece fuera del ciclo de control; el controlador es autónomo; las protecciones críticas son independientes; no se confirma una parada sin realimentación válida. Se conservan pendientes de hardware (B22), cobertura diagnóstica, PL/SIL, evaluación inicial y residual de riesgos y validación física. No autoriza implementación, energización ni pruebas físicas.

### ADR-001 — Tecnologías y plataformas de referencia

- **Asunto:** lenguajes, bibliotecas, plataformas y modo de operación.
- **Contenido aprobado:** C++20, CMake y pybind11; Python, FastAPI, REST y WebSocket; React, TypeScript y SQLite; GoogleTest, pytest, Vitest y Playwright; macOS ARM64 y Debian ARM64/x86-64; funcionamiento local autónomo sin dependencias operativas de nube o IA.
- **Justificación documentada:** núcleo determinista y portable, servicios locales y interfaz desacoplada con herramientas verificables.
- **Estado:** Aprobada — arquitectura.
- **Sustitución posterior (2026-12-06):** SQLite sustituido por PostgreSQL como persistencia central, fuera del camino de control. El contenido original se conserva como registro histórico.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic.
- **Referencias:** `docs/06-decisiones/registro-decisiones.md`; `docs/02-arquitectura/arquitectura-general.md`.
- **Condiciones y límites:** no selecciona versiones, dependencias, microcontrolador, RTOS, electrónica ni componentes. No autoriza implementación.

### ADR-002 — Arquitectura por capas y contratos versionados

- **Asunto:** estructura general y límites entre componentes.
- **Contenido aprobado:** capas L0–L4; núcleo portable independiente del emulador, sistema operativo e interfaz; separación HAL, drivers, transportes y dispositivos mediante contratos versionados; acceso exclusivo por interfaces de dispositivo; ejecución conjunta o separada.
- **Justificación documentada:** reduce acoplamiento, permite sustituir emulación por hardware y conserva contratos verificables.
- **Estado:** Aprobada — arquitectura.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto.
- **Referencias:** `docs/02-arquitectura/arquitectura-general.md`; `docs/02-arquitectura/interfaces-comunicaciones.md`.
- **Condiciones y límites:** no implementa interfaces ni selecciona componentes.

### ADR-003 — Tiempo virtual determinista y simulación multirritmo

- **Asunto:** modelo temporal, integración numérica y reproducibilidad.
- **Contenido aprobado:** reloj virtual determinista; RK4 de paso fijo sujeto a estabilidad y convergencia; planificación multirritmo; unidades SI y semillas reproducibles; modos tiempo real, acelerado, pausado y paso a paso.
- **Justificación documentada:** repetibilidad de escenarios y separación entre física y tiempo de pared.
- **Estado:** Aprobada — arquitectura.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto.
- **Referencias:** `docs/04-modulos/diseno-tecnico.md`.
- **Condiciones y límites:** periodos, tolerancias y criterios concretos son propuestas pendientes (P-B35-03 y P-B35-04).

### ADR-004 — Emulación de periféricos y primer protocolo industrial

- **Asunto:** alcance de emulación y protocolo inicial.
- **Contenido aprobado:** GPIO, PWM, ADC, encoder, UART, SPI e I²C; Modbus RTU sobre RS-485; drivers y perfiles basados en especificaciones de fabricantes; motor DC con escobillas parametrizable con dinámica eléctrica, mecánica y térmica.
- **Justificación documentada:** interfaces representativas del hardware real y validación de drivers antes de la transición física.
- **Estado:** Aprobada — arquitectura.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto.
- **Referencias:** `docs/02-arquitectura/interfaces-comunicaciones.md`; `docs/04-modulos/diseno-tecnico.md`.
- **Condiciones y límites:** no selecciona periféricos, transceptores, motores ni componentes.

### ADR-005 — Separación control-supervisión-protección y máquina de estados

- **Asunto:** responsabilidades de control y seguridad funcional del software.
- **Contenido aprobado:** control, supervisión y protecciones independientes; máquina de estados determinista; prioridades derivadas de riesgos; protecciones no anulables por comandos ordinarios; restablecimiento condicionado.
- **Justificación documentada:** evita que una falla del control elimine la detección y la actuación.
- **Estado:** Aprobada — arquitectura.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto.
- **Referencias:** `docs/02-arquitectura/arquitectura-firmware.md`; `docs/03-seguridad-industrial/analisis-riesgos.md`.
- **Condiciones y límites:** no declara que el software sea protección de seguridad suficiente ni atribuye nivel de integridad.

### ADR-006 — Configuración versionada, permisos, auditoría e integridad

- **Asunto:** gestión de configuración y trazabilidad.
- **Contenido aprobado:** configuración versionada y validada; permisos por perfil; auditoría de cambios; integridad y recuperación; pérdida y recuperación de alimentación sin arranques inesperados.
- **Justificación documentada:** evita cambios no autorizados, corrupción silenciosa y reanudaciones peligrosas.
- **Estado:** Aprobada — arquitectura.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto.
- **Referencias:** `docs/02-arquitectura/interfaces-comunicaciones.md`; `docs/04-modulos/diseno-tecnico.md`.
- **Condiciones y límites:** mecanismos concretos de autenticación, retención e integridad pendientes (P-B35-14 a P-B35-16).

### ADR-007 — Estrategia de verificación y trazabilidad

- **Asunto:** verificación automatizada, escenarios y evidencia.
- **Contenido aprobado:** GoogleTest, pytest, Vitest y Playwright; escenarios reproducibles; trazabilidad requisito-prueba-evidencia; separación entre validación virtual y física; evidencia conforme a RES-005.
- **Justificación documentada:** permite demostrar comportamiento y conservar evidencia verificable sin confundir simulación con validación industrial.
- **Estado:** Aprobada — arquitectura.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto.
- **Referencias:** `docs/05-validacion/estrategia-pruebas.md`; `docs/05-validacion/criterios-aceptacion.md`.
- **Condiciones y límites:** no autoriza pruebas físicas ni declara pruebas ejecutadas.

### ADR-008 — Resolución integrada de dependencias G1–G9

- **Asunto:** tratamiento conjunto de las dependencias técnicas de B2–B5.
- **Contenido aprobado:** G1 perfiles de fabricante; G2 PI, rampas, encoder y muestreo; G3 umbrales, histéresis y tiempos; G4 estados y prioridades de riesgo; G5 independencia de protecciones; G6 comunicaciones y timeouts; G7 configuración, permisos, auditoría e integridad; G8 recuperación de alimentación; G9 verificación y trazabilidad.
- **Justificación documentada:** las dependencias se tratan conjuntamente para evitar decisiones incompatibles.
- **Estado:** Aprobada — arquitectura.
- **Fecha de aprobación:** 2026-12-06.
- **Autoridad:** Responsable del proyecto.
- **Referencias:** `docs/06-decisiones/registro-decisiones.md`.
- **Condiciones y límites:** valores cuantitativos, escala de riesgos, independencia de protecciones y hardware físico permanecen pendientes. No acepta riesgos ni declara conformidad.

## 5. Estado de los documentos de gobierno

En el momento de la incorporación inicial de este registro, los cinco documentos sustantivos de gobierno se encontraban en estado **Propuesta para aprobación**.

El 2026-10-19, el responsable del proyecto aprobó formalmente los cinco documentos en versión 0.1 mediante DEC-GOB-009. La aprobación quedó registrada conforme a `docs/00-gobierno/metodologia-diseno.md` (sección 24), con versión, fecha y autoridad.

| Documento | Versión | Estado |
|---|---|---|
| `docs/00-gobierno/vision-producto.md` | 0.1 | Aprobado |
| `docs/00-gobierno/principios-ingenieria.md` | 0.1 | Aprobado |
| `docs/00-gobierno/metodologia-diseno.md` | 0.1 | Aprobado |
| `docs/00-gobierno/criterios-calidad.md` | 0.1 | Aprobado |
| `docs/00-gobierno/definicion-de-terminado.md` | 0.1 | Aprobado |

## 6. Identificadores y decisiones futuras

El prefijo **DEC-GOB** queda reservado para reglas y decisiones de gobierno, de gestión de requisitos, de alcance conceptual y de comportamiento conceptual del producto aprobadas por el responsable del proyecto. El prefijo **ADR** queda reservado para decisiones arquitectónicas y técnicas futuras.

Las decisiones DEC-GOB-022 a DEC-GOB-030 no son ADR: describen alcance y comportamiento conceptual, no una arquitectura seleccionada, un componente, un protocolo ni una tecnología de implementación. Las decisiones arquitectónicas y técnicas que se adopten en bloques posteriores deberán registrarse con su propio identificador, su justificación y su estado de aprobación. No deberán incorporarse a este registro como confirmadas sin una decisión expresa del responsable del proyecto.

Las 60 decisiones de B2.4 se consolidan en `docs/06-decisiones/consolidacion-decisiones-B2.4.md` con referencias `B2.4-D01` a `B2.4-D60`. No reciben identificadores `DEC-GOB` adicionales: son criterios técnicos y metodológicos cuya consolidación es documental y no selecciona arquitectura, tecnología ni componente.

Las 79 decisiones de B2.5 se consolidan en `docs/06-decisiones/consolidacion-decisiones-B2.5.md` con referencias `B2.5-01` a `B2.5-79`. Fueron aprobadas por el responsable del proyecto: `B2.5-01` a `B2.5-19` individualmente y `B2.5-20` a `B2.5-79` íntegramente en su opción C. No reciben identificadores `DEC-GOB` adicionales: son criterios de ingeniería cuya consolidación es documental, no aprueban requisitos y no seleccionan arquitectura, tecnología ni componente.

Las decisiones arquitectónicas de B3–B5 se registran como `ADR-001` a `ADR-008` y se consolidan en `docs/06-decisiones/registro-decisiones.md`. Su registro inicial no aprobaba los documentos que las desarrollan; la aprobación posterior de P-B35-01 a P-B35-23 y del cierre B2–B5 se registra en DEC-GOB-033. No autoriza implementación.

Las 23 decisiones P-B35-01 a P-B35-23 fueron aprobadas por DEC-GOB-033. No crean una nueva familia formal: son decisiones técnicas de B3–B5 consolidadas en `decisiones-tecnicas-pendientes.md`.

Los asuntos pendientes se mantienen en `docs/06-decisiones/decisiones-tecnicas-pendientes.md`, en el conjunto único `docs/06-decisiones/decisiones-tecnicas-pendientes.md` y en `docs/07-roadmap/plan-maestro.md`.

`DEC-B22-001` registra la propuesta reformulada v0.3 de B22: catálogo operativo de equipos para las siete familias y 16 variantes, requisitos de compatibilidad, componentes propios/externos y validación modular HIL/bancos compartidos/instalaciones externas. La BOM contiene solo adquisiciones justificadas (bienes base, condicionales y servicios). **Aprobada v0.3 por el responsable del proyecto (mandato 2026-12-06).** La aprobación no autoriza compras, energización, pruebas físicas ni inicio de B23.

`DEC-B24-001` registra la separación entre los alcances software y físicos de B24, B25 y B27, la frontera HIL, la definición única del mapa de proceso, las reglas compartidas de watchdog/comandos, la extensión opcional de dirección en HAL y la corrección demostrada de la parada externa de `FamilyBench`. Los alcances físicos permanecen suspendidos. Documento: `docs/06-decisiones/decision-B24-001-alcance-software-firmware.md`.

`DEC-B40-001` formaliza la arquitectura del módulo de reportes e históricos B40: adquisición desacoplada, persistencia PostgreSQL propiedad de la API, cuatro contratos `controlcore.*`, motor determinista de consultas e indicadores, interfaz operativa y exportaciones CSV/PDF. **B40.0–B40.6 completados técnicamente y Fase VIII cerrada técnicamente, pendientes de aceptación formal.** Documento: `docs/06-decisiones/decision-B40-001-modulo-reportes.md`.

---

**ControlCore — makeAutomatic**  
*Ingeniería, automatización y desarrollo de soluciones industriales.*

## 7. Decisión de fase virtual integral

`DEC-B21-002` reabre B14–B21 en alcance multifamilia, reordena el alcance virtual de B33–B38 antes de B22 y suspende B22–B32. Conserva las evidencias previas y los identificadores. La decisión no aprueba B22 ni autoriza compras o energización. Ampliación 2026-12-06: la Fase III-B queda cerrada en alcance virtual tras resolver microstepping de 2 fases, precisión ≤5 % de inducción/síncrona/SRM y capacidades virtuales PROFINET/OPC UA. Documento: `docs/06-decisiones/decision-B21-002-fase-virtual-integral.md`.

`DEC-CC-PROD-001` registra la propuesta de despliegue AWS de referencia (EC2 `t4g.small` + Caddy + Prometheus + RDS PostgreSQL 18.7 privado, Terraform, SSM, Secrets Manager, S3 y CloudWatch; ≈30,67 USD/mes). Los artefactos están validados con `terraform validate` y un plan de 47 recursos, pero **no se aprovisionó nada**. La imagen se construyó y ejecutó con PostgreSQL 18.7 en red aislada; `apply`, DNS y TLS público quedan pendientes de autorización. Documento: `docs/06-decisiones/decision-CC-PROD-001-despliegue-aws.md`.

`DEC-CC-PROD-002` registra la infraestructura local Terraform + Ansible para una instancia única ARM64 Debian 13, PostgreSQL local sobre un segundo EBS gp3 cifrado con conservación independiente, sin RDS, NAT Gateway ni balanceador, y acceso administrativo por SSM. Sustituye la topología de despliegue de `DEC-CC-PROD-001` para esta etapa sin reabrir el núcleo computacional. Validación exclusivamente local con proveedores simulados y contratos Ansible; **sin `plan`/`apply` y con cero llamadas a AWS**. Documento: `docs/06-decisiones/decision-CC-PROD-002-infraestructura-terraform-ansible.md`.
