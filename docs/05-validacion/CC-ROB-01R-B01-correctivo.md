# CC-ROB-01R-B01-C — Correctivo de reproducibilidad y validación multieje

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Referencia publicada:** `abc9bde`  
**Fecha:** 2026-12-28  
**Autorización:** opción A del diagnóstico B-01 (sin modificar modelo físico ni protecciones B15)  
**Estado:** B-01 cerrado técnicamente; aceptación definitiva del propietario pendiente

## 1. Reproducibilidad de la compilación

Causa confirmada: `setup.py` no declaraba cabeceras en `depends` y la extensión
`api/controlcore_core.cpython-315-darwin.so` del 2026-12-06 quedó desactualizada
frente a C++ del 2026-12-07/10/11. Se implementó:

| Elemento | Cambio |
|---|---|
| `setup.py` | `depends` incluye `bindings/controlcore_py.cpp` y todas las `include/**/*.hpp`; `CONTROLCORE_SOURCE_DIGEST` se incrusta en compilación |
| `api/extension_build.py` | SHA-256 determinista de binding+cabeceras (`source_digest`), `verify_module`/`verify_extension`; error `StaleExtensionError` con instrucción `make b20-extension` |
| `bindings/controlcore_py.cpp` | expone `source_digest()` con el digest compilado |
| `api/tests/conftest.py` | verifica el digest al cargar cualquier prueba API |
| `api/service.py` | `RuntimeService.__init__` exige extensión vigente antes de crear el runtime |
| `scripts/controlcore.sh` | el arranque local rechaza extensión ausente o desactualizada |
| `api/tests/test_build_identity.py` | 3 pruebas: coincidencia actual, rechazo de extensión obsoleta/sin versión y sensibilidad del digest a binding/cabecera |

**Evidencia experimental:** con una modificación temporal de cabecera, antes de
recompilar `verify_extension()` lanzó
`StaleExtensionError: compilada='3a0c769f…' vigente='6be0cb9e…'`.
`api/build_extension.sh` sin `--force` reconstruyó efectivamente en 9,7 s
(cabecera detectada por `depends`) y el digest pasó a coincidir
(`6be0cb9e…`). Restaurada la cabecera original (idéntica, `git diff` vacío), la
reconstrucción implícita volvió a ejecutarse en 8,9 s y el digest final
coincide (`3a0c769f…`). `test_build_identity.py`: 3/3. La extensión local se
reconstruyó y se verificó antes de toda la validación siguiente.

## 2. Escenario A — Propagación de perturbación (0,1 N·m)

**Fundamento independiente:** B43.5/REQ-B43-008; modelo de acoplamiento F02/A10
(`e = θ_f − r·θ_m − o`, `T = k·e + c·ė`; carga `+T` al seguidor y `−r·T` al
maestro) basado en trabajo virtual y conservación de potencia
(`ME-LYNCH-PARK` §5.2 ec. (5.26), §8.9.1 ec. (8.102), autorizada y consultada en
la matriz IV). Una carga positiva en el maestro reduce su avance; la reacción
acoplada sobre el seguidor reduce su velocidad frente al caso desacoplado.
La carga 0,1 N·m se mantiene por debajo del disparo de Reversal B15
(`docs/04-modulos/proteccion-B15.md`: |ref|>50 rpm, |ω|>1 rpm, 100 ms).
Se conservan los umbrales originales de la prueba (`maximum_relation_error >
0,1`; diferencia >1 rpm); no se tomó el valor observado 15,24 rpm como
referencia.

**Resultado (extensión vigente):**

| Caso | faulted / validez | Error máximo de relación | Velocidad observada eje Y |
|---|---|---|---|
| Acoplado | `false` / `nominal` | 0,419018 rad | 188,406632 rpm |
| Desacoplado | `false` / `nominal` | 0 | 203,643470 rpm |

Diferencia `15,236838 rpm > 1`, dirección `acoplado < desacoplado` conforme a
F02; error acoplado `> 0,1 rad`; sin actuación indebida de protecciones.

## 3. Escenario B — Actuación de protección (0,3 N·m)

**Fundamento independiente:** RF-018 (aceleración e inversión inesperadas,
HZ-006, PF-003); `docs/04-modulos/proteccion-B15.md` y `diseno-tecnico.md`:
inversión = signo opuesto a la referencia, |ref|>50 rpm y |ω|>1 rpm durante
100 ms; respuesta: parada controlada con enclavamiento, sin reanudación
automática. Se conserva la perturbación original de 0,3 N·m.

**Resultado API (800 ms, extensión vigente):**

| Caso | faulted / eje | validez | Eje 0 | Eje 1 (Y) | Error máximo relación |
|---|---|---|---|---|---|
| Acoplado | `true` / `axis_fault:0` | `fuera_de_dominio` | −2224,279127 rpm, `faulted=true`, `running=false` | 0,000026 rpm, `running=false` | 0,554423 rad |
| Desacoplado | `true` / `axis_fault:0` | `fuera_de_dominio` | −2263,642836 rpm, `faulted=true`, `running=false` | 0,000026 rpm, `running=false` | 0 |

