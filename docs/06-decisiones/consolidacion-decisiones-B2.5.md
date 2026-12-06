# Consolidación de decisiones B2.5 — ControlCore

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Tipo de proyecto:** Desarrollo de producto industrial comercial
**Documento:** Consolidación de decisiones B2.5
**Versión:** 0.2
**Estado:** Propuesta para aprobación
**Fase:** Ingeniería de requisitos
**Fecha de formalización:** 2026-12-06
**Aprobación documental:** Pendiente — preparado para revisión del responsable del proyecto

---

## 1. Propósito

Este documento consolida las 79 decisiones adoptadas por el responsable del proyecto en B2.5, conserva su identificador individual `B2.5-01` a `B2.5-79`, registra su estado de aprobación y establece su trazabilidad hacia los 39 requisitos candidatos.

Las decisiones son criterios de ingeniería vinculantes. No aprueban automáticamente este documento, los requisitos candidatos, la arquitectura, las pruebas físicas ni la implementación.

## 2. Alcance y límites

B2.5 comprende exclusivamente trabajo documental:

1. La consolidación individual de las 79 decisiones aprobadas.
2. La actualización de la trazabilidad de `RF-001`–`RF-027`, `RNF-001`–`RNF-005` y `RES-001`–`RES-007`.
3. La revisión y clasificación de los 39 candidatos para revisión formal.
4. La actualización del análisis preliminar de riesgos, los pendientes y la bitácora.

B2.5 no modifica decisiones históricas, no crea decisiones nuevas, no asigna valores cuantitativos, no selecciona tecnologías ni componentes, no aprueba requisitos y no autoriza pruebas físicas ni implementación.

## 3. Convenciones

- `B2.5-##`: identificador individual de las decisiones de este bloque. Evita la ambigüedad con `B2.3-D##` y `B2.4-D##`.
- Las referencias `B2.4-D##` y `B2.3-D##` conservan el bloque de origen.
- Las referencias `DEC-GOB-###` remiten al registro formal `docs/06-decisiones/registro-decisiones.md`.
- Las decisiones `B2.5-01` a `B2.5-19` fueron aprobadas individualmente; `B2.5-20` a `B2.5-79` fueron aprobadas íntegramente en su opción C.
- Todas se registran con estado **Aprobada — criterio de ingeniería**.
- Este documento no recibe identificadores `DEC-GOB` adicionales: no crea una nueva familia formal de decisiones.

## 4. Resumen de la consolidación

| Grupo | Requisitos | Decisiones | Cantidad |
|---|---|---|---:|
| Habilitación del motor | RF-001 | B2.5-01–B2.5-10 | 10 |
| Validación de comandos | RF-002 | B2.5-11–B2.5-19 | 9 |
| Parada y verificación | RF-003; RF-004 | B2.5-20–B2.5-24 | 5 |
| Rampas y referencias | RF-005–RF-008 | B2.5-25–B2.5-32 | 8 |
| Regulación PI y medición | RF-009–RF-011 | B2.5-33–B2.5-39 | 7 |
| Realimentación, sensores y comunicaciones | RF-012–RF-014 | B2.5-40–B2.5-45 | 6 |
| Protecciones y fallas operativas | RF-015–RF-021 | B2.5-46–B2.5-60 | 15 |
| Restablecimiento y configuración | RF-022–RF-026 | B2.5-61–B2.5-72 | 12 |
| Eventos y cierre transversal | RF-027; todos | B2.5-73–B2.5-79 | 7 |
| **Total** |  |  | **79** |

Las decisiones `B2.5-76` a `B2.5-79` son transversales y afectan a todos los requisitos dependientes.

## 5. Matriz de cobertura y trazabilidad B2.5-01–B2.5-79

Esta matriz es la matriz de cobertura del bloque. Cada decisión aparece una sola vez.

