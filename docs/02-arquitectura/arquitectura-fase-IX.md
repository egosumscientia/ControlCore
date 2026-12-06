# Arquitectura integral — Fase IX

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Arquitectura integral de la Fase IX — Ingeniería integral de máquinas y accionamientos industriales
**Versión:** 1.1
**Estado:** B41.0 aceptado; B41.1–B46.4 implementados; Fase IX cerrada técnicamente y pendiente de aceptación formal
**Fase:** Fase IX
**Bloque:** B41.0 — exclusivamente documental y arquitectónico
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito y alcance

Este documento formaliza la arquitectura integral de la **Fase IX — Ingeniería integral de máquinas y accionamientos industriales** de ControlCore. La fase comprende seis bloques:

| Bloque | Denominación | Resultado esperado |
|---|---|---|
| B41 | Gestión de proyectos | Proyectos, instalaciones, equipos, configuraciones, revisiones, escenarios, documentación, permisos y trazabilidad |
| B42 | Dimensionamiento | Cálculo electromecánico, potencia, par, inercia, aceleración, transmisión, frenado, régimen térmico y selección de motores, accionamientos y componentes |
| B43 | Aplicaciones industriales | Modelos funcionales parametrizables de transportadores, bombas, ventiladores, compresores, elevación, posicionamiento, bobinado y aplicaciones multieje |
| B44 | Sintonización automática | Identificación de modelos, ajuste determinista de controladores, estabilidad, respuesta transitoria, perturbaciones, restricciones y comparación de configuraciones |
| B45 | Secuencias industriales | Editor gráfico SFC/GRAFCET, etapas, transiciones, temporización, paralelismo, sincronización, ejecución determinista y supervisión |
| B46 | Puesta en marcha virtual | Protocolos de aceptación, ejecución automatizada de escenarios, criterios cuantitativos, inyección de fallas, trazabilidad e informes reproducibles |

**B41.0 es exclusivamente documental y arquitectónico.** No incorpora código funcional, no instala dependencias, no modifica bases de datos, no inicia B41.1–B46.4, no realiza compras, energización, programación de hardware ni pruebas físicas. No declara PL/SIL, seguridad funcional, conformidad normativa ni aptitud industrial.

La Fase IX **no reabre B1–B40 ni modifica sus aceptaciones**. B39.1–B39.7 y B40.0–B40.6 conservan su estado de completados técnicamente, pendientes de aceptación formal. La Fase IX se apoya en esas capacidades y las referencia; no las sustituye.

## 2. Estado y evidencia verificable

### 2.1. Capacidades existentes en ControlCore

| Capacidad | Estado | Referencia |
|---|---|---|
| Núcleo determinista C++20, HAL y planta virtual | Implementado | B6–B21; `include/controlcore/`, `tests/` |
| Siete familias y 16 variantes de motor | Implementado | B7; `docs/04-modulos/modelos-motores-B7.md` |
| Alimentación, potencia, cargas, sensores y actuadores | Implementado | B8/B9; `docs/04-modulos/` |
| Periféricos, drivers, comunicaciones y escenarios | Implementado | B10–B12/B19; `docs/04-modulos/` |
| Control, protecciones, estados y comandos | Implementado | B14–B16; `docs/04-modulos/` |
| Configuración, auditoría, diagnóstico y alarmas | Implementado | B17/B18; PostgreSQL 18.7 verificado |
| API FastAPI, UI React/TypeScript y autenticación local | Implementado | B20; `api/`, `ui/src/` |
| Catálogo operativo de equipos y variantes | Aprobado | B22 v0.3; `docs/04-modulos/seleccion-componentes-B22.md` |
| Estación espacial 2D y catálogo de 66 entradas | Implementado — pendiente de aceptación formal | B39.1–B39.7; `ui/src/spatial/`, `api/spatial_store.py` |
| Históricos, informes y exportaciones CSV/PDF | Implementado — pendiente de aceptación formal | B40.0–B40.6; `api/history_*`, `api/report_*`, `ui/src/reports.tsx` |
| Validación virtual integral | Implementado | B21; `docs/05-validacion/validacion-integral-B21.md` |

### 2.2. Capacidades ausentes que justifican la Fase IX

La inspección del árbol de ControlCore confirma que **no existe** un módulo de gestión de proyectos de ingeniería, un motor de dimensionamiento electromecánico, una biblioteca de aplicaciones industriales parametrizables, un motor de sintonización automática, un editor/compilador/ejecutor SFC/GRAFCET ni un motor de puesta en marcha virtual con protocolos de aceptación. Las capacidades existentes aportan el núcleo determinista, los modelos, el catálogo, la identidad espacial, la configuración, el diagnóstico y los informes, pero no cubren el ciclo de ingeniería completo.

La Fase IX se desarrolla sobre esas capacidades y **no duplica** lo ya existente. La reutilización de patrimonio propio se registra en `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md`; la procedencia se conserva únicamente como registro interno.

### 2.3. Repositorios de origen consultados

Se consultaron en modo de solo lectura, en directorios separados y sin modificarlos:

| Origen interno | Rama | Commit verificado |
|---|---|---|
| FactoryTwin | `main` | `8dfcb961c22fffa1cc6a8b27775c72cd6b084987` |
| SmartEnergy | `main` | `55674f45cb55b8061ebf8bbc4717a07f15baef0d` |
| SmartEnergy (SimEnergy) | `feature/SimEnergy` | `77f3ce54592a404bfd86766017ea8f773bb9da10` |
| ControlTextile | `main` | `4a13c697fd22c22b4bf126a0d85253fd1abf6836` |

