# Asuntos de decisión — ControlCore

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Tipo de proyecto:** Desarrollo de producto industrial comercial  
**Documento:** Registro de asuntos de decisión  
**Versión:** 0.7
**Estado:** Registro de asuntos de decisión — B2.1, B2.2.1 y B2.3 resueltos; B2.4–B5 aprobados por DEC-GOB-033; 39 requisitos y 14 SR aprobados; pendientes físicos conservados
**Fase:** Ingeniería de requisitos
**Fecha de revisión:** 2026-12-06
**Aprobación:** No aplica — registro de asuntos de decisión

---

## 1. Propósito

Este documento registra los asuntos que requirieron una decisión del responsable del proyecto durante B2.1, B2.2.1, B2.3, B2.4 y B2.5, sus resoluciones y las preguntas técnicas que permanecen abiertas.

Conserva las alternativas consideradas y la trazabilidad hacia el registro formal de decisiones.

## 2. Alcance

Este registro comprende los asuntos identificados durante B2.1 — Estructura, identificación y trazabilidad de requisitos, sus resoluciones en B2.1.1; las preguntas de B2.2.1 — Identificación de necesidades, actores y escenarios de uso, y sus resoluciones conceptuales en B2.2.2; las decisiones conceptuales consolidadas en B2.3; los datos técnicos pendientes de B2.4; y la consolidación y clasificación de candidatos de B2.5.

No contiene requisitos del producto. Las decisiones aprobadas se registran en `docs/06-decisiones/registro-decisiones.md`.

## 3. Asuntos de B2.1 — resueltos

| Asunto | Decisión | Estado |
|---|---|---|
| Esquema de identificación de requisitos | DEC-GOB-010 | Resuelto |
| Versionado de requisitos | DEC-GOB-011 | Resuelto |
| Estados operativos | DEC-GOB-012 | Resuelto |
| Escala de prioridad | DEC-GOB-013 | Resuelto |
| Trazabilidad de requisitos | DEC-GOB-014 | Resuelto |
| Estructura documental de requisitos | DEC-GOB-015 | Resuelto |

### 3.1. Esquema de identificación de requisitos

- **Necesidad:** la metodología aprobada establece que el esquema definitivo de identificación de requisitos se aprobará al iniciar el bloque de requisitos.
- **Propuesta:** prefijos `RF-###` para requisitos funcionales, `RNF-###` para requisitos no funcionales y `RES-###` para restricciones.
- **Alternativas consideradas:**
  - **A. Prefijos por tipo (recomendada):** `RF-###`, `RNF-###`, `RES-###`.
  - **B. Identificador único con atributo de tipo:** `REQ-###` más un campo `Tipo`.
  - **C. Prefijos adicionales por dominio:** por ejemplo, prefijos específicos para seguridad, comunicaciones o control.
- **Resolución:** Aprobado el esquema `RF-###`, `RNF-###`, `RES-###`, con identificadores únicos por categoría, permanentes y no reutilizables, y versiones independientes.
- **Estado:** Resuelto.
- **Registro formal:** DEC-GOB-010.
- **Autoridad:** Responsable del proyecto.

### 3.2. Esquema de versiones del contenido

- **Necesidad:** distinguir la versión del contenido del identificador estable del requisito y conservar el historial de cambios.
- **Propuesta original (no aprobada):** `0.y` para propuestas y evaluación; `1.0` para la primera aprobación; `1.y` para cambios aprobados que preservan alcance y criterios; `2.0` o superior para cambios que alteran alcance, criterios, dependencias o interfaces.
- **Alternativas consideradas:**
  - **A. Versión semántica simplificada (recomendada):** `0.y`, `1.0`, `1.y`, `2.0`.
  - **B. Numeración entera:** `1`, `2`, `3`, sin distinción de tipo de cambio.
  - **C. Versionado por fecha:** cada aprobación se identifica por fecha.