| Decisión | Requisito | Contenido consolidado | Referencias | Estado |
|---|---|---|---|---|
| B2.5-01 | RF-001 | Derivar del análisis de riesgos las condiciones obligatorias de habilitación: estado operativo, configuración, sensores, protecciones y autorizaciones. | B2.4-D39; B2.4-D40; DEC-GOB-025 | Aprobada — individual |
| B2.5-02 | RF-001 | Verificar las condiciones antes de cada habilitación y supervisar continuamente las cuya pérdida pueda generar riesgos. | B2.4-D39; B2.4-D40; DEC-GOB-025 | Aprobada — individual |
| B2.5-03 | RF-001 | Aplicar respuestas diferenciadas ante pérdida de condiciones: parada controlada, deshabilitación inmediata u otra protección según el escenario. | B2.4-D39; B2.4-D40; DEC-GOB-024 | Aprobada — individual |
| B2.5-04 | RF-001 | Permitir nueva habilitación solo tras eliminar la falla, verificar seguridad y obtener autorización cuando corresponda, evitando arranques inesperados. | B2.4-D39; B2.4-D40; DEC-GOB-024 | Aprobada — individual |
| B2.5-05 | RF-001 | Registrar cada solicitud, origen, condiciones evaluadas, resultado, rechazo y transición efectiva de estado. | B2.4-D39; B2.4-D40; DEC-GOB-026 | Aprobada — individual |
| B2.5-06 | RF-001 | Distinguir habilitación solicitada, orden emitida y habilitación efectiva, verificando esta última mediante los mecanismos disponibles. | B2.4-D39; B2.4-D40; DEC-GOB-025 | Aprobada — individual |
| B2.5-07 | RF-001 | Detectar discrepancias, no confirmar habilitaciones no verificadas y aplicar protección según riesgos. | B2.4-D39; B2.4-D40; DEC-GOB-024 | Aprobada — individual |
| B2.5-08 | RF-001 | Supervisar la confirmación durante la operación y responder ante pérdida o incoherencia. | B2.4-D39; B2.4-D40; DEC-GOB-024 | Aprobada — individual |
| B2.5-09 | RF-001 | Determinar tiempos máximos de confirmación según hardware, realimentación y riesgos; detectar vencimientos. | B2.4-D39; B2.4-D40; DEC-GOB-024 | Aprobada — individual |
| B2.5-10 | RF-001 | Establecer una matriz de pruebas trazable para condiciones válidas, inválidas, fallas, discrepancias, tiempos y recuperación. | B2.4-D33; DEC-GOB-029 | Aprobada — individual |
| B2.5-11 | RF-002 | Validar formato, contenido, origen, autorización, estado, seguridad y coherencia con comandos anteriores. | B2.4-D41; DEC-GOB-025 | Aprobada — individual |
| B2.5-12 | RF-002 | Rechazar comandos inválidos sin ejecutarlos, conservar condiciones seguras, registrar y notificar según criticidad; activar protección cuando corresponda. | B2.4-D41; DEC-GOB-024 | Aprobada — individual |
| B2.5-13 | RF-002 | Arbitrar comandos por origen, autorización, estado y criticidad, priorizando protecciones conforme al análisis de riesgos. | B2.4-D41; DEC-GOB-025 | Aprobada — individual |
| B2.5-14 | RF-002 | Detectar duplicados, comandos obsoletos y fuera de secuencia, evitando ejecuciones repetidas peligrosas. | B2.4-D41; DEC-GOB-025 | Aprobada — individual |
| B2.5-15 | RF-002 | Distinguir recepción, validación, aceptación, ejecución y resultado efectivamente verificado. | B2.4-D41; DEC-GOB-025 | Aprobada — individual |
| B2.5-16 | RF-002 | Determinar tiempos máximos de ejecución y confirmación según comando, hardware y riesgos. | B2.4-D41; DEC-GOB-024 | Aprobada — individual |
| B2.5-17 | RF-002 | Diferenciar pérdida de comunicación, pérdida de confirmación y falla de ejecución; responder según estado y riesgos. | B2.4-D41; DEC-GOB-024 | Aprobada — individual |
| B2.5-18 | RF-002 | Registrar identificador, origen, autorización, secuencia temporal, validaciones, estados, resultado y anomalías, con retención según criticidad. | B2.4-D41; DEC-GOB-026 | Aprobada — individual |
| B2.5-19 | RF-002 | Establecer una matriz de pruebas para comandos válidos, inválidos, conflictivos, duplicados, obsoletos, fuera de secuencia, interrupciones, vencimientos y discrepancias. | B2.4-D33; DEC-GOB-029 | Aprobada — individual |
| B2.5-20 | RF-003 | Distinguir parada normal, controlada y de protección según condiciones y riesgos. | B2.4-D42; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-21 | RF-003 | Establecer una matriz de prioridades derivada de riesgos; los comandos ordinarios no podrán anular protecciones. | B2.4-D42; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-22 | RF-003 | Determinar la respuesta segura por escenario, motor y carga. | B2.4-D42; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-23 | RF-004 | Confirmar la parada mediante velocidad, estado de potencia y señales aplicables según riesgos. | B2.4-D43; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-24 | RF-004 | Determinar el tiempo máximo por motor, carga, tipo de parada y riesgos, detectando incumplimientos. | B2.4-D43; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-25 | RF-005 | Establecer perfiles de desaceleración según motor, carga y tipo de parada, sujetos a límites aprobados. | B2.4-D44; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-26 | RF-005 | Considerar límites eléctricos, mecánicos, térmicos y regenerativos aplicables. | B2.4-D44; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-27 | RF-006 | Establecer perfiles de aceleración configurables y validados según motor, carga, corriente y restricciones mecánicas. | B2.4-D45; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-28 | RF-006 | Supervisar la respuesta real, las desviaciones y los límites durante la aceleración. | B2.4-D45; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-29 | RF-007 | Validar rango, autorización, estado, dirección y restricciones dinámicas de las referencias. | B2.4-D46; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-30 | RF-007 | Aplicar transiciones controladas según condiciones operativas y límites aprobados. | B2.4-D46; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-31 | RF-008 | Supervisar las conmutaciones, verificar la realimentación y controlar las discontinuidades. | B2.4-D47; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-32 | RF-008 | Ante fallas de transición, responder según estado, confiabilidad de señales y riesgos. | B2.4-D47; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-33 | RF-009 | Permitir ganancias configurables con validación, aplicación supervisada y pruebas de desempeño. | B2.4-D48; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-34 | RF-009 | Supervisar oscilación, error, saturación y dinámica con criterios verificables. | B2.4-D48; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-35 | RF-009 | Aceptar ajustes tras validación y pruebas controladas representativas antes del uso operativo. | B2.4-D54; DEC-GOB-021 | Aprobada — opción C íntegra |
| B2.5-36 | RF-010 | Limitar la salida, aplicar anti-windup y detectar saturación persistente con respuesta según riesgos. | B2.4-D49; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-37 | RF-010 | Validar y trazar límites y tiempos respecto al motor y las condiciones operativas. | B2.4-D49; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-38 | RF-011 | Validar rango, vigencia, coherencia, calidad y confiabilidad de la medición de velocidad. | B2.4-D50; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-39 | RF-011 | Validar el filtrado configurable según dinámica, muestreo y riesgos. | B2.4-D50; DEC-GOB-023 | Aprobada — opción C íntegra |
| B2.5-40 | RF-012 | Detectar pérdida, obsolescencia e incoherencia de realimentación con criterios y tiempos verificables. | B2.4-D20; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-41 | RF-012 | Responder según riesgos, modo de control y mecanismos alternativos válidos. | B2.4-D20; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-42 | RF-013 | Detectar desconexión, rango inválido, incoherencia, obsolescencia y fallas observables de sensores. | B2.4-D21; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-43 | RF-013 | Responder según criticidad, función afectada y riesgos, registrando y controlando la recuperación. | B2.4-D21; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-44 | RF-014 | Detectar desconexión, timeout, mensajes inválidos, secuencias y datos obsoletos según enlace. | B2.4-D22; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-45 | RF-014 | Distinguir funciones críticas y no críticas; determinar respuestas y tiempos según riesgos. | B2.4-D22; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-46 | RF-015 | Cubrir sobrecorriente, sobretensión, subtensión y fenómenos regenerativos aplicables. | B2.4-D23; B2.4-D24; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-47 | RF-015 | Determinar mediante análisis de riesgos qué protecciones requieren independencia del controlador. | B2.4-D23; DEC-GOB-017 | Aprobada — opción C íntegra |
| B2.5-48 | RF-015 | Definir respuestas según condición y riesgo, con umbrales, histéresis y tiempos verificables. | B2.4-D24; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-49 | RF-016 | Supervisar motor y etapa de potencia según peligros y puntos de medición. | B2.4-D25; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-50 | RF-016 | Aplicar limitación, parada o protección según gravedad, evolución térmica y riesgos. | B2.4-D25; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-51 | RF-017 | Utilizar indicadores eléctricos y mecánicos disponibles, discriminando transitorios. | B2.4-D26; B2.4-D27; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-52 | RF-017 | Establecer respuestas diferenciadas según riesgos y dinámica. | B2.4-D26; B2.4-D27; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-53 | RF-018 | Comparar comandos, velocidad, aceleración y dirección medidas con tolerancias temporales verificables. | B2.4-D28; B2.4-D29; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-54 | RF-018 | Aplicar protección según escenario, carga y riesgos, evitando maniobras más peligrosas. | B2.4-D28; B2.4-D29; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-55 | RF-019 | Supervisar la coherencia entre comandos, control, realimentación y fallas de potencia observables. | B2.4-D30; B2.4-D31; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-56 | RF-019 | Documentar cobertura y limitaciones; incorporar protección independiente cuando el riesgo lo exija. | B2.4-D30; B2.4-D31; DEC-GOB-017 | Aprobada — opción C íntegra |
| B2.5-57 | RF-020 | Supervisar ejecución, memoria, temporización y recursos con mecanismos proporcionados al riesgo y cobertura documentada. | B2.4-D32; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-58 | RF-020 | Responder según criticidad, evitando reanudaciones inesperadas y verificando condiciones de restablecimiento. | B2.4-D32; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-59 | RF-021 | Determinar el comportamiento ante pérdida de energía según escenario, energía disponible y estado seguro de la carga. | B2.4-D19; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-60 | RF-021 | Verificar configuración, protecciones, estado y autorización antes de permitir movimiento tras la recuperación. | B2.4-D19; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-61 | RF-022 | Exigir eliminación de la falla, condiciones seguras y autorización según riesgo, sin arranque inesperado. | B2.4-D18; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-62 | RF-022 | Registrar falla, condiciones verificadas, autorización, restablecimiento y resultado. | B2.4-D18; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-63 | RF-023 | Validar configuraciones, verificar integridad, versionar y conservar una configuración anterior recuperable. | B2.4-D55; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-64 | RF-023 | Aplicar cambios según criticidad y estado permitido, verificando efectividad y recuperación. | B2.4-D55; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-65 | RF-024 | Recuperar una configuración previamente validada cuando sea posible, sin habilitar antes de verificar seguridad. | B2.4-D56; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-66 | RF-024 | Sin respaldo válido, impedir la habilitación, registrar la incidencia y exigir recuperación controlada. | B2.4-D56; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-67 | RF-025 | Establecer una matriz por criticidad, riesgos, estado permitido, autorización y reversibilidad. | B2.4-D57; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-68 | RF-025 | Permitir cambios en operación solo cuando estén expresamente autorizados y validados. | B2.4-D57; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-69 | RF-025 | Verificar la aplicación efectiva, registrar resultados y revertir cuando corresponda. | B2.4-D59; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-70 | RF-026 | Registrar valores anteriores y nuevos, identidad, fecha, motivo, autorización, validación, aplicación y resultado. | B2.4-D58; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-71 | RF-026 | Aplicar controles de integridad y acceso al historial según criticidad. | B2.4-D58; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-72 | RF-026 | Definir una retención documentada según criticidad, auditoría y capacidad. | B2.4-D58; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-73 | RF-027 | Registrar eventos operativos relevantes, fallas, protecciones, cambios de estado y resultados verificables. | B2.4-D42; B2.4-D43; DEC-GOB-024 | Aprobada — opción C íntegra |
| B2.5-74 | RF-027 | Registrar identificador, tiempo, origen, contexto, estado, causa observable y correlación. | B2.4-D56; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-75 | RF-027 | Establecer retención según criticidad, integridad, capacidad y tratamiento de pérdida de registros. | B2.4-D58; DEC-GOB-026 | Aprobada — opción C íntegra |
| B2.5-76 | Todos | Determinar valores cuantitativos mediante análisis de riesgos, especificaciones de hardware y verificación; someterlos a aprobación. | RES-001; RES-006; DEC-GOB-017 | Aprobada — opción C íntegra |
| B2.5-77 | Todos | Documentar y aprobar escalas, criterios de aceptación y evaluación inicial/residual de riesgos antes de cerrar requisitos dependientes. | RES-001; RES-002; RES-004 | Aprobada — opción C íntegra |
| B2.5-78 | 39 candidatos | Revisar individualmente los 39 candidatos; aprobar solo los suficientemente definidos y mantener pendientes los demás. | B2.4-D60 | Aprobada — opción C íntegra |
| B2.5-79 | Todos | Consolidar decisiones, actualizar trazabilidad, documentar pendientes y preparar línea base sin atribuir aprobaciones no concedidas. | B2.4-D60 | Aprobada — opción C íntegra |

