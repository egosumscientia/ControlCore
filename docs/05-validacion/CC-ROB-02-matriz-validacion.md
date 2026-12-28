# CC-ROB-02 — Matriz de validación campo a campo

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Programa:** CC-ROB-02 — Validación exhaustiva de robustez campo a campo  
**Referencia:** `ead877e` + correctivos CC-ROB-02 locales  
**Fecha:** 2026-12-28  
**Inventario base:** `docs/05-validacion/CC-ROB-02-inventario-entradas.md` — 1146 entradas individuales

## 1. Método y alcance

La matriz vincula cada grupo de entradas del inventario individual con validación individual, validación cruzada, capa de aplicación, casos válidos/inválidos/extremos y evidencia ejecutada. Las rutas se consideran operaciones y los campos declaraciones; los conteos no se duplican. **100 %** se refiere exclusivamente al universo inventariado de 1146 entradas. No se ejecutaron pruebas físicas, HIL, energización real, AWS ni combinaciones exhaustivas de todos los campos entre sí; las reglas de dominio no aprobadas se dejan como decisiones del propietario.

## 2. Campaña ejecutada (evidencia vigente)

| Suite / comando | Resultado exacto | Cobertura |
|---|---|---|
| API no PostgreSQL completa (`api/tests`, excluidas las suites PostgreSQL ejecutadas aparte) | **236 passed, 30 skipped, 0 failed** (ejecución final confirmada) | Rutas/modelos/contratos B39–B47, servicios, UI-API y robustez |
| `api/tests/test_robustness_inventory.py` | **45 passed** | Nuevas pruebas CC-ROB-02 de campos/unidades/estructuras, L2/L3 y decimal |
| PostgreSQL aislado por suite (11 archivos) | **42 passed, 0 failed** | Migraciones, atomicidad, auditoría, históricos, informes, B47, ingeniería, espacial y Fundamento V |
| C++ focalizado vigente (`test_input_robustness`, `test_integration_link`) | **4 casos/22 checks y 10 casos/126 checks** | Guardias nativas, Reversal multieje y estado seguro |
| UI Vitest secuencial | **127 passed** | Formatos, paneles y flujos; reutilizado sin cambios UI en CC-ROB-02 |
| E2E Chrome focalizadas | **10/10** | `robustness` 2, `consolidation` 4, `family-flow` 1, `spatial-station` 1, `technician-config-audit` 1, `engineering-flow` 1 |

**Nota de ejecución final:** la corrida completa no PostgreSQL se repitió tras ampliar `test_robustness_inventory.py` a 45 pruebas; resultado definitivo: **236 passed, 30 skipped, 0 failed**. Las suites PostgreSQL se ejecutaron cada una sobre base temporal aislada para evitar contaminación entre archivos; los 42 tests incluyen `test_v_a` 10, `test_v_b` 6, `test_v_c` 4, `test_v_c1` 3, API 2, informes 8, B47 persistencia 3 + portafolio 1, auditoría 3, ingeniería 1, espacial 1.

## 3. Matriz de entradas

### 3.1 Interfaz React/TypeScript — ocho vistas

