# ControlCore

**Plataforma modular de control y supervisión industrial**

**Empresa:** makeAutomatic  
**Estado:** Ingeniería; B1–B21 implementados; B14–B21/B33–B38 con alcance virtual; Fase III-B cerrada en alcance virtual; B22 v0.3 aprobado; alcances software B24/B25/B27 implementados y verificados en host; firmware ESP32-S3 compilado y enlazado con ESP-IDF v5.4.5; SCL bloqueado por herramienta propietaria; alcances físicos de B24/B25/B27 y B23/B26/B28–B32 suspendidos<br>
**Versión de documentación:** 0.17
**Tipo de proyecto:** Desarrollo de producto industrial comercial

---

## 1. Descripción del proyecto

**ControlCore** es un proyecto de makeAutomatic orientado al desarrollo de una plataforma modular para el control, la supervisión y el diagnóstico de motores y actuadores utilizados en aplicaciones industriales.

El objetivo es construir un producto profesional que pueda evolucionar desde las primeras pruebas de laboratorio hasta su integración en máquinas, estaciones de trabajo, plantas de ensamblaje y líneas de producción.

ControlCore no se concibe únicamente como una demostración tecnológica ni como un ejercicio de programación. Su desarrollo debe responder a criterios de ingeniería industrial, confiabilidad, seguridad, mantenibilidad y calidad comercial.

La fundamentación científica y su trazabilidad se rigen por la biblioteca autorizada en [`docs/scientific/`](docs/scientific/README.md) y por la política permanente de makeAutomatic.

## 2. Visión del producto

Desarrollar una plataforma de automatización industrial que permita implementar soluciones de control de movimiento y actuación mediante una arquitectura modular, documentada, verificable y extensible.

La plataforma deberá diseñarse considerando:

- Aplicaciones industriales reales.
- Integración con máquinas y sistemas de automatización.
- Supervisión y diagnóstico de funcionamiento.
- Operación confiable y comportamiento definido ante fallas.
- Mantenimiento y evolución del producto.
- Posibilidad de incorporar nuevos módulos y capacidades.
- Documentación técnica adecuada para implementación, instalación, operación y soporte.

Las capacidades específicas, tecnologías y configuraciones del producto se determinarán durante las fases de ingeniería.

## 3. Objetivo de ingeniería

El proyecto seguirá un proceso estructurado de desarrollo de producto que comprende:

1. Definición de requisitos y restricciones.
2. Evaluación de alternativas técnicas.
3. Selección y documentación de decisiones arquitectónicas.
4. Diseño de hardware, firmware, software e interfaces.
5. Análisis de riesgos y requisitos de seguridad industrial.
6. Planificación de implementación por fases.
7. Construcción de prototipos y validación experimental.
8. Integración, pruebas y verificación.
9. Preparación para despliegue, mantenimiento y comercialización.

El cumplimiento de una fase de laboratorio no constituye, por sí solo, evidencia suficiente de aptitud para operación industrial.

## 4. Principios fundamentales

El desarrollo de ControlCore se regirá por los siguientes principios:

**Orientación industrial:** las decisiones deben considerar condiciones reales de instalación, operación y mantenimiento.

**Seguridad:** los riesgos derivados del control de motores y actuadores deben identificarse, evaluarse y tratarse mediante medidas de ingeniería apropiadas.

**Confiabilidad:** el comportamiento del sistema debe ser predecible tanto durante la operación normal como ante fallas.

**Modularidad:** la arquitectura debe facilitar la evolución del producto sin comprometer innecesariamente los componentes existentes.

**Trazabilidad:** los requisitos, las decisiones de diseño, las implementaciones y las pruebas deben poder relacionarse entre sí.

**Verificabilidad:** cada capacidad implementada debe contar con criterios objetivos de aceptación.

**Mantenibilidad:** el producto debe facilitar diagnóstico, soporte técnico, actualización y sustitución de componentes.

**Calidad profesional:** el objetivo es desarrollar una solución que makeAutomatic pueda ofrecer y respaldar comercialmente.

## 5. Metodología de diseño

La ingeniería del producto se desarrollará mediante rondas estructuradas de decisiones técnicas.

Para cada decisión relevante se procurará presentar tres alternativas, identificadas como **A, B y C**, con sus ventajas, desventajas, riesgos y consecuencias.

El responsable del proyecto seleccionará la alternativa que considere más apropiada, independientemente de la recomendación técnica presentada.

No se establecerá un límite artificial de preguntas por módulo. La profundidad del análisis dependerá de la complejidad, los riesgos y las incertidumbres de cada componente.

El cierre de un bloque de ingeniería dependerá de su madurez técnica y de la existencia de criterios suficientes para implementar y verificar el diseño.

Las decisiones aprobadas se registrarán en la documentación del repositorio.

La metodología completa se encuentra en:

`docs/00-gobierno/metodologia-diseno.md`

## 6. Organización del repositorio

El repositorio separa las reglas de gobierno, las especificaciones técnicas, las decisiones arquitectónicas y las instrucciones de implementación.