## 6. Cobertura inversa por requisito

| Requisito | Decisiones B2.5 | Cantidad |
|---|---|---:|
| RF-001 | 01–10; 76; 77 | 12 |
| RF-002 | 11–19; 76 | 10 |
| RF-003 | 20–22; 76; 77 | 5 |
| RF-004 | 23–24; 76 | 3 |
| RF-005 | 25–26; 76 | 3 |
| RF-006 | 27–28; 76 | 3 |
| RF-007 | 29–30; 76 | 3 |
| RF-008 | 31–32; 76 | 3 |
| RF-009 | 33–35; 76 | 4 |
| RF-010 | 36–37; 76 | 3 |
| RF-011 | 38–39; 76 | 3 |
| RF-012 | 40–41; 76 | 3 |
| RF-013 | 42–43; 76 | 3 |
| RF-014 | 44–45; 76 | 3 |
| RF-015 | 46–48; 76; 77 | 6 |
| RF-016 | 49–50; 76; 77 | 5 |
| RF-017 | 51–52; 76 | 3 |
| RF-018 | 53–54; 76 | 3 |
| RF-019 | 55–56; 76 | 3 |
| RF-020 | 57–58; 76 | 3 |
| RF-021 | 59–60; 76 | 3 |
| RF-022 | 61–62; 77 | 3 |
| RF-023 | 63–64; 76 | 3 |
| RF-024 | 65–66; 77 | 3 |
| RF-025 | 67–69; 76; 77 | 6 |
| RF-026 | 70–72 | 3 |
| RF-027 | 73–75 | 3 |
| RNF-001 | 33–37; 76; 77 | 7 |
| RNF-002 | 63–66; 76 | 5 |
| RNF-003 | 70–72; 75 | 4 |
| RNF-004 | 67–72 | 6 |
| RNF-005 | 55–58; 76 | 5 |
| RES-001 | 01; 47; 76; 77 | 4 |
| RES-002 | 77 | 1 |
| RES-003 | 10; 19; 76; 77 | 4 |
| RES-004 | 77 | 1 |
| RES-005 | 10; 19; 70–75 | 6 |
| RES-006 | 76 | 1 |
| RES-007 | 76; 77 | 2 |

