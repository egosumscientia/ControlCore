# CC-ROB-02 — Informe de robustez campo a campo

> **Actualización CC-ROB-04 (2026-12-28):** cierre técnico definitivo en `CC-ROB-04-cierre-definitivo.md`; F-09 (preservación de no nulos <5e-7 y digest B44 a precisión completa) y F-10 (`static_head_m` firmado) corregidos; dictamen **FAVORABLE DE CIERRE TÉCNICO DEL SOFTWARE** en alcance virtual.

> **Nota CC-ROB-03 (2026-12-28):** los conteos de este informe (1146) fueron reconciliados en `CC-ROB-03-dictamen-final.md` a **1585 entradas individuales** tras expansión de filas compuestas de contrato, corrección de herencia Pydantic (58 modelos/138 campos) y reclasificación UI; el inventario y la matriz fueron actualizados. El dictamen final vigente es **CONDICIONADO**.

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Programa:** CC-ROB-02 — Validación exhaustiva de robustez campo a campo  
**Referencia de partida:** `ead877e` + correctivos CC-ROB-02 locales  
**Fecha:** 2026-12-28  
**Dictamen:** **CONDICIONADO**  
**Autoridad de aceptación:** makeAutomatic — el agente no declara aceptación definitiva

## 1. Resumen ejecutivo y dictamen

Se completó la validación campo a campo del universo inventariado de ControlCore:
**1146 entradas individuales** en ocho vistas React/TypeScript, **156 rutas** y
**56 modelos Pydantic** (130 campos), contratos B39–B47, **35 parámetros** de
configuración B17, **7 familias/16 variantes**, interfaces nativas C++/pybind
focalizadas y **211 columnas** de **22 tablas** PostgreSQL. El inventario y la
matriz están en:

- `docs/05-validacion/CC-ROB-02-inventario-entradas.md`
- `docs/05-validacion/CC-ROB-02-matriz-validacion.md`

**Dictamen: CONDICIONADO.** El universo inventariado queda verificado en
tipos, unidades, dominios declarados, referencias, estados y atomicidad; se
demostraron y corrigieron **8 defectos menores** con pruebas focalizadas. No
existe defecto grave de seguridad ni bloqueo técnico pendiente con causa
conocida. La calificación sigue condicionada porque requieren ratificación del
propietario: (a) convertir el presupuesto de 1 000 000 de pasos/muestras B44/B46
en requisito contractual, (b) la convención decimal de 6 lugares/28 dígitos y
redondeo a cero, (c) los dominios de signo de campos B42/B43 no usados por las
leyes, (d) la severidad/procedimiento de D-01/D-14 y (e) la pertinencia de la
suite E2E completa. **«100 %» significa 100 % del universo inventariado y
verificado, no garantía absoluta ni aptitud física/industrial.**

## 2. Conteos exactos (sin duplicación estadística)

| Categoría | Entradas | Detalle |
|---|---:|---|
| UI — ocho vistas | 244 | Centro de operación 7, Tendencias 2, Alarmas y eventos 2, Estación gráfica 57, Portafolio 13, Ingeniería 134, Laboratorio 12, Administración 17 |
| API — rutas/operaciones | 156 | `api/main.py` (incluye 85 operaciones POST/PUT/DELETE y lecturas/WS) |
| API — campos Pydantic | 130 | 56 modelos request |
| Contrato común B41–B46 | 12 | envelope, hash, revisión, estados y procedencia |
| B41 Proyecto | 41 | proyecto, alcance, instalaciones, equipos, configuraciones, escenarios, documentos, permisos y trazabilidad |
| B42 Dimensionamiento | 56 | requeridos, ciclo, frenado, térmica/familias, opcionales, incertidumbres, correlaciones y selección |
| B43 Aplicaciones | 98 | 8 tipos/47 parámetros de esquema, 13 opcionales, ejes/relaciones, envolvente, binding, constraints y operaciones de simulación |
| B44 Sintonización | 37 | estudio, planta, experimento, algoritmo/restricciones/convergencia, resultados, aplicación e identificación |
| B45 Secuencias SFC | 29 | secuencia/interfaz, etapas/acciones/transiciones, expresiones/ramas, timing/semántica y runtime L2 |
| B46 Puesta en marcha | 27 | protocolo, alcance, precondiciones, casos, simulación primer orden, núcleo B7/B9, ejecución y evidencia |
| B39 Espacio/estación | 21 | documento, marcos, colocaciones, capas, rutas, anotaciones, grupos, vínculos, relaciones, catálogo y bundle |
| B40 Históricos/informes | 14 | muestras, período, consultas, archivo, informe, scope, opciones, plantilla, métricas y persistencia |
| B47 Portafolio | 11 | 8 códigos, instalación, simulación, clon/restauración, documentos y señales |
| B17 Configuración C++ | 35 | parámetros con unidad, criticidad, mínimo, máximo y defecto |
| Familias B7/B9 | 16 | 7 familias: dc, bldc, pmsm, induction, synchronous, stepper, srm |
| PostgreSQL | 211 | columnas inventariadas en 22 tablas; más migraciones/constraints descritos en B40/B41/B39/B47 |
| Interfaces nativas/identidad | 8 | controlador, perfil, FamilyBench, catálogo, runtime, SFC L2, multieje y digest pybind |
| **Total** | **1146** | **universo delimitado de esta validación** |