La evaluación concluye que **no existe un módulo directamente importable**: los modelos de datos, el vocabulario, la autenticación y la persistencia pertenecen a otros productos. Lo reutilizable es código de infraestructura y patrones de contrato, revisión, simulación, escenarios, comparación y evidencia, adaptados a los contratos de ControlCore.

## 3. Principios de arquitectura

1. **Diseño, simulación, ejecución, supervisión y protección separados.** El diseño no manda; la simulación no sustituye la planta; la ejecución no anula protecciones; la supervisión no corrige; la protección no depende del diseño ni de la secuencia.
2. **Una sola fuente de verdad.** Identidad de equipos, configuración, estados, eventos, alarmas, geometría y topología provienen de B7/B16/B17/B18/B22/B39. La Fase IX las referencia; no las recrea.
3. **Artefactos versionados e inmutables.** Toda revisión de proyecto, cálculo, aplicación, sintonización, secuencia o protocolo tiene identidad, revisión, hash y estado de aprobación. Una revisión aprobada no se sobrescribe.
4. **Determinismo y reproducibilidad.** Misma entrada, misma versión de modelo, misma configuración y misma semilla producen el mismo resultado y el mismo hash. No se usan LLM, servicios remotos ni aleatoriedad no declarada en tiempo de ejecución.
5. **Datos clasificados por origen.** Se distingue `calculado`, `simulado`, `estimado`, `medido` y `declarado`. Un resultado calculado no se presenta como medición; una simulación no se presenta como validación física.
6. **Unidades y validez explícitas.** Todo valor numérico lleva unidad SI o unidad aprobada, dominio de validez, condición de aplicación e incertidumbre declarada cuando exista. Sin unidad no se publica un número.
7. **Sin invención de parámetros ni componentes.** Los valores de catálogo provienen de B22 o de una fuente declarada y versionada. No se inventan datos de fabricante, certificaciones ni capacidades físicas.
8. **Seguridad por diseño, no por software.** Ninguna función de la Fase IX constituye por sí sola una protección de seguridad. Los enclavamientos, paradas y protecciones siguen siendo responsabilidad de B15/B16 y de la evaluación de riesgos.
9. **Reutilización efectiva y autonomía.** Se copia y adapta código propio compatible; se renombra, desacopla y prueba. No se usan submódulos, dependencias remotas, `import` entre repositorios ni bases de datos compartidas.
10. **KISS, DRY y YAGNI.** Se reutiliza lo existente; no se crean capas, contratos ni abstracciones sin responsabilidad demostrada. No se implementan capacidades fuera del alcance aprobado.
11. **Permisos y separación de funciones.** La API autoriza; la UI solo oculta. Las operaciones críticas exigen capacidades explícitas y, cuando se apruebe, autor y aprobador distintos.
12. **Trazabilidad completa.** Requisito → estudio → artefacto → revisión → aprobación → ejecución → evidencia. Ningún resultado se declara sin evidencia reproducible.

## 4. Arquitectura de la Fase IX

### 4.1. Planos

La Fase IX se organiza en cinco planos con dependencias unidireccionales:

```text
┌──────────────────────────────────────────────────────────────────────┐
│ 5. PRESENTACIÓN — UI React/TypeScript (B20/B39/B40 + Fase IX)      │
│    Proyectos, dimensionamiento, aplicaciones, sintonización,        │
│    editor SFC/GRAFCET, puesta en marcha y evidencias                 │
└───────────────────────────▲──────────────────────────┬───────────────┘
                            │ REST/WS                   │ descarga
┌───────────────────────────┴──────────────────────────▼───────────────┐
│ 4. SERVICIOS DE INGENIERÍA — FastAPI (B20 + Fase IX)                │
│    B41 proyectos/revisiones, B42 cálculo, B43 aplicaciones,          │
│    B44 sintonización, B45 compilador, B46 protocolos y evidencia     │
└───────────────────────────▲──────────────────────────┬───────────────┘
                            │ referencias y artefactos  │ escritura
┌───────────────────────────┴──────────────────────────▼───────────────┐
│ 3. PERSISTENCIA — PostgreSQL propiedad de la API (B17/B18/B39/B40)  │
│    revisiones inmutables, auditoría, artefactos, evidencias          │
└───────────────────────────▲──────────────────────────┬───────────────┘
                            │ configuración aprobada    │ evidencia
┌───────────────────────────┴──────────────────────────▼───────────────┐
│ 2. EJECUCIÓN DETERMINISTA — núcleo C++20 (B13–B21)                  │
│    B45 runtime de secuencia, B16 árbitro/estados, B15 protecciones,  │
│    B14 control, B13 planificador; sin acceso a PostgreSQL ni UI      │
└───────────────────────────▲──────────────────────────┬───────────────┘
                            │ solo lectura / mando      │ telemetría
┌───────────────────────────┴──────────────────────────▼───────────────┐
│ 1. PLANTA Y SIMULACIÓN — B6–B12/B21/B33–B38 (L0/L1)                │
│    modelos, HAL, periféricos, escenarios y fallas                    │
└──────────────────────────────────────────────────────────────────────┘
```

### 4.2. Capas y responsabilidades

| Capa | Responsabilidad | Límite |
|---|---|---|
| L4 — Presentación | Espacios de trabajo de ingeniería, editores, visualización, filtros, evidencias | No accede a PostgreSQL ni al núcleo; consume la API |
| L3 — Servicios de ingeniería | Proyectos, cálculo, aplicaciones, sintonización, compilación de secuencias, protocolos, informes y autorización | No implementa control ni protección; no escribe en el lazo determinista |
| L3 — Persistencia | PostgreSQL, revisiones, auditoría, artefactos, evidencias | Propiedad de la API; el núcleo no la conoce |
| L2 — Ejecución determinista | Intérprete de secuencia compilada, árbitro de comandos, estados, control, supervisión y protecciones | Solo recibe artefactos aprobados; no conoce proyectos, UI ni base de datos |
| L1 — HAL y drivers | Periféricos, buses, comunicaciones | Sin lógica de ingeniería |
| L0 — Planta | Modelos o hardware físico | Fuente de mediciones y estados |

