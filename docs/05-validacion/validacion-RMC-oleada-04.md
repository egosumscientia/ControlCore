# Validación RMC — Oleada 04

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `8a41422`
**Fecha:** 2026-12-10
**Alcance:** RMC-R09 a RMC-R14. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R09 — Frenado efectivo

**Causa:** `motion/braking.hpp` decidía el modo pero `MotionTask` solo lo publicaba; el banco multifamilia no habilitaba el actuador de frenado ni autorizaba la regeneración según el absorbedor. La energía regenerativa podía elevar el bus sin camino de disipación.
**Corrección:** se añadió `BrakingCoordinator` con decisión topológica: sin frenado ni exceso de bus no actúa; con frenado usa absorbedor/regenerativo si existe, chopper si hay sumidero dinámico y, si no hay sumidero, freewheel con regeneración no autorizada. `FamilyBench` configura el modelo B8 (`has_braking`, modo, resistencia, umbrales, corriente máxima), escribe `BrakeEnable`/`RegenAllowed` y expone `brake_power_w`. La decisión se basa en potencia mecánica `Te·ω<0`, no solo en el signo del par. `BrakingPolicy` DC se conserva.
**Referencias:** `PE-RATA` ecs. (1)–(6); `PE-PERREAULT` lecciones 17, 20 y 23; `ME-LYNCH-PARK` §8.9.1 para el signo de potencia.
**Evidencia:** `tests/test_motion.cpp`, caso `braking_coordinator_requires_sink_and_bus_management`; `tests/test_control.cpp`, caso `bench_regenerative_braking_enables_chopper`: DC a 1500 rpm, par −0,5 N·m durante 100 ms, chopper a 23/25 V; `brake_power=43,1 W`, bus 23,76 V, sin disparo y estado Running. Resultado: motion 81 comprobaciones, control 46 casos/5 823 comprobaciones, 0 fallos.
**Limitaciones:** el absorbedor regenerativo no es un modelo físico separado; el banco usa chopper. Umbrales y resistencia son virtuales; no hay validación térmica, EMC ni hardware.

## RMC-R10 — Sintonización de controladores

**Causa:** `tune()` ignoraba `algorithm.name` y fijaba `kd=0`; todos los métodos producían la misma búsqueda IMC y los modos PID no tenían acción derivativa.
**Corrección:** el método se valida contra `ALGORITHMS` y se ejecuta de forma diferenciada: `imc` usa la fórmula IMC-PID con retardo declarado; `least_squares` minimiza SSE; `optimization` minimiza IAE con restricciones; `ziegler_nichols` usa la fórmula clásica y se derrata hasta margen de fase ≥45°; `frequency_response` selecciona el candidato de mayor margen que cumple sobreimpulso y asentamiento. `kd` se deriva del retardo (`Kp·Td`, IMC/ZN) y es exactamente cero cuando el retardo es cero; no se inventan ganancias derivativas. El resultado registra `convergence.method` con el nombre ejecutado.
**Referencias:** `CT-ASTROM-MURRAY` §10.3 y §11.3–11.5, ecs. (11.4), (11.16)–(11.18); `M-FNC` §6.2 para la discretización y el retardo.
**Evidencia:** `api/tests/test_engineering_tuning.py::test_all_declared_algorithms_and_pid_delay_are_effective` ejecuta los cinco métodos con `feedback_delay_samples=2`; todos devuelven el método declarado, `kp,ki>0`, `kd>0` para PID y `kd=0` para PI. Resultado: **13 pruebas aprobadas, 0 fallos**. Ganancias distintas por método (p. ej. IMC 2,318/4,545 frente a optimización 6,848/13,428); ZN derratado a 0,0498/1,246 con margen 49,5°.
**Limitaciones:** modelo FOPDT identificado; el retardo es declarado, no identificado; ZN es una fórmula clásica derratada, no una garantía global; no se ejecutó hardware.

## RMC-R11 — Dimensionamiento bidireccional

