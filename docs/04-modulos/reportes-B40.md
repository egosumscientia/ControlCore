# Módulo de reportes e históricos — B40.0

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Catálogo funcional de informes, históricos y exportaciones
**Versión:** 1.1
**Estado:** Implementado y validado — B40.1–B40.6; pendiente de aceptación formal (DEC-B40-001)
**Fase:** Fase VIII — Reportes e históricos operativos
**Bloque:** B40.0 — exclusivamente documental
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito

Este documento define el catálogo funcional del módulo **Reportes e históricos**. Describe qué informes existen, para quién, con qué datos, durante qué períodos, con qué indicadores y en qué condiciones un valor es válido. Es la referencia funcional de B40.1–B40.6.

El catálogo no inventa magnitudes, causas, diagnósticos ni indicadores. Cada indicador se apoya en una fuente existente o en una fórmula declarada; si la fuente o la cobertura no alcanzan, el informe publica `no_disponible` o `parcial` con su razón.

## 2. Actores y permisos

| Actor | Necesidad principal | Acceso |
|---|---|---|
| Operario | Saber qué ocurrió durante su turno | Lectura de su instalación y equipos; exportación con marca de datos |
| Supervisor | Consolidar equipos e instalaciones y comparar períodos | Lectura completa; comparaciones; exportación |
| Mantenimiento | Consultar horas de servicio, arranques, paradas, temperaturas y alarmas | Lectura completa; exportación |
| Ingeniería | Comparar escenarios y períodos en condiciones declaradas | Lectura completa; comparaciones; plantillas |
| Administrador técnico | Archivar, retener, auditar y administrar plantillas | Todo lo anterior y operaciones autorizadas |

La matriz de roles de la API es la autoridad. La UI solo oculta acciones no permitidas; no sustituye la autorización del servidor.

## 3. Familias de informes

| Familia | Nombre | Público | Períodos | Estado |
|---|---|---|---|---|
| R-OPE-01 | Resumen de turno | Operario, supervisor | Turno, personalizado | Disponible |
| R-OPE-02 | Disponibilidad y marcha | Supervisor, mantenimiento | Turno, diario, semanal, mensual | Disponible |
| R-OPE-03 | Paradas y arranques | Operario, supervisor, mantenimiento | Turno, diario, semanal, mensual | Disponible |
| R-OPE-04 | Ciclos y conteo | Supervisor, ingeniería | Diario, semanal, mensual | Condicional a la fuente |
| R-MAG-01 | Magnitudes eléctricas | Mantenimiento, ingeniería | Turno, diario, semanal, mensual | Disponible |
| R-MAG-02 | Magnitudes mecánicas | Mantenimiento, ingeniería | Turno, diario, semanal, mensual | Disponible |
| R-MAG-03 | Temperaturas | Mantenimiento, ingeniería | Turno, diario, semanal, mensual | Disponible |
| R-MAG-04 | Potencia y energía | Ingeniería, supervisor | Diario, semanal, mensual | Condicional a datos |
| R-ALR-01 | Alarmas y fallas | Operario, mantenimiento | Turno, diario, semanal, mensual | Disponible |
| R-ALR-02 | Protecciones y recuperación | Supervisor, mantenimiento | Turno, diario, semanal, mensual | Disponible |
| R-MNT-01 | Horas de servicio y comportamiento | Mantenimiento | Mensual, personalizado | Disponible |
| R-ACT-01 | Informe de equipo | Todos | Cualquiera | Disponible |
| R-ACT-02 | Informe de eje | Mantenimiento, ingeniería | Cualquiera | Disponible |
| R-ACT-03 | Informe consolidado de instalación | Supervisor, ingeniería | Diario, semanal, mensual | Disponible |
| R-SIM-01 | Escenario reproducible | Ingeniería | Personalizado | Disponible |
| R-SIM-02 | Comparación de escenarios | Ingeniería | Personalizado | Disponible |

«Condicional» significa que el informe existe en el catálogo, pero publica `no_disponible` mientras la fuente no esté habilitada. No se simula el dato faltante.

## 4. Períodos y turnos

