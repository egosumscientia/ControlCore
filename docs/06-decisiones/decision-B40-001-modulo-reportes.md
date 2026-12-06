# DEC-B40-001 — Arquitectura del módulo de reportes e históricos

**Fecha:** 2026-12-06 · **Bloque:** B40.0 · **Estado:** **B40.0 completado técnicamente; B40.1–B40.6 ejecutados bajo autorización única; Fase VIII cerrada técnicamente — pendiente de aceptación formal** · **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

## 1. Contexto

ControlCore dispone de núcleo determinista, simulación multifamilia, control, protecciones, configuración, diagnóstico, comunicaciones, API, UI React/TypeScript y estación espacial 2D (B6–B39). No dispone de históricos operativos, motor de consultas, informes, exportaciones CSV/PDF ni una sección para que operarios, supervisores, mantenimiento e ingeniería consulten qué ocurrió durante un período.

El responsable del proyecto solicitó formalizar B40 como módulo integral de reportes, históricos, informes y exportaciones, orientado a usuarios industriales y no a desarrolladores, preservando las aceptaciones anteriores y el cierre técnico de B39. B40.0 es exclusivamente documental y arquitectónico.

La reutilización efectiva de patrimonio propio de makeAutomatic es la estrategia preferente. Se evaluaron tres implementaciones propias en modo de solo lectura; el detalle de procedencia, commits, rutas y checksums se conserva en la matriz interna y en §5.

## 2. Decisiones

1. **Módulo de observación, no de control.** La adquisición, persistencia, composición y presentación están separadas del lazo determinista. El núcleo C++20 no conoce el módulo, no se modifica y no depende de PostgreSQL, red ni UI.
2. **Cuatro contratos propios versionados.** `controlcore.history/1` (registro y consulta), `controlcore.report/1` (documento canónico), `controlcore.report.template/1` (catálogo y plantilla) y `controlcore.report.export/1` (manifiesto). Una versión mayor desconocida se rechaza. Ningún contrato del origen se conserva.
3. **Adquisición desacoplada con descarte explícito.** Un consumidor de solo lectura muestrea el runtime en una cola acotada y escribe por lotes. Si la base no responde o la cola se llena, se descarta, se marca el hueco y se informa; nunca se bloquea el control ni se inventa el valor.
4. **Tiempo explícito y doble.** Se distinguen `time_ns` de control/simulación, `wall_time` de pared, `clock_domain`, escala y sesión. Los períodos son semiabiertos, con zona IANA obligatoria y `dst_fold` declarado ante ambigüedad.
5. **Identidad estable y referenciada.** Instalación, equipo, eje, sesión y origen usan identidades de B7/B22/B37/B39. No se duplica geometría, catálogo, topología, eventos, alarmas ni configuración.
6. **Ausencia no es cero.** `valid`, `stale`, `invalid` y `absent` se conservan; la cobertura es `0..1` o `null`, nunca 1 por defecto. Sin unidad aprobada no se publica un valor numérico.
7. **Persistencia PostgreSQL propiedad de la API.** Migraciones aditivas, muestras e intervalos de estado, proyección de eventos B18, documentos y exportaciones inmutables, índices justificados y retención explícita. El archivado verifica integridad antes de retirar; el borrado exige autorización y auditoría.
8. **Motor determinista de consultas y estadística.** Keyset, límites, timeout, decimales exactos y métodos declarados. Cada indicador publica fórmula, unidad, denominador, cobertura y condición de validez. No se imputan ceros ni se extrapola.
9. **Informes operativos, no diagnósticos.** El catálogo cubre operación, magnitudes, alarmas/protecciones, mantenimiento, simulación, equipo, eje e instalación. No se inventan causas, diagnósticos, vida útil, ahorro ni cumplimiento.
10. **Una sola vía de datos y permisos.** UI → API → motor; la UI no accede a PostgreSQL ni al núcleo. Roles Operador/Técnico/Administrador; la API autoriza y audita. El módulo no crea comandos ni anula protecciones.
11. **Interfaz operativa en español.** Sección «Reportes e históricos» con filtros sencillos, KPI, gráficas, tablas, estados vacíos y mensajes operativos. Sin JSON, hashes, trazas, clases ni identificadores internos. Accesibilidad WCAG 2.2 AA.
12. **Exportaciones coherentes y seguras.** CSV UTF-8 con BOM, coma y punto decimal, compatible con Excel/LibreOffice, con escape de fórmulas y streaming. PDF con identidad ControlCore/makeAutomatic, cabecera/pie, paginación, indicadores, gráficas, tablas y conclusiones deterministas. UI, CSV y PDF parten del mismo documento canónico.
13. **Reutilización efectiva y autonomía.** Se copian y adaptan selectivamente módulos propios compatibles de contrato, agregación, consultas, retención, CSV, PDF, composición y presentación. Se renombran, desacoplan y prueban. No se crean dependencias entre productos ni se trasladan nombres o contratos al producto.
14. **Alcance documental.** B40.0 no incorpora código funcional, no mide rendimiento, no selecciona la versión definitiva de la dependencia PDF, no realiza actividades físicas y no declara seguridad, PL/SIL ni aptitud industrial.