| Vista | IDs cubiertos | N | Validación individual | Validación cruzada/estado | Resultado/evidencia |
|---|---|---|---|---|---|
| Vista 1 | UI-001..UI-007 | 7 | Campos/acciones de la vista; parseo estricto/validación local y contrato API | Dominios de UI, estados de formulario, referencias y E2E focalizado | Vigente tras D-14; tests UI/E2E |
| Vista 2 | UI-008..UI-009 | 2 | Campos/acciones de la vista; parseo estricto/validación local y contrato API | Dominios de UI, estados de formulario, referencias y E2E focalizado | Vigente tras D-14; tests UI/E2E |
| Vista 3 | UI-010..UI-011 | 2 | Campos/acciones de la vista; parseo estricto/validación local y contrato API | Dominios de UI, estados de formulario, referencias y E2E focalizado | Vigente tras D-14; tests UI/E2E |
| Vista 4 | UI-012..UI-068 | 57 | Campos/acciones de la vista; parseo estricto/validación local y contrato API | Dominios de UI, estados de formulario, referencias y E2E focalizado | Vigente tras D-14; tests UI/E2E |
| Vista 5 | UI-069..UI-081 | 13 | Campos/acciones de la vista; parseo estricto/validación local y contrato API | Dominios de UI, estados de formulario, referencias y E2E focalizado | Vigente tras D-14; tests UI/E2E |
| Vista 6 | UI-082..UI-215 | 134 | Campos/acciones de la vista; parseo estricto/validación local y contrato API | Dominios de UI, estados de formulario, referencias y E2E focalizado | Vigente tras D-14; tests UI/E2E |
| Vista 7 | UI-216..UI-227 | 12 | Campos/acciones de la vista; parseo estricto/validación local y contrato API | Dominios de UI, estados de formulario, referencias y E2E focalizado | Vigente tras D-14; tests UI/E2E |
| Vista 8 | UI-228..UI-244 | 17 | Campos/acciones de la vista; parseo estricto/validación local y contrato API | Dominios de UI, estados de formulario, referencias y E2E focalizado | Vigente tras D-14; tests UI/E2E |

### 3.2 API — rutas y operaciones

| Grupo de rutas | IDs cubiertos | N | Validación individual | Validación cruzada/estado | Resultado/evidencia |
|---|---|---|---|---|---|
| /ws | API-R155..API-R156 | 2 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| access | API-R021 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| alarms | API-R015 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| alarms/{alarm_id} | API-R016 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| audit | API-R017 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| auth/login | API-R001 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| auth/logout | API-R002 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| auth/me | API-R003 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| commands | API-R009 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| config | API-R010, API-R012 | 2 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| config/validate | API-R011 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| config/versions | API-R013 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/applications | API-R061..API-R070 | 10 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/audit | API-R109..API-R110 | 2 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/commissioning | API-R098..API-R108 | 11 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/options | API-R111 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/projects | API-R112..API-R125, API-R127..API-R138 | 26 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/report-types | API-R126 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/sequences | API-R081..API-R097 | 17 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/sizing | API-R053..API-R060 | 8 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| engineering/tuning | API-R071..API-R080 | 10 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| events | API-R014 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| health | API-R004 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| health/details | API-R005 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/archive | API-R146 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/coverage | API-R144 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/events | API-R143 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/export.csv | API-R151 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/retention | API-R145 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/samples | API-R141 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/sessions | API-R140 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/states | API-R142 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| history/status | API-R139 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| lab/clear-faults | API-R024 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| lab/communication | API-R022 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| lab/families | API-R025 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| lab/family | API-R026..API-R034 | 9 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| lab/fault | API-R023 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| metrics | API-R007 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| portfolio | API-R046 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| portfolio/install | API-R048 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| portfolio/{code} | API-R047, API-R049..API-R052 | 5 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| ready | API-R006 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| reports/archive | API-R152..API-R154 | 3 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| reports/catalog | API-R147 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| reports/export | API-R150 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| reports/preview | API-R149 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| reports/templates | API-R148 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| spatial | API-R035, API-R037 | 2 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| spatial/import | API-R041 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| spatial/{spatial_id} | API-R036, API-R038..API-R040, API-R042..API-R045 | 8 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| state | API-R008 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| users | API-R018..API-R019 | 2 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |
| users/{username} | API-R020 | 1 | Autenticación/rol + Pydantic + servicio/contrato + límites de cuerpo/rate | Referencias proyecto, transiciones de estado, atomicidad, integridad, estados seguros | Vigente en suites API focalizadas |

### 3.3 API — modelos Pydantic (56 modelos, 130 campos)

