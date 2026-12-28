# CC-ROB-01R-B01 — Diagnóstico científico y técnico del sistema multieje

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Referencia publicada:** `abc9bde`  
**Fecha:** 2026-12-28  
**Carácter:** exclusivamente diagnóstico; **sin commit ni push** (B-01 pendiente de autorización)

## 1. Resultado del diagnóstico

**Causa raíz: referencia de prueba obsoleta sobre un binario pybind obsoleto,
no un defecto del modelo electromecánico, de las ecuaciones de movimiento ni
de las protecciones.**

1. La extensión cargada por Python durante CC-ROB-01 era un `.so` del
   **2026-12-06**, anterior a los cambios C++ del **2026-12-07 al 2026-12-11**.
   `setup.py` solo declara como fuente `bindings/controlcore_py.cpp` y no
   incluye las cabeceras en `depends`; `build_ext` sin `--force` no reconstruye
   aunque cambien las cabeceras. Las pruebas importaban la extensión desde
   `api/` sin verificar frescura.
2. La prueba multieje `test_flexible_coupling_propagates_a_disturbance_between_axes`
   (B43.5/B47) se escribió y pasó con la dinámica anterior al commit
   `c8be57d` (2026-12-07, corrección científica F35–F42). Ese commit corrigió
   el mapeo físico de duty del controlador DC en modo velocidad:
   - Antes: `duty = demand` → tensión `duty·Vbus`, corriente hasta
     `Vbus/R = 24/1,2 = 20 A`, **2× el máximo declarado `10 A`**.
   - Ahora: `duty = (i_ref·R + Ke·ω)/Vbus` con `i_ref = demand·10 A` y
     `Te = Kt·i`; la corriente de equilibrio coincide con la solicitada y el
     motor entrega como máximo `0,055·10 = 0,55 Nm`.
   La corrección reduce la respuesta transitoria de par a baja velocidad
   aproximadamente al 50 % respecto del binario obsoleto.
3. Con el núcleo actual y la perturbación de `0,3 N·m` aplicada desde `t=0`
   mientras la referencia de velocidad aún arranca desde cero, el eje 0
   invierte temporalmente el giro. La referencia supera `50 rpm` alrededor de
   `99 ms`; la condición de `ProtectionId::Reversal` (referencia > 50 rpm,
   |velocidad| > 1 rpm, producto negativo) permanece durante `≥100 ms`
   (`reversal_time_ns`) y dispara a los **199 ms**; el grupo deshabilita todos
   los ejes (`faulted=true`, `axis_fault:0`). La falta de propagación en eje 1
   es consecuencia del disparo, no de un fallo de acoplamiento.

El resultado observado con el núcleo actual es **físicamente válido y coherente
con el modelo y la protección B15 aprobados**; la expectativa de la prueba
(disturbancia de 0,3 N·m durante el arranque, sin disparo y con propagación
> 1 rpm) corresponde a la dinámica no física anterior a `c8be57d` y es una
**referencia de prueba incorrecta**.

## 2. Reproducibilidad del entorno

- Artefacto previo: `api/controlcore_core.cpython-315-darwin.so`, fecha
  2026-12-06 19:39; `bindings/controlcore_py.cpp` 2026-12-06 19:39.
- Último commit C++ anterior al binario: `d41f3f9` (2026-12-06 19:24).
- Cambios posteriores en `include/controlcore`: commits del 2026-12-07
  (ciencia IV, incluido `c8be57d` 12:15), del 2026-12-10 (`RMC-R01`–`R24`) y
  del 2026-12-11 (`CC-EMU`).
- `PYTHONPATH=api` + `api/tests/conftest.py` anteponen `api/`; Python cargó el
  `.so` existente sin comprobar correspondencia con las fuentes.
- `api/build_extension.sh` ejecuta `setup.py build_ext --build-lib api
  --build-temp build/pyext` sin `--force`: no detecta cambios de cabecera.
- Reconstrucción forzada el 2026-12-28:
  `python setup.py build_ext --build-lib api --build-temp build/pyext --force`
  (≈40,5 s) genera el `.so` actual; el artefacto no está versionado.
- Verificación directa con el núcleo actual: `family_set_speed(NaN)` lanza
  `ValueError: invalid speed reference` sin cambiar el modo;
  `family_set_position(NaN)` lanza `ValueError: invalid position reference` sin
  cambiar el modo (la extensión obsoleta aceptaba posición `NaN`).
- **Mecanismo mínimo propuesto para evitar validaciones con binarios
  obsoletos:** añadir en `setup.py` `depends=sorted(ROOT.joinpath("include").
  rglob("*.hpp")) + [bindings/controlcore_py.cpp]` (setuptools reconstruye ante
  cambios de cabecera), usar `--force` en `api/build_extension.sh` cuando se
  solicite compilación explícita, y emitir/verificar una marca de compilación
  (SHA-256 de cabeceras + binding + flags) expuesta por el módulo y comprobada
  por `api/tests/conftest.py`/`make start`; fallar con mensaje explícito si
  falta o no coincide. No se implementó en esta intervención diagnóstica.