**Causa:** `_motor_torque` aplicaba siempre `T_load/(ratio·η)`, lo que sobreestimaba el par motor cuando la carga entregaba energía (cuadrante regenerativo) y contradecía la pérdida de transmisión ya calculada por signo de potencia.
**Corrección:** el par reflejado se selecciona por flujo energético `P_load=T_load·ω_load`: si `P_load≥0` (motriz) usa `T_load/(ratio·η)`; si `P_load<0` (regenerativo) usa `T_load·η/ratio`. A velocidad cero se conserva la rama estática. Se aplica a la carga principal y a cada segmento del ciclo, con la misma convención de potencia.
**Referencias:** `ME-LYNCH-PARK` §8.9.1 (inercia reflejada, relación de engranaje y potencia); `TRACEABILITY` F07/F21.
**Evidencia:** `api/tests/test_engineering_sizing.py::test_mechanical_transmission_quadrants_conserve_energy`: con ratio 1 y η=0,8, carga 0,5 N·m a 10 rad/s exige 0,625 N·m y pérdida 1,25 W; carga −0,5 N·m exige −0,4 N·m y pérdida 1,0 W, cumpliendo `P_motor=P_load+P_loss` (−4=−5+1). Resultado: **19 pruebas aprobadas, 0 fallos**.
**Limitaciones:** la eficiencia es un parámetro agregado; no se modelan pérdidas dependientes de par/velocidad, inercia de engranajes ni fricción interna de la transmisión. No se ejecutó hardware.

## RMC-R12 — Control SRM

**Causa:** la histéresis SRM era unilateral (`medida < Iref+Δ` encendía y solo se apagaba por encima de ese valor), de modo que la corriente media quedaba por encima de la referencia y con demanda nula la fase podía excitarse alrededor de `Δ`.
**Corrección:** se añadió estado de histéresis por fase. La banda es simétrica `[max(0,Iref−Δ/2), Iref+Δ/2]`: la fase se enciende en el borde inferior y se apaga en el superior. Con `Iref≤1e−9` ninguna fase se excita y el estado se limpia; al salir de la ventana de inductancia creciente también se apaga. Se conserva el convertidor de medio puente y la conmutación por ángulo.
**Referencias:** `EM-SRM-AUTOMATIKA` ecs. (3)–(5) (flujo, coenergía y par); `CONSOLIDATION` §4; fila C11.
**Evidencia:** `tests/test_control.cpp`, caso `srm_hysteresis_zero_demand_and_current_chopping`: demanda nula sin excitar, encendido con corriente baja, apagado por encima de la banda, reencendido por debajo y limpieza al volver a cero. Resultado: **47 casos, 5 835 comprobaciones, 0 fallos**.
**Limitaciones:** la prueba es de controlador con corrientes sintéticas; no simula el modelo SRM completo ni el balance térmico; la ventana de conmutación sigue fija. No se ejecutó hardware.

## RMC-R13 — Pérdida de alimentación

**Causa:** el criterio diferencial de `PowerLoss` disparaba con `dVbus/dt ≤ −2000 V/s` sin confirmar la tensión absoluta. Un escalón de carga normal sobre 470 µF (1 A ⇒ ≈2128 V/s) podía superar el umbral con el bus aún sano.
**Corrección:** el criterio diferencial exige ahora `Vbus ≤ 0,9·Vnominal` además de la pendiente; el criterio absoluto `Vbus ≤ power_loss_voltage_v` se conserva. La condición de borrado usa la misma confirmación, de modo que una perturbación de carga no enclava ni impide el rearme. No se relaja el umbral absoluto ni se alarga el tiempo de confirmación.
**Referencias:** `PE-PERREAULT` lec. 20 (dinámica del enlace y rizado); `AGENTS.md` §8.
**Evidencia:** `tests/test_protection.cpp`, caso `power_loss_differential_requires_bus_confirmation`: bus 23,9 V con −3000 V/s durante 100 ms no dispara; bus 21,0 V con −3000 V/s dispara en 10 ms; bus 21,0 V sin pendiente no dispara. Resultado: **21 casos, 338 comprobaciones, 0 fallos**.
**Limitaciones:** umbrales virtuales; no se validó con una fuente real, carga dinámica ni EMC.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R13 — Pérdida de alimentación

