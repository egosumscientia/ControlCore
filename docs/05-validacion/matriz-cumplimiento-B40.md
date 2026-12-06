# Matriz de cumplimiento B40 — Fase VIII

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Matriz de cumplimiento de los 40 requisitos derivados, 16 informes y 4 contratos
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance y método

La matriz verifica B40.1–B40.6 contra `docs/02-arquitectura/arquitectura-reportes-B40.md` §18, el catálogo `docs/04-modulos/reportes-B40.md`, los contratos `docs/02-arquitectura/contratos-reportes-B40.md` y los presupuestos de §17.

Evidencia ejecutada: pruebas de API, PostgreSQL 18.7 aislado, UI, Playwright, inspección visual de PDF, medición integrada y revisión documental. Las pruebas de software no sustituyen validación física, eléctrica, mecánica, ambiental ni de seguridad.

## 2. Requisitos derivados

| ID | Requisito | Evidencia | Estado |
|---|---|---|---|
| REQ-B40-001 | Separar adquisición, persistencia, composición y presentación del control. | `history_acquisition.py`, `history_store.py`, `report_engine.py`, `reports.tsx`; núcleo sin cambios | Cumplido |
| REQ-B40-002 | No bloquear el ciclo determinista por adquisición o reportes. | Hilo de muestreo separado, cola acotada y escritura por lotes; `test_bounded_queue_drops_and_records_gap` | Cumplido técnicamente |
| REQ-B40-003 | Cola acotada, descarte explícito y degradación visible. | `/api/v1/history/status`; contadores `dropped`; tabla `history_gap` | Cumplido |
| REQ-B40-004 | Identidad estable de instalación, equipo, eje, sesión y origen. | `history_session`, `history_sample`; `resolve_spatial_scope` | Cumplido |
| REQ-B40-005 | Distinguir tiempo de control/simulación, pared, dominio y escala. | `clock_domain`, `time_scale`, `time_ns`, `wall_time`; contrato `history/1` | Cumplido |
| REQ-B40-006 | Períodos semiabiertos, zona IANA y `dst_fold` explícito. | `validate_period`; prueba de período inválido | Cumplido |
| REQ-B40-007 | Distinguir datos físicos, simulados y desconocidos. | `data_mode`; aviso de simulación en UI/PDF | Cumplido |
| REQ-B40-008 | Conservar `valid`, `stale`, `invalid` y `absent` sin valores ficticios. | `validate_sample`; UI «Sin dato»; pruebas de informes | Cumplido |
| REQ-B40-009 | Persistencia PostgreSQL aditiva con índices justificados. | `SCHEMA_SQL`; pruebas PostgreSQL; índices por alcance/tiempo | Cumplido |
| REQ-B40-010 | Retención, archivo verificado y borrado autorizado. | `archive_and_purge`; `test_retention_archive_writes_verified_file_and_removes_samples` | Cumplido |
| REQ-B40-011 | Consultas deterministas, paginadas y acotadas. | Keyset, límites, orden estable; API `/history/*` | Cumplido |
| REQ-B40-012 | Fórmula, unidad, denominador, cobertura y validez por indicador. | `report_engine.py`; `report_contract.py`; catálogo §8 | Cumplido |
| REQ-B40-013 | Disponibilidad, marcha, paradas, arranques y ciclos cuando existan datos. | R-OPE-01–04; ciclos condicional `no_disponible` | Cumplido |
| REQ-B40-014 | Magnitudes eléctricas, mecánicas y térmicas disponibles. | R-MAG-01–03; estadísticos sobre muestras válidas | Cumplido |
| REQ-B40-015 | Alarmas, fallas, protecciones y recuperación sin causalidad inventada. | R-ALR-01–02; eventos B18; limitaciones | Cumplido |
| REQ-B40-016 | Potencia y energía solo con datos y método suficientes. | R-MAG-04; pares tensión/corriente; `no_disponible` sin pares | Cumplido |
| REQ-B40-017 | Comportamiento histórico y mantenimiento sin diagnóstico predictivo. | R-MNT-01; horas, arranques, paradas y tendencia descriptiva | Cumplido |
| REQ-B40-018 | Simulación y escenarios reproducibles con semilla y versión. | R-SIM-01–02; sesión, semilla, escala y escenario | Cumplido |
| REQ-B40-019 | Equipos, ejes, estaciones e instalaciones completas. | R-ACT-01–03; alcance B39 | Cumplido |
| REQ-B40-020 | Filtros por período, turno, equipo, familia, instalación, escenario y origen. | UI `reports.tsx`; API `/reports/preview`; `/history/*` | Cumplido |
| REQ-B40-021 | Informes diarios, semanales, mensuales, por turno y personalizados. | Catálogo §4 y §9; presets de UI | Cumplido |
| REQ-B40-022 | Comparaciones temporales con condiciones declaradas. | R-OPE-02: período anterior y diferencia; R-SIM-02; prueba `test_temporal_comparison_uses_previous_period` | Cumplido |
| REQ-B40-023 | Gráficas, tablas, indicadores y resúmenes operativos. | UI `reports.tsx`; PDF; pruebas de componente | Cumplido |
| REQ-B40-024 | Sección «Reportes e históricos» accesible por rol. | Pestaña «Reportes»; `require_role` | Cumplido |
| REQ-B40-025 | El operario consulta su turno sin programación. | Playwright `reports-flow.spec.ts`; preset «Turno actual» | Cumplido |
| REQ-B40-026 | El supervisor consolida equipos e instalaciones. | R-ACT-03; Playwright supervisor | Cumplido |
| REQ-B40-027 | Sin JSON, hashes, trazas, clases ni identificadores internos. | Prueba UI `core-01` no visible; etiquetas operativas | Cumplido |
| REQ-B40-028 | Accesibilidad WCAG 2.2 AA. | Etiquetas, foco, tablas con `caption`, gráficas ARIA, texto de estado; sin certificación formal | Cumplido técnicamente |
| REQ-B40-029 | CSV compatible con Excel/LibreOffice con unidades y calidad. | BOM UTF-8, coma, punto decimal, CRLF; pruebas CSV | Cumplido |
| REQ-B40-030 | Prevención de inyección de fórmulas y volúmenes por streaming. | `_safe`; prueba `'=SUM(A1)`; exportación por lotes | Cumplido |
| REQ-B40-031 | PDF con identidad, período, paginación, indicadores y tablas. | PDF 3 páginas inspeccionado; `report_export.py` | Cumplido |
| REQ-B40-032 | Conclusiones PDF deterministas sustentadas en datos. | `_conclusions`; PDF determinista | Cumplido |
| REQ-B40-033 | Coherencia UI, CSV y PDF. | Mismo `controlcore.report/1`; pruebas de exportación | Cumplido |
| REQ-B40-034 | Contratos versionados, permisos y errores seguros. | `report_contract.py`; `require_role`; envolvente de error | Cumplido |
| REQ-B40-035 | Límites de período, filas, exportación, memoria y timeout. | `history_contract`, `history_store`, `/history/export.csv`, `/reports/export` | Cumplido |
| REQ-B40-036 | Alcance espacial B39 sin duplicar geometría ni topología. | `resolve_spatial_scope`; prueba R-ACT-01 con `spatial_id` | Cumplido |
| REQ-B40-037 | Autonomía tecnológica y reutilización efectiva sin dependencias entre productos. | Matriz B40; código adaptado; repositorios de origen sin cambios | Cumplido |
| REQ-B40-038 | No declarar seguridad, PL/SIL ni aptitud industrial. | Avisos en UI, PDF y documentación | Cumplido |
| REQ-B40-039 | No duplicar eventos, alarmas, configuración, identidad ni catálogo. | Proyección de eventos; `alarm_state`/`event_log`; B17/B39 referenciados | Cumplido |
| REQ-B40-040 | Verificación reproducible de adquisición, consultas, informes y exportaciones. | 33 pruebas API, 2 PostgreSQL, 62 UI, 2 Playwright, medición integrada | Cumplido |

