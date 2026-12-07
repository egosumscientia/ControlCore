# Especificaciones funcionales — Fase IX (B41–B46)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Especificaciones funcionales de gestión de proyectos, dimensionamiento, aplicaciones, sintonización, secuencias y puesta en marcha virtual
**Versión:** 1.1
**Estado:** B41.0 aceptado; B41.1–B46.4 y runtime SFC L2 implementados; 72/72 requisitos técnicos; Fase IX pendiente de aceptación formal
**Fase:** Fase IX
**Bloque:** B41.0 — exclusivamente documental y arquitectónico
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito y alcance

Este documento define el comportamiento funcional esperado de los seis bloques de la Fase IX. No implementa código, no selecciona dependencias, no modifica el núcleo C++20 ni autoriza actividades físicas. Las especificaciones describen entradas, salidas, interfaces, flujos, errores, restricciones y criterios de aceptación; la arquitectura se formaliza en `docs/02-arquitectura/arquitectura-fase-IX.md` y los contratos en `docs/02-arquitectura/contratos-fase-IX.md`.

La Fase IX **no reabre B1–B40**. B39.1–B39.7 y B40.0–B40.6 conservan su estado de completados técnicamente, pendientes de aceptación formal.

## 2. Modelo funcional común

### 2.1. Actores

| Actor | Rol existente | Uso de la Fase IX |
|---|---|---|
| Operador | `operator` | Consulta proyectos aprobados, ejecuta secuencias aprobadas, consulta evidencias |
| Técnico | `technician` | Crea y edita proyectos, estudios, aplicaciones, sintonizaciones y secuencias; ejecuta puesta en marcha virtual |
| Administrador técnico | `admin` | Revisa, aprueba, archiva, configura permisos y audita |
| Sistema | — | Valida, calcula, compila, ejecuta y registra sin sustituir autorizaciones humanas |

### 2.2. Flujo común

1. Crear o abrir un proyecto y una instalación.
2. Referenciar equipos, ejes, configuración, escenario y escena existentes.
3. Producir artefactos versionados: dimensionamiento, aplicación, sintonización, secuencia y protocolo.
4. Validar, revisar y aprobar.
5. Publicar o aplicar por la vía autorizada.
6. Ejecutar, supervisar y conservar evidencia.

### 2.3. Reglas comunes

- Toda operación de escritura exige capacidad y auditoría.
- Toda revisión aprobada es inmutable.
- Toda referencia a B17/B18/B22/B39/B40 debe existir; no se crea implícitamente.
- Todo resultado declara clase de dato, unidad, validez e incertidumbre cuando aplique.
- Ningún bloque crea comandos directos, anula protecciones ni sustituye la validación física.
- Un dato ausente, obsoleto o inválido no se interpreta como cero, normal ni verdadero.

## 3. B41 — Gestión de proyectos

### 3.1. Objetivo

Mantener la identidad y la trazabilidad del proyecto de ingeniería: proyecto, instalaciones, equipos, configuraciones, revisiones, escenarios, documentación, permisos y evidencias, sin duplicar las fuentes de B17/B18/B22/B39/B40.

### 3.2. Entradas

- Datos de proyecto: código, nombre, cliente opcional, zona horaria y descripción.
- Instalaciones y equipos: nombres, tipo, familia/variante, referencias de catálogo y configuración.
- Referencias espaciales B39 y de escenario B12/B21.
- Documentos con hash y revisión.
- Permisos y reglas de trazabilidad.

### 3.3. Salidas

- Proyecto versionado y aprobado.
- Árbol de instalaciones, equipos y ejes.
- Referencias verificadas a configuración, escenario, escena y documentos.
- Matriz de trazabilidad requisito-artefacto-evidencia.
- Bundle de proyecto determinista para importación/exportación.

### 3.4. Requisitos funcionales

| ID | Requisito |
|---|---|
| B41-F01 | Crear, abrir, listar y archivar proyectos con identidad estable. |
| B41-F02 | Crear instalaciones y asociar equipos y ejes sin duplicar identidades B22/B39. |
| B41-F03 | Referenciar configuración B17, escenario B12/B21 y escena B39; marcar referencias rotas. |
| B41-F04 | Crear revisiones inmutables con concurrencia optimista y comparación de revisiones. |
| B41-F05 | Mantener documentos con hash, tamaño, revisión y control de acceso. |
| B41-F06 | Aplicar capacidades por proyecto e instalación; auditar cada cambio. |
| B41-F07 | Registrar trazabilidad a requisitos, artefactos y evidencias. |
| B41-F08 | Exportar e importar un bundle determinista; rechazar contenido manipulado. |
| B41-F09 | Mostrar estados vacíos, referencias rotas, revisiones obsoletas y brechas de trazabilidad. |
| B41-F10 | No ejecutar comandos ni modificar configuraciones del controlador. |

