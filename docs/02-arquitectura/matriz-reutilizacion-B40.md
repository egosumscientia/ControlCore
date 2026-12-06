# Matriz de reutilización — B40.0

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Matriz interna de reutilización y procedencia para reportes e históricos
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal (DEC-B40-001)
**Fase:** Fase VIII — Reportes e históricos operativos
**Bloque:** B40.0 — exclusivamente documental
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito y límite

Esta matriz registra, de forma **interna y trazable**, qué implementaciones propias de makeAutomatic se evaluaron para B40, qué parte es efectivamente reutilizable, qué adaptación requiere y qué incompatibilidades o ausencias se demostraron. No es documentación de producto: los nombres de repositorios, rutas, commits, checksums y vocabulario de origen **no se trasladan** a código, contratos, UI ni documentación de usuario de ControlCore.

La reutilización efectiva es la estrategia preferente. Se reimplementa solo lo técnicamente incompatible y se desarrolla solo lo ausente. B40.0 no copia código; define el inventario y las reglas para B40.1–B40.6.

## 2. Método

1. Se consultaron en modo de solo lectura las ramas `main` de los repositorios de origen, sin modificarlos, sin crear ramas, sin commits y sin push.
2. Se verificó el commit de cada repositorio con `git rev-parse HEAD`.
3. Se inspeccionaron selectivamente los archivos indicados y se calculó SHA-256 sobre el contenido consultado.
4. Se clasificó cada artefacto según la leyenda de §3.
5. Se identificaron incompatibilidades de modelo de datos, vocabulario, autenticación, persistencia y dominio.
6. Se asignó cada reutilización a una etapa B40 y a una regla de adaptación.

La verificación se realizó el 2026-12-06. Los checksums corresponden a los archivos consultados en los commits indicados; no son checksums de una futura copia adaptada.

## 3. Leyenda de clasificación

| Clase | Significado |
|---|---|
| **R** | Reutilización directa de un módulo con adaptación mínima de nombres y configuración |
| **A** | Adaptación: el algoritmo o patrón es reutilizable, pero el modelo de datos, vocabulario o contrato debe reescribirse |
| **P** | Reutilización de patrón de diseño, sin copia literal de código |
| **N** | Desarrollo nuevo: la capacidad no existe o la incompatibilidad es total |
| **X** | No reutilizable para B40: dominio, seguridad o dependencia incompatible |

## 4. Líneas base de origen

| Origen interno | Repositorio | Rama | Commit verificado | Fecha de consulta |
|---|---|---|---|---|
| Monitoreo energético | `egosumscientia/SmartEnergy` | `main` | `cc435064561c94b1fea4bf83a392b29456ab933e` | 2026-12-06 |
| Históricos textiles | `egosumscientia/ControlTextile` | `main` | `4a13c697fd22c22b4bf126a0d85253fd1abf6836` | 2026-12-06 |
| Informes operativos | `egosumscientia/FactoryTwin` | `main` | `8dfcb961c22fffa1cc6a8b27775c72cd6b084987` | 2026-12-06 |

Los tres repositorios se consultaron con clonación superficial y `sparse-checkout` en un directorio temporal externo. No se modificó su contenido, rama, configuración ni historial.

## 5. Inventario — monitoreo energético

Commit `cc435064561c94b1fea4bf83a392b29456ab933e`.

