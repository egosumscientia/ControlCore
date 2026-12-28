# CC-ROB-04 — Cierre definitivo de robustez del software

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Programa:** CC-ROB-04 — Cierre definitivo de robustez del software  
**Referencia inicial:** `3500789`  
**Fecha:** 2026-12-28  
**Dictamen:** **FAVORABLE DE CIERRE TÉCNICO DEL SOFTWARE**  
**Alcance:** virtual/local; aceptación definitiva exclusiva de makeAutomatic

## 1. Dictamen

**FAVORABLE DE CIERRE TÉCNICO DEL SOFTWARE** dentro del alcance virtual
verificable, con las limitaciones externas expresamente declaradas en §7. Se
reutilizaron íntegramente las evidencias de CC-ROB-01, CC-ROB-01R, B-01-C,
CC-ROB-02 y CC-ROB-03. Se resolvieron las condiciones pendientes, se
corrigieron dos defectos menores demostrados (F-09 y F-10) y no queda defecto
conocido pendiente resoluble mediante software en el universo inventariado.

Documentos de evidencia consolidados:
`CC-ROB-02-inventario-entradas.md` (1585 entradas individuales),
`CC-ROB-02-matriz-validacion.md` (matriz + anexo individual D/I/E),
`CC-ROB-03-dictamen-final.md` (histórico) y
`docs/06-decisiones/decision-ROB-04-001-cierre-robustez-software.md`.

## 2. Resolución definitiva de condiciones

### 2.1 Presupuesto computacional B44/B46

- **Formalizado** como restricción computacional en DEC-ROB-04-001 y en el
  contrato de Fase IX (§5.4 y §7.2).
- B44: `duration/dt ≤ 1 000 000`; B46: `samples = ceil(duration_ms/period_ms)+1
  ≤ 1 000 000`. Exceso → rechazo explícito (`TUNING_VALUE_INVALID` /
  `COMMISSIONING_CASE_INVALID`), sin truncamiento silencioso; la UI muestra el
  rechazo en `Banner` crítico con el mensaje del contrato.
- **Admisión probada en los tres bordes sin ejecutar 1e6 iteraciones**:
  999 999 aceptado, 1 000 000 aceptado, 1 000 001 rechazado
  (`test_robustness_final.py::test_tuning_budget_admission_lower_equal_upper_without_simulation`,
  `test_robustness_final.py::test_commissioning_sample_budget_admission_lower_equal_upper_without_execution`).
- **Suficiencia técnica:** coste lineal en pasos/muestras; B44 mantiene traza de
  floats no persistida (decenas de MB para 1e6); B46 construye times/trace y
  evidencia (cientos de MB en el peor caso, cobertura funcional de 100 casos en
  0,19 s y casos de hasta 4000 ms); no hay acumulación entre simulaciones. El
  límite cubre con holgura los casos funcionales aprobados y queda acotado como
  restricción operativa, no física.

### 2.2 Precisión numérica

| Capa | Comportamiento definitivo | Evidencia |
|---|---|---|
| Cálculo interno | `Decimal` contexto 28 dígitos / `float` / C++ `double`; sin redondeo a 6 durante cálculos ni decisiones | `test_decimal_layers...`; F08 IV-C |
| Parámetros y persistencia | Entradas se conservan verbatim (p. ej. `0.0000004`); históricos `NUMERIC`; sin cuantización al guardar | `test_decimal_layers...`; PG 42 |
| Intercambio | Cadenas decimales; valores no representables >~1e21 rechazados explícitamente; sin cuantizar entradas | `test_robustness.py`; `decimal_guard.py` |
| Presentación/resultados/evidencia | Seis lugares donde resulta adecuado; **un valor no nulo <5e-7 ya no se colapsa a `0`** (conserva decimal exacto); `trace_sha256` B44 usa precisión decimal completa | `test_decimal_six_places_and_nonzero_subresolution_preservation`; `test_nonzero_small_results_and_trace_hash_preserve_precision`; `test_decimal_layers...` |