## 3. Defectos demostrados y correctivos

| ID | Defecto demostrado antes del correctivo | Correctivo mínimo | Prueba nueva/regresión |
|---|---|---|---|
| F-01 | B42 aceptaba unidades incorrectas en 13 campos opcionales (`cycle` 3, `braking` 3, `limits` 4, `environment` 2, `supply` 1) | Validación de unidad exacta en `validate_sizing` | `test_sizing_optional_units_are_enforced` (13 casos param.); caso válido 200 |
| F-02 | B43 aceptaba parámetros desconocidos fuera del esquema del tipo e inercia genérica sin control | Claves admitidas por tipo + opcionales declarados con unidad/dominio | `test_application_rejects_unknown_parameters_and_malformed_interface`; suites B43 |
| F-03 | B43 aceptaba `interface`/listas inválidas e interlocks con elementos no texto | Validación de `interface`, constraints y envelope | misma prueba + `test_robustness.py` |
| F-04 | B44 `constraints=[]` y `convergence.tolerance="abc"` producían HTTP 500 | Guardias de objeto/decimal en `tune` | `test_tuning_rejects_malformed_declared_fields` |
| F-05 | B44 aceptaba convergencia ausente/`max_iterations` texto, `order` texto, unidad de ganancia incorrecta, semilla booleana, excitación no `step` y versión numérica | Validación de contrato en `tune`/`validate_tuning` | 10 casos param. + válido |
| F-06 | B46 aceptaba scope con listas inválidas, `setup`/`steps` mal tipados y familia/variante desconocida en vista previa | Validación de scope/casos y catálogo real de familias | 4 casos param. + familia desconocida/válida |
| F-07 | B45 aceptaba `io_mapping`/`axis_refs` no listas, `position` no objeto y `timing.time_base_ms` ausente/ inválido | Validación estructural y base entera positiva | 5 casos param. + válido; prueba L2/L3 |
| F-08 | B41 respondía 500 ante elementos no objeto en colecciones, elementos no texto en alcance/`asset_ids` y `capabilities` no lista | Guardias de lista de objetos/textos/capacidades en `validate_project` | 5 casos param. + scope/permissions |

**Conteos:** 8 defectos demostrados, 8 correctivos aplicados, 45 pruebas nuevas
en `api/tests/test_robustness_inventory.py`. No se modificaron ecuaciones,
modelos científicos, umbrales B15, arquitectura, formatos aprobados, fuentes
científicas ni dependencias. Los correctivos R-01–R-06 y B-01-C de
CC-ROB-01R se conservaron y se validaron en las suites vigentes.

## 4. Campaña de validación ejecutada

