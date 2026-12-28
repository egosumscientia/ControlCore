# CC-ROB-01R — Dictamen de revisión técnica y cierre de robustez

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Programa:** CC-ROB-01R — Revisión técnica y cierre de robustez  
**Referencia revisada:** `abc9bde` + correctivo B-01-C  
**Fecha:** 2026-12-28  
**Autoridad de aceptación:** makeAutomatic — el agente no declara aceptación definitiva

## 1. Dictamen

**DICTAMEN: CONDICIONADO.**

Tras la revisión CC-ROB-01R y el correctivo autorizado B-01-C (opción A), **B-01
queda cerrado técnicamente**: se corrigió la reproducibilidad de la extensión
(dependencias de cabeceras, digest de fuentes, verificación en pruebas/
servicio/arranque), se actualizaron los escenarios multieje A (propagación
0,1 N·m) y B (protección Reversal 0,3 N·m) con fundamento aprobado, y la
prueba E2E `engineering-flow` se corrigió por referencia obsoleta de UI.
Evidencia vigente: suite API no PostgreSQL **194 passed, 2 skipped, 0 failed**
con extensión reconstruida y verificada; PostgreSQL aislado **18 passed**;
C++ focalizado (incluido `test_integration_link` 10/126 con Reversal y
`test_input_robustness` 4/22); E2E Chrome focalizadas **10/10**.
Los seis correctivos residuales R-01–R-06 se preservaron y validaron.

El dictamen sigue **condicionado** porque la aceptación definitiva requiere:

1. **Cobertura:** la matriz de 45 unidades es componente-a-componente, no un
   inventario exhaustivo campo a campo; el propietario debe ratificar el
   universo o autorizar su ampliación (campos opcionales/metadatos no
   delimitados).
2. **Restricciones:** confirmar como requisitos contractuales la cuota de
   1 000 000 de muestras/pasos B44/B46, el límite decimal de 6 lugares/28
   dígitos y los dominios de signo añadidos en B42/B43, incluidos campos no
   usados por la ley (`static_head_m`, `brake_torque_nm`, `friction_nm`, etc.).
3. **Severidad/procedimiento:** ratificar la reevaluación de D-01 (alta →
   media-alta) y D-14 (media/baja → media con implicancia operacional) y que la
   corrección directa sin detención obligatoria fue aceptable.
4. **Pruebas no re-ejecutadas:** decidir si la suite E2E completa y las suites
   PostgreSQL de Fundamento V (`test_v_*_postgres.py`) no re-ejecutadas son
   necesarias para el cierre.

No existe bloqueo de seguridad ni defecto grave pendiente con causa conocida en
el universo revisado. B-01 se documenta en
`docs/05-validacion/CC-ROB-01R-B01-diagnostico.md` y
`docs/05-validacion/CC-ROB-01R-B01-correctivo.md`.

## 2. Alcance y método de la revisión

Se contrastó `docs/05-validacion/CC-ROB-01-matriz-robustez.md` e informe con
código, contratos, pruebas y sistema en ejecución local/virtual:

- Inspección focalizada de los 14 correctivos y de las rutas/servicios/UI
  implicados, sin revisión masiva de logs ni exploraciones indiscriminadas.
- Sondas adversariales dirigidas a huecos detectados (tipos escalares,
  correlaciones/incertidumbres, `constraints`, `fault.active`, `time_scale` y
  referencias directas al núcleo C++).
- Ejecución de pruebas focalizadas nuevas y existentes, PostgreSQL temporal
  aislado y Chrome real con instancia aislada.
- Reconstrucción forzada de la extensión pybind local para verificar los
  cambios de cabeceras C++ (la extensión local estaba desactualizada; no es
  artefacto versionado y el despliegue debe recompilarla).

## 3. Exhaustividad de la cobertura