| Período | Definición | Regla |
|---|---|---|
| Turno actual | Turno vigente según calendario versionado | No se presume horario; si no hay calendario, `no_disponible` |
| Turno anterior | Turno inmediatamente anterior | Debe existir en el calendario |
| Diario | Día local `[00:00, 24:00)` | Considera DST; un día puede tener 23 o 25 horas |
| Semanal | Semana local según calendario | Inicio de semana declarado por instalación |
| Mensual | Mes local | Longitud variable declarada |
| Personalizado | `[start, end)` con zona IANA | Máximo 366 días para agregados; 31 días para crudo |

Reglas comunes:

- Todos los períodos son semiabiertos; el instante final no se incluye.
- La zona IANA es obligatoria; la UI muestra la zona usada.
- Un turno que cruza medianoche se conserva con sus instantes reales.
- Un período que cruza un cambio de horario declara `dst_fold` cuando es ambiguo.
- Un informe no consulta «todo el histórico» de forma implícita.

## 5. Filtros

| Filtro | Aplica a | Regla |
|---|---|---|
| Instalación | Todos | Aislamiento estricto; obligatorio salvo comparación autorizada |
| Equipo | Todos | Referencia a catálogo B7/B22/B39 |
| Eje | R-ACT-02, R-ACT-03, multieje | Referencia a B37/B39 |
| Familia / variante | Magnitudes, alarmas, simulación | Catálogo B7/B22 |
| Magnitud | Magnitudes, equipo, eje | Vocabulario del catálogo |
| Período / turno | Todos | Semiabierto, zona IANA |
| Escenario | R-SIM-01, R-SIM-02 | Escenario B12/B21 con versión |
| Origen de datos | Todos | `fisico`, `simulado`, `desconocido` |
| Estado / calidad | Históricos, alarmas | `valid`, `stale`, `invalid`, `absent`; `valida`, `parcial`, … |
| Comparación | R-OPE-02, R-MAG-*, R-SIM-02 | Misma métrica, método y soporte |

Un filtro no aplicable a una familia se rechaza o se ignora de forma declarada; nunca se aplica en silencio a otra dimensión.

## 6. Estados y mensajes operativos

| Situación | Estado | Mensaje de interfaz |
|---|---|---|
| Datos completos y válidos | `completo` | «Información completa para el período» |
| Cobertura parcial | `parcial` | «Información parcial: faltan datos en parte del período» |
| Sin datos | `vacio` | «No hay datos registrados para este período» |
| Fuente no disponible | `no_disponible` | «La fuente no está disponible; no se muestran valores estimados» |
| Datos inválidos | `invalido` | «Los datos no son válidos; consulte el diagnóstico» |
| Dato simulado | Aviso | «Datos de simulación; no corresponden a una medición física» |
| Dato obsoleto | `stale` | «Último valor conocido; no es actual» |

Reglas:

- Nunca se muestra `0` para un dato ausente.
- Nunca se muestra un valor estimado como medido.
- El color no es el único indicador de estado; se usa texto y símbolo.
- Los mensajes no contienen JSON, hashes, trazas, nombres de clases ni códigos internos.

## 7. Fuentes de datos

| Fuente | Uso | Regla |
|---|---|---|
| `RuntimeService.state()` | Magnitudes y estado actual | Solo lectura; frescura conservada |
| `RuntimeService.family_state()` | Familia, variante y magnitudes específicas | Solo lectura |
| Transiciones de estado B16 | Intervalos de marcha, parada y fuera de servicio | Sin inferir transiciones en huecos |
| `event_log` B18 | Eventos, fallas, protecciones y comandos | Fuente de verdad; no se duplica |
| `alarm_state` B18 | Alarmas, reconocimiento y resolución | Fuente de verdad; no se duplica |
| `config_version` B17 | Configuración vigente e histórica | Referencia versionada |
| Identidad B39 | Instalación, equipo, eje, topología | Referencia; no se duplica geometría |
| Escenarios B12/B21 | Semilla, versión y condiciones | Reproducibilidad declarada |

## 8. Catálogo detallado

### 8.1. R-OPE-01 — Resumen de turno

**Propósito.** Responder qué ocurrió durante un turno: tiempo en marcha, paradas, arranques, alarmas y estado general.

**Alcance.** Instalación y equipos del turno; por defecto, el turno vigente o el anterior.

**Secciones.**