Las cifras de esta tabla cuentan referencias cruzadas; una misma decisión puede cubrir varios requisitos. La tabla de la sección 5 sigue siendo la referencia única de las 79 decisiones.

## 7. Clasificación de los 39 candidatos

La clasificación prepara la revisión formal. No aprueba ningún requisito.

### 7.1. Listos para revisión formal

Criterio: descripción y criterio de aceptación objetivos y completos en el nivel cualitativo; la evaluación no depende de valores cuantitativos aún no aprobados.

| Requisito | Motivo |
|---|---|
| RF-001 | Criterio de habilitación cualitativo completo; condiciones concretas derivadas por B2.5-01. |
| RF-002 | Criterio de validación y rechazo de comandos completo. |
| RF-022 | Criterio de restablecimiento condicionado completo. |
| RF-023 | Criterio de configuración validada y recuperable completo. |
| RF-024 | Criterio de recuperación de configuración inválida completo. |
| RF-026 | Criterio de auditoría de cambios completo. |
| RES-001–RES-007 | Restricciones documentales completas; no dependen de valores no aprobados. |

Total: 6 RF y 7 RES = **13**.

### 7.2. Bloqueados por datos técnicos

Criterio: el criterio de aceptación no puede evaluarse hasta disponer de valores, umbrales, tiempos o mecanismos no aprobados.

