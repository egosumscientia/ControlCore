# CC-ROB-01 — Informe técnico consolidado de robustez

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Programa:** CC-ROB-01 — Análisis y corrección integral de robustez  
**Referencia de partida:** `1775279`  
**Fecha:** 2026-12-28  
**Entorno:** macOS ARM64, Python 3.15.3, Node.js, PostgreSQL 18.7 temporal, clang++ C++20, Chrome del host  
**Estado:** ejecutado en local/virtual; **dictamen CC-ROB-01R CONDICIONADO; B-01 cerrado técnicamente (B-01-C); aceptación definitiva pendiente del propietario**

> Este informe no declara aptitud industrial, conformidad normativa, PL/SIL ni
> seguridad certificada. No sustituye las validaciones físicas, eléctricas,
> mecánicas, térmicas, CEM o normativas.

## 1. Resumen ejecutivo

| Indicador | Resultado |
|---|---|
| Unidades de validación identificadas y evaluadas | **45/45 unidades componente-a-componente** (16 núcleo C++20/firmware/SFC, 16 API/servicios/contratos/persistencia, 13 interfaz y navegador); revisión CC-ROB-01R añadió 6 defectos residuales R-01–R-06 y la cobertura se reclasifica como no exhaustiva campo a campo |
| Suites existentes sin regresión | C++ baseline 21/21 binarios (64 648 checks); API no PostgreSQL **194 passed, 2 skipped** con extensión reconstruida/verificada; PostgreSQL aislado **18 passed**; UI Vitest **127 passed**; `tsc -b` y `npm run build` superados; E2E Chrome focalizadas **10/10** |
| Pruebas nuevas CC-ROB-01 + revisión | API/servicios **12 pruebas** + `test_build_identity` 3 + Escenario B multieje; C++ **4 casos / 22 comprobaciones** + Reversal 12 checks en `test_integration_link`; UI Vitest **4 pruebas**; E2E navegador real **10/10** focalizadas |
| Defectos demostrados | **14** originales (D-01…D-14; D-01 reevaluada de alta a media-alta) + **6 residuales** (R-01…R-06) hallados en CC-ROB-01R |
| Defectos corregidos | **20/20** (14 originales + 6 residuales) + bloqueo B-01 cerrado (referencia de prueba y binario obsoleto) |
| Entradas inválidas aceptadas en casos evaluados | **0** |
| Rechazos injustificados de entradas válidas en casos evaluados | **0** (se verificó que signos negativos legítimos, casos válidos de los 8 tipos de aplicación, multieje, L2/L3, espacial, informes, exportación e históricos continúan admitidos) |
| Modificaciones parciales/corrupción por rechazo | **0** en los casos evaluados; los rechazos se producen antes de calcular/seleccionar/persistir/transicionar |
| Evidencias | `docs/05-validacion/CC-ROB-01-matriz-robustez.md`, `api/tests/test_robustness.py`, `tests/test_input_robustness.cpp`, `ui/src/__tests__/format.test.ts`, `ui/src/__tests__/App.test.tsx`, `ui/e2e/robustness.spec.ts` |

No queda ningún defecto conocido con causa demostrada y solución inequívoca
dentro del universo evaluado. Las limitaciones residuales se enumeran en §7.

## 2. Alcance ejecutado

Se cubrieron los dominios solicitados dentro de las capacidades locales y
virtuales existentes:

- **Núcleo C++20 y firmware lógico:** simulación, siete familias/16 variantes,
  potencia, emulación, periféricos, drivers/protocolos, escenarios, movimiento,
  control, protección, estados/comandos, configuración, diagnóstico, banco y
  firmware runtime, enlace multieje, comportamiento determinista y runtime SFC
  L2 nativo. Se re-ejecutaron los binarios existentes (64 648 comprobaciones
  baseline) y, tras los cambios de cabeceras, los binarios afectados más el
  nuevo de robustez (61 940 comprobaciones en la tanda focalizada, con solape
  de los existentes; 22 comprobaciones nuevas efectivas).