### 3.5. Condiciones de error

| Condición | Respuesta |
|---|---|
| Identificador duplicado | Rechazo con `PROJECT_REFERENCE_MISSING` o validación específica |
| Referencia inexistente | Rechazo; no se crea la entidad implícitamente |
| Guardado sobre revisión no vigente | Conflicto `PROJECT_REVISION_CONFLICT`; no se sobrescribe |
| Modificación de revisión aprobada | Rechazo `PROJECT_IMMUTABLE` |
| Permiso insuficiente | Rechazo `PROJECT_PERMISSION_DENIED` |
| Bundle con hash inválido | Rechazo atómico |
| Referencia espacial rota | Proyecto marcado incompleto; no se inventa escena |

### 3.6. Etapas y criterios

| Etapa | Criterio de aceptación |
|---|---|
| B41.1 | Modelo de proyecto, instalación y equipo validado; identidades únicas; referencias B22/B39 verificadas; pruebas estructurales |
| B41.2 | Revisiones inmutables, concurrencia optimista, comparación y vínculo B17/B12/B21; pruebas de conflicto y rollback |
| B41.3 | Capacidades, auditoría, documentos y trazabilidad; pruebas de autorización y brechas |
| B41.4 | Bundle determinista, clonación, archivo, UI y validación integral B41; pruebas de importación/exportación y regresión |

## 4. B42 — Dimensionamiento

### 4.1. Objetivo

Calcular y documentar los requisitos electromecánicos de una máquina o accionamiento —potencia, par, inercia, aceleración, transmisión, frenado y régimen térmico— y proponer una selección de motor, accionamiento y componentes del catálogo B22 con márgenes y validez declarados.

### 4.2. Entradas

- Carga: par estático, ley de carga, inercia, fricción y perfil de velocidad.
- Transmisión: relación, etapas, eficiencia y holgura declarada.
- Ciclo de trabajo: segmentos con duración, velocidad y par.
- Ambiente: temperatura, altitud y refrigeración.
- Alimentación: tensión, frecuencia y fases cuando aplique.
- Catálogo B22 y fuente declarada de datos.

### 4.3. Salidas

- Estudio de dimensionamiento versionado.
- Cálculos con fórmula, entradas, unidad, clase, validez e incertidumbre.
- Resultados: par requerido, potencia, par eficaz, tiempos, energía de frenado y elevación térmica.
- Selección propuesta con comprobaciones y márgenes.
- Alternativas, sensibilidades y advertencias.

### 4.4. Requisitos funcionales

| ID | Requisito |
|---|---|
| B42-F01 | Exigir unidad, clase y fuente en toda entrada. |
| B42-F02 | Calcular potencia, par, inercia reflejada y aceleración con fórmulas versionadas. |
| B42-F03 | Calcular transmisión, pérdidas y eficiencia sin inventar valores. |
| B42-F04 | Calcular energía y tiempo de frenado. |
| B42-F05 | Calcular `T_rms`, ciclo de trabajo y elevación térmica. |
| B42-F06 | Proponer selección de motor, accionamiento y componentes desde B22. |
| B42-F07 | Calcular márgenes y comprobaciones; impedir selección con `no_cumple`. |
| B42-F08 | Declarar dominio de validez y marcar resultados fuera de dominio. |
| B42-F09 | Calcular sensibilidad e incertidumbre cuando se declaren. |
| B42-F10 | Producir resultados deterministas y reproducibles. |
| B42-F11 | Distinguir calculado, simulado, estimado, medido y declarado. |
| B42-F12 | Exportar el estudio con trazabilidad a entradas, fórmulas y catálogo. |

### 4.5. Condiciones de error