## 3. Diagnóstico focalizado y contraste científico

### 3.1 Reproducción aislada (C++ sobre `FamilyRuntime` DC/PMDC)

El programa de diagnóstico `/tmp/b01_diag.cpp` (fuera del repositorio) crea
`FamilyRuntime::make_bench("dc","pmdc")`, ejecuta `enable()`, avance 10 ms,
`start_speed(100)`, avance 5 ms y aplica `set_load_torque(0.3)` cada 1 ms
durante 500 ms. Resultados:

| Revisión de cabeceras | t=20 ms velocidad / corriente / duty | t=80 ms velocidad | t=100 ms velocidad | Disparo B15 |
|---|---|---|---|---|
| `d41f3f9` / `c8be57d^` (previo `c8be57d`) | −54,81 rpm / 2,150 A / 0,1124 | −54,90 rpm | −40,07 rpm | Ninguno |
| `c8be57d` (introduce mapeo físico de duty) | −65,92 rpm / 1,087 A / 0,0494 | −139,13 rpm | −136,62 rpm | **Reversal @199 ms** |
| Actual (`abc9bde` + guardias R-05) | −66,44 rpm / 1,030 A / 0,0462 | −141,39 rpm | −138,61 rpm | **Reversal @199 ms** |

En el caso actual, el registro del disparo da:
`state=FAULT`, `protection_trip=1`, `protection_latched=1`,
`latched_id=reversal`, `family_latched=0`, `speed=−46,5669 rpm`,
`reference` ya reiniciada a 0, `current=4,76594 A`, `torque_ref=0,262428 N·m`,
`bus=23,9996 V`. En la prueba API se observa el mismo resultado:
`faulted=true`, `fault_axis=axis_fault:0`, eje 0 a −1130,68 rpm y
−18,18 rad al final; eje 1 a 2,6·10⁻⁵ rpm en acoplado y desacoplado
(diferencia 0 frente a `>1,0` exigido).

La comparación por revisiones de cabeceras demuestra que el cambio de
comportamiento aparece exactamente en `c8be57d`; los commits RMC posteriores
(R06, R21) y CC-EMU no son la causa primaria (misma falla en `1fd3650^`, y
`c8be57d` ya reproduce el disparo).

### 3.2 Contraste con las ecuaciones y la especificación

- Ecuaciones DC implementadas: `V = R·i + Ke·ω`, `Te = Kt·i`,
  `J·dω/dt = Te − T_carga − T_fricción` (familia DC/PMDC; `R=1,2 Ω`,
  `Ke=0,055 V·s/rad`, `Kt=0,055 N·m/A`, `Vbus=24 V`, `Imax=10 A`, `J` del
  banco `0,0005 kg·m²`).
- El mapeo corregido en `c8be57d` garantiza `i ≈ i_ref` en el modelo promediado
  (`duty=(i_ref·R+Ke·ω)/Vbus`); el mapeo anterior `duty=demand` permitía hasta
  20 A (2× el límite declarado) y no conservaba la clase de dato reportada
  `current_reference_a = demand·10 A`. El comentario del propio commit
  explicita la corrección.
- Con el modelo corregido, la demanda de par del controlador durante el arranque
  (rampa de referencia desde 0) es insuficiente para sostener la carga
  `0,3 N·m` externa más `0,1 N·m` de carga constante del banco: en 100 ms
  `torque_ref≈0,224 N·m` y la corriente medida `3,95 A` frente a los
  `7,27 A` necesarios para `0,4 N·m`. El eje invierte el giro; la protección
  de inversión B15 actúa como está especificada (`reversal_reference_rpm=50`,
  `reversal_speed_rpm=1`, `reversal_time_ns=100 ms`). No hay NaN, error
  dimensional, unidad incompatible, conservación de energía violada ni
  inestabilidad numérica: el balance de pares y la respuesta transitoria son
  compatibles con las ecuaciones y límites declarados.
- La condición de inversión dura más de 100 ms con el mapeo corregido (de
  ~99 ms hasta ~199 ms) y menos de 100 ms con el mapeo obsoleto (~99–159 ms),
  explicando por qué la prueba antigua pasaba sin disparo.
- Con la misma prueba y el núcleo actual, una perturbación de **0,1 N·m**
  produce `coupled_y = 188,406632 rpm` y `decoupled_y = 203,643470 rpm`,
  diferencia `15,2368 rpm > 1`, sin disparo; `0,3 N·m` dispara protección en
  ambos modos y deja la diferencia en 0. Esto confirma que la prueba mide la
  propagación correctamente si el escenario no entra en la zona de disparo de
  la protección de inversión.

## 4. Causa raíz exacta, alcance e impacto