- **Resolución:** Aprobado el esquema `0.x`, `1.0`, `1.1`, `1.2`, `1.3` y sucesivas. Toda modificación de un requisito aprobado exige evaluación de impacto y nueva aprobación. La conservación del historial es obligatoria. No se utiliza el criterio anterior de versiones mayores y menores según el alcance del cambio.
- **Estado:** Resuelto.
- **Registro formal:** DEC-GOB-011.
- **Autoridad:** Responsable del proyecto.

### 3.3. Estados operativos «En evaluación» y «Retirado»

- **Necesidad:** el ciclo de vida operativo debe distinguir la evaluación formal y el retiro de un requisito aprobado sin sustitución, manteniendo compatibilidad con la metodología aprobada.
- **Propuesta:** añadir **En evaluación** como subestado operativo de **Propuesto** y **Retirado** como estado terminal para un requisito aprobado que se retira sin sustitución. El vocabulario de la metodología aprobada prevalece.
- **Alternativas consideradas:**
  - **A. Usar únicamente los estados de la metodología:** Propuesto, Aprobado, Revisión de requisito aprobado, Sustituido y Rechazado.
  - **B. Añadir los estados operativos propuestos, mapeados a la metodología (recomendada).**
  - **C. Definir un ciclo de vida separado para requisitos, con independencia de la metodología.**
- **Resolución:** Aprobados los estados operativos **En evaluación** y **Retirado**, integrados con **Propuesto**, **Aprobado**, **Revisión de requisito aprobado**, **Sustituido** y **Rechazado**. Se conservan las reglas de transición, revisión y autoridad establecidas en B2.1.
- **Estado:** Resuelto.
- **Registro formal:** DEC-GOB-012.
- **Autoridad:** Responsable del proyecto.
- **Nota:** la aprobación no modifica la metodología de gobierno.

### 3.4. Escala de prioridad

- **Necesidad:** el atributo Prioridad requiere una escala común para comparar y ordenar requisitos.
- **Propuesta:** escala cualitativa `Crítica`, `Alta`, `Media`, `Baja`.
- **Alternativas consideradas:**
  - **A. Escala cualitativa de cuatro niveles (recomendada).**
  - **B. Escala numérica de 1 a 5.**
  - **C. Clasificación MoSCoW:** Must, Should, Could, Won't.
- **Resolución:** Aprobada la escala **Crítica**, **Alta**, **Media** y **Baja**, con las definiciones del bloque B2.1.1. La prioridad no sustituye la evaluación de riesgos ni la clasificación de seguridad industrial.
- **Estado:** Resuelto.
- **Registro formal:** DEC-GOB-013.
- **Autoridad:** Responsable del proyecto.

### 3.5. Referencias de necesidades y vínculos futuros

- **Necesidad:** la trazabilidad requiere referenciar necesidades y, en el futuro, elementos de arquitectura, implementación, pruebas y evidencias.
- **Propuesta:** utilizar documento y sección para las necesidades y los artefactos existentes; definir identificadores específicos cuando los elementos correspondientes sean creados. Registrar los vínculos no disponibles como **Pendiente** o **No aplica**.
- **Alternativas consideradas:**
  - **A. Referencias documentales y secciones, con identificadores posteriores (recomendada).**
  - **B. Definir ahora identificadores para necesidades, arquitectura, implementación, pruebas y evidencias.**
  - **C. No formalizar vínculos hasta que exista la arquitectura.**
- **Resolución:** Aprobado el criterio de trazabilidad: necesidades por documento y sección; requisitos por identificador; decisiones por `DEC-GOB` o `ADR`; arquitectura, implementación, pruebas y evidencias con identificadores definidos cuando existan sus sistemas documentales; estados **Existente**, **Pendiente** y **No aplica**. No se inventan referencias ni artefactos futuros.
- **Estado:** Resuelto.
- **Registro formal:** DEC-GOB-014.
- **Autoridad:** Responsable del proyecto.