**F-09 corregido:** se demostró que resultados/trazas no nulos <5e-7 se
convertían en `0` y que el digest B44 de trayectorias distintas podía colisionar
al formatear a 6 lugares. Correctivo mínimo: `format_decimal` conserva el
decimal exacto cuando la cuantización a 6 daría cero (sin cambiar el resto de
la convención); B44 calcula `trace_sha256` sobre la representación decimal
completa de las muestras. No se alteraron cálculos internos, parámetros
persistidos, decisiones ni protecciones. No queda pérdida demostrada en el
universo evaluado.

### 2.3 Dominios físicos B42/B43

| Campo | Dominio formalizado | Fundamento |
|---|---|---|
| `static_head_m` | finito con signo (negativo, cero, positivo) | Diferencia de niveles en Bernoulli (`TH-DOE-HDBK`, DOE-HDBK-1012-92, vol. 3, pp. 21–30); aspiración inundada puede dar altura estática neta negativa. **F-10 corregido** |
| `brake_torque_nm` | ≥0 | Magnitud de par de frenado en N·m; signo no definido por el contrato |
| `stroke_m` | ≥0 | Longitud de carrera en m; magnitud no negativa |
| `dwell_s` | ≥0 | Permanencia temporal en s; duración no negativa |
| `precision_m` | >0 | Precisión como tolerancia métrica positiva |
| `friction_nm` | ≥0 | Par resistente no negativo en `T = J·α + T_f` (F01/F02 IV-A) |
| `taper` | finito con signo | Conicidad adimensional; orientación/signo no fija en contrato; cero es cilíndrico |

**F-10 corregido:** se admitió `static_head_m` negativo al estar físicamente
fundamentado; se mantuvieron las restricciones no negativas/positivas de las
magnitudes, tiempos y tolerancias. Evidencia: `test_sign_domains_b42_b43_fields`
(actualizado: \(-1\) aceptado para `static_head_m`; resto con bordes 0/±1).
No se inventaron restricciones ni se relajaron dominios sin fundamento.

### 2.4 Defectos D-01 y D-14

| ID | Severidad consolidada | Consecuencia demostrada | Control verificado | Estado |
|---|---|---|---|---|
| D-01 | **Media-alta** | Referencia no finita podía lanzar excepción/cambiar modo de posición; no se demostró movimiento inseguro | Guardias `isfinite` fail-closed en controlador/perfil; `test_input_robustness` 4/22; `test_motion`/`test_control` vigentes | **Cerrado técnicamente** |
| D-14 | **Media con implicancia operacional** | UI podía coercionar entrada vacía/inválida a 0 y emitir `start(0)`; no se demostró movimiento inseguro | Bloqueo de botón/orden, mensaje `role=alert`, validación API; Vitest 127; E2E `robustness` 2/2 | **Cerrado técnicamente** |

El registro histórico de la desviación procedimental (corrección sin detención
obligatoria en CC-ROB-01) se conserva en
`CC-ROB-01R-dictamen-robustez.md` y en DEC-ROB-04-001; no se reescribe ni se
declara unilateralmente innecesario.

## 3. Cierre de cobertura (1585 entradas)

- **Inventario reconciliado:** 1585/1585 IDs únicos, clasificados por capa;
  sin filas compuestas de contrato ni etiquetas UI de región (ver auditoría
  §1 de la matriz).
- **Trazabilidad individual:** anexo §6 de la matriz con una fila por ID,
  restricción/dominio, mecanismo de validación, evidencia concreta y cobertura
  D/I/E. Las evidencias compartidas se admiten solo por mecanismos uniformes
  demostrados (Pydantic, middleware/rol, `validate_*`, catálogo C++, SQL).
- **Vacíos resueltos:** se añadieron pruebas focalizadas para los huecos
  demostrados (F-01..F-10, presupuestos, signos, decimales, L2/L3) sin ampliar
  artificialmente el inventario ni contar duplicados.
