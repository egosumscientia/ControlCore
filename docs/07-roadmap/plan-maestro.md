# Plan maestro de desarrollo — ControlCore

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Tipo de proyecto:** Desarrollo de producto industrial comercial
**Documento:** Plan maestro de desarrollo
**Versión:** 0.79
**Estado:** Aprobado — B2–B5 cerrados; B6–B21 y B33–B38 virtuales completados; Fase III-B cerrada en alcance virtual; B22 v0.3 aprobado; alcances software B24/B25/B27 completados y verificados en host; **firmware ESP32-S3 compilado y enlazado con ESP-IDF v5.4.5**; SCL bloqueado por herramienta propietaria; alcances físicos de B24/B25/B27 y B23/B26 suspendidos; B28–B32 suspendidos; **B39.0 aceptado formalmente; B39.1–B39.7 completados técnicamente, pendientes de aceptación formal; Fase VII cerrada técnicamente; B40.0–B40.6 completados técnicamente, pendientes de aceptación formal; Fase VIII cerrada técnicamente; B41.0 aceptado formalmente; B41.1–B46.4 completados técnicamente, pendientes de aceptación formal; Fase IX cerrada técnicamente; auditoría técnica ejecutada, 66 requisitos cumplidos y 6 parciales; B47.0–B47.7 y C01–C05 aceptados formalmente en alcance técnico de software y laboratorio virtual (DEC-B47-002); Fase X cerrada técnicamente; revisión manual integral de UX y de los proyectos de ingeniería pendiente; CC-IVV-00/00.1 aprobados; CC-IVV-01–20 ejecutados; white paper científico v1.1 publicado; programa CC-UX 01–04 (renovación de interfaz), CC-UX-FINAL (experiencia audiovisual) y CC-UX-C01 (consolidación funcional 14→8 vistas) consolidados técnicamente, aceptación definitiva pendiente del propietario**
**Fase:** Fase III-B cerrada en alcance virtual (DEC-B21-002); Fase III-C software cerrada (DEC-B24-001); Fase IV física — B22 aprobado, B23/B26 suspendidos, alcances físicos de B24/B25/B27 pendientes; Fase VII — B39.0 aceptado, B39.1–B39.7 completados técnicamente y pendientes de aceptación formal; Fase VIII — B40.0–B40.6 completados técnicamente y pendientes de aceptación formal; cerrada técnicamente; Fase IX — B41.0 aceptado formalmente; B41.1–B46.4 completados técnicamente; auditoría con 66 requisitos cumplidos y 6 parciales; pendiente de aceptación formal; Fase X — B47.0–B47.7 y C01–C05 aceptados formalmente en alcance técnico de software y laboratorio virtual; revisión manual integral de UX y de los proyectos de ingeniería pendiente; Programa CC-IVV — 01–20 ejecutados; white paper v1.1 publicado
**Fecha de aprobación:** 2026-12-06
**Fecha de actualización:** 2026-12-26
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito

Este documento formaliza el plan maestro de desarrollo aprobado por el responsable del proyecto. Define las fases, los bloques B1–B46, su objetivo, dependencias, entregable y criterio de cierre.

El plan ordena el trabajo sin seleccionar tecnologías ni autorizar implementación o pruebas físicas.

## 2. Alcance y límites

El plan comprende:

1. Las nueve fases y los 78 elementos de planificación (B1–B38, B39.0–B39.7, B40.0–B40.6, B41.0–B41.4, B42.1–B42.4, B43.1–B43.4, B44.1–B44.4, B45.1–B45.4 y B46.1–B46.4).
2. Las reglas de dependencia y concurrencia.
3. La integración de las dependencias técnicas G1–G9 de B2–B5.
4. El estado de avance de B1–B46.4.

El plan no sustituye los requisitos, la arquitectura, el análisis de riesgos, la estrategia de validación ni las decisiones técnicas. No selecciona componentes, protocolos, herramientas ni plataformas. No autoriza energización, pruebas físicas ni implementación.

## 3. Decisiones aprobadas

1. Desarrollo virtual primero, comenzando con motores DC con escobillas.
2. Emulación física determinista, parametrizable y reproducible.
3. Modelos eléctricos, mecánicos y térmicos.
4. Separación entre controlador, drivers, transportes y dispositivos.
5. Interfaces y protocolos representativos del hardware real, incluyendo temporización, registros, errores y fallas.
6. Reutilización de lógica y drivers compatibles durante la transición física.
7. Seguridad, trazabilidad y verificación transversales.
8. Desarrollo incremental, agrupando bloques compatibles y evitando aprobaciones administrativas fragmentadas.
9. Los parámetros virtuales no constituyen límites industriales aprobados.
10. La validación virtual no sustituye la validación física.

## 4. Fases y bloques

### 4.1. Fase I — Ingeniería

| Bloque | Objetivo | Dependencias | Entregable | Criterio de cierre | Estado |
|---|---|---|---|---|---|
| B1 | Gobierno y metodología. | — | Línea base documental y convenciones. | Documentos de gobierno y gestión de requisitos aprobados. | Completado |
| B2 | Ingeniería de requisitos. | B1 | Requisitos trazados y clasificados. | 39 requisitos resueltos y línea base de requisitos aprobada. | Completado — 39 requisitos y 14 SR aprobados (DEC-GOB-033) |
| B3 | Arquitectura general. | B2 | Arquitectura general e interfaces. | Arquitectura aprobada; responsabilidades y límites definidos. | Completado — arquitectura de referencia aprobada (ADR-001 a ADR-008; DEC-GOB-033) |
| B4 | Diseño técnico y selección tecnológica. | B3 | Diseño técnico y decisiones de selección. | Diseño aprobado; selecciones justificadas y registradas. | Completado — diseño técnico y P-B35-01 a P-B35-23 aprobados; hardware físico difiere a B22 |
| B5 | Seguridad industrial y estrategia de validación. | B2; B3 | Análisis de riesgos, requisitos de seguridad y plan de validación. | Escala y criterios de riesgo aprobados; estrategia de validación aprobada. | Completado — escala, criterios, SR y estrategia aprobados; evaluación de riesgos y validación física pendientes |

B3, B4 y B5 pueden solaparse parcialmente, pero B4 requiere B3 y B5 requiere B2 y B3.

### 4.2. Fase II — Laboratorio virtual

| Bloque | Objetivo | Dependencias | Entregable | Criterio de cierre | Estado |
|---|---|---|---|---|---|
| B6 | Motor de simulación determinista. | B2 | Motor de simulación y pruebas. | Reproducibilidad y determinismo verificados. | Completado — implementado y pruebas superadas |
| B7 | Biblioteca multifamilia de modelos de motores. | B6 | Modelos electromecánicos de siete familias y sus variantes. | Modelos implementados y pruebas matemáticas superadas; validación física en B26. | Completado — 2026-12-06 |
| B8 | Alimentación y electrónica de potencia emuladas. | B6 | Modelos de alimentación y etapa de potencia. | Comportamiento eléctrico y fallas reproducibles. | Completado — 2026-12-06; 29 pruebas y 177 comprobaciones superadas; validación física pendiente |
| B9 | Sensores, cargas y actuadores emulados. | B6 | Modelos de sensores, cargas y actuadores. | Comportamiento y fallas validados. | Completado — 2026-12-06; 15 pruebas y 110 comprobaciones superadas; validación física pendiente |
| B10 | Periféricos, buses e interfaces virtuales. | B6 | Periféricos e interfaces virtuales. | Temporización, registros y errores verificados. | Completado — 2026-12-06; 13 pruebas y 108 comprobaciones superadas; validación física pendiente |
| B11 | Drivers y protocolos reales sobre dispositivos emulados. | B7–B10 | Drivers y protocolos ejecutables. | Pruebas de interfaz superadas. | Completado — 2026-12-06; 13 pruebas y 145 comprobaciones superadas; validación física pendiente |
| B12 | Inyección de fallas y escenarios de prueba. | B7–B11 | Biblioteca de escenarios y evidencias. | Cobertura de fallas documentada y escenarios reproducibles. | Completado — 2026-12-06; 11 pruebas y 272 comprobaciones superadas; 35 escenarios y cobertura 50/50; validación física pendiente |

B6 puede ejecutarse en paralelo con B3–B5. B7–B10 pueden ejecutarse en paralelo entre sí tras B6.

**Fase II — Completada en simulación el 2026-12-06** al cerrar B12. Su cierre no autorizaba por sí solo la Fase III; el inicio de B13 fue autorizado expresamente. No autoriza pruebas físicas ni validación industrial.

### 4.3. Fase III — Construcción de ControlCore

| Bloque | Objetivo | Dependencias | Entregable | Criterio de cierre | Estado |
|---|---|---|---|---|---|
| B13 | Núcleo de control y abstracción de hardware. | B3; B4; B5 | Núcleo y capa de abstracción. | Pruebas unitarias e integración superadas. | Completado — 2026-12-06; 6 pruebas y 57 comprobaciones superadas; validación física pendiente |
| B14 | Control de movimiento y regulación. | B13; B7 | Control de movimiento y lazo de regulación. | Criterios de control y regulación verificados. | **Reabierto (DEC-B21-002); evidencia previa conservada** — Completado — 2026-12-06; 7 pruebas y 61 comprobaciones superadas; MF 61,6°; MG 11,3 dB; validación física pendiente |
| B15 | Supervisión y funciones de protección. | B13; B5 | Supervisión y protecciones. | Funciones verificadas en simulación. | **Reabierto (DEC-B21-002); evidencia previa conservada** — Completado — 2026-12-06; 19 pruebas y 330 comprobaciones superadas; protecciones eléctricas, térmicas, mecánicas, de realimentación y alimentación; observabilidad térmica; frescura, coherencia y plausibilidad; enclavamiento y restablecimiento; validación física pendiente |
| B16 | Gestión de estados y comandos. | B13 | Gestión de estados y comandos. | Pruebas de estados y comandos superadas. | **Reabierto (DEC-B21-002); evidencia previa conservada** — Completado — 2026-12-06; 12 pruebas y 133 comprobaciones superadas; máquina de estados, arbitraje, habilitación efectiva, atascada baja/alta, prioridad B15 y reset condicionado; validación física pendiente |
| B17 | Configuración, persistencia y acceso. | B13 | Configuración, persistencia y control de acceso. | Pruebas de integridad, recuperación y acceso superadas. | **Reabierto (DEC-B21-002); evidencia previa conservada** — Completado — 2026-12-06; 17 pruebas y 178 comprobaciones superadas; SHA-256, doble ranura, recuperación, criticidad, roles, auditoría anual, frontera PostgreSQL y bloqueo degradado; PostgreSQL real verificado en B18; validación física pendiente |
| B18 | Diagnóstico, eventos y alarmas. | B13; B15 | Diagnóstico y registro de eventos. | Pruebas de eventos y alarmas superadas. | **Reabierto (DEC-B21-002); evidencia previa conservada** — Completado — 2026-12-06; 4 pruebas y 85 comprobaciones en núcleo; PostgreSQL 18.7 real aislado con 42 comprobaciones; eventos, fallas, alarmas, retención, integridad y reconexión; validación física pendiente |
| B19 | Comunicaciones e integración industrial. | B13; B10; B11 | Comunicaciones e integración. | Pruebas de protocolo e integración superadas. | **Reabierto (DEC-B21-002); evidencia previa conservada** — Completado — 2026-12-06; 15 pruebas y 127 comprobaciones superadas; mensajes con integridad, supervisión de enlace, comandos por B16, configuración por B17, alarmas por B18, reconexión y resincronización, respuesta segura y Modbus RTU B11/B12; validación física pendiente |
| B20 | Aplicación e interfaz gráfica. | B13 | Aplicación e interfaz. | Pruebas funcionales de interfaz superadas. | **Reabierto (DEC-B21-002); evidencia previa conservada** — Completado — 2026-12-06; API FastAPI, UI React/TypeScript, autenticación local, roles, sesiones, PostgreSQL 18.7 propietario de la API y banco virtual B13–B19; 12 pruebas API, 1 de integración PostgreSQL y 6 de UI; laboratorio en `http://127.0.0.1:8000/`; validación física pendiente |
| B21 | Validación integral virtual. | B14–B20 | Evidencia de validación virtual. | Validación integral aprobada; anomalías registradas. | **Reabierto (DEC-B21-002); evidencia previa conservada** — Completado — 2026-12-06; validación integral virtual B6–B20, Playwright, persistencia de usuarios/sesiones, autonomía PostgreSQL, matriz de 53 requisitos y regresión final; 190 casos/1953 comprobaciones C++, 42 PostgreSQL, 15 API B20/B21, 1 API PostgreSQL, 6 UI y 4 Playwright; Fase III cerrada en simulación |

B14–B20 pueden ejecutarse en paralelo cuando sus dependencias estén satisfechas. B21 requiere el cierre de todos.

### 4.3.1. Fase III-B — Cierre virtual integral (DEC-B21-002)

La fase virtual se amplía hasta cubrir todas las capacidades previstas del producto antes de iniciar cualquier integración física. B14–B21 se reabren sin invalidar sus evidencias; B33–B38 aportan su alcance virtual con los mismos identificadores, trazabilidad, historial y dependencias. B22–B32 quedan suspendidos y no se inician compras, energización, pruebas físicas ni integración física.

| Bloque | Alcance virtual reordenado | Dependencias | Entregable | Criterio de cierre virtual |
|---|---|---|---|---|
| B14 | Control y regulación de las siete familias y sus variantes: velocidad, posición, par, corriente, conmutación, arranque, frenado e inversión. | B13; B7 | Controlador multifamilia y bancos de validación. | Criterios cuantitativos por familia y variante superados. |
| B15 | Protecciones multifamilia: corriente, tensión, térmica, realimentación, desequilibrio/pérdida de fase, sobreevelocidad y pérdida de campo. | B13; B5 | Supervisión y guarda de familia. | Protecciones verificadas en simulación para las familias aplicables. |
| B16 | Estados y comandos sobre todas las familias, sin reanudación automática. | B13 | Gestión de estados y comandos multifamilia. | Pruebas de estados, arbitraje y prioridad de protección superadas. |
| B17 | Configuración, persistencia y auditoría aplicables a los parámetros multifamilia y a los bancos virtuales. | B13 | Configuración y trazabilidad. | Integridad, recuperación y acceso verificados. |
| B18 | Diagnóstico, eventos y alarmas con contexto de familia y variante. | B13; B15 | Diagnóstico multifamilia. | Eventos, fallas y alarmas verificados con persistencia. |
| B19 | Comunicaciones: Modbus RTU/TCP, Ethernet, PROFINET y OPC UA; ESP32 y PLC Siemens en arquitecturas A, B y C. | B13; B10; B11 | Protocolos, plataformas y contratos. | Protocolos ejecutados o emulados diferenciados; respuesta segura ante pérdida. |
| B20 | API, interfaz gráfica y banco multifamilia observable y comandable. | B13; B19 | Aplicación multifamilia. | Cadena UI/API → controlador → accionamiento → planta → diagnóstico verificada. |
| B21 | Validación virtual integral de las siete familias, variantes, multieje, protocolos y plataformas. | B14–B20; B33–B38 | Matriz de cobertura y evidencia ejecutable. | Todas las capacidades virtuales implementadas, integradas y verificadas; brechas físicas separadas. |
| B33 | Integración y validación virtual de paso a paso. | B14–B20 | Familia integrada en banco virtual. | Criterios de la familia superados; hardware pendiente. |
| B34 | Integración y validación virtual de BLDC. | B14–B20 | Familia integrada en banco virtual. | Criterios de la familia superados; hardware pendiente. |
| B35 | Servomotores virtuales a partir de PMSM/BLDC, sensores y controladores. | B14–B20 | Conjunto de accionamiento virtual. | Criterios de posición/velocidad/par superados; hardware pendiente. |
| B36 | Integración virtual de inducción y síncronos. | B14–B20 | Familias integradas en banco virtual. | Criterios de las familias superados; hardware pendiente. |
| B37 | Control coordinado multieje virtual. | B33–B36 | Grupo multieje con sincronización y parada ante falla. | Errores de seguimiento y parada del grupo verificados. |
| B38 | Interfaces e integración industrial adicionales: Ethernet, Modbus TCP, PROFINET, OPC UA, ESP32/PLC híbrido. | B19–B20 | Protocolos y arquitecturas integradas. | Protocolos ejecutados/emulados diferenciados; límites físicos identificados. |