### 3.6. Aprobación de la estructura documental de requisitos

- **Necesidad:** el índice y los tres registros de requisitos son propuestas y no deben utilizarse como convenciones aprobadas.
- **Propuesta:** aprobar la estructura documental, las convenciones y los criterios de calidad definidos en `docs/01-requisitos/`.
- **Alternativas consideradas:**
  - **A. Aprobar la estructura completa y las convenciones asociadas (recomendada).**
  - **B. Aprobar únicamente la estructura y mantener las convenciones pendientes.**
  - **C. Devolver la estructura para correcciones.**
- **Resolución:** Aprobados los cuatro documentos de requisitos, incluyendo estructura, convenciones, atributos y criterios de calidad. No constituye aprobación de requisitos concretos del producto.
- **Estado:** Resuelto.
- **Registro formal:** DEC-GOB-015.
- **Autoridad:** Responsable del proyecto.

## 4. Asuntos de B2.2.1 — resueltos en B2.2.2

Las quince preguntas fueron resueltas conceptualmente por el responsable del proyecto y registradas en DEC-GOB-017 a DEC-GOB-021. La resolución conceptual no equivale a una especificación técnica completa. El contenido íntegro de cada decisión se encuentra en `docs/06-decisiones/registro-decisiones.md`.

| Identificador | Pregunta | Decisión | Resolución (síntesis) | Estado |
|---|---|---|---|---|
| `PREG-P-01` | ¿Qué funciones y responsabilidades de seguridad corresponden a ControlCore frente a la máquina y a los sistemas externos? | `DEC-GOB-017` | ControlCore es responsable de las funciones de control y diagnóstico especificadas y validadas; no sustituye automáticamente las protecciones de la máquina; las responsabilidades de makeAutomatic, fabricantes e integradores deben delimitarse documentalmente. | Resuelta conceptualmente |
| `PREG-P-02` | ¿Qué análisis de riesgos y qué marco normativo deben aplicarse según el uso previsto y el mercado? | `DEC-GOB-017` | Se adopta un proceso documentado de identificación, evaluación y reducción de riesgos; las normas se determinan según función, aplicación y mercado; se consideran ISO 12100, IEC 60204-1, ISO 13849-1 e IEC 62061 cuando corresponda; no se declara conformidad sin evidencias. | Resuelta conceptualmente |
| `PREG-P-03` | ¿Qué condiciones deben considerarse estados seguros y quién los define? | `DEC-GOB-017` | Los estados seguros dependen del análisis de riesgos de cada aplicación; deben definirse transiciones, responsabilidades, recuperación y reinicio; no se asume que detener un motor o cortar su alimentación sea siempre seguro. | Resuelta conceptualmente |
| `PREG-P-04` | ¿Qué aplicaciones, máquinas y procesos industriales son prioritarios para la primera versión? | `DEC-GOB-018` | ControlCore será una plataforma modular y genérica de control industrial, independiente de una máquina, fabricante o proceso específico. | Resuelta conceptualmente |
| `PREG-P-05` | ¿Qué tipos de motores y actuadores deben considerarse en el alcance inicial? | `DEC-GOB-018` | Se busca extensibilidad hacia motores DC, paso a paso, servomotores, motores AC y otros actuadores; no implica implementar ni validar todas las familias en la primera versión. B2.3 definió la familia inicial como motores DC con escobillas (`DEC-GOB-022`); modelo y parámetros pendientes. | Resuelta conceptualmente |
| `PREG-P-06` | ¿Qué condiciones eléctricas, ambientales y de instalación deben soportarse? | `DEC-GOB-018` | El entorno objetivo es industrial real; el laboratorio sirve para desarrollo y validación, pero no basta para autorizar el uso industrial; las condiciones cuantitativas y normas se determinarán posteriormente. | Resuelta conceptualmente |
| `PREG-P-07` | ¿Qué capacidades del alcance conceptual forman parte de la primera versión? | `DEC-GOB-019` | Capacidades objetivo: control de motores y actuadores; supervisión; diagnóstico; configuración; integración externa; registro de eventos y datos. Desarrollo incremental. | Resuelta conceptualmente |
| `PREG-P-08` | ¿Qué capacidades quedan explícitamente fuera de la primera versión? | `DEC-GOB-019` | Se excluyen: soporte simultáneo de todas las familias de motores; control coordinado de múltiples ejes; algoritmos avanzados de optimización; integración con múltiples protocolos industriales; funciones de seguridad certificadas mientras no exista el proceso de análisis y conformidad. Las exclusiones no eliminan la evaluación de riesgos. | Resuelta conceptualmente |
| `PREG-P-09` | ¿Qué nivel de configuración, supervisión y diagnóstico se requiere inicialmente? | `DEC-GOB-019` | Configuración: establecer y consultar parámetros operativos. Supervisión: consultar estados, variables y condiciones anormales. Diagnóstico: identificar fallas detectables y facilitar su investigación. Interfaces, algoritmos y prestaciones pendientes. | Resuelta conceptualmente |
| `PREG-P-10` | ¿Con qué sistemas externos debe integrarse ControlCore y qué información debe intercambiar? | `DEC-GOB-020` | Interfaces documentadas y arquitectura independiente de protocolos; integración progresiva con PLC, HMI, SCADA y otros sistemas; no implica compatibilidad inmediata con todos. | Resuelta conceptualmente |
| `PREG-P-11` | ¿Qué actores deben operar, configurar y mantener el sistema, y qué responsabilidades y restricciones de acceso deben definirse? | `DEC-GOB-020` | Perfiles funcionales: Operador, Técnico/Integrador y Administrador técnico, con responsabilidades diferenciadas; autenticación y matriz detallada pendientes; los controles de acceso no sustituyen las protecciones industriales. | Resuelta conceptualmente |
| `PREG-P-12` | ¿Qué información debe registrarse y conservarse para operación, diagnóstico y auditoría? | `DEC-GOB-020` | Se registran eventos operativos, fallas y alarmas, cambios de configuración e información de diagnóstico; referencias temporales apropiadas; retención, almacenamiento y mecanismos técnicos pendientes. | Resuelta conceptualmente |
| `PREG-P-13` | ¿Qué criterios de aceptación y qué evidencia deben exigirse para la primera versión? | `DEC-GOB-021` | Criterios objetivos, medibles y verificables para funcionamiento, prestaciones, comportamiento ante fallas, reproducibilidad de pruebas, evidencia documental y evaluación de riesgos; valores y procedimientos pendientes. | Resuelta conceptualmente |
| `PREG-P-14` | ¿Qué entorno de pruebas, banco o máquina de referencia se utilizará para verificar y validar el producto? | `DEC-GOB-021` | Dos niveles: banco de pruebas de ingeniería y validación en entorno industrial real; la validación de laboratorio no sustituye la evaluación necesaria para autorizar el uso industrial. | Resuelta conceptualmente |
| `PREG-P-15` | ¿Qué documentación y soporte técnico debe entregarse con el producto? | `DEC-GOB-021` | Cinco conjuntos: documentación técnica; instalación y puesta en servicio; operación; mantenimiento y diagnóstico; validación y conformidad. Documentación versionada y coherente con las capacidades implementadas y validadas. | Resuelta conceptualmente |