| Familia | Requisitos | Cantidad |
|---|---|---:|
| RF | RF-003–RF-021; RF-025; RF-027 | 21 |
| RNF | RNF-001–RNF-005 | 5 |
| **Total** |  | **26** |

Los datos que bloquean cada requisito se registran en `docs/06-decisiones/decisiones-tecnicas-pendientes.md` (sección 6.1) y en cada ficha.

### 7.3. Condición común de aprobación

Ningún candidato está aprobado. La aprobación de un candidato, incluso de los clasificados como listos, requiere:

1. Acto expreso del responsable del proyecto.
2. Cumplimiento de las condiciones de aprobación de `docs/01-requisitos/README.md` (sección 5.3).
3. Valores cuantitativos aprobados conforme a B2.5-76, cuando el requisito dependa de ellos.
4. Escalas, criterios de aceptación y evaluación de riesgos aprobados conforme a B2.5-77, cuando el requisito dependa de riesgos.

B2.5-78 habilita la aprobación futura de los candidatos suficientemente definidos; no la concede.

**Actualización B2.6:** el 2026-12-06 el responsable del proyecto aprobó en versión 1.0 los 13 candidatos clasificados como listos (DEC-GOB-031). La clasificación de este documento se conserva como registro del estado al cierre de B2.5.

