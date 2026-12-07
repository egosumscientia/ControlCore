# Arquitectura de reportes e históricos — B40.0

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Arquitectura y especificación del módulo de reportes, históricos, informes y exportaciones
**Versión:** 1.1
**Estado:** Completado técnicamente — B40.1–B40.6 implementados; Fase VIII cerrada técnicamente; pendiente de aceptación formal (DEC-B40-001)
**Fase:** Fase VIII — Reportes e históricos operativos
**Bloque:** B40.0 — exclusivamente documental y arquitectónico
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito y alcance

Este documento formaliza la arquitectura del módulo **B40 — Reportes e históricos operativos** de ControlCore. El módulo permite consultar qué ocurrió en una instalación, equipo o eje durante un período; componer informes operativos, eléctricos, mecánicos, térmicos, de alarmas, de mantenimiento y de simulación; y exportarlos en CSV y PDF con una presentación comprensible para operarios, supervisores, mantenimiento e ingeniería industrial.

**B40.0 es exclusivamente documental y arquitectónico.** No incorpora código funcional, no modifica el núcleo C++20, no altera contratos existentes, no selecciona dependencias definitivas y no realiza actividades físicas. Las afirmaciones de este documento describen arquitectura, requisitos y criterios; no constituyen implementación, medición ni validación.

El módulo:

- **Observa y compone**, no controla. No crea setpoints, no habilita potencia, no anula protecciones y no modifica estados.
- **No bloquea ni altera el ciclo determinista de control.** La adquisición histórica es un consumidor desacoplado y con descarte explícito.
- **No inventa magnitudes, causas, diagnósticos ni indicadores.** La ausencia de datos se declara; no se sustituye por cero, normalidad ni valor ficticio.
- **No duplica** eventos, alarmas, configuración, identidad espacial ni catálogo ya existentes en B6–B39.
- **No crea dependencias entre productos.** Reutiliza y adapta selectivamente patrimonio propio de makeAutomatic, conservando la procedencia solo como registro interno.

La Fase VIII no reabre B1–B39, no modifica sus aceptaciones y no declara seguridad, PL/SIL ni aptitud industrial.

## 2. Estado y evidencia verificable

### 2.1. Capacidades existentes en ControlCore

| Capacidad | Estado | Evidencia |
|---|---|---|
| Núcleo determinista, HAL y planta virtual | Implementado | B6–B21; `include/controlcore/`, `tests/` |
| Siete familias y 16 variantes | Implementado | B7; `docs/04-modulos/modelos-motores-B7.md` |
| Control, protecciones, estados y comandos | Implementado | B14–B16; `docs/04-modulos/` |
| Configuración, auditoría y persistencia | Implementado | B17; PostgreSQL 18.7 verificado en B18 |
| Eventos, alarmas y diagnóstico | Implementado | B18; `api/service.py`, `api/persistence.py` |
| API FastAPI REST/WS y autenticación local | Implementado | B20; `api/main.py` (`/api/v1`, `/ws/v1`) |
| UI React/TypeScript con pestañas y roles | Implementado | B20; `ui/src/App.tsx`, `ui/src/api.ts` |
| Catálogo operativo de equipos y variantes | Aprobado | B22 v0.3; `docs/04-modulos/seleccion-componentes-B22.md` |
| Estación espacial 2D y catálogo de 66 entradas | Implementado — pendiente de aceptación formal | B39.1–B39.7; `ui/src/spatial/`, `api/spatial_store.py` |
| Validación virtual integral | Implementado | B21; `docs/05-validacion/validacion-integral-B21.md` |

Capacidades reutilizables directamente por B40:

- `RuntimeService.state()`, `family_state()`, `events()`, `alarms()`, `audit()` y `health()` como fuentes de solo lectura.
- Autenticación, sesiones, roles `operator`/`technician`/`admin` y `require_role()` de `api/security.py`.
- Envolvente de error `{error:{code,message,correlation_id,details}}` y límites de cuerpo/frecuencia de `api/main.py`.
- Conexión PostgreSQL, patrón de migraciones incrementales y adaptadores de `api/persistence.py` y `api/spatial_store.py`.
- Tablas `event_log` y `alarm_state` de B18 como fuente de eventos y alarmas.
- Identidad espacial de B39 (`spatial_id`, equipos, puertos y topología funcional) como referencias de alcance.
- Componentes, estilos, pestañas y permisos de la UI existente.

### 2.2. Capacidades inexistentes en ControlCore

La inspección del árbol confirma que **no existe** módulo de reportes, motor de históricos, adquisición de series temporales, consultas analíticas, informes, exportación CSV/PDF ni pantalla de reportes en ControlCore. Las coincidencias de «export» y «report» corresponden a la exportación de bundles espaciales B39 y a documentación, no a un módulo B40. `api/requirements.txt` no incluye ReportLab ni una biblioteca de hojas de cálculo.

El módulo B40 no parte de cero: reutiliza patrones y módulos compatibles de implementaciones propias de makeAutomatic, adaptados a los contratos y al vocabulario de ControlCore. La evaluación se registra en `docs/02-arquitectura/matriz-reutilizacion-B40.md`.

### 2.3. Patrimonio reutilizable E-40-01

El patrimonio E-40-01 es **desarrollo propio de makeAutomatic**, sin avisos de terceros en los módulos verificados. Se consultó en modo de solo lectura en las ramas `main` de los repositorios de origen, con los commits indicados. La procedencia, rutas y SHA-256 se conservan únicamente en la matriz interna y en `DEC-B40-001` §5; **no se trasladan** a código, contratos, UI ni documentación de producto.

| Origen interno | Commit verificado | Aportación evaluada |
|---|---|---|
| Repositorio de monitoreo energético | `cc435064561c94b1fea4bf83a392b29456ab933e` | Contrato canónico, validación, agregación determinista, CSV/ZIP, PDF ReportLab, archivo, consultas paginadas y vista de informes |
| Repositorio de históricos textiles | `4a13c697fd22c22b4bf126a0d85253fd1abf6836` | Consultas históricas, presupuestos, retención, particionado, cobertura y exportación CSV/PDF de cliente |
| Repositorio de informes operativos | `8dfcb961c22fffa1cc6a8b27775c72cd6b084987` | Catálogo de informes, agregaciones operativas, exportación CSV/XLSX, PDF comercial y formato de presentación |

La evaluación concluye que **no existe un módulo directamente importable**: los modelos de datos, el vocabulario, la autenticación y la persistencia pertenecen a otros productos. Lo reutilizable es el código de infraestructura y presentación, más los patrones de contrato, agregación, exportación y retención. B40.1–B40.4 incorporarán copias adaptadas de los módulos compatibles; solo se reimplementará lo técnicamente incompatible y se desarrollará lo ausente.

## 3. Principios de arquitectura