### 4.3. Componentes

| ID | Componente | Responsabilidad | Bloques |
|---|---|---|---|
| F9-PROJ | Gestión de proyectos e instalaciones | Jerarquía, identidad, configuraciones, revisiones, documentos, permisos y trazabilidad | B41 |
| F9-SIZE | Motor de dimensionamiento | Cálculo electromecánico, térmico, frenado, selección y comparación | B42 |
| F9-APP | Biblioteca de aplicaciones | Modelos funcionales parametrizables y envolventes de carga | B43 |
| F9-TUNE | Motor de sintonización | Identificación, ajuste, estabilidad, transitorios y comparación | B44 |
| F9-SEQ-AUTH | Autoría y compilación de secuencias | Modelo SFC/GRAFCET, editor, validación estática y artefacto compilado | B45 |
| F9-SEQ-RT | Runtime de secuencia | Ejecución determinista, temporización, paralelismo y supervisión | B45 |
| F9-COMM | Puesta en marcha virtual | Protocolos, casos, ejecución, inyección de fallas y criterios | B46 |
| F9-EVID | Evidencia y trazabilidad | Artefactos inmutables, hashes, informes y vínculos con B40 | B41/B46 |
| F9-UI | Espacio de ingeniería | Presentación y solicitudes; sin cálculo ni control | B41–B46 |

La separación evita componentes monolíticos: el proyecto no calcula, el cálculo no ejecuta, la aplicación no manda, la sintonización no aplica por sí sola, la secuencia no anula protecciones y la puesta en marcha no sustituye la operación.

## 5. Responsabilidades por bloque

### 5.1. B41 — Gestión de proyectos

Mantiene la jerarquía `proyecto → instalación → equipo/eje` y las referencias a configuración, escenario, documentación y evidencia. Administra revisiones inmutables, aprobaciones, permisos y trazabilidad. **No ejecuta comandos ni modifica configuraciones del controlador**: publica artefactos que B17/B45 consumen tras autorización.

### 5.2. B42 — Dimensionamiento

Calcula magnitudes electromecánicas a partir de entradas declaradas: par, potencia, inercia, aceleración, transmisión, frenado y régimen térmico. Propone selecciones del catálogo B22 con márgenes y condiciones de validez. **No selecciona componentes comerciales por sí solo ni declara aptitud física**; la selección es una recomendación calculada sujeta a revisión y aprobación.

### 5.3. B43 — Aplicaciones industriales

Describe el comportamiento funcional de la máquina como modelo parametrizable: transportador, bomba, ventilador, compresor, elevación, posicionamiento, bobinado o multieje. Define leyes de carga, envolvente operativa, restricciones y vínculos de simulación. **No duplica modelos físicos de B7/B9**; los parametriza y los conecta.

### 5.4. B44 — Sintonización automática

Diseña experimentos de identificación, estima modelos, calcula parámetros de controlador con restricciones, analiza estabilidad y respuesta, y compara configuraciones. **No aplica parámetros directamente**: genera una propuesta que sigue el camino de configuración B17, con autorización y verificación. La sintonización en producción no está autorizada por B41.0.

### 5.5. B45 — Secuencias industriales

Permite diseñar secuencias SFC/GRAFCET, validarlas, compilarlas y ejecutarlas de forma determinista. Las acciones son simbólicas y se resuelven por B16; las protecciones B15 conservan prioridad absoluta. **No se permite código arbitrario, acceso directo a hardware ni anulación de enclavamientos.**

### 5.6. B46 — Puesta en marcha virtual

Define protocolos de aceptación, casos, precondiciones, criterios cuantitativos, inyección de fallas y evidencia reproducible. Se ejecuta en simulación o banco virtual autorizado. **No ejecuta pruebas físicas ni declara aceptación industrial**; la validación física requiere autorización independiente conforme a RES-003.

## 6. Separación estricta

### 6.1. Diseño y ejecución

| Actividad | Dónde ocurre | Qué produce | Qué no puede hacer |
|---|---|---|---|
| Proyecto, configuración, revisión | L3/L4 | Artefacto versionado | No escribe en el controlador |
| Dimensionamiento | L3 | Estudio calculado | No selecciona ni energiza |
| Aplicación | L3 | Modelo funcional | No manda ni anula protecciones |
| Sintonización | L3 | Propuesta de parámetros | No aplica sin B17 y autorización |
| Secuencia | L3/L2 | Documento y artefacto compilado; ejecución | No accede a hardware ni a protecciones |
| Puesta en marcha | L3/L4 | Protocolo, resultados y evidencia | No sustituye la operación ni la validación física |
| Supervisión | L3/L4 | Lectura, alarmas y eventos | No corrige ni manda |
| Protección | L2 | Enclavamientos y paradas | No depende del diseño ni de la secuencia |

### 6.2. Vía de mando de la secuencia

La única vía de mando es:

```text
Secuencia compilada → F9-SEQ-RT → B16 (validación, arbitraje, estados)
→ B14/B13 → B8/B7 → planta
```

B15 evalúa protecciones en paralelo y conserva prioridad. La secuencia no puede escribir registros de potencia, forzar habilitación, ignorar un enclavamiento ni tratar una transición como confirmación de movimiento. Una transición solo avanza cuando su condición es verdadera según entradas válidas; una entrada inválida, obsoleta o ausente no se interpreta como verdadera.