| Ubicación | Propósito |
|---|---|
| `AGENTS.md` | Instrucciones para agentes de programación e ingeniería |
| `docs/00-gobierno/` | Visión, principios, metodología y criterios de calidad |
| `docs/01-requisitos/` | Requisitos funcionales, no funcionales y restricciones |
| `docs/02-arquitectura/` | Arquitectura de hardware, firmware, software e interfaces |
| `docs/03-seguridad-industrial/` | Análisis de riesgos y requisitos de seguridad |
| `docs/04-modulos/` | Especificaciones de módulos individuales |
| `docs/05-validacion/` | Estrategia de pruebas, aceptación y resultados |
| `docs/06-decisiones/` | Registro de decisiones y asuntos pendientes |
| `docs/07-roadmap/` | Fases y planificación de implementación |
| `docs/08-prompts/` | Contratos e instrucciones de trabajo para agentes |
| `include/controlcore/` | Núcleo C++20; simulación B6, motores B7, potencia B8, emulación B9, periféricos B10, drivers/protocolos B11, escenarios B12, núcleo/HAL B13, control B14, protección B15 y estados/comandos B16 |
| `tests/` | Pruebas unitarias e integración de los componentes implementados (B6–B16) |

Los documentos inicialmente vacíos se completarán progresivamente a medida que avance la ingeniería.

## 7. Uso de agentes de inteligencia artificial

Los agentes de IA podrán apoyar las actividades de investigación, evaluación técnica, documentación, implementación, revisión y pruebas.

Estas reglas se aplican a cualquier agente de inteligencia artificial, independientemente de su proveedor, modelo o herramienta.

Su participación estará sujeta a las siguientes condiciones:

- Consultar la documentación vigente antes de proponer modificaciones.
- No asumir como aprobadas decisiones que continúen pendientes.
- Respetar los requisitos y las decisiones arquitectónicas registradas.
- No introducir tecnologías, dependencias o funcionalidades fuera del alcance autorizado.
- Identificar incertidumbres, limitaciones y riesgos.
- Trabajar mediante tareas delimitadas y verificables.
- No confundir resultados de simulación o laboratorio con validación industrial.

Las instrucciones operativas para agentes se definirán en `AGENTS.md`.

## 8. Continuidad del proyecto

El repositorio constituye la fuente documental de referencia para continuar el trabajo entre distintas sesiones de ingeniería.

El archivo:

`docs/07-roadmap/plan-maestro.md`

registrará el bloque activo, las decisiones aprobadas, los asuntos pendientes, el grado de madurez del diseño y el siguiente paso.

Al comenzar una nueva conversación de ingeniería, se deberá consultar el repositorio actualizado mediante el mecanismo de acceso disponible en el entorno del agente (conector de repositorio, control de versiones local u otro medio autorizado), revisar el estado vigente y recuperar los documentos relevantes antes de continuar.

Si el mecanismo de acceso no está disponible, deberá informarse la limitación y no deberá inventarse información para completar los vacíos.

Las decisiones no documentadas no deberán considerarse automáticamente aprobadas.

## 9. Estado actual

**Fase:** Ingeniería de requisitos, arquitectura, diseño técnico y seguridad; Fase II completada en simulación (B6–B12); Fase III completada en simulación (B13–B21); Fase III-B cerrada en alcance virtual; Fase III-C software completada (B24/B25/B27); B22 v0.3 aprobado; B23, B26, los alcances físicos de B24/B25/B27 y B28–B32 suspendidos.

En esta etapa:

- El gobierno documental y la gestión de requisitos están aprobados.
- Hay 13 requisitos aprobados y 26 candidatos; no existe línea base de requisitos concretos.
- La arquitectura de referencia está propuesta y sus decisiones ADR-001 a ADR-008 están aprobadas.
- El diseño técnico, la escala de riesgos y la estrategia de validación están aprobados.
- B6, B7, B8, B9, B10, B11, B12, B13, B14, B15, B16, B17, B18, B19, B20 y B21 están implementados y validados en simulación; la Fase II y la Fase III están completadas en alcance virtual, incluyendo validación integral, Playwright, autonomía e indisponibilidad de PostgreSQL y matriz de cumplimiento; no hay validación física ni autorización de energización.
- B22 v0.3 fue aprobado: catálogo de equipos operables para las siete familias y 16 variantes, requisitos de compatibilidad, componentes propios/externos, validación modular (HIL, bancos compartidos e instalaciones externas) y BOM de adquisiciones justificadas en `docs/04-modulos/seleccion-componentes-B22.md` §16 y `docs/04-modulos/bom-B22/`. La aprobación no autoriza compras, energización ni pruebas físicas.
- B24, B25 y B27 completaron su alcance software: firmware portable sobre el núcleo C++20 con adaptadores HAL host/ESP32/SCL, integración con el banco virtual mediante una frontera HIL y verificación de robustez en host. El firmware ESP32-S3 se compiló y enlazó con ESP-IDF v5.4.5; el SCL sigue bloqueado por la ausencia de TIA Portal licenciado. No hay flasheo, energización, HIL real, WCET, jitter ni validación física. Evidencia en `docs/05-validacion/matriz-cumplimiento-B24-B27.md`.
- B40.0–B40.6 completaron técnicamente el módulo de reportes e históricos: adquisición desacoplada, PostgreSQL, 16 informes, interfaz operativa, exportaciones CSV/PDF, integración espacial B39 y validación integral. La Fase VIII queda cerrada técnicamente, pendiente de aceptación formal. Evidencia en `docs/05-validacion/validacion-B40.6.md` y `docs/05-validacion/matriz-cumplimiento-B40.md`. No hay validación física ni declaración de seguridad, PL/SIL o aptitud industrial.
- Las especificaciones técnicas se desarrollan mediante rondas de decisiones documentadas.