| Elemento | Determinación |
|---|---|
| Componente responsable primario | Referencia de prueba `api/tests/test_engineering_multiaxis.py::test_flexible_coupling_propagates_a_disturbance_between_axes` y su fixture `multi_payload`/`simulate`, escrita contra la dinámica previa a `c8be57d`; no el modelo DC, el acoplamiento ni las protecciones |
| Archivo/función causal del cambio de comportamiento | `include/controlcore/control/controller.hpp`, `MotorController::update_dc` (líneas ~727–752): mapeo `duty=(i_ref·R+Ke·ω)/Vbus` introducido en `c8be57d` (corrige `duty=demand`, que permitía 2× `Imax`); interacción con `protection/limits.hpp` (`reversal_reference_rpm=50`, `reversal_time_ns=100 ms`) y `protection/supervisor.hpp` (`ProtectionId::Reversal`) |
| Mecanismo causal | Reducción física del par transitorio a baja velocidad por el mapeo correcto → mayor inversión durante la rampa de arranque → condición de inversión persistente ≥100 ms tras superar la referencia 50 rpm → disparo B15 `reversal` a 199 ms → `MultiAxisGroup::check_faults` marca `axis_fault:0` y deshabilita todos los ejes |
| Condiciones de reproducción | Banco `dc/pmdc`, `enable_and_start(100 rpm)`, perturbación `0,3 N·m` en eje 0 desde t=0 durante 500 ms, acoplamiento activado o no |
| Alcance | Prueba B43.5 y evidencias API que dependan de esta dinámica con extensión reconstruida; no afecta datos, persistencia, Estados/Comandos ni protecciones (estas actúan correctamente). El resto de la suite API no PostgreSQL con extensión actual: 189 passed, 2 skipped y solo esta prueba falla |
| Gravedad científica | **Ninguna en el modelo/ecuaciones**: el resultado observado es físicamente válido y la referencia de prueba es la obsoleta |
| Gravedad funcional/operacional | **Media**: fallo de una prueba de integración/validación por escenario incompatible con el modelo y la protección actuales; no hay condición insegura física ni corrupción; la protección responde como está especificada (fail-safe) |
| Impacto en aceptación | La evidencia previa de B43.5/CC-ROB-01 con el `.so` obsoleto no valida el núcleo actual; no se sostiene «cero defectos» ni la aceptación mientras B-01 siga pendiente |

## 5. Correctivo mínimo propuesto (no implementado)

1. **Entorno reproducible (prioritario y mínimo):** declarar en `setup.py` las
   cabeceras en `depends` y añadir marca de compilación/hash verificada por
   pruebas y `make start`; usar `--force` en compilación explícita. Prueba:
   modificar temporalmente una cabecera y verificar que `build_ext` reconstruye
   o que la verificación falla si la marca no coincide.
2. **Prueba B-01:** con autorización del propietario, actualizar el escenario de
   `test_flexible_coupling_propagates_a_disturbance_between_axes` para usar una
   perturbación compatible con el arranque actual (p. ej. `0,1 N·m`, verificado
   con diferencia `15,24 rpm` y sin disparo), o bien separar explícitamente:
   - caso de propagación con perturbación dentro del margen transitorio;
   - caso de protección con `0,3 N·m` que verifique `faulted=true`,
     `axis_fault:0` y causa de inversión.
   No se propone cambiar ganancias del controlador, umbrales B15 ni el modelo
   físico: no hay base para hacerlo y requeriría decisión científico/contractual
   separada.
3. **Validación asociada:** recompilar la extensión desde fuentes y re-ejecutar
   la prueba multieje completa (6 casos), la suite API no PostgreSQL y la
   suite focalizada de familias; actualizar `validacion-B43.md` y la matriz
   CC-ROB-01 solo tras la decisión y ejecución autorizadas.

**Decisión requerida al propietario:** autorizar (A) actualizar la referencia
de prueba/separable de protección según §5.2, manteniendo el modelo y las
protecciones actuales; (B) investigar/ajustar parámetros de control o umbrales
B15 como cambio científico/contractual separado; o (C) suspender la aceptación
de B43.5/CC-ROB-01 hasta resolver B-01.

## 6. Reproducción y evidencia

- Sonda C++: `/tmp/b01_diag2.cpp` (no versionado; compilada contra cabeceras
  `d41f3f9`, `c8be57d^`, `c8be57d`, `1fd3650^`, actuales).
- Prueba aislada: `PYTHONPATH=api .venv/bin/python -m pytest -q
  api/tests/test_engineering_multiaxis.py` → 5 passed, 1 failed.
- Suite API no PostgreSQL con extensión reconstruida: **189 passed, 2 skipped,
  1 failed** (solo multieje B43.5).
- Umbrales observados con núcleo actual: 0,1 N·m sin disparo y propagación
  15,24 rpm; 0,3 N·m disparo `axis_fault:0` a 199 ms.
- Se preservan íntegros los seis correctivos locales R-01–R-06 y sus
  evidencias; no se modificaron ecuaciones, algoritmos, controladores,
  protecciones, contratos, tolerancias ni resultados esperados. Sin commit ni
  push.