## 5. Asuntos de B2.3 — resueltos conceptualmente

Las 63 decisiones de la sesión de B2.3 fueron adoptadas por el responsable del proyecto y consolidadas en `DEC-GOB-022` a `DEC-GOB-030`. La matriz completa se encuentra en `docs/06-decisiones/consolidacion-decisiones-B2.3.md`.

| Registro formal | Asunto consolidado | Decisiones de origen | Estado |
|---|---|---|---|
| `DEC-GOB-022` | Alcance, evolución y primer incremento | `D01`, `D04`, `D12`, `D13`, `D24`, `D25` | Resuelto conceptualmente |
| `DEC-GOB-023` | Control de movimiento y adquisición | `D02`, `D03`, `D05`, `D26`, `D27`, `D28`, `D29`, `D31`, `D32`, `D33`, `D34`, `D35` | Resuelto conceptualmente |
| `DEC-GOB-024` | Supervisión, fallas, alarmas y recuperación | `D06`, `D07`, `D11`, `D17`, `D30`, `D38`, `D46`, `D47`, `D48`, `D51`, `D54`, `D55`, `D56`, `D57` | Resuelto conceptualmente |
| `DEC-GOB-025` | Operación, mando y estados | `D08`, `D18`, `D37`, `D49`, `D50` | Resuelto conceptualmente |
| `DEC-GOB-026` | Configuración, persistencia, registros y acceso | `D09`, `D14`, `D15`, `D36`, `D39`, `D40`, `D41`, `D42`, `D43` | Resuelto conceptualmente |
| `DEC-GOB-027` | Diagnóstico, mantenimiento y actualización de firmware | `D16`, `D52`, `D53` | Resuelto conceptualmente |
| `DEC-GOB-028` | Interfaces, modularidad y simulación | `D10`, `D19`, `D20`, `D21`, `D44`, `D45` | Resuelto conceptualmente |
| `DEC-GOB-029` | Verificación, evidencia y cierre de incrementos | `D22`, `D23`, `D58`, `D59`, `D60`, `D61`, `D62` | Resuelto conceptualmente |
| `DEC-GOB-030` | Cierre de las decisiones conceptuales | `D63` | Resuelto |