El estado actualizado debe consultarse en `docs/07-roadmap/plan-maestro.md`.

## 10. Ciclo de vida local (macOS)

ControlCore se inicia y detiene con herramientas nativas de macOS ARM64, sin `sudo`, Docker ni gestores externos. El script `scripts/controlcore.sh` es idempotente y solo actúa sobre su propia instancia.

```sh
make start     # inicia y espera disponibilidad HTTP
make status    # muestra estado, PID, URL, HTTP y PostgreSQL
make restart   # detiene la instancia propia y la inicia de nuevo
make stop      # terminación ordenada de la instancia propia
```

La interfaz y la API quedan en `http://127.0.0.1:8000/`. El puerto se configura con `CONTROLCORE_PORT`; el host solo admite `127.0.0.1`, `localhost` o `::1`.

Variables principales:

| Variable | Uso |
|---|---|
| `CONTROLCORE_PORT` | Puerto local; 8000 por defecto |
| `CONTROLCORE_HOST` | Host de bucle local; 127.0.0.1 por defecto |
| `CONTROLCORE_ADMIN_PASSWORD` | Contraseña inicial del administrador; obligatoria si la base no tiene usuarios |
| `CONTROLCORE_TECHNICIAN_PASSWORD` | Contraseña inicial del técnico; opcional |
| `CONTROLCORE_OPERATOR_PASSWORD` | Contraseña inicial del operador; opcional |
| `CONTROLCORE_MAX_BODY_BYTES` | Límite del cuerpo de solicitud; 80 000 000 por defecto |
| `CONTROLCORE_PG_URI` | URI de PostgreSQL; sin ella la API arranca degradada |
| `CONTROLCORE_PYTHON` | Intérprete; `.venv/bin/python` por defecto |
| `CONTROLCORE_START_TIMEOUT` | Espera de arranque en segundos; 30 por defecto |
| `CONTROLCORE_STOP_TIMEOUT` | Espera de parada ordenada; 15 por defecto |
| `CONTROLCORE_STATE_DIR` | Directorio local de estado; `.controlcore/` por defecto |
| `CONTROLCORE_ENV_FILE` | Archivo local de variables; `.controlcore/controlcore.env` por defecto |

El archivo `CONTROLCORE_ENV_FILE` es local, está excluido de Git y debe tener permisos restringidos. Puede contener la URI de PostgreSQL y las contraseñas iniciales; no se registra en logs ni se imprime. Sin `CONTROLCORE_ADMIN_PASSWORD` y sin usuarios en la base, la API no inicia: no se crean credenciales fijas. Si se inicia con `CONTROLCORE_PG_URI`, el script conserva la URI en `.controlcore/run/pg_uri` (modo 600, ignorado por Git) para que `make restart` mantenga la conexión; para cambiarla, actualice el entorno o elimine ese archivo. Ejemplo de contenido con marcadores, nunca con credenciales reales:

```sh
CONTROLCORE_PG_URI=postgresql://usuario:clave@127.0.0.1:5432/controlcore
CONTROLCORE_ADMIN_PASSWORD=defina-una-clave-local
CONTROLCORE_PORT=8000
```

PID, estado y logs se guardan en `.controlcore/` (ignorado por Git): `run/state`, `logs/controlcore.log` y `lock/`. `make start` verifica dependencias, extensión pybind11, `ui/dist`, herramientas nativas y conectividad PostgreSQL, pero no instala dependencias ni recompila. `make stop` envía SIGTERM, espera hasta `CONTROLCORE_STOP_TIMEOUT` para el cierre ordenado y el vaciado de escrituras; solo fuerza el PID propio si expira. No detiene PostgreSQL ni procesos ajenos.

## 11. Responsabilidad del producto

ControlCore es un proyecto de **makeAutomatic**.

Las decisiones de arquitectura, el alcance del producto y la aprobación de sus fases de desarrollo corresponden al responsable del proyecto.

La incorporación de especialistas, integradores o agentes de desarrollo no sustituye los procesos de revisión, verificación y aceptación técnica.

La aptitud del producto para una aplicación industrial específica deberá establecerse mediante la evaluación de riesgos, el cumplimiento de los requisitos aplicables y las validaciones correspondientes.

---

**ControlCore — makeAutomatic**  
*Ingeniería, automatización y desarrollo de soluciones industriales.*