- **Evidencia por capas:** API/Pydantic/servicios/contratos, PostgreSQL aislado,
  C++/pybind, UI Vitest y E2E. La cobertura 100 % es del universo inventariado,
  no garantía absoluta ni validación física.

## 4. Verificación final consolidada

| Evidencia | Resultado vigente | Aplicabilidad |
|---|---|---|
| API no PostgreSQL completa (CC-ROB-03, `3500789`) | **236 passed, 30 skipped, 0 failed** | Reutilizada para rutas/modelos/servicios sin cambio |
| Regresión focalizada CC-ROB-04 en suites afectadas | **152 passed únicos** (incluye `test_robustness_inventory` 45 y `test_robustness_final` 11) | Ejecutada tras F-09/F-10: sizing, aplicaciones, tuning, commissioning, integración, informes, multieje, robustez y portafolio |
| PostgreSQL aislado | **42 passed, 0 failed** (30/30 omitidas recuperadas + 12); `test_engineering_postgres.py` re-ejecutado aislado **1 passed** | Sin duplicar: 41 evidencias previas + revalidación del test de ingeniería = 42 conformes |
| C++ focalizado vigente | `test_input_robustness` **4 casos/22 checks**; `test_integration_link` **10 casos/126 checks**; baseline previo 64 648 checks | Sin cambios C++; extension `verify_extension()` conforme (digest `3a0c769f…`); binarios posteriores a cabeceras |
| UI Vitest | **127 passed** | Sin cambios UI; reutilizada |
| E2E completa única | **22/24** inicial; 2 fallos de arnés (selector y estado) corregidos sin cambiar expectativas; focalizadas posteriores **3/3** (`panels` 2/2, `technician-config-audit` 1/1) | **Conciliación 24/24**: 22 aprobados en suite completa + 2 casos de arnés revalidados = todos los casos E2E cubiertos; no se relanzó la suite completa por la ejecución única autorizada |
| Identidad de binarios/extension | `verify_extension()` conforme y digests/fechas verificados antes de E2E | Aplicable; sin cambios C++/pybind en CC-ROB-04 |

No se ejecutaron pruebas físicas, energización, hardware real, HIL real ni AWS.

## 5. Defectos consolidados del programa

| Fase | Defectos corregidos | Evidencia |
|---|---|---|
| CC-ROB-01 / 01R / B-01-C | D-01..D-14, R-01..R-06 y cierre B-01 (build digest) | `CC-ROB-01-matriz-robustez.md`, `CC-ROB-01R-dictamen-robustez.md`, `CC-ROB-01R-B01-*.md` |
| CC-ROB-02 | F-01..F-08 (unidades/estructuras/tipos B41–B46) con 45 pruebas nuevas | `CC-ROB-02-informe-robustez.md`, `test_robustness_inventory.py` |
| CC-ROB-03 | 0 defectos de producto nuevos; 2 defectos de arnés E2E corregidos; reconciliación 1146→1585 | `CC-ROB-03-dictamen-final.md`, `panels.spec.ts`, `technician-config-audit.spec.ts` |
| CC-ROB-04 | **F-09** (colapso de no nulos <5e-7 y digest B44 a 6 lugares) y **F-10** (altura estática negativa rechazada) | `test_robustness_final.py` 11 pruebas; `test_robustness_inventory.py` actualizado |
| **Total en CC-ROB-02/04** | **10 defectos de producto** (F-01..F-08 + F-09..F-10), además de los registros históricos D-01..D-14, R-01..R-06 y B-01 de campañas anteriores | Matrices/informes citados; sin duplicar reclasificaciones |

## 6. Criterios definitivos de cierre