1. Estado general del turno.
2. Tiempo observado, en marcha, detenido y fuera de servicio.
3. Arranques y paradas.
4. Alarmas activadas, reconocidas y resueltas.
5. Equipos con datos incompletos.
6. Limitaciones.

**Indicadores.**

| Indicador | Fórmula | Unidad | Validez |
|---|---|---|---|
| Tiempo observado | Unión de intervalos válidos recortada al turno | s | Cobertura de estado conocida |
| Tiempo en marcha | Suma de `RUNNING` | s | Intervalos válidos |
| Tiempo detenido | Suma de `STOPPING`, `FAULT`, `RECOVERY` | s | Intervalos válidos |
| Fuera de servicio | Suma de `DISABLED`, `BOOT`, `SELF_TEST` | s | Intervalos válidos |
| Arranques | Transiciones `READY → RUNNING` | count | Sin inferir en huecos |
| Paradas | Transiciones `RUNNING → STOPPING/FAULT` | count | Sin inferir en huecos |
| Alarmas activadas | Conteo de activaciones B18 | count | Fuente disponible |
| Alarmas resueltas | Conteo de resoluciones B18 | count | Fuente disponible |

**Estados vacíos.** Sin turno configurado: `no_disponible`; sin datos: `vacio`; cobertura parcial: `parcial`.

**Exportación.** CSV con resumen y detalle por equipo; PDF de una a tres páginas.

### 8.2. R-OPE-02 — Disponibilidad y marcha

**Propósito.** Mostrar la proporción de tiempo en marcha respecto del tiempo operativo observado, con cobertura y calidad explícitas.

**Indicadores.**

| Indicador | Fórmula | Unidad | Validez |
|---|---|---|---|
| Disponibilidad operativa | `marcha / (marcha + detenido)` | % | Denominador > 0; cobertura declarada |
| Cobertura de estado | `tiempo_observado / tiempo_del_período` | % | `null` si el período no es calculable |
| Tiempo no clasificado | `período − observado` | s | Se declara como hueco, no como parada |
| Duración media de parada | `tiempo_detenido / paradas` | s | Paradas > 0 y transiciones válidas |
| MTBF | `marcha / fallas_resueltas` | h | Fallas y resoluciones completas |
| MTTR | `suma_reparaciones / reparaciones` | h | Inicio y fin verificables |

**Reglas.**

- La disponibilidad no es producción, rendimiento ni OEE.
- No se calcula si el tiempo no clasificado supera el umbral declarado; se publica `parcial` con el valor y la cobertura.
- No se infiere una falla a partir de una parada.
- La comparación con el período anterior usa las mismas condiciones y declara las limitaciones.

**Series.** Marcha, detenido y fuera de servicio por cubo; cobertura por cubo.

### 8.3. R-OPE-03 — Paradas y arranques

**Propósito.** Listar y resumir paradas y arranques con inicio, fin, duración, estado y causa **solo si la fuente la declara**.

**Tabla.** Equipo, inicio, fin, duración, estado de origen, código de evento, alarma relacionada, cobertura, calidad.

**Indicadores.** Conteo, duración total, duración media, duración máxima, paradas abiertas al cierre del período.

**Reglas.**

- Una parada abierta se recorta al final del período y se marca «abierta».
- Una transición dentro de un hueco no se inventa; se declara «no determinable».
- «Causa» solo se muestra si B18 la registra; no se deduce del código ni del estado.
- No se clasifican paradas como avería, mantenimiento o cambio de producto sin evidencia.

### 8.4. R-OPE-04 — Ciclos y conteo

**Propósito.** Informar ciclos o conteos cuando el equipo o la instalación expone un contador verificable.

**Condición.** Solo se habilita si existe una fuente de ciclo/contador en el catálogo o en la configuración. Si no existe, el informe permanece `no_disponible` y no se infiere un ciclo a partir de arranques.

**Indicadores.** Conteo del período, conteo por turno, duración media de ciclo (si hay marcas de inicio y fin), ciclos incompletos.

**Reglas.**

- Un contador que retrocede o se reinicia se declara; no se corrige silenciosamente.
- No se calcula producción, rendimiento ni calidad sin una definición aprobada del producto.

### 8.5. R-MAG-01 — Magnitudes eléctricas