| Aspecto | Resultado de la revisión |
|---|---|
| 45 unidades originales | Cubren componentes y puntos de entrada principales, pero agrupan varios campos, operaciones y restricciones cruzadas en una fila |
| Campos no inventariados y defectos residuales | `inputs.catalog_candidates`, `correlations` e incertidumbres B42 (R-01/R-02); `constraints.coupling_damping_nms_rad` y `time_scale` B43 (R-03/R-06); `simulation.faults[].active` B46 (R-04); `FamilyBench::set_speed_reference` C++ (R-05) |
| Cobertura documental | Contratos de Fase IX, B39/B40/B47 y fundamentos consultados; no equivale a cobertura experimental |
| Inspección de código | Realizada de forma dirigida sobre validadores, rutas, servicios, cabeceras y UI intervenidas |
| Cobertura experimental efectiva | C++ baseline y focalizado, API no PostgreSQL y focalizada, PostgreSQL aislado, Vitest UI secuencial y E2E Chrome focalizadas; no cubre todas las combinaciones campo/estado |
| Declaraciones previas sin evidencia suficiente | «45/45 = 100 %» como garantía exhaustiva; «cero defectos conocidos» en `abc9bde` (refutado por R-01–R-06); «límites 32/8192 alineados con L2» (L3 aplica 8192 nodos por expresión, no totales del plan); recuento C++ «64 633» incorrecto y solapado |
| Campos y áreas aún no delimitados | Metadatos/opcionales no usados por leyes (`taper`, `duty_cycle`, `interface`, `steps/setup` de casos B46), dominios de signo de campos declarados, combinaciones entre todos los parámetros y estados; validación física/AWS/HIL fuera de alcance |

Conclusión: la cobertura verificada es **componente-a-componente** y debe
mantenerse esa calificación; no se sostiene una afirmación de cobertura
exhaustiva campo a campo con la evidencia actual.

## 4. Revisión de los 14 correctivos y severidad

