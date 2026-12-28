# CC-ROB-01 — Matriz de robustez

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Programa:** CC-ROB-01 — Análisis y corrección integral de robustez  
**Referencia de partida:** `1775279`  
**Fecha:** 2026-12-28  
**Estado:** ejecutado en local/virtual; **dictamen CC-ROB-01R CONDICIONADO; B-01 cerrado técnicamente (B-01-C); aceptación definitiva pendiente del propietario**

## 1. Método y fuentes

Se revisaron `AGENTS.md`, `README.md`, `docs/07-roadmap/plan-maestro.md`, los
fundamentos de calidad, la política científica, los contratos de Fase IX, el
contrato espacial, los contratos de históricos/informes y las pruebas
existentes. Las unidades de validación se agrupan por componente y punto de
entrada; cada fila indica el dominio comprobado, la capa que aplica la
restricción, los casos válidos/inválidos/extremos, el resultado observado y la
evidencia. No se introdujeron límites físicos, tolerancias ni fuentes nuevas:
el único presupuesto operativo nuevo (`1 000 000` de pasos/muestras por
simulación) replica el límite ya aprobado en la API de simulación de
aplicaciones y los límites de expresión/nodos ya aprobados en el intérprete
SFC L2.

Cada defecto se reprodujo antes de corregirlo. Los correctivos son mínimos y
conservan contratos, ecuaciones, arquitectura y formatos. «E» identifica
pruebas existentes ejecutadas en esta campaña; «N» identifica pruebas nuevas
de CC-ROB-01.

## 2. Matriz de validación

### 2.1 Núcleo C++20, emulación, firmware y runtime SFC

| ID | Componente / punto de entrada | Magnitud, unidad y dominio | Fundamento | Validación y casos | Resultado | Evidencia |
|---|---|---|---|---|---|---|
| C-01 | Simulación determinista (`sim/rk4`, `simulation_engine`) | Paso `dt>0` finito; tiempo entero ns; estados finitos; alineación | B6; política numérica | E: paso nulo/negativo, estado no finito, deriva, repetición; E: `test_simulation` | 53/53 conforme | `tests/test_simulation.cpp`; E ejecutada |
| C-02 | Modelos de motores B7 (7 familias, 16 variantes) | Parámetros eléctricos/mecánicos/térmicos finitos y positivos; límites de convención | B7; validation.hpp | E: NaN/Inf, signos, saturación, dominio, conservación; E: `test_motors` | 202/202 conforme | `tests/test_motors.cpp`; E ejecutada |
| C-03 | Potencia B8 | Tensiones, corrientes, ciclos de trabajo, bus, pérdidas; finitud | B8 | E: fallas de semiconductor, límites, energías, NaN; E: `test_power` | 203/203 conforme | `tests/test_power.cpp`; E ejecutada |
| C-04 | Emulación B9 | Sensores, cargas, actuadores, fallas; unidades y rangos | B9 | E: fallas, ruido, pérdida de encoder, actuadores; E: `test_emulation` | 118/118 conforme | `tests/test_emulation.cpp`; E ejecutada |
| C-05 | Periféricos B10 | Registros, buses, temporización, errores de dispositivo | B10 | E: registros, I2C/SPI/UART, PWM, watchdog; E: `test_peripherals` | 108/108 conforme | `tests/test_peripherals.cpp`; E ejecutada |
| C-06 | Drivers y protocolos B11/B19 | Tramas, PDU, timeout, puertos, límites de transporte | B11/B19 | E: Modbus, PROFINET, OPC UA, Ethernet; E: `test_drivers`, `test_protocols`, `test_communication` | 145+202+131 conforme | `tests/test_drivers.cpp`, `test_protocols.cpp`, `test_communication.cpp` |
| C-07 | Escenarios B12/B21 | Fallas, perturbaciones y aislamiento; sin acceso físico | B12/B21 | E: 35 escenarios, 50/50 cobertura, inyección/recuperación; E: `test_scenarios` | 272/272 conforme | `tests/test_scenarios.cpp` |
| C-08 | Núcleo/HAL B13 | Ciclo de ejecución, estado seguro, interfaz HAL | B13 | E: kernel, HAL, tareas; E: `test_core` | 57/57 conforme | `tests/test_core.cpp` |
| C-09 | Movimiento B14: referencias, perfil de posición | Referencias finitas; `dt` finito >0; perfil sin NaN/Inf | B14; B45.6 | E: rampas, perfiles trapezoidal/S-curve, límites; N: `set_position_reference_rad(NaN/±Inf)` y `PositionProfile::update(Inf)` | E 97/97; N 13/13; **D-01 corregido** | `tests/test_motion.cpp`; `tests/test_input_robustness.cpp` |
| C-10 | Control B14: lazos, SVM, observadores, PMSM/BLDC/SRM | Consignas y realimentaciones finitas; límites de corriente/tensión; polos estables | B14 | E: 87 casos, 61 486 comprobaciones (NaN/Inf en corrientes, ángulos, SVM, MTPA, observadores) | 61 486/61 486 conforme tras D-01 | `tests/test_control.cpp`, recompilado y ejecutado |
| C-11 | Protección B15 | Umbrales, histéresis, latch, pérdida de sensores, parada | B15; SR | E: 23 casos, 359 comprobaciones; fallas y recuperación | 359/359 conforme | `tests/test_protection.cpp` |
| C-12 | Estados y comandos B16 | Transiciones autorizadas; referencia finita y ≤ máximo; comandos fuera de secuencia | B16; Q-08 | E: 12 casos, 133 comprobaciones; API staged rechaza `NaN`/`Infinity` como `InvalidFormat` | 133/133 conforme | `tests/test_state.cpp`; `api/tests/test_api.py`; sonda CC-ROB |
| C-13 | Configuración B17 núcleo | Rangos, finitud, restricciones cruzadas, esquema; clave desconocida explícita | B17 | E: 17 casos, 178 comprobaciones; parámetro desconocido lanza error explícito (API lo traduce a 422) | 178/178 conforme; **D-12 corregido en API** | `tests/test_config.cpp`; `api/tests/test_robustness.py` |
| C-14 | Diagnóstico B18 | Eventos, alarmas, reconocimiento, persistencia lógica | B18 | E: 4 casos, 85 comprobaciones | 85/85 conforme | `tests/test_diagnostics.cpp` |
| C-15 | Plataforma/B20/B21/B24/B25/B27 | Banco virtual, selección de variante, fallas, runtime firmware, watchdog, degradación | B20/B21/B24/B25/B27 | E: `test_platform`, `test_family_runtime`, `test_firmware`, `test_integration_link`, `test_robustness`; N: referencias no finitas, incluidas `FamilyRuntime` sin cambio de modo | 38+134+484+114+49 y N 22/22 conformes tras R-05 | Prefijo `build/test_*`; `tests/test_input_robustness.cpp` |
| C-16 | Runtime SFC L2 nativo | Plan nativo verificado, límite de profundidad/nodos, watchdog, estado seguro sin reinicio | B45.6; Q-10 | E: `test_sfc_runtime`; N: validación L3 alineada con límites L2 y estado seguro enclavado | Conforme | `tests/test_sfc_runtime.cpp`; `api/tests/test_robustness.py`; **D-08 corregido** |