1. **Observación separada del control.** La adquisición, persistencia y generación de informes no forman parte del lazo determinista. El núcleo no conoce el módulo de reportes y no depende de PostgreSQL, red ni UI.
2. **Una sola fuente de verdad.** Los eventos y alarmas provienen de B18; la configuración de B17; la identidad y topología de B39; los estados, magnitudes y comandos del núcleo. B40 no duplica esas fuentes: las referencia o las proyecta con trazabilidad.
3. **Ausencia no es cero.** Un dato ausente, obsoleto, inválido o no cubierto se declara con su estado y calidad. No se imputan ceros, normalidad, causalidad ni ahorro.
4. **Determinismo y reproducibilidad.** Misma sesión, mismo rango, misma configuración y misma plantilla producen el mismo documento canónico y el mismo `content_hash`, con independencia del instante de generación.
5. **Tiempo explícito.** Se distinguen tiempo de control/simulación, tiempo de pared, dominio de reloj, escala y zona horaria. Los períodos son semiabiertos y la ambigüedad de horario de verano se resuelve de forma declarada, nunca silenciosa.
6. **Cobertura y calidad visibles.** Todo valor numérico se acompaña de unidad, cobertura, calidad y origen. Sin unidad aprobada no se publica un número.
7. **Una sola vía de datos y permisos.** La UI consume la API; la API aplica roles y límites; la base es propiedad de la API. La UI no accede a PostgreSQL ni al núcleo.
8. **Reutilización efectiva y autonomía.** Se copia y adapta código propio compatible, se renombra y se prueba. No se usan submódulos, dependencias remotas, servicios de pago, nube ni LLM.
9. **KISS, DRY y YAGNI.** Se reutiliza lo existente; no se crean capas, contratos ni abstracciones sin responsabilidad demostrada. No se implementan informes ni capacidades fuera del catálogo aprobado.
10. **Reporte no es certificación.** Un informe describe datos y limitaciones. No declara conformidad, seguridad, PL/SIL, diagnóstico físico ni aptitud industrial.

## 4. Estrategia de reutilización efectiva y adaptación selectiva

### 4.1. Estrategia preferente

La reutilización de código compatible es la estrategia preferente de B40. La reimplementación se reserva para aquello cuya incompatibilidad técnica esté demostrada; lo ausente se desarrolla nuevo y se declara como tal. La adaptación no crea dependencias entre productos: el código se copia al repositorio de ControlCore, se renombra, se desacopla y se valida con pruebas propias.

La autonomía se preserva en el producto: no se trasladan nombres de producto, espacios de nombres, identificadores, contratos, literales de almacenamiento, cadenas de interfaz ni vocabularios de dominio. La procedencia se conserva únicamente como registro interno de trazabilidad y atribución.

### 4.2. Inventario de reutilización

| ID | Implementación reutilizable | Capacidades verificadas | Adaptación en ControlCore |
|---|---|---|---|
| R-CONTRACT-01 | Validador, canonicalización e identidad de documento | Esquema versionado, campos obligatorios, decimales como cadenas, exclusión del hash semántico, `report_id` y `revision` | Adaptar a `controlcore.report/1`; vocabulario y familias propias; conservar el motor de validación |
| R-AGG-01 | Agregación temporal determinista | Cubos hora/día/semana/mes/año, métodos suma/media/máximo/mínimo/último/diferencia, cobertura y peor calidad | Adaptar a magnitudes y estados de ControlCore; sin fórmulas eléctricas nuevas |
| R-QUERY-01 | Consultas históricas paginadas | Cursores estables, límites, filtros por período/alcance, orden determinista | Adaptar a tablas propias y a identidad B7/B22/B39 |
| R-INTEG-01 | Integridad histórica y correcciones | Reconstrucción de revisiones, referencias de entrada, hallazgos de integridad | Reutilizar conceptos; adaptar a eventos, estados y revisiones de ControlCore |
| R-CSV-01 | Exportación CSV/ZIP determinista | Columnas de contrato, manifiesto, SHA-256 por archivo, escape de fórmulas, streaming | Adaptar a columnas industriales y a la envolvente `controlcore.report.export/1` |
| R-PDF-01 | Generador PDF con ReportLab | Portada, resumen, secciones, tablas, gráficas, cabecera/pie, fuentes incrustadas, modo invariante | Copia adaptada; identidad ControlCore/makeAutomatic; dependencia a aprobar en B40.4 |
| R-ARCH-01 | Archivo, retención y auditoría | Revisiones inmutables, políticas, artefactos, revalidación y borrado autorizado | Adaptar a históricos y documentos de ControlCore; sin borrado silencioso |
| R-RET-01 | Retención y particionado PostgreSQL | Políticas por categoría, cursores, archivo verificado antes de retirar, rangos sin huecos | Reutilizar patrón; dimensionar a series temporales de ControlCore |
| R-COVER-01 | Cobertura y presupuestos históricos | Recorte a período, tiempo respaldado, huecos, estados de confianza y límites de análisis | Adaptar a estados y muestras de ControlCore; no confundir cobertura con producción |
| R-UI-01 | Vista de informes y exportación | Catálogo, filtros, KPI, series, tablas, estados vacíos, exportación y accesibilidad | Adaptar a React/TypeScript y al vocabulario de ControlCore |
| R-FORMAT-01 | Formato de presentación de informes | Etiquetas, unidades, porcentajes, duraciones, tonos de estado y tablas | Reutilizar patrón; localización es-CO y unidades SI |
| R-OPREP-01 | Composición de informes operativos | Indicadores, tablas por turno/máquina, disponibilidad, paradas, comparación | Adaptar a las familias, estados y magnitudes de ControlCore |

La matriz completa, con rutas, commits, checksums, incompatibilidades demostradas y capacidades ausentes, se mantiene en `docs/02-arquitectura/matriz-reutilizacion-B40.md`.

### 4.3. Reglas de adaptación

1. **Copia con procedencia.** El código adaptado se incorpora al repositorio de ControlCore con un archivo de procedencia: origen, commit, ruta, SHA-256 y titularidad. No se usan submódulos, paquetes remotos ni `import` entre repositorios.
2. **Renombrado completo.** Módulos, clases, funciones exportadas, constantes, eventos, claves de configuración, esquemas y literales se renombran al espacio de ControlCore. El producto no conserva identificadores del origen.
3. **Desacoplamiento de dominio.** Se elimina el vocabulario del producto de origen. Las magnitudes, familias, estados, eventos y permisos se inyectan desde los contratos de ControlCore.
4. **Contratos propios.** Los validadores se adaptan a `controlcore.history/1`, `controlcore.report/1`, `controlcore.report.template/1` y `controlcore.report.export/1`. Ningún contrato del origen se conserva.
5. **Unidades y precisión.** Se usan unidades SI y cadenas decimales exactas; no se usan flotantes para valores de contrato. El redondeo es de presentación y se declara.
6. **Sin regresiones.** Antes de adaptar se añaden pruebas de caracterización; después se comparan resultados. Todo cambio de comportamiento debe ser intencional, documentado y aprobado.
7. **Sin duplicación de fuentes.** No se copian tablas, eventos, alarmas ni identidad ya existentes en B17/B18/B39. El código adaptado se conecta a las fuentes de ControlCore.
8. **Licencia y atribución.** El titular es makeAutomatic y no hay avisos de terceros en los módulos verificados. Cualquier activo de terceros requerirá revisión legal y atribución obligatoria.

### 4.4. Desarrollo nuevo y reimplementación justificada

Se reimplementa únicamente aquello cuya incompatibilidad con el patrimonio reutilizable esté demostrada. Lo que no existe se desarrolla nuevo y se declara. En ambos casos se cita la causa.

- Contratos, validadores, canonicalización y migraciones propias de ControlCore.
- Modelo temporal doble (tiempo de control/simulación y tiempo de pared) y dominio de reloj.
- Adquisición desacoplada, cola acotada y política de descarte con calidad declarada.
- Proyección de estados, eventos y alarmas de ControlCore; no se copia el modelo textil ni el energético.
- Fórmulas y condiciones de validez de los indicadores de ControlCore.
- Catálogo funcional de informes, plantillas y vocabulario en español.
- Integración con la estación espacial B39 y con escenarios B12/B21.
- Interfaz React/TypeScript y exportaciones con identidad ControlCore.