| ID | Causa/fundamento y solución | Evaluación de suficiencia y efectos | Severidad / detención obligatoria |
|---|---|---|---|
| D-01 | Referencia de posición no finita y paso `+∞`: guardia `isfinite` en controlador/perfil | Reproducción y pruebas C++; el perfil ya rechazaba `NaN` al aplicarlo y el controlador neutraliza salida no finita, por lo que no se demostró movimiento inseguro; la entrada no finita podía lanzar excepción en actualización y cambiar modo. Se corrigió sin detener el programa original: **desviación procedimental a ratificar** | Reevaluada de **alta a media-alta** (integridad de entrada/modo; fail-closed); no se demostró movimiento ni elusión de protección; no se considera defecto grave pendiente tras el correctivo, pero el propietario debe valorar si correspondía detención obligatoria en CC-ROB-01 |
| D-02 | Desbordamiento decimal `1e30` → 500: `decimal_guard` compartido | Correctivo mínimo; rechaza explícitamente valores no representables; no cambia redondeo de 6 lugares ni ecuaciones. Limitación: valores < 5e-7 siguen redondeando a cero conforme presentación existente; no se define cota física | Media; sin detención |
| D-03 | B42 inercia/resistencia negativas y bloques mal tipados | Pruebas nuevas; entrada faltante protegida con `_nested`; no restringe signos legítimos de velocidad/par | Media; sin detención |
| D-04 | B43 dominios imposibles (masa/envolvente/radios/rango térmico/ejes/relación) | Correctivo mínimo; requiere ratificación de dominios de signo de campos no usados por la ley (`static_head_m`, `brake_torque_nm`, `friction_nm`, etc.) por posible restricción no explícita en contrato | Media; sin detención |
| D-05 | B43 parseos `abc`/`NaN`/`∞`/`1e30` y fallas/ejes inválidos → 500 | Correctivo suficiente; conserva casos válidos de 8 tipos y multieje | Media; sin detención |
| D-06 | B44 amplitud/planta/período no finitos y horizonte sin cota | Presupuesto 1e6 justificado técnicamente (evita bloqueo/agotamiento) y alineado con `steps ≤ 1e6` de la API de simulación; debe confirmarse como restricción contractual | Media; sin detención |
| D-07 | B46 `int()` sin captura, tiempos no positivos en núcleo, fallas/comandos/expectativas mal tipados | Correctivo suficiente; presupuesto 1e6 de muestras requiere ratificación contractual | Media; sin detención |
| D-08 | B45 estructuras/expresiones/temporizadores y estado seguro no enclavado | L3 y L2 ambos enclavan `seguro` (L2 retorna si no está `Running`, L3 conserva `safe_reason`); recuperación por `stop`/`abort`/nueva ejecución. L3 aplica profundidad 32 y 8192 nodos por expresión; L2 añade capacidad fija (1024 etapas, 4096 transiciones/acciones, 256 variables/salidas, 8192 nodos totales, 64 transiciones/scan) y rechaza planes mayores al cargar (fail-closed). Diferencia documentada, no transición insegura | Media; sin detención; corregida la sobreafirmación de límites «alineados» |
| D-09 | B39 estructuras/catálogo/transformaciones/bundle malformados → 500 | Correctivo suficiente; tipo numérico estricto en coordenadas; pruebas de validez base y 422 | Media; sin detención |
| D-10 | B40 informe malformado → 500 | Correctivo suficiente; convierte errores de período a `ReportValidationError`; pruebas de contrato | Media; sin detención |
| D-11 | B40 exportación sin validar fechas/orden/timezone/límite | Correctivo suficiente; reutiliza `_bounds`, valida `ZoneInfo`, límite 1..100000 | Media; sin detención |
| D-12 | B17 parámetro desconocido → 500 | Correctivo suficiente; 422 `CONFIG_PARAMETER_UNKNOWN` en validar/aplicar | Media; sin detención |
| D-13 | Referencias familia `NaN`/`∞` → 500 o aceptación en posición | Correctivo original quedó incompleto en C++: `FamilyBench::set_speed_reference` cambiaba modo antes de lanzar error. **Residual R-05 corregido** con guardia previa y prueba `FamilyRuntime`; extensión reconstruida y verificada | Media; sin detención |
| D-14 | UI: referencia vacía/inválida → 0 y posible orden `start` con referencia 0; gráficos `NaN` extremos; tiempo inválido; coordenadas vacías; defaults silenciosos en Ingeniería | Correctivo suficiente en UI y probado con Vitest + Chrome real; oráculo de seguridad operacional: se bloquea la orden y se muestra mensaje; no se demostró movimiento inseguro, pero la emisión de orden de arranque con referencia 0 era operacionalmente sensible | Reevaluada a **media con implicancia operacional**; se recomienda ratificación del propietario sobre si debió activar detención obligatoria |

## 5. Defectos residuales demostrados y corregidos en CC-ROB-01R

| ID | Severidad | Evidencia antes | Correctivo y prueba |
|---|---|---|---|
| R-01 | Media | B42 `catalog_candidates=5` → 500 | Validación lista de textos; 422 `SIZING_SCHEMA_INVALID` (`test_robustness.py`) |
| R-02 | Media | B42 `correlations` con coeficiente 2 o estructura inválida e incertidumbres malformadas aceptadas en alta/vista previa | `validate_sizing` valida correlaciones e incertidumbres; 422 `SIZING_UNCERTAINTY_INVALID` |
| R-03 | Media | B43 `constraints.coupling_damping_nms_rad="abc"` se persiste (201) y simulación multieje posterior → 500; parámetro opcional homónimo no objeto se ignoraba | Validación en `validate_application` (constraint y parámetro opcional) y parseo defensivo en `simulate_multiaxis_core`; 422 |
| R-04 | Media | B46 `faults[].active="false"` (texto) aceptado; `bool("false")` inyectaba falla | Validación booleana en primer orden y núcleo; 422 |
| R-05 | Media | C++ `FamilyBench::set_speed_reference(NaN/∞)` cambiaba a modo Speed antes de lanzar error; extensión local desactualizada | Guardia antes de `set_mode`; prueba `test_input_robustness` 4 casos/22 checks; extensión reconstruida `--force` y sonda directa sin cambio de modo |
| R-06 | Baja | B43 `time_scale=123` aceptado pese a contrato de cadena decimal | Validación tipo decimal positivo; 422 |