### 6.3. Vía de aplicación de sintonización

```text
Estudio B44 → propuesta → revisión → B17 (criticidad, autorización, verificación)
→ configuración vigente → B14
```

La aplicación exige estado seguro, configuración válida, autorización y verificación posterior. Si la verificación falla, se revierte conforme a B17. La sintonización no puede cambiar límites de protección ni umbrales de B15.

### 6.4. Vía de puesta en marcha

```text
Protocolo B46 → caso → escenario B12/B21 → simulación/banco virtual
→ captura de evidencia → resultado → informe B40
```

La inyección de fallas solo se permite en simulación o banco virtual autorizado. Un caso físico requiere autorización separada, análisis de riesgos y modo de prueba explícito; no forma parte de la ejecución virtual de B46.

## 7. Modelo de información e identidades

### 7.1. Identidades

| Identidad | Origen | Regla |
|---|---|---|
| `project_id` | B41 | Estable; agrupa instalaciones y artefactos |
| `installation_id` | B41/B39 | Estable; puede referenciar `spatial_id` |
| `asset_id` | B22/B39 | Referencia al equipo; no se recrea |
| `axis_id` | B37/B39 | Referencia al eje; opcional |
| `configuration_id` | B17 | Referencia a configuración versionada |
| `revision` | B41–B46 | Entero positivo; inmutable |
| `study_id` | B42 | Estudio de dimensionamiento |
| `application_id` | B43 | Modelo funcional instanciado |
| `tuning_id` | B44 | Estudio de sintonización |
| `sequence_id` | B45 | Documento de secuencia |
| `protocol_id` | B46 | Protocolo de aceptación |
| `run_id` | B46 | Ejecución de un caso |
| `evidence_id` | B41/B46 | Evidencia inmutable |
| `scenario_id` | B12/B21 | Escenario reproducible |

Los identificadores de B7/B22/B37/B39/B40 se usan como referencia. La Fase IX no duplica geometría, catálogo, topología, eventos, alarmas, configuración ni históricos. Si una identidad no existe o no es válida, se rechaza; no se crea silenciosamente.

### 7.2. Revisiones y estados

Todo artefacto de ingeniería tiene:

| Campo | Regla |
|---|---|
| `revision` | Entero ≥ 1; inmutable |
| `content_hash` | SHA-256 canónico; recalculable |
| `previous_revision` | Referencia a la revisión anterior o `null` |
| `status` | `borrador`, `en_revision`, `aprobado`, `obsoleto`, `archivado` |
| `approved_by` | Obligatorio cuando `status=aprobado` |
| `approved_at` | RFC 3339 con offset |

Una revisión aprobada no se modifica. Un cambio crea una revisión nueva. La concurrencia es optimista: guardar sobre una revisión que ya no es la cabeza produce conflicto, nunca sobrescritura silenciosa.

### 7.3. Clases de datos

| Clase | Significado | Regla |
|---|---|---|
| `calculado` | Resultado de una fórmula o algoritmo determinista | Declara fórmula, versión, entradas y validez |
| `simulado` | Resultado de un modelo de simulación | Declara modelo, semilla, dominio de reloj y escenario |
| `estimado` | Valor inferido con incertidumbre | Declara método e incertidumbre |
| `medido` | Valor de instrumentación o banco | Declara instrumento, calibración y calidad |
| `declarado` | Dato de entrada del usuario o del catálogo | Declara fuente, versión y responsabilidad |
| `seleccionado` | Componente elegido del catálogo | Declara referencia B22 y margen |

Una cadena de cálculo conserva la clase de cada entrada y el método de cada salida. No se promociona un `calculado` a `medido` ni un `simulado` a `validado`.

### 7.4. Unidades, tiempo e incertidumbre

- Unidades SI con símbolo explícito; se admiten unidades aprobadas del catálogo con conversión declarada.
- Magnitudes rotacionales: `rad/s`, `N·m`, `kg·m²`, `W`, `J`, `K`, `s`.
- Tiempo de simulación y tiempo de pared separados; se reutilizan `clock_domain`, `time_scale`, `session_id` y semilla de B40.
- Incertidumbre: `cuantificada`, `no_cuantificada` o `no_aplicable`, con unidad y método cuando exista.
- Dominio de validez: `nominal`, `condicional`, `fuera_de_dominio`, `desconocido`. Un resultado fuera de dominio se marca y no se usa para selección sin revisión.

## 8. Contratos

La Fase IX define seis contratos de datos propios, especificados en `docs/02-arquitectura/contratos-fase-IX.md`:

| Contrato | Objeto |
|---|---|
| `controlcore.project/1` | Proyecto, instalación, equipos, configuraciones, revisiones, documentos, permisos y trazabilidad |
| `controlcore.sizing/1` | Estudio de dimensionamiento, entradas, cálculos, resultados, selección y validez |
| `controlcore.application/1` | Modelo funcional de aplicación, parámetros, ley de carga, envolvente y vínculo de simulación |
| `controlcore.tuning/1` | Identificación, ajuste, estabilidad, transitorios, comparación y propuesta de aplicación |
| `controlcore.sequence/1` | Documento SFC/GRAFCET, interfaz, etapas, transiciones, acciones, temporización y artefacto compilado |
| `controlcore.commissioning/1` | Protocolo, casos, ejecución, fallas, criterios, resultados y evidencia |

Convenciones comunes: UTF-8 NFC; RFC 3339 con offset; zona IANA; períodos semiabiertos; decimales como cadenas exactas; identificadores estables; versión mayor obligatoria; rechazo de versiones desconocidas; sin `NaN`, `Infinity`, SQL, código ejecutable, rutas de sistema ni credenciales.