## 3. Alternativas consideradas

| Alternativa | Evaluación |
|---|---|
| Tablero en vivo sin históricos | Insuficiente: no responde qué ocurrió en un turno ni permite comparar períodos |
| Cada usuario exporta desde la UI con sus propios cálculos | Rechazada: duplica fórmulas, produce resultados inconsistentes y expone detalles internos |
| Informes generados por LLM o texto libre | Rechazada: no determinista, no auditable y contraria al mandato |
| Copiar un módulo de otro producto sin adaptación | Rechazada: conserva dominio, contratos, tablas y vocabulario ajenos; impide la autonomía |
| Dependencia, submódulo o servicio remoto de reportes | Rechazada: crea acoplamiento, red y riesgo de versión |
| Motor de reportes dentro del núcleo C++20 | Rechazada: acopla el control a persistencia y presentación; viola la separación de capas |
| Base de datos como fuente de cálculo físico | Rechazada: el núcleo sigue siendo la única fuente de estados, magnitudes y protecciones |
| Arquitectura de observación desacoplada + contratos propios + PostgreSQL de la API + reutilización adaptada | **Seleccionada:** preserva determinismo, autonomía, trazabilidad y separación con el control |

## 4. Consecuencias

- **B40.0 queda completado técnicamente el 2026-12-06, pendiente de aceptación formal.** Cumple los criterios documentales: arquitectura, contratos, catálogo funcional, matriz de reutilización, decisión, plan maestro y actualización de la arquitectura general/software.
- **La Fase VIII queda abierta.** B40.1–B40.6 no se autorizan hasta aceptación formal y autorización expresa.
- No se reabren B1–B39 ni se alteran sus aceptaciones. B39.1–B39.7 conservan su estado de completados técnicamente, pendientes de aceptación formal.
- No se modifica la línea base de requisitos B2; los 40 requisitos derivados se registran en la arquitectura y requieren incorporación formal si se aprueban.
- Se conservan decisiones abiertas no bloqueantes: versión de la dependencia PDF, cadencia por familia/magnitud, fórmulas AC de potencia/energía, retención exacta, archivo cifrado, generación programada, comparación multiinstalación y PDF/UA.
- Persisten riesgos de bloqueo del control, pérdida silenciosa, confusión real/simulado, imputación de ceros, retención destructiva, agotamiento de la base, inyección de fórmulas, PDF no determinista y falsa sensación de seguridad; se documentan con mitigaciones.
- El módulo no sustituye la validación física ni las evaluaciones de seguridad. No se declara PL/SIL ni aptitud industrial.

## 5. Procedencia y alcance de reutilización

Registro interno de trazabilidad. Los nombres, rutas y checksums de esta sección **no se trasladan** a código, contratos, UI ni documentación de producto; se conservan solo para atribución y verificación.

**Titularidad:** desarrollo propio de makeAutomatic, sin avisos de terceros en los módulos verificados. La reutilización selectiva se autoriza en el marco del mandato B40.

**Orígenes verificados el 2026-12-06, rama `main`, solo lectura:**