| Modelo | IDs cubiertos | N campos | Validación individual | Validación cruzada/estado | Resultado/evidencia |
|---|---|---|---|---|---|
| LoginRequest | API-F001..API-F002 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| CommandRequest | API-F003..API-F004 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| ConfigValidateRequest | API-F005 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| ConfigChangeRequest | API-F006..API-F009 | 4 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| UserCreateRequest | API-F010..API-F012 | 3 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| LabCommunicationRequest | API-F013 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| FamilySelectRequest | API-F014..API-F017 | 4 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| FamilyCommandRequest | API-F018..API-F019 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| FamilyAdvanceRequest | API-F020 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| FamilySpeedRequest | API-F021 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| FamilyPositionRequest | API-F022 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| FamilyTorqueRequest | API-F023 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| FamilyFaultRequest | API-F024..API-F025 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| SpatialCreateRequest | API-F026..API-F027 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| SpatialSaveRequest | API-F028..API-F030 | 3 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| SpatialImportRequest | API-F031 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| LabFaultRequest | API-F032..API-F033 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| HistoryArchiveRequest | API-F034..API-F035 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| ReportPreviewRequest | API-F036..API-F040 | 5 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| ReportArchiveRequest | API-F041..API-F042 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| PortfolioInstallItem | API-F043..API-F045 | 3 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| PortfolioInstallRequest | API-F046 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| PortfolioSimulateRequest | API-F047 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| PortfolioCloneRequest | API-F048..API-F049 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| SpatialReportRequest | API-F050 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringProjectCreateRequest | API-F051..API-F052 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringProjectSaveRequest | API-F053..API-F055 | 3 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringStatusRequest | API-F056 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringRollbackRequest | API-F057 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringSizingRequest | API-F058..API-F059 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringSizingSaveRequest | API-F060..API-F061 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringSizingCompareRequest | API-F062..API-F063 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringApplicationRequest | API-F064..API-F069 | 6 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringApplicationSaveRequest | API-F070..API-F071 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringApplicationEvaluateRequest | API-F072 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringApplicationSimulateRequest | API-F073..API-F076 | 4 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringApplicationCoreSimulateRequest | API-F077..API-F078 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringApplicationMultiaxisRequest | API-F079..API-F087 | 9 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringIdentifyRequest | API-F088..API-F090 | 3 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringTuningRequest | API-F091..API-F094 | 4 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringTuningSaveRequest | API-F095..API-F096 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringTuningCompareRequest | API-F097..API-F098 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringTuningApplyRequest | API-F099 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringTuningRollbackRequest | API-F100..API-F101 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringSequenceRequest | API-F102..API-F108 | 7 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringSequenceSaveRequest | API-F109..API-F110 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringSequenceScanRequest | API-F111..API-F114 | 4 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringSequenceL2AdvanceRequest | API-F115..API-F116 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringCommissioningRequest | API-F117..API-F119 | 3 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringCommissioningSaveRequest | API-F120..API-F121 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringCommissioningRunRequest | API-F122 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringCloneRequest | API-F123..API-F125 | 3 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringImportRequest | API-F126 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringReportRequest | API-F127..API-F128 | 2 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringDocumentRequest | API-F129 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |
| EngineeringPermissionRequest | API-F130 | 1 | Pydantic valida tipos/literales/límites; servicio valida contrato y semántica | Campos obligatorios/defaults, límites Pydantic y reglas cruzadas del servicio | Conforme en suites API + inventario |

### 3.4 Contratos B39–B47