| Criterio | Resultado |
|---|---|
| 100 % universo aplicable inventariado y trazado | **Cumple:** 1585/1585 entradas únicas con anexo individual; cobertura limitada al universo inventariado |
| 100 % restricciones aplicables verificadas | **Cumple:** validadores/contratos/pruebas por capa con D/I/E y evidencia compartida justificada |
| 100 % pruebas aplicables conformes | **Cumple** en el alcance virtual: 236 API base, 152 focalizadas, 42 PG, C++ focalizado, 127 Vitest, 24/24 E2E conciliadas |
| Cero defectos conocidos pendientes resolubles por software | **Cumple:** F-01..F-10 corregidos; sin defecto grave abierto |
| Cero entradas inválidas aceptadas / rechazos injustificados | **Cumple en casos evaluados**; dominios formalizados; sin combinaciones exhaustivas ni hardware |
| Cero alteraciones indebidas de estados/datos | **Cumple en casos evaluados** (atomicidad API/PG, estado seguro SFC/B15/B16) |
| Cero omisiones relevantes sin justificación | **Cumple:** 30/30 omitidas recuperadas; E2E completa ejecutada; física/HIL/AWS fuera de alcance declarado |
| Cero condiciones técnicas pendientes resolubles computacionalmente | **Cumple:** presupuesto formalizado, precisión corregida, dominios resueltos, D-01/D-14 cerrados, E2E conciliadas |
| Cero bloqueos técnicos abiertos | **Cumple** |

## 7. Limitaciones externas y riesgos residuales

- **Limitaciones inherentes a la validación virtual (no defectos del software):**
  no se ejecutaron pruebas físicas, energización, hardware real, HIL real, AWS
  ni certificación normativa/industrial; no se declara aptitud para operación
  industrial real ni garantía absoluta de ausencia de defectos.
- B46 en el borde de 1e6 muestras puede consumir cientos de MB y tiempo
  proporcional; el límite es operativo y el despliegue debe asignar memoria
  acorde. La convención de presentación de 6 lugares sigue siendo la convención
  aprobada fuera de los valores no nulos sub-resolución preservados.
- El inventario/matriz corresponden a `3500789` + cambios CC-ROB-04; cambios
  futuros de contratos/UI/C++ requieren actualización de la evidencia.
- La suite E2E completa no se relanzó tras corregir los dos defectos de arnés;
  su conciliación se demuestra por unión de la ejecución completa y la
  revalidación focalizada 3/3.

## 8. Calidad y reutilización

- **Reutilizados:** `decimal_guard`, validadores y contratos existentes,
  `EngineeringError`, `FamilyRuntime`, `verify_extension`, fixtures, suites y
  resultados previos de API/PG/C++/UI/E2E; sin nuevas dependencias.
- **Correctivos mínimos CC-ROB-04:** `format_decimal` preserva el decimal exacto
  de valores no nulos que colapsaban a cero; digest B44 a precisión completa;
  eliminación de la restricción no fundamentada en `static_head_m`; pruebas
  focalizadas y actualización documental/decisiones. Sin refactorizaciones
  generales, cambios de ecuaciones, protecciones, arquitectura ni fuentes.
- **Duplicación:** no se añadieron abstracciones ni funciones equivalentes; se
  mantiene el mecanismo compartido de admisión de presupuesto y la trazabilidad
  individual sin doble conteo.

## 9. Conclusión

Se satisfacen los criterios aplicables de cierre del programa CC-ROB dentro del
alcance virtual: **1585/1585 entradas trazadas**, restricciones y condiciones
pendientes resueltas o formalizadas, F-09/F-10 corregidos, D-01/D-14 cerrados
técnicamente con registro histórico preservado, y evidencias API/PostgreSQL/C++/
UI/E2E conciliadas. El dictamen es **FAVORABLE DE CIERRE TÉCNICO DEL SOFTWARE**.
Las limitaciones físicas/HIL/AWS no constituyen defectos pendientes del software
y quedan expresamente fuera del alcance. La aceptación definitiva corresponde
exclusivamente al propietario de makeAutomatic.