La fase virtual solo se declarará completa cuando todas las capacidades previstas estén implementadas e integradas, con criterios virtuales superados y sin brechas virtuales pendientes. Las verificaciones que requieran hardware real, instrumentación, herramientas propietarias o evaluación normativa se mantendrán separadas y no se atribuirán a la simulación.

### 4.3.2. Fase III-C — Finalización software previa a toda actividad física (mandato 2026-12-06)

El responsable del proyecto ordenó completar todo el desarrollo realizable mediante
código antes de iniciar cualquier actividad física. Los identificadores B24, B25 y
B27 se conservan; su alcance se separa en software (esta fase) y físico (Fase IV).
No se crean bloques sustitutos.

| Bloque | Alcance software | Dependencias | Entregable | Estado |
|---|---|---|---|---|
| B24-SW | Firmware portable sobre el núcleo C++20; adaptadores HAL GPIO, PWM, ADC, encoder, UART, SPI, I²C, Ethernet, persistencia y watchdog; equivalente SCL; perfiles paramétricos | B13; B14; B19; B22 | Fuente de firmware, adaptadores, pruebas host e imagen ESP32-S3 | **Completado software (DEC-B24-001)** — 10 casos/147 comprobaciones; **imagen ESP32-S3 compilada y enlazada (IDF v5.4.5)**; SCL bloqueado por TIA Portal ausente |
| B25-SW | Integración firmware–laboratorio virtual; frontera HIL; comandos, configuración, adquisición, actuación y protecciones por una vía única; 7 familias y 16 variantes | B24-SW; B14–B20; B33–B38 | Enlace de dispositivo y evidencia de equivalencia | **Completado software (DEC-B24-001)** — 6 casos/100 comprobaciones; backend HIL/real no implementado |
| B27-SW | Robustez, recursos, concurrencia, temporización virtual, recuperación, estabilidad prolongada y degradación controlada | B24-SW; B25-SW | Informe de métricas host y correcciones demostradas | **Completado software (DEC-B24-001)** — 6 casos/49 comprobaciones; sin WCET, jitter ni mediciones físicas |

Los alcances físicos de B24, B25 y B27 continúan en la Fase IV y dependen de B23,
B26 y de la autorización expresa de energización (SR-014/RES-003).

### 4.4. Fase IV — Integración física

| Bloque | Objetivo | Dependencias | Entregable | Criterio de cierre | Estado |
|---|---|---|---|---|---|
| B22 | Selección definitiva de componentes. | B21 | Decisiones de selección. | Selecciones justificadas y aprobadas. | **Aprobado v0.3 (mandato 2026-12-06)** — catálogo operativo de las siete familias y 16 variantes, requisitos de compatibilidad, componentes propios/externos y validación modular HIL/bancos compartidos/externos; BOM de adquisiciones justificadas; sin compras, energización, pruebas físicas ni inicio de B23 |
| B23 | Diseño electrónico y banco físico. | B22 | Diseño electrónico y banco documentado. | Diseño verificado; banco documentado. | Suspendido por DEC-B21-002 |
| B24 | Firmware y adaptación de drivers físicos. | B23 | Firmware y drivers adaptados. | Pruebas no energizadas y de adaptación superadas. | **Alcance software compilado para ESP32-S3 (DEC-B24-001); alcance físico suspendido** — requiere adaptación no energizada, SCL y B23 |
| B25 | Integración hardware-software. | B23; B24 | Integración hardware-software. | Pruebas de integración superadas en condiciones autorizadas. | **Alcance software completado (DEC-B24-001); integración física suspendida** — HIL/real pendiente |
| B26 | Verificación y validación física. | B25 | Evidencia de verificación y validación. | Evidencia aprobada; riesgos actualizados. | Suspendido por DEC-B21-002 |
| B27 | Robustez, rendimiento y confiabilidad. | B26 | Informe de robustez y confiabilidad. | Pruebas y límites documentados. | **Alcance software completado (DEC-B24-001); alcance físico suspendido** — sin WCET, jitter ni mediciones reales |

Toda energización o prueba física requiere autorización expresa e independiente conforme a RES-003.

### 4.5. Fase V — Industrialización

| Bloque | Objetivo | Dependencias | Entregable | Criterio de cierre | Estado |
|---|---|---|---|---|---|
| B28 | Diseño del producto industrial. | B26; B27 | Diseño industrial del producto. | Diseño aprobado. | Suspendido por DEC-B21-002 |
| B29 | Evaluación normativa y conformidad aplicable. | B2; B5; B28 | Evaluación normativa y proceso de conformidad. | Normas aplicables identificadas y proceso definido; sin declaración sin evidencia. | Suspendido por DEC-B21-002 |
| B30 | Instalación piloto industrial. | B27; B29 | Piloto instalado. | Instalación autorizada y riesgos evaluados. | Suspendido por DEC-B21-002 |
| B31 | Validación operativa. | B30 | Evidencia de validación operativa. | Validación aprobada. | Suspendido por DEC-B21-002 |
| B32 | Documentación y liberación comercial. | B31 | Documentación y decisión de liberación. | Documentación completa y liberación aprobada. | Suspendido por DEC-B21-002 |

B29 puede iniciarse en paralelo con B28 cuando B2 y B5 estén suficientemente definidos.

### 4.6. Fase VI — Evolución tecnológica

| Bloque | Objetivo | Dependencias | Entregable | Criterio de cierre | Estado |
|---|---|---|---|---|---|
| B33 | Integración de paso a paso. | B14–B20; B32 | Control, integración y validación de paso a paso sobre modelos B7. | Familia integrada y validada con los criterios del producto. | **Virtual completado (DEC-B21-002)**; integración física pendiente |
| B34 | Integración de BLDC. | B14–B20; B32 | Control, integración y validación de BLDC sobre modelos B7. | Familia integrada y validada con los criterios del producto. | **Virtual completado (DEC-B21-002)**; integración física pendiente |
| B35 | Servomotores. | B14–B20; B32 | Integración de servomotores a partir de PMSM/BLDC de B7, sensores y controladores. | Conjunto de accionamiento integrado y validado. | **Virtual completado (DEC-B21-002)**; integración física pendiente |
| B36 | Integración de motores AC. | B14–B20; B32 | Control, integración y validación de inducción y síncronos sobre modelos B7. | Familias integradas y validadas con los criterios del producto. | **Virtual completado (DEC-B21-002)**; integración física pendiente |
| B37 | Control multieje. | B33–B36; B32 | Control coordinado multieje. | Control multieje validado. | **Virtual completado (DEC-B21-002)**; integración física pendiente |
| B38 | Ampliación de interfaces e integración industrial. | B19–B20; B32 | Interfaces e integraciones adicionales. | Interfaces integradas y validadas. | **Virtual completado (DEC-B21-002)**; integración física pendiente |

B33–B36 pueden ejecutarse en paralelo. B37 requiere las familias que coordine. El **alcance virtual** de B33–B38 depende de B14–B20 y se ejecuta antes de B22; B21 es la validación final de todas las capacidades virtuales y no es un prerrequisito de B33–B38. La **integración física** de esos bloques continúa dependiendo de B32 y permanece pendiente.

### 4.7. Fase VII — Estación espacial 2D

La Fase VII incorpora una estación espacial 2D interactiva para representar, generar y editar instalaciones, edificios, plantas y estaciones industriales, y para vincular su representación con la topología funcional, la simulación y el control existentes. **No reabre B1–B38, no modifica sus aceptaciones y no autoriza actividades físicas.** Su alcance es virtual y documental; la estación no sustituye la validación física ni constituye una protección de seguridad.

| Bloque | Objetivo | Dependencias | Entregable | Criterio de cierre | Estado |
|---|---|---|---|---|---|
| B39.0 | Arquitectura y especificación de la estación espacial 2D. | B3; B4; B7; B19; B20; B22; B33–B38 | Arquitectura, estrategia de reutilización efectiva y adaptación, contratos `controlcore.spatial/1`, `controlcore.scene/1`, `controlcore.symbols/1` y `controlcore.spatial.bundle/1`, matriz de requisitos y criterios por etapa. | Coherencia documental, trazabilidad y separación geometría/topología/simulación/control verificadas por inspección; sin código funcional. | **Aceptado formalmente — 2026-12-06 (DEC-B39-001)** |
| B39.1 | Componente gráfico autónomo `ControlCoreSpatial2D` en React/TypeScript, incorporando y adaptando el núcleo gráfico propio compatible. | B39.0; B20 | Componente de representación, navegación, selección y capas sobre núcleo adaptado; sin reimplementar módulos compatibles y con desarrollo nuevo solo de capacidades ausentes. | Reutilización efectiva R-GEO/R-SCENE/R-RENDER/R-COMP/R-SYM/R-CSS/R-PATCH verificada; presupuestos superados; pruebas de caracterización y de componente. | **Completado técnicamente — pendiente de aceptación formal** — 11 pruebas nuevas (18 en total), 31 comprobaciones de equivalencia, build y S1/S2 superados; demostrador aislado |
| B39.2 | Modelo espacial y catálogo de símbolos y equipos. | B39.0; B7; B22 | Validadores de escena y símbolos; catálogo de siete familias, dieciséis variantes, accionamientos, fuentes, sensores, controladores, cargas y protecciones. | Round-trip y validación estructural sin pérdida; cobertura 7/16 y conexiones eléctricas, mecánicas y de comunicación. | **Completado técnicamente — pendiente de aceptación formal** — 17 pruebas nuevas (28 en total); 66 entradas, 7/16, canonicalización SHA-256 y generación determinista |
| B39.3 | Estación gráfica y editor interactivo sobre la base reutilizada. | B39.1; B39.2 | Editor con movimiento, rotación, alineación, snapping, capas, escalas, LOD y deshacer/rehacer; conserva mover/redimensionar incrementales del núcleo adaptado. | Operaciones de edición, límites de deshacer/rehacer y accesibilidad verificados; topología funcional invariante ante edición geométrica. | **Completado técnicamente — pendiente de aceptación formal** — 10 pruebas nuevas (45 en total); editor integrado, marquesina, snapping, rutas y 100 pasos |
| B39.4 | Equipamiento y conectividad funcional. | B39.2; B39.3 | Vinculación de puertos, redes eléctricas, acoplamientos mecánicos y enlaces de comunicación con la topología funcional. | Integridad referencial y de redes; ninguna conexión implícita ni mutación de topología por geometría. | **Completado técnicamente — pendiente de aceptación formal** — 4 pruebas nuevas (49 en total); tres dominios, puertos, cardinalidad, ciclos y rebind |
| B39.5 | Dinámica, simulación y control. | B39.3; B39.4; B14–B21; B33–B38 | Enlace de magnitudes, estados, alarmas, protecciones, algoritmos, cargas, perturbaciones y fallas; escenarios, multieje y arquitecturas ESP32/PLC/híbridas. | Actualización observable, respuesta segura, escenarios reproducibles y ausencia de vía de mando que eluda B16/B15. | **Completado técnicamente — pendiente de aceptación formal** — 8 pruebas nuevas (57 en total); telemetría, alarmas, comandos, escenarios y ejes |
| B39.6 | Persistencia e interoperabilidad. | B39.2; B39.4; B17; B18; B20 | Esquema PostgreSQL, revisiones inmutables, integridad SHA-256, importación/exportación `controlcore.spatial.bundle/1`. | Concurrencia optimista, rollback, validación atómica y exportación determinista verificados. | **Completado técnicamente — pendiente de aceptación formal** — 5 pruebas nuevas; PostgreSQL, 409, auditoría y bundles verificados |
| B39.7 | Validación y aceptación integral. | B39.1–B39.6 | Matriz de requisitos, evidencia de rendimiento, escenarios reproducibles y aceptación por etapa. | Todos los criterios cuantificables superados o desviaciones registradas; límites físicos separados. | **Completado técnicamente — pendiente de aceptación formal** — 26 requisitos, S1/S2/S3, seguridad y regresión UI/API/Playwright |

B39.0 fue exclusivamente documental y arquitectónico y quedó aceptado el 2026-12-06. B39.1 y B39.2 se completaron técnicamente y quedan pendientes de aceptación formal. **B39.7 completado; no se inicia ningún desarrollo posterior sin autorización expresa del responsable.** B39.1–B39.7 se ejecutan en alcance virtual y no requieren hardware, energización ni pruebas físicas. La representación espacial no modifica implícitamente la topología funcional ni el comportamiento físico, y ninguna interacción gráfica sustituye la autorización, el arbitraje ni las protecciones existentes.

### 4.8. Fase VIII — Reportes e históricos operativos

La Fase VIII incorpora el módulo integral de reportes, históricos, informes y exportaciones CSV/PDF de ControlCore. **No reabre B1–B39, no modifica sus aceptaciones y no autoriza actividades físicas.** Su alcance es virtual y documental en B40.0; las etapas posteriores implementan adquisición, persistencia, consultas, interfaz y exportaciones sin alterar el núcleo C++20 ni el ciclo determinista de control.

| Bloque | Objetivo | Dependencias | Entregable | Criterio de cierre | Estado |
|---|---|---|---|---|---|
| B40.0 | Arquitectura, requisitos y catálogo de informes. | B3; B4; B17; B18; B20; B39 | Arquitectura, contratos `controlcore.history/1`, `controlcore.report/1`, `controlcore.report.template/1` y `controlcore.report.export/1`, catálogo funcional, matriz de reutilización y decisión B40. | Coherencia documental, trazabilidad, separación control/adquisición/persistencia/presentación y ausencia de código funcional verificadas por inspección. | **Completado técnicamente — pendiente de aceptación formal (DEC-B40-001)** |
| B40.1 | Adquisición y persistencia histórica. | B40.0; B13; B17; B18; B20 | Esquema PostgreSQL aditivo, adquisición desacoplada, índices, cobertura, retención y archivo verificado. | Control no bloqueado; descarte y huecos visibles; identidad, sesión y tiempo persistidos; retención y archivo verificados. | **Completado técnicamente — pendiente de aceptación formal** — 4 pruebas nuevas, 1 PostgreSQL real, 21 de regresión; cola acotada, huecos, retención y archivo verificados |
| B40.2 | Consultas, estadísticas e indicadores. | B40.0; B40.1 | Contratos de históricos e informe implementados; consultas keyset, agregación determinista, indicadores y comparaciones. | Fórmulas, unidades, denominadores, cobertura y validez verificados; sin valores inventados. | **Completado técnicamente — pendiente de aceptación formal** — 3 pruebas nuevas, 2 PostgreSQL real, 16 informes deterministas, archivo y validación de contrato |
| B40.3 | Interfaz operativa. | B40.0; B40.2; B20; B39 | Sección «Reportes e históricos» con filtros, KPI, gráficas, tablas, estados vacíos y permisos por rol. | Recorridos de operario y supervisor; accesibilidad; sin detalles internos; coherencia con el documento canónico. | **Completado técnicamente — pendiente de aceptación formal** — 3 pruebas nuevas, 61 UI, build superado; filtros, gráficas, tablas, estados vacíos y contexto espacial |
| B40.4 | Exportaciones CSV/PDF. | B40.2; B40.3 | Exportación CSV/ZIP y PDF desde el documento canónico, con manifiesto y límites. | Excel/LibreOffice, escape de fórmulas, PDF profesional, coherencia UI/CSV/PDF y dependencia aprobada. | **Completado técnicamente — pendiente de aceptación formal** — 3 pruebas nuevas, PDF de 3 páginas inspeccionado, CSV/PDF deterministas, manifiesto SHA-256 y ReportLab 4.4.4 BSD |
| B40.5 | Integración espacial y escenarios. | B40.3; B40.4; B39; B12; B21 | Alcance por instalación, equipo y eje; escenarios reproducibles y comparación declarada. | Sin duplicar geometría ni topología; datos simulados identificados; condiciones declaradas. | **Completado técnicamente — pendiente de aceptación formal** — alcance B39, contexto de equipo, R-SIM-01/R-SIM-02 y comparación con condiciones declaradas |
| B40.6 | Validación integral. | B40.1–B40.5 | Matriz de requisitos, evidencia de rendimiento, seguridad, regresión y aceptación por etapa. | Todos los criterios cuantificables superados o desviaciones registradas; límites físicos separados. | **Completado técnicamente — pendiente de aceptación formal** — 40 requisitos, 16 informes, 4 contratos, rendimiento integrado memoria/PostgreSQL, Playwright y PDF inspeccionado |