| Condición | Respuesta |
|---|---|
| Valor sin unidad | `SIZING_UNIT_MISSING` |
| Entrada sin fuente | `SIZING_INPUT_UNSOURCED` |
| Segmento de ciclo negativo o solapado | Rechazo de validación |
| Eficiencia fuera de `(0,1]` | Rechazo |
| Resultado fuera de dominio | Se conserva marcado; no se usa para selección |
| Selección sin catálogo | `SIZING_CATALOG_MISSING` |
| Comprobación no cumplida | Selección no válida |
| No convergencia numérica | `no_calculable`; no se inventa resultado |

### 4.6. Etapas y criterios

| Etapa | Criterio de aceptación |
|---|---|
| B42.1 | Fórmulas, unidades, validez y pruebas de referencia; cálculo de potencia, par, inercia y aceleración |
| B42.2 | Frenado, `T_rms`, ciclo de trabajo y térmica; pruebas con perfiles y límites |
| B42.3 | Selección B22, márgenes, alternativas y trazabilidad; pruebas de `no_cumple` |
| B42.4 | Sensibilidad, incertidumbre, dominio y validación B42; repetibilidad y matriz |

## 5. B43 — Aplicaciones industriales

### 5.1. Objetivo

Describir el comportamiento funcional de una máquina mediante modelos parametrizables y declarativos, sin duplicar los modelos físicos de B7/B9. Las aplicaciones cubren transportadores, bombas, ventiladores, compresores, elevación, posicionamiento, bobinado y multieje.

### 5.2. Entradas

- Tipo de aplicación y esquema de parámetros versionado.
- Parámetros mecánicos y operativos con unidad, clase y fuente.
- Ley de carga, rango de velocidad y dirección.
- Envolvente operativa y restricciones.
- Vínculo a modelo B7/B9, escenario B12/B21 y semilla.

### 5.3. Salidas

- Modelo de aplicación versionado.
- Ley de carga evaluable y rango de validez.
- Envolvente, restricciones y advertencias.
- Vínculo de simulación reproducible.
- Interfaz de entradas, salidas y ejes.

### 5.4. Requisitos funcionales

| ID | Requisito |
|---|---|
| B43-F01 | Ofrecer el catálogo de tipos aprobado con esquema propio por tipo. |
| B43-F02 | Validar parámetros obligatorios, unidades y rangos. |
| B43-F03 | Evaluar leyes de carga deterministas dentro del dominio. |
| B43-F04 | Modelar transportador con masa, fricción, inclinación, polea y reductor. |
| B43-F05 | Modelar bomba y ventilador con leyes de afinidad y límites de similitud. |
| B43-F06 | Modelar compresor con parámetros funcionales declarados; sin termodinámica no aprobada. |
| B43-F07 | Modelar elevación con gravedad, radio, contrapeso y freno. |
| B43-F08 | Modelar posicionamiento y multieje con perfil, precisión y sincronización. |
| B43-F09 | Modelar bobinado con tensión, radio variable, ancho y conicidad. |
| B43-F10 | Declarar envolvente y restricciones sin sustituir B15/B22. |
| B43-F11 | Vincular simulación con modelo, escenario, semilla y dominio de reloj. |
| B43-F12 | Validar el modelo con pruebas de carga, límites y reproducibilidad. |

### 5.5. Condiciones de error

| Condición | Respuesta |
|---|---|
| Tipo no aprobado | `APPLICATION_KIND_UNSUPPORTED` |
| Parámetro ausente o fuera de rango | `APPLICATION_PARAMETER_INVALID` |
| Unidad incompatible | Rechazo |
| Ley fuera de dominio | Resultado `fuera_de_dominio` |
| Escenario sin semilla | Rechazo |
| Envolvente contradice B15/B22 | Advertencia y revisión obligatoria |
| Modelo B7/B9 inexistente | Rechazo; no se crea modelo implícito |

### 5.6. Etapas y criterios

| Etapa | Criterio de aceptación |
|---|---|
| B43.1 | Catálogo, esquemas, leyes de carga y validación estructural |
| B43.2 | Transportadores, bombas y ventiladores; pruebas de carga y afinidad |
| B43.3 | Compresores, elevación y posicionamiento; pruebas de límites y gravedad |
| B43.4 | Bobinado, multieje, integración con simulación y validación B43 |

## 6. B44 — Sintonización automática

### 6.1. Objetivo

Identificar un modelo del conjunto máquina-accionamiento-controlador, calcular parámetros de controlador con restricciones, analizar estabilidad y respuesta, y comparar configuraciones sin aplicar cambios directamente al control.

### 6.2. Entradas