**Causa:** el criterio diferencial de `PowerLoss` disparaba con `dVbus/dt ≤ −2000 V/s` sin confirmar la tensión absoluta. Un escalón de carga normal sobre 470 µF (1 A ⇒ ≈2128 V/s) podía superar el umbral con el bus aún sano.
**Corrección:** el criterio diferencial exige ahora `Vbus ≤ 0,9·Vnominal` además de la pendiente; el criterio absoluto `Vbus ≤ power_loss_voltage_v` se conserva. La condición de borrado usa la misma confirmación, de modo que una perturbación de carga no enclava ni impide el rearme. No se relaja el umbral absoluto ni se alarga el tiempo de confirmación.
**Referencias:** `PE-PERREAULT` lec. 20 (dinámica del enlace y rizado); `AGENTS.md` §8.
**Evidencia:** `tests/test_protection.cpp`, caso `power_loss_differential_requires_bus_confirmation`: bus 23,9 V con −3000 V/s durante 100 ms no dispara; bus 21,0 V con −3000 V/s dispara en 10 ms; bus 21,0 V sin pendiente no dispara. Resultado: **21 casos, 338 comprobaciones, 0 fallos**.
**Limitaciones:** umbrales virtuales; no se validó con una fuente real, carga dinámica ni EMC.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R12 — Control SRM

**Causa:** la histéresis SRM era unilateral (`medida < Iref+Δ` encendía y solo se apagaba por encima de ese valor), de modo que la corriente media quedaba por encima de la referencia y con demanda nula la fase podía excitarse alrededor de `Δ`.
**Corrección:** se añadió estado de histéresis por fase. La banda es simétrica `[max(0,Iref−Δ/2), Iref+Δ/2]`: la fase se enciende en el borde inferior y se apaga en el superior. Con `Iref≤1e−9` ninguna fase se excita y el estado se limpia; al salir de la ventana de inductancia creciente también se apaga. Se conserva el convertidor de medio puente y la conmutación por ángulo.
**Referencias:** `EM-SRM-AUTOMATIKA` ecs. (3)–(5) (flujo, coenergía y par); `CONSOLIDATION` §4; fila C11.
**Evidencia:** `tests/test_control.cpp`, caso `srm_hysteresis_zero_demand_and_current_chopping`: demanda nula sin excitar, encendido con corriente baja, apagado por encima de la banda, reencendido por debajo y limpieza al volver a cero. Resultado: **47 casos, 5 835 comprobaciones, 0 fallos**.
**Limitaciones:** la prueba es de controlador con corrientes sintéticas; no simula el modelo SRM completo ni el balance térmico; la ventana de conmutación sigue fija. No se ejecutó hardware.

## RMC-R13 — Pérdida de alimentación

**Causa:** el criterio diferencial de `PowerLoss` disparaba con `dVbus/dt ≤ −2000 V/s` sin confirmar la tensión absoluta. Un escalón de carga normal sobre 470 µF (1 A ⇒ ≈2128 V/s) podía superar el umbral con el bus aún sano.
**Corrección:** el criterio diferencial exige ahora `Vbus ≤ 0,9·Vnominal` además de la pendiente; el criterio absoluto `Vbus ≤ power_loss_voltage_v` se conserva. La condición de borrado usa la misma confirmación, de modo que una perturbación de carga no enclava ni impide el rearme. No se relaja el umbral absoluto ni se alarga el tiempo de confirmación.
**Referencias:** `PE-PERREAULT` lec. 20 (dinámica del enlace y rizado); `AGENTS.md` §8.
**Evidencia:** `tests/test_protection.cpp`, caso `power_loss_differential_requires_bus_confirmation`: bus 23,9 V con −3000 V/s durante 100 ms no dispara; bus 21,0 V con −3000 V/s dispara en 10 ms; bus 21,0 V sin pendiente no dispara. Resultado: **21 casos, 338 comprobaciones, 0 fallos**.
**Limitaciones:** umbrales virtuales; no se validó con una fuente real, carga dinámica ni EMC.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R13 — Pérdida de alimentación

