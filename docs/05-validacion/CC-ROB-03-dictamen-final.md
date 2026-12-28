# CC-ROB-03 — Dictamen final y cierre técnico de robustez

> **Vigencia CC-ROB-04 (2026-12-28):** este dictamen histórico CONDICIONADO queda superado por el cierre técnico documentado en `CC-ROB-04-cierre-definitivo.md`, tras formalizar los límites/dominios, corregir F-09/F-10 y cerrar D-01/D-14. Se conserva como registro histórico.

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Programa:** CC-ROB-03 — Validación final y cierre técnico de robustez
**Referencia inicial:** `2cc3fa4`
**Fecha:** 2026-12-28
**Dictamen:** **CONDICIONADO**
**Autoridad de aceptación:** makeAutomatic — el agente no declara aceptación definitiva

## 1. Dictamen

**DICTAMEN TÉCNICO: CONDICIONADO.** El universo inventariado quedó reconciliado
y trazado individualmente (**1585/1585 entradas únicas**), las condiciones
técnicas de CC-ROB-02 se resolvieron documental y experimentalmente, y no hay
defecto grave, bloqueo técnico ni pérdida científicamente relevante demostrada
en cálculos, decisiones, protecciones o parámetros persistidos. Se mantiene
**CONDICIONADO** porque las ratificaciones contractuales/procedimentales
expresas corresponden al propietario y no se asumen: presupuesto B44/B46,
convención decimal/de presentación y digest, dominios de signo B42/B43,
severidad/procedimiento D-01/D-14 y decisión sobre la resolución de salida a
6 decimales. La aceptación definitiva es exclusiva de makeAutomatic.

Evidencia principal:
`docs/05-validacion/CC-ROB-02-inventario-entradas.md`,
`docs/05-validacion/CC-ROB-02-matriz-validacion.md` y
`docs/05-validacion/CC-ROB-03-dictamen-final.md`.

## 2. Inventario reconciliado y trazabilidad

El inventario previo de CC-ROB-02 (1146) se auditó y corrigió:

- **Unicidad/exhaustividad:** **1585/1585** identificadores únicos; cada fila
  tiene un campo/operación atómico, no quedan filas compuestas de contrato ni
  etiquetas UI de región.
- **Conciliación exacta (1146 → 1585, +439):** expansión de 84 filas compuestas
  de contrato a campos atómicos (**+285**), corrección de modelos Pydantic a
  **58 modelos/138 campos** con herencia real (`ReportExportRequest`,
  `SpatialReportExportRequest`, **+8**) y sustitución de la extracción UI por
  **390 controles** de entrada/acción por vista/panel (**+146**).
- **Clasificación por capas:** UI 390; rutas API 156; campos Pydantic 138;
  ENV 12; B41 53; B42 66; B43 113; B44 58; B45 57; B46 49; B39 122; B40 86;
  B47 15; CFG 35; FAM 16; NAT 8; DB 211 columnas/22 tablas.
- **Trazabilidad individual:** el anexo §6 de la matriz contiene una fila por
  cada ID con restricción/dominio, mecanismo, evidencia y tipo de cobertura
  (D documental, I inspección, E experimental). Las evidencias compartidas se
  justifican por mecanismos uniformes: Pydantic para todos los campos de
  modelo, middleware/rol y handlers para rutas, `validate_*` para contratos,
  catálogo C++ para familias, restricciones SQL/migraciones para PostgreSQL.
  **100 %** significa cobertura del universo inventariado, no garantía
  absoluta ni validación física.

## 3. Condiciones CC-ROB-01R/02 resueltas

### A. Presupuesto computacional B44/B46

- Mecanismo único y compartido: `_check_simulation_budget(duration, dt)` en
  `api/tuning_engine.py` (usado por `tune` y `validate_tuning`) y
  `_check_sample_budget(duration_ms, sample_period_ms)` en
  `api/commissioning_engine.py` (usado por `validate_protocol`).