Los contratos no dependen de nombres de tablas, columnas ni rutas de la API. La UI y las exportaciones consumen la misma estructura canónica.

## 9. Persistencia

PostgreSQL es propiedad de la API. Las migraciones son **aditivas** y no alteran `config_version`, `config_audit`, `event_log`, `alarm_state`, las tablas espaciales de B39 ni las de históricos/informes de B40.

| Grupo | Tablas propuestas |
|---|---|
| B41 | `engineering_project`, `engineering_installation`, `engineering_asset`, `engineering_revision`, `engineering_document`, `engineering_permission`, `engineering_audit` |
| B42 | `sizing_study`, `sizing_case`, `sizing_result`, `sizing_selection`, `sizing_evidence` |
| B43 | `application_model`, `application_instance`, `application_parameter`, `application_envelope` |
| B44 | `tuning_study`, `tuning_experiment`, `tuning_result`, `tuning_comparison` |
| B45 | `sequence_document`, `sequence_revision`, `sequence_compiled`, `sequence_execution` |
| B46 | `commissioning_protocol`, `commissioning_case`, `commissioning_run`, `commissioning_result`, `commissioning_evidence` |

Reglas:

- Una revisión aprobada es inmutable; se conserva su hash y su procedencia.
- La auditoría es append-only y encadenada; no se elimina silenciosamente.
- Los artefactos grandes (bundles, PDF, CSV, evidencias) se guardan con SHA-256 y tamaño.
- La retención y el archivo se definen por categoría y requieren autorización; no se borra nada sin evidencia.
- El núcleo no accede a estas tablas.

## 10. Permisos y separación de funciones

Se reutiliza la autenticación local y los roles existentes `operator`, `technician` y `admin`. B41.0 **no modifica el modelo de roles aprobado**; propone capacidades que se asignan a los roles existentes y quedan sujetas a decisión.

| Capacidad | Operador | Técnico | Administrador |
|---|:-:|:-:|:-:|
| `project.read` | ✓ | ✓ | ✓ |
| `project.write` | — | ✓ | ✓ |
| `project.review` | — | ✓ | ✓ |
| `project.approve` | — | — | ✓ |
| `project.archive` | — | — | ✓ |
| `sizing.run` | — | ✓ | ✓ |
| `sizing.approve` | — | — | ✓ |
| `application.write` | — | ✓ | ✓ |
| `application.approve` | — | — | ✓ |
| `tuning.run` | — | ✓ | ✓ |
| `tuning.review` | — | ✓ | ✓ |
| `tuning.apply` | — | — | ✓ |
| `sequence.write` | — | ✓ | ✓ |
| `sequence.review` | — | ✓ | ✓ |
| `sequence.approve` | — | — | ✓ |
| `sequence.execute` | ✓ | ✓ | ✓ |
| `commissioning.run` | — | ✓ | ✓ |
| `commissioning.approve` | — | — | ✓ |
| `audit.read` | — | — | ✓ |

Reglas:

- La API autoriza cada operación; la UI solo oculta acciones no permitidas.
- Una operación crítica exige autorización explícita y auditoría.
- La separación autor/aprobador se aplica cuando el responsable la apruebe; B41.0 no la impone retroactivamente.
- Ningún rol puede anular protecciones, forzar habilitación ni aplicar una sintonización sin el camino B17.

## 11. Flujo de ingeniería

```text
1. Crear proyecto e instalación (B41)
2. Importar o referenciar equipos, ejes y escena (B22/B39)
3. Definir configuración de ingeniería y revisión (B41/B17)
4. Dimensionar (B42) → seleccionar del catálogo B22
5. Modelar la aplicación (B43) → envolvente y restricciones
6. Identificar y sintonizar en simulación (B44) → propuesta
7. Diseñar, validar y compilar la secuencia (B45)
8. Definir protocolo y ejecutar puesta en marcha virtual (B46)
9. Revisar, aprobar y publicar la revisión (B41)
10. Aplicar configuración y secuencia por las vías autorizadas (B17/B45)
11. Operar, supervisar y conservar evidencia (B16/B18/B40)
```

Cada paso produce un artefacto versionado con hash y trazabilidad. Un paso no se considera completo por existir código o documento, sino por cumplir su criterio de aceptación.

## 12. Dependencias entre bloques

| Bloque | Depende de | Puede ejecutarse en paralelo con |
|---|---|---|
| B41.1 | B17; B18; B20; B22; B39 | — |
| B41.2 | B41.1; B12/B21; B17 | B42.1 |
| B41.3 | B41.1; B17; B18; B20 | B42; B43; B45 |
| B41.4 | B41.1–B41.3; B39; B40 | B46.1 |
| B42 | B7; B8; B9; B22; B41.1 | B43; B45 |
| B43 | B7; B9; B12; B14; B22; B41.1; B42.1 | B44; B45 |
| B44 | B13; B14; B15; B17; B41; B42; B43 | B45 |
| B45 | B13; B15; B16; B17; B18; B19; B20; B41 | B42; B43; B44 |
| B46 | B12; B21; B39; B40; B41–B45 | — |

Reglas:

- No se permiten dependencias circulares.
- B41.0 no autoriza el inicio de B41.1–B46.4.
- B42/B43/B45 pueden avanzar en paralelo tras sus dependencias; B44 requiere B42/B43; B46 requiere el cierre de B41–B45.
- Una dependencia no satisfecha bloquea la etapa; no se sustituye con suposiciones.

## 13. Fundamentos científicos, métodos y referencias

La Fase IX distingue **fundamento matemático**, **método numérico**, **estándar de referencia** y **dominio de validez**. Ninguna referencia se presenta como conformidad certificada.

### 13.1. B41 — Gestión de proyectos