| Grupo | IDs cubiertos | N | Validación individual | Validación cruzada/estado | Resultado/evidencia |
|---|---|---|---|---|---|
| Envelope común | ENV-01..ENV-12 | 12 | Tipos, estados, hashes SHA-256 y consistencia documental | Revisión encadenada, aprobación, inmutabilidad y referencias entre documentos | Conforme (`_envelope`, `verify_document`) |
| Proyecto/alcance instalaciones | B41-01..B41-09 | 9 | Campos requeridos, IDs únicos, timezone IANA, referencias existentes | Instalación↔assets, alcance↔conjunto declarado, ciclos de parentesco | Conforme; + F-08 |
| Equipos y referencias | B41-10..B41-27 | 18 | asset_kind/status, axis_ids listas, catálogo B22, configuración B17 | Referencias cruzadas y ciclo de jerarquía | Conforme |
| Configuraciones/escenarios/documentos | B41-28..B41-39 | 12 | Listas de objetos, referencias, content_hash, semilla, documentos | Escenario simulado exige semilla; hash y tamaño | Conforme; + F-08 |
| Permisos/trazabilidad | B41-40..B41-41 | 2 | Listas de objetos, subject/capabilities, artifact_ref | Capacidades conocidas y referencias de artefacto | Conforme; + F-08 |
| Entradas requeridas y unidades | B42-01..B42-09 | 9 | Finitud, unidades exactas, signos físicos, ratio>0, eficiencia (0,1] | Inercia reflejada, potencia/par, coherencia ciclo-motion | Conforme; + F-01 |
| Ciclo, frenado y térmica base | B42-10..B42-20 | 11 | Segmentos objeto, duración>0, unidades s/rad/s/N·m; braking >0; thermal >0 | Potencia RMS/térmica, límites de ciclo, energía de frenado | Conforme; + F-01 |
| Grupo eléctrico de retención (7 familias) | B42-21..B42-39 | 19 | Unidades/finitud/enteros; familia y grupo completo | Grupo requerido por familia, impedancias/órdenes y corriente de retención | Conforme en 8 proyectos/sensibilidad |
| Bloques opcionales y metadatos | B42-40..B42-47 | 8 | Bloques objeto, unidades C/m/V/rad/s/N·m/W, límites ≥0, cooling texto | Ambiente/altitud/alimentación/límites vs cálculo | Conforme; + F-01 |
| Incertidumbres, correlaciones, selección y estudio | B42-48..B42-56 | 9 | Estructura de listas/objetos, coeficientes [-1,1], incertidumbre≥0, referencias B22 | Unidades heredadas, correlaciones únicas, sensibilidad y selección | Conforme; R-01/R-02 preservados |
| Aplicación, ejes y relaciones cinemáticas | B43-01..B43-19 | 19 | Tipo/kind, IDs, versión, ejes ≥2 y finitud/dominios; relaciones con ejes existentes | Ejes únicos, relaciones de ejes existentes, ratio y límites | Conforme; + F-02/F-03 |
| Parámetros por tipo (8 esquemas) | B43-20..B43-66 | 47 | Unidades exactas, parámetros requeridos, signos y órdenes | Fórmulas de carga, envolvente, termodinámica, posicionamiento y devanado | Conforme; + F-02 |
| Parámetros opcionales e inercia genérica | B43-67..B43-74 | 8 | Unidades y dominios; inercia genérica >0 | Termodinámica opcional, posicionamiento, damping multieje y simulación | Conforme; + F-02 |
| Envolvente, interfaz y binding | B43-75..B43-88 | 14 | Envolvente ≥0, rango térmico ordenado, interlocks lista de textos, interfaz objeto/listas, binding y time_scale decimal | Coherencia envelope-ejes-escenario; semilla simulado; time_scale positivo | Conforme; + F-03 |
| Constraints y operaciones de simulación | B43-89..B43-98 | 10 | Damping ≥0, speed_rad_s ≥0, steps/dt límites, fallas/ejes, config canónica | Simulación, simulación-core y multieje; unidades/esquema al revalidar | Conforme; R-03/R-06 preservados |
| Estudio y planta | B44-01..B44-14 | 14 | Estudio/refs/modos, estructura/orden entero, gain/tau>0 con unidades 1/s, metadatos | Pertenencia a proyecto/instalación/equipo y dominio de validez | Conforme; + F-05 |
| Experimento y límites de seguridad | B44-15..B44-22 | 8 | Excitación step, amplitud>0, duración/período>0, semilla entera no bool, límites con unidad/valor | Horizonte ≤1,000,000 y envelopes de aplicación/B15 | Conforme; + F-04/F-05 |
| Algoritmo, restricciones y convergencia | B44-23..B44-31 | 9 | Algoritmo admitido, versión/objetivo texto, constraints objeto, decimales finitos, convergencia tolerance>0 y max_iterations entero | Restricciones efectivas, delay 0..50, hold≥1 | Conforme; + F-04/F-05 |
| Resultados y aplicación B17 | B44-32..B44-35 | 4 | Ganancias/márgenes/convergencia verificados; requires_approval y referencias | Aplicación/reversión solo vía B17 aprobada | Conforme (suites B44) |
| Identificación ARX | B44-36..B44-37 | 2 | Muestras ≥10, inputs/outputs decimales finitos, período>0 | Covarianza/incertidumbre y reproducibilidad | Conforme (test identificación) |
| Secuencia e interfaz | B45-01..B45-08 | 8 | Listas de variables, tipos, sources/command_ref, io_mapping/axis_refs listas | Nombres únicos, acciones↔salidas, referencias de ejes | Conforme; + F-07 |
| Etapas, acciones y transiciones | B45-09..B45-16 | 8 | IDs únicos, initial exacto, position objeto, qualifier/action_ref/duration entero, transiciones existentes | S/R sin conflicto, duración y referencias | Conforme; + F-07 |
| Expresiones y ramas | B45-17..B45-19 | 3 | Estructura de expresiones/operandos finitos y ramas/sincronización | Pasos existentes, profundidad 32, nodos 8192/expresión, ramas ≥2 | Conforme; D-08 preservado |
| Timing, semántica y runtime L2 | B45-20..B45-29 | 10 | scan/time_base entero >0, watchdog≥scan, política, max transiciones, límites L2 | L2: 1024 etapas, 4096 transiciones/acciones, 256 variables/salidas, 8192 nodos, 64 trans/scan, fail-closed | Conforme; + F-07; diferencia L2/L3 probada |
| Protocolo, alcance y precondiciones | B46-01..B46-08 | 8 | Modo virtual, safety sin energización, scope listas texto, roles, precondiciones con referencia | Referencias proyecto/escena/permisos y sellado | Conforme; + F-06 |
| Casos, expectativas y evidencia | B46-09..B46-17 | 9 | case_id único, setup objeto, steps lista objetos, expected valor/unit/tolerance decimales, abortos/evidencia | Unidad esperada vs métrica, tolerancia y evidencia requerida | Conforme; + F-06 |
| Simulación primer orden | B46-18..B46-23 | 6 | Modelo/gain/tau/tiempos enteros, inputs/faults tipados, active booleano, noise≥0 | Budget 1,000,000 muestras, fallas y reproducibilidad | Conforme; R-04 preservado |
| Simulación núcleo B7/B9 y ejecución | B46-24..B46-27 | 4 | Familia/variante en catálogo 7/16, comandos decimales, seed, ejecución/veredicto/informe | Catálogo real y B15/B16; presupuesto de muestras; informe B40 | Conforme; + F-06 |
| Documento, unidades y metadatos | B39-01..B39-04 | 4 | Contract/version, unidades mm/deg, sistema coordenado, integridad hash | Camera/transformaciones y canonicalización | Conforme; D-09 preservado |
| Marcos, colocaciones, capas, rutas y anotaciones | B39-05..B39-10 | 6 | Listas/objetos, IDs únicos, geometría finita, referencias de marco/capa/símbolo, endpoints/waypoints | Ciclos de marcos, pertenencia y límites de tamaño | Conforme |
| Vínculos, relaciones y catálogo | B39-11..B39-20 | 10 | Listas/objetos tipados, magnitudes/unidades admitidas, ratio≠0, signo±1, frescura>0 | Conflictos visuales, fuentes telemetría, puertos/partes móviles y símbolos | Conforme; revisión UI/API |
| Bundle import/export | B39-21 | 1 | ZIP/JSON, manifiesto, checksums, límites de tamaño/rutas | Round-trip y rechazo de entradas malformadas | Conforme; D-09 |
| Históricos, período y consultas | B40-01..B40-03 | 3 | Muestras/estados/calidades/modos, período ordenado/timezone, límites 1..5000 y fechas | Rango, cobertura y cursor; exportación acotada | Conforme; D-11 |
| Archivo y retención | B40-04 | 1 | before_ns/reason y límites | Archivo/restore atómico en PostgreSQL | Conforme; PG 42/42 |
| Informe, scope, opciones, plantilla y exportación | B40-05..B40-11 | 7 | Envelope/report_id, scope multiinstalación, opciones, plantilla conocida, export csv/pdf, archive | Identidad/hash, secciones/métricas y fuentes | Conforme; D-10 |
| Métricas y persistencia | B40-12..B40-14 | 3 | Tipos/agregaciones/valores decimales, value_numeric y auditoría append-only | SQL constraints, FKs y migraciones 4–10 | Conforme; PG 10+6+4+3 |
| Portafolio e instalación/simulación/clon | B47-01..B47-11 | 11 | 8 códigos, documentos B39/B41–B46 validados, semilla, clone/restore | Instalación idempotente, 8 proyectos, simulación determinista y restauración | Conforme; B47 + PG 1/3 |