**Propósito.** Describir tensión, corriente, frecuencia y demás magnitudes eléctricas disponibles.

**Indicadores.** Para cada magnitud: conteo de muestras válidas, mínimo, máximo, media, p50, p95; conteo de `stale`, `invalid` y `absent`; cobertura.

**Reglas.**

- Solo se usan muestras `valid`; las demás se cuentan y excluyen.
- La media es muestral salvo que se declare `weighted_mean`.
- No se inventan THD, desbalance, factor de potencia ni secuencia de fases si la fuente no los expone.
- Las magnitudes por fase se muestran por fase; no se agregan sin método declarado.

### 8.6. R-MAG-02 — Magnitudes mecánicas

**Propósito.** Describir velocidad, par, posición y otras magnitudes mecánicas disponibles.

**Indicadores.** Conteo, mínimo, máximo, media, p50, p95, cobertura y calidad.

**Reglas.**

- La posición angular no se convierte en ciclos ni en producción.
- El par estimado se identifica como estimado si la fuente lo declara; no se presenta como medido.
- No se calcula potencia mecánica si no existe par y velocidad válidos contemporáneos.

### 8.7. R-MAG-03 — Temperaturas

**Propósito.** Mostrar la evolución térmica del motor, la potencia y otros puntos instrumentados.

**Indicadores.** Mínimo, máximo, media, p95, tiempo por encima de un umbral **aprobado**, cobertura.

**Reglas.**

- Sin umbral aprobado solo se publican estadísticos descriptivos; no se declara «sobrecalentamiento».
- Una temperatura `stale` no se presenta como actual.
- No se infiere la causa del calentamiento ni se predice una falla.

### 8.8. R-MAG-04 — Potencia y energía

**Propósito.** Informar potencia y energía cuando la topología, las magnitudes y la cobertura lo permiten.

**Condición.** La potencia instantánea se calcula solo si la tensión y la corriente son válidas, contemporáneas y compatibles con la topología declarada. La energía se integra solo sobre intervalos válidos.

**Indicadores.**

| Indicador | Fórmula | Unidad | Validez |
|---|---|---|---|
| Potencia instantánea | `P = V · I` (caso compatible) | W | V e I válidos y contemporáneos |
| Potencia media | media de `P` válida en el cubo | W | Cobertura declarada |
| Potencia máxima | máximo de `P` válida | W | Cobertura declarada |
| Energía | `Σ P_k · Δt_k` | Wh/kWh | Intervalos válidos; sin extrapolación |
| Cobertura energética | `tiempo_válido / tiempo_del_período` | % | Declarada |

**Reglas.**

- En familias AC se requieren magnitudes por fase y un método aprobado; si no, `no_disponible`.
- No se inventan factores de potencia, rendimientos ni pérdidas.
- La energía no se extrapola a partir de una muestra aislada.
- La unidad y el método se publican junto al valor.

### 8.9. R-ALR-01 — Alarmas y fallas

**Propósito.** Resumir alarmas, fallas y eventos operativos del período.

**Indicadores.** Activaciones, reconocimientos, resoluciones, alarmas activas al cierre, duración activa, tiempo medio hasta reconocimiento, conteo por severidad y origen.

**Reglas.**

- Una alarma reconocida no es una alarma resuelta.
- Una protección no es una falla física confirmada.
- No se infiere causa, responsabilidad ni diagnóstico.
- Los códigos y severidades se muestran con su etiqueta operativa; el código técnico queda en el detalle autorizado.

### 8.10. R-ALR-02 — Protecciones y recuperación

**Propósito.** Mostrar activaciones de protección, paradas asociadas y recuperación observada.

**Indicadores.** Activaciones por protección, paradas controladas, confirmaciones, restablecimientos, tiempo hasta restablecimiento, recuperaciones exitosas y fallidas según la fuente.

**Reglas.**

- No se declara que una protección actuó correctamente sin evidencia de la cadena B15.
- No se atribuye la causa de la protección.
- El restablecimiento se describe con sus condiciones registradas; no se infiere.
- No se presenta la recuperación como validación de seguridad.

### 8.11. R-MNT-01 — Horas de servicio y comportamiento histórico