- Planta o modelo B7/B9 y escenario B12/B21.
- Datos de experimento o simulación.
- Modo: `offline`, `virtual_bench` o `commissioning`.
- Objetivo de control, restricciones y límites de seguridad.
- Configuración vigente B17.

### 6.3. Salidas

- Estudio de sintonización versionado.
- Modelo identificado con estructura, parámetros, incertidumbre y validez.
- Ganancias propuestas con márgenes y métricas transitorias.
- Comparación de configuraciones.
- Propuesta de aplicación a B17, con verificación y reversión.

### 6.4. Requisitos funcionales

| ID | Requisito |
|---|---|
| B44-F01 | Soportar modos offline, banco virtual y puesta en marcha; producción no autorizada. |
| B44-F02 | Exigir límites de seguridad y aborto en todo experimento. |
| B44-F03 | Diseñar excitación compatible con B15 y la aplicación. |
| B44-F04 | Identificar modelos con estructura, parámetros y validez. |
| B44-F05 | Validar el modelo con datos no usados en la identificación. |
| B44-F06 | Calcular PI/PID con algoritmo determinista y criterio de convergencia. |
| B44-F07 | Calcular márgenes de ganancia y fase. |
| B44-F08 | Calcular sobreimpulso, asentamiento, tiempo de subida y rechazo de perturbaciones. |
| B44-F09 | Respetar límites de actuador, saturación y protección. |
| B44-F10 | Comparar configuraciones con las mismas condiciones o declarar diferencias. |
| B44-F11 | Aplicar ganancias solo por B17, con autorización y verificación. |
| B44-F12 | Conservar evidencia, auditoría y trazabilidad. |

### 6.5. Condiciones de error

| Condición | Respuesta |
|---|---|
| Modo no autorizado | `TUNING_UNSAFE_MODE` |
| Experimento sin límites | Rechazo |
| Modelo no validado | Resultado `condicional` o rechazo |
| Sin márgenes de estabilidad | `TUNING_UNSTABLE` |
| Restricción de actuador violada | Rechazo de la propuesta |
| No convergencia | `no_calculable`; no se inventan ganancias |
| Aplicación sin B17 | `TUNING_APPLY_DENIED` |
| Verificación posterior fallida | Reversión B17 y registro |

### 6.6. Etapas y criterios

| Etapa | Criterio de aceptación |
|---|---|
| B44.1 | Identificación, experimento, validación y límites |
| B44.2 | Ajuste PI/PID determinista, restricciones y convergencia |
| B44.3 | Estabilidad, transitorios, perturbaciones y métricas |
| B44.4 | Comparación, propuesta B17, reversión y validación B44 |

## 7. B45 — Secuencias industriales

### 7.1. Objetivo

Permitir el diseño gráfico, la validación, la compilación y la ejecución determinista de secuencias SFC/GRAFCET, con temporización, paralelismo, sincronización y supervisión, sin eludir B15/B16.

### 7.2. Entradas

- Proyecto, instalación y alcance.
- Interfaz de entradas, salidas simbólicas, variables internas y ejes.
- Etapas, acciones, transiciones, ramas y temporización.
- Artefacto compilado y configuración aprobada.

### 7.3. Salidas

- Documento de secuencia versionado.
- Artefacto compilado con hash.
- Estado de ejecución, transiciones y diagnósticos.
- Supervisión de variables, alarmas y watchdog.
- Evidencia de ejecución para B46/B40.

### 7.4. Requisitos funcionales

| ID | Requisito |
|---|---|
| B45-F01 | Modelar documento SFC/GRAFCET con perfil propio y referencia a IEC 60848/IEC 61131-3. |
| B45-F02 | Editar etapas, transiciones, acciones, ramas y temporizadores. |
| B45-F03 | Validar alcanzabilidad, conflictos, bloqueos y sincronización. |
| B45-F04 | Compilar a un artefacto determinista con hash. |
| B45-F05 | Ejecutar en el ciclo de scan con política de disparo determinista. |
| B45-F06 | Resolver acciones por B16; no acceder directamente a hardware. |
| B45-F07 | Mantener B15 con prioridad absoluta. |
| B45-F08 | Soportar temporización, paralelismo y sincronización. |
| B45-F09 | Supervisar estado, transiciones, watchdog y alarmas. |
| B45-F10 | Rechazar expresiones y acciones fuera del subconjunto aprobado. |
| B45-F11 | Producir estado seguro ante watchdog, artefacto inválido o falla interna. |
| B45-F12 | Conservar trazabilidad y evidencia de ejecución. |