| Ruta consultada | SHA-256 | Capacidad verificada | Clase | Adaptación / decisión | Etapa |
|---|---|---|---|---|---|
| `smartenergy/application/report_contract.py` | `374d15352ca1242357f3247420ce76501405e06497c1421ced7fb32cf8d06dc9` | Esquema, validación, canonicalización, `report_id`, `content_hash`, decimales como cadenas | A | Adaptar a `controlcore.report/1`; conservar el motor de validación y la exclusión del hash semántico; reemplazar familias y vocabulario | B40.2 |
| `smartenergy/application/reporting.py` | `2cae2518a4fcd21108ef0bf61111791bf32ccb09cd3b780d74b4aeaa427d5ad0` | Composición de secciones, estados, cobertura, procedencia, catálogo y `build_report` | A | Adaptar a familias R-OPE/R-MAG/R-ALR/R-MNT/R-ACT/R-SIM; inyectar fuente ControlCore; no copiar familias energéticas | B40.2 |
| `smartenergy/analysis/report_aggregation.py` | `73f6b89276ab4a50aadf4923881581a19eeed12ae52f2cff476f249f6ccd0ccb` | Cubos temporales, métodos de agregación, cobertura, peor calidad, comparación, decimales exactos | A | Copia adaptada; mantener `Decimal` y métodos; adaptar nombres y unidades; no añadir fórmulas eléctricas nuevas | B40.2 |
| `smartenergy/analysis/historical_integrity.py` | `9fcb878244a07fac0e4eac182280c68e435664868640e1cf4fa411dc50256855` | Revisiones, referencias de entrada, dominios, verificación e inconsistencias históricas | A | Reutilizar conceptos de reconstrucción y referencias; adaptar a sesiones, muestras y revisiones de ControlCore | B40.1/B40.2 |
| `smartenergy/infrastructure/reporting/queries.py` | `5ab56162f9333ab35ec1433d31cbd86369c4627914b53f7aa29788bb95e94b2f` | Paginación por cursor, límites, filtros por período/alcance, consultas de resultados y observaciones | A | Adaptar a `history_sample`, `history_state_interval` y PostgreSQL de ControlCore; conservar keyset y límites | B40.1/B40.2 |
| `smartenergy/infrastructure/reporting/detail.py` | `badfa14a310b7ac809268a2e12ed9b4fc7e6c96798cf55c53052fd26c044d691` | Detalle estructurado, hash e identidad de detalle | A | Reutilizar patrón; adaptar a hallazgos y eventos de ControlCore | B40.2 |
| `smartenergy/infrastructure/reporting/export_csv.py` | `6257e2d4577103be0c7917c69644cd439208066a546570fc5ccf26a691c29c06` | CSV determinista, columnas de contrato, manifiesto, ZIP, SHA-256, escape de fórmulas | A | Copia adaptada; columnas industriales; conservar `_safe` y manifiesto; ajustar a `controlcore.report.export/1` | B40.4 |
| `smartenergy/infrastructure/reporting/export_pdf.py` | `1651e50c1362b105b789623879e2ccc8c4fedbccf0d04e755ca4619701da79ff` | PDF ReportLab: portada, resumen, secciones, tablas, gráficas, cabecera/pie, fuentes, modo invariante | A | Copia adaptada; identidad ControlCore/makeAutomatic; dependencia ReportLab a aprobar; no copiar marca ni textos | B40.4 |
| `smartenergy/infrastructure/reporting/archive.py` | `36d2ccb55a324517b37aec3a903b018434a81599302421d9088d4393ca79289b` | Archivo, revisiones, artefactos, retención, auditoría y programación | A | Adaptar a `report_document`/`report_export` y a la auditoría B17/B18; sin daemon residente | B40.4/B40.6 |
| `smartenergy/infrastructure/reporting/tables.py` | `5fa541b180c770843f008bcae0eaeb3f9648c1385631f2bf2d4edbc86aacf7e0` | Tablas y filas de exportación | P | Reutilizar patrón de tablas tipadas; adaptar a columnas industriales | B40.4 |
| `smartenergy/infrastructure/reporting/source.py` | `e002a0b0da74a09629850c1e986d7bad18ec57f8bc5ae728c3354e542be094d5` | Fuente de solo lectura para composición | A | Adaptar a las fuentes de ControlCore (runtime, B18, B39) | B40.2 |
| `smartenergy/infrastructure/reporting/__init__.py` | `a459f2338651304e842faa2e77cec6c66abc018fe671b06039ce250e97601432` | Exportación de módulos | P | Solo estructura; no requiere copia | B40.4 |
| `smartenergy/interfaces/api/report_routes.py` | `5f52d9b85657cd3e8e87b4e4d9553636c2ab6b0a32bb8070b1245a2c050aeaac` | Rutas de catálogo, informe, exportación, archivo; validación y errores | A | Adaptar a FastAPI/roles/envolvente de ControlCore; no copiar rutas ni nombres | B40.2/B40.4 |
| `frontend/js/reports.js` | `64180ecbd1935f7f40f92704f10e25b9e2987555ac7cfe49b6cfc4782cec9eb8` | Vista de informes, filtros, secciones, exportación | A | Reimplementar en React/TypeScript con componentes existentes; reutilizar patrón de interacción | B40.3 |
| `frontend/css/reports.css` | `c07acffa2374f3f15a1bf0b2e9c8ed2772eb8204dd3b6b7a5f1415410fd3a7bb` | Estilos de informes y accesibilidad | P | Reutilizar patrón visual; adaptar tokens y estilo ControlCore | B40.3 |
| `docs/smartenergy/reportes/arquitectura-P02.md` | `3c5aaf311be62ab25db1382f4282a9184812c83b75e8153ac67d0d5717cf6a79` | Arquitectura, principios, contrato, límites y presupuestos | P | Referencia de diseño; no se copia texto ni vocabulario | B40.0 |
| `docs/smartenergy/reportes/validacion-reportlab-I01.md` | `9870ec6865b45a30a1b6a023e8479cb63eb3e6dbca78ced27f4d42bb8742145c` | Validación de ReportLab, versiones y límites | P | Referencia para B40.4; verificar versión y licencia antes de incorporar | B40.4 |