**Propósito.** Apoyar mantenimiento con horas de marcha, arranques, paradas, exposición térmica, alarmas y tendencia de magnitudes.

**Indicadores.** Horas de marcha acumuladas en el período, arranques, paradas, exposición térmica descriptiva, conteo de alarmas, tendencia de velocidad/corriente/temperatura.

**Reglas.**

- No se calcula vida útil, desgaste, probabilidad de falla ni recomendación predictiva.
- La tendencia es descriptiva; no se extrapola fuera del período.
- Una recomendación de mantenimiento requiere un criterio aprobado y se registra como hallazgo, no como diagnóstico automático.

### 8.12. R-ACT-01 — Informe de equipo

**Propósito.** Consolidar un equipo en un período: estado, magnitudes, alarmas, disponibilidad y limitaciones.

**Alcance.** Un `asset_id`; familia y variante del catálogo; eje cuando aplique.

**Secciones.** Identificación, resumen, disponibilidad, magnitudes, alarmas, protecciones, calidad y limitaciones.

**Reglas.** El nombre del equipo proviene del catálogo; no se muestra el identificador interno salvo en la vista técnica autorizada.

### 8.13. R-ACT-02 — Informe de eje

**Propósito.** Consolidar un eje o grupo multieje: marcha, sincronización, errores de seguimiento y alarmas.

**Alcance.** `axis_id` y equipos asociados; referencia a B37/B39.

**Indicadores.** Marcha, paradas, arranques, error de seguimiento si la fuente lo expone, alarmas del eje. No se inventan métricas de sincronización si no existen.

### 8.14. R-ACT-03 — Informe consolidado de instalación

**Propósito.** Consolidar una instalación o estación completa por equipo y por turno.

**Alcance.** Instalación y equipos visibles; agrupación por familia, equipo y turno.

**Indicadores.** Totales por equipo, disponibilidad, paradas, alarmas, cobertura y equipos sin datos.

**Reglas.** No se suman disponibilidades de equipos como si fueran una sola máquina; se agrega por tiempo-máquina y se declara la base. No se ocultan equipos sin datos.

### 8.15. R-SIM-01 — Escenario reproducible

**Propósito.** Documentar un escenario simulado con sus condiciones, semilla, versión y resultados.

**Alcance.** `scenario_ref`, semilla, dominio de reloj, escala y configuración.

**Secciones.** Identificación del escenario, condiciones, resultados, alarmas/protecciones, calidad y limitaciones.

**Reglas.** `data_mode=simulado` y aviso visible. No se presenta como medición física. La misma semilla, configuración y versión produce el mismo resultado.

### 8.16. R-SIM-02 — Comparación de escenarios

**Propósito.** Comparar dos o más escenarios con las mismas métricas y condiciones declaradas.

**Indicadores.** Diferencia absoluta y relativa por indicador; condiciones iguales y diferencias declaradas.

**Reglas.** Si cambian modelo, configuración o semilla, se declara la diferencia y no se atribuye causalidad. No se etiqueta como mejora, ahorro ni cumplimiento.

## 9. Matriz de períodos por familia

| Familia | Turno | Diario | Semanal | Mensual | Personalizado |
|---|:-:|:-:|:-:|:-:|:-:|
| R-OPE-01 | ✓ | ✓ | ✓ | ✓ | ✓ |
| R-OPE-02 | ✓ | ✓ | ✓ | ✓ | ✓ |
| R-OPE-03 | ✓ | ✓ | ✓ | ✓ | ✓ |
| R-OPE-04 | — | ✓ | ✓ | ✓ | ✓ |
| R-MAG-01–03 | ✓ | ✓ | ✓ | ✓ | ✓ |
| R-MAG-04 | — | ✓ | ✓ | ✓ | ✓ |
| R-ALR-01–02 | ✓ | ✓ | ✓ | ✓ | ✓ |
| R-MNT-01 | — | — | — | ✓ | ✓ |
| R-ACT-01–02 | ✓ | ✓ | ✓ | ✓ | ✓ |
| R-ACT-03 | — | ✓ | ✓ | ✓ | ✓ |
| R-SIM-01–02 | — | — | — | — | ✓ |

## 10. Plantillas de presentación