## 8. Contradicciones y precisiones

No se identificaron contradicciones sustantivas entre decisiones aprobadas. Se documentan las siguientes precisiones para resolución documental:

1. **Cambios de parámetros en operación.** B2.5-68 permite cambios en operación solo si están expresamente autorizados y validados. El criterio de RF-025 indica que los parámetros críticos no pueden modificarse en operación. Se interpreta que la prohibición se refiere a los parámetros clasificados como críticos; los no críticos podrán cambiarse en operación únicamente con autorización y validación expresas. RF-025 conserva su criterio y la matriz de criticidad sigue pendiente.
2. **Condiciones de habilitación.** B2.5-01 exige derivar las condiciones del análisis de riesgos. RF-001 conserva su enunciado cualitativo; la lista concreta de condiciones no se considera aprobada hasta completar B2.5-76 y B2.5-77.
3. **Parada segura.** B2.5-22 exige determinar la respuesta segura por escenario. No se asume que detener el motor sea siempre la respuesta adecuada, en coherencia con `DEC-GOB-017`.
4. **Protecciones independientes.** B2.5-47 y B2.5-56 remiten la independencia al análisis de riesgos. No se selecciona arquitectura de seguridad ni se declara conformidad.
5. **Prioridades.** B2.5-21 exige una matriz de prioridades de parada derivada de riesgos. Mientras no exista evaluación de riesgos aprobada, las prioridades permanecen pendientes y RF-003 no se declara verificable.