### 2.2 API, servicios Python, contratos, persistencia lógica

| ID | Componente / punto de entrada | Magnitud, unidad y dominio | Fundamento | Validación y casos | Resultado | Evidencia |
|---|---|---|---|---|---|---|
| P-01 | Autenticación, sesiones, roles, rate limit | Credenciales, longitudes, bloqueo, límites por cliente | Fundamento V/VI; auditoría VI | E: login, roles, 401/403, rate limit, cuerpo > límite, chunked; `test_api`, `test_audit_vi` | Conforme; sin regresión | Suite API (189 passed, 2 skipped) |
| P-02 | Comandos B16 (`/commands`, `/lab/family/command`) | Tipo literal; `reference_rpm` finito; rechazo por etapas | B16 | E: etapas; sonda: `NaN`/`Infinity` → 200 `validated=false` `InvalidFormat`, sin ejecución | Conforme | `test_api.py`; sonda CC-ROB |
| P-03 | Configuración B17 (`/config/validate`, `PUT /config`) | Claves existentes; valores finitos/rango; rechazo desconocido | B17 | E: validar/aplicar, degradado 409; N: clave desconocida → 422 `CONFIG_PARAMETER_UNKNOWN`; NaN → `valid=false` | Conforme; **D-12 corregido** | `api/tests/test_robustness.py` |
| P-04 | Banco multifamilia (`/lab/family/*`) | Variante existente; referencias rpm/rad/N·m finitas; sin cambio de modo con entrada inválida | B20/B21; B45.6 | E: selección, avance, fallas; N: `NaN`/`Infinity` en speed/position/torque → 422; servicio rechaza no finitos | Conforme; **D-13 corregido** | `api/tests/test_robustness.py`; `tests/test_input_robustness.cpp` |
| P-05 | Dimensionamiento B42 | Unidades/clases/fuentes; `ratio>0`; eficiencia `(0,1]`; ciclo positivo; inertias ≥0; resistencia térmica >0; límites ≥0; bloques opcionales tipados; correlaciones/incertidumbres/candidatos tipados; decimales representables | B42; S-01..S-10; IV-C | E: referencias numéricas, selección, sensibilidad; N: `1e30`, inercia negativa, resistencia negativa, `thermal="bad"`, segmento no objeto, entrada faltante, `catalog_candidates` escalar, correlación fuera de `[-1,1]`/malformada e incertidumbre malformada → 422; velocidad negativa legítima → 200 | Conforme; **D-02, D-03, R-01, R-02 corregidos** | `api/tests/test_robustness.py`; `test_engineering_sizing.py` |
| P-06 | Aplicaciones B43 | Unidades/campos por tipo; masa/inercia/geometría no negativas; radios/eficiencias/velocidad nominal positivas; envolvente ≥0; rango térmico ordenado; ejes positivos; relación >0; `constraints.coupling_damping_nms_rad` y `time_scale` tipados; cadenas decimales finitas y representables | B43; A-01..A-10 | E: 8 tipos, afinidad, referencias; N: masa/envolvente negativas, radio 0, rango invertido, `1e30`, `abc`/`NaN`/`Infinity` en evaluate/simulate/multiaxis, falla desconocida, eje fuera de rango, damping `abc`/negativo, `time_scale` entero → 422; caso multieje válido → 200 | Conforme; **D-02, D-04, D-05, R-03, R-06 corregidos** | `api/tests/test_robustness.py`; `test_engineering_applications.py`, `test_engineering_multiaxis.py` |
| P-07 | Sintonización B44 | Modo no productivo; límites de seguridad; planta `gain,tau>0`; amplitud >0; duración/período >0; decimales representables; horizonte acotado a 1 000 000 pasos | B44; T-01..T-10 | E: identificación, IMC/optimización, márgenes; N: período `1e30`, ganancia `1e30`, amplitud `NaN`/0, duración 1e9 s → 422 sin bucle | Conforme; **D-02, D-06 corregidos** | `api/tests/test_robustness.py`; `test_engineering_tuning.py` |
| P-08 | Secuencias B45 (L3 + compilación L2) | Tipos de interfaz/etapas/acciones/transiciones/ramas; expresiones del subconjunto; temporizador finito ≥0 y etapa existente; profundidad ≤32 y ≤8192 nodos; error de evaluación → estado seguro enclavado | B45; Q-01..Q-12; L2 C++ | E: estructura, compilación, temporizadores, paralelo, protección, L2/L3; N: ítems no objeto, condición no dict, `timer NaN/Inf/negativo`, const `NaN`, expresión >32, división por cero en scan → 200 `seguro/expression_error` sin transición; scan posterior permanece seguro | Conforme; **D-08 corregido** | `api/tests/test_robustness.py`; `test_engineering_sequences.py`; `test_sequence_l2.py` |
| P-09 | Puesta en marcha B46 | Protocolo virtual sólo; casos/precondiciones objeto; duración y período enteros >0; presupuesto de muestras ≤1 000 000; valor/tolerancia/abortos decimales; comandos/fallas/entradas tipados (`active` booleano) | B46; C-01..C-10 | E: estructura, evidencia, reproducibilidad, 100 casos, núcleo B7/B9; N: `duration_ms="abc"`/null/0, falla no objeto, `active` texto, valor esperado `abc`, muestra > presupuesto, comando no objeto → 422 | Conforme; **D-02, D-07, R-04 corregidos** | `api/tests/test_robustness.py`; `test_engineering_commissioning.py` |
| P-10 | Contrato espacial B39 | Documento/catálogo con listas y objetos tipados; transformaciones numéricas finitas; bundle ZIP, manifiesto JSON, rutas, tamaños y checksums | B39 | E: escena, símbolos, bundle, aislamiento, portafolio; N: ítems no objeto (frames/layers/placements/routes/annotations/groups/bindings), catálogo inválido, rotación/origen texto, manifiesto no JSON/lista → 422; documento válido → 201 | Conforme; **D-09 corregido** | `api/tests/test_robustness.py`; `test_spatial_api.py`, `test_b47_contract.py` |
| P-11 | Portafolio B47 (8 proyectos) | Código conocido, documentos/catálogos validados, instalación, simulación determinista, clon/restauración | B47; DEC-B47-002 | E: fidelidad, simulación y persistencia de los 8 proyectos; sonda: documento vacío/código desconocido/tipos inválidos → 422 sin corrupción | Conforme | `test_portfolio_api.py`, `test_portfolio_fidelity.py`, `test_engineering_projects.py`; sonda CC-ROB |
| P-12 | Informes B40 | Contrato, plantillas, alcance, período, opciones, secciones, métricas, hashes y exportaciones | B40 | E: informes, export CSV/PDF, archivado; N: `installation_ids` escalar, secciones no objeto, período lista/entero, métrica no objeto, hash incorrecto → 422 | Conforme; **D-10 corregido** | `api/tests/test_robustness.py`; `test_reports.py`, `test_exports.py` |
| P-13 | Históricos B40 | Límites 1–5000; intervalos ISO con offset; rango ordenado; timezone válida; exportación acotada; spool y recuperación | B40; Fundamento V | E: muestras, estados, eventos, cobertura, exportación, retención; N: fecha, rango invertido, timezone inválida, `limit=0`, `start_ns>end_ns` → 422; export válido → 200 | Conforme; **D-11 corregido** | `api/tests/test_robustness.py`; `test_history.py`, `test_exports.py`; `test_audit_vi.py` |
| P-14 | Proyectos de ingeniería y bundles B41/B46 | Esquema, referencias, revisiones, integridad SHA-256, importación/exportación; árbol y ciclos | B41 | E: proyectos, revisiones, permisos, auditoría, informes; sonda: bundle no ZIP/vacío → 422 | Conforme; sin defecto nuevo | `test_engineering_projects.py`, `test_engineering_integration.py`, `test_engineering_reports.py` |
| P-15 | Persistencia PostgreSQL aislada | Migraciones, transacciones, restricciones, aislamiento; sin mutación parcial ante rechazo | Fundamento V | E: API PostgreSQL (2), informes PostgreSQL (8), B47 PostgreSQL (4), auditoría/atomicidad (2), ingeniería (1), espacial (1) en instancias temporales; E: rechazo de actualización no altera estado | Conforme (18 pruebas PostgreSQL; omitidas ejecutadas) | `api/run_postgres_test.sh`, `run_reporting_postgres_test.sh`, `run_b47_postgres_test.sh`; ejecución aislada CC-ROB-01R |
| P-16 | Secretos, límites de cuerpo, cabeceras y errores | Cuerpo máximo, chunked, CSP/COOP/CORP, HSTS, sin detalles internos; validación devuelve códigos estables | Fundamento VI | E: `test_audit_vi`, `test_cc_prod`, `test_api` | Conforme; sin regresión | Suites API/UI; auditoría VI existente |