| Origen | Commit | Archivos consultados | Uso |
|---|---|---|---|
| SmartEnergy | `cc435064561c94b1fea4bf83a392b29456ab933e` | Contrato, composición, agregación, integridad, consultas, detalle, CSV, PDF, archivo, tablas, fuente, rutas, JS/CSS y documentación | Patrón de contrato, agregación, exportación, archivo y vista |
| ControlTextile | `4a13c697fd22c22b4bf126a0d85253fd1abf6836` | Consultas, eventos, telemetría, retención, particionado, exportación de cliente y documentación | Patrón de consulta, lotes, retención, particionado y escape |
| FactoryTwin | `8dfcb961c22fffa1cc6a8b27775c72cd6b084987` | Informes operativos, exportaciones, informes de simulación, formato y vista, documentación | Patrón de catálogo, composición, CSV/PDF y presentación |

La matriz completa con cada ruta, SHA-256, capacidad, clase, adaptación y etapa está en `docs/02-arquitectura/matriz-reutilizacion-B40.md`. Los checksums no son de una copia adaptada; identifican el contenido consultado.

**Clasificación consolidada:** la mayor parte es adaptación (A): el algoritmo o patrón es reutilizable, pero el modelo de datos, el vocabulario y los contratos deben reescribirse. La vista y el formato son patrón (P). Los históricos de estados, la adquisición desacoplada, los indicadores de accionamiento, los contratos `controlcore.*` y la integración B39 son desarrollo nuevo (N). No se identificó código directamente importable (R) ni se adoptó ningún módulo como dependencia.

**Reglas:** copia con procedencia; renombrado completo; contratos propios; dominio inyectado; sin submódulos ni `import` entre repositorios; pruebas de caracterización; sin duplicación de fuentes; licencia y atribución verificadas.

## 6. Evidencia de B40.0

- `docs/02-arquitectura/arquitectura-reportes-B40.md` v1.0.
- `docs/02-arquitectura/contratos-reportes-B40.md` v1.0.
- `docs/04-modulos/reportes-B40.md` v1.0.
- `docs/02-arquitectura/matriz-reutilizacion-B40.md` v1.0.
- `docs/07-roadmap/plan-maestro.md` v0.40.
- `docs/02-arquitectura/arquitectura-general.md` actualizado.
- `docs/02-arquitectura/arquitectura-software.md` actualizado.
- Inspección del árbol de ControlCore: ausencia de módulo de reportes e históricos; API, UI, autenticación, PostgreSQL, eventos, alarmas, configuración e identidad espacial reutilizables.
- Consulta de solo lectura de tres repositorios de origen; commits y checksums registrados en §5 y en la matriz.
- 40 requisitos derivados y criterios de aceptación por etapa.
- Sin código funcional, sin dependencias nuevas y sin actividades físicas.

## 7. Cierre

- **B40.0 completado técnicamente el 2026-12-06, pendiente de aceptación formal.** No se atribuye aceptación formal al responsable del proyecto.
- **B40.1–B40.6 ejecutados bajo una única autorización del responsable del proyecto**, con seis cierres y commits independientes. B40.1–B40.6 y la Fase VIII quedan **completadas técnicamente, pendientes de aceptación formal**.
- **No se inicia ningún desarrollo posterior a B40.6 sin autorización expresa.**
- La aceptación de B40.0–B40.6, cuando ocurra, no autoriza actividades físicas ni declara seguridad, PL/SIL o aptitud industrial.
- Las modificaciones de B40 pertenecen exclusivamente a ControlCore. Los repositorios de origen no fueron modificados.

## 8. Referencias

- `docs/07-roadmap/plan-maestro.md` §4.8 y §7.
- `docs/02-arquitectura/arquitectura-reportes-B40.md`.
- `docs/02-arquitectura/contratos-reportes-B40.md`.
- `docs/02-arquitectura/matriz-reutilizacion-B40.md`.
- `docs/04-modulos/reportes-B40.md`.
- `docs/02-arquitectura/arquitectura-general.md`.
- `docs/02-arquitectura/arquitectura-software.md`.
- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md`.
- `docs/04-modulos/diagnostico-B18.md`.
- `docs/04-modulos/configuracion-B17.md`.
- `docs/04-modulos/aplicacion-B20.md`.
- `docs/05-validacion/estrategia-pruebas.md`.
