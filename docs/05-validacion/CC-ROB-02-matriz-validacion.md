# CC-ROB-03 — Matriz de validación y trazabilidad individual

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Programa:** CC-ROB-03 — Validación final y cierre técnico de robustez
**Referencia inicial:** `2cc3fa4`
**Fecha:** 2026-12-28
**Inventario base:** `CC-ROB-02-inventario-entradas.md` reconciliado a **1585 entradas individuales**

## 1. Auditoría del inventario y conciliación de conteos

Se verificó que todos los identificadores son únicos (`1585/1585`) y que cada entrada tiene clasificación de capa y campo/operación. Se expandieron las 84 filas compuestas de contrato a campos atómicos; se corrigió el conteo Pydantic con herencia real (`58` modelos, `138` campos) y se sustituyó la extracción UI por controles de entrada/acción por vista/panel (`390`).

| Categoría | CC-ROB-02 | CC-ROB-03 | Diferencia | Motivo |
|---|---|---|---|---|
| UI | 244 | 390 | +146 | Exclusión de etiquetas de región/aria; campos por panel/vista y 47 parámetros UI B43 individualizados |
| API rutas | 156 | 156 | 0 | Sin cambio (156 operaciones, incluido WebSocket) |
| API campos Pydantic | 130 | 138 | +8 | 58 modelos runtime (incluye herencia de ReportExportRequest y SpatialReportExportRequest) |
| ENV | 12 | 12 | 0 | Sin cambio |
| B41 | 41 | 53 | +12 | Expansión de 4 filas compuestas |
| B42 | 56 | 66 | +10 | Expansión de 4 filas compuestas y 19 campos de retención individualizados |
| B43 | 98 | 113 | +15 | Expansión de 8 filas compuestas |
| B44 | 37 | 58 | +21 | Expansión de 10 filas compuestas |
| B45 | 29 | 57 | +28 | Expansión de 11 filas compuestas |
| B46 | 27 | 49 | +22 | Expansión de 12 filas compuestas |
| B39 | 21 | 122 | +101 | Expansión de 16 filas compuestas en campos atómicos de documento/catálogo |
| B40 | 14 | 86 | +72 | Expansión de 13 filas compuestas en campos atómicos de históricos/informes |
| B47 | 11 | 15 | +4 | Expansión de 3 filas compuestas |
| CFG / FAM / NAT / DB | 0.0012959123222748815 | 0.0012959123222748815 | 0 | Conteos verificados contra fuente |
| **Total** | **1146** | **1585** | **+439** | **Diferencia completamente explicada: +285 contratos, +8 Pydantic, +146 UI** |

La cifra **100 %** de cobertura se refiere a estas **1585 entradas individuales** y a las restricciones aplicables del código/contrato; no es garantía absoluta ni validación física.

## 2. Campaña y evidencias

| Evidencia | Resultado | Uso |
|---|---|---|
| API no PostgreSQL (CC-ROB-03, `3500789`) | **236 passed, 30 skipped, 0 failed** | Evidencia base reutilizada para capas sin cambio; CC-ROB-04 revalidó **152 pruebas focalizadas únicas** en suites afectadas |
| Pruebas focalizadas CC-ROB-04 (`test_engineering_*`, `test_robustness*`, portafolio) | **152 passed únicos** (56 en `test_robustness_inventory` + `test_robustness_final` 11) | Admisión, dominios de signo, capas decimales y preservación de valores pequeños |
| PostgreSQL aislado por suite | **42 passed, 0 failed** | 30 omitidas recuperadas 30/30 + 12 adicionales; `test_engineering_postgres.py` re-ejecutado aislado tras CC-ROB-04: 1 passed (mismo total, sin duplicar) |
| C++ focalizado vigente | **test_input_robustness 4/22; test_integration_link 10/126** | Evidencia B-01-C/CC-ROB-01R; sin cambios C++ |
| Extensión pybind y binarios | `verify_extension()` conforme; digest `3a0c769f…`; binarios `test_input_robustness`/`test_integration_link` posteriores a cabeceras | Identidad verificada antes de E2E |
| UI Vitest | **127 passed** | Reutilizada; sin cambios UI |
| E2E completa (15 specs, Chrome real aislado) | **22/24 passed** + focalizada **3/3** → **24/24 conciliadas** | Única ejecución completa autorizada; detalle en §2.1 |
| E2E focalizadas previas | **10/10** | Vistas/flujos intervenidos; se reutiliza como evidencia complementaria |

### 2.1 Resultado E2E completa

Se ejecutó una única vez la suite E2E completa de 15 especificaciones (24 pruebas) en Chrome real, con instancia aislada en `127.0.0.1:8765` y PostgreSQL temporal en base exclusiva; la instancia del propietario en puerto 8000 no fue tocada. Antes de iniciar se verificó `verify_extension()` (digest `3a0c769f…`) y que los binarios C++ focalizados fueran posteriores a las cabeceras.

**Resultado inicial: 22 passed, 2 failed (24 tests, 1.8 min).**
- `panels.spec.ts:4`: `getByRole("button", { name: "Propiedades" })` resolvió 2 botones por colisión de subcadena con `aria-label="Plegar propiedades"`. Es un defecto de localizador del arnés, no de comportamiento; se fijó `exact: true` en los botones del toolbar sin cambiar expectativas.
- `technician-config-audit.spec.ts:4`: el backend rechazó el cambio con `state does not allow change` porque `family-flow` dejó el banco en ENABLED en la misma instancia; el comportamiento del producto es correcto. Se añadió `ensureReady(...)` al setup del test (aislamiento de estado), sin cambiar expectativas ni tolerancias ni producto.

**Revalidación focalizada posterior:** `panels.spec.ts` 2/2 y `technician-config-audit.spec.ts` 1/1 → **3 passed**. No se relanzó la suite completa por respetar la autorización de ejecución única; la evidencia completa inicial y la revalidación focalizada quedan registradas. **Conciliación CC-ROB-04:** los 22 casos aprobados en la ejecución completa más los 2 casos fallidos por arnés (ambos specs) revalidados en focalizada 3/3 cubren la unión de **24/24 casos E2E** sin duplicar conteo.

## 3. Matriz de validación por capas (entradas individuales en §6)

| Capa / categoría | IDs individuales | N | Validación individual | Validación cruzada/estado | Evidencia y cobertura |
|---|---|---|---|---|---|
| UI ocho vistas | UI-001..UI-390 | 390 | Parseo/validación local por campo, bloqueo de órdenes inválidas, estados de formulario | Contrato API, roles, referencias proyecto/espacio, E2E Chrome | Vitest 127 + E2E completa + focalizadas; D+I+E |
| API rutas | API-R001..API-R156 | 156 | Autenticación/rol, cuerpo límite, Pydantic, handler y servicio | Referencias, estados, atomicidad, códigos 4xx y transacciones | API 236/30 omitidas + focalizadas; D+I+E* |
| API campos Pydantic | API-F001..API-F138 | 138 | Tipos, literales, límites y defaults de 58 modelos | Reglas de servicio/contrato y autoridades | API + inventario/final; D+I+E* |
| ENV común | ENV-01..ENV-12 | 12 | Hash SHA-256, revisión, estados, autoría y procedencia | Inmutabilidad y enlaces entre revisiones | API + PG; D+I+E |
| B41 Proyecto | B41-01..B41-53 | 53 | Esquema, IDs, timezones, referencias y colecciones | Alcance/instalación/equipo, ciclos, B22/B17/B39 | Proyectos + F-08 + PG; D+I+E |
| B42 Dimensionamiento | B42-01..B42-66 | 66 | Unidades, dominios físicos, térmica, opcionales y correlaciones | Inercia reflejada, potencia/par, selección y sensibilidad | Sizing + robustness + inventario; D+I+E |
| B43 Aplicaciones | B43-01..B43-113 | 113 | Ocho esquemas, opcionales, ejes/relaciones, envolvente y binding | Leyes de carga, simulación, multieje y B15 | Aplicaciones + multieje + final sign; D+I+E |
| B44 Sintonización | B44-01..B44-58 | 58 | Estudio, planta, experimento, algoritmo, convergencia y resultados | Límites B15/aplicación, margen, aplicación B17, presupuesto | Tuning + robustness + final budget/decimal; D+I+E |
| B45 Secuencias | B45-01..B45-57 | 57 | Interfaz, etapas, acciones, transiciones, expresiones, ramas y timing | Acciones↔salidas, profundidad/nodos, L2/L3 y estado seguro | Secuencias + L2 + robustness + final; D+I+E |
| B46 Puesta en marcha | B46-01..B46-49 | 49 | Protocolo, casos, setup/steps, simulación primer orden/núcleo | Catálogo B7/B9, presupuesto, fallas, veredicto e informe | Commissioning + robustness + final budget; D+I+E |
| B39 Espacio | B39-01..B39-122 | 122 | Documento, marcos, colocaciones, capas, rutas, vínculos, relaciones y catálogo | Referencias, conflictos visuales, bundle y UI estación | Spatial + B47 + robustness + PG + E2E; D+I+E |
| B40 Históricos/informes | B40-01..B40-86 | 86 | Muestras, período, consultas, informes, métricas y exportación | Rango/timezone, cobertura, fuentes, hash y SQL | Historia/informes + robustness + PG 42; D+I+E |
| B47 Portafolio | B47-01..B47-15 | 15 | 8 códigos, instalación, simulación, clon y restauración | Documentos B39/B41–B46, persistencia y restauración | Portfolio + PG B47; D+I+E |
| CFG B17 | CFG-01..CFG-35 | 35 | Rango/finitud/clave conocida y criticidad | Aplicación atómica B17 y auditoría | test_config + API + PG; D+I+E |
| FAM B7/B9 | FAM-01..FAM-16 | 16 | Catálogo de 7 familias/16 variantes y referencia finita | Selección/bench/API/E2E | test_family_runtime/integration_link + E2E; D+I+E |
| NAT nativas | NAT-01..NAT-08 | 8 | Guardias isfinite, catálogo, estado seguro y digest | Integración C++/pybind y reproducibilidad | C++ focalizado + build identity; D+I+E |
| DB PostgreSQL | DB-0001..DB-0211 | 211 | Columnas, CHECK, FK, triggers y migraciones con checksum | Transacciones, cadena de auditoría y restauración | PG aislado 42; D+I+E |

`D`=documental/contrato; `I`=inspección de código/validador; `E`=experimental. `E*` indica evidencia compartida por mecanismo uniforme demostrado (Pydantic/middleware/validadores comunes), detallada por ID en §6.

## 4. Validaciones cruzadas
| Cruce | Regla | Evidencia | Resultado |
|---|---|---|---|
| UI↔API↔contrato | Entradas de UI llegan como strings/objetos a modelos y validadores de contrato; rechazo local y servidor | Vitest 127; API 236; E2E completa; robustness | Conforme en flujos ejercitados |
| B41↔referencias externas | Proyecto/instalación/equipo vinculan B17/B22/B39; ciclos y alcance verificados | test_engineering_projects; inventario F-08; PG V-A | Conforme |
| B42↔selección/sensibilidad | Incertidumbres, correlaciones y límites no alteran dominio; perturbaciones sin cuantizar a 6 decimales | test_sizing; robustness; F08 IV-C | Conforme |
| B43↔B44/B15 | Envelope de aplicación limita experimento B44; B17 autoriza aplicación; multieje respeta B15 Reversal | test_engineering_applications; tuning; multieje; C++ | Conforme |
| B44↔presupuesto | Admisión compartida tune/validate: 999 999 y 1 000 000 aceptados, 1 000 001 rechazado | test_robustness_final::test_tuning_budget_admission_lower_equal_upper_without_simulation | Conforme |
| B46↔catálogo B7/B9 y presupuesto | Variante real; 999 999 y 1 000 000 muestras admitidas; 1 000 001 rechazada; evidencia/reporte B40 | test_robustness_final::test_commissioning_sample_budget_admission_lower_equal_upper_without_execution | Conforme |
| B45 L2/L3 | L3 max_transitions=65 aceptado; L2 rechaza carga; ambos enclavan seguro | test_robustness_inventory::test_l2_l3...; test_sequence_l2 | Conforme |
| B39↔B47↔B40 | Catálogo/proyecto/portafolio y reporte espacial comparten hashes y referencias | test_spatial_api; test_b47_*; portfolio_*; PG | Conforme |
| Persistencia↔atomicidad | Rechazo no modifica revisión/contenido; PG rollback/auditoría | test_robustness::test_rejected...; PG 42 passed | Conforme |
| Decimales | Interno 28 dígitos/float; persistencia input exacta; presentación 6 lugares; no nulo <5e-7 se conserva exacto; >~1e21 rechazo; digest B44 a precisión completa | `test_decimal_layers...`, `test_nonzero_small_results_and_trace_hash_preserve_precision`, `test_decimal_six_places...` | Conforme (F-09 corregido) |

## 5. Resolución de condiciones pendientes
### A. Presupuesto B44/B46
- Mecanismo: `_check_simulation_budget` (B44) y `_check_sample_budget` (B46), compartidos entre admisión y validación; sin ejecutar un millón de iteraciones.
- Bordes verificados: 999 999 aceptado; 1 000 000 aceptado; 1 000 001 rechazado (`TUNING_VALUE_INVALID` / `COMMISSIONING_CASE_INVALID`).
- Coste: B44 mantiene en memoria una traza de `steps` floats (≈8 MB de punteros + floats Python por 1e6, del orden de decenas de MB, no persistida) y su bucle es lineal; B46 construye `times` y `trace` de hasta 1e6 entradas (≈8+32 MB solo contenedores, más strings/dicts y JSON de evidencia del orden de cientos de MB) y también es lineal. No hay acumulación entre simulaciones, pero el peor caso de B46 puede consumir memoria significativa y tiempo de servidor; se formula como límite operativo, no físico.
- **Restricción computacional formalizada (DEC-ROB-04-001):** «B44/B46 admiten como máximo 1 000 000 de pasos/muestras por simulación (`duration/dt` o `samples`); un valor superior se rechaza explícitamente con `TUNING_VALUE_INVALID` / `COMMISSIONING_CASE_INVALID`, sin truncamiento silencioso; la UI muestra el rechazo en Banner crítico. Es un límite operativo, no físico, y no autoriza operación industrial en tiempo real.» Suficiencia: cubre con holgura los casos funcionales declarados (100 casos B46 en 0,19 s; ajuste B44 típico 26 iteraciones) con coste lineal acotado y sin acumulación entre simulaciones.

### B. Representación decimal y precisión
| Capa | Dónde se aplica | Comportamiento verificado | Evidencia |
|---|---|---|---|
| Cálculo interno | Decimal contexto 28 dígitos; float/Decimal en simulación y C++ double | Sin cuantizar a 6 decimales durante cálculos/decisiones; `_calculate` conserva `torque_total` Decimal no nulo aunque la salida se presente como 0 | `test_decimal_layers...`; F08 IV-C |
| Persistencia | Documentos B41–B46 (inputs deepcopy), históricos `value`/`value_numeric NUMERIC`, informes | Entradas declaradas se conservan verbatim; no se redondean a 6 al persistir; históricos usan NUMERIC | `test_decimal_layers...`; PG 42 |
| Intercambio | Cadenas decimales de entrada/salida y JSON; validación `ensure_representable` | Se rechazan valores no representables (>~1e21) con error de contrato; no se impone cuantización a la entrada | `test_robustness.py`; `decimal_guard.py` |
| Presentación/evidencia | `_fmt`/`_text`/`format_decimal` en B42–B46; trazas/evidencia y `trace_sha256` | Se conservan 6 lugares donde es científicamente adecuado; un no nulo <5e-7 ya no se colapsa a `0` y conserva su decimal exacto; el digest B44 usa precisión decimal completa | `test_decimal_six_places_and_nonzero_subresolution_preservation`; `test_decimal_layers...`; `test_nonzero_small_results_and_trace_hash_preserve_precision` |
- **F-09 corregido (CC-ROB-04):** resultados/trazas no nulos <5e-7 se convertían en `0` y `trace_sha256` B44 podía colisionar entre trayectorias distintas por formatear a 6 lugares. Se corrigió mínimamente `format_decimal` (preserva decimal exacto si cuantizar a 6 daría cero) y el digest B44 (precisión completa). Entradas persistidas, cálculos internos, decisiones y protecciones no se veían afectados. No queda pérdida demostrada en el universo evaluado; la presentación de 6 lugares se conserva en el resto de magnitudes conforme a la convención aprobada.