### 2.3 Interfaz React/TypeScript

| ID | Componente / punto de entrada | Magnitud, unidad y dominio | Fundamento | Validación y casos | Resultado | Evidencia |
|---|---|---|---|---|---|---|
| U-01 | `format.ts`: dominio de gráficos y formatos | Valores finitos; dominios extremos `±1e308` y subnormales; `NaN`/`∞` → «—»; texto numérico sin coerción a cero | AGENTS §7; robustez numérica | E: formatos, escalas, `formatTick`; N: dominio extremo/subnormal finito y positivo, `domainFraction`, `timeLabel` inválido, `parseFiniteInput` vacío/texto/desbordado/límite | Conforme; **D-14 corregido** | `ui/src/__tests__/format.test.ts` (7) |
| U-02 | Centro de operación — órdenes de operación | Referencia rpm finita en `[-3000,3000]`; campo vacío/inválido no executa; mensaje específico | §7; B16 | E: etapas de orden; N: vacío → `role=alert`, botón Arrancar deshabilitado, no se llama `command('start',0)`; valor 200 → `command('start',200)` | Conforme; **D-14 corregido** | `ui/src/__tests__/App.test.tsx` |
| U-03 | Centro de operación — tendencias instantáneas y panel de tendencias | Puntos `NaN`/`∞`/inválidos omiteidos sin convención a cero; rango temporal finito | §7 | E: render de tendencias y estados; N: format/domain; revisión de `Sparkline`/`MiniSparkline` | Conforme | `components.tsx`; `format.test.ts`; tests UI |
| U-04 | Alarmas y eventos | Mediciones/tiempos inválidos se muestran «—»; estados de severidad preservados | §7 | E: alarmas, reconocimiento, eventos; N: `timeLabel` inválido | Conforme | `App.test.tsx`; `format.test.ts` |
| U-05 | Configuración | Campos fuera de rango rechazados por API; texto no numérico no se aplica silenciosamente; degradado bloquea | B17; §7 | E: degradado, validar/aplicar, roles; N: `invalidKeys` exige corrección; build y ajuste UI | Conforme | `panels.tsx`; `App.test.tsx`; suite API |
| U-06 | Administración — usuarios y auditoría | Roles, cuentas, contraseña mínima, lectura de auditoría/formato de tiempos | B17/B20; §7 | E: Administración para técnico/admin, bloqueo degradado; sin cambios de contrato | Conforme | `App.test.tsx`; `test_api.py` |
| U-07 | Ingeniería — dimensionamiento/aplicaciones/sintonización/puesta en marcha/secuencias | Campos numéricos inválidos no se confirman; semilla/duración/temporizador sin sustitución por cero; errores del servidor visibles | §6–§7; B42–B46 | E: `Engineering.test.tsx`; N: `checkSeed`, duración 1..60000, temporizador ≥0, timing entero >0, campos vacíos de simulación no se vuelven 0; build TS | Conforme; **D-14 corregido** | `ui/src/engineering/*`; `Engineering.test.tsx`; `tsc -b`; `npm run build` |
| U-08 | Estación gráfica 2D/2.5D/Comparativa | Coordenadas, rotación, anchos/altos finitos; campo vacío no mueve a cero; validación de documento y bindings; incrustación de símbolos | B39/B47; §7 | E: edición, validación, bindings, workspace, escena, geometría, ISO; N: `parseFiniteInput` en ancla/rotación/ruta/ancho/alto | Conforme | Tests espaciales UI (10 archivos, 62 pruebas ejecutadas) |
| U-09 | Portafolio industrial (8 proyectos) | Carga, miniaturas, selección y compatibilidad 2D/2.5D/Comparativa sin datos inválidos | B47; §7 | E: proyectos, fidelidad, composición, catálogo, workspace | Conforme; sin cambio de contrato | Suite UI espacial/portafolio |
| U-10 | Reportes (vista y gráficos) | Valores no finitos excluidos o «—»; dominio robusto; exportaciones | B40; §7 | E: Reports tests; N: `domainFraction` en `ReportChart`; revisión de `formatNumber` | Conforme | `ui/src/__tests__/Reports.test.tsx`; `format.test.ts` |
| U-11 | Laboratorio multifamilia | Referencia finita; arranque inválido bloqueado con mensaje; rechazo del comando visible | §7; B21 | E: panel multifamilia, habilitar; N: `abc` → alerta, Arrancar deshabilitado, sin llamada; `200` → `familyCommand('start',200)`; API rechaza `NaN`/`Infinity` | Conforme; **D-13/D-14 corregidos** | `App.test.tsx`; `test_robustness.py` |
| U-12 | Barrera de errores, CSP, accesibilidad y firma | Sin errores de consola/HTTP/CSP; foco, nombres accesibles; firma `ControlCore by makeAutomatic` intacta | §7; CC-UX | E: `ErrorBoundary.test.tsx`; revisión de cambios sin tocar marca/CSP | Conforme; suite E2E completa no re-ejecutada (sí E2E focalizada U-13) | `ErrorBoundary.test.tsx`; `ui/e2e/robustness.spec.ts` |
| U-13 | Navegador real (Chrome headless) | Flujo real de Centro de operación y Laboratorio multifamilia con referencia vacía/no numérica; sin envío de orden | §7; §9 estrategia | N: E2E focalizada en instancia aislada con PostgreSQL temporal y credenciales de prueba | 2/2 conformes | `ui/e2e/robustness.spec.ts`; ejecución Chrome/Playwright |