- **API, servicios, contratos y persistencia lógica:** autenticación/permisos,
  comandos, configuración, banco multifamilia, B42–B46, contrato espacial B39,
  portafolio B47 con sus ocho proyectos, informes B40, históricos/exportación CSV,
  importación/exportación de proyectos y persistencia PostgreSQL aislada
  (API, informes y B47). Se ejecutó toda la suite API no PostgreSQL y las
  suites PostgreSQL aisladas disponibles.
- **Interfaz React/TypeScript:** sistema de formato y dominio de gráficos,
  Centro de operación, tendencias, alarmas/eventos, configuración,
  administración, Ingeniería (dimensionamiento, aplicaciones, sintonización,
  puesta en marcha, secuencias), Estación gráfica 2D/2.5D/Comparativa,
  Portafolio, Reportes y Laboratorio multifamilia. Se ejecutó Vitest completo
  secuencial y una E2E focalizada en Chrome real con PostgreSQL temporal.

## 3. Método y criterios

1. **Inspección focalizada** de contratos, validadores y puntos de entrada; no
   se hicieron revisiones masivas indiscriminadas.
2. **Reproducción adversarial acotada** de entradas malformadas, no finitas,
   extremas, fuera de dominio y combinaciones incompatibles en API, servicios
   directos, núcleo C++ y UI.
3. **Clasificación física/matemática:** se distinguió entre valores
   físicamente imposibles (p. ej. inercia/masa negativas, radio cero,
   eficiencia fuera de `(0,1]`), valores fuera del dominio del modelo,
   condiciones operativas inadmisibles y condiciones anormales legítimas
   (inversión de giro, regeneración, referencias relativas, reposo).
   Se conservaron los signos negativos legítimos y los escenarios de falla del
   Laboratorio.
4. **Correctivo mínimo con fundamento documental:** sin modificar ecuaciones,
   modelos científicos, protecciones, arquitectura ni contratos aprobados.
   Se reutilizó `EngineeringError` y los códigos de contrato existentes.
5. **Defensa en capas:** API/Pydantic cuando corresponde, servicio, motores de
   cálculo, núcleo C++ y UI; la validación del cliente no es barrera única.
6. **Presupuesto operativo:** el único límite computacional añadido
   (`1 000 000` pasos/muestras por simulación en B44/B46) replica el límite ya
   aprobado de `1 000 000` pasos en simulación de aplicaciones (§9: presupuestos
   acotados) y previene agotamiento de recursos. La profundidad/nodos de
   expresión L3 (32/8192) replica los límites aprobados del runtime L2 C++.
   No se inventaron límites físicos, tolerancias ni constantes científicas.

## 4. Hallazgos y correctivos

Detalle completo en `CC-ROB-01-matriz-robustez.md` §3. Resumen:

- **D-01 (Alta, núcleo C++):** el controlador aceptaba referencia de posición
  `NaN`/`±∞` y cambiaba a modo posición; el perfil de posición aceptaba paso
  `+∞`. Corregido con guardia `std::isfinite` en `MotorController` y
  `PositionProfile`; verificado en C++.
- **D-02 (Media, motores decimales):** valores finitos no representables
  (`1e30`) producían `InvalidOperation` no capturada y HTTP 500 en B42–B46.
  Se centralizó en `api/decimal_guard.py` la verificación de representación
  decimal de 6 lugares y el formato seguro con `EngineeringError`.
- **D-03/D-04 (Media, dominios físicos B42/B43):** se rechazaron magnitudes
  imposibles (inercia/masa negativa, resistencia térmica negativa, radio cero,
  envolvente negativa, rango térmico invertido, ejes no positivos, relación
  cero) y bloques opcionales mal tipados; se mantuvo la admisión de signos
  legítimos de velocidad/par.
- **D-05/D-06/D-07 (Media, parseo y recursos B43–B46):** entradas `abc`, `NaN`,
  `Infinity`, `1e30`, fallas/ejes inválidos, tiempos no enteros, comandos o
  fallas no objeto, expectativas no decimales y horizontes sin cota producían
  500, aceptación indebida o riesgo de bucle/memoria. Se validó tipo, finitud,
  representabilidad, dominio y presupuesto, devolviendo 422 con código de
  contrato.