## 5. Separación de capas

```text
┌──────────────────────────────────────────────────────────────────────┐
│ 5. PRESENTACIÓN — UI React/TypeScript (B20/B39)                     │
│    Reportes e históricos: filtros, KPI, gráficas, tablas, exportar   │
└───────────────────────────▲──────────────────────────┬───────────────┘
                            │ REST (solo lectura)      │ descarga
┌───────────────────────────┴──────────────────────────▼───────────────┐
│ 4. API Y AUTORIZACIÓN — FastAPI (B20)                               │
│    /api/v1/reports/*, /api/v1/history/*, roles, límites, errores     │
└───────────────────────────▲──────────────────────────┬───────────────┘
                            │ consulta determinista    │ exportación
┌───────────────────────────┴──────────────────────────▼───────────────┐
│ 3. COMPOSICIÓN Y ESTADÍSTICA — B40                                  │
│    consultas, agregación, indicadores, informes, CSV, PDF            │
└───────────────────────────▲──────────────────────────┬───────────────┘
                            │ solo lectura             │ escritura por lote
┌───────────────────────────┴──────────────────────────▼───────────────┐
│ 2. PERSISTENCIA — PostgreSQL 18.7, propiedad de la API (B17/B18)    │
│    muestras, intervalos de estado, eventos, alarmas, informes        │
└───────────────────────────▲──────────────────────────┬───────────────┘
                            │ lote acotado             │ descarte explícito
┌───────────────────────────┴──────────────────────────▼───────────────┐
│ 1. ADQUISICIÓN — consumidor desacoplado del runtime (B13–B21)       │
│    muestreo periódico, eventos, sesiones, calidad                    │
└───────────────────────────▲──────────────────────────────────────────┘
                            │ solo lectura, sin bloquear
┌───────────────────────────┴──────────────────────────────────────────┐
│ 0. CONTROL Y SIMULACIÓN — núcleo C++20 (B6–B38)                     │
│    estados, magnitudes, protecciones, comandos, tiempo determinista  │
└──────────────────────────────────────────────────────────────────────┘
```

Reglas de frontera:

- El núcleo C++20 **no conoce** el módulo de reportes, PostgreSQL, la red ni la UI. No se modifica para B40.
- La adquisición **solo lee** el runtime; nunca escribe estados, comandos ni protecciones. Un fallo o lentitud de la base no altera el control.
- La API es propietaria de la persistencia y de la autorización. No implementa control ni cálculo físico nuevo.
- La composición y exportación **no escriben** en las fuentes; el archivo y la retención son operaciones explícitas, autorizadas y auditadas.
- La UI **no accede** a PostgreSQL ni al núcleo; consume la API y muestra estados y limitaciones.
- La estación espacial B39 aporta identidad y alcance; no es fuente de magnitudes ni de estados.

## 6. Visión de componentes

| Componente | Responsabilidad | Límite |
|---|---|---|
| B40-ACQ | Adquisición de muestras, estados, eventos y sesiones | Solo lectura; cola acotada; sin control |
| B40-STORE | Esquema, migraciones, escritura por lote, índices y proyecciones | PostgreSQL propiedad de la API |
| B40-QUERY | Consultas históricas filtradas, paginadas y acotadas | Solo lectura; sin fórmulas nuevas |
| B40-STAT | Agregación determinista, indicadores, cobertura y comparaciones | Aritmética y semántica de reporte |
| B40-REPORT | Catálogo, plantillas y composición del documento canónico | No contiene fórmulas eléctricas |
| B40-EXPORT | CSV/ZIP determinista y PDF corporativo | No agrega negocio |
| B40-ARCH | Archivo inmutable, retención y auditoría | Operaciones explícitas y autorizadas |
| B40-UI | Sección «Reportes e históricos» | Presenta y solicita; no calcula |
| B40-SPATIAL | Alcance por instalación, equipo y eje B39 | Referencias; no duplica geometría ni topología |

La separación de responsabilidades evita clases monolíticas: adquisición, consulta, estadística, composición, exportación y presentación son módulos distintos con contratos explícitos.

## 7. Contratos

B40 define cuatro contratos propios, especificados en `docs/02-arquitectura/contratos-reportes-B40.md`:

| Contrato | Objeto | Contenido |
|---|---|---|
| `controlcore.history/1` | Registro histórico y envolvente de consulta | Muestra, intervalo de estado, evento, sesión, cobertura y metadatos de tiempo |
| `controlcore.report/1` | Documento canónico de informe | Identidad, período, alcance, secciones, métricas, series, tablas, hallazgos, calidad, procedencia y limitaciones |
| `controlcore.report.template/1` | Catálogo y plantilla de informe | Familias permitidas, secciones, opciones, localización e identidad visual |
| `controlcore.report.export/1` | Manifiesto de exportación | Documento de origen, formato, archivos, SHA-256, tamaño y límites |

Convenciones comunes: UTF-8 NFC; períodos semiabiertos `[start, end)`; RFC 3339 con offset explícito; zona IANA obligatoria; decimales como cadenas exactas; identificadores estables; versión mayor obligatoria y rechazo de versiones desconocidas; sin valores `NaN`, `Infinity` ni ceros sustitutos.

Ningún contrato contiene código ejecutable, SQL, expresiones arbitrarias, rutas de sistema, credenciales ni datos personales.

## 8. Modelo temporal y de identidad

### 8.1. Tiempo de control, tiempo simulado y tiempo de pared

Cada registro histórico conserva:

| Campo | Regla |
|---|---|
| `time_ns` | Tiempo del reloj de control/simulación, entero, monótono dentro de la sesión |
| `wall_time` | RFC 3339 con offset; instante de registro en el mundo real |
| `clock_domain` | `real`, `simulated`, `accelerated`, `paused` |
| `time_scale` | Escala respecto del tiempo real; `1` en tiempo real |
| `session_id` | Identidad de la sesión de operación o simulación |
| `sequence` | Secuencia dentro de la sesión para ordenar y detectar pérdidas |

Reglas:

- Los informes agrupan por el dominio declarado; **no mezclan** datos reales y simulados en una misma serie sin declararlo.
- Un cambio de dominio, escala o sesión crea un límite explícito; no se interpola a través de él.
- `wall_time` es metadato de registro. La identidad semántica y el `content_hash` del informe no dependen del instante de generación.
- La simulación acelerada puede producir muchos registros por segundo real; la adquisición aplica la misma política de cola y descarte.

### 8.2. Zonas horarias, DST y períodos

- La zona horaria IANA es obligatoria en toda consulta e informe; no se presume UTC ni la zona del navegador.
- El período es semiabierto `[start, end)`; `end <= start` es inválido.
- En un cambio de horario ambiguo, `dst_fold` debe declararse (`earlier` o `later`); sin declaración se rechaza.
- La granularidad admite `none`, `hour`, `day`, `week`, `month`, `year` o `custom:<segundos>`; un cubo incompleto se marca `parcial`.
- No existe un período «todo el histórico» implícito para informes grandes; el rango se acota y se declara.

### 8.3. Identidad estable