### 3.5 Configuración C++, familias, interfaces nativas y PostgreSQL

| Grupo | IDs cubiertos | N | Validación individual | Validación cruzada/estado | Resultado/evidencia |
|---|---|---|---|---|---|
| Configuración B17 (35 parámetros) | CFG-01..CFG-35 | 35 | Rango, finitud, clave conocida y criticidad C1/C2/C3 | Aplicación B17, validación y rechazo de clave desconocida | Conforme; D-12 preservado |
| Familias/variantes B7/B9 | FAM-01..FAM-16 | 16 | Selección por catálogo, referencia finita y aislante | Plataforma/familia multieje y pruebas B7/B9 | Conforme; 7 familias/16 variantes |
| Interfaces nativas C++/pybind | NAT-01..NAT-08 | 8 | Guardias isfinite, catálogo, estado seguro, capacidad fija y digest | Integración B14/B15/B16/B45/B43 y build identity | Conforme; C++ focalizado y extensión verificada |
| PostgreSQL tablas/columnas | DB-0001..DB-0211 | 211 | Tipos SQL, CHECK, FKs, triggers, migraciones con checksum y rollback | Transacciones, auditoría encadenada, restauración y aislamiento | Conforme; 42 pruebas PostgreSQL aisladas |

## 4. Validaciones cruzadas relevantes