## 3. Defectos demostrados y correctivos

| ID | Severidad | Defecto reproducido | Causa | Correctivo mínimo | Prueba de regresión |
|---|---|---|---|---|---|
| D-01 | Alta → **media-alta (revisada CC-ROB-01R)** | `MotorController::set_position_reference_rad(NaN/±Inf)` aceptaba el valor y cambiaba a modo Position; `PositionProfile::update(+Inf)` no rechazaba paso no finito | Setter de posición sin verificación finita; `!(dt>0)` no excluye `+∞` | Guardia `std::isfinite` en controller y position_profile | `tests/test_input_robustness.cpp` (4 casos, 22 checks con R-05) |
| D-02 | Media | Decimales finitos no representables (`1e30`) provocaban `InvalidOperation` no controlada → 500 en B42–B46 | `quantize` con contexto Decimal de 28 dígitos sin captura | `api/decimal_guard.py` compartido; parseo/format seguros con error de contrato | `test_robustness.py` (sizing, application, tuning) |
| D-03 | Media | B42 aceptaba inercia negativa, resistencia térmica negativa y bloques opcionales mal tipados; entradas faltantes podían romper `_calculate` | Validación incompleta; indexación directa en cálculo | Validación de dominio/tipos y `_nested` en `_calculate` | `test_robustness.py::test_sizing_…` |
| D-04 | Media | B43 aceptaba masa/inercia negativas, radio cero, envolvente negativa, rango térmico invertido, ejes no positivos y relación cero | Validación por parámetro ausente en varios tipos | Restricciones físicas/lógicas por tipo, envolvente, ejes y relaciones | `test_robustness.py::test_application_…` |
| D-05 | Media | B43 `evaluate`/`simulate`/multieje lanzaban 500 con `abc`/`NaN`/`Infinity`/`1e30`; falla desconocida/eje fuera de rango también 500 | `Decimal()`/`float()` sin captura; sin validación de falla/eje | `_request_decimal`, validación de falla/eje/perturbación y traducción explícita | `test_robustness.py::test_application_…` |
| D-06 | Media | B44 aceptaba amplitud `NaN`/0, ganancia `1e30` y período `1e30`; horizonte de simulación sin cota podía bloquear el proceso | Conversión directa de amplitud; sin presupuesto de pasos | `_dec`/`_fmt` seguros; amplitud positiva; presupuesto 1 000 000 de pasos | `test_robustness.py::test_tuning_…` |
| D-07 | Media | B46 convertía `duration_ms`/`sample_period_ms` con `int()` sin captura (500); ruta `core_family` omitía validar tiempos positivos; fallas/comandos no objeto y valor esperado no decimal se aceptaban | Validación estructural/normalización incompleta | Validación tipada, enteros positivos en ambas rutas, presupuesto de muestras, parseo de expectativas/comandos/fallas/entradas | `test_robustness.py::test_commissioning_…` |
| D-08 | Media | B45 devolvía 500 ante ítems no objeto, condición no dict, temporizador `NaN`/`Inf` y errores de evaluación (división por cero); no limitaba profundidad/nodos; tras estado seguro un scan volvía a `ejecutando` | Validación laxa; evaluación sin captura; estado seguro no enclavado | Validación tipada, límites 32/8192 alineados con L2, `expr_error` → `seguro`, estado seguro enclavado | `test_robustness.py::test_sequence_…` |
| D-09 | Media | B39 devolvía 500 con listas/catálogo/transformaciones mal tipados y manifiestos JSON no objeto; `float()` aceptaba texto numérico; bundle JSON inválido no controlado | Estructura asumida; coerción de tipos | Chequeo estructural previo, catálogo robusto, `_finite_float` estricto, lectura JSON/ZIP controlada, `require_valid` con captura | `test_robustness.py::test_spatial_…` |
| D-10 | Media | B40 `validate_report` devolvía 500 con secciones/métricas/período mal tipados y `HistoryValidationError` no traducido; `normalize_scope` fallaba con `installation_ids` escalar | Validación incompleta de tipos y errores | Validación de documento/secciones/métricas/plantilla/período y alcance; conversión a `ReportValidationError` | `test_robustness.py::test_reports_…` |
| D-11 | Media | Exportación CSV de históricos aceptaba fechas malformadas/invertidas y timezone inválida (200); `limit` negativo se recortaba silenciosamente | Ruta no reutilizaba `_bounds`; sin validación de zona/límites | Reutilización de `_bounds` con orden, validación de `ZoneInfo`, `limit` acotado 1..100000, orden de rangos `start_ns≤end_ns` | `test_robustness.py::test_reports_history_…`; `test_audit_vi.py` |
| D-12 | Media | Parámetro de configuración desconocido producía 500 en validar/aplicar | `std::invalid_argument` no traducido en rutas | Captura explícita → 422 `CONFIG_PARAMETER_UNKNOWN` | `test_robustness.py::test_config_…` |
| D-13 | Media | Referencias `NaN`/`Infinity` del banco multifamilia producían 500 (velocidad/par) o se aceptaban sin cambio de modo visible (posición) | Sin guardia finita en posición del controlador ni en servicio; error C++ no traducido | Guardia C++ (D-01), guardia finita en `RuntimeService`, captura en rutas → 422 | `test_input_robustness.cpp`; `test_robustness.py::test_family_…` |
| D-14 | Media/Baja | UI: referencia vacía/inválida se convertía a 0 y podía arrancar en 0; `niceDomain`/mapeo de gráficos producía `NaN` con `±1e308` o subnormales; `timeLabel` mostraba fecha inválida; coordenadas vacías de Estación movían a 0; semillas/duraciones/temporizadores de Ingeniería se sustituían por 0/default; configuración con texto inválido se omitía | Coerción `Number("")=0`, `|| 0`, aritmética de rango sin escalado, falta de parseo estricto | `parseFiniteInput`, `domainFraction`, `niceDomain` escalado, guardias de formulario y mensajes `role=alert` | `format.test.ts`; `App.test.tsx`; `tsc -b`; `npm run build` |