| Identidad | Origen | Regla |
|---|---|---|
| `installation_id` | Configuración / instalación | Estable; agrupa equipos y ejes |
| `asset_id` | Catálogo B7/B22 y escena B39 | Referencia al equipo; no se recrea |
| `axis_id` | Multieje B37 / escena B39 | Referencia al eje; opcional |
| `session_id` | Adquisición | Identifica una sesión de operación o simulación |
| `source_id` | Núcleo, familia, banco o escenario | Origen declarado del dato |

Los identificadores espaciales de B39 se usan como referencia. B40 no duplica geometría, símbolos, puertos ni topología funcional. Si un equipo no tiene identidad estable, el informe lo declara como `sin_identidad` y no lo agrega silenciosamente.

### 8.4. Discontinuidades y cobertura

- Una discontinuidad (reinicio, pausa, cambio de sesión, pérdida de comunicación, descarte de cola) se registra como hueco con causa conocida o `desconocida`.
- La cobertura se calcula sobre el tiempo esperado del período y el alcance, no sobre el número de filas devueltas.
- Un intervalo sin datos no se interpreta como estado detenido, apagado, disponible ni normal.
- Las transiciones dentro de un hueco no se infieren; el conteo afectado se marca `parcial` o `no_disponible`.

## 9. Adquisición histórica

### 9.1. Fuente y cadencia

La adquisición consume, en solo lectura:

- `RuntimeService.state()` y `family_state()` para magnitudes, estados y frescura.
- `RuntimeService.events()` y `alarms()` para eventos y alarmas de B18.
- Metadatos de sesión, familia, variante, configuración y escenario.

La cadencia de muestreo es configurable por instalación y magnitud; el valor propuesto por defecto es **1 Hz** para magnitudes continuas y **bajo demanda** para eventos y transiciones. La cadencia debe ser compatible con el presupuesto de almacenamiento y no se confunde con el período de control de 1 ms.

### 9.2. Desacoplamiento y no bloqueo

- La adquisición corre en un hilo o proceso separado del lazo determinista.
- El runtime publica una instantánea; la adquisición la copia a una **cola acotada** (propuesta: 10.000 registros).
- La escritura se hace por lotes (propuesta: 500–2.000 filas o 250 ms).
- Si la cola se llena o la base no responde, se **descarta** el registro, se incrementa `dropped_samples` y se registra un hueco con calidad `degradada`. Nunca se bloquea el control, nunca se espera indefinidamente y nunca se inventa el valor faltante.
- La degradación es visible en la API, la UI y el informe.

### 9.3. Estados y calidad

| Campo | Valores | Regla |
|---|---|---|
| `sample_status` | `valid`, `stale`, `invalid`, `absent` | Se conserva la frescura del runtime; `absent` no es cero |
| `quality` | `valida`, `parcial`, `no_valida`, `no_calculable` | Calidad declarada del dato o del agregado |
| `data_mode` | `fisico`, `simulado`, `desconocido` | Procedencia; no se infiere |
| `coverage` | decimal `0..1` o `null` | `null` significa desconocida; nunca 1 por defecto |

### 9.4. Sesiones y origen

Cada sesión registra instalación, dominio de reloj, escala, semilla (si aplica), configuración, familia/variante, escenario y origen (`real`, `simulado`, `banco`, `importado`). Un informe de simulación declara semilla y escenario; un informe físico declara que no ha sido validado físicamente cuando corresponda.

## 10. Persistencia PostgreSQL

### 10.1. Esquema propuesto

Migraciones **aditivas**; no se alteran `config_version`, `config_audit`, `event_log`, `alarm_state` ni las tablas espaciales de B39.

| Tabla | Contenido | Notas |
|---|---|---|
| `history_session` | Sesión, dominio, escala, semilla, configuración, origen | Una fila por sesión |
| `history_sample` | Muestra de magnitud por equipo/eje | Append-only; valor como texto decimal |
| `history_state_interval` | Intervalo de estado por equipo/eje | Generado desde transiciones; recortable |
| `history_event_projection` | Proyección de eventos B18 con alcance e identidad | Referencia a `event_log`; no sustituye su fuente |
| `history_gap` | Huecos y descartes por período/alcance | Cobertura calculada desde intervalos y huecos; no se almacena un duplicado |
| `history_aggregate` | Agregados materializados por período y método | Opcional; se evalúa en B40.2 si la medición lo justifica |
| `report_document` | Documento canónico, revisión, hash y procedencia | Inmutable |
| `report_export` | Artefacto, formato, SHA-256, tamaño y actor | Inmutable |
| `history_retention_policy` | Política por categoría | Explícita |
| `history_archive` | Archivo verificado antes de retirar | Append-only |

Las alarmas y eventos operativos se leen de `event_log` y `alarm_state`; `history_event_projection` solo añade alcance, equipo y sesión cuando la fuente no los contiene. No se duplica la lógica de alarmas de B18.

### 10.2. Índices

Propuesta inicial, sujeta a medición en B40.1:

- `history_sample (installation_id, asset_id, magnitude, time_ns)`.
- `history_sample (session_id, time_ns)`.
- `history_sample` con índice BRIN por `time_ns` para rangos amplios.
- `history_state_interval (installation_id, asset_id, start_ns)`.
- `history_event_projection (installation_id, asset_id, time_ns)`.
- `report_document (installation_id, period_start, period_end)`.
- `report_export (report_id, revision, format)`.

No se crean índices sin una consulta representativa que los justifique. La medición se registra en B40.1/B40.6.

### 10.3. Agregaciones y proyecciones

Los agregados se calculan primero en consulta. Solo si la medición demuestra que no se cumplen los presupuestos se evalúa una proyección materializada `history_aggregate`, con fórmula versionada, refresco determinista y reconciliación con las muestras. La proyección no sustituye la población original ni oculta la cobertura.

### 10.4. Retención y archivado

Política propuesta, pendiente de aprobación en B40.1:

| Categoría | Retención propuesta | Regla |
|---|---|---|
| Muestras crudas | 90 días | Después, solo agregados y evidencia archivada |
| Agregados | 2 años | Recalculables desde la población conservada o archivada |
| Eventos y alarmas | 1 año | Coherente con B18 |
| Informes emitidos | 5 años o política del cliente | Inmutables; no se sobrescriben |
| Artefactos exportados | Según informe | SHA-256 y manifiesto conservados |

Reglas:

- El archivado exige verificación de integridad y almacenamiento independiente; si falta, la retención se bloquea y **no se borra nada**.
- La retención es explícita, por categoría, con interruptor global y auditoría.
- No se elimina silenciosamente. Un borrado requiere autorización, motivo, evidencia y registro.
- El particionado por rango temporal se evalúa cuando el volumen lo justifique; se reutiliza el patrón de rangos sin huecos y retiro verificado.

### 10.5. Límites de almacenamiento

- Se declara cuota por instalación y categoría.
- Al alcanzar el umbral de aviso, la API informa degradación; al alcanzar el límite, se rechazan nuevas escrituras de la categoría no crítica y se conserva el control.
- Una escritura rechazada se registra como hueco, no como dato válido.
- El presupuesto de almacenamiento se mide y se revisa en B40.6.

## 11. Motor determinista de consultas y estadísticas

### 11.1. Consultas y filtros

Filtros admitidos: instalación, equipo, eje, familia, variante, magnitud, período, turno, escenario, dominio de reloj, origen de datos, estado y calidad. El alcance por elemento espacial B39 se resuelve mediante referencias, no mediante geometría.