**Causa:** el criterio diferencial de `PowerLoss` disparaba con `dVbus/dt ≤ −2000 V/s` sin confirmar la tensión absoluta. Un escalón de carga normal sobre 470 µF (1 A ⇒ ≈2128 V/s) podía superar el umbral con el bus aún sano.
**Corrección:** el criterio diferencial exige ahora `Vbus ≤ 0,9·Vnominal` además de la pendiente; el criterio absoluto `Vbus ≤ power_loss_voltage_v` se conserva. La condición de borrado usa la misma confirmación, de modo que una perturbación de carga no enclava ni impide el rearme. No se relaja el umbral absoluto ni se alarga el tiempo de confirmación.
**Referencias:** `PE-PERREAULT` lec. 20 (dinámica del enlace y rizado); `AGENTS.md` §8.
**Evidencia:** `tests/test_protection.cpp`, caso `power_loss_differential_requires_bus_confirmation`: bus 23,9 V con −3000 V/s durante 100 ms no dispara; bus 21,0 V con −3000 V/s dispara en 10 ms; bus 21,0 V sin pendiente no dispara. Resultado: **21 casos, 338 comprobaciones, 0 fallos**.
**Limitaciones:** umbrales virtuales; no se validó con una fuente real, carga dinámica ni EMC.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R11 — Dimensionamiento bidireccional

**Causa:** `_motor_torque` aplicaba siempre `T_load/(ratio·η)`, lo que sobreestimaba el par motor cuando la carga entregaba energía (cuadrante regenerativo) y contradecía la pérdida de transmisión ya calculada por signo de potencia.
**Corrección:** el par reflejado se selecciona por flujo energético `P_load=T_load·ω_load`: si `P_load≥0` (motriz) usa `T_load/(ratio·η)`; si `P_load<0` (regenerativo) usa `T_load·η/ratio`. A velocidad cero se conserva la rama estática. Se aplica a la carga principal y a cada segmento del ciclo, con la misma convención de potencia.
**Referencias:** `ME-LYNCH-PARK` §8.9.1 (inercia reflejada, relación de engranaje y potencia); `TRACEABILITY` F07/F21.
**Evidencia:** `api/tests/test_engineering_sizing.py::test_mechanical_transmission_quadrants_conserve_energy`: con ratio 1 y η=0,8, carga 0,5 N·m a 10 rad/s exige 0,625 N·m y pérdida 1,25 W; carga −0,5 N·m exige −0,4 N·m y pérdida 1,0 W, cumpliendo `P_motor=P_load+P_loss` (−4=−5+1). Resultado: **19 pruebas aprobadas, 0 fallos**.
**Limitaciones:** la eficiencia es un parámetro agregado; no se modelan pérdidas dependientes de par/velocidad, inercia de engranajes ni fricción interna de la transmisión. No se ejecutó hardware.

## RMC-R12 — Control SRM

**Causa:** la histéresis SRM era unilateral (`medida < Iref+Δ` encendía y solo se apagaba por encima de ese valor), de modo que la corriente media quedaba por encima de la referencia y con demanda nula la fase podía excitarse alrededor de `Δ`.
**Corrección:** se añadió estado de histéresis por fase. La banda es simétrica `[max(0,Iref−Δ/2), Iref+Δ/2]`: la fase se enciende en el borde inferior y se apaga en el superior. Con `Iref≤1e−9` ninguna fase se excita y el estado se limpia; al salir de la ventana de inductancia creciente también se apaga. Se conserva el convertidor de medio puente y la conmutación por ángulo.
**Referencias:** `EM-SRM-AUTOMATIKA` ecs. (3)–(5) (flujo, coenergía y par); `CONSOLIDATION` §4; fila C11.
**Evidencia:** `tests/test_control.cpp`, caso `srm_hysteresis_zero_demand_and_current_chopping`: demanda nula sin excitar, encendido con corriente baja, apagado por encima de la banda, reencendido por debajo y limpieza al volver a cero. Resultado: **47 casos, 5 835 comprobaciones, 0 fallos**.
**Limitaciones:** la prueba es de controlador con corrientes sintéticas; no simula el modelo SRM completo ni el balance térmico; la ventana de conmutación sigue fija. No se ejecutó hardware.

## RMC-R13 — Pérdida de alimentación