### 7.5. Condiciones de error

| Condición | Respuesta |
|---|---|
| Sin etapa inicial o etapa inalcanzable | `SEQUENCE_INVALID` |
| Transición sin condición u origen | Rechazo |
| Conflicto de acciones | Rechazo |
| Rama paralela sin sincronización | Rechazo |
| Expresión no soportada | `SEQUENCE_EXPRESSION_UNSUPPORTED` |
| Hash de artefacto distinto | `SEQUENCE_ARTIFACT_MISMATCH` |
| Intento de eludir B15/B16 | `SEQUENCE_PROTECTION_BYPASS` |
| Watchdog expirado | Estado seguro; sin reinicio automático |
| Entrada inválida u obsoleta | No se interpreta como verdadera |

### 7.6. Etapas y criterios

| Etapa | Criterio de aceptación |
|---|---|
| B45.1 | Modelo, editor y validación estructural |
| B45.2 | Validación estática y compilación con artefacto verificable |
| B45.3 | Runtime determinista, watchdog, B16/B15 y supervisión |
| B45.4 | Temporización, paralelismo, sincronización, multieje y validación B45 |

## 8. B46 — Puesta en marcha virtual

### 8.1. Objetivo

Definir y ejecutar protocolos de aceptación virtual reproducibles, con casos, criterios cuantitativos, inyección de fallas, evidencia y trazabilidad, sin sustituir la validación física ni declarar aptitud industrial.

### 8.2. Entradas

- Proyecto, instalación y alcance aprobados.
- Protocolo con objetivos, precondiciones, seguridad y roles.
- Casos con escenario, pasos, expectativa, tolerancia, aborto y evidencia.
- Escenario B12/B21, semilla y dominio de reloj.
- Artefactos B41–B45 aprobados.

### 8.3. Salidas

- Protocolo versionado.
- Ejecución con resultados por caso.
- Veredicto `pass`, `fail`, `inconclusive` o `not_run`.
- Evidencias inmutables con hash.
- Informe reproducible B40 y matriz de trazabilidad.

### 8.4. Requisitos funcionales

| ID | Requisito |
|---|---|
| B46-F01 | Definir protocolos con alcance, precondiciones, seguridad y roles. |
| B46-F02 | Definir casos con escenario, pasos, expectativa y tolerancia. |
| B46-F03 | Verificar precondiciones antes de ejecutar. |
| B46-F04 | Ejecutar casos de forma automatizada y determinista. |
| B46-F05 | Aplicar criterios cuantitativos y registrar desviaciones. |
| B46-F06 | Inyectar fallas solo en simulación o banco virtual autorizado. |
| B46-F07 | Capturar evidencia inmutable con SHA-256. |
| B46-F08 | Reproducir una ejecución con la misma semilla y configuración. |
| B46-F09 | Emitir veredicto solo con evidencia suficiente. |
| B46-F10 | Generar informe B40 con resultados, límites y trazabilidad. |
| B46-F11 | Separar explícitamente ejecución virtual y física. |
| B46-F12 | Validar integralmente la Fase IX y registrar brechas. |

### 8.5. Condiciones de error

| Condición | Respuesta |
|---|---|
| Caso sin expectativa o tolerancia | `COMMISSIONING_CASE_INVALID` |
| Veredicto sin evidencia | `COMMISSIONING_EVIDENCE_MISSING` |
| Ejecución física sin autorización | `COMMISSIONING_PHYSICAL_UNAUTHORIZED` |
| Precondición no cumplida | Caso `not_run`; no se ejecuta |
| Inyección de fallas fuera del banco | Rechazo |
| Resultado fuera de tolerancia | `fail` con desviación |
| Evidencia manipulada | Rechazo por hash |
| Semilla o dominio ausente | Rechazo de reproducibilidad |

### 8.6. Etapas y criterios

| Etapa | Criterio de aceptación |
|---|---|
| B46.1 | Protocolos, catálogo de casos, precondiciones y roles |
| B46.2 | Ejecución automatizada, captura de evidencia, hash y resultados |
| B46.3 | Inyección de fallas, tolerancias, veredicto y cobertura |
| B46.4 | Informes B40, trazabilidad, regresión, seguridad y validación integral de Fase IX |