La resolución conceptual no equivale a una especificación técnica completa. Tras DEC-GOB-033, los 39 requisitos de B2.4 y los 14 SR están aprobados; la arquitectura, los valores virtuales y los criterios cuantitativos están aprobados. Persisten los pendientes de materialización física, hardware, cobertura diagnóstica, PL/SIL y validación física.

## 6. Preguntas técnicas derivadas que permanecen abiertas

Las decisiones DEC-GOB-017 a DEC-GOB-030 resuelven el marco conceptual. DEC-GOB-033 resuelve documentalmente los valores, interfaces, arquitectura y criterios de B2–B5. Permanecen abiertos los aspectos físicos y de verificación siguientes; la tabla conserva el origen conceptual de cada tema:

| Tema | Descripción | Origen |
|---|---|---|
| Modelo y parámetros del motor DC | La familia inicial está resuelta como motores DC con escobillas; el modelo, la tensión, la corriente, la potencia y la electrónica de potencia permanecen pendientes. | `D01`, `D19`, `D25`; `DEC-GOB-022`, `DEC-GOB-028` |
| Prestaciones cuantitativas | Valores medibles de control, supervisión, diagnóstico, respuesta y recuperación: rangos de velocidad, precisión, tiempos, frecuencias y límites. | `D25`, `D27`, `D29`, `D31`, `D33`; `DEC-GOB-022`, `DEC-GOB-023` |
| Condiciones industriales específicas | Rangos eléctricos, ambientales, de instalación y de compatibilidad electromagnética. | `PREG-P-06`; `DEC-GOB-018` |
| Interfaces y protocolos concretos | Sistemas externos, interfaces locales y remotas, contratos, formatos, temporización y tratamiento de errores. Los principios de desacoplamiento y versionado están aprobados; las interfaces concretas no. | `D08`, `D10`, `D18`, `D44`, `D45`; `DEC-GOB-025`, `DEC-GOB-028` |
| Criterios de alarmas, arbitraje y transición | Severidades, reconocimiento, restablecimiento, prioridades de mando y criterios de conmutación pendientes. | `D18`, `D34`, `D49`, `D50`, `D56`, `D57`; `DEC-GOB-023`, `DEC-GOB-024`, `DEC-GOB-025` |
| Arquitectura de seguridad | Funciones de seguridad, estados seguros por aplicación, independencia de protecciones y evaluación de conformidad. Las respuestas ante fallas están condicionadas por riesgos; la arquitectura no está definida. | `D07`, `D11`, `D17`, `D30`, `D38`, `D48`, `D51`; `DEC-GOB-017`, `DEC-GOB-024` |
| Métodos de verificación | La estrategia conceptual está aprobada; los procedimientos, criterios de aceptación cuantitativos, banco o máquina de referencia y evidencia exigible permanecen pendientes. | `D22`, `D58`, `D59`, `D60`, `D61`; `DEC-GOB-029` |
| Alcance exacto del primer incremento | El alcance funcional está delimitado; los límites cuantitativos, las interfaces, las medidas de protección y los criterios de aceptación siguen abiertos. | `D25`; `DEC-GOB-022`; `PREG-P-07` a `PREG-P-09`; `DEC-GOB-019` |
| Autenticación, permisos y retención | Los perfiles funcionales están aprobados; el mecanismo de autenticación, la matriz de permisos, la retención y el almacenamiento permanecen pendientes. | `D15`, `D42`; `DEC-GOB-026` |
| Actualización de firmware | La actualización verificable y recuperable está aprobada conceptualmente; el transporte, la firma, la verificación y la reversión permanecen pendientes. | `D52`; `DEC-GOB-027` |
| Secuencia y contenido de incrementos posteriores | No se ha asignado alcance a incrementos posteriores al primero. | `D13`, `D24`; `DEC-GOB-022` |
| Aplicación y sitio del piloto industrial | No se ha seleccionado la máquina, instalación o aplicación del piloto. | `D12`; `DEC-GOB-022` |