- **D-08 (Media, B45):** validación estructural laxa, temporizadores no
  finitos, expresiones profundas/sin cota y errores de evaluación producían
  500; tras un estado seguro el runtime L3 podía volver a `ejecutando`. Se
  validó estructura/tipos, se aplicaron los límites L2 (32/8192), los errores
  de evaluación llevan a `seguro/expression_error` y el estado seguro queda
  enclavado sin reinicio automático.
- **D-09 (Media, B39):** documentos/catálogos con listas u objetos mal tipados,
  transformaciones con texto, bundle con manifiesto JSON inválido o lista
  producían 500; se añadió validación estructural, tipado numérico estricto,
  lectura JSON/ZIP controlada y captura en `require_valid`.
- **D-10/D-11/D-12 (Media, B40/B17):** contrato de informes con secciones,
  período o alcance mal tipados producía 500; exportación histórica admitía
  fechas invertidas/malformadas y timezone inválida; parámetro de configuración
  desconocido producía 500. Corregidos con validación de tipos, conversión a
  `ReportValidationError`, reutilización de `_bounds` con orden, validación de
  `ZoneInfo`, límite de exportación 1..100000 y 422
  `CONFIG_PARAMETER_UNKNOWN`.
- **D-13 (Media, banco multifamilia):** referencias `NaN`/`∞` producían 500 en
  velocidad/par o se aceptaban silenciosamente en posición. Corregido en
  núcleo C++, servicio y ruta (422).
- **D-14 (Media/baja, interfaz):** campo de referencia vacío/inválido se
  convertía en cero y podía enviar orden de arranque; `niceDomain` y el mapeo
  de gráficos producían `NaN` con `±1e308`/subnormales; `timeLabel` mostraba
  fecha inválida; coordenadas vacías en Estación movían a cero; semillas,
  duraciones y temporizadores de Ingeniería se sustituían por 0/default;
  configuraciones con texto inválido se omitían. Se añadieron
  `parseFiniteInput`, `domainFraction`, `niceDomain` escalado, mensajes
  `role=alert`, bloqueo de acciones y validaciones de formulario. Verificado
  con Vitest y E2E en Chrome real.

## 5. Verificación ejecutada

| Verificación | Resultado |
|---|---|
| C++ baseline (21 binarios) | 21/21 conformes; `test_control` 87 casos/61 486 checks, `test_motors` 202, `test_power` 203, `test_protection` 23/359, `test_state` 12/133, `test_config` 17/178, `test_firmware` 13/484, `test_scenarios` 272, etc. |
| C++ post-cambio (cabeceras intervenidas) | `test_input_robustness` 3 casos/13 checks; `test_control` 87/61 486; `test_motion` 97; `test_family_runtime` 6/134; `test_integration_link` 9/114; `test_platform` 6/38; `test_robustness` 6/49; `test_sfc_runtime` OK |
| API/servicios no PostgreSQL | **194 passed, 2 skipped** con extensión reconstruida y verificada (incluye `test_robustness.py` 12, `test_build_identity.py` 3 y `test_engineering_multiaxis.py` 7) |
| PostgreSQL aislado | API 2; informes 8; B47 4; auditoría/atomicidad 2; ingeniería 1; espacial 1 = **18 passed** (las 2 pruebas omitidas ejecutadas) con extensión vigente |
| UI TypeScript/build | `npx tsc -b` sin errores; `npm run build` 82 módulos |
| UI Vitest | **127 passed** (25 archivos) en ejecución secuencial; pruebas nuevas de formato y controles |
| Navegador real | Chrome headless + PostgreSQL temporal aislado: **10/10 E2E** (`robustness` 2, `consolidation` 4, `family-flow` 1, `spatial-station` 1, `technician-config-audit` 1, `engineering-flow` 1 tras corregir la referencia obsoleta «Nuevo proyecto») |

Los rechazos nuevos devuelven códigos de contrato existentes (`SIZING_*`,
`APPLICATION_*`, `TUNING_*`, `SEQUENCE_*`, `COMMISSIONING_*`,
`SPATIAL_INVALID`, `REPORT_*`, `HISTORY_*`, `CONFIG_PARAMETER_UNKNOWN`,
`FAMILY_REFERENCE_INVALID`) y no exponen trazas, SQL, rutas ni credenciales.