**Causa:** el criterio diferencial de `PowerLoss` disparaba con `dVbus/dt ≤ −2000 V/s` sin confirmar la tensión absoluta. Un escalón de carga normal sobre 470 µF (1 A ⇒ ≈2128 V/s) podía superar el umbral con el bus aún sano.
**Corrección:** el criterio diferencial exige ahora `Vbus ≤ 0,9·Vnominal` además de la pendiente; el criterio absoluto `Vbus ≤ power_loss_voltage_v` se conserva. La condición de borrado usa la misma confirmación, de modo que una perturbación de carga no enclava ni impide el rearme. No se relaja el umbral absoluto ni se alarga el tiempo de confirmación.
**Referencias:** `PE-PERREAULT` lec. 20 (dinámica del enlace y rizado); `AGENTS.md` §8.
**Evidencia:** `tests/test_protection.cpp`, caso `power_loss_differential_requires_bus_confirmation`: bus 23,9 V con −3000 V/s durante 100 ms no dispara; bus 21,0 V con −3000 V/s dispara en 10 ms; bus 21,0 V sin pendiente no dispara. Resultado: **21 casos, 338 comprobaciones, 0 fallos**.
**Limitaciones:** umbrales virtuales; no se validó con una fuente real, carga dinámica ni EMC.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R13 — Pérdida de alimentación

**Causa:** el criterio diferencial de `PowerLoss` disparaba con `dVbus/dt ≤ −2000 V/s` sin confirmar la tensión absoluta. Un escalón de carga normal sobre 470 µF (1 A ⇒ ≈2128 V/s) podía superar el umbral con el bus aún sano.
**Corrección:** el criterio diferencial exige ahora `Vbus ≤ 0,9·Vnominal` además de la pendiente; el criterio absoluto `Vbus ≤ power_loss_voltage_v` se conserva. La condición de borrado usa la misma confirmación, de modo que una perturbación de carga no enclava ni impide el rearme. No se relaja el umbral absoluto ni se alarga el tiempo de confirmación.
**Referencias:** `PE-PERREAULT` lec. 20 (dinámica del enlace y rizado); `AGENTS.md` §8.
**Evidencia:** `tests/test_protection.cpp`, caso `power_loss_differential_requires_bus_confirmation`: bus 23,9 V con −3000 V/s durante 100 ms no dispara; bus 21,0 V con −3000 V/s dispara en 10 ms; bus 21,0 V sin pendiente no dispara. Resultado: **21 casos, 338 comprobaciones, 0 fallos**.
**Limitaciones:** umbrales virtuales; no se validó con una fuente real, carga dinámica ni EMC.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R12 — Control SRM

**Causa:** la histéresis SRM era unilateral (`medida < Iref+Δ` encendía y solo se apagaba por encima de ese valor), de modo que la corriente media quedaba por encima de la referencia y con demanda nula la fase podía excitarse alrededor de `Δ`.
**Corrección:** se añadió estado de histéresis por fase. La banda es simétrica `[max(0,Iref−Δ/2), Iref+Δ/2]`: la fase se enciende en el borde inferior y se apaga en el superior. Con `Iref≤1e−9` ninguna fase se excita y el estado se limpia; al salir de la ventana de inductancia creciente también se apaga. Se conserva el convertidor de medio puente y la conmutación por ángulo.
**Referencias:** `EM-SRM-AUTOMATIKA` ecs. (3)–(5) (flujo, coenergía y par); `CONSOLIDATION` §4; fila C11.
**Evidencia:** `tests/test_control.cpp`, caso `srm_hysteresis_zero_demand_and_current_chopping`: demanda nula sin excitar, encendido con corriente baja, apagado por encima de la banda, reencendido por debajo y limpieza al volver a cero. Resultado: **47 casos, 5 835 comprobaciones, 0 fallos**.
**Limitaciones:** la prueba es de controlador con corrientes sintéticas; no simula el modelo SRM completo ni el balance térmico; la ventana de conmutación sigue fija. No se ejecutó hardware.

## RMC-R13 — Pérdida de alimentación