| Evidencia | Resultado | Notas |
|---|---|---|
| Suite API no PostgreSQL completa | **236 passed, 30 skipped, 0 failed** | `pytest -q api/tests` excluyendo los 5 archivos PostgreSQL ejecutados aparte; los 30 skipped son pruebas PostgreSQL/condicionales ya cubiertas en instancias aisladas |
| `api/tests/test_robustness_inventory.py` | **45 passed** | 13 unidades opcionales, 10 campos B44, 4+1 B46, 5+1 B45, 5+2 B41, 3 B43, decimal y L2/L3 |
| PostgreSQL aislado por suite (11 archivos) | **42 passed, 0 failed** | `test_audit_corrections` 3; `test_engineering_postgres` 1; `test_spatial_postgres` 1; `test_postgres_api` 2; `test_reporting_postgres` 8; `test_b47_persistence` 3; `test_portfolio_postgres` 1; `test_v_a_postgres` 10; `test_v_b_postgres` 6; `test_v_c_postgres` 4; `test_v_c1_postgres` 3 |
| Suite focalizada de ingeniería/robustez | **108+ passed** en la iteración previa; toda la suite no PostgreSQL 236/236 en la final | Incluye sizing, aplicaciones, tuning, secuencias, commissioning, proyectos, integración, reportes, portafolio y robustez |
| C++ focalizado vigente | **4 casos/22 checks** (`test_input_robustness`) y **10 casos/126 checks** (`test_integration_link`) | Evidencia de B-01-C/CC-ROB-01R; sin cambios C++ en CC-ROB-02 |
| Baseline C++ previo | **21 binarios, 64 648 checks** | Evidencia histórica de CC-ROB-01; no se re-ejecutó en este incremento |
| UI Vitest secuencial | **127 passed** | Sin cambios UI en CC-ROB-02; evidencia previa vigente |
| E2E Chrome focalizadas | **10/10** | `robustness` 2, `consolidation` 4, `family-flow` 1, `spatial-station` 1, `technician-config-audit` 1, `engineering-flow` 1 |
| E2E suite completa (15 specs) | **No re-ejecutada** | Sin cambios UI; decisión de pertinencia del propietario (15 specs totales; 10 pruebas focalizadas ya cubren vistas/controles intervenidos) |

No se ejecutaron pruebas físicas, HIL, energización, hardware real, AWS ni
combinaciones exhaustivas de todos los campos entre sí. No se afirma que la
suite de 236 + 42 + focalizadas equivalga a una certificación industrial.

## 5. Resolución de condiciones pendientes de CC-ROB-01R

1. **Cobertura:** sustituida la matriz agrupada de 45 unidades por inventario
   individual de 1146 entradas y matriz por grupos/IDs con validación
   individual y cruzada. La cobertura es 100 % del universo inventariado; no se
   extiende a combinaciones exhaustivas ni a hardware.
2. **Presupuesto B44/B46 de 1 000 000:** aplicado en código (`tuning_engine.py`
   y `commissioning_engine.py`), verificado con rechazos 422 por encima del
   límite y por el uso de `>` en la condición de pasos/muestras. No se ejecutó
   el borde exacto de 1 000 000 de iteraciones reales por costo de simulación;
   la condición admite igualdad. **Ratificación contractual pendiente.**
3. **Decimal de 6 lugares/28 dígitos y redondeo a cero:** verificado
   experimentalmente con `test_decimal_six_places_and_underflow_presentation_convention`:
   `0.123456789 → 0.123457`, `0.0000004 → 0`, valores no representables como
   `1e30` lanzan `EngineeringError` en lugar de 500. Es convención de
   presentación existente; **ratificación del propietario pendiente** si se
   desea cambiar el contrato o la cota de subdesbordamiento.
4. **Dominios de signo B42/B43, incluidos campos no usados por las leyes:** se
   conservaron las restricciones existentes y se añadieron solo tipos/unidades
   faltantes. Campos como `static_head_m`, `brake_torque_nm`, `stroke_m`,
   `dwell_s`, `precision_m`, `friction_nm` y `taper` quedan expresamente
   señalados para ratificación del propietario; no se relajaron ni inventaron
   dominios sin fundamento. `taper` negativo se mantiene aceptado al no existir
   restricción aprobada.