**Estado:** los 14 defectos demostrados quedan corregidos con prueba focalizada.
No se modificaron ecuaciones, modelos científicos, protecciones, arquitectura,
formatos de persistencia ni criterios de aceptación.

## 4. Evidencias ejecutadas (2026-12-28, local)

| Campaña | Comando | Resultado |
|---|---|---|
| C++ existentes (baseline) | Binarios `build/test_simulation … build/test_robustness` | 21/21 conformes; p. ej. `test_control` 87 casos/61 486 checks, `test_motors` 202, `test_power` 203, `test_protection` 359, `test_state` 133, `test_config` 178 |
| C++ intervenidos (post-cambio) | `make build/test_input_robustness build/test_motion build/test_family_runtime build/test_integration_link build/test_platform build/test_robustness build/test_control` y ejecución | `test_input_robustness` 3/13; `test_control` 87/61 486; `test_motion` 97; `test_family_runtime` 134; `test_integration_link` 114; `test_platform` 38; `test_robustness` 49; `test_sfc_runtime` OK |
| API no PostgreSQL | `pytest -q api/tests` (excluyendo suites PostgreSQL) | **189 passed, 2 skipped** |
| API PostgreSQL aislado | `api/run_postgres_test.sh`, `api/run_reporting_postgres_test.sh`, `api/run_b47_postgres_test.sh` | 2 passed; 8 passed; 4 passed |
| UI compilación | `cd ui && npx tsc -b && npm run build` | Superado; 82 módulos |
| UI Vitest | `npx vitest run --no-file-parallelism` y subconjuntos focalizados | **127 passed (25 archivos)** en ejecución secuencial; `performance-render-b47` sensible a carga concurrente se confirma aislado |
| Navegador real E2E | `npx playwright test --config=/tmp/pw-rob.config.mjs` (Chrome del host, instancia aislada + PostgreSQL temporal) | **2/2 passed** (`robustness.spec.ts`) |