B40.0 fue exclusivamente documental y arquitectónico. B40.1–B40.6 se completaron técnicamente el 2026-12-06 y quedan pendientes de aceptación formal. **La Fase VIII queda cerrada técnicamente; no se inicia ningún desarrollo posterior sin autorización expresa del responsable.** B40.1–B40.6 se ejecutan en alcance virtual y no requieren hardware, energización ni pruebas físicas. La adquisición y los informes no bloquean el control, no crean comandos y no sustituyen autorizaciones, arbitraje ni protecciones.

**Presupuestos por etapa (objetivos, no resultados de B40.0):**

| Etapa | Presupuesto verificable |
|---|---|
| B40.1 | Adquisición de 10 equipos a 1 Hz sin bloqueo del control; lote de escritura p95 ≤ 250 ms; descarte y huecos visibles; migraciones aditivas |
| B40.2 | Vista previa p95 ≤ 2 s para ≤ 90 días y ≤ 20.000 puntos; página histórica p95 ≤ 500 ms para 500 filas; serie de 5.000 puntos ≤ 1 s |
| B40.3 | Primera pintura de la sección ≤ 1 s; interacción de filtros ≤ 300 ms; accesibilidad WCAG 2.2 AA verificada |
| B40.4 | CSV ≤ 100.000 filas o 50 MB con memoria constante; PDF ≤ 100 páginas, 25 MB o 30 s; exportación determinista |
| B40.5 | Consulta con alcance espacial ≤ 2 s; comparación de escenarios ≤ 3 s; datos simulados identificados |
| B40.6 | Regresión completa y medición de todos los presupuestos; desviaciones registradas con causa y mitigación |

Un presupuesto no cumplido se registra con su desviación; no se ajusta retroactivamente sin aprobación.

El [comparativo de eficiencia en macOS](../05-validacion/eficiencia-computacional.md) registra la intervención autorizada sobre retención, adquisición y supervisión y el aislamiento del costo de conversión multieje. Incluye la corrección posterior de conciliación y limpieza de archivos tras una reversión. La evaluación de capacidad en Debian/AWS queda pendiente.

### 4.9. Fase IX — Ingeniería integral de máquinas y accionamientos industriales

La Fase IX incorpora la ingeniería integral de máquinas y accionamientos: proyectos, dimensionamiento, aplicaciones, sintonización, secuencias y puesta en marcha virtual. **No reabre B1–B40, no modifica sus aceptaciones y no autoriza actividades físicas.** B41.0 fue documental y arquitectónico; B41.1–B46.4 implementaron servicios, cálculos, editores, compilación y ejecución determinista sin alterar el núcleo C++20 ni el ciclo de control. La Fase IX está cerrada técnicamente y pendiente de aceptación formal.

| Etapa | Objetivo | Dependencias | Entregable | Estado |
|---|---|---|---|---|
| B41.0 | Arquitectura integral de la Fase IX. | B3; B4; B7; B9; B17; B18; B20; B22; B39; B40 | Arquitectura, contratos, especificaciones B41–B46, matriz de reutilización, estrategia de validación, requisitos derivados y decisión B41. | **Aceptado formalmente (DEC-B41-001); corrección de procedencia SimEnergy** |
| B41.1 | Modelo de proyectos, instalaciones y equipos. | B41.0; B17; B22; B39 | Jerarquía, identidad, referencias y validación estructural. | **Completado técnicamente — pendiente de aceptación formal** |
| B41.2 | Configuraciones, revisiones y escenarios. | B41.1; B12/B21; B17 | Revisiones inmutables, concurrencia optimista y vínculo de escenarios. | **Completado técnicamente — pendiente de aceptación formal** |
| B41.3 | Documentación, permisos y trazabilidad. | B41.1; B17; B18; B20 | Capacidades, auditoría, documentos y matriz de trazabilidad. | **Completado técnicamente — pendiente de aceptación formal** |
| B41.4 | Ciclo de vida, importación/exportación e interfaz; validación B41. | B41.1–B41.3; B39; B40 | Bundle determinista, clonación, archivo, UI y validación B41. | **Completado técnicamente — pendiente de aceptación formal** |
| B42.1 | Fundamentos y cálculo electromecánico. | B41.1; B7; B8; B9; B22 | Fórmulas, unidades, validez, potencia, par, inercia y aceleración. | **Completado técnicamente — pendiente de aceptación formal** |
| B42.2 | Frenado, régimen térmico y ciclo de trabajo. | B42.1 | Energía de frenado, `T_rms`, ciclo y elevación térmica. | **Completado técnicamente — pendiente de aceptación formal** |
| B42.3 | Selección y comparación de componentes. | B42.1; B42.2; B22 | Selección B22, márgenes, alternativas y trazabilidad. | **Completado técnicamente — pendiente de aceptación formal** |
| B42.4 | Sensibilidad, incertidumbre y validación B42. | B42.1–B42.3 | Propagación, dominio, repetibilidad y matriz. | **Completado técnicamente — pendiente de aceptación formal** |
| B43.1 | Catálogo y contratos de aplicaciones. | B41.1; B7; B9 | Esquemas por tipo, leyes de carga y validación. | **Completado técnicamente — pendiente de aceptación formal** |
| B43.2 | Transportadores, bombas y ventiladores. | B43.1; B42.1 | Modelos, envolventes y pruebas. | **Completado técnicamente — pendiente de aceptación formal** |
| B43.3 | Compresores, elevación y posicionamiento. | B43.1; B42.1 | Modelos, restricciones y pruebas. | **Completado técnicamente — pendiente de aceptación formal** |
| B43.4 | Bobinado, multieje, integración y validación B43. | B43.1–B43.3; B14; B37 | Radio variable, coordinación, simulación y matriz. | **Completado técnicamente — pendiente de aceptación formal** |
| B44.1 | Identificación de modelos. | B41; B42; B43; B13; B14 | Experimento, estimación, validación y límites. | **Completado técnicamente — pendiente de aceptación formal** |
| B44.2 | Ajuste determinista de controladores. | B44.1; B14; B15 | PI/PID, restricciones, convergencia y repetibilidad. | **Completado técnicamente — pendiente de aceptación formal** |
| B44.3 | Estabilidad, transitorios y perturbaciones. | B44.1; B44.2 | Márgenes, sobreimpulso, asentamiento y rechazo. | **Completado técnicamente — pendiente de aceptación formal** |
| B44.4 | Comparación, aplicación controlada y validación B44. | B44.1–B44.3; B17 | Comparación, propuesta B17, reversión y matriz. | **Completado técnicamente — pendiente de aceptación formal** |
| B45.1 | Lenguaje, modelo y editor SFC/GRAFCET. | B41.1; B13; B16; B20 | Documento, editor y validación estructural. | **Completado técnicamente — pendiente de aceptación formal** |
| B45.2 | Validación estática y compilación. | B45.1 | Alcanzabilidad, conflictos, bloqueos y artefacto. | **Completado técnicamente — pendiente de aceptación formal** |
| B45.3 | Ejecución determinista y supervisión. | B45.2; B13; B15; B16; B18 | Scan, transiciones, watchdog, B16/B15 y observabilidad. | **Completado técnicamente — pendiente de aceptación formal** |
| B45.4 | Temporización, paralelismo, integración y validación B45. | B45.1–B45.3; B37 | Temporizadores, sincronización, multieje y matriz. | **Completado técnicamente — pendiente de aceptación formal** |
| B46.1 | Protocolos y catálogo de casos. | B41; B42; B43; B44; B45; B12/B21 | Precondiciones, criterios, aborto y roles. | **Completado técnicamente — pendiente de aceptación formal** |
| B46.2 | Ejecución automatizada y evidencia. | B46.1; B39; B40 | Reproducibilidad, captura, hash y resultados. | **Completado técnicamente — pendiente de aceptación formal** |
| B46.3 | Inyección de fallas y criterios cuantitativos. | B46.1; B46.2; B12 | Fallas, tolerancias, veredicto y cobertura. | **Completado técnicamente — pendiente de aceptación formal** |
| B46.4 | Informes, trazabilidad y validación integral de Fase IX. | B41–B46; B40 | Informe B40, matriz completa, regresión, seguridad y aceptación. | **Completado técnicamente — pendiente de aceptación formal** |

**Presupuestos por etapa (objetivos, no resultados de B41.0):**

| Etapa | Presupuesto verificable |
|---|---|
| B41 | Apertura de proyecto de 1.000 equipos p95 ≤ 500 ms; guardado de revisión p95 ≤ 1 s; bundle de 50 MB ≤ 10 s |
| B42 | 10.000 puntos de ciclo ≤ 2 s; punto de operación ≤ 50 ms; error ≤ 0,1 % frente a referencia en dominio |
| B43 | Validación ≤ 100 ms; paso de modelo ≤ 100 µs; 10.000 pasos ≤ 1 s |
| B44 | Identificación de 10.000 muestras ≤ 30 s; ajuste de 100 iteraciones ≤ 5 s; repetibilidad bit a bit |
| B45 | Compilación de 500 etapas/1.000 transiciones ≤ 2 s; scan dentro de 1 ms; 0 dependencia de reloj de pared |
| B46 | 100 casos virtuales ≤ 10 min; informe ≤ 30 s; mismo hash con misma semilla y configuración |

Un presupuesto no cumplido se registra con su desviación; no se ajusta retroactivamente sin aprobación. Los criterios de aceptación por etapa se detallan en `docs/04-modulos/fase-IX-B41-B46.md` y `docs/05-validacion/estrategia-validacion-fase-IX.md`.


**Cierre técnico de la Fase IX (2026-12-06):** las 24 etapas B41.1–B46.4 están implementadas y verificadas con pruebas focalizadas, integración de extremo a extremo y PostgreSQL 18.7 real aislado. La matriz de 72 requisitos está en `docs/05-validacion/matriz-cumplimiento-fase-IX.md`; la decisión de cierre en `docs/06-decisiones/decision-B46-001-cierre-fase-IX.md`. No se declaran PL/SIL, conformidad normativa, aptitud industrial ni actividades físicas.




### 4.10. Consolidación definitiva de la Fase IX (C01–C09)

| Etapa | Objetivo | Criterio de cierre | Estado |
|---|---|---|---|
| C01 | Catálogo B22 con alternativas verificables | Alternativa maxon verificada, comparación determinista y justificación; aprobación B22 pendiente | **Completado técnicamente — aprobación B22 pendiente** |
| C02 | Simulación multiaje | Grupo C++ real, ratios, desfases, relaciones, acoplamiento flexible, perturbaciones, fallas, persistencia y visualización B39; referencias analíticas | **Completado técnicamente** |
| C03 | Integración B43–B7/B9 | Ocho aplicaciones ejecutadas sobre `controlcore_core` y evidencia | **Completado técnicamente** |
| C04 | Integración B44–B43 | Envolvente B43 y límite B15 aplicados antes del ajuste | **Completado técnicamente** |
| C05.1 | Arquitectura del runtime SFC L2 | Frontera, interfaces, ciclo, memoria y bloqueo documentados | **Completado técnicamente** |
| C05.2 | Runtime SFC C++20 | Intérprete nativo de memoria fija integrado en `Runtime::step_once`; watchdog, saturación y estado seguro | **Completado técnicamente** |
| C05.3 | Validación del runtime SFC | Equivalencia L2/L3, 1.000.000 scans, 0 asignaciones, p99 1,2 µs y B18 en el mismo scan | **Completado técnicamente** |
| C06 | Integración B45–B18 | Puente desacoplado de eventos y alarmas con correlación, reconocimiento y resolución; no modifica el ciclo crítico | **Completado técnicamente** |
| C07 | Informes profesionales de ingeniería | `R-ING-01`, nueve informes individuales seleccionables, almacenados y exportables CSV/PDF sobre B40; 16 familias previas preservadas | **Completado técnicamente** |
| C08 | Consolidación de interfaz | Formularios, tablas, selectores, editor SFC y constructor de protocolos; sin edición JSON en operaciones de ingeniería | **Completado técnicamente** |
| C09 | Validación y cierre técnico | 72/72 requisitos cumplidos técnicamente; runtime L2 validado; Fase IX pendiente de aceptación formal | **Completado técnicamente — aceptación pendiente** |

### 4.11. Fase X — Biblioteca de componentes industriales dinámicos (B47)

La Fase X convierte la estación 2D en un entorno de representación dinámica de
máquinas industriales. Reutiliza B39, B40 y B41–B46; no reabre aceptaciones
anteriores y no autoriza actividades físicas, compras, energización ni
declaraciones PL/SIL o de aptitud industrial. B47.0 es documental y
arquitectónico; B47.1–B47.7 se ejecutan en alcance virtual.

| Etapa | Objetivo | Dependencias | Entregable | Estado |
|---|---|---|---|---|
| B47.0 | Arquitectura, contratos y auditoría. | B39; B40; B41–B46 | Arquitectura, contratos, requisitos, presupuestos y decisión B47 | **Aceptado formalmente — alcance técnico de software y laboratorio virtual** |
| B47.1 | Catálogo industrial de ocho grupos. | B47.0; B39.2 | Símbolos, dimensiones, puertos y partes móviles | **Aceptado formalmente — alcance técnico de software y laboratorio virtual** |
| B47.2 | Vinculación física de propiedades visuales. | B47.1; B39.5 | Registro de magnitudes, validación y frescura | **Aceptado formalmente — alcance técnico de software y laboratorio virtual** |
| B47.3 | Animación determinista. | B47.2; B43; B45 | Motor de animación y reproducción | **Aceptado formalmente — alcance técnico de software y laboratorio virtual** |
| B47.4 | Composición y relaciones cinemáticas. | B47.1–B47.3; B39.4 | Composición validada y relaciones explícitas | **Aceptado formalmente — alcance técnico de software y laboratorio virtual** |
| B47.5 | Interfaz gráfica de la biblioteca. | B47.1–B47.4; B20 | Biblioteca, inspector, modos y controles | **Aceptado formalmente — alcance técnico de software y laboratorio virtual** |
| B47.6 | Persistencia, ocho proyectos y validación. | B47.5; B17; B39.6 | Proyectos, referencias analíticas, PostgreSQL y presupuestos | **Aceptado formalmente — alcance técnico de software y laboratorio virtual** |
| B47.7 | Ampliación documental B40. | B47.6; B40 | Informe espacial con evidencia gráfica | **Aceptado formalmente — alcance técnico de software y laboratorio virtual** |

**Presupuestos por etapa (objetivos):**

| Etapa | Presupuesto verificable |
|---|---|
| B47.1 | 66 símbolos intactos + ≥ 28 componentes; validación de catálogo ≤ 100 ms |
| B47.2 | 1.000 vínculos validados ≤ 100 ms; sin valores ficticios |
| B47.3 | p95 de cálculo ≤ 4 ms; ≥ 30 fps en S1; determinismo bit a bit |
| B47.4 | Composición de 250 componentes ≤ 200 ms; ciclos detectados |
| B47.5 | Biblioteca de 100 símbolos ≤ 300 ms; operaciones sin JSON |
| B47.6 | Ocho proyectos reproducibles; guardado 1 MB p95 ≤ 2 s; PostgreSQL aislado |
| B47.7 | Vista previa ≤ 2 s; PDF ≤ 30 s; CSV y PDF coherentes |

**Cierre técnico de la Fase X (2026-12-06):** B47.0–B47.7 implementados y
verificados con pruebas focalizadas, PostgreSQL aislado y build de producción.
La matriz está en `docs/05-validacion/matriz-cumplimiento-B47.md`. B47 queda
aceptada formalmente en alcance técnico de software y laboratorio virtual
(DEC-B47-002). La revisión manual integral de UX y de los proyectos de
ingeniería permanece pendiente. Sin actividades físicas ni declaraciones de
seguridad.

### 4.12. Consolidación definitiva B47 (C01–C05)

| Etapa | Objetivo | Estado |
|---|---|---|
| C01 | Proyectos CC-P01–CC-P08 diferenciados con artefactos reales | Aceptado formalmente |
| C02 | Biblioteca permanente y disponibilidad operativa | Aceptado formalmente |
| C03 | Fidelidad gráfica y dinámica individual | Aceptado formalmente |
| C04 | Integración definitiva de R-ESP-01 y PDF fiel | Aceptado formalmente |
| C05 | Validación final, navegador, PostgreSQL y guía audiovisual | Aceptado formalmente |