Además se añadió prueba de atomicidad lógica de rechazo (`PUT` inválido en
aplicación/espacial no altera revisión ni contenido) y se verificaron las
pruebas PostgreSQL de auditoría y atomicidad.

## 6. Pruebas omitidas y suficiencia experimental complementaria

- **2 pruebas API omitidas:** `test_audit_corrections.py` líneas 30 y 54,
  omitidas por no configurarse `CONTROLCORE_PG_URI` (marcadas PostgreSQL):
  cadena de auditoría concurrente y rollback atómico de restauración. Son
  relevantes para integridad/atomicidad y **debían ejecutarse**; ejecutadas
  ahora en PostgreSQL 18.7 temporal aislado: `test_audit_corrections.py` 3
  passed (incluye la no-PostgreSQL ya cubierta), `test_engineering_postgres.py`
  1 passed, `test_spatial_postgres.py` 1 passed. Total PostgreSQL aislado
  acumulado: **18 pruebas** (API 2, informes 8, B47 4, auditoría 2, ingeniería
  1, espacial 1).
- **Persistencia/atomicidad ante rechazo:** prueba nueva API de rechazo sin
  mutación de revisión/contenido; pruebas PostgreSQL de restauración atómica y
  cadena de auditoría concurrente pasan. No se modificaron SQL ni migraciones.
- **E2E de vistas intervenidas:** Chrome real con instancia aislada y
  PostgreSQL temporal: `robustness` 2/2, `consolidation` 4/4, `family-flow`
  1/1, `spatial-station` 1/1, `technician-config-audit` 1/1 en instancia
  limpia (9/9). `engineering-flow.spec.ts` falla por expectativa obsoleta de la
  UI (el panel exige pulsar «Nuevo proyecto»), no por los correctivos de
  robustez; se registra como pendiente de prueba/UI.
- **Recuento C++ conciliado:** baseline 21 binarios = 64 648 checks
  (pre-correctivos). Tanda posterior focalizada = 61 940 checks (incluye
  `test_control` 61 486 y los re-ejecutados; solapa el baseline). Prueba nueva
  `test_input_robustness`: 4 casos/22 checks (cobertura nueva efectiva: 22;
  no se suman 64 648 + 61 940). `test_sfc_runtime` pasó. `test_control` no se
  reconstruyó tras el último cambio menor de `family_bench.hpp`; los binarios
  que ejercitan `FamilyBench` sí (`test_family_runtime`, `test_platform`,
  `test_integration_link`, `test_robustness`, `test_input_robustness`).
- **API:** suite no PostgreSQL completa en `abc9bde`: 189 passed, 2 skipped;
  tras R-01–R-06, suites focalizadas afectadas 99 passed y
  `test_robustness.py` 12 passed.

### 6.1 Bloqueo B-01 — cerrado por opción A (CC-ROB-01R-B01-C)

- **Diagnóstico:** el binario local del 2026-12-06 estaba desactualizado frente
  a C++ del 2026-12-07/10/11; el commit `c8be57d` corrigió el mapeo DC de
  `duty=demand` (hasta 20 A, 2×Imax) a `duty=(i_ref·R+Ke·ω)/Vbus` (máx
  0,55 N·m). La perturbación de 0,3 N·m durante el arranque produce inversión y
  dispara B15 `Reversal` (|ref|>50 rpm, |ω|>1 rpm, 100 ms) a ~199 ms; la
  expectativa antigua de propagación sin disparo era una referencia de prueba
  obsoleta, no un defecto del modelo/protección.
- **Correctivo B-01-C (autorizado, opción A):** `setup.py` declara cabeceras
  en `depends` e incrusta digest; `api/extension_build.py` verifica el digest;
  `conftest.py`, `RuntimeService` y `scripts/controlcore.sh` rechazan
  extensiones obsoletas; `test_build_identity.py` 3/3. Escenario A 0,1 N·m
  sin disparo, relación >0,1 rad, acoplado < desacoplado con diferencia
  >1 rpm; Escenario B 0,3 N·m con `faulted=true`, `axis_fault:0`, inversión,
  propagación interrumpida y sin recuperación automática; prueba C++ verifica
  `latched_id=Reversal`, ventana temporal 100 ms, `duty=0` y rechazo de
  rearme sin reset. `engineering-flow` corregido por UI obsoleta («Nuevo
  proyecto») y 1/1 en Chrome aislado.