- Pruebas de admisión **sin ejecutar un millón de iteraciones**:
  `test_robustness_final.py::test_tuning_budget_admission_lower_equal_upper_without_simulation`
  y `test_commissioning_sample_budget_admission_lower_equal_upper_without_execution`:
  **999 999 aceptado; 1 000 000 aceptado; 1 000 001 rechazado** con
  `TUNING_VALUE_INVALID` / `COMMISSIONING_CASE_INVALID`.
- Evaluación de coste: el bucle es lineal en pasos/muestras. B44 mantiene una
  lista de `steps` floats (≈8 MB de punteros + objetos float Python; decenas
  de MB para 1e6) sin persistirla; B46 construye `times` y `trace` de hasta
  1e6 entradas (contenedores ≈40 MB, más strings/dicts y JSON de evidencia del
  orden de cientos de MB) y también es lineal; no hay acumulación entre
  simulaciones, pero el peor caso B46 puede consumir memoria/tiempo relevante.
- **Propuesta contractual (sujeta a ratificación expresa):** «B44/B46 admiten
  como máximo 1 000 000 de pasos/muestras por simulación (`duration/dt` o
  `samples`); un valor superior se rechaza con error de contrato. Es un límite
  operativo, no físico, y no autoriza operación industrial en tiempo real.»

### B. Representación decimal y precisión

| Capa | Aplicación | Verificación |
|---|---|---|
| Cálculo interno | `Decimal` contexto 28 dígitos; `float`/`Decimal` en simulación; C++ `double` | No se cuantiza a 6 durante cálculos/decisiones; `_calculate` conserva `torque_total` Decimal no nulo aunque la salida se presente `0` (`test_decimal_layers_inputs_internal_and_presentation`) |
| Persistencia | Documentos B41–B46 (`deepcopy` de entradas), históricos `value`/`value_numeric NUMERIC`, informes | Entradas declaradas conservan la cadena exacta (p. ej. `0.0000004`); no se redondea al persistir; PG 42/42 |
| Intercambio | Cadenas decimales de entrada/salida; `ensure_representable` | Se rechazan valores no representables (>~1e21) con error de contrato; no se cuantiza la entrada |
| Presentación/evidencia | `_fmt`/`_text`/`format_decimal` B42–B46; trazas/evidencia y `trace_sha256` | Resultados/trazas a 6 lugares; `<5e-7` se presenta como `0`; digest B44/B46 sobre traza formateada a 6 lugares (`test_decimal_six_places...`, `test_decimal_layers...`) |

No se demuestra alteración de cálculos, decisiones, protecciones ni parámetros
persistidos por el redondeo de presentación. **Limitación contractual:** la
salida/intercambio y los digest sobre traza formateada pierden resolución por
debajo de 5e-7 y no ofrecen precisión por escala física; si el propietario
requiere magnitudes de escalas muy diferentes con más resolución de
intercambio, debe autorizarse un cambio de formato/contrato (no se impuso una
precisión uniforme nueva ni se modificó el formato existente).

### C. Dominios físicos B42/B43

| Campo | Decisión vigente | Fundamento de dominio/unidad | Prueba |
|---|---|---|---|
| `static_head_m` | ≥0 (cero admitido) | Altura estática como magnitud geométrica en m; el contrato no define diferencia firmada de niveles; no se relaja sin fuente/contrato que fije convención | `test_sign_domains_b42_b43_fields` |
| `brake_torque_nm` | ≥0 (cero admitido) | Par de freno como magnitud de frenado en N·m; signo no definido por contrato | misma |
| `stroke_m` | ≥0 (cero admitido) | Carrera como longitud de desplazamiento en m | misma |
| `dwell_s` | ≥0 (cero admitido) | Permanencia temporal en s | misma |
| `precision_m` | >0 | Precisión como tolerancia métrica positiva; cero/negativo no representa precisión | misma |
| `friction_nm` | ≥0 (cero admitido) | Fricción como par resistente no negativo en `T = J·α + T_f` (F01/F02 IV-A) | misma; F01 IV-A |
| `taper` | finito con signo (negativo, cero, positivo) | Conicidad adimensional; el contrato no fija orientación/signo; cero es cilíndrico | misma |