| Plantilla | Secciones | Público | Salida |
|---|---|---|---|
| `operativo-turno` | R-OPE-01, R-ALR-01 | Operario | Pantalla, CSV, PDF |
| `supervision-diaria` | R-OPE-01, R-OPE-02, R-OPE-03, R-ALR-01 | Supervisor | Pantalla, CSV, PDF |
| `mantenimiento-mensual` | R-MNT-01, R-MAG-01–03, R-ALR-01–02 | Mantenimiento | Pantalla, CSV, PDF |
| `equipo` | R-ACT-01, R-MAG-*, R-ALR-* | Todos | Pantalla, CSV, PDF |
| `instalacion` | R-ACT-03, R-OPE-02, R-ALR-01 | Supervisor | Pantalla, CSV, PDF |
| `escenario` | R-SIM-01, R-SIM-02 | Ingeniería | Pantalla, CSV, PDF |

Las plantillas se validan contra `controlcore.report.template/1`; no contienen SQL, expresiones ni rutas.

## 11. Exportaciones por familia

| Familia | CSV | PDF | Contenido |
|---|:-:|:-:|---|
| R-OPE-01–04 | ✓ | ✓ | Resumen, equipos, paradas/arranques |
| R-MAG-01–04 | ✓ | ✓ | Series, estadísticos, cobertura |
| R-ALR-01–02 | ✓ | ✓ | Alarmas, protecciones, recuperación |
| R-MNT-01 | ✓ | ✓ | Horas, arranques, tendencia descriptiva |
| R-ACT-01–03 | ✓ | ✓ | Consolidado por equipo/instalación |
| R-SIM-01–02 | ✓ | ✓ | Escenario, condiciones, comparación |

El CSV y el PDF se generan desde el mismo documento canónico que la pantalla. Si una sección está truncada, la exportación lo declara y no se presenta como completa.

## 12. Reglas de lenguaje y presentación

- Interfaz y exportaciones en español de Colombia (`es-CO`), salvo decisión de localización posterior.
- Unidades SI con símbolo visible: `rpm`, `A`, `V`, `°C`, `s`, `h`, `W`, `Wh`, `kWh`, `%`.
- Fechas locales con zona visible; el detalle técnico puede mostrar UTC.
- «Marcha», «parada», «fuera de servicio», «sin dato», «parcial» y «simulado» son términos operativos aprobados.
- No se usan «fallo», «avería», «causa» ni «diagnóstico» sin evidencia registrada.
- No se usan «óptimo», «normal», «seguro» ni «certificado» para describir un valor.
- No se muestran hashes, JSON, UUID, nombres de clases, trazas ni rutas.

## 13. Criterios de aceptación funcional

- [x] Catálogo de 16 familias con propósito, público, períodos, fuentes, indicadores y reglas.
- [x] Fórmulas, unidades, denominadores y condiciones de validez declarados.
- [x] Períodos por turno, diario, semanal, mensual y personalizado.
- [x] Filtros por período, turno, equipo, familia, instalación, escenario y origen.
- [x] Diferenciación de datos físicos, simulados, válidos, obsoletos, inválidos y ausentes.
- [x] Estados vacíos y mensajes operativos.
- [x] Exportaciones CSV/PDF por familia.
- [x] Matriz de plantillas y períodos.
- [x] Sin magnitudes, causas ni diagnósticos inventados.
- [x] Sin código funcional en B40.0.

## 14. Historial

- **1.0 — 2026-12-06 — B40.0:** catálogo funcional de 16 informes, períodos, filtros, indicadores, fórmulas, condiciones de validez, estados, fuentes, plantillas y exportaciones. Documento sin código funcional.
- **1.1 — 2026-12-06 — B40.6:** los 16 informes implementados y verificados; R-OPE-04 y R-MAG-04 condicionales declarados; comparación temporal en R-OPE-02 y de escenarios en R-SIM-02.

## Ampliación B47.7

La familia `R-ESP-01` incorpora evidencia espacial 2D al motor B40: plano,
inventario, dimensiones, vinculaciones, movimiento, estados y trazabilidad.
No modifica los 25 tipos existentes ni sus contratos. El CSV es tabular; el PDF
incluye la figura del plano. El informe se genera desde el documento espacial
persistido y conserva revisión, digest y referencias de proyecto, secuencia y
escenario.