## 9. Matriz de requisitos derivados y trazabilidad

Los requisitos son **derivados de B41.0** y no modifican la línea base B2. Su incorporación formal requiere autorización. Se registran para trazabilidad y verificación.

### 9.1. B41

| ID | Requisito | Traza | Etapa |
|---|---|---|---|
| REQ-B41-001 | Mantener jerarquía proyecto-instalación-equipo con identidad estable. | B41; RF-023; RNF-002 | B41.1 |
| REQ-B41-002 | Referenciar identidades B7/B22/B37/B39 sin duplicarlas. | B39; B22 | B41.1 |
| REQ-B41-003 | Referenciar configuración B17, escenario B12/B21 y escena B39. | B17; B12; B39 | B41.1/B41.2 |
| REQ-B41-004 | Crear revisiones inmutables con concurrencia optimista. | RNF-002; RNF-003 | B41.2 |
| REQ-B41-005 | Vincular escenarios reproducibles con versión y hash. | B12; B21 | B41.2 |
| REQ-B41-006 | Gestionar documentos con SHA-256 y control de acceso. | RNF-003; RNF-004 | B41.3 |
| REQ-B41-007 | Aplicar capacidades por proyecto e instalación. | RNF-004 | B41.3 |
| REQ-B41-008 | Auditar cambios, aprobaciones y accesos. | RNF-003; B18 | B41.3 |
| REQ-B41-009 | Mantener trazabilidad requisito-artefacto-evidencia. | RES-005 | B41.3 |
| REQ-B41-010 | Exportar e importar bundle determinista y verificado. | B39; B40 | B41.4 |
| REQ-B41-011 | No ejecutar comandos ni modificar configuraciones del controlador. | RF-001; B16 | Todas |
| REQ-B41-012 | Validar el bloque con pruebas estructurales, de conflicto y autorización. | RNF-005 | B41.4 |

### 9.2. B42

| ID | Requisito | Traza | Etapa |
|---|---|---|---|
| REQ-B42-001 | Exigir unidad, clase y fuente en toda entrada. | RNF-001; RES-006 | B42.1 |
| REQ-B42-002 | Calcular potencia, par, inercia y aceleración con fórmulas versionadas. | RF-005; RF-006; B7 | B42.1 |
| REQ-B42-003 | Calcular transmisión, relación, eficiencia y pérdidas. | B7; B8 | B42.1 |
| REQ-B42-004 | Calcular energía y tiempo de frenado. | RF-003; B14 | B42.2 |
| REQ-B42-005 | Calcular `T_rms`, ciclo de trabajo y elevación térmica. | RF-016; B8 | B42.2 |
| REQ-B42-006 | Proponer selección desde el catálogo B22. | B22 | B42.3 |
| REQ-B42-007 | Calcular márgenes y comprobaciones de selección. | B22 | B42.3 |
| REQ-B42-008 | Declarar dominio de validez y marcar resultados fuera de dominio. | RES-006 | B42.1–B42.3 |
| REQ-B42-009 | Calcular sensibilidad e incertidumbre cuando se declaren. | RNF-001 | B42.4 |
| REQ-B42-010 | Producir resultados deterministas y reproducibles. | RNF-001 | B42.1–B42.4 |
| REQ-B42-011 | Distinguir calculado, simulado, estimado, medido y declarado. | B40 | Todas |
| REQ-B42-012 | Exportar estudio con trazabilidad a entradas, fórmulas y catálogo. | RES-005 | B42.4 |

### 9.3. B43

| ID | Requisito | Traza | Etapa |
|---|---|---|---|
| REQ-B43-001 | Ofrecer catálogo de tipos de aplicación aprobado. | B7; B9 | B43.1 |
| REQ-B43-002 | Definir esquema de parámetros versionado por tipo. | B22; B41 | B43.1 |
| REQ-B43-003 | Evaluar leyes de carga deterministas dentro del dominio. | RNF-001 | B43.1 |
| REQ-B43-004 | Modelar transportador con masa, fricción, inclinación y reductor. | B9; B14 | B43.2 |
| REQ-B43-005 | Modelar bomba y ventilador con leyes de afinidad. | B9 | B43.2 |
| REQ-B43-006 | Modelar compresor con parámetros funcionales declarados. | B9 | B43.3 |
| REQ-B43-007 | Modelar elevación con gravedad, radio, contrapeso y freno. | B9; B14 | B43.3 |
| REQ-B43-008 | Modelar posicionamiento y multieje con precisión y sincronización. | B14; B37 | B43.3/B43.4 |
| REQ-B43-009 | Modelar bobinado con tensión y radio variable. | B9; B14 | B43.4 |
| REQ-B43-010 | Declarar envolvente y restricciones sin sustituir B15/B22. | RF-017; B15 | B43.1–B43.4 |
| REQ-B43-011 | Vincular simulación con modelo, escenario, semilla y dominio. | B12; B21 | B43.4 |
| REQ-B43-012 | Validar modelos con pruebas de carga, límites y reproducibilidad. | RNF-005 | B43.4 |