- **Fundamentos:** gestión de configuración, identidad estable, revisiones inmutables, control de acceso basado en capacidades, auditoría append-only y trazabilidad requisito-artefacto-evidencia.
- **Métodos:** versionado con hash canónico, concurrencia optimista, validación estructural y semántica, importación/exportación determinista.
- **Referencias:** ISO 10007 (gestión de configuración) e ISO 55000 (gestión de activos) como marcos conceptuales; no se declara conformidad.
- **Validez:** la identidad y la revisión son válidas para el alcance declarado; no certifican aptitud física ni legal.

### 13.2. B42 — Dimensionamiento

- **Fundamentos:** mecánica newtoniana de rotación, conservación de energía, transmisión mecánica, frenado, pérdidas y régimen térmico.
- **Ecuaciones base:** `P = T·ω`; `T = J·dω/dt + T_carga + T_fricción`; `E_frenado = ½·J·(ω₁² − ω₂²)`; `T_rms = √(Σ T_k²·t_k / Σ t_k)`; modelo térmico de primer orden `dθ/dt = (P_pérdidas − (θ − θ_amb)/R_th)/C_th`.
- **Métodos:** cálculo algebraico exacto cuando sea posible; integración RK4 para perfiles y ciclos de trabajo; interpolación declarada para datos de catálogo; análisis de sensibilidad y propagación de incertidumbre.
- **Referencias:** IEC 60034-1 (máquinas eléctricas rotativas — valores nominales y comportamiento), IEC 61800-2 (accionamientos eléctricos de velocidad variable — requisitos generales) e IEC 60204-1 (equipo eléctrico de máquinas) como referencias técnicas; no se declara conformidad.
- **Validez:** las fórmulas son válidas dentro de las hipótesis declaradas (rigidez, linealidad, régimen, temperatura, eficiencia). Fuera de ellas el resultado se marca `fuera_de_dominio`.

### 13.3. B43 — Aplicaciones industriales

- **Fundamentos:** leyes de carga mecánica, afinidad de bombas y ventiladores, mecánica de transporte, elevación gravitatoria, posicionamiento y cinemática multieje.
- **Leyes base:** par constante, par cuadrático con la velocidad y potencia constante; `Q ∝ n`, `H ∝ n²`, `P ∝ n³` para bombas/ventiladores dentro de su dominio; `T_elevación = m·g·r`; `T_bobinado = F·r(t)` con radio variable.
- **Métodos:** evaluación determinista en el tiempo, perfiles de velocidad, interpolación de tablas y validación de envolvente.
- **Referencias:** IEC 61131-3 (lenguajes de programación de controladores) e ISO 12100 (principios de apreciación del riesgo) como referencias; no se declara conformidad.
- **Validez:** cada aplicación declara su dominio; una ley de afinidad no se aplica fuera de su rango de similitud.

### 13.4. B44 — Sintonización automática

- **Fundamentos:** identificación de sistemas, respuesta en frecuencia, estabilidad de lazo cerrado, márgenes de ganancia y fase, sensibilidad, rechazo de perturbaciones y limitaciones de actuador.
- **Métodos:** mínimos cuadrados ordinarios y recursivos, estimación de funciones de transferencia, respuesta al escalón, respuesta en frecuencia, ajuste PI/PID por reglas deterministas y optimización con restricciones y criterio de convergencia.
- **Referencias:** literatura de identificación y control (Ljung; Åström y Hägglund) y criterios de estabilidad clásicos; no se declara conformidad con norma alguna.
- **Validez:** el modelo identificado es válido en la región excitada. Fuera de ella, la sintonización se marca condicional. No se extrapola a una máquina distinta.

### 13.5. B45 — Secuencias industriales

- **Fundamentos:** autómatas de estados finitos, redes de Petri para concurrencia, semántica de SFC/GRAFCET, temporización y sincronización.
- **Métodos:** validación estática de alcanzabilidad, conflictos, bloqueos y sincronización; compilación a un artefacto determinista; ejecución por ciclo de scan con política de disparo declarada.
- **Referencias:** IEC 60848 (GRAFCET) e IEC 61131-3 (SFC) como referencias de lenguaje; **no se declara conformidad** ni se atribuye certificación.
- **Validez:** la semántica se define en el perfil propio de ControlCore. Una secuencia validada no sustituye el análisis de riesgos ni las protecciones.

### 13.6. B46 — Puesta en marcha virtual

- **Fundamentos:** pruebas basadas en modelos, criterios cuantitativos, inyección de fallas, reproducibilidad, cobertura y evidencia.
- **Métodos:** escenarios con semilla, ejecución determinista, captura de trazas, comparación contra criterios y veredicto con evidencia.
- **Referencias:** VDI/VDE 3693 (puesta en marcha virtual) e ISO/IEC/IEEE 29119 (pruebas de software) como referencias conceptuales; GUM (JCGM 100:2008) para incertidumbre; no se declara conformidad.
- **Validez:** los resultados son virtuales. No sustituyen pruebas físicas, validación eléctrica, mecánica, ambiental ni de seguridad.

## 14. Reutilización efectiva

La reutilización de código propio compatible es la estrategia preferente. Se reimplementa solo lo técnicamente incompatible y se desarrolla solo lo ausente. La matriz completa está en `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md`.