Estos asuntos se resuelven documentalmente por DEC-GOB-033 en el nivel virtual; su materialización física requiere B22–B27. Deberán resolverse antes de implementar o energizar el alcance afectado.

### 6.1. Datos técnicos de B2.4

Las 60 decisiones de B2.4 se consolidan en `docs/06-decisiones/consolidacion-decisiones-B2.4.md`. Los requisitos se registran en los tres documentos. Los valores siguientes están aprobados como parámetros del banco virtual; su confirmación física permanece pendiente:

| Dato aprobado (virtual) | Requisitos afectados |
|---|---|
| Tensión, corriente, potencia y límites térmicos del motor y la etapa de potencia | RF-015; RF-016; RF-019 |
| Rango de velocidad, aceleración y desaceleración | RF-005–RF-007; RNF-001 |
| Umbrales y tiempos de sobrecorriente, sobretensión, subtensión y protección térmica | RF-015; RF-016 |
| Indicadores y umbrales de bloqueo, pérdida de carga, aceleración e inversión inesperadas | RF-017; RF-018 |
| Ganancias PI, límites de salida, anti-windup y saturación persistente | RF-009; RF-010 |
| Filtro, frecuencia de muestreo, obsolescencia y timeouts de comunicación | RF-011; RF-014 |
| Umbral y tiempo de verificación de parada | RF-004 |
| Métricas de estabilidad, error, sobreimpulso y respuesta | RNF-001 |
| Matriz de criticidad de parámetros y permisos de cambio | RF-025; RNF-004 |
| Escala y criterios de aceptación de riesgos | RES-001; RES-002; RES-004 |
| Procedimiento, criterios de interrupción y autorización de pruebas físicas | RES-003; RES-005 |

Estos datos están aprobados documentalmente (P-B35-01 a P-B35-23). La selección de hardware (B22), la cobertura diagnóstica, el PL/SIL y la validación física se conservan como pendientes.