## 3. Los 16 informes

| Informe | Construido | Evidencia |
|---|:-:|---|
| R-OPE-01 Resumen de turno | Sí | Prueba de 16 informes; Playwright operario |
| R-OPE-02 Disponibilidad y marcha | Sí | Métricas, comparación temporal y prueba |
| R-OPE-03 Paradas y arranques | Sí | Transiciones de estado |
| R-OPE-04 Ciclos y conteo | Condicional | `no_disponible` sin fuente de ciclos |
| R-MAG-01 Magnitudes eléctricas | Sí | Estadísticos y series |
| R-MAG-02 Magnitudes mecánicas | Sí | Estadísticos y series |
| R-MAG-03 Temperaturas | Sí | Estadísticos y series |
| R-MAG-04 Potencia y energía | Condicional | Pares válidos tensión/corriente |
| R-ALR-01 Alarmas y fallas | Sí | Eventos B18 |
| R-ALR-02 Protecciones y recuperación | Sí | Eventos B18 |
| R-MNT-01 Horas de servicio y comportamiento | Sí | Marcha, arranques, paradas y tendencia |
| R-ACT-01 Informe de equipo | Sí | Alcance por activo |
| R-ACT-02 Informe de eje | Sí | Alcance por eje |
| R-ACT-03 Informe consolidado de instalación | Sí | Playwright supervisor |
| R-SIM-01 Escenario reproducible | Sí | Sesión, semilla y condiciones |
| R-SIM-02 Comparación de escenarios | Sí | Dos sesiones y diferencia declarada |