| Cruce | Regla verificada | Caso/evidencia | Resultado |
|---|---|---|---|
| Proyecto↔instalación↔equipo↔referencias | IDs existentes, alcance subconjunto, sin ciclos, refs B17/B22/B39 | `test_engineering_projects.py`; `test_robustness_inventory.py::test_project_*`; PG V-A/B | Conforme |
| Aplicación↔tuning↔B15 | Envelope de aplicación vs límites B44 y B15; aprobación B17 para aplicar | `test_tuning_rejects_experiment_outside_application_envelope`; `test_compare_apply_and_rollback_through_b17` | Conforme |
| Multieje↔B15/B16 | Relación de ejes, acoplamiento y propagación; Reversal bloquea a 0,3 N·m | `test_engineering_multiaxis.py`; C++ `test_integration_link`; docs B43.5 | Conforme; B-01 cerrado |
| SFC↔capacidad L2/L3 | L3 admite `max_transitions_per_scan=65`; L2 rechaza al cargar; ambos enclavan `seguro` | `test_robustness_inventory.py::test_l2_l3_declared_capacity_difference_is_observable`; `test_sequence_l2.py` | Conforme; diferencia documentada |
| Secuencia↔runtime↔B18 | Variables/acciones declaradas, transiciones válidas, watchdog y transferencia de eventos/alarmas | `test_engineering_sequences.py`; `test_sequence_l2.py`; `test_robustness.py` | Conforme |
| B46↔catálogo B7/B9↔B40 | Familia/variante real, comandos válidos, muestra/presupuesto y evidencia/reporte sellado | `test_engineering_commissioning.py`; `test_robustness_inventory.py::test_commissioning_*` | Conforme |
| B40 período/scope↔PostgreSQL | Rango ordenado, timezone, cursor, migraciones/índices/FKs y archivado atómico | `test_robustness.py`; PG `test_reporting_postgres.py` 8 y `test_v_*` 23 | Conforme |
| B39 documento↔catálogo↔bundle | IDs, referencias de marcos/capas/puertos, colisiones visuales, manifiesto y checksums | `test_spatial_api.py`; `test_b47_contract.py`; `test_robustness.py`; PG espacial | Conforme |
| Persistencia↔atomicidad | Rechazo no altera revisión/contenido; rollback/auditoría en PostgreSQL | `test_robustness.py::test_rejected_updates_do_not_modify_persisted_state`; PG `test_audit_corrections`, `test_v_*` | Conforme |
| Decimal→presentación | 6 lugares fijos; <5e-7 se presenta como 0; >~1e21 se rechaza explícitamente; contexto 28 dígitos | `test_robustness_inventory.py::test_decimal_six_places_and_underflow_presentation_convention`; `test_robustness.py` | Conforme como convención; ratificación del propietario pendiente |