**Causa:** el criterio diferencial de `PowerLoss` disparaba con `dVbus/dt ≤ −2000 V/s` sin confirmar la tensión absoluta. Un escalón de carga normal sobre 470 µF (1 A ⇒ ≈2128 V/s) podía superar el umbral con el bus aún sano.
**Corrección:** el criterio diferencial exige ahora `Vbus ≤ 0,9·Vnominal` además de la pendiente; el criterio absoluto `Vbus ≤ power_loss_voltage_v` se conserva. La condición de borrado usa la misma confirmación, de modo que una perturbación de carga no enclava ni impide el rearme. No se relaja el umbral absoluto ni se alarga el tiempo de confirmación.
**Referencias:** `PE-PERREAULT` lec. 20 (dinámica del enlace y rizado); `AGENTS.md` §8.
**Evidencia:** `tests/test_protection.cpp`, caso `power_loss_differential_requires_bus_confirmation`: bus 23,9 V con −3000 V/s durante 100 ms no dispara; bus 21,0 V con −3000 V/s dispara en 10 ms; bus 21,0 V sin pendiente no dispara. Resultado: **21 casos, 338 comprobaciones, 0 fallos**.
**Limitaciones:** umbrales virtuales; no se validó con una fuente real, carga dinámica ni EMC.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R13 — Pérdida de alimentación

**Causa:** el criterio diferencial de `PowerLoss` disparaba con `dVbus/dt ≤ −2000 V/s` sin confirmar la tensión absoluta. Un escalón de carga normal sobre 470 µF (1 A ⇒ ≈2128 V/s) podía superar el umbral con el bus aún sano.
**Corrección:** el criterio diferencial exige ahora `Vbus ≤ 0,9·Vnominal` además de la pendiente; el criterio absoluto `Vbus ≤ power_loss_voltage_v` se conserva. La condición de borrado usa la misma confirmación, de modo que una perturbación de carga no enclava ni impide el rearme. No se relaja el umbral absoluto ni se alarga el tiempo de confirmación.
**Referencias:** `PE-PERREAULT` lec. 20 (dinámica del enlace y rizado); `AGENTS.md` §8.
**Evidencia:** `tests/test_protection.cpp`, caso `power_loss_differential_requires_bus_confirmation`: bus 23,9 V con −3000 V/s durante 100 ms no dispara; bus 21,0 V con −3000 V/s dispara en 10 ms; bus 21,0 V sin pendiente no dispara. Resultado: **21 casos, 338 comprobaciones, 0 fallos**.
**Limitaciones:** umbrales virtuales; no se validó con una fuente real, carga dinámica ni EMC.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.

## RMC-R14 — Integridad de realimentación de firmware

**Causa:** `FirmwareControl::feedback()` era `const` pero mutaba `total_counts_`, `last_encoder_ns_` y `has_encoder_time_`; dos consultas con el mismo `ScanFrame` duplicaban el delta del encoder. Además recortaba la corriente negativa a cero (`max(0,...)`), perdiendo el signo en frenado/regeneración.
**Corrección:** la adquisición se separa en `update_feedback()` (no `const`, actualiza una vez el acumulador y la caché) y `feedback()` (consulta `const` de la última muestra). La misma marca temporal es idempotente y no vuelve a integrar el delta. La corriente usa `V·escala + offset`, conserva el signo si el canal es bipolar y declara inválida (`phase_count=0`) cualquier lectura fuera de `[mínimo,máximo]` o incompatible con un canal unipolar; no se recorta silenciosamente.
**Referencias:** `AGENTS.md` §10.8/§10.9 (contratos y errores explícitos); `MT-MT-KTU` para la medición de velocidad; `ST-IEC61131-3` (familia sin edición registrada, sin conformidad).
**Evidencia:** `tests/test_firmware.cpp`, caso `firmware_feedback_is_idempotent_and_preserves_current_sign`: dos consultas con el mismo timestamp conservan ángulo/velocidad; la siguiente muestra avanza una sola vez; corriente −2 A se conserva; canal unipolar y lectura fuera de rango se rechazan. Resultado: **13 casos, 479 comprobaciones, 0 fallos**.
**Limitaciones:** el firmware soporta un solo puente DC; la polaridad, offset y rango deben declararse en el perfil de hardware y no se calibraron experimentalmente. No se ejecutó hardware.

## Cierre de la oleada 04

Las seis etapas se ejecutaron con pruebas focalizadas. No se declara conformidad normativa, seguridad funcional, aptitud industrial ni WCET; el mando físico, la energización y el perfil de producción permanecen bloqueados.