| Capacidad de la Fase IX | Origen evaluado | Clase | Etapa |
|---|---|---|---|
| Revisiones, bundles y concurrencia optimista | SimEnergy | A | B41 |
| Inventario, incorporación y evidencia operativa | ControlTextile | A/P | B41/B46 |
| Permisos por ámbito y auditoría | FactoryTwin | P | B41 |
| Catálogo de cálculos y comparación técnica | SmartEnergy/FactoryTwin | A/P | B42/B44 |
| Modelos de máquina, accionamiento y red | SimEnergy | P/A | B42/B43/B44 |
| Escenarios, línea, flujo y comparación | FactoryTwin | A/P | B43/B46 |
| PLC virtual, scan y banco de laboratorio | FactoryTwin | P/A | B45/B46 |
| Identidad, incertidumbre y evidencia metrológica | SmartEnergy | P | B42/B44/B46 |
| Editor/compilador/runtime SFC/GRAFCET | — | N | B45 |
| Motor de dimensionamiento y selección | — | N | B42 |
| Biblioteca de aplicaciones parametrizables | — | N | B43 |
| Motor de sintonización automática | — | N | B44 |
| Protocolos y evidencia de puesta en marcha | — | N | B46 |

Reglas de incorporación: copia con procedencia; renombrado completo; contratos propios; dominio inyectado; sin submódulos ni `import` entre repositorios; pruebas de caracterización; sin duplicación de fuentes; licencia y atribución verificadas.

## 15. Validación y presupuestos

La estrategia completa está en `docs/05-validacion/estrategia-validacion-fase-IX.md`. Los presupuestos son **objetivos**, no resultados de B41.0.

| Bloque | Presupuesto objetivo |
|---|---|
| B41 | Apertura de proyecto de 1.000 equipos p95 ≤ 500 ms; guardado de revisión p95 ≤ 1 s; bundle de 50 MB ≤ 10 s |
| B42 | Cálculo de 10.000 puntos de ciclo de trabajo ≤ 2 s; punto de operación ≤ 50 ms; repetibilidad bit a bit con mismas entradas |
| B43 | Validación de parámetros ≤ 100 ms; paso de modelo de aplicación ≤ 100 µs; 10.000 pasos ≤ 1 s |
| B44 | Identificación de 10.000 muestras ≤ 30 s; ajuste de 100 iteraciones ≤ 5 s; repetibilidad bit a bit |
| B45 | Compilación de 500 etapas/1.000 transiciones ≤ 2 s; ejecución dentro del ciclo de 1 ms; 0 dependencias de reloj de pared |
| B46 | 100 casos virtuales ≤ 10 min; informe ≤ 30 s; mismo hash con misma semilla y configuración |

Si un presupuesto no se cumple, la etapa registra desviación, causa y mitigación. No se ajusta retroactivamente sin aprobación.

## 16. Descomposición en etapas

| Etapa | Contenido | Criterio de aceptación |
|---|---|---|
| B41.0 | Arquitectura integral de la Fase IX | Documento completo, coherente y trazable; sin código; aceptación formal pendiente |
| B41.1 | Modelo de proyectos, instalaciones y equipos | Jerarquía, identidad, referencias B22/B39 y validación estructural |
| B41.2 | Configuraciones, revisiones y escenarios | Revisiones inmutables, concurrencia optimista, vínculo B12/B17 |
| B41.3 | Documentación, permisos y trazabilidad | Capacidades, auditoría, documentos y matriz requisito-artefacto |
| B41.4 | Ciclo de vida, importación/exportación e interfaz | Bundle determinista, clonación, archivo y UI; validación B41 |
| B42.1 | Fundamentos y cálculo electromecánico | Fórmulas, unidades, validez y pruebas de referencia |
| B42.2 | Frenado, régimen térmico y ciclo de trabajo | Energía, temperatura, `T_rms` y límites |
| B42.3 | Selección y comparación de componentes | Selección B22, márgenes, alternativas y trazabilidad |
| B42.4 | Sensibilidad, incertidumbre y validación B42 | Propagación, dominio, repetibilidad y matriz |
| B43.1 | Catálogo y contratos de aplicaciones | Esquemas por tipo, leyes de carga y validación |
| B43.2 | Transportadores, bombas y ventiladores | Modelos, envolventes y pruebas |
| B43.3 | Compresores, elevación y posicionamiento | Modelos, restricciones y pruebas |
| B43.4 | Bobinado, multieje, integración y validación B43 | Radio variable, coordinación, simulación y matriz |
| B44.1 | Identificación de modelos | Experimento, estimación, validación y límites |
| B44.2 | Ajuste determinista de controladores | PI/PID, restricciones, convergencia y repetibilidad |
| B44.3 | Estabilidad, transitorios y perturbaciones | Márgenes, sobreimpulso, asentamiento y rechazo |
| B44.4 | Comparación, aplicación controlada y validación B44 | Comparación, propuesta B17, reversión y matriz |
| B45.1 | Lenguaje, modelo y editor SFC/GRAFCET | Documento, editor y validación estructural |
| B45.2 | Validación estática y compilación | Alcanzabilidad, conflictos, bloqueos y artefacto |
| B45.3 | Ejecución determinista y supervisión | Scan, transiciones, watchdog, B16/B15 y observabilidad |
| B45.4 | Temporización, paralelismo, integración y validación B45 | Temporizadores, sincronización, multieje y matriz |
| B46.1 | Protocolos y catálogo de casos | Precondiciones, criterios, aborto y roles |
| B46.2 | Ejecución automatizada y evidencia | Reproducibilidad, captura, hash y resultados |
| B46.3 | Inyección de fallas y criterios cuantitativos | Fallas, tolerancias, veredicto y cobertura |
| B46.4 | Informes, trazabilidad y validación integral de Fase IX | B40, matriz completa, regresión, seguridad y aceptación |

## 17. Riesgos y decisiones abiertas

### 17.1. Riesgos