## 5. Defectos demostrados y correctivos CC-ROB-02

| ID | Severidad | Defecto reproducido antes | Correctivo mínimo aplicado | Prueba/evidencia |
|---|---|---|---|---|
| F-01 | Media | B42 aceptaba unidades incorrectas en campos opcionales `cycle.segments` (3), `braking` (3), `limits` (4), `environment` (2) y `supply` (1) | Validación de unidad exacta por campo opcional en `validate_sizing` | `test_robustness_inventory.py::test_sizing_optional_units_are_enforced` (13 casos param.) + caso válido |
| F-02 | Media | B43 aceptaba parámetros desconocidos fuera del esquema del tipo (p. ej. campo termodinámico en conveyor); no había control de claves admitidas ni de inercia genérica | Conjunto de claves admitidas por tipo + opcionales declarados (termodinámica, posicionamiento, multieje, inercia) con unidad/dominio | `test_application_rejects_unknown_parameters_and_malformed_interface`; suites B43 |
| F-03 | Media | B43 aceptaba `interface` no objeto o listas inválidas e interlocks con elementos no texto en constraints/envelope | Validación estructural de interfaz, constraints y envelope | `test_application_rejects_unknown_parameters_and_malformed_interface`; `test_robustness.py` |
| F-04 | Media | B44 `constraints=[]` y `convergence.tolerance="abc"` producían HTTP 500 al invocar el ajuste | Guardias de tipo en `tune`: constraints/convergence objeto y tolerance decimal positiva | `test_tuning_rejects_malformed_declared_fields` (casos constraints/tolerance) |
| F-05 | Media | B44 aceptaba convergencia ausente/max_iterations texto, order texto, unidad de gain incorrecta, seed booleano, excitación no step y versión numérica | Validación de contrato en `tune`/`validate_tuning` (tipos, unidades, convergencia, límites de seguridad, semilla no bool) | `test_tuning_rejects_malformed_declared_fields` (10 casos) + válido |
| F-06 | Media | B46 aceptaba scope con listas inválidas, setup/steps de tipo incorrecto y familia/variante desconocida en vista previa | Validación de scope/casos y catálogo real de familias/variantes B7/B9 | `test_commissioning_rejects_malformed_case_fields` (4 casos) + familia desconocida/válida |
| F-07 | Media | B45 aceptaba io_mapping/axis_refs no listas, position no objeto y timing sin time_base_ms o inválido | Validación estructural y time_base entero positivo en `validate_sequence` | `test_sequence_rejects_malformed_optional_fields` (5 casos) + válido; prueba L2/L3 |
| F-08 | Media | B41 respondía 500 ante elementos no objeto en installations/assets/documents/permissions/traceability, elementos no texto en scope/asset_ids y capabilities no lista | Guardias de lista de objetos/textos y capacidades en `validate_project` | `test_project_rejects_non_object_collection_items_without_500` (5) + scope/permissions; suites B41 |

Total: **8 defectos demostrados y 8 correctivos aplicados**; no se modificaron ecuaciones, umbrales B15, arquitectura, contratos aprobados ni fuentes científicas. Las pruebas de inventario amplían cobertura en **45 casos** (sin duplicar el baseline API/C++/UI).

## 6. Condiciones CC-ROB-01R — resolución documental y experimental