### C. Dominios físicos B42/B43
| Campo | Decisión técnica | Fundamento de dominio/unidad | Prueba |
|---|---|---|---|
| `static_head_m` | finito con signo (negativo, cero y positivo) | Altura estática como diferencia de niveles en Bernoulli (TH-DOE-HDBK-1012-92, vol. 3, pp. 21–30); aspiración inundada puede producir altura estática neta negativa; el contrato no restringe signo. F-10 corregido | `test_sign_domains_b42_b43_fields` |
| `brake_torque_nm` | ≥0 (cero admitido) | Par de freno como magnitud de frenado en N·m; signo no definido por el contrato | `test_sign_domains...` |
| `stroke_m` | ≥0 (cero admitido) | Carrera como longitud de desplazamiento en m; magnitud no negativa | `test_sign_domains...` |
| `dwell_s` | ≥0 (cero admitido) | Permanencia temporal en s; duración no negativa | `test_sign_domains...` |
| `precision_m` | >0 | Precisión como tolerancia métrica positiva; cero/negativo no representa precisión | `test_sign_domains...` |
| `friction_nm` | ≥0 (cero admitido) | Fricción como par resistente no negativo en la fórmula de posicionamiento `T=J·α+T_f` | `test_sign_domains...`; F01 IV-A |
| `taper` | finito con signo (negativo, cero y positivo admitidos) | Conicidad adimensional; el contrato no fija orientación/signo; cero es cilíndrico | `test_sign_domains...` |
Dominios formalizados en DEC-ROB-04-001. Se admitió la altura estática firmada por fundamento físico autorizado; el resto conserva restricciones no negativas/positivas por definición de magnitud/tiempo/tolerancia (`taper` firmado por convención no fijada). No se inventaron restricciones ni se relajaron sin fundamento.

### D. Severidad D-01/D-14 y procedimiento
| ID | Riesgo potencial | Consecuencia demostrada | Actuación de protecciones | Recomendación al propietario |
|---|---|---|---|---|
| D-01 | Alto si una referencia no finita alcanzara el lazo de posición | Excepción/cambio de modo ante NaN/Inf y paso +Inf; no se demostró movimiento inseguro | Guardias `isfinite` fail-closed en perfil/controlador; `test_input_robustness` 4/22 | **Cerrado técnicamente** (DEC-ROB-04-001): severidad **media-alta**, causas/consecuencias controladas; desviación procedimental histórica preservada en `CC-ROB-01R-dictamen-robustez.md` |
| D-14 | Medio operacional si la UI emitiera orden con referencia 0 | Coerción de vacío/inválido a 0 y posibilidad de `start(0)`; no movimiento inseguro demostrado | Bloqueo de botón/orden con `role=alert`, validación API; Vitest 127 y Chrome `robustness` 2/2 | **Cerrado técnicamente** (DEC-ROB-04-001): severidad **media con implicancia operacional**; causas/consecuencias controladas; desviación procedimental histórica preservada |
Ninguno constituye defecto grave abierto; el registro histórico de la desviación procedimental se conserva sin reescribirlo.

### E. Conciliación de las 30 pruebas omitidas
Las 30 pruebas omitidas de la campaña no PostgreSQL son exactamente las marcadas `skipif` por falta de `CONTROLCORE_PG_URI`; todas se ejecutaron en PostgreSQL aislado y pasaron (30/30). No se suman dos veces: el total PostgreSQL de 42 incluye estas 30 más 12 pruebas PG de suites no omitidas en la campaña no PG (`test_engineering_postgres` 1, `test_reporting_postgres` 8, `test_audit_corrections` no PG 1, `test_b47_persistence` no PG 2).
| Archivo:línea omitida | Prueba | Estado PostgreSQL aislado |
|---|---|---|
| test_audit_corrections.py:30 | test_audit_global_chain_across_connections | passed (30/30) |
| test_audit_corrections.py:54 | test_restore_rolls_back_both_revisions_and_audits_and_runs_remain_unique | passed (30/30) |
| test_b47_persistence.py:62 | test_postgres_roundtrip_and_isolation | passed (30/30) |
| test_portfolio_postgres.py:14 | test_install_survives_restart_in_isolated_postgres | passed (30/30) |
| test_spatial_postgres.py:31 | test_postgres_spatial_revisions_conflict_and_bundle | passed (30/30) |
| test_postgres_api.py:33 | test_postgres_health_config_audit_events_alarms_and_append_only | passed (30/30) |
| test_postgres_api.py:169 | test_postgres_family_configuration_audit_recovery_and_phase_loss | passed (30/30) |
| test_v_a_postgres.py:46 | test_migrations_are_idempotent_and_checksum_verified | passed (30/30) |
| test_v_a_postgres.py:69 | test_failed_migration_rolls_back_and_preserves_data | passed (30/30) |
| test_v_a_postgres.py:102 | test_project_create_and_portfolio_install_roll_back | passed (30/30) |
| test_v_a_postgres.py:135 | test_save_and_clone_roll_back | passed (30/30) |
| test_v_a_postgres.py:170 | test_sync_rolls_back_whole_batch | passed (30/30) |
| test_v_a_postgres.py:193 | test_permission_replacement_and_session_revocation | passed (30/30) |
| test_v_a_postgres.py:229 | test_deactivate_rolls_back_if_session_delete_fails | passed (30/30) |
| test_v_a_postgres.py:259 | test_audit_verification_reads_more_than_1000_and_detects_old_tamper | passed (30/30) |
| test_v_a_postgres.py:290 | test_history_numeric_domain_and_rejection | passed (30/30) |
| test_v_a_postgres.py:328 | test_foreign_keys_reject_orphans | passed (30/30) |
| test_v_b_postgres.py:43 | test_audit_chain_survives_20_concurrent_writers | passed (30/30) |
| test_v_b_postgres.py:62 | test_spatial_audit_is_append_only_and_detects_tamper | passed (30/30) |
| test_v_b_postgres.py:86 | test_retention_archives_all_categories_and_restores_samples | passed (30/30) |
| test_v_b_postgres.py:154 | test_pool_is_bounded_and_reuses_connections | passed (30/30) |
| test_v_b_postgres.py:167 | test_document_hash_is_enforced_and_not_substituted | passed (30/30) |
| test_v_b_postgres.py:191 | test_portfolio_list_uses_constant_queries | passed (30/30) |
| test_v_c_postgres.py:39 | test_dynamic_sql_identifiers_are_rejected | passed (30/30) |
| test_v_c_postgres.py:51 | test_gap_spool_is_durable_idempotent_and_restart_safe | passed (30/30) |
| test_v_c_postgres.py:88 | test_domain_constraints_reject_invalid_values | passed (30/30) |
| test_v_c_postgres.py:112 | test_report_restore_respects_dependencies_and_rejects_corruption | passed (30/30) |
| test_v_c1_postgres.py:40 | test_pool_limits_timeout_termination_and_rollback | passed (30/30) |
| test_v_c1_postgres.py:75 | test_restore_archives_is_atomic_between_documents_and_exports | passed (30/30) |
| test_v_c1_postgres.py:151 | test_spool_saturation_and_write_failure_are_counted | passed (30/30) |

## 6. Anexo de trazabilidad individual (1585 entradas)

Cada fila vincula el ID inventariado con su restricción/dominio, mecanismo de validación, evidencia concreta y tipo de cobertura. Las evidencias compartidas se admiten solo por mecanismos uniformes identificados en la columna correspondiente (Pydantic, middleware/rol, validador de contrato, catálogo C++, restricciones SQL).