| Riesgo | Impacto | Mitigación |
|---|---|---|
| Modelo válido en simulación pero no en la máquina real | Alto | Dominio de validez, incertidumbre, revisión y separación de validación física |
| Datos de catálogo incompletos o inventados | Alto | Solo B22 o fuente declarada y versionada; sin valores ficticios |
| Selección de componente presentada como definitiva | Alto | Resultado `calculado`/`seleccionado`; aprobación humana y validación física |
| Sintonización inestable o excitación peligrosa | Alto | Modo seguro, límites, aborto, márgenes y aplicación solo por B17 |
| Secuencia con bloqueo, conflicto o acción contradictoria | Alto | Validación estática, semántica determinista y pruebas |
| La secuencia elude B16/B15 | Crítico | Vía única de mando y pruebas de no elusión |
| Falsa aceptación en puesta en marcha | Alto | Veredicto con evidencia, criterios declarados y revisión humana |
| Inyección de fallas en producción | Crítico | Solo simulación o banco virtual autorizado |
| Duplicación de identidad, configuración o eventos | Alto | Fuentes únicas B17/B18/B22/B39 y pruebas de no duplicación |
| Dependencia o contaminación entre productos | Alto | Copia adaptada, renombrado, sin submódulos ni imports cruzados |
| Crecimiento excesivo de persistencia | Medio | Límites, retención y archivo verificado |
| Permisos insuficientes o excesivos | Alto | Capacidades, auditoría y separación de funciones |
| Confundir calculado, simulado, estimado y medido | Alto | Clase de dato obligatoria y avisos visibles |
| Referencias normativas interpretadas como certificación | Alto | Lenguaje de referencia; sin declaración de conformidad |

### 17.2. Decisiones abiertas no bloqueantes

- Asignación definitiva de capacidades a los roles existentes y separación autor/aprobador.
- Ubicación del runtime de secuencia: núcleo C++20, firmware o componente separado; B41.0 recomienda núcleo determinista.
- Perfil exacto de SFC/GRAFCET y subconjunto de expresiones de transición.
- Fuente y versionado de datos de catálogo para B42.
- Fórmulas AC, térmicas y de transmisión que requieran aprobación de dominio.
- Márgenes de estabilidad y criterios de aceptación por familia.
- Alcance de la puesta en marcha física y su autorización independiente.
- Política de retención, archivo y cifrado de evidencias.
- Modelo de bundle de proyecto y tamaño máximo.
- Tratamiento de aplicaciones multieje y bobinado fuera del alcance virtual inicial.

## 18. Criterios de aceptación de B41.0

Verificación documental realizada el 2026-12-06:

- [x] Arquitectura con separación estricta de diseño, simulación, ejecución, supervisión y protección.
- [x] Responsabilidades y fronteras de B41–B46 definidas.
- [x] Dependencias entre bloques y con B6–B40 documentadas sin ciclos.
- [x] Seis contratos propios definidos con convenciones, invariantes, versionado y validación.
- [x] Identidades, unidades, tiempo, clases de datos, incertidumbre y dominios de validez.
- [x] Persistencia PostgreSQL aditiva, permisos y trazabilidad.
- [x] Flujo de ingeniería de extremo a extremo.
- [x] Fundamentos científicos, métodos numéricos y referencias normativas por bloque.
- [x] Matriz de reutilización con repositorios, ramas, commits, archivos, capacidades, compatibilidad y adaptación.
- [x] Estrategia de validación y presupuestos cuantitativos.
- [x] Descomposición de B41–B46 en etapas implementables con criterios.
- [x] Matriz de requisitos derivados y trazabilidad.
- [x] Registro de decisiones, riesgos y asuntos pendientes.
- [x] Plan maestro y arquitecturas general y software actualizados.
- [x] Sin código funcional, dependencias nuevas, modificaciones de bases de datos ni actividades físicas.
- [x] B39/B40 conservan su estado de pendientes de aceptación formal.
- [x] Sin declaración de PL/SIL, seguridad funcional, conformidad normativa ni aptitud industrial.

## 19. Referencias

- `docs/07-roadmap/plan-maestro.md` v0.47.
- `docs/00-gobierno/principios-ingenieria.md`.
- `docs/00-gobierno/metodologia-diseno.md`.
- `docs/01-requisitos/requisitos-funcionales.md`.
- `docs/01-requisitos/requisitos-no-funcionales.md`.
- `docs/01-requisitos/restricciones-sistema.md`.
- `docs/02-arquitectura/arquitectura-general.md`.
- `docs/02-arquitectura/arquitectura-software.md`.
- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md`.
- `docs/02-arquitectura/arquitectura-reportes-B40.md`.
- `docs/02-arquitectura/contratos-fase-IX.md`.
- `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md`.
- `docs/04-modulos/fase-IX-B41-B46.md`.
- `docs/05-validacion/estrategia-validacion-fase-IX.md`.
- `docs/06-decisiones/decision-B41-001-arquitectura-fase-IX.md`.
- `docs/03-seguridad-industrial/analisis-riesgos.md`.
- `docs/03-seguridad-industrial/normas-aplicables.md`.

## 20. Historial

- **1.1 — 2026-12-06 — Fase IX implementada:** B41.1–B46.4, seis contratos, servicios, UI, runtime de secuencia, puesta en marcha virtual y validación integrada. Pendiente de aceptación formal.

- **1.0 — 2026-12-06 — B41.0:** arquitectura integral de la Fase IX; seis bloques, cinco planos, separación diseño/ejecución/supervisión/protección; identidades, revisiones, clases de datos, unidades e incertidumbre; seis contratos; persistencia, permisos y flujo de ingeniería; fundamentos científicos y referencias; reutilización efectiva; presupuestos; descomposición en 25 etapas; riesgos, decisiones abiertas y criterios de aceptación. Documento sin código funcional ni actividades físicas.