### 5.1. Evaluación del origen energético

**Reutilizable:** motor de contrato, agregación determinista, consultas paginadas, CSV/ZIP, PDF ReportLab, archivo y vista de informes.

**Incompatibilidad demostrada:** las familias R01–R18, magnitudes eléctricas de potencia calidad de energía, tablas y textos pertenecen al dominio energético y no se trasladan. El contrato `smartenergy.report/1` no se conserva: B40 define `controlcore.report/1`.

**Ausencia:** no incluye históricos de estados de motor, sesiones de simulación, alarmas/protecciones de ControlCore, identidad espacial B39 ni indicadores de marcha/parada de accionamientos.

## 6. Inventario — históricos textiles

Commit `4a13c697fd22c22b4bf126a0d85253fd1abf6836`.

| Ruta consultada | SHA-256 | Capacidad verificada | Clase | Adaptación / decisión | Etapa |
|---|---|---|---|---|---|
| `app/history_read.py` | `adae8527e0587a812c3aa996c8ab2171203331108d25c2aa9f836ce9b495b8b0` | Condiciones de consulta por período, solapamiento, filtros y validación de tipos de evento | A | Adaptar a muestras, estados y eventos de ControlCore; conservar el patrón de condiciones y límites | B40.1/B40.2 |
| `app/event_history.py` | `bc0479ff042c62b08cd2f13df3a383cf473a162f88c1be348a03d83ff43a1b8e` | Presupuesto de filas, agregación de eventos, error por exceso y trabajo acotado | A | Adaptar a eventos B18 y a los límites de B40; conservar el presupuesto explícito | B40.2 |
| `app/telemetry_repository.py` | `bb5b170c020ec42d654b4d9be1494f73e7eb40267e691fbf918f2d7602bb8e16` | Inserción por lotes, persistencia de pulsos y latidos, invalidación de observaciones | A | Adaptar a `history_sample` y `history_state_interval`; no copiar tablas ni dominio textil | B40.1 |
| `app/storage_retention.py` | `43fa55067cb6d0b1c79866fb42d1478d86223659e4f77df7432c7879b5d3db44` | Políticas, control global, cursores, archivo verificado, evidencia y anomalías | A | Reutilizar patrón de retención y archivo verificado; adaptar categorías y tablas | B40.1 |
| `app/storage_partitioning.py` | `8335c09750468626cbbc54c188f89451fef71ee9cedd8feb5f88e06fdbed4471` | Particionado por rangos, verificación de límites, guards y reversión; sin borrado directo | A | Reutilizar patrón cuando el volumen lo justifique; adaptar a series temporales | B40.1 |
| `frontend/js/views/analysis-export.js` | `61484e882e461dc0c54373f2d54c80a789ab6551833d4025b38da938a1684540` | Exportación CSV con escape de fórmulas, PDF de cliente, etiquetas y cobertura | P | Reutilizar patrón de escape, etiquetas y PDF; reimplementar en React/TypeScript | B40.3/B40.4 |
| `docs/arquitectura/historicos-contrato.md` | `5e1264f289b1c06ccdf3ee220e9ab1fa152cc47a3f0260430f6775cd081a327e` | Contrato de consulta, paginación, filtros, exportación y límites | P | Referencia de diseño; adaptar semántica temporal y vocabulario | B40.0 |
| `docs/arquitectura/historicos-escalabilidad.md` | `c0e285b1770c12ae279cf5cbbe1d846a0a23e5c1e627e49e6d019bb34a31e2ce` | Estrategia de escalabilidad, proyecciones, retención y activación | P | Referencia; no copiar umbrales ni dominio textil | B40.1 |
| `docs/operacion/historicos-y-reportes.md` | `162cd3c3be8444985f5eb7fba7231f15ae041d2bfc2e0ce15094c2bd96d3dd14` | Uso operativo, límites y estados | P | Referencia de experiencia; adaptar a ControlCore | B40.3 |

### 6.1. Evaluación del origen textil

**Reutilizable:** patrón de consultas con presupuesto, inserción por lotes, retención con archivo verificado, particionado por rangos, escape de fórmulas y exportación de cliente.