| ID | Entrada / restricción aplicable | Mecanismo de validación | Evidencia concreta | Cobertura |
|---|---|---|---|---|
| UI-001 | decimal; referencia de velocidad (Referencia de velocidad (rpm)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-002 | acción; invertir referencia (Invertir sentido) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-003 | acción; comando B16 (Habilitar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-004 | acción; comando B16 (Arrancar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-005 | acción; comando B16 (Parar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-006 | acción; comando B16 (Deshabilitar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-007 | acción; comando B16 (Restablecer) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-008 | selector; ventana de visualización (Ventana temporal) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-009 | acción; pausa local de gráficos (Pausar/Reanudar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-010 | acción; reconocimiento de alarma (Reconocer alarma) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-011 | selector; modo de estación (Modo (edit/operate/present)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-012 | selector; cargar proyecto en estación (Proyecto) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-013 | selector; referencia de secuencia (Secuencia SFC) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-014 | selector; referencia de escenario (Escenario) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-015 | booleano; ajuste a rejilla (Rejilla (snap)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-016 | entero; paso de rejilla (mm (rejilla)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-017 | acción; zoom (Reducir zoom) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-018 | acción; zoom (Aumentar zoom) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-019 | selector; representación (Vista 2D/2.5D) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-020 | selector; cámara (Cámara/encuadre) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-021 | selector; reproducción (Velocidad de reproducción) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-022 | acción; reproducción (Reproducir/Pausar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-023 | acción; reproducción (Reiniciar reproducción) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-024 | acción; presentación local (Presentación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-025 | acción; grabación local (Grabación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-026 | acción; paneles locales (Biblioteca visible/oculta) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-027 | acción; paneles locales (Propiedades visibles/ocultas) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-028 | texto; filtro de catálogo (Buscar en biblioteca) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-029 | selector; filtro de catálogo (Grupo de biblioteca) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-030 | acción; persistir documento B39 (Guardar revisión) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-031 | archivo; importar B39 (Importar bundle) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-032 | acción; exportar B39 (Exportar bundle) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-033 | acción; informe B40 (Generar informe espacial) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-034 | selector; CSV/PDF (Exportar informe espacial) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-035 | texto; metadata de colocación (Etiqueta) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-036 | decimal; ancla X (X mm) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-037 | decimal; ancla Y (Y mm) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-038 | decimal; rotación (Rotación °) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-039 | decimal; huella ancho (Ancho mm) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-040 | decimal; huella alto (Alto mm) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-041 | booleano; capa (Capa visible) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-042 | booleano; capa (Capa bloqueada) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-043 | selector; reencuadre de ruta (Extremo (from/to)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-044 | selector; reencuadre de ruta (Colocación de extremo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-045 | selector; reencuadre de ruta (Puerto de extremo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-046 | selector; origen de ruta (Desde (colocación)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-047 | selector; origen de ruta (Puerto origen) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-048 | selector; destino de ruta (Hasta (colocación)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-049 | selector; destino de ruta (Puerto destino) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-050 | decimal; waypoint X (Punto X de ruta) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-051 | decimal; waypoint Y (Punto Y de ruta) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-052 | selector; vínculo visual (Propiedad visual) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-053 | selector; vínculo visual (Parte móvil) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-054 | selector; vínculo visual (Magnitud visual) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-055 | selector; vínculo visual (Unidad visual) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-056 | selector; vínculo visual (Integración) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-057 | selector; vínculo visual (Signo visual) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-058 | decimal; vínculo visual (Escala) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-059 | decimal; vínculo visual (Desplazamiento) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-060 | selector; vínculo telemetría (Magnitud de telemetría) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-061 | selector; vínculo telemetría (Unidad de telemetría) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-062 | texto; vínculo telemetría (Fuente de telemetría) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-063 | entero; vínculo telemetría (Frescura ms) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-064 | selector; relación cinemática (Tipo de relación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-065 | selector; relación cinemática (Colocación relacionada) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-066 | decimal; relación cinemática (Ratio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-067 | texto; relación cinemática (Unidad de relación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-068 | selector; relación cinemática (Signo de relación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-069 | acción; instalar 8 proyectos (Instalar / reparar biblioteca) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-070 | acción; recarga de catálogo (Actualizar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-071 | acción; detener simulación activa (Detener simulación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-072 | acción; abrir proyecto en B39 (Abrir y editar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-073 | acción; simular proyecto (Ejecutar simulación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-074 | acción; ejecutar protocolo de falla (Perturbación / falla) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-075 | acción; abrir informes (Informes) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-076 | acción; restaurar instalación (Restaurar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-077 | acción; clonar proyecto (Clonar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-078 | texto; id de proyecto (Nuevo proyecto / Identificador) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-079 | texto; código de proyecto (Código) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-080 | texto; nombre de proyecto (Nombre) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-081 | texto; timezone (Zona IANA) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-082 | texto; referencia cliente (Cliente) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-083 | texto; id instalación (Instalación (ID)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-084 | texto; nombre instalación (Instalación (nombre)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-085 | texto; sitio (Instalación sitio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-086 | texto; timezone (Instalación timezone) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-087 | texto; referencia B39 (Instalación spatial_id) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-088 | lista; miembros (Instalación asset_ids) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-089 | selector; estado (Instalación status) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-090 | texto; id equipo (Equipo (ID)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-091 | texto; nombre equipo (Equipo (nombre)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-092 | selector; tipo de activo (Equipo (kind)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-093 | texto; familia (Equipo familia) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-094 | texto; variante (Equipo variante) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-095 | referencia; catálogo B22 (Equipo catalog_ref) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-096 | referencia; configuración B17 (Equipo configuration_ref) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-097 | lista; ejes (Equipo axis_ids) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-098 | referencia; jerarquía (Equipo parent_asset_id) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-099 | selector; estado (Equipo status) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-100 | lista; scope (Instalaciones en alcance) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-101 | lista; scope (Equipos en alcance) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-102 | texto; id escenario (Escenario ID) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-103 | texto; revisión (Escenario revisión) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-104 | texto; content_hash (Escenario hash) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-105 | entero; semilla (Escenario seed) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-106 | selector; modo de dato (Escenario data_mode) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-107 | selector; dominio de reloj (Escenario clock_domain) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-108 | texto; id documento (Documento ID) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-109 | texto; nombre (Documento nombre) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-110 | texto; hash (Documento sha256) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-111 | entero; tamaño (Documento bytes) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-112 | texto; tipo MIME (Documento media_type) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-113 | archivo; carga (Documento archivo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-114 | texto; sujeto (Permiso subject) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-115 | lista; capacidades (Permiso capabilities) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-116 | texto; requisito (Trazabilidad requirement_id) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-117 | referencia; artefacto (Trazabilidad artifact_ref) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-118 | texto; estado (Trazabilidad status) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-119 | acción; crear B41 (Crear proyecto) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-120 | acción; guardar revisión (Guardar proyecto) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-121 | acción; estado B41 (Enviar a revisión / Aprobar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-122 | acción; operaciones de proyecto (Archivar / Rama / Duplicar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-123 | acción; bundle B41 (Exportar / Importar bundle) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-124 | texto; selección de proyecto (Buscar proyecto) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-125 | texto; study_id (Estudio (ID)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-126 | decimal; load.static_torque_nm (Par estático) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-127 | decimal; load.friction_torque_nm (Fricción) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-128 | decimal; load.inertia_kg_m2 (Inercia carga) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-129 | decimal; load.motor_inertia_kg_m2 (Inercia motor) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-130 | decimal; transmission.ratio (Relación transmisión) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-131 | decimal; transmission.efficiency (Eficiencia transmisión) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-132 | decimal; motion.final_speed_rad_s (Velocidad final) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-133 | decimal; motion.initial_speed_rad_s (Velocidad inicial) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-134 | decimal; motion.acceleration_time_s (Tiempo aceleración) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-135 | decimal; cycle.segment.duration_s (Segmento duración) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-136 | decimal; cycle.segment.speed_rad_s (Segmento velocidad) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-137 | decimal; cycle.segment.torque_nm (Segmento par) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-138 | decimal; braking.torque_nm (Par de frenado) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-139 | decimal; thermal.resistance_k_per_w (Resistencia térmica) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-140 | decimal; thermal.time_constant_s (Constante térmica) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-141 | decimal; thermal.motor_efficiency (Eficiencia motor) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-142 | decimal; environment.ambient_temperature_c (Temperatura ambiente) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-143 | decimal; environment.altitude_m (Altitud) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-144 | selector; environment.cooling (Refrigeración) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-145 | decimal; supply.voltage_v (Tensión suministro) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-146 | decimal; limits.max_speed_rad_s (Límite velocidad) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-147 | decimal; limits.max_torque_nm (Límite par) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-148 | decimal; limits.max_power_w (Límite potencia) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-149 | decimal; limits.max_ambient_temperature_c (Límite temp. ambiente) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-150 | acción; ciclo (Añadir segmento) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-151 | acción; B42 (Calcular / Guardar estudio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-152 | acción; B42 (Sensibilidad) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-153 | selector; application.kind (Tipo de aplicación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-154 | texto; application_id (Identificador) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-155 | selector; installation_id (Instalación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-156 | selector; asset_id (Equipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-157 | selector; axis_id (Eje) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-158 | selector; simulation_binding.family (Familia) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-159 | selector; simulation_binding.variant (Variante) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-160 | texto; model_ref (Referencia de modelo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-161 | selector; scenario_ref (Escenario) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-162 | entero; seed (Semilla) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-163 | selector; data_mode (Modo de dato) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-164 | selector; clock_domain (Dominio de reloj) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-165 | texto; constraints.interlocks (Interbloqueos) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-166 | decimal; operating_envelope.max_speed_rad_s (Velocidad máxima envolvente) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-167 | decimal; operating_envelope.max_torque_nm (Par máximo envolvente) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-168 | decimal; operating_envelope.max_power_w (Potencia máxima) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-169 | decimal; operating_envelope.max_acceleration_rad_s2 (Aceleración máxima) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-170 | decimal; operating_envelope.temperature_range_c.min (Temperatura mínima) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-171 | decimal; operating_envelope.temperature_range_c.max (Temperatura máxima) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-172 | texto; operating_envelope.duty_cycle (Ciclo de servicio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-173 | decimal; application.axes[].inertia_kg_m2 (Eje multieje: inercia) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-174 | decimal; application.axes[].max_speed_rad_s (Eje multieje: vel. máx) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-175 | decimal; application.axes[].max_torque_nm (Eje multieje: par máx) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-176 | decimal; application.axes[].ratio (Eje multieje: relación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-177 | decimal; application.axes[].offset_rad (Eje multieje: desfase) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-178 | decimal; application.axes[].following_error_limit_rad (Eje multieje: límite seguimiento) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-179 | selector; application.kinematic_relations[].kind (Relación: tipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-180 | selector; master_axis (Relación: maestro) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-181 | selector; follower_axis (Relación: seguidor) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-182 | decimal; ratio (Relación: ratio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-183 | decimal; offset_rad (Relación: desfase) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-184 | decimal; stiffness_nm_rad (Relación: rigidez) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-185 | decimal; damping_nms_rad (Relación: amortiguamiento) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-186 | decimal; simulate-multiaxis.master_rpm (Velocidad maestra) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-187 | entero; duration_ms (Duración simulación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-188 | decimal; master_position_rad (Posición maestra objetivo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-189 | selector; disturbance_axis (Eje perturbación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-190 | decimal; disturbance_torque_nm (Par perturbación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-191 | selector; fault_axis (Eje falla) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-192 | selector; fault (Tipo falla) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-193 | decimal; parameters.mass_kg [conveyor] (Parámetro conveyor.mass_kg (kg)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-194 | decimal; parameters.belt_speed_m_s [conveyor] (Parámetro conveyor.belt_speed_m_s (m/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-195 | decimal; parameters.friction_coefficient [conveyor] (Parámetro conveyor.friction_coefficient (1)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-196 | decimal; parameters.incline_deg [conveyor] (Parámetro conveyor.incline_deg (deg)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-197 | decimal; parameters.pulley_radius_m [conveyor] (Parámetro conveyor.pulley_radius_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-198 | decimal; parameters.gear_ratio [conveyor] (Parámetro conveyor.gear_ratio (1)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-199 | decimal; parameters.gear_efficiency [conveyor] (Parámetro conveyor.gear_efficiency (1)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-200 | decimal; parameters.flow_m3_s [pump] (Parámetro pump.flow_m3_s (m3/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-201 | decimal; parameters.head_m [pump] (Parámetro pump.head_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-202 | decimal; parameters.density_kg_m3 [pump] (Parámetro pump.density_kg_m3 (kg/m3)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-203 | decimal; parameters.efficiency [pump] (Parámetro pump.efficiency (1)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-204 | decimal; parameters.static_head_m [pump] (Parámetro pump.static_head_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-205 | decimal; parameters.rated_speed_rad_s [pump] (Parámetro pump.rated_speed_rad_s (rad/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-206 | decimal; parameters.flow_m3_s [fan] (Parámetro fan.flow_m3_s (m3/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-207 | decimal; parameters.pressure_pa [fan] (Parámetro fan.pressure_pa (Pa)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-208 | decimal; parameters.density_kg_m3 [fan] (Parámetro fan.density_kg_m3 (kg/m3)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-209 | decimal; parameters.efficiency [fan] (Parámetro fan.efficiency (1)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-210 | decimal; parameters.rated_speed_rad_s [fan] (Parámetro fan.rated_speed_rad_s (rad/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-211 | decimal; parameters.flow_m3_s [compressor] (Parámetro compressor.flow_m3_s (m3/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-212 | decimal; parameters.suction_pressure_pa [compressor] (Parámetro compressor.suction_pressure_pa (Pa)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-213 | decimal; parameters.discharge_pressure_pa [compressor] (Parámetro compressor.discharge_pressure_pa (Pa)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-214 | decimal; parameters.efficiency [compressor] (Parámetro compressor.efficiency (1)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-215 | decimal; parameters.rated_speed_rad_s [compressor] (Parámetro compressor.rated_speed_rad_s (rad/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-216 | decimal; parameters.mass_kg [hoist] (Parámetro hoist.mass_kg (kg)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-217 | decimal; parameters.gravity_m_s2 [hoist] (Parámetro hoist.gravity_m_s2 (m/s2)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-218 | decimal; parameters.radius_m [hoist] (Parámetro hoist.radius_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-219 | decimal; parameters.counterweight_kg [hoist] (Parámetro hoist.counterweight_kg (kg)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-220 | decimal; parameters.brake_torque_nm [hoist] (Parámetro hoist.brake_torque_nm (N*m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-221 | decimal; parameters.speed_m_s [hoist] (Parámetro hoist.speed_m_s (m/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-222 | decimal; parameters.mass_kg [positioning] (Parámetro positioning.mass_kg (kg)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-223 | decimal; parameters.inertia_kg_m2 [positioning] (Parámetro positioning.inertia_kg_m2 (kg*m2)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-224 | decimal; parameters.stroke_m [positioning] (Parámetro positioning.stroke_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-225 | decimal; parameters.acceleration_m_s2 [positioning] (Parámetro positioning.acceleration_m_s2 (m/s2)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-226 | decimal; parameters.deceleration_m_s2 [positioning] (Parámetro positioning.deceleration_m_s2 (m/s2)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-227 | decimal; parameters.dwell_s [positioning] (Parámetro positioning.dwell_s (s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-228 | decimal; parameters.precision_m [positioning] (Parámetro positioning.precision_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-229 | decimal; parameters.friction_nm [positioning] (Parámetro positioning.friction_nm (N*m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-230 | decimal; parameters.tension_n [winding] (Parámetro winding.tension_n (N)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-231 | decimal; parameters.radius_min_m [winding] (Parámetro winding.radius_min_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-232 | decimal; parameters.radius_max_m [winding] (Parámetro winding.radius_max_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-233 | decimal; parameters.width_m [winding] (Parámetro winding.width_m (m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-234 | decimal; parameters.line_speed_m_s [winding] (Parámetro winding.line_speed_m_s (m/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-235 | decimal; parameters.inertia_kg_m2 [winding] (Parámetro winding.inertia_kg_m2 (kg*m2)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-236 | decimal; parameters.taper [winding] (Parámetro winding.taper (1)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-237 | decimal; parameters.sync_tolerance_rad [multi_axis] (Parámetro multi_axis.sync_tolerance_rad (rad)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-238 | decimal; parameters.coupling_stiffness_nm_rad [multi_axis] (Parámetro multi_axis.coupling_stiffness_nm_rad (N*m/rad)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-239 | decimal; parameters.max_speed_rad_s [multi_axis] (Parámetro multi_axis.max_speed_rad_s (rad/s)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-240 | acción; B43 (Crear aplicación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-241 | acción; B43 (Guardar cambios) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-242 | acción; B43 (Duplicar aplicación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-243 | acción; B43 (Evaluar carga) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-244 | acción; B43 (Simular carga) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-245 | acción; B43 (Simular máquina) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-246 | acción; B43 (Simular multieje acoplado) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-247 | acción; B43 (Guardar configuración y resultados) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-248 | acción; B43 (Añadir/quitar eje o relación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-249 | texto; study.tuning_id (Estudio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-250 | decimal; plant_model.parameters.gain (K de planta) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-251 | decimal; plant_model.parameters.tau_s (τ de planta) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-252 | selector; study.application_id (Aplicación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-253 | selector; study.mode (Modo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-254 | selector; study.controller (Controlador) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-255 | decimal; experiment.duration_s (Duración del experimento) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-256 | decimal; experiment.sample_period_s (Período de muestreo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-257 | entero; experiment.seed (Semilla) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-258 | decimal; algorithm.constraints.kp_max (Kp máximo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-259 | decimal; algorithm.constraints.ki_max (Ki máximo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-260 | decimal; algorithm.constraints.actuator_max (Actuador máximo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-261 | decimal; algorithm.constraints.overshoot_max_pct (Sobreimpulso máximo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-262 | decimal; algorithm.constraints.settling_max_s (Asentamiento máximo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-263 | archivo/decimal; identification.samples (Muestras de identificación (CSV/input-output)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-264 | texto; apply/rollback (Autorización) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-265 | acción; B44 (Identificar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-266 | acción; B44 (Crear y ajustar / Guardar estudio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-267 | acción; B44 (Aplicar / Revertir) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-268 | texto; sequence.sequence_id (Identificador) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-269 | entero; timing.scan_period_ms (Período de scan) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-270 | entero; timing.time_base_ms (Base de tiempo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-271 | entero; timing.watchdog_ms (Watchdog) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-272 | selector; semantics.firing_policy (Política de disparo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-273 | entero; semantics.max_transitions_per_scan (Máx. transiciones por scan) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-274 | texto; interface.inputs[].name (Interfaz input nombre) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-275 | selector; interface.inputs[].type (Interfaz input tipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-276 | texto; interface.inputs[].unit (Interfaz input unidad) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-277 | texto; interface.inputs[].source_ref (Interfaz input fuente) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-278 | texto; interface.outputs[].name (Interfaz output nombre) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-279 | selector; interface.outputs[].type (Interfaz output tipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-280 | texto; interface.outputs[].command_ref (Interfaz output command_ref) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-281 | texto; interface.internal_vars[].name (Interfaz variable interna nombre) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-282 | selector; interface.internal_vars[].type (Interfaz variable interna tipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-283 | texto; steps[].step_id (Etapa identificador) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-284 | texto; steps[].name (Etapa nombre) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-285 | booleano; steps[].initial (Etapa inicial) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-286 | selector; steps[].actions[].qualifier (Acción cualificador) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-287 | selector; steps[].actions[].action_ref (Acción action_ref) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-288 | entero; steps[].actions[].duration_ms (Acción duración ms) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-289 | selector; transitions[].source_step_ids (Transición origen) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-290 | selector; transitions[].target_step_ids (Transición destino) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-291 | selector; transitions[].condition.kind (Condición tipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-292 | selector; timer.step_id (Condición etapa temporizada) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-293 | entero; timer.duration_ms (Condición tiempo ms) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-294 | selector; comparison.var (Condición variable) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-295 | selector; comparison.op (Condición operador) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-296 | selector; comparison.const_type (Condición tipo de valor) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-297 | texto; comparison.const (Condición valor) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-298 | booleano; runtime inputs (Entrada start runtime) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-299 | acción; compilar L2/L3 (Compilar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-300 | acción; runtime L2 (Iniciar/Scan/Detener/Abortar L2) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-301 | acción; edición SFC (Nueva etapa / Añadir transición / acción) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-302 | acción; estado B45 (Enviar a revisión / Aprobar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-303 | texto; protocol.protocol_id (Protocolo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-304 | texto; protocol.objective (Objetivo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-305 | entero; execution.seed (Semilla) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-306 | texto; protocol.scope.axis_ids (Ejes (lista)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-307 | selector; protocol.scope.asset_ids (Equipos en alcance) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-308 | selector; protocol.roles (Roles autorizados) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-309 | selector; preconditions[].kind (Precondición kind) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-310 | texto; preconditions[].record_type (Precondición record_type) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-311 | texto; preconditions[].record_id (Precondición record_id) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-312 | texto; cases[].case_id (Caso case_id) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-313 | selector; cases[].scenario_ref.id (Caso escenario) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-314 | texto; cases[].scenario_ref.revision (Caso revisión escenario) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-315 | selector; simulation.model (Modelo de simulación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-316 | entero; simulation.duration_ms (Duración) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-317 | entero; simulation.sample_period_ms (Período de muestreo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-318 | texto; simulation.family (Familia) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-319 | texto; simulation.variant (Variante) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-320 | decimal; simulation.gain (Ganancia) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-321 | decimal; simulation.tau_s (τ) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-322 | decimal; simulation.initial_output (Salida inicial) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-323 | decimal; simulation.noise_sigma (Ruido σ) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-324 | selector; expected.metric (Métrica esperada) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-325 | decimal; expected.value (Valor esperado) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-326 | texto; expected.unit (Unidad esperada) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-327 | decimal; expected.tolerance (Tolerancia) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-328 | selector; abort_conditions[].quantity (Condición aborto cantidad) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-329 | selector; abort_conditions[].op (Condición aborto op) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-330 | decimal; abort_conditions[].value (Condición aborto valor) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-331 | booleano; evidence_required trace (Evidencia traza) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-332 | booleano; evidence_required events (Evidencia eventos) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-333 | booleano; evidence_required alarms (Evidencia alarmas) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-334 | entero; simulation.inputs[].at_ms (Simulación input at_ms) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-335 | decimal; simulation.inputs[].value (Simulación input value) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-336 | entero; simulation.commands[].at_ms (Simulación command at_ms) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-337 | selector; simulation.commands[].type (Simulación command type) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-338 | decimal; simulation.commands[].reference_rpm (Simulación command reference_rpm) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-339 | entero; simulation.faults[].at_ms (Simulación fault at_ms) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-340 | selector; simulation.faults[].fault (Simulación fault tipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-341 | booleano; simulation.faults[].active (Simulación fault active) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-342 | decimal; simulation.faults[].bias (Simulación fault bias) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-343 | acción; B46 (Crear/Guardar/Duplicar/Revisión/Aprobar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-344 | acción; B46 (Ejecutar protocolo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-345 | acción; B46 (Informe de cierre) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-346 | acción; B46 (Añadir caso/precondición) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-347 | selector; families (Informe (familia)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-348 | selector; template (Plantilla) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-349 | selector; scope.installation_id (Instalación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-350 | selector; period preset (Período) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-351 | fecha-hora; period.start (Desde) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-352 | fecha-hora; period.end (Hasta) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-353 | texto; options.reference_scenario_ref (Escenario de referencia) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-354 | texto; options.evaluation_scenario_ref (Escenario de evaluación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-355 | texto; scenario (Escenario) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-356 | booleano; options.include_simulated (Incluir simulados) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-357 | acción; B40 (Generar informe / Vista previa) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-358 | acción; B40 (Exportar CSV / PDF) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-359 | acción; B40 (Almacenar / Recuperar informe) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-360 | selector; report_type (Informe de ingeniería: tipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-361 | selector; asset_id (Informe de ingeniería: equipo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-362 | acción; B40 (Generar y almacenar ingeniería) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-363 | selector; family_select (Variante (familia:variante)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-364 | decimal; family_set_speed (Referencia (rpm)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-365 | decimal; family_set_torque (Torque (N*m)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-366 | decimal; family_set_position (Posición (rad)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-367 | texto; family_select (Motivo) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-368 | texto; family_select (Autorización) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-369 | acción; familia B16 (Habilitar/Arrancar/Parar/Restablecer) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-370 | acción; family_advance (Avanzar 500 ms) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-371 | acción; family_fault (Alternar pérdida de fase) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-372 | acción; family_fault (Inyectar/limpiar overtemperature) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-373 | booleano; lab/communication (Disponibilidad de comunicación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-374 | acción; lab/communication (Simular pérdida de enlace / Reactivar enlace) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-375 | acción; lab/fault (Inyectar/limpiar fallas laboratorio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-376 | texto; auth (Usuario (login)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-377 | texto; auth (Contraseña (login)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-378 | acción; auth (Entrar / Cerrar sesión) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-379 | decimal; updates[*] (Parámetros B17 (35 campos)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-380 | texto; config.reason (Motivo de cambio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-381 | texto; config.authorization_id (Autorización de cambio) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-382 | booleano; config.operational (Operación) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-383 | acción; config (Validar y aplicar) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-384 | consulta; config/versions (Versiones de configuración) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-385 | texto; users.username (Usuario (alta)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-386 | selector; users.role (Rol) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-387 | texto; users.password (Contraseña (alta)) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-388 | acción; users (Crear usuario / Desactivar usuario) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-389 | consulta; audit (Auditoría de configuración) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| UI-390 | consulta; events (Eventos y fallas) | parseFiniteInput / validador local de panel + contrato API | Vitest 127 + E2E completa + E2E focalizadas + API | D+I+E |
| API-R001 | API-R001 POST handler=login | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R002 | API-R002 POST handler=logout | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R003 | API-R003 GET handler=me | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R004 | API-R004 GET handler=health | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R005 | API-R005 GET handler=health_details | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R006 | API-R006 GET handler=ready | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R007 | API-R007 GET handler=metrics | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R008 | API-R008 GET handler=state | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R009 | API-R009 POST handler=command | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R010 | API-R010 GET handler=configuration | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R011 | API-R011 POST handler=validate_configuration | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R012 | API-R012 PUT handler=change_configuration | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R013 | API-R013 GET handler=configuration_versions | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R014 | API-R014 GET handler=events | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R015 | API-R015 GET handler=alarms | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R016 | API-R016 POST handler=acknowledge_alarm | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R017 | API-R017 GET handler=audit | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R018 | API-R018 GET handler=users | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R019 | API-R019 POST handler=create_user | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R020 | API-R020 DELETE handler=deactivate_user | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R021 | API-R021 GET handler=access | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R022 | API-R022 POST handler=lab_communication | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R023 | API-R023 POST handler=lab_fault | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R024 | API-R024 POST handler=lab_clear_faults | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R025 | API-R025 GET handler=family_catalog | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R026 | API-R026 GET handler=family_state | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R027 | API-R027 POST handler=family_select | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R028 | API-R028 POST handler=family_command | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R029 | API-R029 POST handler=family_advance | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R030 | API-R030 POST handler=family_speed | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R031 | API-R031 POST handler=family_position | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R032 | API-R032 POST handler=family_torque | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R033 | API-R033 POST handler=family_fault | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R034 | API-R034 POST handler=family_clear_faults | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R035 | API-R035 GET handler=spatial_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R036 | API-R036 GET handler=spatial_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R037 | API-R037 POST handler=spatial_create | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R038 | API-R038 PUT handler=spatial_save | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R039 | API-R039 GET handler=spatial_revisions | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R040 | API-R040 GET handler=spatial_revision | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R041 | API-R041 POST handler=spatial_import | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R042 | API-R042 GET handler=spatial_export | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R043 | API-R043 GET handler=spatial_audit | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R044 | API-R044 POST handler=spatial_report | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R045 | API-R045 POST handler=spatial_report_export | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R046 | API-R046 GET handler=portfolio_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R047 | API-R047 GET handler=portfolio_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R048 | API-R048 POST handler=portfolio_install | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R049 | API-R049 POST handler=portfolio_simulate | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R050 | API-R050 GET handler=portfolio_latest | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R051 | API-R051 POST handler=portfolio_restore | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R052 | API-R052 POST handler=portfolio_clone | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R053 | API-R053 POST handler=engineering_sizing_preview | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R054 | API-R054 GET handler=engineering_sizing_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R055 | API-R055 POST handler=engineering_sizing_create | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R056 | API-R056 POST handler=engineering_sizing_compare | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R057 | API-R057 GET handler=engineering_sizing_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R058 | API-R058 PUT handler=engineering_sizing_save | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R059 | API-R059 POST handler=engineering_sizing_status | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R060 | API-R060 POST handler=engineering_sizing_sensitivity | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R061 | API-R061 POST handler=engineering_application_preview | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R062 | API-R062 GET handler=engineering_application_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R063 | API-R063 POST handler=engineering_application_create | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R064 | API-R064 GET handler=engineering_application_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R065 | API-R065 PUT handler=engineering_application_save | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R066 | API-R066 POST handler=engineering_application_status | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R067 | API-R067 POST handler=engineering_application_evaluate | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R068 | API-R068 POST handler=engineering_application_simulate_multiaxis | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R069 | API-R069 POST handler=engineering_application_simulate_core | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R070 | API-R070 POST handler=engineering_application_simulate | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R071 | API-R071 POST handler=engineering_tuning_identify | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R072 | API-R072 POST handler=engineering_tuning_preview | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R073 | API-R073 GET handler=engineering_tuning_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R074 | API-R074 POST handler=engineering_tuning_create | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R075 | API-R075 GET handler=engineering_tuning_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R076 | API-R076 PUT handler=engineering_tuning_save | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R077 | API-R077 POST handler=engineering_tuning_status | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R078 | API-R078 POST handler=engineering_tuning_compare | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R079 | API-R079 POST handler=engineering_tuning_apply | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R080 | API-R080 POST handler=engineering_tuning_rollback | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R081 | API-R081 POST handler=engineering_sequence_preview | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R082 | API-R082 GET handler=engineering_sequence_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R083 | API-R083 POST handler=engineering_sequence_create | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R084 | API-R084 POST handler=engineering_sequence_scan | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R085 | API-R085 POST handler=engineering_sequence_stop | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R086 | API-R086 POST handler=engineering_sequence_l2_start | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R087 | API-R087 POST handler=engineering_sequence_l2_advance | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R088 | API-R088 POST handler=engineering_sequence_l2_stop | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R089 | API-R089 POST handler=engineering_sequence_l2_abort | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R090 | API-R090 GET handler=engineering_sequence_l2_status | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R091 | API-R091 GET handler=engineering_sequence_l2_history | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R092 | API-R092 GET handler=engineering_sequence_executions | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R093 | API-R093 GET handler=engineering_sequence_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R094 | API-R094 PUT handler=engineering_sequence_save | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R095 | API-R095 POST handler=engineering_sequence_status | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R096 | API-R096 POST handler=engineering_sequence_compile | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R097 | API-R097 POST handler=engineering_sequence_start | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R098 | API-R098 POST handler=engineering_commissioning_preview | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R099 | API-R099 GET handler=engineering_commissioning_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R100 | API-R100 POST handler=engineering_commissioning_create | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R101 | API-R101 GET handler=engineering_commissioning_runs | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R102 | API-R102 GET handler=engineering_commissioning_run_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R103 | API-R103 POST handler=engineering_commissioning_report | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R104 | API-R104 GET handler=engineering_commissioning_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R105 | API-R105 PUT handler=engineering_commissioning_save | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R106 | API-R106 POST handler=engineering_commissioning_status | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R107 | API-R107 POST handler=engineering_commissioning_execute | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R108 | API-R108 GET handler=engineering_commissioning_traceability | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R109 | API-R109 GET handler=engineering_audit_all | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R110 | API-R110 GET handler=engineering_audit_verify | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R111 | API-R111 GET handler=engineering_options | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R112 | API-R112 GET handler=engineering_projects | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R113 | API-R113 POST handler=engineering_project_create | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R114 | API-R114 GET handler=engineering_project_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R115 | API-R115 PUT handler=engineering_project_save | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R116 | API-R116 GET handler=engineering_project_revisions | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R117 | API-R117 GET handler=engineering_project_revision | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R118 | API-R118 GET handler=engineering_project_compare | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R119 | API-R119 POST handler=engineering_project_status | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R120 | API-R120 POST handler=engineering_project_branch | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R121 | API-R121 POST handler=engineering_project_rollback | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R122 | API-R122 POST handler=engineering_project_clone | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R123 | API-R123 POST handler=engineering_project_archive | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R124 | API-R124 GET handler=engineering_project_audit | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R125 | API-R125 GET handler=engineering_project_traceability | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R126 | API-R126 GET handler=engineering_report_types | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R127 | API-R127 POST handler=engineering_reports_preview | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R128 | API-R128 POST handler=engineering_reports_generate | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R129 | API-R129 GET handler=engineering_reports_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R130 | API-R130 GET handler=engineering_reports_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R131 | API-R131 GET handler=engineering_reports_export | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R132 | API-R132 POST handler=engineering_project_report | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R133 | API-R133 GET handler=engineering_project_report_export | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R134 | API-R134 POST handler=engineering_project_document | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R135 | API-R135 GET handler=engineering_project_document_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R136 | API-R136 PUT handler=engineering_project_permissions | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R137 | API-R137 GET handler=engineering_project_export | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R138 | API-R138 POST handler=engineering_project_import | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R139 | API-R139 GET handler=history_status | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R140 | API-R140 GET handler=history_sessions | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R141 | API-R141 GET handler=history_samples | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R142 | API-R142 GET handler=history_states | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R143 | API-R143 GET handler=history_events | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R144 | API-R144 GET handler=history_coverage | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R145 | API-R145 GET handler=history_retention | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R146 | API-R146 POST handler=history_archive | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R147 | API-R147 GET handler=reports_catalog | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R148 | API-R148 GET handler=reports_templates | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R149 | API-R149 POST handler=reports_preview | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R150 | API-R150 POST handler=reports_export | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R151 | API-R151 GET handler=history_export_csv | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R152 | API-R152 POST handler=reports_archive | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R153 | API-R153 GET handler=reports_archive_list | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R154 | API-R154 GET handler=reports_archive_get | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R155 | API-R155 WEBSOCKET handler=telemetry_socket | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-R156 | API-R156 WEBSOCKET handler=events_socket | middleware auth/rol + Pydantic + handler/servicio | API no PostgreSQL 236 + 92 focalizadas + E2E | D+I+E* |
| API-F001 | <class 'str'>; default=Field(max_length=128) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F002 | <class 'str'>; default=Field(max_length=1024) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F003 | Literal['enable', 'start', 'stop', 'disable', 'reset']; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F004 | <class 'float'>; default=0.0 | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F005 | dict[str, float]; default=Field(default_factory=dict) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F006 | dict[str, float]; default=Field(default_factory=dict) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F007 | <class 'str'>; default='' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F008 | <class 'str'>; default='' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F009 | <class 'bool'>; default=False | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F010 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F011 | Literal['operator', 'technician', 'admin']; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F012 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F013 | <class 'bool'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F014 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F015 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F016 | <class 'str'>; default='' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F017 | <class 'str'>; default='' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F018 | Literal['enable', 'start', 'stop', 'disable', 'reset']; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F019 | <class 'float'>; default=0.0 | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F020 | <class 'int'>; default=Field(ge=0, le=60000) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F021 | <class 'float'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F022 | <class 'float'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F023 | <class 'float'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F024 | Literal['bus_undervoltage', 'bus_overvoltage', 'motor_overtemperature', 'phase_loss', 'encoder_loss']; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F025 | <class 'bool'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F026 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F027 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F028 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F029 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F030 | <class 'int'>; default=Field(ge=1) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F031 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F032 | Literal['overcurrent', 'overvoltage', 'undervoltage', 'motor_overtemperature', 'power_overtemperature', 'encoder_loss']; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F033 | <class 'bool'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F034 | <class 'int'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F035 | <class 'str'>; default='' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F036 | list[str]; default=Field(default_factory=list) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F037 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F038 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F039 | dict[str, Any]; default=Field(default_factory=dict) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F040 | str \| dict[str, Any] \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F041 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F042 | <class 'str'>; default='' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F043 | list[str]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F044 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F045 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F046 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F047 | str \| dict[str, Any] \| None; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F048 | Literal['csv', 'pdf']; default='csv' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F049 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F050 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F051 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F052 | list[main.PortfolioInstallItem]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F053 | int \| None; default=Field(default=None, ge=0) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F054 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F055 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F056 | dict[str, Any]; default=Field(default_factory=dict) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F057 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F058 | Literal['csv', 'pdf']; default='csv' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F059 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F060 | dict[str, Any] \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F061 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F062 | <class 'int'>; default=Field(ge=1) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F063 | dict[str, Any] \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F064 | Literal['en_revision', 'borrador', 'aprobado', 'obsoleto', 'archivado']; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F065 | <class 'int'>; default=Field(ge=1) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F066 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F067 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F068 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F069 | <class 'int'>; default=Field(ge=1) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F070 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F071 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F072 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F073 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F074 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F075 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F076 | dict[str, Any] \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F077 | dict[str, Any] \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F078 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F079 | <class 'int'>; default=Field(ge=1) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F080 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F081 | <class 'int'>; default=Field(default=10000, ge=0, le=1000000) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F082 | <class 'str'>; default='0.0001' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F083 | <class 'str'>; default='0' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F084 | str \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F085 | <class 'int'>; default=Field(default=1000, ge=1, le=1000000) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F086 | <class 'str'>; default='0.001' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F087 | <class 'str'>; default='100' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F088 | <class 'int'>; default=Field(default=1000, ge=1, le=60000) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F089 | int \| None; default=Field(default=None, ge=0, le=7) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F090 | <class 'str'>; default='' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F091 | str \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F092 | int \| None; default=Field(default=None, ge=0, le=7) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F093 | str \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F094 | <class 'bool'>; default=True | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F095 | <class 'int'>; default=Field(default=0, ge=0) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F096 | list[dict[str, Any]]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F097 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F098 | int \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F099 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F100 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F101 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F102 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F103 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F104 | <class 'int'>; default=Field(ge=1) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F105 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F106 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F107 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F108 | dict[str, float]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F109 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F110 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F111 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F112 | list[dict[str, Any]]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F113 | list[dict[str, Any]]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F114 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F115 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F116 | list[dict[str, Any]] \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F117 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F118 | <class 'int'>; default=Field(ge=1) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F119 | dict[str, Any]; default=Field(default_factory=dict) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F120 | <class 'int'>; default=Field(default=0, ge=0) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F121 | <class 'bool'>; default=False | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F122 | <class 'bool'>; default=True | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F123 | <class 'int'>; default=Field(default=1, ge=1, le=10000) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F124 | dict[str, Any]; default=Field(default_factory=dict) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F125 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F126 | list[dict[str, Any]]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F127 | list[dict[str, Any]]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F128 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F129 | <class 'int'>; default=Field(ge=1) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F130 | <class 'int'>; default=Field(ge=0, default=0) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F131 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F132 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F133 | <class 'str'>; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F134 | <class 'str'>; default=Field(max_length=120000000) | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F135 | <class 'str'>; default='consolidated' | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F136 | str \| None; default=None | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F137 | dict[str, Any]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| API-F138 | list[dict[str, Any]]; default=— | Pydantic model_fields + servicio/contrato | API no PostgreSQL 236 + inventario 45 + final 10 | D+I+E* |
| ENV-01 | schema_version [string; obligatorio]: controlcore.project\ | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-02 | record_id [id; obligatorio]: coincide con id interno | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-03 | revision [entero ≥1; obligatorio]: monótona | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-04 | content_hash [sha256; obligatorio]: verificado | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-05 | previous_revision [entero o null; opcional]: < revision | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-06 | status [enum; obligatorio]: borrador\ | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-07 | created_at [RFC3339; obligatorio]: texto | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-08 | created_by [texto; obligatorio]: autor | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-09 | approved_by [texto\; null]: condicional | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-10 | approved_at [RFC3339\; null]: condicional | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-11 | provenance [objeto; obligatorio]: origen/herramientas/fuentes | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| ENV-12 | integrity [objeto; obligatorio]: SHA-256 | _envelope/verify_document SHA-256 | API 236 + PostgreSQL 42 | D+I+E |
| B41-01 | project.project_id [id; obligatorio]: =record_id | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-02 | project.code [texto; obligatorio]: no vacío | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-03 | project.name [texto; obligatorio]: no vacío | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-04 | project.timezone [IANA; obligatorio]: ZoneInfo válida | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-05 | project.customer_ref [texto\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-06 | project.description [texto\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-07 | scope.installation_ids [lista id; opcional]: subconjunto de installations | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-08 | scope.asset_ids [lista id; opcional]: subconjunto de assets | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-09 | scope.axis_ids [lista id; opcional]: lista de textos | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-10 | installations[].installation_id [id; obligatorio]: único | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-11 | installations[].name [texto; obligatorio]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-12 | installations[].site [texto; opcional]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-13 | installations[].spatial_id [id\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-14 | installations[].timezone [IANA; obligatorio]: ZoneInfo válida | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-15 | installations[].asset_ids [lista id; obligatorio]: no vacía, existentes | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-16 | installations[].status [enum; obligatorio]: activa\ | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-17 | installations[].geometry (prohibido) [prohibido; —]: no duplicar geometría B39 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-18 | installations[].placements (prohibido) [prohibido; —]: no duplicar geometría B39 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-19 | installations[].routes (prohibido) [prohibido; —]: no duplicar geometría B39 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-20 | installations[].symbols (prohibido) [prohibido; —]: no duplicar geometría B39 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-21 | installations[].ports (prohibido) [prohibido; —]: no duplicar geometría B39 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-22 | installations[].coordinates (prohibido) [prohibido; —]: no duplicar geometría B39 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-23 | installations[].topology (prohibido) [prohibido; —]: no duplicar geometría B39 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-24 | assets[].asset_id [id; obligatorio]: único | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-25 | assets[].name [texto; obligatorio]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-26 | assets[].asset_kind [enum; obligatorio]: motor\ | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-27 | assets[].family [texto\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-28 | assets[].variant [texto\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-29 | assets[].catalog_ref [referencia\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-30 | assets[].configuration_ref [referencia\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-31 | assets[].axis_ids [lista id; opcional]: lista | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-32 | assets[].parent_asset_id [id\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-33 | assets[].status [enum; obligatorio]: activo\ | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-34 | configurations[].id [referencia; opcional]: lista de objetos | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-35 | configurations[].kind [referencia; opcional]: lista de objetos | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-36 | configurations[].revision [referencia; opcional]: lista de objetos | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-37 | configurations[].content_hash [referencia; opcional]: lista de objetos | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-38 | scenarios[].id [referencia; opcional]: content_hash requerido | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-39 | scenarios[].kind [referencia; opcional]: content_hash requerido | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-40 | scenarios[].revision [referencia; opcional]: content_hash requerido | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-41 | scenarios[].content_hash [referencia; opcional]: content_hash requerido | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-42 | scenarios[].seed [entero ≥0; condicional]: requerido si data_mode=simulado | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-43 | scenarios[].clock_domain [enum\; null]: opcional | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-44 | documents[].document_id [id; obligatorio]: único en lista | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-45 | documents[].sha256 [hash; obligatorio]: SHA-256 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-46 | documents[].bytes [entero ≥0; obligatorio]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-47 | documents[].revision [entero; opcional]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-48 | documents[].media_type [texto; opcional]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-49 | permissions[].subject [texto; obligatorio]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-50 | permissions[].capabilities [lista enum; obligatorio]: capacidades B41 | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-51 | traceability[].requirement_id [id; obligatorio]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-52 | traceability[].artifact_ref [objeto; obligatorio]: kind/id/revision | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B41-53 | traceability[].status [texto; opcional]: — | validate_project/_validate_ref | test_engineering_projects + inventario F-08 + PG V-A/B | D+I+E |
| B42-01 | inputs.load.static_torque_nm [N*m; obligatorio]: finito con signo físico | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-02 | inputs.load.friction_torque_nm [N*m; obligatorio]: finito con signo físico | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-03 | inputs.load.inertia_kg_m2 [kg*m2; obligatorio]: ≥0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-04 | inputs.load.motor_inertia_kg_m2 [kg*m2; obligatorio]: ≥0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-05 | inputs.transmission.ratio [1; obligatorio]: >0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-06 | inputs.transmission.efficiency [1; obligatorio]: (0,1] | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-07 | inputs.motion.initial_speed_rad_s [rad/s; obligatorio]: finito con signo físico | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-08 | inputs.motion.final_speed_rad_s [rad/s; obligatorio]: finito con signo físico | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-09 | inputs.motion.acceleration_time_s [s; obligatorio]: >0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-10 | inputs.cycle.segments[].duration_s [s; obligatorio en segmento]: >0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-11 | inputs.cycle.segments[].speed_rad_s [rad/s; obligatorio en segmento]: finito | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-12 | inputs.cycle.segments[].torque_nm [N*m; obligatorio en segmento]: finito | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-13 | inputs.braking.torque_nm [N*m; opcional]: >0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-14 | inputs.braking.initial_speed_rad_s [rad/s; opcional]: finito | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-15 | inputs.braking.final_speed_rad_s [rad/s; opcional]: finito | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-16 | inputs.thermal.resistance_k_per_w [K/W; obligatorio]: >0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-17 | inputs.thermal.time_constant_s [s; obligatorio]: >0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-18 | inputs.thermal.motor_efficiency [1; obligatorio]: (0,1] | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-19 | inputs.thermal.standstill_excitation [enum; opcional]: auto\ | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-20 | inputs.thermal.motor_family [enum; opcional si hay grupo eléctrico]: 7 familias | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-21 | inputs.thermal.winding_resistance_ohm [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-22 | inputs.thermal.torque_constant_nm_per_a [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-23 | inputs.thermal.stator_resistance_ohm [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-24 | inputs.thermal.rotor_resistance_ohm [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-25 | inputs.thermal.magnetizing_inductance_h [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-26 | inputs.thermal.rotor_inductance_h [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-27 | inputs.thermal.rotor_flux_wb [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-28 | inputs.thermal.field_resistance_ohm [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-29 | inputs.thermal.field_current_a [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-30 | inputs.thermal.phase_resistance_ohm [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-31 | inputs.thermal.holding_current_a [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-32 | inputs.thermal.holding_torque_nm [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-33 | inputs.thermal.energized_phases [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-34 | inputs.thermal.minimum_inductance_h [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-35 | inputs.thermal.maximum_inductance_h [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-36 | inputs.thermal.saturation_current_a [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-37 | inputs.thermal.rotor_teeth [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-38 | inputs.thermal.maximum_current_a [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-39 | inputs.thermal.pole_pairs [unidad declarada/1; opcional condicionado]: grupo completo por familia; positivos/órdenes | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-40 | inputs.limits.max_speed_rad_s [rad/s; opcional]: ≥0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-41 | inputs.limits.max_torque_nm [N*m; opcional]: ≥0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-42 | inputs.limits.max_power_w [W; opcional]: ≥0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-43 | inputs.limits.max_ambient_temperature_c [C; opcional]: finito | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-44 | inputs.environment.ambient_temperature_c [C; opcional]: finito | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-45 | inputs.environment.altitude_m [m; opcional]: finito | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-46 | inputs.environment.cooling [texto; opcional]: metadato no usado por ley | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-47 | inputs.supply.voltage_v [V; opcional]: >0 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-48 | inputs.catalog_candidates [lista texto; opcional]: sólo referencias declaradas | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-49 | inputs.correlations[].path_a [texto/texto/1; opcional]: coeficiente en [-1,1], único por par | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-50 | inputs.correlations[].path_b [texto/texto/1; opcional]: coeficiente en [-1,1], único por par | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-51 | inputs.correlations[].coefficient [texto/texto/1; opcional]: coeficiente en [-1,1], único por par | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-52 | inputs.*.uncertainty.status [enum; opcional]: cuantificada\ | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-53 | inputs.*.uncertainty.value [unidad de entrada; condicional]: ≥0, finito | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-54 | inputs.*.uncertainty.unit [unidad; condicional]: igual a la entrada | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-55 | inputs.*.uncertainty.coverage [texto; opcional]: metadatos | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-56 | inputs.*.uncertainty.confidence [texto; opcional]: metadatos | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-57 | inputs.*.uncertainty.method_ref [texto; opcional]: metadatos | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-58 | inputs.*.uncertainty.source_ref [texto; opcional]: metadatos | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-59 | selection.components[].catalog_ref [referencia; opcional]: componente B22 existente | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-60 | study.study_id [id; obligatorio]: referencias proyecto | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-61 | study.project_id [id; obligatorio]: referencias proyecto | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-62 | study.installation_id [id; obligatorio]: referencias proyecto | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-63 | study.asset_id [id; obligatorio]: referencias proyecto | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-64 | study.mode [enum/texto; obligatorio]: contrato B42 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-65 | study.method_version [enum/texto; obligatorio]: contrato B42 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B42-66 | study.status [enum/texto; obligatorio]: contrato B42 | validate_sizing/_calculate/_selection | test_engineering_sizing + robustness + inventario F-01 | D+I+E |
| B43-01 | application.application_id [id; obligatorio]: =record_id | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-02 | application.kind [enum; obligatorio]: conveyor,pump,fan,compressor,hoist,positioning,winding,multi_axis | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-03 | application.project_id [id; obligatorio]: referencias B41 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-04 | application.installation_id [id; obligatorio]: referencias B41 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-05 | application.asset_id [id; obligatorio]: referencias B41 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-06 | application.axis_id [id; obligatorio]: referencias B41 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-07 | application.model_version [texto; obligatorio]: controlcore.application.<kind>/1 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-08 | application.compressor_type [enum; condicional]: reciprocating\ | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-09 | application.axes[].axis_id [id; condicional multi_axis]: ≥2 ejes, únicos | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-10 | application.axes[].inertia_kg_m2 [kg*m2; condicional]: >0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-11 | application.axes[].max_speed_rad_s [rad/s; condicional]: >0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-12 | application.axes[].max_torque_nm [N*m; condicional]: >0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-13 | application.axes[].ratio [1; opcional]: >0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-14 | application.axes[].offset_rad [rad; opcional]: finito | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-15 | application.axes[].following_error_limit_rad [rad; opcional]: >0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-16 | application.kinematic_relations[].relation_id [id; opcional]: único | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-17 | application.kinematic_relations[].kind [enum; opcional]: rigid_gearing\ | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-18 | application.kinematic_relations[].master_axis [id; opcional]: ejes existentes | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-19 | application.kinematic_relations[].follower_axis [id; opcional]: ejes existentes | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-20 | application.kinematic_relations[].ratio [1; opcional]: >0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-21 | application.kinematic_relations[].offset_rad [rad; opcional]: finito | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-22 | application.kinematic_relations[].stiffness_nm_rad [N*m/rad; opcional]: ≥0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-23 | application.kinematic_relations[].damping_nms_rad [N*m*s/rad; opcional]: ≥0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-24 | parameters.mass_kg [conveyor] [kg; obligatorio]: dominio de conveyor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-25 | parameters.belt_speed_m_s [conveyor] [m/s; obligatorio]: dominio de conveyor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-26 | parameters.friction_coefficient [conveyor] [1; obligatorio]: dominio de conveyor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-27 | parameters.incline_deg [conveyor] [deg; obligatorio]: dominio de conveyor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-28 | parameters.pulley_radius_m [conveyor] [m; obligatorio]: dominio de conveyor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-29 | parameters.gear_ratio [conveyor] [1; obligatorio]: dominio de conveyor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-30 | parameters.gear_efficiency [conveyor] [1; obligatorio]: dominio de conveyor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-31 | parameters.flow_m3_s [pump] [m3/s; obligatorio]: dominio de pump; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-32 | parameters.head_m [pump] [m; obligatorio]: dominio de pump; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-33 | parameters.density_kg_m3 [pump] [kg/m3; obligatorio]: dominio de pump; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-34 | parameters.efficiency [pump] [1; obligatorio]: dominio de pump; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-35 | parameters.static_head_m [pump] [m; obligatorio]: finito con signo (altura estática firmada; DEC-ROB-04-001) | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-36 | parameters.rated_speed_rad_s [pump] [rad/s; obligatorio]: dominio de pump; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-37 | parameters.flow_m3_s [fan] [m3/s; obligatorio]: dominio de fan; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-38 | parameters.pressure_pa [fan] [Pa; obligatorio]: dominio de fan; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-39 | parameters.density_kg_m3 [fan] [kg/m3; obligatorio]: dominio de fan; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-40 | parameters.efficiency [fan] [1; obligatorio]: dominio de fan; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-41 | parameters.rated_speed_rad_s [fan] [rad/s; obligatorio]: dominio de fan; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-42 | parameters.flow_m3_s [compressor] [m3/s; obligatorio]: dominio de compressor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-43 | parameters.suction_pressure_pa [compressor] [Pa; obligatorio]: dominio de compressor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-44 | parameters.discharge_pressure_pa [compressor] [Pa; obligatorio]: dominio de compressor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-45 | parameters.efficiency [compressor] [1; obligatorio]: dominio de compressor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-46 | parameters.rated_speed_rad_s [compressor] [rad/s; obligatorio]: dominio de compressor; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-47 | parameters.mass_kg [hoist] [kg; obligatorio]: dominio de hoist; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-48 | parameters.gravity_m_s2 [hoist] [m/s2; obligatorio]: dominio de hoist; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-49 | parameters.radius_m [hoist] [m; obligatorio]: dominio de hoist; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-50 | parameters.counterweight_kg [hoist] [kg; obligatorio]: dominio de hoist; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-51 | parameters.brake_torque_nm [hoist] [N*m; obligatorio]: dominio de hoist; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-52 | parameters.speed_m_s [hoist] [m/s; obligatorio]: dominio de hoist; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-53 | parameters.mass_kg [positioning] [kg; obligatorio]: dominio de positioning; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-54 | parameters.inertia_kg_m2 [positioning] [kg*m2; obligatorio]: dominio de positioning; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-55 | parameters.stroke_m [positioning] [m; obligatorio]: dominio de positioning; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-56 | parameters.acceleration_m_s2 [positioning] [m/s2; obligatorio]: dominio de positioning; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-57 | parameters.deceleration_m_s2 [positioning] [m/s2; obligatorio]: dominio de positioning; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-58 | parameters.dwell_s [positioning] [s; obligatorio]: dominio de positioning; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-59 | parameters.precision_m [positioning] [m; obligatorio]: dominio de positioning; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-60 | parameters.friction_nm [positioning] [N*m; obligatorio]: dominio de positioning; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-61 | parameters.tension_n [winding] [N; obligatorio]: dominio de winding; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-62 | parameters.radius_min_m [winding] [m; obligatorio]: dominio de winding; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-63 | parameters.radius_max_m [winding] [m; obligatorio]: dominio de winding; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-64 | parameters.width_m [winding] [m; obligatorio]: dominio de winding; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-65 | parameters.line_speed_m_s [winding] [m/s; obligatorio]: dominio de winding; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-66 | parameters.inertia_kg_m2 [winding] [kg*m2; obligatorio]: dominio de winding; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-67 | parameters.taper [winding] [1; obligatorio]: dominio de winding; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-68 | parameters.sync_tolerance_rad [multi_axis] [rad; obligatorio]: dominio de multi_axis; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-69 | parameters.coupling_stiffness_nm_rad [multi_axis] [N*m/rad; obligatorio]: dominio de multi_axis; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-70 | parameters.max_speed_rad_s [multi_axis] [rad/s; obligatorio]: dominio de multi_axis; ver validación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-71 | parameters.thermodynamic_model [compressor] [unidad contractual; opcional]: tipo/unidad/dominio validados | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-72 | parameters.suction_temperature_k [compressor] [unidad contractual; opcional]: tipo/unidad/dominio validados | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-73 | parameters.specific_heat_ratio [compressor] [unidad contractual; opcional]: tipo/unidad/dominio validados | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-74 | parameters.gas_constant_j_kg_k [compressor] [unidad contractual; opcional]: tipo/unidad/dominio validados | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-75 | parameters.drive_radius_m [positioning] [unidad contractual; opcional]: tipo/unidad/dominio validados | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-76 | parameters.angular_acceleration_rad_s2 [positioning] [unidad contractual; opcional]: tipo/unidad/dominio validados | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-77 | parameters.coupling_damping_nms_rad [multi_axis] [unidad contractual; opcional]: tipo/unidad/dominio validados | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-78 | parameters.inertia_kg_m2 [inercia genérica] [kg*m2; opcional]: >0; usada en simulación | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-79 | operating_envelope.max_speed_rad_s [rad/s\; N*m\]: W\ | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-80 | operating_envelope.max_torque_nm [rad/s\; N*m\]: W\ | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-81 | operating_envelope.max_power_w [rad/s\; N*m\]: W\ | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-82 | operating_envelope.max_acceleration_rad_s2 [rad/s\; N*m\]: W\ | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-83 | operating_envelope.temperature_range_c.min [C; opcional]: min≤max | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-84 | operating_envelope.temperature_range_c.max [C; opcional]: min≤max | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-85 | operating_envelope.duty_cycle [texto; opcional]: metadato | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-86 | operating_envelope.interlocks [lista texto; opcional]: referencias | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-87 | interface.inputs [listas; opcional]: estructura tipada | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-88 | interface.outputs [listas; opcional]: estructura tipada | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-89 | interface.axis_refs [listas; opcional]: estructura tipada | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-90 | interface [objeto; opcional]: metadato | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-91 | simulation_binding.model_ref [referencia; obligatorio]: objetos con id | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-92 | simulation_binding.scenario_ref [referencia; obligatorio]: objetos con id | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-93 | simulation_binding.seed [entero ≥0; condicional simulado]: requerido data_mode=simulado | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-94 | simulation_binding.data_mode [enum; obligatorio]: fisico\ | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-95 | simulation_binding.clock_domain [enum; obligatorio]: simulated\ | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-96 | simulation_binding.time_scale [cadena decimal; opcional]: >0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-97 | simulation_binding.family [texto; opcional en carga]: catálogo B7/B9 al simular | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-98 | simulation_binding.variant [texto; opcional en carga]: catálogo B7/B9 al simular | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-99 | constraints.interlocks [lista texto; opcional]: referencias | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-100 | constraints.coupling_damping_nms_rad [N*m*s/rad; opcional]: ≥0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-101 | evaluate.speed_rad_s [rad/s; obligatorio]: ≥0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-102 | simulate.steps [entero; opcional]: 0..1,000,000 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-103 | simulate.dt_s [s; opcional]: >0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-104 | simulate.motor_torque_nm [N*m; opcional]: finito | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-105 | simulate-core.steps [entero; opcional]: 1..1,000,000 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-106 | simulate-multiaxis.master_rpm [rpm; opcional]: finito | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-107 | simulate-multiaxis.duration_ms [ms; opcional]: 1..60,000 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-108 | simulate-multiaxis.fault_axis [entero/texto; opcional]: eje existente/falla admitida | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-109 | simulate-multiaxis.fault [entero/texto; opcional]: eje existente/falla admitida | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-110 | simulate-multiaxis.disturbance_axis [entero/decimal; opcional]: eje existente/par | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-111 | simulate-multiaxis.disturbance_torque_nm [entero/decimal; opcional]: eje existente/par | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-112 | simulate-multiaxis.coupling [booleano/entero; opcional]: seed≥0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B43-113 | simulate-multiaxis.seed [booleano/entero; opcional]: seed≥0 | validate_application/compute_load_model | test_engineering_applications + multiaxis + robustness + final sign test | D+I+E |
| B44-01 | study.tuning_id [id; obligatorio]: =record_id | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-02 | study.project_id [id; obligatorio]: referencias B41 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-03 | study.installation_id [id; obligatorio]: referencias B41 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-04 | study.asset_id [id; obligatorio]: referencias B41 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-05 | study.axis_id [id; obligatorio]: referencias B41 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-06 | study.mode [enum; obligatorio]: offline\ | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-07 | study.controller [enum; obligatorio]: pi_speed\ | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-08 | study.objective [texto; obligatorio]: — | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-09 | study.method_version [texto; obligatorio]: controlcore.tuning.method/1 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-10 | study.status [enum; obligatorio]: — | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-11 | plant_model.model_ref [referencia; opcional]: B7/B9/modelo | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-12 | plant_model.structure [texto; obligatorio]: first_order\ | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-13 | plant_model.order [entero; obligatorio]: ≥1 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-14 | plant_model.parameters.gain.value [1; obligatorio]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-15 | plant_model.parameters.gain.unit [1; obligatorio]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-16 | plant_model.parameters.tau_s.value [s; obligatorio]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-17 | plant_model.parameters.tau_s.unit [s; obligatorio]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-18 | plant_model.parameters.*.data_class [metadatos; opcional]: — | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-19 | plant_model.parameters.*.source_ref [metadatos; opcional]: — | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-20 | plant_model.parameters.*.validity [metadatos; opcional]: — | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-21 | plant_model.parameters.*.uncertainty [metadatos; opcional]: — | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-22 | plant_model.validity [objeto; opcional]: dominio declarado | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-23 | plant_model.source [texto; opcional]: identificado\ | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-24 | experiment.excitation [enum; obligatorio]: step | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-25 | experiment.amplitude.value [1; obligatorio]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-26 | experiment.amplitude.unit [1; obligatorio]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-27 | experiment.duration_s [s; obligatorio]: >0; duration/dt≤1,000,000 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-28 | experiment.sample_period_s [s; obligatorio]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-29 | experiment.seed [entero ≥0; condicional]: no booleano; obligatorio con ruido/simulación | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-30 | experiment.safety_limits.max_speed_rad_s [rad/s; obligatorio]: objeto valor/unidad o decimal | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-31 | experiment.safety_limits.max_current_a [A; obligatorio]: objeto valor/unidad o decimal | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-32 | experiment.safety_limits.max_temperature_c [C; obligatorio]: objeto valor/unidad o decimal | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-33 | algorithm.name [enum; obligatorio]: least_squares\ | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-34 | algorithm.version [texto; obligatorio]: no vacío | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-35 | algorithm.objective [texto; obligatorio]: no vacío | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-36 | algorithm.constraints.kp_max [decimales; opcional con defaults]: finitos; restricciones de sintonía | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-37 | algorithm.constraints.ki_max [decimales; opcional con defaults]: finitos; restricciones de sintonía | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-38 | algorithm.constraints.actuator_max [decimales; opcional con defaults]: finitos; restricciones de sintonía | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-39 | algorithm.constraints.overshoot_max_pct [decimales; opcional con defaults]: finitos; restricciones de sintonía | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-40 | algorithm.constraints.settling_max_s [decimales; opcional con defaults]: finitos; restricciones de sintonía | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-41 | algorithm.constraints.tracking_time_s [decimales; opcional con defaults]: finitos; restricciones de sintonía | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-42 | algorithm.constraints.feedback_delay_samples [entero; opcional]: 0..50 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-43 | algorithm.constraints.settling_hold_samples [entero; opcional]: ≥1 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-44 | algorithm.convergence.tolerance [1; obligatorio]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-45 | algorithm.convergence.max_iterations [entero; obligatorio]: ≥1 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-46 | results.gains.kp [objeto valor/unidad; resultado]: unidad 1, 1/s, s | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-47 | results.gains.ki [objeto valor/unidad; resultado]: unidad 1, 1/s, s | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-48 | results.gains.kd [objeto valor/unidad; resultado]: unidad 1, 1/s, s | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-49 | results.margins.phase_margin_deg [deg/bool; resultado]: margen requerido; stable=false rechazado | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-50 | results.margins.stable [deg/bool; resultado]: margen requerido; stable=false rechazado | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-51 | results.convergence.converged [bool; resultado]: debe ser true | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-52 | application.requires_approval [objeto; resultado/control]: aprobación B17 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-53 | application.configuration_ref [objeto; resultado/control]: aprobación B17 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-54 | application.applied [objeto; resultado/control]: aprobación B17 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-55 | application.verification [objeto; resultado/control]: aprobación B17 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-56 | identification.samples[].input [decimal; entrada identificación]: ≥10 muestras, finitas | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-57 | identification.samples[].output [decimal; entrada identificación]: ≥10 muestras, finitas | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B44-58 | identification.sample_period_s [s; entrada identificación]: >0 | validate_tuning/tune/_check_simulation_budget | test_engineering_tuning + robustness + inventario + final budget/decimal | D+I+E |
| B45-01 | sequence.sequence_id [texto/id; obligatorio]: identificadores/enums | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-02 | sequence.project_id [texto/id; obligatorio]: identificadores/enums | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-03 | sequence.installation_id [texto/id; obligatorio]: identificadores/enums | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-04 | sequence.language [texto/id; obligatorio]: identificadores/enums | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-05 | sequence.profile [texto/id; obligatorio]: identificadores/enums | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-06 | sequence.standard_ref [texto/id; obligatorio]: identificadores/enums | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-07 | sequence.status [texto/id; obligatorio]: identificadores/enums | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-08 | interface.inputs[].name [texto; obligatorio]: nombre único; fuente y unidad | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-09 | interface.inputs[].type [texto; obligatorio]: nombre único; fuente y unidad | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-10 | interface.inputs[].unit [texto; obligatorio]: nombre único; fuente y unidad | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-11 | interface.inputs[].source_ref [texto; obligatorio]: nombre único; fuente y unidad | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-12 | interface.outputs[].name [texto; obligatorio]: command_ref B16 | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-13 | interface.outputs[].type [texto; obligatorio]: command_ref B16 | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-14 | interface.outputs[].command_ref [texto; obligatorio]: command_ref B16 | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-15 | interface.internal_vars[].name [texto; opcional]: nombre único | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-16 | interface.internal_vars[].type [texto; opcional]: nombre único | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-17 | interface.io_mapping [lista; opcional]: tipo lista | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-18 | interface.axis_refs [lista; opcional]: texto o {axis_id,source_ref} | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-19 | steps[].step_id [id; obligatorio]: único | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-20 | steps[].name [texto; opcional]: — | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-21 | steps[].initial [bool; obligatorio exactamente uno]: — | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-22 | steps[].position [objeto; opcional]: tipo objeto | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-23 | steps[].actions[].qualifier [enum; condicional]: S\ | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-24 | steps[].actions[].action_ref [texto; condicional]: salida declarada | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-25 | steps[].actions[].duration_ms [entero ≥0\; null]: opcional | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-26 | transitions[].transition_id [id; obligatorio]: único | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-27 | transitions[].source_step_ids [listas id; obligatorio]: etapas existentes | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-28 | transitions[].target_step_ids [listas id; obligatorio]: etapas existentes | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-29 | transitions[].condition.expression_ref [texto/objeto; obligatorio]: expresión válida | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-30 | transitions[].condition.expression [texto/objeto; obligatorio]: expresión válida | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-31 | expressions.op [enum; obligatorio]: and\ | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-32 | expressions.var [operandos; condicional]: variables declaradas; const finita | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-33 | expressions.const [operandos; condicional]: variables declaradas; const finita | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-34 | expressions.arg [operandos; condicional]: variables declaradas; const finita | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-35 | expressions.left [operandos; condicional]: variables declaradas; const finita | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-36 | expressions.right [operandos; condicional]: variables declaradas; const finita | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-37 | expressions.args [operandos; condicional]: variables declaradas; const finita | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-38 | branches[].branch_id [id/enum/lista/enum; opcional]: ≥2 ramas; all\ | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-39 | branches[].type [id/enum/lista/enum; opcional]: ≥2 ramas; all\ | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-40 | branches[].branch_ids [id/enum/lista/enum; opcional]: ≥2 ramas; all\ | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-41 | branches[].synchronization [id/enum/lista/enum; opcional]: ≥2 ramas; all\ | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-42 | timing.scan_period_ms [entero ms; obligatorio]: >0 | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-43 | timing.time_base_ms [entero ms; obligatorio]: >0 | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-44 | timing.watchdog_ms [entero ms; obligatorio]: ≥scan_period | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-45 | semantics.firing_policy [enum; obligatorio]: deterministic_single_scan | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-46 | semantics.max_transitions_per_scan [entero; obligatorio]: ≥1; L2≤64 al cargar | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-47 | compiled.artifact_version [artefacto; resultado]: SHA-256 y versión | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-48 | compiled.compiler_version [artefacto; resultado]: SHA-256 y versión | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-49 | compiled.source_hash [artefacto; resultado]: SHA-256 y versión | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-50 | compiled.steps [artefacto; resultado]: SHA-256 y versión | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-51 | compiled.transitions [artefacto; resultado]: SHA-256 y versión | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-52 | compiled.variables [artefacto; resultado]: SHA-256 y versión | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-53 | compile request [id; operación]: compila documento aprobado | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-54 | runtime.scan.inputs[].value [bool/valor; runtime]: valores por variable; error→seguro | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-55 | runtime.scan.inputs[].valid [bool/valor; runtime]: valores por variable; error→seguro | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-56 | runtime.scan.now_ms [entero; runtime]: ≥0 | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B45-57 | runtime L2 plan limits [capacidad fija; runtime]: 1024 etapas, 4096 transiciones/acciones, 256 variables/salidas, 8192 nodos, 64 trans/scan | validate_sequence/compile_sequence + runtime SFC | test_engineering_sequences + test_sequence_l2 + robustness + final L2/L3 | D+I+E |
| B46-01 | protocol.protocol_id [id; obligatorio]: =record_id | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-02 | protocol.project_id [texto; obligatorio]: no vacío | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-03 | protocol.installation_id [texto; obligatorio]: no vacío | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-04 | protocol.objective [texto; obligatorio]: no vacío | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-05 | protocol.scope.asset_ids [listas texto; obligatorio]: tipo lista | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-06 | protocol.scope.axis_ids [listas texto; obligatorio]: tipo lista | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-07 | protocol.mode [enum; obligatorio]: virtual | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-08 | protocol.safety [enum; obligatorio]: sin_energizacion | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-09 | protocol.roles [listas enum; obligatorio]: tecnico\ | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-10 | protocol.status [enum; obligatorio]: — | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-11 | preconditions[].kind [texto/id; obligatorio]: condición verificable | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-12 | preconditions[].record_id [texto/id; obligatorio]: condición verificable | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-13 | preconditions[].reference [texto/id; obligatorio]: condición verificable | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-14 | cases[].case_id [id; obligatorio]: único en protocolo | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-15 | cases[].scenario_ref [referencia; obligatorio]: id/versión B12/B21 | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-16 | cases[].setup [objeto; obligatorio]: estado inicial declarado | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-17 | cases[].steps [lista objetos; obligatorio]: acciones observables | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-18 | cases[].expected.metric [texto/decimal/texto/decimal; obligatorio]: unidad y tolerancia; valor decimal | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-19 | cases[].expected.value [texto/decimal/texto/decimal; obligatorio]: unidad y tolerancia; valor decimal | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-20 | cases[].expected.unit [texto/decimal/texto/decimal; obligatorio]: unidad y tolerancia; valor decimal | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-21 | cases[].expected.tolerance [texto/decimal/texto/decimal; obligatorio]: unidad y tolerancia; valor decimal | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-22 | cases[].abort_conditions[].quantity [texto/enum/decimal; condicional]: operador y umbral | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-23 | cases[].abort_conditions[].op [texto/enum/decimal; condicional]: operador y umbral | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-24 | cases[].abort_conditions[].value [texto/enum/decimal; condicional]: operador y umbral | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-25 | cases[].evidence_required [lista texto; obligatorio]: evidencia mínima | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-26 | cases[].simulation.model [enum; obligatorio]: first_order\ | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-27 | simulation.gain [decimal; first_order]: gain/tau>0; salida finita | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-28 | simulation.tau_s [decimal; first_order]: gain/tau>0; salida finita | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-29 | simulation.initial_output [decimal; first_order]: gain/tau>0; salida finita | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-30 | simulation.sample_period_ms [entero ms; obligatorio]: >0; muestras≤1,000,000 | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-31 | simulation.duration_ms [entero ms; obligatorio]: >0; muestras≤1,000,000 | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-32 | simulation.inputs[].at_ms [entero/decimal; opcional]: tiempo/valor finito | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-33 | simulation.inputs[].value [entero/decimal; opcional]: tiempo/valor finito | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-34 | simulation.faults[].at_ms [entero/enum/bool; opcional]: active booleano; falla admitida | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-35 | simulation.faults[].fault [entero/enum/bool; opcional]: active booleano; falla admitida | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-36 | simulation.faults[].active [entero/enum/bool; opcional]: active booleano; falla admitida | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-37 | simulation.noise_sigma [decimal; opcional]: ≥0 | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-38 | simulation.family [texto; core_family]: catálogo B7/B9 de 16 variantes | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-39 | simulation.variant [texto; core_family]: catálogo B7/B9 de 16 variantes | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-40 | simulation.commands[].at_ms [entero/enum/decimal; core_family]: enable\ | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-41 | simulation.commands[].type [entero/enum/decimal; core_family]: enable\ | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-42 | simulation.commands[].reference_rpm [entero/enum/decimal; core_family]: enable\ | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-43 | simulation.seed [entero ≥0; opcional]: reproducibilidad | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-44 | execution.seed [entero/id; operación]: semilla de ejecución | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-45 | execution.run_id [entero/id; operación]: semilla de ejecución | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-46 | verdict [resultado; resultado]: informe B40 y evidencia | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-47 | evidence [resultado; resultado]: informe B40 y evidencia | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-48 | traceability [resultado; resultado]: informe B40 y evidencia | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B46-49 | report request [id; operación]: genera informe B40 | validate_protocol/_check_sample_budget + execute_protocol | test_engineering_commissioning + robustness + inventario + final budget | D+I+E |
| B39-01 | contract [texto/entero; obligatorio]: controlcore.spatial/1 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-02 | schema_version [texto/entero; obligatorio]: controlcore.spatial/1 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-03 | spatial_id [texto/entero; obligatorio]: controlcore.spatial/1 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-04 | revision [texto/entero; obligatorio]: controlcore.spatial/1 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-05 | title [texto/entero; obligatorio]: controlcore.spatial/1 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-06 | units.length [enum; obligatorio]: mm\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-07 | units.angle [enum; obligatorio]: mm\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-08 | coordinate_system.x [enum; obligatorio]: right\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-09 | coordinate_system.y [enum; obligatorio]: right\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-10 | coordinate_system.rotation [enum; obligatorio]: right\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-11 | metadata [objeto; opcional]: metadatos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-12 | integrity.algorithm [SHA-256/hash; obligatorio]: hash verificado | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-13 | integrity.digest [SHA-256/hash; obligatorio]: hash verificado | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-14 | frames[].frame_id [id/enum/ref/punto/deg/rect/mm; obligatorio salvo opcionales]: transformaciones finitas; un root site sin ciclos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-15 | frames[].kind [id/enum/ref/punto/deg/rect/mm; obligatorio salvo opcionales]: transformaciones finitas; un root site sin ciclos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-16 | frames[].parent_id [id/enum/ref/punto/deg/rect/mm; obligatorio salvo opcionales]: transformaciones finitas; un root site sin ciclos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-17 | frames[].name [id/enum/ref/punto/deg/rect/mm; obligatorio salvo opcionales]: transformaciones finitas; un root site sin ciclos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-18 | frames[].origin_mm [id/enum/ref/punto/deg/rect/mm; obligatorio salvo opcionales]: transformaciones finitas; un root site sin ciclos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-19 | frames[].rotation_deg [id/enum/ref/punto/deg/rect/mm; obligatorio salvo opcionales]: transformaciones finitas; un root site sin ciclos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-20 | frames[].extent_mm [id/enum/ref/punto/deg/rect/mm; obligatorio salvo opcionales]: transformaciones finitas; un root site sin ciclos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-21 | frames[].elevation_mm [id/enum/ref/punto/deg/rect/mm; obligatorio salvo opcionales]: transformaciones finitas; un root site sin ciclos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-22 | placements[].placement_id [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-23 | placements[].frame_id [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-24 | placements[].equipment_ref [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-25 | placements[].symbol_id [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-26 | placements[].catalog_ref [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-27 | placements[].family [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-28 | placements[].variant [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-29 | placements[].equipment_kind [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-30 | placements[].anchor_mm [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-31 | placements[].rotation_deg [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-32 | placements[].footprint_mm [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-33 | placements[].layer_id [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-34 | placements[].z_index [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-35 | placements[].alias_of [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-36 | placements[].provenance [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-37 | placements[].metadata [id/ref/punto/rect/enum; obligatorio salvo opcionales]: IDs únicos; referencias marco/capa/símbolo; geometría finita | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-38 | layers[].layer_id [id/texto/enum/entero/bool/decimal; obligatorio salvo opcionales]: IDs únicos; kind válido | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-39 | layers[].id [id/texto/enum/entero/bool/decimal; obligatorio salvo opcionales]: IDs únicos; kind válido | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-40 | layers[].name [id/texto/enum/entero/bool/decimal; obligatorio salvo opcionales]: IDs únicos; kind válido | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-41 | layers[].kind [id/texto/enum/entero/bool/decimal; obligatorio salvo opcionales]: IDs únicos; kind válido | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-42 | layers[].order [id/texto/enum/entero/bool/decimal; obligatorio salvo opcionales]: IDs únicos; kind válido | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-43 | layers[].visible [id/texto/enum/entero/bool/decimal; obligatorio salvo opcionales]: IDs únicos; kind válido | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-44 | layers[].locked [id/texto/enum/entero/bool/decimal; obligatorio salvo opcionales]: IDs únicos; kind válido | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-45 | layers[].opacity [id/texto/enum/entero/bool/decimal; obligatorio salvo opcionales]: IDs únicos; kind válido | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-46 | routes[].route_id [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-47 | routes[].domain [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-48 | routes[].connection_type [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-49 | routes[].layer_id [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-50 | routes[].from [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-51 | routes[].to [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-52 | routes[].waypoints_mm [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-53 | routes[].functional_connection_ref [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-54 | routes[].bus_ref [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-55 | routes[].provenance [id/enum/endpoint/lista puntos; obligatorio salvo opcionales]: extremos port/anchor/unconnected; waypoints finitos; capas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-56 | annotations[].annotation_id [id/enum/punto/texto/deg; obligatorio salvo opcionales]: referencias válidas; texto | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-57 | annotations[].layer_id [id/enum/punto/texto/deg; obligatorio salvo opcionales]: referencias válidas; texto | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-58 | annotations[].frame_id [id/enum/punto/texto/deg; obligatorio salvo opcionales]: referencias válidas; texto | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-59 | annotations[].anchor_mm [id/enum/punto/texto/deg; obligatorio salvo opcionales]: referencias válidas; texto | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-60 | annotations[].kind [id/enum/punto/texto/deg; obligatorio salvo opcionales]: referencias válidas; texto | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-61 | annotations[].text [id/enum/punto/texto/deg; obligatorio salvo opcionales]: referencias válidas; texto | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-62 | annotations[].rotation_deg [id/enum/punto/texto/deg; obligatorio salvo opcionales]: referencias válidas; texto | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-63 | annotations[].style_ref [id/enum/punto/texto/deg; obligatorio salvo opcionales]: referencias válidas; texto | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-64 | groups[].group_id [id/texto/lista id/id; obligatorio]: colocaciones existentes | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-65 | groups[].name [id/texto/lista id/id; obligatorio]: colocaciones existentes | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-66 | groups[].placement_ids [id/texto/lista id/id; obligatorio]: colocaciones existentes | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-67 | groups[].layer_id [id/texto/lista id/id; obligatorio]: colocaciones existentes | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-68 | bindings.equipment[].spatial_id [id/ref/enum; opcional]: colocación y rol válidos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-69 | bindings.equipment[].functional_id [id/ref/enum; opcional]: colocación y rol válidos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-70 | bindings.equipment[].role [id/ref/enum; opcional]: colocación y rol válidos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-71 | bindings.equipment[].catalog_ref [id/ref/enum; opcional]: colocación y rol válidos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-72 | bindings.telemetry[].binding_id [id/texto/enum/entero; opcional]: unidad/magnitud admitidas; frescura>0 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-73 | bindings.telemetry[].spatial_id [id/texto/enum/entero; opcional]: unidad/magnitud admitidas; frescura>0 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-74 | bindings.telemetry[].quantity [id/texto/enum/entero; opcional]: unidad/magnitud admitidas; frescura>0 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-75 | bindings.telemetry[].unit [id/texto/enum/entero; opcional]: unidad/magnitud admitidas; frescura>0 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-76 | bindings.telemetry[].source [id/texto/enum/entero; opcional]: unidad/magnitud admitidas; frescura>0 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-77 | bindings.telemetry[].aggregation [id/texto/enum/entero; opcional]: unidad/magnitud admitidas; frescura>0 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-78 | bindings.telemetry[].stale_after_ms [id/texto/enum/entero; opcional]: unidad/magnitud admitidas; frescura>0 | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-79 | bindings.alarms[].binding_id [id/texto; opcional]: colocación existente | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-80 | bindings.alarms[].spatial_id [id/texto; opcional]: colocación existente | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-81 | bindings.alarms[].source [id/texto; opcional]: colocación existente | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-82 | bindings.controls[].spatial_id [id/texto/lista; opcional]: colocación existente | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-83 | bindings.controls[].surface [id/texto/lista; opcional]: colocación existente | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-84 | bindings.controls[].commands [id/texto/lista; opcional]: colocación existente | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-85 | bindings.visual[].binding_id [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-86 | bindings.visual[].spatial_id [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-87 | bindings.visual[].property [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-88 | bindings.visual[].part_id [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-89 | bindings.visual[].quantity [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-90 | bindings.visual[].unit [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-91 | bindings.visual[].integration [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-92 | bindings.visual[].sign [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-93 | bindings.visual[].scale [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-94 | bindings.visual[].offset [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-95 | bindings.visual[].clamp [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-96 | bindings.visual[].stale_after_ms [id/enum/texto/decimal/objeto/entero; opcional]: escala/offset finitos; signo±1; frescura>0; sin conflictos | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-97 | relations[].relation_id [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-98 | relations[].kind [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-99 | relations[].from [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-100 | relations[].to [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-101 | relations[].ratio [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-102 | relations[].unit [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-103 | relations[].sign [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-104 | relations[].source [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-105 | relations[].model_ref [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-106 | relations[].metadata [id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto; opcional]: ratio finito y ≠0; unidad ratio\ | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-107 | catalog.contract [objeto; obligatorio catálogo]: controlcore.symbols/1; símbolos/medidas finitas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-108 | catalog.id [objeto; obligatorio catálogo]: controlcore.symbols/1; símbolos/medidas finitas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-109 | catalog.version [objeto; obligatorio catálogo]: controlcore.symbols/1; símbolos/medidas finitas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-110 | catalog.box [objeto; obligatorio catálogo]: controlcore.symbols/1; símbolos/medidas finitas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-111 | catalog.fallback_id [objeto; obligatorio catálogo]: controlcore.symbols/1; símbolos/medidas finitas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-112 | catalog.symbols [objeto; obligatorio catálogo]: controlcore.symbols/1; símbolos/medidas finitas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-113 | catalog.entries [objeto; obligatorio catálogo]: controlcore.symbols/1; símbolos/medidas finitas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-114 | catalog.bindings [objeto; obligatorio catálogo]: controlcore.symbols/1; símbolos/medidas finitas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-115 | symbols.*.ports[] [puerto; opcional]: port_id/domain/connection_types/position_mm/direction/max_connections | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-116 | symbols.*.primitives [geometría; opcional]: primitivas finitas; cotas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-117 | symbols.*.bbox_mm [geometría; opcional]: primitivas finitas; cotas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-118 | symbols.*.rotation_policy [geometría; opcional]: primitivas finitas; cotas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-119 | symbols.*.dimensions_mm [geometría; opcional]: primitivas finitas; cotas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-120 | symbols.*.moving_parts [geometría; opcional]: primitivas finitas; cotas | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-121 | spatial import bundle [ZIP/JSON; operación]: manifiesto, checksums, límites de tamaño | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B39-122 | spatial export bundle [ZIP/JSON; operación]: manifiesto, checksums, límites de tamaño | spatial_contract.validate_* + spatial_store | test_spatial_api/test_b47_contract/robustness + PG espacial + E2E | D+I+E |
| B40-01 | history.sample.sample_id [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-02 | history.sample.installation_id [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-03 | history.sample.asset_id [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-04 | history.sample.axis_id [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-05 | history.sample.magnitude [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-06 | history.sample.unit [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-07 | history.sample.time_ns [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-08 | history.sample.wall_time [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-09 | history.sample.sequence [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-10 | history.sample.value [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-11 | history.sample.sample_status [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-12 | history.sample.quality [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-13 | history.sample.data_mode [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-14 | history.sample.source_kind [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-15 | history.sample.source_ref [id/texto/hash/entero/decimal/enum; obligatorio salvo axis]: value decimal canonical; estados/calidades/modos admitidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-16 | history.period.start [RFC3339/IANA/enum/texto; obligatorio]: rango ordenado; granularidad; timezone válida | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-17 | history.period.end [RFC3339/IANA/enum/texto; obligatorio]: rango ordenado; granularidad; timezone válida | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-18 | history.period.timezone [RFC3339/IANA/enum/texto; obligatorio]: rango ordenado; granularidad; timezone válida | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-19 | history.period.granularity [RFC3339/IANA/enum/texto; obligatorio]: rango ordenado; granularidad; timezone válida | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-20 | history.period.shift_id [RFC3339/IANA/enum/texto; obligatorio]: rango ordenado; granularidad; timezone válida | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-21 | history.query.installation_id [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-22 | history.query.asset_id [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-23 | history.query.axis_id [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-24 | history.query.magnitude [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-25 | history.query.session_id [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-26 | history.query.start [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-27 | history.query.end [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-28 | history.query.start_ns [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-29 | history.query.end_ns [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-30 | history.query.status [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-31 | history.query.limit [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-32 | history.query.cursor [query; opcional]: limit 1..5000; fechas/orden; cursor | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-33 | history.archive.before_ns [entero/texto; obligatorio]: antes de tiempo; motivo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-34 | history.archive.reason [entero/texto; obligatorio]: antes de tiempo; motivo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-35 | report.schema_version [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-36 | report.report_id [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-37 | report.template_ref [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-38 | report.families [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-39 | report.scope [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-40 | report.period [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-41 | report.options [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-42 | report.validation_level [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-43 | report.sections [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-44 | report.metrics [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-45 | report.tables [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-46 | report.series [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-47 | report.findings [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-48 | report.sources [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-49 | report.hashes [contrato; obligatorio]: controlcore.report/1; secciones/métricas/hash válidos | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-50 | report.scope.installation_id [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-51 | report.scope.installation_ids [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-52 | report.scope.authorization_ref [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-53 | report.scope.asset_ids [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-54 | report.scope.axis_ids [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-55 | report.scope.boundary_ids [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-56 | report.scope.circuit_ids [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-57 | report.scope.spatial_id [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-58 | report.scope.scenario_ref [scope; obligatorio]: multiinstalación≥2 + autorización; listas texto | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-59 | report.options.include_simulated [opciones; opcional]: correction_state vigente\ | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-60 | report.options.correction_state [opciones; opcional]: correction_state vigente\ | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-61 | report.options.detail [opciones; opcional]: correction_state vigente\ | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-62 | report.options.reference_scenario_ref [opciones; opcional]: correction_state vigente\ | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-63 | report.options.evaluation_scenario_ref [opciones; opcional]: correction_state vigente\ | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-64 | report.template.template_id [texto; opcional]: plantilla conocida | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-65 | report.template.version [texto; opcional]: plantilla conocida | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-66 | report.preview.families [request; obligatorio]: modelo ReportPreviewRequest | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-67 | report.preview.scope [request; obligatorio]: modelo ReportPreviewRequest | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-68 | report.preview.period [request; obligatorio]: modelo ReportPreviewRequest | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-69 | report.preview.options [request; obligatorio]: modelo ReportPreviewRequest | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-70 | report.preview.template [request; obligatorio]: modelo ReportPreviewRequest | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-71 | report.export.format [enum; obligatorio]: csv\ | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-72 | report.archive.document [objeto/texto; obligatorio]: documento report/1 válido | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-73 | report.archive.reason [objeto/texto; obligatorio]: documento report/1 válido | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-74 | report.metrics[].metric_id [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-75 | report.metrics[].label [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-76 | report.metrics[].magnitude [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-77 | report.metrics[].aggregation [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-78 | report.metrics[].coverage [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-79 | report.metrics[].quality [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-80 | report.metrics[].data_mode [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-81 | report.metrics[].sources [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-82 | report.metrics[].value [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-83 | report.metrics[].unit [métrica; obligatorio]: agregación enum; valor decimal; calidad/modo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-84 | postgres.history_sample.value_numeric [NUMERIC/CHECK; migración]: v4; value no nulo ⇒ numeric no nulo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-85 | postgres.history_sample.constraints [NUMERIC/CHECK; migración]: v4; value no nulo ⇒ numeric no nulo | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B40-86 | postgres.spatial_audit append-only [triggers/constraints; migración]: v6/v7; hash chain/append-only | history_contract/report_contract + stores | test_history/test_reports/test_exports/robustness + PG 42 | D+I+E |
| B47-01 | portfolio.code [CC-P01..CC-P08; obligatorio]: 8 códigos permanentes | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-02 | portfolio.install.projects[].code [lista objetos; obligatorio]: 8 documentos B39/B41/B43-B46 validados | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-03 | portfolio.install.projects[].document [lista objetos; obligatorio]: 8 documentos B39/B41/B43-B46 validados | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-04 | portfolio.install.projects[].catalog [lista objetos; obligatorio]: 8 documentos B39/B41/B43-B46 validados | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-05 | portfolio.simulate.seed [entero ≥0\; null]: opcional | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-06 | portfolio.clone.code [texto; obligatorio]: código/instalación | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-07 | portfolio.clone.name [texto; obligatorio]: código/instalación | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-08 | portfolio.restore [operación; obligatorio]: restaura instalación desde definiciones | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-09 | portfolio.project.document [proyecto B41; obligatorio]: referencias y hashes | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-10 | portfolio.project.parameters [B42/B43; obligatorio]: definiciones declaradas | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-11 | portfolio.project.sequence [B45; obligatorio]: 3 etapas/3 transiciones | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-12 | portfolio.project.commissioning [B46; obligatorio]: protocolos nominal/falla | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-13 | portfolio.project.spatial [B39; obligatorio]: documento y catálogo | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-14 | portfolio.project.signals [B43/B47; obligatorio]: mapeo cinemático declarado | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| B47-15 | portfolio.project.outputs [B43/B47; obligatorio]: mapeo cinemático declarado | portfolio_definitions/portfolio_service/contract | test_portfolio_* + test_b47_* + PG B47 | D+I+E |
| CFG-01 | OcPreventiveA; oc_preventive_a; A; Safety; 0.5; 20.0; 5.5 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-02 | OcTimedA; oc_timed_a; A; Safety; 0.6; 30.0; 7.5 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-03 | OcInstantaneousA; oc_instantaneous_a; A; Safety; 0.7; 100.0; 10.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-04 | OvervoltageV; overvoltage_v; V; Safety; 1.0; 60.0; 27.6 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-05 | UndervoltageV; undervoltage_v; V; Safety; 0.0; 59.0; 20.4 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-06 | MotorWarningC; motor_warning_c; C; Safety; -40.0; 200.0; 100.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-07 | MotorStopC; motor_stop_c; C; Safety; -40.0; 250.0; 115.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-08 | PowerWarningC; power_warning_c; C; Safety; -40.0; 150.0; 80.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-09 | PowerStopC; power_stop_c; C; Safety; -40.0; 200.0; 95.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-10 | MaxReferenceRpm; max_reference_rpm; rpm; Process; 1.0; 3000.0; 3000.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-11 | DefaultRampRpmS; default_ramp_rpm_s; rpm/s; Process; 100.0; 6000.0; 1000.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-12 | SpeedKp; speed_kp; duty/(rad/s); Tuning; 1e-5; 1.0; 0.0150 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-13 | SpeedKi; speed_ki; duty/rad; Tuning; 1e-5; 10.0; 0.0785 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-14 | AntiwindupS; antiwindup_s; s; Tuning; 1e-5; 1.0; 0.0033 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-15 | FilterCutoffHz; filter_cutoff_hz; Hz; Tuning; 1.0; 400.0; 20.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-16 | FamilyMotor; family_motor; code; Process; 0.0; 6.0; 0.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-17 | FamilyVariant; family_variant; code; Process; 0.0; 15.0; 0.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-18 | FamilyMode; family_mode; code; Process; 0.0; 3.0; 1.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-19 | FamilyMaxCurrentA; family_max_current_a; A; Safety; 0.1; 50.0; 10.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-20 | FamilyMaxSpeedRpm; family_max_speed_rpm; rpm; Process; 1.0; 6000.0; 600.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-21 | FamilySpeedKp; family_speed_kp; 1/(rad/s); Tuning; 1e-5; 10.0; 0.02 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-22 | FamilySpeedKi; family_speed_ki; 1/rad; Tuning; 1e-5; 100.0; 0.2 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-23 | FamilyPositionGain; family_position_gain; rad/s/rad; Tuning; 0.01; 100.0; 5.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-24 | FamilyPositionMaxSpeed; family_position_max_speed; rad/s; Process; 0.01; 500.0; 10.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-25 | FamilyPositionAccel; family_position_accel; rad/s^2; Process; 0.01; 2000.0; 50.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-26 | FamilyCurrentKp; family_current_kp; V/A; Tuning; 1e-3; 100.0; 0.4 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-27 | FamilyCurrentKi; family_current_ki; V/(A s); Tuning; 1e-3; 10000.0; 200.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-28 | FamilyFieldCurrentA; family_field_current_a; A; Process; 0.0; 20.0; 1.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-29 | FamilyVfBoost; family_vf_boost; 1; Tuning; 0.0; 0.5; 0.08 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-30 | FamilyVfNominalHz; family_vf_nominal_hz; Hz; Process; 1.0; 400.0; 50.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-31 | FamilySlipGain; family_slip_gain; rad/s/A; Tuning; 0.0; 100.0; 2.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-32 | FamilyStepperAmplitude; family_stepper_amplitude; 1; Tuning; 0.0; 1.0; 0.8 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-33 | FamilySrmTurnOnDeg; family_srm_turn_on_deg; deg; Process; 0.0; 360.0; 180.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-34 | FamilySrmTurnOffDeg; family_srm_turn_off_deg; deg; Process; 0.0; 360.0; 351.0 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| CFG-35 | FamilySrmHysteresisA; family_srm_hysteresis_a; A; Process; 0.001; 5.0; 0.03 | Configuration descriptor ranges + ConfigurationManager | test_config.cpp + API robustness + PG | D+I+E |
| FAM-01 | dc; pmdc; DC permanent magnet | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-02 | dc; separately_excited; DC separately excited | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-03 | dc; shunt; DC shunt | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-04 | dc; series; DC series | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-05 | bldc; trapezoidal; BLDC trapezoidal | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-06 | pmsm; spm; PMSM surface mounted | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-07 | pmsm; ipm; PMSM interior | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-08 | induction; squirrel_cage; Induction squirrel cage | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-09 | induction; wound_rotor; Induction wound rotor | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-10 | synchronous; salient; Synchronous salient | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-11 | synchronous; cylindrical; Synchronous cylindrical | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-12 | stepper; hybrid; Stepper hybrid | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-13 | stepper; permanent_magnet; Stepper permanent magnet | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-14 | stepper; variable_reluctance; Stepper variable reluctance | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-15 | srm; analytic_map; SRM analytic flux map | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| FAM-16 | srm; tabulated_map; SRM tabulated flux map | FamilyRuntime catalog/select + FamilyBench | test_family_runtime/test_integration_link + API + E2E | D+I+E |
| NAT-01 | MotorController::set_position_reference_rad / set_speed_reference; referencia finita/dominio; guardia isfinite; pruebas C++ | guardias C++ isfinite/catálogo + source_digest | test_input_robustness/test_integration_link/test_build_identity | D+I+E |
| NAT-02 | PositionProfile::update(dt, scenario); dt finito >0; guardia isfinite; test_input_robustness | guardias C++ isfinite/catálogo + source_digest | test_input_robustness/test_integration_link/test_build_identity | D+I+E |
| NAT-03 | FamilyBench::set_speed_reference(rpm); rpm finito; guardia antes de cambio de modo | guardias C++ isfinite/catálogo + source_digest | test_input_robustness/test_integration_link/test_build_identity | D+I+E |
| NAT-04 | FamilyBench::select(family,variant); catálogo 7/16; catálogo validado | guardias C++ isfinite/catálogo + source_digest | test_input_robustness/test_integration_link/test_build_identity | D+I+E |
| NAT-05 | Runtime::families / family command/advance/fault; referencias y fallas; API + tests | guardias C++ isfinite/catálogo + source_digest | test_input_robustness/test_integration_link/test_build_identity | D+I+E |
| NAT-06 | SFC native load/scan/abort; capacidad fija y estado seguro; test_sfc_runtime; L2/L3 | guardias C++ isfinite/catálogo + source_digest | test_input_robustness/test_integration_link/test_build_identity | D+I+E |
| NAT-07 | MultiAxisRuntime coupling/relations; ejes/relaciones finitos; test_integration_link; multieje | guardias C++ isfinite/catálogo + source_digest | test_input_robustness/test_integration_link/test_build_identity | D+I+E |
| NAT-08 | pybind source_digest/build identity; SHA-256 de fuentes; test_build_identity | guardias C++ isfinite/catálogo + source_digest | test_input_robustness/test_integration_link/test_build_identity | D+I+E |
| DB-0001 | api_session; token_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0002 | api_session; username; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0003 | api_session; role; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0004 | api_session; expires_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0005 | api_session; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0006 | api_user; username; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0007 | api_user; role; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0008 | api_user; salt; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0009 | api_user; password_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0010 | api_user; active; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0011 | api_user; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0012 | engineering_audit; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0013 | engineering_audit; record_type; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0014 | engineering_audit; record_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0015 | engineering_audit; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0016 | engineering_audit; actor; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0017 | engineering_audit; operation; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0018 | engineering_audit; result; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0019 | engineering_audit; digest; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0020 | engineering_audit; previous_entry_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0021 | engineering_audit; entry_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0022 | engineering_audit; occurred_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0023 | engineering_audit; detail; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0024 | engineering_document; project_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0025 | engineering_document; document_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0026 | engineering_document; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0027 | engineering_document; sha256; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0028 | engineering_document; bytes; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0029 | engineering_document; media_type; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0030 | engineering_document; name; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0031 | engineering_document; content; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0032 | engineering_head; record_type; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0033 | engineering_head; record_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0034 | engineering_head; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0035 | engineering_head; digest; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0036 | engineering_head; status; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0037 | engineering_head; updated_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0038 | engineering_permission; project_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0039 | engineering_permission; subject; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0040 | engineering_permission; capabilities; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0041 | engineering_permission; granted_by; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0042 | engineering_permission; granted_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0043 | engineering_project; project_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0044 | engineering_project; code; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0045 | engineering_project; name; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0046 | engineering_project; timezone; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0047 | engineering_project; status; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0048 | engineering_project; created_by; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0049 | engineering_project; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0050 | engineering_project; updated_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0051 | engineering_revision; record_type; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0052 | engineering_revision; record_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0053 | engineering_revision; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0054 | engineering_revision; previous_revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0055 | engineering_revision; status; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0056 | engineering_revision; digest; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0057 | engineering_revision; content_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0058 | engineering_revision; payload; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0059 | engineering_revision; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0060 | engineering_revision; actor; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0061 | engineering_revision; operation; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0062 | history_archive; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0063 | history_archive; archive_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0064 | history_archive; installation_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0065 | history_archive; category; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0066 | history_archive; cutoff_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0067 | history_archive; path; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0068 | history_archive; sha256; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0069 | history_archive; bytes; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0070 | history_archive; rows; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0071 | history_archive; actor; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0072 | history_archive; reason; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0073 | history_archive; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0074 | history_archive; table_name; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0075 | history_event_projection; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0076 | history_event_projection; source_event_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0077 | history_event_projection; session_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0078 | history_event_projection; installation_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0079 | history_event_projection; asset_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0080 | history_event_projection; axis_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0081 | history_event_projection; event_type; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0082 | history_event_projection; severity; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0083 | history_event_projection; state; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0084 | history_event_projection; code; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0085 | history_event_projection; cause; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0086 | history_event_projection; context; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0087 | history_event_projection; correlation; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0088 | history_event_projection; time_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0089 | history_event_projection; wall_time; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0090 | history_event_projection; source_kind; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0091 | history_event_projection; source_ref; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0092 | history_event_projection; recorded_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0093 | history_gap; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0094 | history_gap; gap_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0095 | history_gap; session_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0096 | history_gap; installation_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0097 | history_gap; asset_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0098 | history_gap; start_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0099 | history_gap; end_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0100 | history_gap; cause; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0101 | history_gap; quality; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0102 | history_gap; dropped; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0103 | history_gap; recorded_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0104 | history_retention_policy; category; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0105 | history_retention_policy; enabled; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0106 | history_retention_policy; days; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0107 | history_retention_policy; updated_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0108 | history_sample; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0109 | history_sample; sample_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0110 | history_sample; session_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0111 | history_sample; installation_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0112 | history_sample; asset_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0113 | history_sample; axis_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0114 | history_sample; magnitude; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0115 | history_sample; unit; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0116 | history_sample; time_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0117 | history_sample; wall_time; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0118 | history_sample; sequence; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0119 | history_sample; value; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0120 | history_sample; value_numeric; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0121 | history_sample; sample_status; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0122 | history_sample; quality; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0123 | history_sample; data_mode; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0124 | history_sample; source_kind; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0125 | history_sample; source_ref; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0126 | history_sample; recorded_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0127 | history_session; session_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0128 | history_session; installation_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0129 | history_session; clock_domain; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0130 | history_session; time_scale; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0131 | history_session; seed; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0132 | history_session; origin; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0133 | history_session; family; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0134 | history_session; variant; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0135 | history_session; configuration_version; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0136 | history_session; configuration_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0137 | history_session; scenario_ref; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0138 | history_session; started_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0139 | history_session; started_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0140 | history_session; ended_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0141 | history_session; ended_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0142 | history_session; recorded_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0143 | history_state_interval; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0144 | history_state_interval; interval_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0145 | history_state_interval; session_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0146 | history_state_interval; installation_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0147 | history_state_interval; asset_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0148 | history_state_interval; axis_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0149 | history_state_interval; state; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0150 | history_state_interval; state_code; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0151 | history_state_interval; start_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0152 | history_state_interval; end_ns; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0153 | history_state_interval; start_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0154 | history_state_interval; end_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0155 | history_state_interval; quality; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0156 | history_state_interval; data_mode; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0157 | history_state_interval; source_kind; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0158 | history_state_interval; source_ref; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0159 | history_state_interval; recorded_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0160 | report_document; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0161 | report_document; report_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0162 | report_document; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0163 | report_document; content_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0164 | report_document; installation_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0165 | report_document; period_start; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0166 | report_document; period_end; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0167 | report_document; template_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0168 | report_document; actor; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0169 | report_document; reason; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0170 | report_document; payload; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0171 | report_document; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0172 | report_export; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0173 | report_export; export_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0174 | report_export; report_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0175 | report_export; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0176 | report_export; format; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0177 | report_export; sha256; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0178 | report_export; bytes; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0179 | report_export; actor; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0180 | report_export; manifest; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0181 | report_export; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0182 | schema_migration; version; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0183 | schema_migration; applied_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0184 | spatial_audit; id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0185 | spatial_audit; spatial_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0186 | spatial_audit; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0187 | spatial_audit; actor; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0188 | spatial_audit; operation; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0189 | spatial_audit; result; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0190 | spatial_audit; digest; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0191 | spatial_audit; occurred_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0192 | spatial_audit; detail; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0193 | spatial_audit; previous_entry_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0194 | spatial_audit; entry_hash; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0195 | spatial_audit; chain_version; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0196 | spatial_document; spatial_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0197 | spatial_document; title; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0198 | spatial_document; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0199 | spatial_document; updated_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0200 | spatial_head; spatial_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0201 | spatial_head; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0202 | spatial_head; digest; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0203 | spatial_head; updated_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0204 | spatial_revision; spatial_id; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0205 | spatial_revision; revision; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0206 | spatial_revision; digest; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0207 | spatial_revision; payload; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0208 | spatial_revision; catalog; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0209 | spatial_revision; created_at; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0210 | spatial_revision; actor; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
| DB-0211 | spatial_revision; operation; columna/tabla; validador Python + SQL/constraints/migraciones | SQL CHECK/FK/triggers/migraciones + store | PostgreSQL aislado 42 passed | D+I+E |