## 5. Limitaciones y casos no ejecutados en esta campaña

- Validación exclusivamente local/virtual; sin hardware, energización, HIL,
  WCET, jitter, CEM, térmica física ni AWS.
- Las suites PostgreSQL completas de ingeniería (`test_engineering_postgres.py`,
  `test_v_*_postgres.py`) no se re-ejecutaron; se ejecutaron las aisladas de API,
  informes y B47. Los cambios de esta campaña no modifican SQL ni migraciones.
- Se ejecutó una E2E focalizada en navegador real (Chrome, 2/2) sobre los
  controles intervenidos; no se re-ejecutó la suite E2E completa (14 archivos)
  de `ui/e2e/`. La evidencia E2E previa corresponde a
  `docs/05-validacion/validacion-CC-UX.md` y no se reclama como revalidada.
- La campaña no agota el espacio de entradas posibles; los porcentajes de la
  matriz corresponden al universo de unidades y casos identificados en este
  documento. No constituye certificación de seguridad ni aptitud industrial.
- Persisten las obligaciones abiertas de `fundamentos-calidad.md` §3 y de la
  auditoría VI (F-08 firmware, validación dinámica, física, normativa y AWS).


## 6. Adenda CC-ROB-01R — revisión crítica y cierre complementario

**Referencia revisada:** `abc9bde`. La revisión crítica identificó que la matriz
original agrupaba componentes y no inventariaba todos los campos opcionales;
la declaración previa de cobertura total debe leerse como **cobertura
componente-a-componente (documental + inspección dirigida + experimental
focalizada)**, no como inventario campo a campo. Se detectaron y corrigieron
seis defectos residuales (R-01–R-06) en áreas previamente declaradas conformes:

| ID | Severidad | Defecto residual reproducido | Correctivo mínimo | Evidencia |
|---|---|---|---|---|
| R-01 | Media | B42 `inputs.catalog_candidates` escalar provocaba 500 en `_selection` | Validación de lista de textos en `calculate` y `validate_sizing` | `test_robustness.py`; sonda 422 `SIZING_SCHEMA_INVALID` |
| R-02 | Media | B42 aceptaba `correlations` malformadas/fuera de `[-1,1]` e incertidumbres malformadas en vista previa/alta, fallando recién en sensibilidad | `validate_sizing` valida `_declared_correlations` e `_input_uncertainty` | `test_robustness.py`; 422 `SIZING_UNCERTAINTY_INVALID` |
| R-03 | Media | B43 aceptaba `constraints.coupling_damping_nms_rad="abc"` (y parámetro opcional homónimo no objeto se ignoraba) con alta 201 y simulación multieje posterior 500 | Validación y parseo defensivo del amortiguamiento en `validate_application` (constraint y parámetro opcional) y `simulate_multiaxis_core` | `test_robustness.py`; 422 `APPLICATION_PARAMETER_INVALID` |
| R-04 | Media | B46 aceptaba fallas de simulación con `active` textual (`"false"`), interpretado luego como verdadero | Validación booleana de `active` en rutas primer orden y núcleo | `test_robustness.py`; 422 `COMMISSIONING_CASE_INVALID` |
| R-05 | Media | En C++ `FamilyBench::set_speed_reference(NaN/∞)` cambiaba el modo a Speed antes de que el controlador lanzara el error | Guardia finita antes de `set_mode` en `FamilyBench`; probado con `FamilyRuntime` | `test_input_robustness.cpp` (4 casos/22 checks); extensión pybind reconstruida con `--force` y verificada |
| R-06 | Baja | B43 aceptaba `simulation_binding.time_scale` entero; contrato lo declara cadena decimal | Validación de tipo, finitud y positividad | `test_robustness.py`; 422 |

También se añadió una prueba de atomicidad lógica: un `PUT` rechazado en
aplicación o documento espacial deja revisión y contenido persistidos sin
cambios (`test_robustness.py::test_rejected_updates_do_not_modify_persisted_state`).