Paginación **keyset** sobre `(time_ns, id)` o `(support_start, report_id)`, nunca `offset` sobre poblaciones grandes. La respuesta declara `truncated`, `cursor`, `total_known` y `coverage`; no trunca en silencio.

### 11.2. Agregación y fórmulas

- Valores decimales exactos; sin flotantes en contrato.
- Métodos admitidos: `sum`, `mean`, `max`, `min`, `count`, `weighted_mean`, `last`, `difference`.
- La suma solo se aplica a magnitudes aditivas (energía, conteos) con soportes compatibles.
- La potencia no se suma en el tiempo: se promedia, se integra o se toma máximo/mínimo según el indicador.
- Ratios y rendimientos usan media ponderada por soporte o muestra; no media simple de ratios.
- Un cubo sin cobertura suficiente se marca `parcial` o `no_disponible`; no se interpola ni se completa con ceros.
- La fórmula, el método, la unidad, el denominador y la cobertura forman parte del contrato del indicador.

### 11.3. Indicadores operativos

Definiciones obligatorias; los valores solo se publican si se cumplen las condiciones de validez.

| Indicador | Fórmula | Unidad | Condición de validez |
|---|---|---|---|
| Tiempo observado | Unión de intervalos con estado válido, recortada a `[start, end)` | s | Cobertura de estado conocida |
| Tiempo en marcha | Suma de intervalos en estado `RUNNING` | s | Intervalos válidos; huecos declarados |
| Tiempo detenido | Suma de intervalos en `STOPPING`, `FAULT` o `RECOVERY` | s | Intervalos válidos; no incluye `DISABLED` |
| Fuera de servicio | Suma de intervalos en `DISABLED`, `BOOT` o `SELF_TEST` | s | Intervalos válidos |
| Disponibilidad operativa | `tiempo_en_marcha / (tiempo_en_marcha + tiempo_detenido)` | % | Cobertura completa o `parcial` declarada; denominador > 0 |
| Arranques | Transiciones válidas `READY → RUNNING` | count | Sin inferir transiciones dentro de huecos |
| Paradas | Transiciones válidas `RUNNING → STOPPING/FAULT` | count | Sin inferir transiciones dentro de huecos |
| Ciclos | Conteo de eventos de ciclo o contador expuesto por el equipo | count | Solo si la fuente existe; nunca inferido |
| MTBF | `tiempo_en_marcha / fallas_resueltas` | h | Fallas y resoluciones con cobertura completa |
| MTTR | `suma_de_duraciones_de_reparación / reparaciones` | h | Reparaciones con inicio y fin verificables |

Si una condición no se cumple, el indicador se publica como `no_disponible` o `parcial` con la razón. No se completa con cero ni con un valor estimado no declarado.

### 11.4. Magnitudes eléctricas, mecánicas y térmicas

| Familia | Estadísticos | Regla |
|---|---|---|
| Tensión de bus, corriente, velocidad, par, temperatura | `count`, `min`, `max`, `mean`, `p50`, `p95` | Solo muestras `valid`; las demás se cuentan y excluyen |
| Potencia instantánea | `P = V · I` cuando la topología y las magnitudes son compatibles | Solo si ambas magnitudes son válidas y contemporáneas; si no, `no_disponible` |
| Energía | `Σ P_k · Δt_k` sobre intervalos válidos | Sin extrapolación; cobertura declarada; la unidad y la fórmula se publican |
| Exposición térmica | Tiempo por encima de un umbral **aprobado** | Sin umbral aprobado solo se publican mínimo, máximo y media descriptivos |

Las familias AC requieren magnitudes por fase y un método declarado; si no están disponibles, no se publica potencia ni energía trifásica. No se inventan factores de potencia, rendimientos ni pérdidas.

### 11.5. Alarmas, fallas y protecciones

- Se cuentan activaciones, reconocimientos, resoluciones, duración activa y tiempo hasta reconocimiento.
- Se conserva el código, severidad, origen, estado y correlación de B18.
- No se infiere causa, diagnóstico ni responsabilidad.
- Una alarma reconocida no se presenta como resuelta; una protección no se presenta como falla física confirmada.
- La recuperación se describe con las transiciones y eventos registrados, sin atribuir causalidad no demostrada.

### 11.6. Comparaciones

- Períodos de referencia y evaluación explícitos, semiabiertos y con la misma zona.
- Mismo alcance, magnitud, método y soporte; de lo contrario `no_disponible`.
- Se publica diferencia absoluta y, si procede, relativa; el porcentaje exige denominador no nulo.
- Nunca se etiqueta como ahorro, mejora, causalidad ni cumplimiento sin un criterio aprobado.
- La comparación de escenarios exige la misma versión de modelo, configuración y semilla, o declara la diferencia.

## 12. API y permisos

### 12.1. Rutas propuestas

| Método y ruta | Función | Límite |
|---|---|---|
| `GET /api/v1/reports/catalog` | Catálogo de informes y disponibilidad | Estático |
| `GET /api/v1/reports/templates` | Plantillas integradas | Estático |
| `POST /api/v1/reports/preview` | Componer un informe sin escribir | Solo lectura; período y tamaño acotados |
| `POST /api/v1/reports/export` | Exportar CSV/ZIP/PDF | `format=csv`, `format=zip` o `format=pdf`; límites |
| `GET /api/v1/history/samples` | Muestras paginadas | Keyset; límite de filas |
| `GET /api/v1/history/states` | Intervalos de estado paginados | Keyset; límite |
| `GET /api/v1/history/events` | Eventos y alarmas proyectados | Keyset; límite |
| `GET /api/v1/history/coverage` | Cobertura y huecos | Solo lectura |
| `GET /api/v1/reports/archive` | Índice de informes archivados | Paginado |
| `GET /api/v1/reports/archive/{report_id}` | Revisiones de un informe | Solo lectura |
| `GET /api/v1/reports/archive/{report_id}/revisions/{revision}` | Documento archivado | Solo lectura |
| `POST /api/v1/reports/archive` | Archivar un informe | Autorizado y auditado |

Las consultas y exportaciones no escriben en las fuentes. El archivado es una operación explícita, con actor, motivo y auditoría.

### 12.2. Roles propuestos

| Acción | Operador | Técnico | Administrador |
|---|:-:|:-:|:-:|
| Ver catálogo, su turno y sus equipos | ✓ | ✓ | ✓ |
| Consultar históricos de la instalación | ✓ | ✓ | ✓ |
| Comparar equipos, períodos y escenarios | — | ✓ | ✓ |
| Exportar CSV/PDF | ✓ con marca de datos | ✓ | ✓ |
| Crear/editar plantillas locales | — | ✓ | ✓ |
| Archivar informes | — | — | ✓ |
| Configurar retención y borrado autorizado | — | — | ✓ |
| Auditar accesos y exportaciones | — | — | ✓ |

Los permisos se aplican en la API; la UI solo oculta acciones no permitidas. Ningún rol puede anular protecciones, comandos ni estados desde el módulo de reportes.

### 12.3. Límites y errores

- Límite de cuerpo y frecuencia: se reutiliza el middleware de B20.
- Período máximo: 366 días para informes agregados; 31 días para muestras crudas por consulta.
- Filas por página: máximo 5.000; series por informe: máximo 10; puntos por serie: máximo 5.000.
- Exportación síncrona: 100.000 filas o 50 MB; por encima, `413` con instrucción de operación asíncrona.
- PDF síncrono: 100 páginas, 25 MB o 30 s; por encima, `413`.
- Timeout de consulta: 60 s con cancelación explícita.
- Errores con la envolvente existente; sin SQL, rutas, credenciales ni trazas.