5. **B45 L2/L3:** diferencia resuelta documentalmente y con prueba nueva:
   L3 admite `max_transitions_per_scan=65` (200), L2 rechaza al cargar (422
   `SEQUENCE_L2_LOAD_FAILED`); L2 aplica capacidad fija y L3 profundidad/nodos
   por expresión; ambos enclavan `seguro`. Sin transición insegura.
6. **D-01/D-14:** reevaluaciones preservadas (D-01 media-alta, D-14 media con
   implicancia operacional); procedimiento de corrección sin detención obligatoria
   **pendiente de ratificación del propietario**; sin defecto grave abierto.
7. **Pruebas PostgreSQL/E2E:** las 11 suites PostgreSQL pertinentes se
   ejecutaron en bases temporales aisladas: **42/42 passed**, incluidas las
   pruebas de Fundamento V (`test_v_a` 10, `test_v_b` 6, `test_v_c` 4,
   `test_v_c1` 3) y las 2 pruebas omitidas previamente. La suite E2E completa
   de 15 specs no se re-ejecutó por no haber cambios UI y por costo de entorno;
   las 10 focalizadas están vigentes. **Pertinencia de la E2E completa queda a
   decisión del propietario.**

## 6. Omisiones, bloqueos y riesgos residuales

- **Omisiones:** E2E completa (15 specs, solo focalizadas 10/10); baseline C++
  completo no re-ejecutado (sin cambios C++ en este incremento; focalizadas
  4/22 y 10/126 vigentes); pruebas físicas/HIL/AWS fuera de alcance; borde
  exacto de 1 000 000 de pasos no simulado por costo; combinaciones exhaustivas
  de dominios no ejecutadas.
- **Bloqueos:** ninguno de seguridad o defecto grave demostrado dentro del
  universo inventariado. Las decisiones de ratificación no bloquearon los
  correctivos menores ni el análisis; determinan la aceptación contractual.
- **Riesgos residuales:** el inventario depende de la versión `ead877e` +
  correctivos locales; cambios futuros de contrato/UI/C++ deben regenerar o
  actualizar inventario y matriz; los dominios de campos no usados por leyes
  requieren confirmación; la difusión de presentación decimal a cero puede
  ocultar magnitudes físicas diminutas si no se documenta como convención.

## 7. Calidad y reutilización

- **Componentes reutilizados:** `api/decimal_guard.py`, `EngineeringError`,
  `validate_*` de los motores B41–B46, catálogo `FamilyRuntime.families()` de
  C++/pybind, contratos y esquemas existentes, fixtures de prueba B41–B46 y
  utilidades de persistencia PostgreSQL; no se crearon motores ni clases
  duplicadas.
- **Componentes nuevos/modificados:** nuevos solo
  `api/tests/test_robustness_inventory.py` y los tres documentos de
  `docs/05-validacion/CC-ROB-02-*`; se añadieron validaciones mínimas en
  `sizing_engine.py`, `application_engine.py`, `tuning_engine.py`,
  `commissioning_engine.py`, `sequence_engine.py` y
  `engineering_contract.py`, reutilizando las funciones y códigos existentes.
- **Duplicaciones:** no se añadieron funciones equivalentes; el chequeo de
  unidades y tipos se apoya en los validadores existentes de cada motor. La
  extracción del inventario se realizó con script local no versionado; la
  fuente de verdad sigue siendo código/contratos.
- **Refactorizaciones:** ninguna general; solo guardias y validaciones
  focalizadas, sin cambios de arquitectura, ecuaciones, protecciones ni
  dependencias.
- **Riesgos de mantenibilidad:** inventario/matriz están acoplados a la
  versión del repositorio; se recomienda repetir la generación al modificar
  contratos y mantener las pruebas focales para las reglas nuevas.

## 8. Conclusión

CC-ROB-02 verifica el universo inventariado de **1146 entradas** con campaña
API/PostgreSQL/C++ focalizada/UI/E2E focalizada y corrige 8 defectos menores
demostrados. El dictamen es **CONDICIONADO** por las ratificaciones del
propietario enumeradas en §1 y §5; no existe bloqueo técnico de seguridad
pendiente. La aceptación definitiva, la eventual conversión de presupuestos y
convenciones en requisitos contractuales y la decisión sobre la suite E2E
completa corresponden exclusivamente a makeAutomatic.