No se inventaron restricciones ni se relajaron las existentes sin fundamento.
La decisión de mantener magnitudes no negativas (y `taper` firmado) se presenta
para ratificación contractual del propietario; cualquier cambio (p. ej.,
altura estática firmada) requiere autorización expresa.

### D. Severidad y procedimiento D-01/D-14

| ID | Riesgo potencial | Consecuencia demostrada | Protección/actuación | Recomendación |
|---|---|---|---|---|
| D-01 | Alto si una referencia no finita alcanzara el lazo de posición | Excepción/cambio de modo ante `NaN`/`Inf` y paso `+Inf`; no se demostró movimiento inseguro | Guardias `isfinite` fail-closed en controlador/perfil; pruebas C++ (`test_input_robustness` 4/22) | Ratificar severidad **media-alta**; el correctivo fail-closed es suficiente; la corrección sin detención obligatoria en CC-ROB-01 fue desviación procedimental a ratificar |
| D-14 | Medio operacional si la UI emitiera orden con referencia 0 | Coerción de vacío/inválido a 0 y posibilidad de `start(0)`; no se demostró movimiento inseguro | Bloqueo de botón/orden con `role=alert`, validación API; Vitest/Chrome (`robustness` 2/2) | Ratificar severidad **media con implicancia operacional**; mantener bloqueo fail-closed y documentar el procedimiento de detención aplicable a futuras UI |

No se declara unilateralmente aceptable la desviación procedimental; no hay
defecto grave abierto tras los correctivos.

### E. Conciliación de las 30 pruebas omitidas

Se identificaron individualmente las **30 pruebas omitidas** de la campaña no
PostgreSQL (archivo:línea y nombre en §5.E/§2.1 de la matriz): 2 de auditoría,
1 de persistencia B47, 1 de portafolio, 1 espacial, 2 API PostgreSQL, 10 V-A,
6 V-B, 4 V-C y 3 V-C1. **Todas se ejecutaron en PostgreSQL aislado y pasaron:
30/30**; el total PostgreSQL de **42** incluye esas 30 más 12 pruebas PG ya no
omitidas en la campaña no PostgreSQL (ingeniería 1, informes 8, auditoría no PG
1, B47 persistencia no PG 2). No hay suma de pruebas solapadas: 30 omitidas
recuperadas + 12 adicionales = 42.

### F. Suite E2E completa

Única ejecución completa autorizada sobre instancia aislada (Chrome real,
PostgreSQL temporal): **22 passed, 2 failed de 24 pruebas (15 specs)**. Los
fallos fueron defectos del arnés de prueba, no del producto:
`panels.spec.ts:4` por colisión de subcadena del selector `Propiedades` con
`Plegar propiedades` (corregido con `exact: true`) y
`technician-config-audit.spec.ts:4` por estado ENABLED remanente de
`family-flow` en la misma instancia (el backend rechazó correctamente con
`state does not allow change`; se añadió `ensureReady` al setup sin cambiar
expectativas ni tolerancias). Revalidación focalizada posterior:
**3/3 passed** (`panels` 2/2, `technician-config-audit` 1/1). No se relanzó la
suite completa para respetar la autorización de ejecución única.

## 4. Evidencia de verificación

| Evidencia | Resultado |
|---|---|
| API no PostgreSQL (base CC-ROB-02) | **236 passed, 30 skipped, 0 failed** |
| Regresión focalizada tras helpers de admisión | **92 passed** (`tuning`, `commissioning`, `robustness`, `robustness_inventory`, `robustness_final`) |
| Pruebas nuevas finales | **10 passed** (`test_robustness_final.py`) |
| PostgreSQL aislado por suite | **42 passed, 0 failed** (30/30 omitidas recuperadas + 12 adicionales) |
| C++ focalizado vigente | `test_input_robustness` **4/22**; `test_integration_link` **10/126**; baseline previo 64 648 no re-ejecutado |
| Identidad pybind/binarios | `verify_extension()` conforme (digest `3a0c769f…`); binarios posteriores a cabeceras; sin cambios C++ en este incremento |
| UI Vitest | **127 passed** (sin cambios UI) |
| E2E completa + focalizada | **22/24** inicial; defectos de arnés corregidos; focalizada **3/3 passed** |