Los ocho proyectos están instalados en PostgreSQL operativo y disponibles desde
la pestaña **Portafolio**. Evidencia en `validacion-C01.md` a `validacion-C05.md`,
`matriz-cumplimiento-consolidacion-B47.md` y `guia-demostracion-C05.md`. B47 y
C01–C05 quedan aceptados formalmente en alcance técnico de software y laboratorio
virtual (DEC-B47-002); la revisión manual integral de UX y de los proyectos de
ingeniería permanece pendiente. Sin actividades físicas ni declaraciones PL/SIL
o de aptitud industrial.

### 4.13. Programa CC-IVV — Validación científica y tecnológica internacional

El programa CC-IVV establece la campaña de verificación y validación matemática,
física, algorítmica, computacional, técnica y tecnológica de ControlCore. No
reabre B1–B47, no modifica código, no autoriza actividades físicas y no declara
conformidad. CC-IVV-00 es exclusivamente documental.

| Elemento | Estado |
| --- | --- |
| Línea base | `ed7a8f94` (CC-IVV-00) y `c9e9f31` (CC-IVV-00.1); `main` local = `origin/main` |
| Inventario | 103 capacidades en 16 dominios; 7 familias/16 variantes; 151 filas del Fundamento IV referenciadas |
| Comparadores | motulator, OpenModelica/MSL, python-control, Octave/control, ngspice, SciPy, mpmath; pymodbus y open62541 autorizados `TOOL-*` |
| Plan | 19 oleadas y 91 experimentos; 5,7 MB de evidencia; presupuesto no agotado |
| Evidencia existente | 108 filas A, 11 E, 32 F; 25 hallazgos CC-RMC; suites B6–B47, API, PostgreSQL y UI |
| Brechas | 11 filas E, datos de fabricante, HIL, térmica, EMC, PROFINET completo y seguridad funcional |
| Hallazgos P0 | RMC-F01/F02/F03 verificados resueltos en CC-IVV-00.1; regresión en 13/16 |
| Dictamen | CC-IVV-20: 91/91 C; 3 capacidades bloqueadas/parciales; pendiente de aceptación |

Documentos: `docs/05-validacion/ivv/README.md`, `CC-IVV-00-PROTOCOLO.md`,
`CC-IVV-00-INVENTARIO.md`, `CC-IVV-00-COMPARADORES.md`, `CC-IVV-00-PLAN.md`,
`CC-IVV-00-FUENTES.md`, `CC-IVV-00.1-VERIFICACION-RMC.md`,
`CC-IVV-00.1-TOLERANCIAS.md` y `CC-IVV-00.1-TRAZABILIDAD.md`.

**CC-IVV-01–19 ejecutados.** No se modificó código y no se declara validación experimental, conformidad
normativa, PL/SIL ni aptitud industrial.

### 4.14. White paper científico y tecnológico v1.1

Publicación institucional definitiva de ControlCore, 36 páginas, 43 ecuaciones numeradas, ocho figuras, 32 tablas y 35 referencias; resuelve los 21 hallazgos CC-WP-01–21 de la revisión v1.0. Consolida los fundamentos científicos, la arquitectura, la metodología CC-IVV, los resultados cuantitativos, el benchmarking internacional, el rendimiento, los seis fundamentos de calidad, las discrepancias revalidadas y las limitaciones. Entregables en `docs/white-paper/`: PDF, fuente reproducible, requisitos, registro de verificación y manifiesto SHA-256. No declara certificación, conformidad normativa, PL/SIL ni aptitud industrial.

## 5. Ejecución y concurrencia

1. Cada bloque se inicia cuando sus dependencias están cerradas o suficientemente definidas.
2. Los bloques sin dependencia mutua pueden ejecutarse en paralelo.
3. La numeración no impone una secuencia estricta.
4. Todo cierre requiere entregable verificable y evidencia registrada.
5. Las aprobaciones se agrupan por hitos compatibles; no se fragmentan innecesariamente.
6. Un bloque no se cierra por la existencia de código o documentos, sino por el cumplimiento de su criterio.
7. La validación virtual no sustituye la validación física.
8. Los parámetros virtuales no constituyen límites industriales aprobados.

## 6. Integración de las dependencias G1–G9

Las dependencias técnicas agrupadas en `docs/06-decisiones/decisiones-tecnicas-pendientes.md` (sección 6.3) se abordan durante B2–B5:

| Grupo | Contenido | Bloques de tratamiento |
|---|---|---|
| G1 | Límites eléctricos, térmicos y mecánicos. | B2; B4; B5 |
| G2 | Parámetros y prestaciones de control y medición. | B2; B4; B5 |
| G3 | Umbrales, histéresis, tiempos y ventanas de detección. | B2; B4; B5 |
| G4 | Estados seguros, prioridades de parada y criterios de riesgo. | B3; B5 |
| G5 | Arquitectura e independencia de protecciones. | B3; B4; B5 |
| G6 | Comunicaciones, timeouts y criticidad. | B3; B4; B5 |
| G7 | Criticidad, permisos, autenticación, integridad y retención. | B3; B4; B5 |
| G8 | Recuperación tras pérdida de alimentación. | B3; B4; B5 |
| G9 | Matriz y criterios de prueba. | B5; B21; B26 |

La resolución de cada grupo se registra como decisión aprobada antes de cerrar los requisitos dependientes, conforme a B2.5-76 y B2.5-77.

## 7. Estado de avance