### 9.4. B44

| ID | Requisito | Traza | Etapa |
|---|---|---|---|
| REQ-B44-001 | Soportar modos offline, banco virtual y puesta en marcha; producción no autorizada. | B14; B15; RES-003 | B44.1 |
| REQ-B44-002 | Exigir límites de seguridad y aborto en experimentos. | RF-001; RNF-005 | B44.1 |
| REQ-B44-003 | Diseñar excitación compatible con B15 y la aplicación. | B15; B43 | B44.1 |
| REQ-B44-004 | Identificar modelos con estructura, parámetros y validez. | RF-009; RNF-001 | B44.1 |
| REQ-B44-005 | Validar el modelo con datos no usados en la identificación. | RNF-001 | B44.1 |
| REQ-B44-006 | Calcular PI/PID de forma determinista con convergencia declarada. | RF-009; RF-010 | B44.2 |
| REQ-B44-007 | Calcular márgenes de ganancia y fase. | RNF-001 | B44.3 |
| REQ-B44-008 | Calcular sobreimpulso, asentamiento, subida y perturbaciones. | RNF-001 | B44.3 |
| REQ-B44-009 | Respetar límites de actuador, saturación y protección. | RF-010; B15 | B44.2/B44.3 |
| REQ-B44-010 | Comparar configuraciones en condiciones equivalentes. | RNF-001 | B44.4 |
| REQ-B44-011 | Aplicar ganancias solo por B17 con autorización y verificación. | RF-023; RF-025; B17 | B44.4 |
| REQ-B44-012 | Conservar evidencia, auditoría y trazabilidad. | RNF-003; RES-005 | B44.4 |

### 9.5. B45

| ID | Requisito | Traza | Etapa |
|---|---|---|---|
| REQ-B45-001 | Modelar documento SFC/GRAFCET con perfil propio. | B16; B45 | B45.1 |
| REQ-B45-002 | Referenciar IEC 60848 e IEC 61131-3 sin declarar conformidad. | B45 | B45.1 |
| REQ-B45-003 | Editar etapas, transiciones, acciones, ramas y temporizadores. | B20 | B45.1 |
| REQ-B45-004 | Validar alcanzabilidad, conflictos, bloqueos y sincronización. | RF-001; RF-002 | B45.2 |
| REQ-B45-005 | Compilar a artefacto determinista con hash. | RNF-001; RNF-005 | B45.2 |
| REQ-B45-006 | Ejecutar en el ciclo de scan con disparo determinista. | RF-001; B13 | B45.3 |
| REQ-B45-007 | Resolver acciones por B16; no acceder directamente a hardware. | RF-002; B16 | B45.3 |
| REQ-B45-008 | Mantener B15 con prioridad absoluta. | RF-015–RF-020; B15 | B45.3 |
| REQ-B45-009 | Soportar temporización, paralelismo y sincronización. | RF-005; RF-006 | B45.4 |
| REQ-B45-010 | Supervisar estado, transiciones, watchdog y alarmas. | RF-027; B18 | B45.3/B45.4 |
| REQ-B45-011 | Rechazar expresiones y acciones fuera del subconjunto aprobado. | RF-002; RNF-005 | B45.2 |
| REQ-B45-012 | Validar el bloque con pruebas de semántica, seguridad y regresión. | RNF-005 | B45.4 |

### 9.6. B46