**Recuento C++ conciliado (sin duplicar cobertura):** baseline inicial de los
21 binarios existentes = 64 648 comprobaciones. Tras los correctivos se
re-ejecutaron los binarios afectados: `test_control` 61 486, `test_motion` 97,
`test_family_runtime` 134, `test_integration_link` 114, `test_platform` 38,
`test_robustness` 49 y `test_input_robustness` 4 casos/22 comprobaciones
(61 940 en total, solapando los binarios existentes); la cobertura nueva
efectiva es **22 comprobaciones**. `test_family_runtime`, `test_platform`,
`test_integration_link`, `test_robustness` y `test_input_robustness` se
reconstruyeron y ejecutaron tras el último cambio de `family_bench.hpp`.
`test_sfc_runtime` también pasó.

**Pruebas omitidas y complementarias:** las 2 pruebas omitidas en la suite API
eran `test_audit_corrections.py` (cadena de auditoría concurrente y atomicidad
de restauración; marcadas PostgreSQL). Se ejecutaron en instancia PostgreSQL
temporal aislada junto con `test_engineering_postgres.py` y
`test_spatial_postgres.py`: **3 + 1 + 1 passed** (total PostgreSQL aislado
acumulado: **18 pruebas**, incluidas API 2, informes 8 y B47 4).
E2E en Chrome real sobre instancia aislada: `robustness` 2/2,
`consolidation` 4/4, `family-flow` 1/1, `spatial-station` 1/1 y
`technician-config-audit` 1/1 en instancia limpia (9/9); `engineering-flow`
falla por expectativa obsoleta de la UI (requiere pulsar «Nuevo proyecto»),
sin relación con los correctivos de robustez.

**L2/L3:** ambos runtimes enclavan `seguro` (L2 retorna sin avanzar si
`status_ != Running`; L3 conserva `safe_reason`); la recuperación exige
`stop`/nueva ejecución o `abort`. L3 aplica profundidad 32 y 8192 nodos por
expresión, pero no replica las cotas de capacidad fija de L2 (1024 etapas,
4096 transiciones/acciones, 256 variables/salidas, 8192 nodos totales, 64
transiciones/scan): un plan mayor es rechazado por L2 en carga (fail-closed) y
admitido por L3 de referencia. Se registra como diferencia documentada, no
como transición insegura.


### 6.1 B-01 — diagnóstico y cierre (CC-ROB-01R-B01-C)

La extensión pybind local previa tenía fecha 2026-12-06 y no incluía los
cambios C++ del repositorio del 2026-12-10/11. Reconstruida con `--force`, la
suite API no PostgreSQL da **189 passed, 2 skipped, 1 failed**
(`test_engineering_multiaxis.py::test_flexible_coupling_propagates_a_disturbance_between_axes`):
con `master_rpm=100`, `disturbance_axis=0`, `disturbance_torque_nm=0.3`,
`duration_ms=500`, `coupling=true` resulta `faulted=true`,
`fault_axis=axis_fault:0`, eje 0 `speed_rpm=-1130.675881`,
`position_rad=-18.175171`, y eje 1 idéntico acoplado/desacoplado
(`0.000026 rpm`), frente a la propagación `>1.0` exigida por la prueba B43/B47.
Los cambios de revisión solo añaden guardias no finitas y validaciones de
entrada; el fallo corresponde al núcleo compilado/prueba previos y requiere
decisión del propietario (regresión, cambio de contrato/prueba o suspensión).
La evidencia API previa con la extensión desactualizada no valida el núcleo
C++ actual.

**Cierre B-01-C (opción A autorizada):** se añadió dependencia de cabeceras y
digest de fuentes en `setup.py`, `api/extension_build.py`, verificación en
`conftest.py`/`RuntimeService`/`scripts/controlcore.sh` y prueba
`test_build_identity.py` (3/3; ciclo de reconstrucción efectivo ante cambio de
cabecera verificado). Escenario A 0,1 N·m (propagación sin disparo, relación
>0,1 rad, acoplado < desacoplado, diferencia >1 rpm) y Escenario B 0,3 N·m
(`faulted=true`, `axis_fault:0`, inversión, interrupción de propagación, sin
recuperación automática; C++ `latched_id=Reversal`, ventana 100 ms, `duty=0`)
fundamentados en RF-018/HZ-006, `proteccion-B15.md` y F02/A10
(`ME-LYNCH-PARK` §5.2/§8.9.1). `engineering-flow` corregido por UI obsoleta
(«Nuevo proyecto») y E2E 1/1 en Chrome aislado. Evidencia vigente: API no
PostgreSQL **194 passed, 2 skipped**; PostgreSQL aislado **18 passed**; E2E
focalizadas **10/10**; C++ `test_integration_link` 10/126 y
`test_input_robustness` 4/22.