## 9. Datos cuantitativos pendientes

B2.5 no asigna valores. Permanecen pendientes, entre otros:

| Dato pendiente | Requisitos afectados | Decisión que lo rige |
|---|---|---|
| Límites eléctricos, térmicos y mecánicos del motor y la etapa de potencia | RF-015; RF-016; RF-019 | B2.5-76 |
| Rangos de velocidad, aceleración y desaceleración | RF-005–RF-007; RNF-001 | B2.5-76 |
| Umbrales, histéresis y tiempos de protección | RF-015–RF-018 | B2.5-76 |
| Ganancias PI, límites de salida y saturación persistente | RF-009; RF-010; RNF-001 | B2.5-76 |
| Filtro, muestreo, obsolescencia y timeouts | RF-011; RF-014 | B2.5-76 |
| Umbral y tiempo de verificación de parada | RF-004 | B2.5-76 |
| Tiempos de confirmación de habilitación y ejecución de comandos | RF-001; RF-002 | B2.5-76 |
| Criterios de estabilidad, error, sobreimpulso y respuesta | RNF-001 | B2.5-76 |
| Matriz de criticidad y permisos de cambio | RF-025; RNF-004 | B2.5-76 |
| Retención y formato de registros | RF-026; RF-027; RNF-003 | B2.5-76 |
| Escala y criterios de aceptación de riesgos | RES-001; RES-002; RES-004 | B2.5-77 |
| Arquitectura e independencia de protecciones | RF-015; RF-019; RES-001 | B2.5-47; B2.5-56 |

## 10. Requisitos de actualización documental

La consolidación se refleja en:

- `docs/01-requisitos/requisitos-funcionales.md` — trazabilidad B2.5 en las 27 fichas y en la tabla de trazabilidad.
- `docs/01-requisitos/requisitos-no-funcionales.md` — trazabilidad B2.5 en las 5 fichas y en la tabla de trazabilidad.
- `docs/01-requisitos/restricciones-sistema.md` — trazabilidad B2.5 en las 7 fichas y en la tabla de trazabilidad.
- `docs/01-requisitos/README.md` — referencia a B2.5 y a la clasificación.
- `docs/03-seguridad-industrial/analisis-riesgos.md` — decisiones aplicables y estado de evaluación.
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md` — datos pendientes y clasificación de candidatos.
- `docs/06-decisiones/registro-decisiones.md` — referencia a la consolidación B2.5.
- `docs/07-roadmap/plan-maestro.md` — estado del bloque y próximo paso.

## 11. Referencias

- `README.md`
- `AGENTS.md`
- `docs/07-roadmap/plan-maestro.md`
- `docs/01-requisitos/README.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/01-requisitos/requisitos-no-funcionales.md`
- `docs/01-requisitos/restricciones-sistema.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/06-decisiones/registro-decisiones.md`
- `docs/06-decisiones/consolidacion-decisiones-B2.4.md`
- `docs/06-decisiones/registro-decisiones.md`
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md`

## 12. Historial de cambios

- **0.1 — 2026-12-06 — B2.5:** consolidación de las 79 decisiones aprobadas, matriz de cobertura, cobertura inversa, clasificación de los 39 candidatos y precisiones documentales. Ningún requisito aprobado; sin autorización de pruebas físicas ni implementación.
- **0.2 — 2026-12-06 — B2.6:** constancia de la aprobación de los 13 candidatos clasificados como listos (DEC-GOB-031). La consolidación y la clasificación de B2.5 no se modifican.