## 4. Contratos

| Contrato | Implementación | Validación |
|---|---|---|
| `controlcore.history/1` | `history_contract.py`, `history_store.py` | Validación de muestras, estados, sesiones y cobertura |
| `controlcore.report/1` | `report_contract.py`, `report_engine.py` | Identidad, hash, secciones, métricas y fuentes |
| `controlcore.report.template/1` | `report_contract.py` | Catálogo y seis plantillas |
| `controlcore.report.export/1` | `report_export.py` | Manifiesto, SHA-256 y archivos |

## 5. Presupuestos integrados

Medición en `docs/05-validacion/rendimiento-B40.json`, con 10.080 muestras y la API integrada:

| Operación | Memoria p95 | PostgreSQL p95 | Presupuesto | Resultado |
|---|---:|---:|---:|---|
| Vista previa | 22,80 ms | 38,09 ms | 2.000 ms | Superado |
| CSV de informe | 22,38 ms | 42,38 ms | 10.000 ms | Superado |
| PDF | 33,60 ms | 49,03 ms | 30.000 ms | Superado |
| CSV de muestras | 122,78 ms | 200,98 ms | 10.000 ms | Superado |

La medición usa el módulo integrado (API + motor + almacén + exportación), no un demostrador aislado. No sustituye una prueba de carga industrial.

## 6. Regresión

| Suite | Resultado |
|---|---|
| API completa | 33 superadas, 5 omitidas por dependencia externa |
| PostgreSQL B40 aislado | 2 superadas |
| PostgreSQL B20/B21 aislado | 2 superadas |
| UI Vitest | 62 superadas |
| Playwright B40 | 2 superadas (operario y supervisor) |
| Build de producción | Superado |
| PDF representativo | 3 páginas, inspección visual y texto extraíble |

## 7. Desviaciones y límites

- R-OPE-04 permanece `no_disponible` hasta que exista una fuente de ciclos; no se infiere desde arranques.
- R-MAG-04 no calcula potencia AC trifásica sin magnitudes por fase y método aprobado.
- La accesibilidad se verificó por diseño, pruebas semánticas y revisión manual; no se certifica WCAG.
- El PDF usa Helvetica estándar y no PDF/UA.
- La comparación temporal se implementó en R-OPE-02 y la comparación de escenarios en R-SIM-02; no se generaliza a todos los informes.
- No se declara seguridad funcional, PL/SIL, conformidad normativa ni aptitud industrial.

## 8. Conclusión

Los 40 requisitos derivados se cumplen técnicamente, los 16 informes se construyen y los cuatro contratos están implementados y validados. B40.1–B40.6 y la Fase VIII quedan **completadas técnicamente, pendientes de aceptación formal**. No se inicia ningún desarrollo posterior a B40.6.

## 9. Historial

- **1.0 — 2026-12-06 — B40.6:** matriz de 40 requisitos, 16 informes, 4 contratos, presupuestos integrados, regresión, desviaciones y conclusión.