## 6. Calidad y reutilización

- **Reutilizados:** `EngineeringError` y códigos de contrato de Fase IX;
  validadores y mensajes existentes de `spatial_contract`, `report_contract`,
  `history_contract`, `sequence_engine`, `commissioning_engine`,
  `sizing_engine`, `tuning_engine`, `application_engine`; `_bounds` de la API
  de históricos; `Banner`/mensajes y helpers de UI; `formatMeasurement` y
  estructura visual existente.
- **Nuevos:** `api/decimal_guard.py` (verificación de representación decimal y
  formato seguro compartido por cuatro motores; justificado por DRY y por
  convertir excepciones internas en errores de contrato consistentes);
  `api/tests/test_robustness.py`, `tests/test_input_robustness.cpp`,
  `ui/e2e/robustness.spec.ts`; `parseFiniteInput` y `domainFraction` en
  `ui/src/format.ts` reutilizadas por paneles, gráficos y Estación.
- **Duplicaciones identificadas:** los motores B42–B46 ya tenían funciones
  locales `_dec`/`_fmt` con comportamiento duplicado; se conservaron como
  adaptadores finos que delegan la verificación de representación en
  `decimal_guard`, evitando duplicar la regla. La validación UI + API es
  defensa en capas con mensajes contextualizados, no duplicación de reglas de
  negocio.
- **Refactorizaciones:** mínimas y focalizadas; no se cambiaron contratos,
  formatos, migraciones ni arquitectura. El estado seguro del runtime SFC L3 se
  hizo enclavado y consistente con el requisito B45.6.
- **Riesgos de mantenibilidad pendientes:** los motores tienen esquemas de
  parámetros propios que evolucionan por bloque; cualquier parámetro nuevo
  deberá declarar dominio positivo/no negativo y unidad en su contrato y en la
  matriz. Los presupuestos de pasos (1e6) y expresión (32/8192) están
  replicados en B44/B46/B45 y runtime C++: un cambio futuro debe actualizar
  ambos lados.

## 7. Limitaciones residuales y casos no ejecutados

- **Sin validación física, energización, HIL real, WCET, jitter, CEM ni
  térmica física; sin AWS.**
- **PostgreSQL:** se ejecutaron las suites aisladas de API, informes y B47
  (14 pruebas). No se re-ejecutaron `test_engineering_postgres.py`,
  `test_v_*_postgres.py` ni el resto de la suite PostgreSQL de ingeniería; los
  cambios de esta campaña no incluyen SQL ni migraciones.
- **Navegador real:** se ejecutó E2E focalizada 2/2 sobre los controles
  intervenidos; la suite E2E completa previa (14 archivos) no se re-ejecutó.
- **C++:** el baseline se ejecutó antes de los cambios de cabecera y los
  binarios afectados se reconstruyeron y re-ejecutaron después
  (`test_control`, `test_input_robustness`, `test_motion`, `test_family_runtime`,
  `test_integration_link`, `test_platform`, `test_robustness`,
  `test_sfc_runtime`). El resto de binarios no depende lógicamente del cambio.
- **Cobertura:** el 100 % corresponde al universo de 45 unidades
  componente-a-componente y casos definidos en la matriz; la revisión
  CC-ROB-01R demostró que ese universo no era exhaustivo campo a campo
  (R-01–R-06) y reclasifica la cobertura como componente-a-componente, no como
  garantía de ausencia de defectos ni certificación de seguridad industrial.
- **Obligaciones previas vigentes:** F-08 de auditoría VI (Secure Boot,
  cifrado de flash/NVS y validación física del firmware), validación dinámica,
  normativa con edición/texto accesible, pruebas de penetración autorizadas,
  gestión de secretos de producción y recuperación física/AWS siguen abiertas
  conforme a `docs/00-gobierno/fundamentos-calidad.md` §3.

## 8. Cierre

Los cambios se registran en el repositorio local y se publican en
`origin/main` conforme al procedimiento autorizado de CC-ROB-01. La aceptación
definitiva del programa corresponde exclusivamente a makeAutomatic.