### 6.2. Decisiones B2.5, aprobaciones B2.6 y B2–B5

B2.5 consolidó las 79 decisiones `B2.5-01` a `B2.5-79` en `docs/06-decisiones/consolidacion-decisiones-B2.5.md`. Las decisiones son criterios de ingeniería aprobados; no aprueban requisitos.

B2.6 aprobó 13 requisitos en versión 1.0 (DEC-GOB-031). DEC-GOB-033 aprobó los 26 restantes y consolidó los seis revisados.

| Situación | Requisitos | Cantidad |
|---|---|---:|
| Aprobados | RF-001–RF-027; RNF-001–RNF-005; RES-001–RES-007 | 39 |
| Incorporados | SR-001–SR-014 | 14 |
| Candidatos pendientes | Ninguno | 0 |

B2.5-76 (valores) y B2.5-77 (escala y criterios) se satisfacen documentalmente. La evaluación inicial y residual de riesgos permanece pendiente.

### 6.3. Dependencias técnicas de los requisitos aprobados

| Grupo | Dependencia técnica | Requisitos afectados |
|---|---|---|
| G1 | Límites eléctricos, térmicos y mecánicos del motor, etapa de potencia y banco. | RF-015; RF-016; RF-017; RF-019; RNF-001 |
| G2 | Parámetros y prestaciones de control y medición: rangos de velocidad, rampas, referencias, PI, filtros, muestreo y transición. | RF-005–RF-011; RF-018; RNF-001 |
| G3 | Umbrales, histéresis, tiempos y ventanas de detección y respuesta. | RF-003; RF-004; RF-012–RF-020; RF-027 |
| G4 | Estados seguros, prioridades de parada, escala y criterios de aceptación de riesgos. | RF-003; RF-004; RF-015–RF-022; RF-027 |
| G5 | Arquitectura e independencia de protecciones; cobertura de fallas internas y de potencia. | RF-019; RF-020; RNF-005 |
| G6 | Enlaces de comunicación, timeouts, criticidad y datos obsoletos. | RF-014 |
| G7 | Matriz de criticidad, permisos, autenticación, integridad, recuperación, retención y formatos. | RF-025; RF-027; RNF-002; RNF-003; RNF-004 |
| G8 | Condiciones y tiempos de recuperación tras pérdida de alimentación. | RF-021 |
| G9 | Matriz y criterios de prueba de las funciones anteriores. | RF-003–RF-021; RF-025; RF-027; RNF-001–RNF-005 |

Estas agrupaciones orientan el diseño y la verificación. Sus valores están aprobados en el nivel virtual; la confirmación física pertenece a B22–B27.

### 6.4. Decisiones técnicas B3–B5

El conjunto único se encuentra en `docs/06-decisiones/decisiones-tecnicas-pendientes.md`. Las 23 entradas `P-B35-01` a `P-B35-23` están aprobadas por DEC-GOB-033. P-B35-23 difiere el hardware físico a B22.

Los valores y criterios verificables se desarrollan en `docs/04-modulos/diseno-tecnico.md` y `docs/05-validacion/criterios-aceptacion.md`. La aprobación no autoriza implementación ni pruebas físicas.

## 7. Reglas de gestión