## 13. Integración con la estación espacial B39

- B40 usa `spatial_id`, `asset_id`, `axis_id` y referencias de topología de B39 como alcance de consulta.
- La escena y el catálogo B39 no se duplican ni se modifican desde reportes.
- Un informe puede incluir el contexto de instalación, equipo y eje, pero no geometría ni coordenadas en el contrato de datos.
- La selección de equipos en la estación puede emitir una solicitud de consulta al host de la UI; la solicitud pasa por la API y los permisos existentes.
- Los datos simulados de un escenario B12/B21 se identifican con escenario, semilla, dominio de reloj y `data_mode=simulado`.
- La estación no accede a PostgreSQL ni al motor de reportes; no se crea una vía de datos alternativa.

## 14. Experiencia operativa

Sección principal **«Reportes e históricos»**, accesible como pestaña según los permisos existentes.

### 14.1. Estructura

1. **Barra de filtros** sencilla: instalación, equipo/familia, período (turno actual, turno anterior, hoy, semana, mes, personalizado), turno, escenario y origen de datos. Los filtros avanzados se pliegan.
2. **Resumen** con indicadores comprensibles, estado de cobertura y avisos de datos simulados, obsoletos o incompletos.
3. **Gráficas interactivas** con series temporales, comparaciones y leyendas claras; sin jerga técnica.
4. **Tablas** paginadas con equipos, magnitudes, estados y calidad.
5. **Acciones** de exportación CSV/PDF y, si el rol lo permite, archivo.
6. **Estados vacíos, de carga, de error y de ausencia de datos** con mensajes operativos.

### 14.2. Recorridos

- **Operario:** al abrir, ve su turno y sus equipos; puede responder «qué ocurrió durante mi turno» sin conocimientos de programación.
- **Supervisor:** consolida equipos e instalaciones, compara períodos y exporta informes.
- **Mantenimiento:** consulta horas de marcha, arranques, paradas, exposición térmica y alarmas; no recibe diagnósticos inventados.
- **Ingeniería:** compara escenarios y períodos con las mismas condiciones declaradas.

### 14.3. Reglas de presentación

- Interfaz en español, profesional, consistente con ControlCore y accesible (WCAG 2.2 AA): teclado, foco visible, contraste, estado no solo por color, movimiento reducido.
- No se exponen JSON, hashes, trazas, nombres de clases, identificadores internos, rutas ni mensajes de desarrollo.
- Los identificadores técnicos se sustituyen por nombres operativos del catálogo.
- Un valor ausente se muestra como «Sin dato», nunca como `0`, `—` ambiguo o valor estimado.
- Los datos simulados llevan aviso visible y no se presentan como mediciones físicas.
- Las gráficas y tablas de la UI y las exportaciones parten del mismo documento canónico.

## 15. Exportaciones CSV

- **Compatibilidad:** UTF-8 con BOM, coma como separador, punto decimal, fin de línea CRLF; legible en Excel y LibreOffice sin configuración.
- **Contenido:** instalación, equipo, eje, familia, magnitud, unidad, inicio y fin locales, zona horaria, valor, estado, calidad, modo de datos, origen, escenario/sesión y limitación.
- **Datos filtrados y agregados:** se exporta exactamente el conjunto consultado; el encabezado declara filtros, período, zona y granularidad.
- **Determinismo:** orden estable, columnas fijas, sin marcas de tiempo volátiles en el contenido; el manifiesto conserva SHA-256.
- **Inyección de fórmulas:** toda celda de texto que comience por `=`, `+`, `-`, `@`, tabulador o retorno se escapa con apóstrofo; un número negativo válido se conserva como número. No se ejecutan fórmulas.
- **Volumen:** streaming por lotes con memoria acotada; ZIP con manifiesto para múltiples secciones; límites declarados y `413` por encima.
- **Coherencia:** los totales del CSV reconcilian con la UI y el PDF; las diferencias por redondeo se declaran.

## 16. Exportaciones PDF

- **Identidad visual:** ControlCore y makeAutomatic; portada, encabezado, pie, paginación, fecha de emisión e identificación de instalación, equipos, período y zona horaria.
- **Contenido:** resumen ejecutivo, indicadores, gráficas deterministas, tablas, cobertura, calidad, procedencia y limitaciones; conclusiones sustentadas exclusivamente en los datos del documento.
- **Formato:** A4, fuentes incrustadas, texto seleccionable, márgenes de impresión y entrega a clientes; sin recursos externos, JavaScript ni enlaces no aprobados.
- **Determinismo:** el PDF se genera desde el documento canónico; el `content_hash` del informe no depende del PDF. El hash del PDF es adicional y se registra en el manifiesto.
- **Reutilización:** se evalúa y adapta el generador basado en ReportLab del patrimonio propio. La versión definitiva de la dependencia se aprueba en B40.4; B40.0 no la incorpora.
- **Límites:** 100 páginas, 25 MB o 30 s síncronos; por encima, `413` u operación asíncrona explícita.
- **Accesibilidad:** si el motor no permite PDF etiquetado, se declara la limitación; PDF/UA queda fuera de alcance hasta decisión expresa.

## 17. Presupuestos de rendimiento y almacenamiento

Equipo de referencia: 4 núcleos a 2,5 GHz, 8 GB RAM, PostgreSQL 18.7 local, Chromium actual. Los valores son **objetivos**, no resultados de B40.0. Se medirán en B40.1–B40.6.

| Operación | Presupuesto objetivo |
|---|---|
| Adquisición de 10 equipos a 1 Hz | Sin bloqueo del control; lote p95 ≤ 250 ms |
| Escritura por lote | 500–2.000 filas o 250 ms; descarte visible |
| Vista previa de informe | p95 ≤ 2 s para ≤ 90 días, ≤ 10 series y ≤ 20.000 puntos |
| Página histórica | p95 ≤ 500 ms para 500 filas indexadas |
| Serie agregada | p95 ≤ 1 s para 5.000 puntos |
| CSV síncrono | ≤ 100.000 filas, ≤ 50 MB, memoria constante |
| PDF síncrono | ≤ 100 páginas, ≤ 25 MB, ≤ 30 s |
| Concurrencia | ≤ 4 generaciones simultáneas por instalación |
| Timeout de consulta | 60 s con cancelación |
| Retención | 90 días crudo, 2 años agregado, 1 año eventos; archivo verificado |
| Almacenamiento de referencia | 10 equipos × 1 Hz × 90 días ≈ 77,8 M muestras; 12–16 GB estimados |

Si un presupuesto no se cumple, la etapa correspondiente registra la desviación, la causa y la mitigación. No se ajusta el presupuesto retroactivamente sin aprobación.

## 18. Requisitos derivados y trazabilidad

Estos requisitos son **derivados de B40.0** y no modifican la línea base B2. Su incorporación formal requiere autorización; se registran para trazabilidad y verificación.