- **B1 — Completado:** gobierno documental y metodología aprobados (DEC-GOB-009); gestión de requisitos aprobada (DEC-GOB-010 a DEC-GOB-015); necesidades, actores y escenarios aprobados (DEC-GOB-016).
- **B2 — Completado:** 39 requisitos y 14 SR aprobados (DEC-GOB-031 y DEC-GOB-033); línea base de requisitos establecida.
- **B3 — Completado:** arquitectura general e interfaces aprobadas sobre ADR-001 a ADR-008 (DEC-GOB-033).
- **B4 — Completado:** diseño técnico y P-B35-01 a P-B35-23 aprobados; hardware físico difiere a B22.
- **B5 — Completado:** escala, criterios de riesgo, SR-001 a SR-014 y estrategia de validación aprobados; evaluación inicial/residual y validación física pendientes.
- **B6 — Completado:** motor de simulación determinista implementado; 13 pruebas y 53 comprobaciones superadas; contrato en `docs/04-modulos/motor-simulacion-B6.md`.
- **B7 — Completado:** biblioteca multifamilia implementada; 16 pruebas y 117 comprobaciones superadas; especificación en `docs/04-modulos/modelos-motores-B7.md`. Sin validación física ni datos de fabricante.
- **B8 — Completado:** fuentes, rectificadores, enlaces DC, convertidores, puentes, inversores, frenado, semiconductores y fallas implementados; 29 pruebas y 177 comprobaciones superadas; integración con las siete familias B7; especificación en `docs/04-modulos/electronica-potencia-B8.md`. Sin validación física ni datos de fabricante; pérdida de fase y controladores B14/B15 conservados como pendientes.
- **B9 — Completado:** sensores analógicos y encoder, cargas eléctricas y mecánicas, freno y actuador lineal implementados; 15 pruebas y 110 comprobaciones superadas; integración con B6/B7/B8; especificación en `docs/04-modulos/emulacion-B9.md`. Sin validación física ni datos de fabricante; periféricos, diagnóstico y protecciones conservados para B10/B12/B15.
- **B10 — Completado:** GPIO, ADC, PWM, decoder de cuadratura, watchdog, UART/RS-485, SPI e I2C implementados; registros, temporización, transacciones y errores verificados; 13 pruebas y 108 comprobaciones superadas; especificación en `docs/04-modulos/perifericos-B10.md`. Sin B11, hardware ni validación física.
- **B11 — Completado:** Modbus RTU maestro/esclavo sobre UART/RS-485, mapa de registros, drivers de etapa de potencia, encoder, sensor analógico y dispositivo SPI/I2C, con adaptadores B10 desacoplados de simulación; 13 pruebas y 145 comprobaciones superadas; especificación en `docs/04-modulos/drivers-B11.md`. Sin hardware, control B13/B14, protecciones B15 ni validación física; escenarios reproducibles en B12.
- **B12 — Completado:** plan determinista de fallas B8–B10, ejecutor B6 con evidencias SHA-256, ejecutor Modbus/UART B10–B11, ejecutor de periféricos B10 y 35 escenarios nominales y de falla; 11 pruebas y 272 comprobaciones superadas; cobertura de sistema 50/50 con criterios observables y digest reproducible; especificación en `docs/04-modulos/escenarios-B12.md`. Sin control B13/B14, protecciones B15, B21, hardware ni validación física.
- **B13 — Completado:** contratos HAL de reloj, adquisición, encoder, actuación y comunicación; ejecutor determinista y kernel portable; adaptadores B10/B11 y enganche a B6; integración con escenarios B12; 6 pruebas y 57 comprobaciones superadas; especificación en `docs/04-modulos/nucleo-B13.md`. Sin control B14, protección B15, estados/comandos B16, configuración B17, diagnóstico B18, comunicaciones B19, hardware ni validación física.
- **B14 — Completado:** PI de velocidad, filtro Butterworth 20 Hz, anti-windup, rampas e inversión, envolvente electromecánica, medición M/T, política de frenado y tarea de 1 ms sobre B13; 7 pruebas y 61 comprobaciones superadas; MF 61,6°, MG 11,3 dB, sobreimpulso ≤5,1 %, establecimiento ≤0,531 s y error ≤0,01 % en las condiciones ensayadas; especificación en `docs/04-modulos/control-movimiento-B14.md`. Sin protecciones B15, estados/comandos B16, configuración B17, diagnóstico B18, comunicaciones B19, hardware ni validación física.
- **B15 — Completado:** supervisor determinista de 1 ms, protecciones de sobrecorriente, sobretensión, subtensión, térmicas, observabilidad térmica de motor y potencia, bloqueo, pérdida de carga, aceleración, inversión, realimentación, sensores, alimentación y falla interna; frescura, coherencia y plausibilidad de sensores sin depender del simulador; enclavamiento, parada controlada, confirmación con evidencia, restablecimiento condicional y deshabilitación verificada; inhibición inmediata de habilitación con supervisión inválida; prioridad sobre B14; 19 pruebas y 330 comprobaciones superadas; 13 de los 22 escenarios de planta B12 reutilizados; especificación en `docs/04-modulos/proteccion-B15.md`. Sin B17–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.
- **B16 — Completado:** máquina de estados BOOT/SELF_TEST/DISABLED/READY/ENABLED/RUNNING/STOPPING/FAULT/RECOVERY; validación, arbitraje, autorización, secuenciación y rechazo de comandos; etapas recepción/validación/aceptación/ejecución/verificación; habilitación efectiva con detección de atascada baja y alta; prioridad de B15, parada con evidencia, reset condicionado y ausencia de reanudación automática; 12 pruebas y 133 comprobaciones superadas; especificación en `docs/04-modulos/estados-comandos-B16.md`. Sin B17–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.
- **B17 — Completado:** configuración versionada de 15 parámetros con SHA-256 y esquema validado; dos ranuras no volátiles con escritura atómica, lectura de verificación, recuperación de la última configuración válida y reprovisión controlada; matriz C1/C2/C3 con restricciones por estado, rol, autorización y sesión; aplicación verificada con reversión ante fallo de aplicación, verificación, ranura o persistencia central; auditoría append-only encadenada por SHA-256, acceso Técnico/Administrador y retención de un año; frontera de persistencia central PostgreSQL propiedad de la API sin dependencia del núcleo; bloqueo de cambios ante indisponibilidad central conservando la operación validada; integración B13–B16 con bloqueo de habilitación sin configuración válida; 17 pruebas y 178 comprobaciones superadas; especificación en `docs/04-modulos/configuracion-B17.md`. Sin B18–B38 y PostgreSQL real (completado en B18), hardware, validación física, PL/SIL ni aceptación de riesgos.
- **Fase II — Completada en simulación:** B6–B12 satisfacen sus criterios de cierre en alcance virtual.
- **B18 — Completado:** eventos operativos, fallas, protecciones, alarmas, resultados de comando, transiciones y configuración con identificación, tiempo, severidad, origen, estado, código, causa, contexto, correlación e integridad SHA-256; alarmas con activación, reconocimiento, resolución y persistencia sin capacidad de anular protecciones; retención de 90 días y un año; diagnóstico pasivo integrado a B13–B17; persistencia PostgreSQL 18.7 con migraciones 1/2, transacciones y triggers append-only; indisponibilidad y reconexión idempotente; 4 pruebas y 85 comprobaciones en núcleo y 42 comprobaciones sobre instancia real aislada; especificación en `docs/04-modulos/diagnostico-B18.md`. Sin B19–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.
- **B19 — Completado:** mensajes de aplicación con secuencia de trama, marca temporal, correlación e integridad SHA-256; supervisión de pérdida, mensajes inválidos, duplicados, obsoletos y fuera de secuencia; reconexión controlada y resincronización obligatoria; comandos encaminados a B16 con validación, arbitraje, secuenciación y confirmación sin duplicar su lógica; configuración encaminada a B17 y alarmas a B18; respuesta segura ante pérdida con parada solicitada a B16, sin reanudación automática y sin dependencia de servicios externos para las protecciones; Modbus RTU reutilizando drivers B11, mapa de 9 entradas/5 holding y escenarios B12; 15 pruebas y 127 comprobaciones superadas; especificación en `docs/04-modulos/comunicaciones-B19.md`. Sin B20–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.
- **B20 — Completado:** API FastAPI L3 sobre runtime pybind11 B13–B19; interfaz React/TypeScript L4 servida en `/`; autenticación local PBKDF2, token con expiración, bloqueo y roles Operador/Técnico/Administrador; comandos con etapas solicitada/aceptada/ejecutada/verificada; mediciones válidas, obsoletas, inválidas y desconocidas sin valores ficticios; configuración por criticidad y auditoría mediante B17; alarmas y eventos B18; pérdida de comunicación B19 y degradación PostgreSQL visibles; persistencia PostgreSQL 18.7 incremental con append-only; 12 pruebas API, 1 de integración PostgreSQL real aislado y 6 de UI; laboratorio en `http://127.0.0.1:8000/`; especificación en `docs/04-modulos/aplicacion-B20.md`. Sin B21–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.
- **B21 — Completado:** validación integral virtual B6–B20; Playwright sobre flujos de operador, técnico y administrador; persistencia PostgreSQL de usuarios y sesiones con tokens SHA-256 y revocación; inyección de fallas del banco virtual; determinismo, prioridad de protecciones, confirmación de actuaciones y ausencia de reanudación automática; autonomía del controlador e indisponibilidad/recuperación de PostgreSQL; 190 casos/1953 comprobaciones C++, 42 comprobaciones PostgreSQL B18, 15 pruebas API B20/B21, 1 prueba PostgreSQL API/auth, 6 pruebas UI y 4 Playwright; matriz de 53 requisitos y anomalías corregidas; especificación en `docs/05-validacion/validacion-integral-B21.md`. Sin B22–B38, validación física, PL/SIL ni aceptación de riesgos.
- **Fase III — Reabierta (DEC-B21-002):** B14–B21 conservan sus evidencias y reabren su alcance multifamilia y de validación integral; la Fase III original no se considera cerrada para el alcance ampliado.
- **Fase III-B — Cerrada en alcance virtual (DEC-B21-002):** B33–B38 completaron su alcance virtual; microstepping de 2 fases, precisión ≤5 % en régimen estacionario con transitorios acotados y asentados, PROFINET (IO, DCP, GSDML, diagnóstico, watchdog, RT/IRT temporal) y OPC UA (sesiones, roles, suscripciones, eventos, métodos; cifrado Basic256Sha256 mediante asyncua en la capa API) verificados. B22 fue posteriormente aprobado v0.3; B23, B26 y los alcances físicos de B24/B25/B27 permanecen suspendidos; validación física pendiente.
- **Fase III-C — Software B24/B25/B27 (DEC-B24-001):** firmware portable y adaptadores host/ESP32/SCL implementados; integración con el banco virtual mediante frontera HIL; robustez medida en host (0 asignaciones en control, 600 000 ciclos/10 min virtuales, ≈30,2 ns/ciclo host). **ESP32-S3 compilado y enlazado con ESP-IDF v5.4.5 (imagen 679 248 B); SCL bloqueado por TIA Portal propietario.** Sin flasheo, energización, HIL real, WCET, jitter ni validación física.
- **B22 — Aprobado v0.3 (mandato 2026-12-06):** catálogo de equipos que ControlCore puede operar para las siete familias y 16 variantes; requisitos eléctricos/térmicos/mecánicos/de sensado/comunicaciones; separación de componentes propios, externos comunes y externos específicos; validación modular M0 HIL, M1 potencia LV, M2 potencia HV con máquinas externas, M3 comunicaciones compartidas, M4 EMC/seguridad acreditados y M5 piloto; plataformas ESP32-S3/S7-1200 G2 y arquitecturas A/B/C conservadas. BOM de validación: bienes base USD 8.740, condicionales USD 4.200 y servicios externos USD 10.000 (estimación ±30 %); no se compran por defecto dinamómetro, instrumentación, máquinas AC, PLC/HMI ni laboratorio EMC. **Aprobada; la aprobación no autoriza compras, energización, pruebas físicas ni inicio de B23.**
- **B39.0 — Aceptado formalmente el 2026-12-06 (DEC-B39-001):** arquitectura y especificación de la estación espacial 2D; **reutilización efectiva y adaptación selectiva del núcleo gráfico propio de makeAutomatic** (geometría, escena, renderizado SVG, componente, símbolos, estilos y actualización incremental), con inventario, reglas de renombrado y brechas verificadas; separación entre geometría, topología funcional, simulación y control; contratos `controlcore.spatial/1`, `controlcore.scene/1`, `controlcore.symbols/1` y `controlcore.spatial.bundle/1`; componente `ControlCoreSpatial2D`; catálogo de siete familias, 16 variantes y equipos asociados; navegación, edición, capas, escalas, LOD y deshacer/rehacer; integración dinámica con magnitudes, estados, alarmas, protecciones y escenarios; persistencia PostgreSQL con revisiones e integridad; matriz de requisitos derivados y criterios cuantificables por etapa. **Sin actividades físicas.**
- **B39.1 — Completado técnicamente, pendiente de aceptación formal:** núcleo gráfico copiado y adaptado en `ui/src/spatial/vendor/` (R-GEO, R-SCENE, R-RENDER, R-COMP, R-SYM, R-CSS, R-PATCH); componente `ControlCoreSpatial2D` en React/TypeScript; contratos propios, milímetros, y-arriba y renombrado completo; demostrador aislado `ui/spatial-demo.html` con escenas de 48, 250 y 1.000 equipos; build de producción; 11 pruebas nuevas (18 en total); 31 comprobaciones de equivalencia; presupuestos S1/S2 superados (render p95 3,3/5,2 ms; pan 1,6/3,8 ms; hit 0,1 ms; heap 7,4/25,7 MB). **Sin API, PostgreSQL ni núcleo C++20; sin actividades físicas.**
- **B39.7 — Completado técnicamente, pendiente de aceptación formal:** matriz de 26 requisitos con evidencia; rendimiento S1/S2/S3 (p95 3,9/5,4/5,3 ms; pan 1,6/3,5/4,0 ms; hit 0,1/0,1/0,2 ms; heap 9,5/17,1/27,2 MB); seguridad XSS/bundles/permisos; regresión UI 58, API 21+1 PostgreSQL, Playwright 6. **Fase VII cerrada técnicamente; sin aceptación formal ni declaración de seguridad/PL/SIL.**
- **B39.6 — Completado técnicamente, pendiente de aceptación formal:** persistencia PostgreSQL con `spatial_document`, `spatial_revision`, `spatial_head` y `spatial_audit`; revisiones inmutables, concurrencia optimista con 409 y auditoría; API de listado, lectura, creación, guardado, historial, importación y exportación; bundles atómicos con SHA-256 y rechazo de rutas/checksums inválidos; UI de guardar/cargar/exportar; 5 pruebas nuevas (1 PostgreSQL real). **Sin cambios en núcleo C++20 ni actividades físicas.**
- **B39.5 — Completado técnicamente, pendiente de aceptación formal:** adaptador de telemetría con frescura y estados `valid/stale/invalid/unknown`; alarmas y protecciones visibles sin anulación; mandos solo por API/B16 con rechazo en `edit`, `view` y sin rol; escenarios reproducibles por semilla/digest; representación de ejes y arquitecturas A/B/C; 8 pruebas nuevas (57 en total). **Sin núcleo C++20, PostgreSQL ni actividades físicas.**
- **B39.4 — Completado técnicamente, pendiente de aceptación formal:** validación de puertos y rutas eléctricas, mecánicas, de comunicación y de contención; dominio/tipo, cardinalidad, extremos, buses y ciclos; `FunctionalTopologyPort` de solo lectura; rebind explícito y validado; informe de cobertura; 4 pruebas nuevas (49 en total). **Sin API, PostgreSQL, núcleo C++20 ni actividades físicas.**
- **B39.3 — Completado técnicamente, pendiente de aceptación formal:** editor integrado en `ui/src/App.tsx` y `SpatialWorkspace`; selección múltiple, marquesina, rotación, alineación, distribución, snapping 1/10/100 mm y 15°, edición de rutas y rebind, capas con bloqueo, LOD y deshacer/rehacer de 100 pasos; duplicar no crea topología; 10 pruebas nuevas (45 en total). **Sin API, PostgreSQL, núcleo C++20 ni actividades físicas.**
- **B39.2 — Completado técnicamente, pendiente de aceptación formal:** validadores completos de `spatial/1`, `scene/1` y `symbols/1`; canonicalización con claves/IDs ordenados, mm enteros, ángulos a 0,001° y SHA-256; sellado y verificación de integridad; catálogo industrial de 66 entradas con 7 familias, 16 variantes, puertos tipados y símbolo de reserva; generación determinista desde plantillas con equipos no colocados y conexiones omitidas explícitas; 17 pruebas nuevas (28 en total) y build superado. **Sin API, PostgreSQL, núcleo C++20 ni actividades físicas.**
- **B40.0 — Completado técnicamente, pendiente de aceptación formal (DEC-B40-001):** arquitectura del módulo de reportes e históricos; separación entre adquisición, persistencia, composición, presentación y control; contratos `controlcore.history/1`, `controlcore.report/1`, `controlcore.report.template/1` y `controlcore.report.export/1`; modelo temporal, identidad, cobertura y calidad; adquisición desacoplada con descarte explícito; esquema PostgreSQL, índices, retención y archivo; motor determinista de consultas e indicadores; API y permisos; interfaz operativa; exportaciones CSV/PDF; 40 requisitos derivados; matriz de reutilización con procedencia, commits y checksums; presupuestos y criterios por etapa. **Sin código funcional, dependencias nuevas ni actividades físicas. Fase VIII abierta en ese momento; cerrada técnicamente en B40.6.**
- **B40.1 — Completado técnicamente, pendiente de aceptación formal:** adquisición desacoplada con cola acotada y descarte visible; muestras, intervalos de estado, sesiones, eventos proyectados y huecos; esquema PostgreSQL aditivo con índices; retención por categoría y archivo verificado antes de borrar; API `/api/v1/history/*`; 4 pruebas nuevas, 1 PostgreSQL real y 21 de regresión. **Sin modificaciones del núcleo C++20 ni actividades físicas.** Evidencia en `docs/05-validacion/validacion-B40.1.md`.
- **B40.2 — Completado técnicamente, pendiente de aceptación formal:** contrato `controlcore.report/1`, catálogo de 16 informes, plantillas, identidad y hash; motor determinista con estadísticos, series, estados, potencia/energía, alarmas y comparaciones; API de catálogo, plantillas, previsualización y archivo; 3 pruebas nuevas, 2 PostgreSQL real, determinismo y permisos. **Sin modificaciones del núcleo C++20 ni actividades físicas.** Evidencia en `docs/05-validacion/validacion-B40.2.md`.
- **B40.3 — Completado técnicamente, pendiente de aceptación formal:** sección «Reportes e históricos» con filtros por informe, plantilla, instalación, período, escenario y simulación; indicadores, gráficas SVG accesibles, tablas, estados vacíos y avisos; acceso contextual desde la estación 2D; 3 pruebas nuevas y 61 UI; build superado. **Sin modificaciones del núcleo C++20 ni actividades físicas.** Evidencia en `docs/05-validacion/validacion-B40.3.md`.
- **B40.4 — Completado técnicamente, pendiente de aceptación formal:** CSV UTF-8 con BOM, escape de fórmulas y muestras filtradas; PDF profesional con portada, resumen, conclusiones, tablas, gráficas, cabecera/pie y paginación; manifiesto `controlcore.report.export/1` con SHA-256; API y botones de exportación; ReportLab 4.4.4 (BSD) y Pillow 13.0.0; 3 pruebas nuevas, PDF de 3 páginas inspeccionado y determinismo verificado. **Sin modificaciones del núcleo C++20 ni actividades físicas.** Evidencia en `docs/05-validacion/validacion-B40.4.md`.
- **B40.5 — Completado técnicamente, pendiente de aceptación formal:** alcance espacial B39 por instalación, equipo y eje; contexto de equipo desde la estación; R-SIM-01 y R-SIM-02 con sesiones, semilla, dominio de reloj y condiciones declaradas; comparación sin causalidad; 1 prueba nueva y 62 UI. **Sin duplicar geometría, topología ni simulación; sin modificaciones del núcleo C++20 ni actividades físicas.** Evidencia en `docs/05-validacion/validacion-B40.5.md`.
- **B40.6 — Completado técnicamente, pendiente de aceptación formal:** validación de los 40 requisitos, 16 informes y 4 contratos; 33 pruebas API, 2 PostgreSQL real, 62 UI, 2 Playwright, PDF de 3 páginas inspeccionado y rendimiento integrado en memoria y PostgreSQL; matriz de cumplimiento y desviaciones registradas. **Fase VIII cerrada técnicamente; sin modificaciones del núcleo C++20 ni actividades físicas.** Evidencia en `docs/05-validacion/validacion-B40.6.md` y `docs/05-validacion/matriz-cumplimiento-B40.md`.
- **B41.0 — Aceptado formalmente (DEC-B41-001):** arquitectura integral de la Fase IX con seis bloques B41–B46; separación estricta de diseño, simulación, ejecución, supervisión y protección; seis contratos propios `controlcore.project/1`, `controlcore.sizing/1`, `controlcore.application/1`, `controlcore.tuning/1`, `controlcore.sequence/1` y `controlcore.commissioning/1`; identidades, revisiones, clases de dato, unidades, incertidumbre y validez; persistencia PostgreSQL aditiva, permisos y flujo de ingeniería; fundamentos científicos y referencias; matriz de reutilización con cuatro orígenes en solo lectura; 72 requisitos derivados; presupuestos cuantitativos; 25 etapas implementables con criterios; riesgos y decisiones abiertas. **Sin código funcional, dependencias nuevas, modificaciones de bases de datos ni actividades físicas. Fase IX abierta; B41.1–B46.4 no iniciados.** Evidencia en `docs/02-arquitectura/arquitectura-fase-IX.md`, `docs/02-arquitectura/contratos-fase-IX.md`, `docs/04-modulos/fase-IX-B41-B46.md`, `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md` y `docs/05-validacion/estrategia-validacion-fase-IX.md`.
- **B46.4 — Completado técnicamente, pendiente de aceptación formal (DEC-B46-001):** Fase IX cerrada técnicamente; 24 etapas implementadas; 72 requisitos en matriz de cumplimiento; integración proyecto→dimensionamiento→aplicación→sintonización→secuencia→puesta en marcha→informe; PostgreSQL 18.7 real aislado; UI de ingeniería; presupuestos medidos y desviaciones registradas. **Sin actividades físicas, compras, energización ni declaraciones de seguridad o conformidad.**
- **CC-IVV-00/00.1 — Completado documentalmente, pendiente de aprobación:** programa de validación científica y tecnológica internacional; línea base `ed7a8f94`; inventario de 103 capacidades; 19 oleadas y 91 experimentos; comparadores verificados; fuentes adicionales incorporadas; brechas declaradas; F01–F03 verificados resueltos. **Sin ejecución de experimentos, sin cambios de código y sin declarar conformidad o validación física.** Documentos en `docs/05-validacion/ivv/`.

El cierre de B2–B5 es documental. No autoriza implementación, energización ni pruebas físicas. Se conservan pendientes de hardware (B22), cobertura diagnóstica, PL/SIL, evaluación de riesgos y validación física.

### Refactorización selectiva R1–R4

Implementada y verificada con pruebas focalizadas sobre la línea base
`a001abb9c437a0ed41720764c64cd93ade1fbe70`. Mediciones locales en Mac mini
Mac14,3 con Apple M2, macOS arm64, Python 3.15.2 y Node.js 26.14.0.

| Intervención | Evidencia y alcance |
|---|---|
| R1 | Una preparación de metadatos sustituye dos bloques de nueve líneas. Para dimensionamiento y sintonización se compararon los documentos guardados con la línea base y se verificaron SHA-256, validación específica, permisos, estados congelados y rechazo de una de dos escrituras simultáneas con la misma revisión en el almacén en memoria. |
| R2 | Medianas de cinco series de cuatro informes completos con fecha fija y 20 ejecuciones por protocolo con actividad. Con 32 protocolos, 3,393 → 2,684 ms por informe. Con 256, 74,985 → 21,133 ms. Los documentos coincidieron íntegramente en cuatro tamaños (0, 1, 32, 256), con protocolos sin ejecuciones y ejecuciones intercaladas. El índice requiere memoria auxiliar proporcional a las ejecuciones. |
| R3 | En jsdom con el lienzo simulado, mediana de cinco series de 25 renders con selección estable y 32 equipos, 2,467 → 2,410 ms por render. Las llamadas a `placements.find` bajaron de 100 a 75 y las lecturas de telemetría de 50 a 25 por serie. Se verificaron cambio de selección, nueva revisión, actualización de telemetría y caducidad sin cambio de tick. Pasaron también los tres casos existentes de `workspace-b47.test.tsx`. La reducción de trabajo se verificó por conteo. El tiempo de jsdom no mide el rendimiento del lienzo en navegador. |
| R4 | Medianas de siete series de 2.000 llamadas al bloque de conteo del middleware, con tres ventanas pobladas. Con 8 clientes por segundo, 0,958 → 0,391 µs por petición. Con 1.024, 56,304 → 0,412 µs. Se verificaron aislamiento por cliente, expiración tras cambio de segundo e inactividad, límites 413/429, correlación y 201 solicitudes concurrentes en un bucle de eventos. El tiempo excluye transporte y construcción de la respuesta HTTP. |

Los resultados corresponden a cargas locales controladas. Quedan fuera de esta
verificación PostgreSQL, la latencia HTTP de extremo a extremo y navegadores reales.

## 8. Seguridad y trazabilidad transversales

La seguridad, la trazabilidad y la verificación se aplican en todos los bloques. Ningún bloque declara conformidad industrial, aceptación de riesgos ni aptitud para uso industrial sin evaluación y evidencia.

Las pruebas virtuales se registran como evidencia de simulación; las pruebas físicas requieren autorización independiente y expresa.

## 9. Referencias