La inversión (`< −1 rpm`) y el enclavamiento persisten hasta el final del
horizonte; el seguidor queda detenido (≤1 rpm, `running=false`) y la
diferencia acoplado/desacoplado es ≈0, verificando la interrupción de la
propagación y la ausencia de recuperación automática.

**Evidencia C++ (`tests/test_integration_link.cpp`, 10 casos/126 comprobaciones):**
nueva prueba `dc_bench_load_ramp_latches_reversal_and_rejects_reset` sobre
`FamilyRuntime` DC/PMDC con carga 0,3 N·m: la condición de inversión se detecta
y `ProtectionSupervisor` enclava exactamente en la ventana temporal aprobada
`[inicio+100 ms, inicio+102 ms]`; `protection_latched=true`,
`latched_id=Reversal`, `state=Fault`, `duty=0`. Sin reset, comandos
`enable/start` posteriores no limpian el enclavamiento, no habilitan potencia
ni reanudan movimiento durante 100 ms adicionales, con `duty=0`.

## 4. Correctivos residuales R-01–R-06 y evidencias comprometidas

Los seis correctivos locales se preservaron íntegros y se validaron con la
extensión vigente:

- `test_robustness.py`: 12/12 (incluye configuración, B42–B46, espacial,
  informes/históricos, banco multifamilia, atomicidad lógica y las pruebas de
  R-01–R-06).
- `test_engineering_sizing.py`, `_applications.py`, `_tuning.py`,
  `_sequences.py`, `_commissioning.py`, `_integration.py`, `test_api.py`:
  focalizadas superadas (99 passed) con la extensión anterior corregida
  actualmente verificada.
- `test_input_robustness.cpp`: 4 casos/22 checks (R-05 incluido).
- El defecto C++ de R-05 ya está en el código compilado y `FamilyRuntime`
  rechaza `NaN`/`∞` sin cambio de modo.

**Evidencias anteriores potencialmente comprometidas por el binario
desactualizado:** toda ejecución API/Playwright que invocara
`controlcore_core` entre la compilación obsoleta (2026-12-06) y la
reconstrucción: evidencia API de CC-ROB-01 (189 passed/2 skipped), B43.5
(`test_engineering_multiaxis` con escenario 0,3 antiguo), simulaciones del
portafolio B47, B46/B43 y reportes que ejecutan el núcleo. Las pruebas/documentos
afectados quedan reconciliados únicamente con la re-ejecución siguiente:

| Verificación con extensión vigente | Resultado |
|---|---|
| Suite API no PostgreSQL completa | **194 passed, 2 skipped, 0 failed** |
| PostgreSQL aislado: API (2), informes (8), B47 (4), auditoría/atomicidad (2), ingeniería (1), espacial (1) | **18 passed** |
| `test_build_identity.py` | 3 passed |
| `test_engineering_multiaxis.py` (7 pruebas: Escenario A, Escenario B, sincronización, desfase, límite, falla, persistencia) | 7 passed |
| C++ `test_integration_link` | 10 casos / 126 checks (nuevo Reversal) |
| C++ `test_input_robustness` | 4 casos / 22 checks |
| C++ baseline previo (21 binarios, 64 648 checks) | referencia histórica pre-correctivos; no se suma como cobertura nueva |
| C++ focalizados post-correctivos | `test_control` 61 486; `test_motion` 97; `test_family_runtime` 134; `test_integration_link` 126 (+12 nuevos); `test_platform` 38; `test_robustness` 49; `test_input_robustness` 22 (+22 nuevos): 61 952 checks en total con solape; 34 checks nuevos efectivos |

## 5. Prueba E2E `engineering-flow`

La ejecución falló inicialmente en el primer campo porque la UI actual, desde
CC-UX-C01, oculta el formulario de creación hasta pulsar el botón «Nuevo
proyecto» (`EngineeringWorkspace.tsx`: estado `creating=false` inicial y sección
`aria-label="Nuevo proyecto"` condicionada). No es un defecto funcional; la
referencia de prueba estaba obsoleta. Se actualizó únicamente el paso de
apertura del formulario en `ui/e2e/engineering-flow.spec.ts`; en Chrome real
con instancia aislada y PostgreSQL temporal: **1/1 passed** (9,0 s).
E2E focalizadas acumuladas del programa: 10/10 (`robustness` 2,
`consolidation` 4, `family-flow` 1, `spatial-station` 1,
`technician-config-audit` 1, `engineering-flow` 1). La suite E2E completa no
se re-ejecutó.

## 6. Limitaciones y cierre

- Sin validación física, energización, HIL real ni AWS; mediciones y
  simulaciones locales/virtuales.
- La cobertura de robustez sigue siendo **componente-a-componente**, no
  inventario exhaustivo campo a campo; B-01 no cambia esa calificación.
- B-01 queda cerrado técnicamente con opción A autorizada; no se modificaron
  ecuaciones, modelo físico, controlador, protecciones B15, arquitectura ni
  contratos. La aceptación definitiva de CC-ROB-01 corresponde exclusivamente
  a makeAutomatic.