| ID | Requisito | Traza | Etapa |
|---|---|---|---|
| REQ-B46-001 | Definir protocolos con alcance, precondiciones, seguridad y roles. | RES-003; RES-005 | B46.1 |
| REQ-B46-002 | Definir casos con escenario, pasos, expectativa y tolerancia. | B12; B21 | B46.1 |
| REQ-B46-003 | Verificar precondiciones antes de ejecutar. | RF-001; RES-003 | B46.2 |
| REQ-B46-004 | Ejecutar casos de forma automatizada y determinista. | RNF-001 | B46.2 |
| REQ-B46-005 | Aplicar criterios cuantitativos y registrar desviaciones. | RNF-005 | B46.3 |
| REQ-B46-006 | Inyectar fallas solo en simulación o banco virtual autorizado. | RES-003; B12 | B46.3 |
| REQ-B46-007 | Capturar evidencia inmutable con SHA-256. | RNF-003; B40 | B46.2 |
| REQ-B46-008 | Reproducir una ejecución con misma semilla y configuración. | RNF-001; B21 | B46.2 |
| REQ-B46-009 | Emitir veredicto solo con evidencia suficiente. | RES-005 | B46.3 |
| REQ-B46-010 | Generar informe B40 con resultados, límites y trazabilidad. | B40 | B46.4 |
| REQ-B46-011 | Separar ejecución virtual y física. | RES-003 | B46.1–B46.4 |
| REQ-B46-012 | Validar integralmente la Fase IX y registrar brechas. | RNF-005 | B46.4 |

## 10. Escenarios de extremo a extremo

| Escenario | Recorrido | Evidencia |
|---|---|---|
| E2E-01 — Proyecto y activo | Crear proyecto, instalación y equipo; vincular B22/B39; aprobar revisión | Proyecto aprobado, referencias y auditoría |
| E2E-02 — Dimensionamiento y selección | Definir carga, calcular, seleccionar de B22, comparar y aprobar | Estudio, cálculos, márgenes y alternativas |
| E2E-03 — Aplicación y simulación | Modelar transportador/bomba, vincular B7/B12, simular | Modelo, escenario, semilla y trazas |
| E2E-04 — Sintonización | Identificar en banco virtual, ajustar, validar márgenes y proponer B17 | Estudio, márgenes, comparación y propuesta |
| E2E-05 — Secuencia | Diseñar SFC, validar, compilar, ejecutar y supervisar | Documento, artefacto, trazas y estados |
| E2E-06 — Puesta en marcha | Definir protocolo, ejecutar casos, inyectar fallas, emitir veredicto e informe | Resultados, evidencia, informe y matriz |
| E2E-07 — Integración completa | Proyecto → dimensionamiento → aplicación → sintonización → secuencia → puesta en marcha → informe | Cadena completa de revisiones y evidencia |

## 11. Fuera de alcance de B41.0

- Implementación de código funcional, migraciones o dependencias.
- Compras, energización, programación de hardware, flasheo o pruebas físicas.
- Declaración de PL/SIL, seguridad funcional, conformidad normativa o aptitud industrial.
- Selección definitiva de componentes comerciales o datos de fabricante.
- Sustitución de la validación física por simulación.
- Cambios en la línea base de requisitos B2, en los contratos B39/B40 o en las aceptaciones existentes.
- Uso de LLM, servicios remotos o aleatoriedad no declarada en algoritmos de ingeniería.

## 12. Referencias

- `docs/02-arquitectura/arquitectura-fase-IX.md`.
- `docs/02-arquitectura/contratos-fase-IX.md`.
- `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md`.
- `docs/05-validacion/estrategia-validacion-fase-IX.md`.
- `docs/06-decisiones/decision-B41-001-arquitectura-fase-IX.md`.
- `docs/07-roadmap/plan-maestro.md` v0.47.
- `docs/01-requisitos/requisitos-funcionales.md`.
- `docs/01-requisitos/requisitos-no-funcionales.md`.
- `docs/01-requisitos/restricciones-sistema.md`.
- `docs/04-modulos/modelos-motores-B7.md`.
- `docs/04-modulos/seleccion-componentes-B22.md`.
- `docs/04-modulos/control-movimiento-B14.md`.
- `docs/04-modulos/proteccion-B15.md`.
- `docs/04-modulos/estados-comandos-B16.md`.
- `docs/04-modulos/configuracion-B17.md`.

## 13. Historial

- **1.0 — 2026-12-06 — B41.0:** especificaciones funcionales de B41–B46; actores, flujos, entradas, salidas, requisitos, errores, etapas y criterios; matriz de 72 requisitos derivados; escenarios de extremo a extremo; límites. Sin código funcional ni actividades físicas.