- `README.md`
- `AGENTS.md`
- `docs/07-roadmap/plan-maestro.md`
- `docs/00-gobierno/metodologia-diseno.md`
- `docs/01-requisitos/README.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/01-requisitos/requisitos-no-funcionales.md`
- `docs/01-requisitos/restricciones-sistema.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/06-decisiones/consolidacion-decisiones-B2.5.md`
- `docs/06-decisiones/registro-decisiones.md`
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md`
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md`
- `docs/06-decisiones/registro-decisiones.md`
- `docs/02-arquitectura/arquitectura-general.md`
- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md`
- `docs/02-arquitectura/contratos-espaciales-B39.md`
- `docs/06-decisiones/decision-B39-001-arquitectura-espacial.md`
- `docs/05-validacion/validacion-B39.1.md`
- `docs/02-arquitectura/arquitectura-reportes-B40.md`
- `docs/02-arquitectura/contratos-reportes-B40.md`
- `docs/02-arquitectura/matriz-reutilizacion-B40.md`
- `docs/04-modulos/reportes-B40.md`
- `docs/06-decisiones/decision-B40-001-modulo-reportes.md`
- `docs/02-arquitectura/arquitectura-fase-IX.md`
- `docs/02-arquitectura/contratos-fase-IX.md`
- `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md`
- `docs/04-modulos/fase-IX-B41-B46.md`
- `docs/05-validacion/estrategia-validacion-fase-IX.md`
- `docs/06-decisiones/decision-B41-001-arquitectura-fase-IX.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/05-validacion/estrategia-pruebas.md`
- `docs/07-roadmap/plan-maestro.md`

## 10. Historial de cambios

- **0.1 — 2026-12-06 — Plan maestro:** formalización de seis fases y 38 bloques, dependencias, entregables, criterios de cierre, concurrencia y tratamiento de G1–G9. Plan aprobado; no selecciona tecnologías ni autoriza implementación o pruebas físicas.
- **0.2 — 2026-12-06 — B2–B5:** actualización del avance real: B2 en curso con propuestas de cierre; B3–B5 en curso con arquitectura, diseño, riesgos y validación propuestos. Ningún bloque declarado completado; sin autorización de implementación ni pruebas.
- **0.3 — 2026-12-06 — Cierre B2–B5:** B2–B5 completados documentalmente por DEC-GOB-033; B6 preparado y no autorizado; pendientes físicos y de validación conservados.
- **0.4 — 2026-12-06 — B6:** motor de simulación determinista implementado; pruebas unitarias de RK4, reloj, multirritmo, eventos, reinicio y determinismo superadas; sin pruebas físicas.
- **0.5 — 2026-12-06 — B7:** biblioteca de siete familias y variantes implementada; pruebas matemáticas superadas; B33–B36 conservados para integración, control y validación, sin duplicar modelos físicos.
- **0.6 — 2026-12-06 — B8:** alimentación y electrónica de potencia implementadas; modelos promediados y explícitos, fallas reproducibles, balances energéticos e integración con B6/B7; validación física y controladores conservados como pendientes.
- **0.7 — 2026-12-06 — B9:** sensores, cargas y actuadores emulados implementados; fallas reproducibles e integración con B6/B7/B8; B10/B12/B15 y validación física conservados como pendientes.
- **0.8 — 2026-12-06 — B10:** periféricos, buses e interfaces virtuales implementados; registros, temporización, transacciones y errores verificados; B11, hardware y validación física conservados como pendientes.
- **0.9 — 2026-12-06 — B11:** Modbus RTU y drivers sobre dispositivos emulados implementados; CRC, tramas, transacciones, timeout, reintentos, excepciones, estado seguro y determinismo verificados; B12, hardware y validación física conservados como pendientes.
- **0.10 — 2026-12-06 — B12:** inyección de fallas y escenarios reproducibles implementados; cobertura de 50 tipos documentada; Fase II completada en simulación; B13–B38, hardware y validación física conservados como pendientes.
- **0.11 — 2026-12-06 — B12 cobertura completa:** 35 escenarios y 50/50 tipos de falla con activación, efecto observable y digest reproducible; 11 pruebas y 272 comprobaciones; sin cambio de alcance ni inicio de B13.
- **0.12 — 2026-12-06 — B13:** núcleo portable y contratos HAL implementados; ejecutor determinista, kernel, adaptadores B10/B11 y enganche B6; integración con B12 verificada; Fase III iniciada; B14–B38, hardware y validación física conservados como pendientes.
- **0.13 — 2026-12-06 — B14:** regulación PI, filtro, rampas, inversión, envolvente, medición M/T, frenado y tarea de 1 ms implementados; métricas aprobadas verificadas en simulación; B15–B38, hardware y validación física conservados como pendientes.
- **0.14 — 2026-12-06 — B15:** supervisión y protecciones implementadas; umbrales, tiempos, histéresis, prioridades, enclavamiento, parada, confirmación y restablecimiento verificados en simulación; 15 pruebas y 171 comprobaciones; escenarios B12 reutilizados; B16–B38, hardware, PL/SIL y validación física conservados como pendientes.
- **0.15 — 2026-12-06 — B15 observabilidad térmica:** corregida la brecha que suprimía la evaluación térmica sin respuesta ante sensor inválido/obsoleto; protección de observabilidad térmica de motor y potencia, inhibición inmediata de habilitación, parada controlada, bloqueo térmico y restablecimiento condicionado; 17 pruebas y 212 comprobaciones; B16–B38, hardware, PL/SIL y validación física conservados como pendientes.
- **0.16 — 2026-12-06 — B15 diagnóstico y B16:** cobertura de frescura, coherencia y plausibilidad de sensores sin usar banderas del simulador; máquina de estados, comandos, habilitación efectiva, atascada baja/alta, prioridad B15 y reset condicionado; B15 19 pruebas y 330 comprobaciones; B16 12 pruebas y 133 comprobaciones; B17–B38, hardware, PL/SIL y validación física conservados como pendientes.
- **0.17 — 2026-12-06 — B17:** configuración versionada, SHA-256, doble ranura, recuperación y reprovisión; matriz C1/C2/C3, roles, sesión y autorización; aplicación verificada y reversión; auditoría append-only con retención anual; frontera PostgreSQL de la API y modo degradado; integración B13–B16; 17 pruebas y 178 comprobaciones; B18–B38, hardware, PL/SIL y validación física conservados como pendientes.
- **0.18 — 2026-12-06 — B18:** diagnóstico, eventos, fallas, alarmas y protecciones; retención 90 días/año; integración B13–B17; PostgreSQL 18.7 real con migraciones, transacciones, append-only, indisponibilidad y reconexión; 4 pruebas/85 comprobaciones de núcleo y 42 de integración; B19–B38, hardware, PL/SIL y validación física pendientes.
- **0.19 — 2026-12-06 — B19:** comunicaciones e integración industrial; mensajes con integridad SHA-256, supervisión de enlace y respuesta segura; comandos a B16, configuración a B17 y alarmas a B18 sin duplicar su lógica; reconexión y resincronización; Modbus RTU con drivers B11 y escenarios B12; 15 pruebas y 127 comprobaciones; B20–B38, hardware, PL/SIL y validación física pendientes.
- **0.20 — 2026-12-06 — B20:** aplicación e interfaz gráfica; FastAPI y React/TypeScript sobre runtime pybind11 B13–B19; autenticación local, sesiones y roles; comandos con etapas; configuración y auditoría por B17; eventos y alarmas B18; comunicación y degradación visibles; PostgreSQL 18.7 propiedad de la API con append-only; 12 pruebas API, 1 de integración PostgreSQL y 6 de UI; laboratorio local; B21–B38, hardware, PL/SIL y validación física pendientes.
- **0.21 — 2026-12-06 — B21:** validación integral virtual y cierre de Fase III; Playwright, persistencia de usuarios/sesiones, autonomía e indisponibilidad de PostgreSQL, determinismo, prioridad de protecciones y ausencia de reanudación; anomalías corregidas; matriz de 53 requisitos; regresión final 190 casos/1953 comprobaciones C++, 42 PostgreSQL, 15 API, 1 API PostgreSQL, 6 UI y 4 Playwright; B22–B38, validación física, PL/SIL y aceptación de riesgos pendientes.
- **0.22 — 2026-12-06 — B22:** propuesta de plataformas ESP32-S3 y Siemens S7-1200 G2; arquitecturas A/B/C; selección de motor, puente, fuente, encoder, sensores, almacenamiento y seguridad; BOM y costos por arquitectura; resolución documental de P-B35-01 a P-B35-23; tratamiento de RF-019, RF-020, RNF-005 y SR-011; riesgos y trazabilidad. **Pendiente de aprobación del propietario; sin compras, energización, pruebas físicas ni inicio de B23.**
- **0.23 — 2026-12-06 — Fase virtual integral (DEC-B21-002):** reapertura de B14–B21 sin invalidar evidencias; reordenamiento del alcance virtual de B33–B38 antes de B22; suspensión de B22–B32; control multifamilia, multieje, Modbus TCP, Ethernet, PROFINET, OPC UA, ESP32/PLC A/B/C; validación virtual y matriz de cobertura; sin compras, energización, pruebas físicas ni integración física.
- **0.24 — 2026-12-06 — Brechas B17/B18/B19/B33:** configuración multifamilia persistente con autorización, auditoría y recuperación PostgreSQL; diagnóstico de familia persistido y visible hasta UI/API; Modbus TCP y OPC UA sobre socket TCP real; PROFINET controlador-dispositivo virtual con IO/DCP/watchdog; corregida la dependencia circular B21/B33–B38. Persisten microstepping de 2 fases, precisión de inducción/síncrona/SRM y pilas completas PROFINET/OPC UA; fase III-B abierta. Sin compras, energización ni integración física.

- **0.25 — 2026-12-06 — Cierre virtual de Fase III-B (DEC-B21-002):** microstepping y seguimiento angular de paso a paso de dos fases; corrección del signo de par de inducción, modelo síncrono en el marco del rotor con FOC y amortiguamiento del SRM; precisión ≤5 % en los regímenes evaluados; PROFINET con DCP/GSDML/diagnóstico/watchdog/RT-IRT temporal y OPC UA funcional ampliado; evidencias y matrices actualizadas. B22–B32 suspendidos; sin validación física.
- **0.26 — 2026-12-06 — Corrección puntual del cierre virtual:** separación explícita entre régimen estacionario (error ≤5 %) y transitorio (sobreimpulso acotado y asentamiento ≤3 s) en las 16 variantes; OPC UA cifrado y firmado con Basic256Sha256 SignAndEncrypt, certificados X.509 y trust store mediante asyncua 2.2.0 en la capa API, con rechazo de certificados no autorizados y clientes sin cifrado. Fase III-B cerrada en alcance virtual; B22–B32 suspendidos.
- **0.27 — 2026-12-06 — B22 reactivado (propuesta multifamilia):** alcance de las siete familias y 16 variantes; reutilización de la base A/B/C; componentes comunes, compartidos por grupo y específicos; máquinas DC compound, BLDC, PMSM SPM/IPM, inducción jaula/bobinado, síncrona saliente/cilíndrica, paso a paso híbrido 2f/3f/PM/VR y SRM; grupos LV 48 V y HV 400 V; fuente de campo; dinamómetro, transductor de par e instrumentación; BOM multifamilia y costos estimados; decisiones abiertas y solicitud de aprobación. B22 pendiente de aprobación; B23–B32 suspendidos; sin compras, energización ni pruebas físicas.
- **0.28 — 2026-12-06 — Reformulación B22:** B22 deja de proponer un laboratorio completo y pasa a catálogo operativo de equipos para las siete familias y 16 variantes, requisitos de compatibilidad, componentes propios/externos y validación modular HIL/bancos compartidos/instalaciones externas; BOM exclusiva de adquisiciones justificadas (bienes base, condicionales y servicios). B22 pendiente de aprobación; B23–B32 suspendidos; sin compras, energización ni pruebas físicas.
- **0.29 — 2026-12-06 — Cierre software B24/B25/B27 (DEC-B24-001):** B22 v0.3 aprobado; firmware portable sobre núcleo C++20, adaptadores HAL host/ESP32/SCL, persistencia de doble ranura y watchdog; frontera HIL y enlace de dispositivo; equivalencia con la plataforma virtual y cobertura de 7 familias/16 variantes; robustez host con 0 asignaciones, 600 000 ciclos y corrección demostrada de la parada externa; 22 casos/296 comprobaciones nuevas; ESP-IDF y SCL no compilados por ausencia de herramientas; alcances físicos y B23/B26/B28–B32 suspendidos.
- **0.30 — 2026-12-06 — Compilación objetivo B24:** firmware ESP32-S3 compilado y enlazado con ESP-IDF v5.4.5 y xtensa-esp-elf-gcc 14.2.0; corregidos dos errores demostrados (`mcpwm_cmpr_handle_t` y conversión explícita a `double`); artefactos `controlcore_esp32s3.bin` (679 248 B) y `.elf`; SCL bloqueado por ausencia de TIA Portal licenciado en macOS arm64; sin flasheo, energización ni validación física.
- **0.31 — 2026-12-06 — B39.0 arquitectura espacial 2D:** nueva Fase VII con B39.0–B39.7; B39.0 completado técnicamente y pendiente de aceptación formal; arquitectura de estación espacial 2D, estrategia de reutilización autónoma, separación geometría/topología/simulación/control, cuatro contratos versionados, componente React/TypeScript, catálogo 7 familias/16 variantes, conectividad, dinámica, escenarios, persistencia PostgreSQL, presupuestos de rendimiento y matriz de requisitos derivados. B1–B38 conservan sus aceptaciones; B39.1–B39.7 no autorizados; sin código funcional ni actividades físicas.
- **0.32 — 2026-12-06 — Corrección B39.0 (reutilización efectiva):** se sustituye la reimplementación conceptual por reutilización efectiva y adaptación selectiva del núcleo gráfico propio de makeAutomatic; inventario R-GEO/R-SCENE/R-RENDER/R-COMP/R-SYM/R-CSS/R-PATCH, procedencia con checksums y reglas de renombrado; B39.1 y B39.3 actualizados para incorporar el código compatible; sin reimplementar módulos compatibles y con desarrollo nuevo solo de capacidades ausentes. B39.0 permanece pendiente de aceptación formal; B39.1–B39.7 no autorizados; sin código funcional ni actividades físicas.
- **0.39 — 2026-12-06 — B39.7 completado técnicamente y Fase VII cerrada:** matriz completa de 26 requisitos; presupuestos S1/S2/S3 superados; seguridad de símbolos, bundles, permisos y comandos; regresión UI 58, API 21 + PostgreSQL espacial y Playwright 6. B39.7 y la Fase VII quedan pendientes de aceptación formal; sin actividades físicas ni declaraciones de seguridad/PL/SIL.
- **0.38 — 2026-12-06 — B39.6 completado técnicamente:** persistencia espacial PostgreSQL con revisiones inmutables, cabeza optimista, auditoría y bundles atómicos/deterministas; API y UI de guardar/cargar/exportar; 5 pruebas nuevas, una contra PostgreSQL real. B39.6 pendiente de aceptación formal; B39.7 no autorizado; sin cambios en núcleo C++20 ni actividades físicas.
- **0.37 — 2026-12-06 — B39.5 completado técnicamente:** telemetría con frescura y estados sin valores ficticios; alarmas/protecciones visibles; comandos exclusivamente por API/B16 con rechazo en edición y sin rol; escenarios reproducibles; ejes y arquitecturas A/B/C; 8 pruebas nuevas (57 en total). B39.5 pendiente de aceptación formal; B39.6–B39.7 no autorizados; sin núcleo C++20, PostgreSQL ni actividades físicas.
- **0.36 — 2026-12-06 — B39.4 completado técnicamente:** conectividad de los tres dominios con puertos, cardinalidad, buses y ciclos; puerto funcional de solo lectura; rebind validado y auditables; informe de cobertura; 4 pruebas nuevas (49 en total). B39.4 pendiente de aceptación formal; B39.5–B39.7 no autorizados; sin API, PostgreSQL, núcleo C++20 ni actividades físicas.
- **0.35 — 2026-12-06 — B39.3 completado técnicamente:** editor integrado sobre el componente adaptado; selección múltiple y marquesina; rotación, alineación, distribución, snapping y rutas; capas bloqueables y deshacer/rehacer de 100 pasos; duplicar sin crear topología; 10 pruebas nuevas (45 en total); build superado. B39.3 pendiente de aceptación formal; B39.4–B39.7 no autorizados; sin API, PostgreSQL, núcleo C++20 ni actividades físicas.
- **0.34 — 2026-12-06 — B39.2 completado técnicamente:** validadores de `spatial/1`, `scene/1` y `symbols/1`; canonicalización y SHA-256 con round-trip y detección de manipulación; catálogo de 66 entradas (7 familias, 16 variantes) con puertos; generación determinista desde plantilla/catálogo con no colocados y conexiones omitidas; 17 pruebas nuevas (28 en total). B39.2 pendiente de aceptación formal; B39.3–B39.7 no autorizados; sin API, PostgreSQL, núcleo C++20 ni actividades físicas.
- **0.33 — 2026-12-06 — B39.0 aceptado y B39.1 completado técnicamente:** aceptación formal de B39.0; apertura de B39.1; núcleo gráfico adaptado, componente `ControlCoreSpatial2D`, contratos propios en mm/y-arriba, demostrador aislado y escenas S1/S2; build, 11 pruebas nuevas (18 en total), 31 comprobaciones de equivalencia y presupuestos de rendimiento superados; corrección de umbrales LOD a px/mm. B39.1 pendiente de aceptación formal; B39.2–B39.7 no autorizados; sin API, PostgreSQL, núcleo C++20 ni actividades físicas.
- **0.40 — 2026-12-06 — B40.0 arquitectura de reportes e históricos:** nueva Fase VIII con B40.0–B40.6; arquitectura de observación desacoplada del control; cuatro contratos propios; modelo temporal, identidad, cobertura y calidad; adquisición, persistencia PostgreSQL, retención y archivo; consultas e indicadores deterministas; API y permisos; interfaz operativa; exportaciones CSV/PDF; 40 requisitos derivados; matriz de reutilización con tres orígenes propios, commits y checksums; presupuestos y criterios por etapa. B40.0 completado técnicamente y pendiente de aceptación formal; B40.1 no autorizado; sin código funcional, dependencias nuevas ni actividades físicas.
- **0.41 — 2026-12-06 — B40.1 adquisición y persistencia histórica:** cola acotada, descarte explícito y huecos; muestras, intervalos de estado, sesiones y eventos proyectados; esquema PostgreSQL aditivo; índices; retención por categoría y archivo con SHA-256; API de históricos; 4 pruebas nuevas, 1 PostgreSQL real y 21 de regresión. B40.1 completado técnicamente y pendiente de aceptación formal; B40.2 no iniciado; sin modificaciones del núcleo ni actividades físicas.
- **0.42 — 2026-12-06 — B40.2 consultas, estadísticas e indicadores:** contrato de informe, catálogo de 16 informes, plantillas, identidad y hash; motor determinista de estadísticos, series, estados, potencia, alarmas y comparaciones; API de previsualización y archivo; 3 pruebas nuevas, 2 PostgreSQL real y 20 de regresión. B40.2 completado técnicamente y pendiente de aceptación formal; B40.3 no iniciado; sin modificaciones del núcleo ni actividades físicas.
- **0.43 — 2026-12-06 — B40.3 interfaz operativa:** pestaña «Reportes», filtros, indicadores, gráficas SVG accesibles, tablas, estados vacíos, avisos de simulación y acceso contextual desde la estación 2D; 3 pruebas nuevas y 61 UI; build superado. B40.3 completado técnicamente y pendiente de aceptación formal; B40.4 no iniciado; sin modificaciones del núcleo ni actividades físicas.
- **0.44 — 2026-12-06 — B40.4 exportaciones CSV/PDF:** CSV con BOM, escape de fórmulas y muestras filtradas; PDF con identidad, portada, resumen, conclusiones, tablas, gráficas y paginación; manifiesto de exportación con SHA-256; ReportLab 4.4.4 y Pillow 13.0.0; 3 pruebas nuevas, inspección visual y determinismo. B40.4 completado técnicamente y pendiente de aceptación formal; B40.5 no iniciado; sin modificaciones del núcleo ni actividades físicas.
- **0.45 — 2026-12-06 — B40.5 integración espacial y escenarios:** alcance B39 por instalación, equipo y eje; contexto desde la estación; R-SIM-01 y R-SIM-02 con sesiones, semilla y condiciones declaradas; comparación sin causalidad; 1 prueba nueva y 62 UI. B40.5 completado técnicamente y pendiente de aceptación formal; B40.6 no iniciado; sin modificaciones del núcleo ni actividades físicas.
- **0.46 — 2026-12-06 — B40.6 validación integral y cierre técnico de Fase VIII:** 40 requisitos, 16 informes y 4 contratos; comparación temporal; pruebas API, PostgreSQL aislado, UI y Playwright; PDF de 3 páginas inspeccionado; rendimiento integrado en memoria y PostgreSQL; matriz de cumplimiento y desviaciones. B40.1–B40.6 y la Fase VIII completadas técnicamente, pendientes de aceptación formal; sin desarrollo posterior a B40.6 ni actividades físicas.
- **0.47 — 2026-12-06 — B41.0 arquitectura integral de la Fase IX:** nueva Fase IX con B41–B46; arquitectura de proyectos, dimensionamiento, aplicaciones, sintonización, secuencias y puesta en marcha virtual; separación diseño/simulación/ejecución/supervisión/protección; seis contratos propios; identidades, revisiones, clases de dato, unidades, incertidumbre y validez; persistencia aditiva, permisos y flujo de ingeniería; fundamentos científicos y referencias; matriz de reutilización con cuatro orígenes en solo lectura; 72 requisitos derivados; presupuestos cuantitativos; 25 etapas implementables; riesgos y decisiones abiertas. B41.0 completado técnicamente y pendiente de aceptación formal; B41.1–B46.4 no iniciados; sin código funcional, dependencias nuevas, modificaciones de bases de datos ni actividades físicas.
- **0.48 — 2026-12-06 — Fase IX cerrada técnicamente:** B41.1–B46.4 implementados; seis contratos versionados; 72 requisitos cubiertos con matriz; proyectos, dimensionamiento, aplicaciones, sintonización, secuencias SFC/GRAFCET y puesta en marcha virtual; UI integrada; PostgreSQL real aislado; 39 pruebas de API/dominio, prueba integrada y prueba UI; presupuestos medidos; B41.0 aceptado y Fase IX pendiente de aceptación formal.
- **0.49 — 2026-12-06 — Auditoría técnica de la Fase IX:** B46 sobre simulador B7/B9 real; UI y protocolos configurables; prueba Playwright con PostgreSQL aislado; contenido documental B41; identificación B44 con validación separada; gating B15 en B45; expediente B40 consolidado; p95 reproducible; 6 requisitos parciales y bloqueos registrados en DEC-AUD-001. Fase IX pendiente de aceptación formal.
- **0.51 — 2026-12-06 — Consolidación C01–C09:** alternativa maxon verificada; simulación multiaje y ocho aplicaciones sobre núcleo; sintonización limitada por aplicación/B15; familia B40 `R-ING-01` con nueve secciones y CSV/PDF; 69/72 requisitos; C05.2/C05.3 y C06 bloqueados por autorización del núcleo/B18; C02/C08 parciales. Fase IX pendiente de aceptación formal.
- **0.52 — 2026-12-06 — Resolución P01–P05:** C08 completado con formularios estructurados, editor SFC y constructor de protocolos sin edición JSON; C07 con nueve informes individuales R-ING-01 almacenados y exportables; C02 completado con multieje acoplado, relaciones, perturbaciones, persistencia y visualización B39; C05.2/C05.3 siguen bloqueados; C06 resuelto mediante puente B45→B18 desacoplado; validación con PostgreSQL aislado, navegador real y p95 (multieje 626,676 ms / 60.000 ms); 71/72 requisitos, REQ-B45-006 parcial; Fase IX pendiente de aceptación formal.
- **0.53 — 2026-12-06 — Cierre técnico R01–R06 y runtime SFC L2:** análisis de impacto y línea base del ciclo; intérprete SFC C++20 de memoria fija integrado en `Runtime::step_once`; plan nativo derivado del artefacto; B15 con prioridad absoluta, comandos solo por B16 y eventos/alarmas B18 en el mismo scan; equivalencia L2/L3 15/15 scans; 1.000.000 scans, 0 asignaciones, p99 1,2 µs aislado y 41,5 µs en ciclo completo; watchdog y saturación seguros; PostgreSQL aislado y navegador real verifican ejecución y recuperación histórica; desviación de límite de cuerpo corregida; alternativa maxon verificada NRND; nueve informes medidos individualmente; 72/72 requisitos técnicos; Fase IX pendiente de aceptación formal.
- **0.54 — 2026-12-06 — B47.0–B47.7 Fase X:** arquitectura y contratos aditivos de la biblioteca de componentes industriales dinámicos; catálogo ampliado conservando 66 símbolos; vinculación física de propiedades visuales; animación determinista con tiempo de simulación; composición con relaciones explícitas; interfaz de biblioteca e inspector; ocho proyectos demostrativos con referencias analíticas; persistencia PostgreSQL aislada; familia de informes `R-ESP-01` con plano, inventario y evidencia gráfica; 25 tipos B40 preservados; B47 pendiente de aceptación formal; sin actividades físicas ni declaraciones de seguridad/PL/SIL.
- **0.55 — 2026-12-06 — Consolidación B47 (C01–C05):** ocho proyectos CC-P01–CC-P08 con requisitos, dimensionamiento, aplicaciones, secuencias SFC, escenarios, protocolos e informes reales; biblioteca permanente en la interfaz y PostgreSQL operativo; verificación de fidelidad, referencias analíticas, navegador real y PostgreSQL aislado; R-ESP-01 visible en el módulo general con evidencia persistida y plano SVG/PDF fiel; corrección de canonicalización numérica para archivado desde la UI; B47 pendiente de aceptación formal.
- **0.56 — 2026-12-06 — Aceptación formal B47 y C01–C05:** aceptación técnica de software y laboratorio virtual de B47.0–B47.7, 17 requisitos, CC-P01–CC-P08 permanentes y recuperables, integración R-ESP-01/B40, PDF/CSV y corrección REPORT_HASH_MISMATCH; B39, B40 y Fase IX conservan su estado; revisión manual integral de UX y de los proyectos de ingeniería pendiente; sin validación física, conformidad, PL/SIL ni aptitud industrial.
- **0.57 — 2026-12-07 — Correcciones de la auditoría estática:** PostgreSQL serializa las escrituras de la cadena global antes de bloquear las cabeceras. La restauración de proyecto y plano comparte una transacción, incluidas revisiones y auditorías. Supervisión conserva el sondeo nominal de un segundo con un solo lote activo y cancela el trabajo al cerrar sesión o desmontar. Las nuevas simulaciones usan UUID con el prefijo existente y se conservan las referencias históricas. Tres pruebas focalizadas de persistencia y cinco de UI superadas. Se conservan las aceptaciones y evidencias previas.

- **0.58 — 2026-12-07 — Fundamento IV-E (validación consolidada):** cierre de las 65 filas pendientes mediante referencias ya verificadas y derivaciones formales; 108 filas A, 0 B/C/D, 11 E y 32 F; F14/E04/A07 cerradas; 14 contratos de software clasificados F; X03 cerrada con Modbus V1.1b3; sin cambios de código ni pruebas nuevas. Aceptación científica condicionada al alcance A; Fundamento IV abierto por 11 filas E (IEC/ISO/PROFINET) y parámetros de fabricante pendientes. Dictamen en `docs/05-validacion/ACEPTACION_FUNDAMENTO_IV.md`. No se inicia Fundamento V.

- **0.59 — 2026-12-07 — Aceptación condicionada IV y apertura V:** makeAutomatic acepta formalmente el alcance científico de 108 filas A del Fundamento IV; 32 F excluidas y 11 E bloqueadas por normas inaccesibles. Se abre el Fundamento V (integridad, persistencia y datos; PostgreSQL 18/Debian 13/AWS económico) con auditoría estática de 14 componentes y 19 hallazgos (8 altos, 8 medios, 3 bajos). No se implementan correcciones ni se ejecutan pruebas/benchmarks/AWS. Dictamen en `docs/05-validacion/ACEPTACION_FUNDAMENTO_IV.md` y `docs/05-validacion/auditoria-fundamento-v.md`; V permanece abierto.

- **0.60 — 2026-12-07 — V-A integridad transaccional y esquemas:** migraciones 4–5 con checksum y advisory lock; atomicidad de instalación/creación/guardado/clonación/importación engineering+spatial; sync transaccional; desactivación de usuarios y sesiones atómica con rol vigente; reemplazo de permisos; verificación de auditoría completa >1000; `history_sample.value_numeric NUMERIC`; FKs validadas con detección de orphans. 23 pruebas PostgreSQL (10 V-A) y 28 no-PostgreSQL, 0 fallos; sin AWS ni benchmarks. V-F07, V-F11, V-F12 y V-F14–V-F19 quedan para V-B. Fundamento V abierto.

- **0.61 — 2026-12-07 — V-B concurrencia y eficiencia:** auditoría con advisory lock sólo en append (717,8→866,8 op/s; p95 32,8→26,7 ms con 20 escritores); auditoría espacial append-only con hash por plano; retención/archivo por categorías con SHA-256 y restauración local; pool acotado (3932 op/s, p95 3,6 ms, 10 conexiones); integridad documental con rechazo de sustitución; listado de portafolio con 2 consultas (16,03→2,03 ms). 32 pruebas PostgreSQL y 26 no-PostgreSQL, 0 fallos. V-F17–V-F19 quedan para V-C; Fundamento V abierto.

- **0.62 — 2026-12-07 — V-C robustez residual y cierre técnico del Fundamento V:** identificadores SQL en listas autorizadas; métricas efectivas con duplicados/rechazados/perdidos; spool local duradero, acotado e idempotente para gaps con recuperación al reiniciar; migración 9 de dominios con detección de datos históricos inválidos; migración 10 `gap_id`; restauración de informes/exportaciones con SHA-256, orden de FKs, idempotencia y rechazo de corrupción. 36 pruebas PostgreSQL y 26 no-PostgreSQL, 0 fallos. Los 19 hallazgos quedan técnicamente resueltos; propuesta de aceptación condicionada en `docs/05-validacion/ACEPTACION_FUNDAMENTO_V.md`; aceptación formal pendiente de makeAutomatic. Sin AWS ni nuevos servicios.

- **0.63 — 2026-12-07 — V-C.1 validaciones pendientes:** pool con timeout, terminación activa/inactiva, recuperación y rollback (2670 op/s, p95 5,1 ms); restauración atómica multiarchivo con fallo FK y corrupción; spool saturado/disk-full simulado; 100 proyectos sintéticos (28,6 ms, 2,8 MiB, una consulta frente a 1214,7 ms N+1); respaldo/restauración local 86 165 B, 0,069/0,079 s, cadenas y secuencias verificadas. Procedimiento Debian 13 en `docs/operaciones/`. 39 pruebas PostgreSQL y 26 no-PostgreSQL. Aceptación formal del Fundamento V pendiente de makeAutomatic.

- **0.64 — 2026-12-07 — Aceptación formal del Fundamento V y ratificación de los cinco fundamentos:** makeAutomatic acepta formal y condicionalmente V (19/19 hallazgos, 39 PostgreSQL, 26 no-PostgreSQL, 0 fallos), preservando las obligaciones experimentales, normativas, operativas y AWS, incluida recuperación entre servidores, fallos físicos y terminación abrupta del spool. Se ratifican I corrección técnica/funcional, II eficiencia computacional, III calidad arquitectónica, IV validación científica condicionada y V integridad/persistencia condicionada como política permanente en `docs/00-gobierno/fundamentos-calidad.md`. Sin código, pruebas, AWS ni costos adicionales.

- **0.65 — 2026-12-07 — Fundamento VI seguridad y resiliencia y auditoría estática:** incorporación del sexto fundamento permanente en `docs/00-gobierno/fundamentos-calidad.md`, con actualización de `criterios-calidad.md`, `definicion-de-terminado.md` y la nota histórica de `ACEPTACION_FUNDAMENTO_V.md`. Auditoría estática de API, UI, firmware, cabeceras C++ y configuraciones con 15 hallazgos (1 alta, 8 medias, 6 bajas) registrados en `docs/05-validacion/auditoria-fundamento-vi.md`; sin cambios de código funcional, pruebas dinámicas, físicas, AWS ni correcciones especulativas. Las correcciones quedan pendientes de autorización de makeAutomatic.

- **0.66 — 2026-12-07 — Corrección y validación del Fundamento VI:** 14/15 hallazgos corregidos y probados: credenciales explícitas y arranque sin usuarios por defecto; límite de cuerpo por bloques; bloqueo por usuario/cliente acotado; salud pública mínima y detalles autenticados; cuarentena de spool con permisos privados y `O_NOFOLLOW`; límites y fechas históricas validadas; exclusiones declaradas en informes; sesión persistente verificada; certificado OPC UA reutilizado con clave `0600`; token WebSocket por subprotocolo; CSP y cabeceras; columnas de restauración validadas; barrera de errores React; perfil de producción de firmware preparado pero no activado. Evidencia: 47 pruebas de API, dominio y OPC UA, 7 PostgreSQL y 111 pruebas UI sin fallos. F-08 permanece abierto por autorización y validación física; no se declara aceptado el Fundamento VI.

- **0.67 — 2026-12-07 — Estabilización TypeScript y cierre parcial del Fundamento VI:** corrección del parámetro `direct` no usado en `applyRelations` de `ui/src/spatial/animation.ts`; `tsc -b` finaliza con 0 errores y las 18 pruebas directamente afectadas de animación/B47 se superan. Se conservan las 14 correcciones y evidencias; F-08 sigue abierto y no se activaron Secure Boot, cifrado de flash/NVS ni eFuse. Se registra un cierre parcial técnico del alcance software, no la aceptación integral; permanecen pendientes penetración, carga sostenida, caos, caída real de PostgreSQL, e2e de CSP, hardware y AWS. ControlCore queda preparado para la revisión manual vista por vista.

- **0.68 — 2026-12-11 — CC-PROD preparación integral para producción:** corrección de la UI truncada por una desconexión ASGI fabricada (raíz y activos servidos completos); exportación de informes con PostgreSQL corregida archivando la revisión antes de la FK; alarma de comunicación persistida de inmediato; CSP restringida a `connect-src 'self'` con COOP/CORP, HSTS condicional y `no-store` en API; login sin enumeración de cuentas; `/ready`, `/metrics` Prometheus autenticado y logs JSON; límites de tasa configurables. Validación local: 898 rps p99 74,7 ms con 10 conexiones; caída SIGKILL de PostgreSQL sin corrupción; reinicio de API 0,66 s con sesión persistente y estado `READY`; pg_dump/restore 0,097 s; PITR 0,245 s con objetivo entre transacciones; 14 e2e Playwright y 111 pruebas UI sin fallos. AWS: Terraform válido y plan de 47 recursos sin `apply`; costo estimado 30,67 USD/mes. Imagen Docker construida y ejecutada con PostgreSQL 18.7 en red aislada. Persisten: sin despliegue AWS, Single-AZ, sin WAF ni validación física. Expediente en `docs/05-validacion/validacion-CC-PROD.md`; mando físico, energización y perfil de producción bloqueados.

- **0.69 — 2026-12-11 — CC-PROD cierre de brechas operativas residuales:** escritura concurrente medida con PostgreSQL real: 242,4 proyectos/s y 238,2 revisiones/s (100 activos, 8 hilos, p50 30,7/33,3 ms), 20 cambios de configuración sin error (2,1 ms p50), 130/130 revisiones sin duplicados, cadena de auditoría válida y contención de 6 escritores con 1 ganador y 5 conflictos; techo ≈240/s atribuido a la serialización del append/commit de la cadena global, no corregido para preservar su verificabilidad. Informes/PDF concurrentes: 138,2–138,4 exportaciones/s (25 627 muestras), CSV/PDF p95 65,5/68,8 ms con 8 hilos y 139,6/204,8 ms con 16; 32/32 manifiestos verificados, sin duplicados ni vacíos; fallo de PostgreSQL limpio con recuperación y SHA-256 idéntico. Observabilidad: Prometheus v3.5.0 validado con 6 reglas, target autenticado `up`, token erróneo `down` (401), `ControlCoreTargetDown` en `firing` y resuelto, 49 series, 18,45 MiB RSS, 0,02 % CPU, retención 7 d/1 GB; integrado en Compose y en `user_data` AWS sin servicio facturable nuevo (≤0,08 USD/mes). Sin reabrir CC-RMC/CC-EMU; mando físico, energización y perfil de producción bloqueados.

- **0.70 — 2026-12-11 — Infraestructura local Terraform + Ansible (DEC-CC-PROD-002):** topología económica de instancia única ARM64 Debian 13 con PostgreSQL local sobre un segundo EBS gp3 cifrado y `prevent_destroy`; VPC/subred/IGW/EIP/SG sin SSH e IAM mínimo; IMDSv2, AMI explícita y versiones fijadas. Ansible endurece Debian 13, monta el volumen por UUID sin reformatear, instala Docker/Compose, despliega API/PostgreSQL/Prometheus/Caddy con los artefactos de CC-PROD, integra secretos, HTTPS, backups SHA-256 a S3, restauración segura y salud. Validación exclusivamente local: Terraform fmt/init/validate y 7/7 pruebas mock; 19 tareas de contrato Ansible sin fallos, 3 playbooks con sintaxis válida, inventario Terraform→Ansible y Prometheus válidos. Sin `plan`/`apply`, sin ejecución en Debian real y **cero llamadas a AWS**. Evidencia en `docs/05-validacion/validacion-infraestructura-local.md`; mando físico, energización y perfil de producción bloqueados.

- **0.71 — 2026-12-12 — CC-IVV-00 programa de validación científica:** se fija la línea base `ed7a8f94`; se consolida un inventario de 103 capacidades en 16 dominios con 7 familias/16 variantes y referencia a las 151 filas del Fundamento IV (108 A, 11 E, 32 F); se reutilizan los 25 hallazgos de CC-RMC-00 y las suites B6–B47/API/PostgreSQL/UI. Se verifica el estado local de Octave 11.3.0 y ngspice 47; se identifican motulator 0.30.0 (MIT), OpenModelica v1.27.2 (AGPL/OSMC-PL), python-control 0.10.2, SciPy 1.18.1 y mpmath 1.4.1 (BSD); se propone pymodbus y open62541 para protocolos. Se diseña un plan de 19 oleadas y 87 experimentos con tolerancias pre-registradas, presupuesto de 61 h/6,7 GB y criterios de cierre. Se declaran las brechas E, datos de fabricante, HIL, térmica, EMC, PROFINET y seguridad funcional, y los P0 RMC-F01/F02/F03. **Sin ejecución de experimentos, sin cambios de código y sin declarar conformidad o validación física.** Documentos en `docs/05-validacion/ivv/`; CC-IVV-01 no autorizado.

- **0.72 — 2026-12-12 — CC-IVV-00.1 cierre metodológico:** se verifica que RMC-F01/F02/F03 están resueltos por RMC-R01/R02/R03, con pruebas `firmware_control_keeps_power_on_operational_saturation`, `current_loop_dynamic_voltage_limit_matches_svm` y `reset_requires_cleared_conditions_and_stays_latched`; se retira la precondición P0 y se conserva la regresión en CC-IVV-13/16. Se separan independencia numérica, de implementación y de modelo (N/I/M); se distinguen E3-S interno, E3-C externo y E4–E6 experimentales. Se justifican las tolerancias por experimento con criterio combinado `atol+rtol·|ref|`, NRMS, convergencia de tres niveles e incertidumbre `U=2u_c`. Se detectan y cierran cuatro omisiones con IVV-16-06, IVV-17-06, IVV-18-06 e IVV-11-06: 103/103 capacidades trazadas y 91 experimentos. Se incorporan al catálogo, previa verificación, `M-NOCEDAL`, `M-CANUDAS-FRICTION`, `M-GOLUB` y `MODELICA-SPEC`, y se crea la categoría `TOOL-*`; no se adquieren documentos. Se reduce el presupuesto a 42,5 h/4,2 GB sin recortar cobertura y se incorporan los seis fundamentos a los criterios de aceptación. **Sin ejecución de experimentos, sin cambios de código y sin declarar conformidad o validación física.** Documentos en `docs/05-validacion/ivv/`; CC-IVV-01 no autorizado.

- **0.73 — 2026-12-12 — CC-IVV-01–19 ejecutados:** se ejecutaron 87 experimentos de las oleadas 01–18 y cuatro registros de auditoría 19 con comparadores independientes (mpmath, SciPy, python-control, ngspice, motulator, suites C++/API/UI). Resultados 01–18: 83 conformes, 3 NC-B y 1 bloqueado. Las NC-B (`IVV-05-06`, `IVV-06-01`, `IVV-11-06`) corresponden al paso a paso híbrido/PM: reporta 97,3 rpm con referencia de 60 rpm aunque la posición media es compatible con ~60 rpm; no se modificó código. `IVV-11-05` queda bloqueado porque los observadores no se exponen en FamilyRuntime. Cobertura: 100 capacidades con experimento y 3 bloqueadas/parciales (SEN-05, FW-04, COM-04). Evidencia: 98 archivos, 5,7 MB; ventana 15:08–15:37 UTC; presupuesto 42,5 h/4,2 GB no agotado. Dictamen en `validation/ivv/CC-IVV-19/CC-IVV-19-DICTAMEN.md`; white paper no elaborado hasta aceptación. **Sin validación experimental, HIL, conformidad normativa, PL/SIL ni aptitud industrial.**

- **0.74 — 2026-12-12 — CC-IVV-20 cierre de discrepancias:** se demostró que las NC-B `IVV-05-06`, `IVV-06-01` e `IVV-11-06` provenían de comparar la velocidad instantánea del paso a paso híbrido/PM (13,14–110,61 rpm) contra una tolerancia de régimen; la media de 200 ms es 60,000 rpm y la derivada de posición ~59,6 rpm. Se revalidaron con la métrica pre-registrada y pasan a C, preservando los resultados originales. `IVV-11-05` se resolvió con una sonda C++ aislada del observador back-EMF (error de ángulo 0,0087 rad; velocidad 0,4895 rad/s). Octave 11.3.0 + control 4.3.0 reprodujo los márgenes de python-control; OpenModelica no fue necesario. Auditoría: 91/91 experimentos, 63 manifiestos de 01–19 sin discrepancias, 103 capacidades con 3 bloqueos/parciales (SEN-05, FW-04, COM-04). Dictamen actualizado en `validation/ivv/CC-IVV-20/CC-IVV-20-DICTAMEN.md`; white paper no elaborado. **Sin validación física, conformidad normativa, PL/SIL ni aptitud industrial.**

- **0.75 — 2026-12-12 — White paper científico v1.0:** publicación institucional definitiva de 33 páginas, 43 ecuaciones, 8 figuras, 30 tablas y 35 referencias. Consolida los 103 capacidades, 100 con experimento, 91/91 registros, 35 contrastes externos directos, 25 controles analíticos, 14 pruebas funcionales, 13 controles numéricos y 4 auditorías; margen máximo 0,583; 73 manifiestos sin discrepancias; 0 cambios de código. Incluye la resolución de las tres NC-B y de IVV-11-05, los seis fundamentos y las limitaciones físicas/normativas. Entregables en `docs/white-paper/`. Sin certificación, conformidad normativa, PL/SIL ni aptitud industrial.

- **0.76 — 2026-12-12 — White paper v1.1:** refinamiento científico y editorial de 21 hallazgos. Se corrigen SPWM/SVPWM, observador back-EMF, estabilidad discreta marginal, GUM, pérdidas DC/trifásicas, precisión MTPA (2,77×10⁻⁷), conciliación 91/91 e IVV-19-02, comparadores de familias, clasificación 35 formulación/32 salida, Anexos D.2/E.2, condiciones de benchmark, calidad arquitectónica, numeración, referencias cruzadas, notación y bibliografía C/T/N/H. 36 páginas, 43 ecuaciones, 8 figuras, 32 tablas y 35 referencias; 63 enlaces y 28 marcadores. Sin cambios de código ni reejecución de CC-IVV; sin certificación, conformidad normativa, PL/SIL ni aptitud industrial.

- **0.77 — 2026-12-26 — Programa CC-UX 01–04 (renovación de interfaz):** consolidación del sistema visual y navegación lateral (CC-UX-01), interfaz operativa y científica (CC-UX-02), ingeniería gráfica, Estación 2D y Portafolio (CC-UX-03) y representación electromecánica isométrica 2.5D (CC-UX-03B). CC-UX-04 valida las 14 vistas a 768/1024/1440/1920 px sin desbordamientos, con contraste AA, foco visible y ausencia de errores de consola, HTTP o CSP; verifica los ocho proyectos CC-P01–CC-P08 en 2D, 2.5D y Comparativa con correspondencia topológica y selección sincronizada, magnitudes y estados coincidentes y 60–62 FPS (objetivo 60, mínimo 30). Refinamientos mínimos: tabla de Accesos sin recorte (truncado accesible con título), icono de pestaña embebido (elimina el 404 de `/favicon.ico`) y colisión de etiquetas rotadas en Estación 2D (4→2 contactos mínimos de 4–5 px). Compilación final, 116 pruebas UI en 25 archivos y E2E pertinentes superados en instancia aislada con PostgreSQL 18.7 temporal y credenciales de prueba; sin dependencias nuevas ni cambios en API, núcleo, persistencia, permisos o seguridad. Limitaciones residuales: CC-P08 sin movimiento en la simulación de la API (velocidades ≈0 rpm; posición 0–0,2 mm) y etiquetas X/Y no persistidas en el plano instalado; sin validación física. Aceptación definitiva pendiente del propietario. Evidencia en `docs/05-validacion/validacion-CC-UX.md`.

- **0.78 — 2026-12-26 — CC-UX-FINAL experiencia audiovisual de ingeniería:** modo grabación a pantalla completa 16:9 en `SpatialWorkspace` (controles autoocultables y recuperables por puntero/teclado/toque, firma permanente ControlCore by makeAutomatic, título discreto, 2D/2.5D/Comparativa, salida con Escape); cámara de presentación con General, Detalle sobre selección y mecanismo conectado (zoom mínimo 1,18×, transición 650 ms), Seguir opcional sobre límites renderizados reales y coherencia al cambiar de representación, respetando movimiento reducido; telemetría integrada con datos reales, unidades, estados válida/obsoleta/inválida/sin datos y tiempo de simulación. Se corrigió la altura del panel 2.5D individual en presentación. Verificación dirigida: 8/8 proyectos en 2D, 2.5D y Comparativa con telemetría coincidente, detalle suave, seguimiento, Escape y 60–63 FPS; 4/4 resoluciones 16:9 (768×432–1920×1080) sin desbordamientos ni solapes; movimiento reducido y demo sin lecturas conformes; 0 errores de consola/HTTP/CSP. Build final; Vitest 119/119 (25 archivos); E2E focalizadas 5/5 en instancia aislada. `PROVENANCE.md` y `SHA256SUMS` actualizados solo para los archivos adaptados autorizados (verificación 9/9 OK). Limitaciones: CC-P08 sin movimiento y etiquetas duplicadas quedan fuera de alcance (API/datos persistidos); piezas móviles pueden salir de su huella estática en reproducciones largas; sin grabador propio ni validación física. Aceptación pendiente del propietario. Evidencia en `docs/05-validacion/validacion-CC-UX.md`.

- **0.79 — 2026-12-26 — CC-UX-C01 consolidación funcional y aprovechamiento del espacio:** navegación reducida de 14 a 8 vistas (Centro de operación = Supervisión + Control + tendencias instantáneas; Tendencias; Alarmas y eventos; Estación gráfica; Portafolio industrial; Ingeniería = proyectos + reportes contextuales; Laboratorio = banco multifamilia + enlace/fallas virtuales solo administrador; Administración = configuración + auditoría + usuarios solo administrador). Se preservan permisos individuales por rol en presentación, carga de datos y acciones: Operador sin eventos/configuración/auditoría/accesos/usuarios; Técnico sin accesos/usuarios ni fallas de laboratorio; Administrador conserva todo; edición C1 restringida. Se elimina el sondeo duplicado de alarmas, se limpian cachés y contexto al cerrar sesión y se conservan los accesos contextuales Portafolio → Informes, Estación → Ver históricos, proyecto → informes, con «Quitar contexto». Sin cambios en API, núcleo, persistencia, protección ni datos; Estación, Portafolio y CC-UX-FINAL intactos salvo referencias de navegación. Composición real con cuadrícula adaptativa y panel de informes fijo; sin pestañas internas. Validación: 8 vistas a 768/1024/1440/1920 px sin desbordamientos, contraste AA y 0 errores de consola/HTTP/CSP; anchos intermedios 1101–1800 sin desbordes; contextos y permisos comprobados; build final; Vitest 121/121 en ejecución secuencial (`performance-render-b47` sensible a carga concurrente del host, 9,26 ms aislado); E2E focalizadas 19/19 más `portfolio-all` 1/1 en entorno aislado. Limitaciones: incidencias CC-P08 fuera de alcance; panel de informes fijo con altura propia en Ingeniería a 1440 px; sin validación física. Aceptación pendiente del propietario. Evidencia en `docs/05-validacion/validacion-CC-UX.md` y `.controlcore/ux-captures/cc-c01/`.