| ID | Requisito | Traza | Etapa |
|---|---|---|---|
| REQ-B40-001 | Separar adquisición, persistencia, composición y presentación del control. | SR-001; ADR-001/006 | Todas |
| REQ-B40-002 | No bloquear ni alterar el ciclo determinista por adquisición o reportes. | RNF-001; B13 | B40.1 |
| REQ-B40-003 | Aplicar cola acotada, descarte explícito y degradación visible. | RNF-001/RNF-004 | B40.1 |
| REQ-B40-004 | Identificar instalación, equipo, eje, sesión y origen de forma estable. | B7; B22; B39 | B40.1 |
| REQ-B40-005 | Distinguir tiempo de control/simulación, tiempo de pared, dominio y escala. | B6; B12/B21 | B40.1 |
| REQ-B40-006 | Usar períodos semiabiertos, zona IANA y `dst_fold` explícito. | RNF-002 | B40.1/B40.2 |
| REQ-B40-007 | Distinguir datos físicos, simulados y desconocidos. | B12; B21 | B40.1/B40.2 |
| REQ-B40-008 | Conservar `valid`, `stale`, `invalid` y `absent` sin valores ficticios. | B18/B20 | B40.1/B40.3 |
| REQ-B40-009 | Persistir históricos en PostgreSQL con migraciones aditivas e índices justificados. | B17/B18 | B40.1 |
| REQ-B40-010 | Aplicar retención, archivo verificado y borrado autorizado sin pérdida silenciosa. | B18; RNF-003 | B40.1 |
| REQ-B40-011 | Ejecutar consultas deterministas, paginadas y acotadas. | RNF-001/RNF-002 | B40.2 |
| REQ-B40-012 | Publicar fórmula, unidad, denominador, cobertura y validez de cada indicador. | B40 | B40.2 |
| REQ-B40-013 | Informar disponibilidad, marcha, paradas, arranques y ciclos cuando existan datos. | RF-001–RF-005 | B40.2/B40.3 |
| REQ-B40-014 | Informar magnitudes eléctricas, mecánicas y térmicas disponibles. | RF-009–RF-013 | B40.2/B40.3 |
| REQ-B40-015 | Informar alarmas, fallas, protecciones y recuperación sin causalidad inventada. | RF-015–RF-022 | B40.2/B40.3 |
| REQ-B40-016 | Informar potencia y energía solo con datos y método suficientes. | B8; B40 | B40.2 |
| REQ-B40-017 | Informar comportamiento histórico y mantenimiento sin diagnóstico predictivo inventado. | B18; B40 | B40.2/B40.3 |
| REQ-B40-018 | Informar simulación y escenarios reproducibles con semilla y versión. | B12; B21 | B40.5 |
| REQ-B40-019 | Informar equipos, ejes, estaciones e instalaciones completas. | B37; B39 | B40.2/B40.3 |
| REQ-B40-020 | Filtrar por período, turno, equipo, familia, instalación, escenario y origen. | B40 | B40.2/B40.3 |
| REQ-B40-021 | Ofrecer informes diarios, semanales, mensuales, por turno y personalizados. | B40 | B40.3 |
| REQ-B40-022 | Ofrecer comparaciones temporales con mismas condiciones declaradas. | B40 | B40.2 |
| REQ-B40-023 | Presentar gráficas, tablas, indicadores y resúmenes operativos. | B40 | B40.3 |
| REQ-B40-024 | Ofrecer una sección «Reportes e históricos» accesible por rol. | B20; B40 | B40.3 |
| REQ-B40-025 | Permitir al operario consultar su turno sin conocimientos de programación. | B20; B40 | B40.3 |
| REQ-B40-026 | Permitir al supervisor consolidar equipos e instalaciones. | B20; B40 | B40.3 |
| REQ-B40-027 | No exponer JSON, hashes, trazas, clases ni identificadores internos. | B39; B40 | B40.3 |
| REQ-B40-028 | Cumplir accesibilidad WCAG 2.2 AA en la sección de reportes. | RNF-001; B40 | B40.3 |
| REQ-B40-029 | Exportar CSV compatible con Excel/LibreOffice con unidades y calidad. | B40 | B40.4 |
| REQ-B40-030 | Prevenir inyección de fórmulas y manejar volúmenes por streaming. | B40 | B40.4 |
| REQ-B40-031 | Exportar PDF con identidad, período, paginación, indicadores y tablas. | B40 | B40.4 |
| REQ-B40-032 | Generar conclusiones PDF deterministas sustentadas en los datos. | B40 | B40.4 |
| REQ-B40-033 | Garantizar coherencia entre UI, CSV y PDF. | B40 | B40.4/B40.6 |
| REQ-B40-034 | Aplicar contratos versionados, permisos y errores seguros en la API. | RNF-002; B20 | B40.2/B40.3 |
| REQ-B40-035 | Aplicar límites de período, filas, exportación, memoria y timeout. | RNF-001 | B40.1–B40.6 |
| REQ-B40-036 | Integrar el alcance espacial B39 sin duplicar geometría ni topología. | B39 | B40.5 |
| REQ-B40-037 | Mantener autonomía tecnológica y reutilización efectiva sin dependencias entre productos. | B39; B40 | Todas |
| REQ-B40-038 | No declarar seguridad, PL/SIL ni aptitud industrial por el módulo de reportes. | SR-014; B5 | Todas |
| REQ-B40-039 | No duplicar eventos, alarmas, configuración, identidad ni catálogo existentes. | B17/B18/B39 | Todas |
| REQ-B40-040 | Verificar adquisición, consultas, informes y exportaciones con evidencia reproducible. | RNF-005 | B40.6 |

## 19. Criterios de aceptación por etapa

### B40.0 — Arquitectura, requisitos y catálogo

Verificación documental realizada el 2026-12-06:

- [x] Arquitectura con separación de adquisición, persistencia, composición, presentación y control.
- [x] Cuatro contratos propios definidos con convenciones, validación, canonicalización y versionado.
- [x] Estrategia de reutilización efectiva, inventario R-* y reglas de adaptación.
- [x] Matriz de reutilización con procedencia, commits, checksums, incompatibilidades y ausencias.
- [x] Catálogo funcional de informes con propósito, filtros, indicadores, fórmulas, validez y estados.
- [x] Modelo temporal, identidad, cobertura, calidad y datos simulados.
- [x] Persistencia, índices, agregaciones, retención, archivo y límites.
- [x] API, permisos, límites, errores y paginación.
- [x] Experiencia operativa, accesibilidad y reglas de presentación.
- [x] Exportaciones CSV y PDF con coherencia y prevención de inyección.
- [x] Presupuestos cuantificables de rendimiento y almacenamiento.
- [x] Matriz de 40 requisitos derivados con trazabilidad.
- [x] Plan maestro v0.40 con B40.0–B40.6, preservando B1–B39 y sus aceptaciones.
- [x] Sin código funcional, sin actividades físicas y sin autorización de B40.1.
- [x] Aislamiento entre repositorios y procedencia solo interna.

### B40.1 — Adquisición y persistencia histórica

- Esquema PostgreSQL aditivo, migraciones y adaptadores de la API.
- Adquisición desacoplada con cola acotada; prueba de que el control no se bloquea.
- Descarte explícito, huecos y calidad visibles.
- Identidad, sesión, dominio de reloj y escala persistidos.
- Índices justificados con consultas representativas.
- Retención, archivo verificado y borrado autorizado.
- Pruebas de reinicio, indisponibilidad de PostgreSQL y recuperación.
- Sin cambios en el núcleo C++20 ni en contratos existentes.

### B40.2 — Consultas, estadísticas e indicadores

- Contratos `controlcore.history/1` y `controlcore.report/1` implementados y validados.
- Consultas keyset, filtros, cobertura y calidad verificados.
- Indicadores con fórmula, unidad, denominador y condiciones de validez.
- Agregación determinista con decimales exactos.
- Comparaciones sin causalidad ni ahorro inventados.
- Límites de período, filas, timeout y concurrencia.
- Pruebas de datos ausentes, obsoletos, inválidos y huecos.
- Sin duplicar eventos, alarmas ni configuración.