**Incompatibilidad demostrada:** el modelo de paradas, motivos, confianza, producción, lotes, materiales y turnos pertenece al dominio textil. Las tablas, vistas, políticas y textos no se trasladan.

**Ausencia:** no incluye estados de accionamiento, familias de motor, protecciones de ControlCore, sesiones de simulación ni identidad espacial B39.

## 7. Inventario — informes operativos

Commit `8dfcb961c22fffa1cc6a8b27775c72cd6b084987`.

| Ruta consultada | SHA-256 | Capacidad verificada | Clase | Adaptación / decisión | Etapa |
|---|---|---|---|---|---|
| `factorytwin/applications/api/operational_reports.py` | `591917f66b4d5f46c20f865ca152efb2d9a05300698a611ea80f7301b2a70bd9` | Catálogo de informes, indicadores, tablas por turno/máquina, disponibilidad, paradas y comparación | A | Reutilizar patrón de composición; adaptar a estados y magnitudes de ControlCore; no copiar dominio textil | B40.2 |
| `factorytwin/applications/api/operational_exports.py` | `2d7086478b874a1a9e14ee74dbe85c9c1d65e49f092b27522f280a577d101f88` | CSV/ZIP, XLSX, PDF comercial, gráficos, formato y nombres de archivo | A | Reutilizar patrón CSV/PDF y formato; XLSX queda fuera de alcance; adaptar identidad y límites | B40.4 |
| `factorytwin/applications/api/simulation_reports.py` | `524cfdbb8971e368e4d6a58f4a122eaf8810f28d240ee80649b8a7f3be837cab` | Informe de simulación, métricas, metadatos y render CSV/PDF | A | Adaptar a escenarios B12/B21 y a `data_mode=simulado` | B40.5 |
| `factorytwin/applications/web/src/simulation/report-format.ts` | `3bfb1b6a0aded21c7c38b277a7e9d59c5676c313b00fdc9e130b2dec3d88b0e1` | Formato de celdas, unidades, porcentajes, duraciones, tonos de estado | P | Reutilizar patrón; localización es-CO; adaptar unidades SI | B40.3 |
| `factorytwin/applications/web/src/simulation/report-view.tsx` | `8663b476d43ec3afb7beb9d8e0b1fe1cfc3d27b7480ba59b2ed0535cb8b300d2` | Vista de informe, KPI, gráficas, tablas y paginación | P | Reimplementar con componentes React de ControlCore; reutilizar patrón de presentación | B40.3 |
| `docs/requisitos/informes-operativos-textiles.md` | `530e2fca2436c80a58ad152759bc199f1db4e27889079727a737072d43d10101` | Catálogo de siete informes, exportación y aceptación comercial | P | Referencia de catálogo y lenguaje operativo; no copiar informes textiles | B40.0 |

### 7.1. Evaluación del origen de informes

**Reutilizable:** patrón de catálogo, composición por turno/máquina, CSV/ZIP, PDF comercial, formato de presentación y estructura de vista.

**Incompatibilidad demostrada:** las jornadas simuladas, órdenes, lotes, materiales, calidad textil y comparación What-if pertenecen al dominio textil. XLSX no forma parte del alcance B40.0.

**Ausencia:** no incluye estados de motor, protecciones, familias de accionamiento, identidad espacial B39 ni históricos PostgreSQL de ControlCore.

## 8. Consolidado de reutilización

| Capacidad B40 | Origen principal | Clase | Etapa |
|---|---|---|---|
| Contrato, validación y canonicalización | Energético | A | B40.2 |
| Agregación determinista y cobertura | Energético | A | B40.2 |
| Consultas históricas y paginación | Energético + textil | A | B40.1/B40.2 |
| Inserción por lotes y telemetría | Textil | A | B40.1 |
| Retención, archivo y particionado | Textil + energético | A | B40.1 |
| Composición de informes operativos | Energético + informes | A | B40.2 |
| CSV/ZIP determinista y escape de fórmulas | Energético + informes | A | B40.4 |
| PDF ReportLab y presentación comercial | Energético + informes | A | B40.4 |
| Vista de informes y formato de presentación | Energético + informes | P | B40.3 |
| Escenarios simulados | Informes | A | B40.5 |
| Históricos de estados y sesiones de ControlCore | — | N | B40.1 |
| Indicadores de marcha, parada y disponibilidad | — | N | B40.2 |
| Alarmas, protecciones y recuperación de B18 | ControlCore | N/P | B40.2 |
| Identidad espacial B39 | ControlCore | N/P | B40.5 |
| Contratos `controlcore.*` | — | N | B40.2 |