- **Evidencia vigente:** API no PostgreSQL 194 passed/2 skipped; PostgreSQL
  aislado 18 passed; E2E focalizadas 10/10; C++ focalizados incluidos
  `test_integration_link` 10/126 y `test_input_robustness` 4/22. La evidencia
  API anterior a la reconstrucción de la extensión queda invalidada y
  reconciliada por estas ejecuciones.

## 7. Presupuestos, límites y representación decimal

| Restricción | Revisión |
|---|---|
| B44/B46: 1 000 000 pasos/muestras | Evita bucles/consumo no acotado; coherente con `steps ≤ 1 000 000` ya presente en `EngineeringApplicationSimulateRequest`/`CoreSimulateRequest`. No está redactado como requisito en el contrato B44/B46: **confirmar como restricción contractual** |
| B45: profundidad 32 y 8192 nodos | Profundidad coincide con `kMaxExpressionDepth` L2; 8192 es cota **por expresión** en L3 frente a 8192 nodos totales del plan L2. No provoca transición insegura; L2 rechaza exceso al cargar. Corregida la afirmación de alineación total |
| Decimal 6 lugares / contexto 28 dígitos | Impide `InvalidOperation` y 500; no es cota física. Valores > ~1e21 se rechazan explícitamente; valores < 5e-7 se redondean a cero según presentación existente. Confirmar como convención contractual y documentar el subdesbordamiento de presentación |
| Dominios de signo B42/B43 | Motivados físicamente en su mayoría; algunos campos no usados por las leyes (`static_head_m`, `brake_torque_nm`, `stroke_m`, `dwell_s`, `precision_m`, etc.) podrían admitir valores hoy rechazados según su semántica de dominio. **Requiere confirmación del propietario**; no se relajaron sin fundamento documental |

## 8. Criterios de cierre

| Criterio | Determinación |
|---|---|
| Cobertura 100 % del universo aplicable | **No sostenible como cobertura exhaustiva campo a campo**: 45 unidades + R-01–R-06 + B-01-C verificadas; queda inventario agrupado y campos opcionales sin delimitar → condición |
| Cero defectos conocidos pendientes | **Sí sobre el universo revisado tras R-01–R-06 y B-01-C**: sin defecto pendiente con causa demostrada; extensión reconstruida/verificada y evidencia API re-ejecutada |
| Cero entradas inválidas aceptadas | **Sí en los casos evaluados** tras R-01–R-06; no exhaustivo sobre metadatos no delimitados |
| Cero rechazos injustificados | **Sí en casos válidos probados**; dominios de signo de campos B43 no usados requieren confirmación del propietario |
| Cero alteraciones indebidas del estado/datos | **Sí en casos probados**; el artefacto local desactualizado se reconstruyó, pero la discrepancia B-01 mantiene bloqueada la aceptación |
| Trazabilidad completa | Mejorada en matriz/informe/dictamen; B-01 cerrado y documentado; sigue siendo componente-a-componente y requiere ratificación de condiciones |

## 9. Conclusión

La revisión crítica emite **dictamen CONDICIONADO**. B-01 quedó cerrado
técnicamente con la opción A autorizada: reproducibilidad de la extensión
corregida y verificada, escenarios A/B multiaje actualizados con fundamento y
pruebas, E2E obsoleta corregida, R-01–R-06 preservados y validados, y evidencia
API/PostgreSQL/C++/E2E re-ejecutada con extensión vigente. La aceptación
definitiva queda supeditada a las condiciones de §1 (ratificación del universo
de cobertura, restricciones operativas/decimales, severidad/procedimiento y
pruebas no re-ejecutadas) y corresponde exclusivamente a makeAutomatic.
