# Validación B40.2 — Consultas, estadísticas e indicadores

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B40.2
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B40.2 implementa los contratos de informe, el motor determinista de consultas y estadísticas, los 16 informes del catálogo, las comparaciones, la cobertura, la calidad y la API de previsualización y archivo. No crea comandos ni modifica el núcleo.

## 2. Implementación

| Componente | Archivo | Responsabilidad |
|---|---|---|
| Contrato | `api/report_contract.py` | `controlcore.report/1`, catálogo, plantillas, identidad, hash y validación |
| Motor | `api/report_engine.py` | Consultas, estadísticas, fórmulas, secciones y 16 informes |
| Persistencia | `api/history_store.py` | Estadísticas, series, pares potencia-tensión, estados y eventos |
| API | `api/main.py` | `/api/v1/reports/catalog`, `/templates`, `/preview`, `/archive` |

## 3. Cobertura de informes

Los 16 informes se construyen desde el mismo documento canónico:

- Operación: R-OPE-01 a R-OPE-04.
- Magnitudes: R-MAG-01 a R-MAG-04.
- Alarmas: R-ALR-01 y R-ALR-02.
- Mantenimiento: R-MNT-01.
- Activos: R-ACT-01, R-ACT-02 y R-ACT-03.
- Simulación: R-SIM-01 y R-SIM-02.

Cada sección declara estado, métricas, calidad, cobertura, fuentes, limitaciones y, cuando aplica, series, tablas y hallazgos. R-OPE-04 y R-MAG-04 son condicionales: publican `no_disponible` si falta la fuente de ciclos o no existen pares válidos de tensión y corriente.

## 4. Fórmulas y validez verificadas

| Indicador | Verificación |
|---|---|
| Tiempo observado/marcha/detenido/fuera de servicio | Intervalos recortados al período; sin inferir huecos |
| Disponibilidad operativa | `marcha / (marcha + detenido)`; denominador > 0; no es producción ni OEE |
| Arranques/paradas | Transiciones válidas `READY/ENABLED → RUNNING` y `RUNNING → STOPPING/FAULT` |
| Estadísticos | Conteo, mínimo, máximo, media y p95 sobre muestras `valid` |
| Potencia | `P = V · I` solo con pares válidos y contemporáneos |
| Energía | Integración de potencia sobre intervalos contiguos ≤ 5 s; sin extrapolación |
| Alarmas | Activaciones, reconocimientos y resoluciones de B18; reconocida no es resuelta |
| MTBF | Marcha / fallas registradas; MTTR no disponible sin duración verificable |

Las muestras `stale`, `invalid` y `absent` se cuentan y excluyen de los estadísticos; no se convierten en cero. Los datos simulados se marcan y no se presentan como físicos.

## 5. Pruebas ejecutadas

| Prueba | Resultado |
|---|---|
| `api/tests/test_reports.py` — catálogo, 16 informes, determinismo, permisos, período inválido y archivo | 3 superadas |
| `api/tests/test_reporting_postgres.py` — estadísticas, series, potencia y archivo sobre PostgreSQL real | 2 superadas |
| `api/run_reporting_postgres_test.sh` — PostgreSQL 18.7 aislado con UTF-8 | Ejecutado |
| Regresión API, históricos y espacial | 20 superadas |

La prueba de determinismo compara dos generaciones del mismo informe: `report_id` y `content_hash` coinciden aunque cambie `generated_at`. La prueba PostgreSQL ejecuta las consultas SQL de estadísticos, series y pares de potencia.

## 6. Exactitud observada en el escenario de prueba

Con 60 minutos de historia, 30 minutos en marcha, 5 en parada y 15 fuera de servicio, el informe R-OPE-01 devuelve 3.600 s observados, 1.800 s en marcha, 300 s detenido, 900 s fuera de servicio, un arranque y una parada. R-OPE-02 devuelve 85,71 % de disponibilidad y 100 % de cobertura. R-MAG-01 devuelve media 12,5 A y 48 V. R-MAG-04 devuelve 600 W de potencia media con los pares sembrados.

## 7. Desviaciones y límites

- R-OPE-04 depende de una fuente de ciclos que ControlCore todavía no expone; se declara `no_disponible`.
- R-MAG-04 solo publica potencia/energía con pares válidos y contemporáneos; no inventa factor de potencia ni magnitudes AC.
- MTTR se declara no disponible sin duración de reparación verificable.
- La comparación de escenarios usa las sesiones registradas; si faltan condiciones, se declara incompleta.
- La UI, CSV y PDF se implementan en B40.3/B40.4.
- No se declara seguridad, PL/SIL ni aptitud industrial.

## 8. Conclusión

B40.2 queda **completado técnicamente, pendiente de aceptación formal**. Los 16 informes se construyen con fórmulas, unidades, cobertura y validez declaradas; el documento es determinista y se archiva como revisión inmutable.

## 9. Historial

- **1.0 — 2026-12-06 — B40.2:** contratos, motor, 16 informes, estadísticas, comparaciones, API y pruebas.
- **1.1 — 2026-12-07 — IV-C:** cuantiles por interpolación lineal equivalente a `percentile_cont`; emparejamiento tensión-corriente por sesión+equipo+eje+instante; integración de energía por serie; cobertura de exposición y cobertura cronológica por unión. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-c`.

**Actualización IV-C:** para `[0,100]`, P95 en memoria y PostgreSQL es 95. Dos series de 1 s con 20 W y 30 W suman 50/3600 Wh; el emparejamiento anterior podía cruzar sesiones. Dos activos observados simultáneamente media ventana dan cobertura de exposición y cronológica del 50 %, no del 100 %. La energía sin intervalos válidos se publica como indeterminada, no como cero. La equivalencia memoria/PostgreSQL se verificó en base aislada con `test_ivc_quantiles_and_power_identity_match_memory_and_postgres`.