- Los asuntos de B2.1 fueron resueltos en B2.1.1 y registrados en DEC-GOB-010 a DEC-GOB-015.
- Las preguntas de B2.2.1 fueron resueltas conceptualmente en B2.2.2 y registradas en DEC-GOB-017 a DEC-GOB-021.
- La aprobación de las necesidades, actores y escenarios se registró en DEC-GOB-016.
- Las decisiones conceptuales de B2.3 fueron consolidadas en DEC-GOB-022 a DEC-GOB-030.
- Las decisiones de B2.4 se consolidan con referencias `B2.4-D01` a `B2.4-D60`; no crean una nueva familia formal de decisiones.
- Las decisiones de B2.5 se consolidan con referencias `B2.5-01` a `B2.5-79`; no crean una nueva familia formal de decisiones ni aprueban requisitos.
- La aprobación B2.6 de 13 requisitos se registra como DEC-GOB-031 y conserva los pendientes técnicos y la prioridad pendiente.
- La aprobación de los 26 requisitos restantes, P-B35-01 a P-B35-23, SR-001 a SR-014 y el cierre documental B2–B5 se registran como DEC-GOB-033.
- La resolución conceptual no equivale a una especificación técnica completa. Las preguntas técnicas derivadas de la sección 6 permanecen abiertas.
- La aprobación correspondió al responsable del proyecto. Las preguntas técnicas pendientes requieren su decisión.
- Las alternativas no seleccionadas se conservan como historial.
- La incorporación de una propuesta al repositorio no constituye aprobación.

## 8. Referencias

- `docs/00-gobierno/metodologia-diseno.md` (secciones 9, 24, 25 y 26)
- `docs/00-gobierno/ESTADO-ACTUAL.md`
- `docs/06-decisiones/registro-decisiones.md`
- `docs/06-decisiones/consolidacion-decisiones-B2.3.md`
- `docs/06-decisiones/consolidacion-decisiones-B2.4.md`
- `docs/06-decisiones/consolidacion-decisiones-B2.5.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/01-requisitos/README.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/01-requisitos/requisitos-no-funcionales.md`
- `docs/01-requisitos/restricciones-sistema.md`
- `docs/01-requisitos/necesidades-producto.md`
- `docs/01-requisitos/actores-uso.md`
- `docs/01-requisitos/escenarios-uso.md`

## 9. Historial de cambios

- **0.1 — 2026-10-19 — B2.1:** registro inicial de asuntos pendientes de la estructura de requisitos.
- **0.1 — 2026-10-19 — B2.1.1:** resolución de los seis asuntos y registro formal DEC-GOB-010 a DEC-GOB-015.
- **0.1 — 2026-10-19 — B2.2.1:** incorporación de las quince preguntas pendientes de necesidades, actores y escenarios de uso.
- **0.2 — 2026-10-20 — B2.2.2:** resolución conceptual de las quince preguntas y registro DEC-GOB-016 a DEC-GOB-021; incorporación de las preguntas técnicas derivadas que permanecen abiertas.
- **0.3 — 2026-10-20 — B2.3:** consolidación de las 63 decisiones conceptuales y registro DEC-GOB-022 a DEC-GOB-030; actualización de las preguntas técnicas abiertas y remisión a la matriz de consolidación.
- **0.4 — 2026-10-20 — B2.4:** consolidación de las 60 decisiones de la ronda posterior a B2.3; incorporación de los datos técnicos pendientes y remisión a los requisitos candidatos.
- **0.5 — 2026-12-06 — B2.5:** consolidación de las 79 decisiones aprobadas; clasificación de los 39 candidatos en 13 listos para revisión formal y 26 bloqueados por datos técnicos. Ningún requisito aprobado.
- **0.6 — 2026-12-06 — B2.6:** aprobación de 13 requisitos (DEC-GOB-031); 26 candidatos conservados; dependencias técnicas agrupadas (sección 6.3). Sin valores asignados ni autorización de pruebas.
- **0.7 — 2026-12-06 — B3–B5:** remisión al conjunto único de decisiones pendientes `decisiones-tecnicas-pendientes.md`; propuestas cuantitativas y criterios en documentos de diseño y validación. Ninguna propuesta aprobada.
- **0.8 — 2026-12-06 — Cierre B2–B5:** aprobación de P-B35-01 a P-B35-23, los 26 requisitos restantes y SR-001 a SR-014 (DEC-GOB-033); cierre documental; pendientes físicos conservados.

---

**ControlCore — makeAutomatic**  
*Ingeniería, automatización y desarrollo de soluciones industriales.*