| Condición | Resolución CC-ROB-02 | Evidencia |
|---|---|---|
| Cobertura campo a campo | Inventario individual de **1146 entradas** en 17 categorías; 100 % delimitado a ese universo; combinaciones exhaustivas no cubiertas | Inventario + esta matriz |
| Presupuesto 1,000,000 pasos/muestras B44/B46 | Enforced en `tuning_engine.MAX_SIMULATION_STEPS` y `commissioning_engine.MAX_SIMULATION_SAMPLES`; exceso rechazado 422. Confirmación como requisito contractual/ratificación del propietario pendiente; no se convierte en requisito inventado | `test_robustness.py::test_tuning_rejects_nonfinite_huge_and_unbounded_experiments`; `test_robustness.py::test_commissioning_rejects_malformed_and_unbounded_cases`; código `>`/`samples >` |
| Decimal 6 lugares/28 dígitos y subdesbordamiento a cero | Verificado experimentalmente: cuantización 6 lugares, `<5e-7` se presenta como `0`, >~1e21 rechazado con error de contrato; es convención de presentación existente, no límite físico. Documentado y ratificación del propietario pendiente | `test_robustness_inventory.py::test_decimal_six_places_and_underflow_presentation_convention`; `api/decimal_guard.py` |
| Dominios de signo B42/B43 (incluidos campos no usados por la ley) | Mantienen las validaciones físicas/positivas existentes y se añadieron solo unidades/tipos faltantes; campos no usados por la ley (p. ej. `static_head_m`, `brake_torque_nm`, `stroke_m`, `dwell_s`, `precision_m`, `friction_nm`, `taper`) quedan señalados para decisión del propietario; no se relajaron ni inventaron dominios | Código `sizing_engine.py` / `application_engine.py`; esta matriz; inventario B42/B43 |
| Diferencia capacidad/profundidad B45 L2 vs L3 | L3 valida profundidad 32 y 8192 nodos por expresión; L2 impone capacidad fija (1024 etapas, 4096 transiciones/acciones, 256 variables/salidas, 8192 nodos totales, 64 trans/scan) y rechaza planes mayores al cargar. Diferencia observable y documentada, sin transición insegura | Nuevo test L2/L3 (`max_transitions_per_scan=65`): L2 422 `SEQUENCE_L2_LOAD_FAILED`, L3 200; `test_sequence_l2.py`; docs B45 |
| Severidad/procedimiento D-01 y D-14 | Se preservan reevaluaciones: D-01 media-alta (fail-closed, sin movimiento inseguro demostrado); D-14 media con implicancia operacional (referencia inválida bloquea orden). Ratificación del propietario sobre procedimiento permanece pendiente; no hay defecto grave abierto | Correctivos y pruebas vigentes en `CC-ROB-01R-dictamen-robustez.md`; suites UI/C++ |
| Pruebas E2E y PostgreSQL Fundamento V no ejecutadas | PostgreSQL: ejecutadas todas las suites pertinentes en bases temporales aisladas, incluidas `test_v_a` 10, `test_v_b` 6, `test_v_c` 4, `test_v_c1` 3: **42/42 PostgreSQL**. E2E: suite completa de 15 specs no se re-ejecutó por costo/entorno no modificado en CC-ROB-02; las 10 pruebas E2E focalizadas de vistas/robustez intervenidas están vigentes y cubren los flujos tocados; decisión del propietario sobre corrida E2E completa pendiente | PG aislado por suite: 3+1+1+2+8+3+1+10+6+4+3=42 passed; E2E focalizadas 10/10; Vitest 127 |

## 7. Cobertura, omisiones y dictamen

- **Cobertura:** 1146/1146 entradas individuales inventariadas y clasificadas; validación estructural/dominio y campaña focalizada en todas las capas. No se realizaron combinaciones exhaustivas de todos los campos entre sí, pruebas físicas, HIL ni AWS.
- **Omisiones conocidas:** suite E2E completa (solo focalizadas), pruebas C++ baseline completas no re-ejecutadas en CC-ROB-02 (sin cambios C++ en este incremento; evidencia vigente focalizada), y dominios de signo no aprobados que requieren al propietario.
- **Bloqueos:** ninguno de seguridad o defecto grave demostrado dentro del universo; las decisiones abiertas son de ratificación contractual/dominio/procedimiento y no impidieron corregir defectos menores demostrados.
- **Dictamen:** **CONDICIONADO** — técnicamente conforme en el universo inventariado tras F-01–F-08, con ratificación del propietario pendiente para presupuesto/decimal/dominios de signo, severidad D-01/D-14 y corrida E2E completa; aceptación definitiva exclusiva de makeAutomatic.