## 9. Incompatibilidades demostradas

| Incompatibilidad | Evidencia | Consecuencia |
|---|---|---|
| Contratos y vocabulario de origen | Los tres orígenes usan literales y familias propias; el energético usa `smartenergy.report/1` | No se copian contratos; B40 define `controlcore.*` |
| Modelo de datos distinto | El textil usa paradas/motivos/confianza; el energético usa RES/OBS; ControlCore usa estados, muestras y eventos B18 | Se adapta la infraestructura, no el modelo |
| Autenticación y roles distintos | Los orígenes tienen sus propios usuarios y permisos | B40 usa `api/security.py` y `require_role()` |
| Persistencia distinta | Tablas, migraciones y nombres de esquema propios | B40 define tablas aditivas propias |
| Dominio físico distinto | Familias y magnitudes específicas de cada producto | B40 usa catálogo B7/B22/B39 |
| Dependencia PDF no instalada | `api/requirements.txt` no incluye ReportLab | B40.4 debe aprobar e incorporar la dependencia |
| XLSX fuera de alcance | El origen de informes usa XLSX; el mandato B40 pide CSV/PDF | XLSX no se implementa en B40.0 |

## 10. Capacidades ausentes que se desarrollan nuevas

- Adquisición desacoplada con cola acotada y descarte visible.
- Modelo temporal doble y dominio de reloj.
- Sesiones de operación y simulación con semilla.
- Proyección de estados y alarmas de ControlCore.
- Indicadores de disponibilidad, marcha, parada, arranque y ciclos.
- Fórmulas y condiciones de validez de magnitudes de accionamiento.
- Contratos `controlcore.history/1`, `controlcore.report/1`, `controlcore.report.template/1` y `controlcore.report.export/1`.
- Sección React/TypeScript «Reportes e históricos».
- Integración con identidad espacial B39 y escenarios B12/B21.
- Pruebas de no bloqueo, cobertura, calidad, exportación y seguridad.

## 11. Reglas de incorporación

1. **Copia con procedencia.** Cada archivo adaptado conserva un registro interno con origen, commit, ruta, SHA-256, titularidad y fecha.
2. **Renombrado completo.** No se conservan nombres de producto, módulos, clases, constantes, eventos, CSS, literales ni contratos del origen.
3. **Contratos propios.** Los validadores se adaptan a `controlcore.*`; ningún contrato de origen se conserva.
4. **Dominio inyectado.** Magnitudes, familias, estados, eventos, permisos y catálogo se inyectan desde ControlCore.
5. **Sin dependencias cruzadas.** No se usan submódulos, paquetes remotos, `import` entre repositorios ni rutas externas.
6. **Pruebas de caracterización.** Antes de adaptar se captura el comportamiento; después se compara. Todo cambio es intencional y documentado.
7. **Sin duplicación.** No se copian tablas, eventos, alarmas, configuración, identidad ni catálogo existentes.
8. **Licencia.** El titular es makeAutomatic y no hay avisos de terceros en los módulos verificados. Cualquier activo de terceros exige revisión legal y atribución.

## 12. Verificación y evidencia

| Verificación | Resultado |
|---|---|
| Repositorios consultados sin modificación | Sí; solo lectura, clonación temporal |
| Commits verificados | Sí; los tres commits registrados en §4 |
| Checksums calculados | Sí; SHA-256 de cada archivo consultado |
| Código copiado en B40.0 | No |
| Contratos de origen trasladados al producto | No |
| Dependencias nuevas incorporadas | No |
| Actividades físicas | No |
| Modificaciones en repositorios de origen | No |

## 13. Riesgos de reutilización

| Riesgo | Mitigación |
|---|---|
| Copia sin adaptación que conserva vocabulario de origen | Renombrado completo y revisión en B40.1–B40.6 |
| Duplicación de eventos, alarmas o identidad | Fuentes únicas B17/B18/B39; pruebas de no duplicación |
| Dependencia PDF no aprobada | Aprobación explícita en B40.4; versión fijada |
| Divergencia entre UI y exportación | Documento canónico único y reconciliación |
| Complejidad importada innecesaria | KISS/DRY/YAGNI; solo se adapta lo que aporta capacidad |
| Pérdida de trazabilidad de procedencia | Registro interno con commit y SHA-256 |

## 14. Historial

- **1.0 — 2026-12-06 — B40.0:** matriz interna de reutilización con tres orígenes, commits, checksums, clasificación, consolidado, incompatibilidades, ausencias y reglas de incorporación. Sin código copiado ni modificaciones en repositorios de origen.