## 9. Adenda CC-ROB-01R — revisión crítica

- **Dictamen:** ver `docs/05-validacion/CC-ROB-01R-dictamen-robustez.md`
  (**condicionado**). Seis defectos residuales (R-01–R-06) fueron demostrados,
  corregidos y probados; la cobertura original no se sostiene como inventario
  exhaustivo campo a campo y se documentan condiciones para la aceptación.
- **Correcciones residuales:** B42 `catalog_candidates` escalar y
  correlaciones/incertidumbres malformadas; B43 amortiguamiento de acoplamiento
  y `time_scale`; B46 `active` booleano; C++ `FamilyBench::set_speed_reference`
  sin cambio de modo ante valor no finito. Las pruebas nuevas pasan: API
  `test_robustness.py` 12/12 (incluye atomicidad de actualizaciones
  rechazadas), C++ `test_input_robustness` 4 casos/22 checks.
- **Extensión compilada:** la extensión pybind local `.so` estaba desactualizada
  respecto a las cabeceras intervenidas; se reconstruyó con `--force` y se
  verificó el rechazo de `NaN` en `family_set_position`/`family_set_speed` sin
  cambio de modo. Los artefactos binarios no se versionan; el despliegue debe
  recompilar la extensión.
- **Recuentos conciliados:** baseline C++ 64 648 checks (21 binarios); tanda
  posterior focalizada 61 940 checks (incluye binarios re-ejecutados y 22
  checks nuevos); no se suman como cobertura distinta. PostgreSQL aislado total
  18 passed; E2E Chrome 9/9 focalizadas; `engineering-flow.spec.ts` presenta
  fallo preexistente por expectativa obsoleta de UI (`Nuevo proyecto`).
- **Restricciones a ratificar:** cuota de 1 000 000 de muestras/pasos B44/B46,
  límites de representación decimal de 6 lugares/28 dígitos y restricciones de
  signo de campos B43 no usados por la ley (p. ej. `static_head_m`,
  `brake_torque_nm`, `friction_nm`) se consideran técnicamente motivadas pero
  deben ser confirmadas por el propietario como dominio contractual.


### Adenda CC-ROB-01R-B01-C — cierre de B-01

Tras reconstruir la extensión pybind local, el fallo de
`test_flexible_coupling_propagates_a_disturbance_between_axes` se aisló al
cambio `c8be57d` (mapeo DC físico `duty=(i_ref·R+Ke·ω)/Vbus`, máx. 0,55 N·m):
la prueba con 0,3 N·m durante el arranque era una referencia obsoleta frente a
B15 `Reversal` (|ref|>50 rpm, |ω|>1 rpm, 100 ms; RF-018/HZ-006;
`proteccion-B15.md`). Se corrigió el entorno (`setup.py` `depends` de
cabeceras + digest incrustado; `extension_build.py`; verificación en
`conftest.py`, `RuntimeService` y `scripts/controlcore.sh`; 3 pruebas de
identidad) y se separaron los escenarios: A 0,1 N·m propaga sin disparo
(relación 0,419 rad > 0,1; acoplado 188,41 < desacoplado 203,64 rpm, diferencia
15,24 > 1; dirección y modelo fundamentados en F02/A10, `ME-LYNCH-PARK`
§5.2/§8.9.1); B 0,3 N·m activa `faulted=true`/`axis_fault:0`, eje 0 invertido y
enclavado, eje 1 detenido, propagación interrumpida y sin recuperación
automática (C++ `latched_id=Reversal`, ventana 100 ms, `duty=0`, rearme sin
reset rechazado). `engineering-flow` era referencia obsoleta («Nuevo
proyecto») y pasa 1/1 en Chrome aislado. Evidencia vigente con extensión
reconstruida/verificada: API no PostgreSQL **194 passed, 2 skipped**; PostgreSQL
aislado **18 passed**; E2E focalizadas **10/10**; C++ `test_integration_link`
10/126 y `test_input_robustness` 4/22. R-01–R-06 preservados y validados.
Cobertura sigue siendo componente-a-componente (no exhaustiva campo a campo).
Dictamen **CONDICIONADO**; B-01 cerrado técnicamente.