No se ejecutaron pruebas físicas, HIL, energización real ni AWS. No se
alteraron ecuaciones, modelos científicos, umbrales B15, arquitectura,
contratos aprobados ni fuentes científicas.

## 5. Criterios de cierre

| Criterio | Estado |
|---|---|
| 100 % universo inventariado con trazabilidad verificable | **Sí para 1585/1585 entradas únicas** con anexo individual; no garantía absoluta |
| 100 % restricciones aplicables verificadas | **Verificadas por mecanismo/evidencia D/I/E**; interpretaciones contractuales pendientes de ratificación del propietario → condición |
| Cero defectos conocidos pendientes | **Sí en el universo evaluado** tras CC-ROB-02 F-01–F-08 y corrección de arnés E2E; sin defecto grave abierto |
| Cero entradas inválidas aceptadas / rechazos injustificados / alteraciones indebidas | **Sí en los casos evaluados**; no combinaciones exhaustivas ni hardware |
| Cero omisiones relevantes sin justificación | **Sí**: 30 omitidas recuperadas 30/30; E2E completa ejecutada; física/AWS/HIL fuera de alcance declarado |
| Cero bloqueos técnicos pendientes | **Sí**; restan ratificaciones contractuales/procedimentales del propietario |
| Condiciones contractuales con autorización expresa del propietario | **Pendiente** — no se asumen; mantiene dictamen CONDICIONADO |

## 6. Limitaciones y riesgos residuales

- La cobertura **100 %** es del universo inventariado y de los mecanismos de
  validación; no demuestra ausencia absoluta de defectos ni aptitud industrial.
- No se probaron combinaciones exhaustivas de todos los campos entre sí ni
  hardware real/HIL/AWS.
- La salida/intercambio y el digest de traza B44/B46 usan 6 decimales; valores
  <5e-7 se presentan como `0` (sin afectar decisiones internas). Si se requiere
  resolución superior por magnitud, requiere cambio contractual autorizado.
- B46 en el borde de 1e6 muestras puede consumir cientos de MB por traza/JSON;
  el límite es operativo y debe desplegarse con presupuesto de memoria acorde.
- La suite E2E completa no se relanzó tras corregir los dos defectos de arnés
  (solo revalidación focalizada 3/3), por la restricción de ejecución única.
- El inventario/matriz están acoplados a `2cc3fa4` + CC-ROB-03; cambios futuros
  de contratos/UI/C++ requieren actualización regenerada.

## 7. Calidad y reutilización

- **Reutilizados:** `decimal_guard`, validadores `validate_*`, `EngineeringError`,
  `FamilyRuntime`/catálogo C++, `extension_build.verify_extension`, fixtures y
  suites existentes; sin motores, clases ni dependencias nuevas. La admisión de
  presupuesto se extrajo a helpers compartidos para eliminar duplicación de la
  condición entre `tune`/`validate_tuning` y centralizar `validate_protocol`.
- **Nuevos/modificados:** `test_robustness_final.py` (10 pruebas); helpers de
  presupuesto en `tuning_engine.py`/`commissioning_engine.py`; correcciones
  mínimas de dos locators/setup E2E; inventario/matriz actualizados y este
  dictamen. Sin refactorizaciones generales ni cambios de formato/protección.
- **Duplicaciones:** revisadas; no se crearon funciones equivalentes ni
  abstracciones innecesarias. La documentación de inventario se reconcilió sin
  doble conteo.

## 8. Conclusión

CC-ROB-03 cierra técnicamente el programa dentro del alcance virtual: **1585
entradas únicas trazadas**, 30 pruebas omitidas recuperadas, presupuestos y
precisiones caracterizados, dominios de signo resueltos y documentados,
severidades D-01/D-14 evaluadas, suite E2E completa ejecutada y defectos de
arnés corregidos. El dictamen final es **CONDICIONADO** por las ratificaciones
expresas del propietario sobre las decisiones contractuales/procedimentales
anteriores; no existe bloqueo técnico pendiente. La aceptación definitiva y
cualquier cambio de contrato, modelo o protección corresponde exclusivamente a
makeAutomatic.