### B40.3 — Interfaz operativa

- Pestaña «Reportes e históricos» con permisos por rol.
- Recorrido de operario por turno y de supervisor consolidado.
- Filtros, KPI, gráficas, tablas, estados vacíos y mensajes operativos.
- Sin JSON, hashes, trazas, clases ni identificadores internos.
- Accesibilidad WCAG 2.2 AA verificada.
- Coherencia con el documento canónico.
- Pruebas de componente y de extremo a extremo.

### B40.4 — Exportaciones CSV/PDF

- CSV UTF-8 con BOM, coma, punto decimal y compatibilidad Excel/LibreOffice.
- Escape de fórmulas probado con celdas peligrosas y números negativos.
- Exportación de datos filtrados y agregados; streaming y límites.
- PDF con identidad, portada, cabecera/pie, paginación, indicadores, gráficas y tablas.
- Conclusiones deterministas sustentadas en los datos.
- Coherencia UI/CSV/PDF reconciliada.
- Dependencia PDF aprobada y registrada.

### B40.5 — Integración espacial y escenarios

- Alcance por instalación, equipo y eje B39 sin duplicar geometría ni topología.
- Consulta desde la estación sin vía de datos alternativa.
- Escenarios con semilla, versión y dominio de reloj.
- Comparación de escenarios con condiciones declaradas.
- Datos simulados identificados y no presentados como físicos.
- Pruebas de selección espacial y de escenario.

### B40.6 — Validación integral

- Matriz completa REQ-B40-001–040 con evidencia.
- Presupuestos de adquisición, consulta, exportación, PDF y almacenamiento medidos.
- Regresión de API, UI, PostgreSQL y Playwright.
- Pruebas de indisponibilidad, reinicio, huecos, datos inválidos y límites.
- Revisión de seguridad: permisos, inyección de fórmulas, PDF sin recursos externos y ausencia de datos internos.
- Confirmación de que no se declara seguridad, PL/SIL ni aptitud industrial.
- Aceptación formal del responsable del proyecto.

## 20. Dependencias, riesgos y pendientes

### 20.1. Dependencias

- B3/B4: arquitectura, interfaces y diseño técnico.
- B6–B12: simulación, familias, sensores, periféricos y escenarios.
- B13–B21: control, protecciones, estados, configuración, diagnóstico, comunicaciones y API/UI.
- B17/B18/B20: PostgreSQL, auditoría, eventos, alarmas y autenticación.
- B22: catálogo operativo de equipos y variantes.
- B39: identidad espacial, catálogo y topología funcional.
- B40.0 para B40.1; B40.1 para B40.2; B40.2 para B40.3; B40.2/B40.3 para B40.4; B40.3/B40.4/B39 para B40.5; todas para B40.6.

### 20.2. Riesgos

| Riesgo | Impacto | Mitigación |
|---|---|---|
| La adquisición bloquea o altera el control | Alto | Hilo separado, cola acotada, descarte explícito y prueba de no bloqueo |
| Pérdida silenciosa de datos | Alto | Huecos, contadores de descarte, calidad y alertas |
| Confundir tiempo real con simulado | Alto | Dominio de reloj, sesión, escala y avisos |
| Zona horaria o DST mal resueltos | Medio | IANA obligatoria, `dst_fold` explícito y pruebas |
| Imputar ceros o normalidad | Alto | Estados, cobertura y `no_disponible` |
| Deriva por punto flotante | Medio | Decimales como cadenas; redondeo solo de presentación |
| Borrado o retención destructiva | Alto | Archivo verificado, autorización y auditoría |
| Consultas o exportaciones agotan la base | Medio | Keyset, límites, timeout, streaming y proyecciones medidas |
| Inyección de fórmulas en CSV | Alto | Escape probado y lista blanca de tipos |
| PDF no determinista o con recursos externos | Medio | Modo invariante, recursos locales y hash adicional |
| Se exponen detalles internos en la UI | Medio | Revisión de vocabulario y pruebas de contenido |
| Reutilización incompleta o copia no adaptada | Alto | Matriz, renombrado completo y pruebas de caracterización |
| Falsa sensación de seguridad o diagnóstico | Alto | Avisos, limitaciones y separación de validación física |

### 20.3. Decisiones abiertas no bloqueantes

- Versión definitiva de la dependencia PDF (ReportLab) y su registro en B40.4.
- Cadencia de muestreo por familia y magnitud (propuesta: 1 Hz).
- Fórmulas de potencia y energía AC por fase, sujetas a aprobación de dominio.
- Política exacta de retención y cuota por instalación.
- Almacenamiento independiente y cifrado para archivo.
- Generación programada de informes (operación explícita frente a planificador externo).
- Comparación multiinstalación y su autorización.
- PDF/UA y etiquetado, fuera de alcance hasta decisión expresa.
- Exportación XLSX, fuera de alcance de B40.0; solo CSV y PDF.

## 21. Referencias

- `docs/07-roadmap/plan-maestro.md` v0.40.
- `docs/02-arquitectura/arquitectura-general.md`.
- `docs/02-arquitectura/arquitectura-software.md`.
- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md`.
- `docs/02-arquitectura/contratos-espaciales-B39.md`.
- `docs/02-arquitectura/contratos-reportes-B40.md`.
- `docs/02-arquitectura/matriz-reutilizacion-B40.md`.
- `docs/04-modulos/reportes-B40.md`.
- `docs/06-decisiones/decision-B40-001-modulo-reportes.md`.
- `docs/04-modulos/diagnostico-B18.md`.
- `docs/04-modulos/configuracion-B17.md`.
- `docs/04-modulos/aplicacion-B20.md`.
- `docs/05-validacion/estrategia-pruebas.md`.

## 22. Historial

- **1.0 — 2026-12-06 — B40.0:** arquitectura del módulo de reportes e históricos; separación de capas; estrategia de reutilización efectiva; contratos, modelo temporal, identidad, adquisición, persistencia, consultas, indicadores, API, UI, CSV/PDF, presupuestos, 40 requisitos derivados y criterios por etapa. Documento sin código funcional ni actividades físicas.
- **1.1 — 2026-12-06 — B40.6:** B40.1–B40.6 implementados y validados; Fase VIII cerrada técnicamente; evidencia en `validacion-B40.1.md` a `validacion-B40.6.md` y `matriz-cumplimiento-B40.md`.

## Ampliación B47.7 — evidencia espacial 2D

B47.7 añade la familia `R-ESP-01` (`spatial_evidence`) sin alterar las 16
familias ni los 25 tipos existentes. La familia es aditiva y no se lista en el
catálogo operativo general; se genera por el endpoint espacial dedicado. Reutiliza el sobre canónico
`controlcore.report/1`, la identidad, el hash, la validación y las
exportaciones CSV/PDF del motor B40.

Secciones: plano 2D, inventario de componentes y conexiones, dimensiones y
vinculaciones físicas, movimiento y sincronización, estados y evidencias, y
trazabilidad. La figura del plano se deriva del documento espacial; el PDF la
dibuja con primitivas seguras y el CSV contiene únicamente datos tabulares.
La generación está disponible en `POST /api/v1/spatial/{id}/report` y la
exportación en `POST /api/v1/spatial/{id}/report/export`.
