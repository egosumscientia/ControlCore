> **Actualización 2026-12-12:** RMC-F01, RMC-F02 y RMC-F03 fueron verificados resueltos en [`CC-IVV-00.1-VERIFICACION-RMC.md`](05-validacion/ivv/CC-IVV-00.1-VERIFICACION-RMC.md). Este documento conserva el estado histórico del diagnóstico en `275cb94`; no se reescribe.

# CC-RMC-00 — Diagnóstico estático del control de movimiento

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Commit base:** `275cb941d08757ac6235b2f0a86ee75c49ac3949`
**Fecha:** 2026-12-10
**Documento de inventario:** [`CC-RMC-00-INVENTORY.md`](CC-RMC-00-INVENTORY.md)
**Alcance:** diagnóstico estático; no se modifica código, firmware, arquitectura, esquemas ni dependencias. No se ejecutan pruebas dinámicas, HIL ni ensayos físicos.

## 1. Criterio de clasificación

| Clase | Significado |
| --- | --- |
| **D — Defecto demostrado** | El código contradice un contrato declarado, una ecuación documentada o una garantía de la interfaz. La corrección es identificable sin ampliar alcance. |
| **R — Riesgo demostrable** | El comportamiento es correcto en las condiciones ensayadas, pero una condición identificable y cuantificable produce una respuesta incorrecta o insegura. |
| **L — Limitación declarada** | El comportamiento está documentado como fuera de alcance o aproximado; no es un defecto, pero limita la aptitud. |
| **A — Ausencia de capacidad** | No existe implementación; se registra para la hoja de ruta, no como falla. |

| Severidad | Criterio |
| --- | --- |
| **Alta** | Puede producir movimiento no deseado, pérdida de control, pérdida de una protección o un resultado de ingeniería incorrecto en el uso previsto. |
| **Media** | Degrada el control, la trazabilidad o la robustez bajo condiciones identificables; requiere corrección antes de uso industrial. |
| **Baja** | Terminología, contrato, precisión o robustez menor; no altera el comportamiento nominal. |

**Regla:** la severidad no declara que el sistema sea inseguro; declara el impacto potencial dentro del alcance virtual actual. Ningún hallazgo acredita validación física.

## 2. Resumen de hallazgos

| ID | Severidad | Clase | Hallazgo | Fundamento afectado | Prioridad |
| --- | --- | --- | --- | --- | --- |
| F-01 | Alta | D | El firmware deshabilita potencia cuando el controlador satura | I, VI | P0 |
| F-02 | Alta | D | Límite de tensión del lazo dq (20 V) incompatible con el límite lineal SVM a 24 V (13,856 V), sin corrección del integrador | I, IV, II, VI | P0 |
| F-03 | Alta | D | `FamilyGuard::reset()` borra el latch sin verificar que la falla haya desaparecido | VI, I | P0 |
| F-04 | Media | D | Límites externos (envolvente B14, corriente B15, duty) se aplican después del PI sin anti-windup | I, IV | P1 |
| F-05 | Media | D | El modo posición usa un ángulo mecánico inválido para reiniciar el perfil y calcular el error | I, VI | P1 |
| F-06 | Media | D | Los modos de par DC y BLDC no tienen lazo de corriente; son feedforward/amplitud abierta | I, IV | P1 |
| F-07 | Media | L | Sin debilitamiento de campo: la velocidad máxima declarada no es alcanzable en PMSM/síncrona | I, IV, II | P1 |
| F-08 | Media | D | MTPA añade `id` sin límite vectorial de corriente; `|idq|` puede superar `Imax` | I, VI | P2 |
| F-09 | Media | D | La política de frenado B14 no se actuúa sobre el accionamiento B8 | I, IV | P1 |
| F-10 | Media | D | El sintonizador ignora el algoritmo seleccionado y nunca usa acción derivativa | I, IV, V | P1 |
| F-11 | Media | D | El dimensionamiento aplica la eficiencia de transmisión sin distinguir el cuadrante regenerativo | I, IV, V | P1 |
| F-12 | Media | D/R | El mapa SRM tabulado no exige `ψ(0,θ)=0` y su coste por par es O(64) | IV, II | P2 |
| F-13 | Media | D | La histéresis SRM es unilateral: con demanda cero la fase queda activa alrededor de `Iref+Δ` | I, IV, II | P1 |
| F-14 | Media | R | La diferencia de cuentas M/T es `int32`; el desbordamiento firmado es UB y la velocidad puede invertirse | I, VI | P2 |
| F-15 | Media | R | El umbral de pérdida de potencia por derivada (`−2000 V/s`) es superable por un escalón de carga normal | VI, I | P1 |
| F-16 | Media | R | La tarea supervisada inicia la conversión de un solo canal y lee cuatro | I, VI | P2 |
| F-17 | Media | D | `FirmwareControl::feedback()` es `const` pero muta el acumulador de encoder; además recorta corriente negativa a cero | I, III, VI | P1 |
| F-18 | Baja | D | La "RMS" de fase es una media absoluta de primer orden, no una raíz cuadrática media | IV, I | P3 |
| F-19 | Baja | D | La simulación de sintonización usa una ley de anti-windup distinta de la del runtime | I, IV | P2 |
| F-20 | Baja | R | La inyección de pérdida de encoder invalida la velocidad pero no el ángulo | I, VI | P2 |
| F-21 | Baja | D | El contrato de `constant_load_torque`/`external_torque` dice "lado motor" pero el código divide por la relación de engranaje | IV, III | P3 |
| F-22 | Baja | R | `voltage_to_svm` convierte una entrada no finita en modulación cero con `limited=false` y ángulo NaN | I, VI | P3 |
| F-23 | Baja | A | El perfil de posición no limita jerk | I | P3 |
| F-24 | Baja | A | No existe observador de estados, flujo, par ni control sensorless | I, IV | P3 |
| F-25 | Media | D | `leg_gates` deja el dispositivo activo abierto en los extremos de duty; dos expectativas del escenario open-switch/diode tienen signo incorrecto | I, IV | P1 |

**Recuento:** 3 Alta, 15 Media, 7 Baja. De ellos, 17 defectos demostrados, 5 riesgos demostrables, 1 limitación declarada y 2 ausencias de capacidad. La clasificación es estática; no se ejecutaron pruebas para confirmar cada escenario.

## 3. Hallazgos de severidad alta

### F-01 — El firmware deshabilita potencia cuando el controlador satura

**Evidencia.** `include/controlcore/firmware/control_task.hpp:116-118`:

```cpp
const bool enabled = output.enabled && output.valid &&
                     frame.inputs_valid && !output.saturated;
```

`output.saturated` se activa por saturación del PI de velocidad (`ControllerSnapshot::saturated`), por saturación del duty DC (`|duty|>1`) o por límite SVM (`svm.limited`). Es una condición normal durante un escalón, una carga alta o el límite de tensión.

**Mecanismo.** Ante una demanda que satura el PI, el firmware pone `pwm.set_enabled(false)` y `enable_line.write(false)`. El controlador sigue habilitado internamente, pero la etapa queda desenergizada. En el siguiente scan la saturación puede persistir, de modo que la etapa permanece deshabilitada o conmuta de forma errática. No se aplica un límite de duty ni una rampa de recuperación.

**Impacto.** Pérdida de movimiento en condiciones nominales de aceleración o carga; comportamiento no explicado por las protecciones; riesgo de daño por conmutación repetida del enable. Afecta I (corrección funcional) y VI (respuesta segura). El perfil de producción no está activado (plan maestro 0.66/0.67), lo que limita la exposición actual pero no elimina el defecto.

**Corrección mínima propuesta (no aplicada).** Separar "saturación de control" de "falla": mantener la etapa habilitada, limitar el duty y reportar `saturated` como diagnóstico; desenergizar solo por protección, pérdida de realimentación, watchdog o comando de parada. Añadir una prueba de escalón/carga que verifique `pwm.enabled()` durante la saturación.

**Validación independiente.** Banco HIL o simulación de firmware con escalón de 0→velocidad nominal y carga creciente; medir duty, corriente, enable y velocidad; criterio: la etapa permanece habilitada y la corriente se limita sin disparo de protección.

### F-02 — Límite de tensión del lazo dq incompatible con el límite lineal SVM

**Evidencia.** `include/controlcore/control/current_loop.hpp:17` fija `maximum_voltage_v = 20.0`; `include/controlcore/api/family_runtime.hpp:578` y `:644` lo configuran en 20 V para PMSM y síncrona. `include/controlcore/control/modulation.hpp:18` define `kSvmLinearLimit = 2/√3`; `voltage_to_svm` limita el índice a `2/√3` (`modulation.hpp:140-143`). `controller.hpp:614-619` aplica SVM y marca `output.saturated = voltages.saturated || svm.limited`, pero no corrige los integradores dq.

**Verificación dimensional.** Para un bus de 24 V, la tensión de fase pico en el límite lineal es `Vbus/√3 = 13,856 V`. El lazo permite un vector de 20 V, un 44,3 % por encima del límite lineal. El SVM recorta a 13,856 V, pero el PI cree haber aplicado 20 V. La corrección externa de `CurrentLoop` solo actúa cuando `|v_dq| > 20 V` (`current_loop.hpp:70-80`), no cuando actúa el SVM.

**Mecanismo.** En operación con alta modulación (velocidad o carga alta), el integrador dq acumula el error entre la tensión solicitada y la realmente aplicada. Al reducirse la demanda, el integrador debe descargarse; durante ese tiempo el control de corriente pierde autoridad y puede aparecer sobrecorriente o pérdida de par.

**Impacto.** I (seguimiento de corriente), IV (la hipótesis de límite vectorial no cubre el actuador real), II (pérdidas por windup), VI (riesgo de sobrecorriente). La prueba existente `dq_current_loop_vector_limit_corrects_both_integrators` (`test_control.cpp:931-949`) solo verifica el límite de 20 V, no la interacción con SVM.

**Corrección mínima propuesta.** Hacer que `maximum_voltage_v` sea consistente con `Vbus/√3` (o con el límite SVM efectivo) y aplicar la corrección de anti-windup con la tensión realmente aplicada tras SVM, no solo con el límite del lazo. Alternativa: limitar el vector dq a `min(maximum_voltage_v, Vbus/√3)` antes de SVM y corregir ambos integradores.

**Validación independiente.** Barrido de velocidad y carga a 24 V y 32 V; medir `|v_dq|` solicitado, `|v_dq|` aplicado, índice SVM, integradores y error de corriente. Criterio: `|v_dq|` aplicado ≤ `Vbus/√3`; integradores acotados; error de corriente ≤5 % en régimen permanente.

### F-03 — El reset de la guarda de familia borra el latch sin verificar la falla

**Evidencia.** `include/controlcore/protection/family_guard.hpp:181-188`:

```cpp
bool reset() noexcept {
    if (!latched_) return true;
    latched_ = false;
    ...
    return true;
}
```

`FamilyBench::execute` llama `guard_.reset()` al procesar `CommandType::Reset` (`integration/family_bench.hpp:909`), sin comprobar que la causa haya desaparecido. La guarda es el único detector de pérdida/desequilibrio de fase, sobrevelocidad, pérdida de campo y pérdida de paso.

**Mecanismo.** Si persiste una pérdida de fase, el reset borra el latch; la máquina de estados puede aceptar un nuevo `Enable` porque `safety.protections_clear` se evalúa antes de que la guarda vuelva a confirmar la falla (confirmación de 100 ms, `FamilyGuardConfig::confirmation_ns`). Durante esa ventana la etapa puede energizarse con una fase perdida.

**Impacto.** VI (integridad de la protección), I (rearme incorrecto). Es un defecto de la ruta de reset, no de la detección.

**Corrección mínima propuesta.** Añadir a `reset()` las mismas entradas de realimentación que `update()` y rechazar el reset si alguna condición de falla sigue presente; o exigir que la guarda haya permanecido sin falla durante un tiempo de confirmación antes de aceptar el reset. En `FamilyBench`, no llamar `guard_.reset()` hasta que la condición esté limpia.

**Validación independiente.** Inyectar pérdida de fase permanente, emitir `Reset`, intentar `Enable`; criterio: el reset es rechazado y el enable queda bloqueado mientras la fase esté perdida. Repetir con falla transitoria y verificar que el reset se acepta solo después del tiempo de confirmación.

## 4. Hallazgos de severidad media

### F-04 — Límites externos sin anti-windup
**Evidencia.** `motion/speed_loop.hpp:117-120` aplica `MotionEnvelope::limit_duty` después de `pi_.update`; `:129-131` solo reporta el límite. `integration/supervised_motion_task.hpp:409-416` reescribe el PWM con `status_.duty_lower/upper` sin corregir el integrador. `CurrentLoop` sí tiene `apply_external_limit`, pero no se usa en estos caminos.
**Mecanismo.** El PI ya se satura a ±1; la envolvente y B15 pueden imponer límites más estrechos. El integrador conserva el valor no aplicado. Al liberarse el límite, la salida tarda en recuperarse.
**Impacto.** I, IV. **Corrección mínima:** llamar a una corrección de anti-windup con el duty realmente aplicado (envolvente/B15) o integrar el límite dentro del PI. **Validación:** mantener velocidad alta con límite de corriente y medir el integrador y el tiempo de recuperación.

### F-05 — Modo posición con ángulo inválido
**Evidencia.** `control/controller.hpp:409-417`:
```cpp
if (!feedback.mechanical_angle_valid && family != Induction && family != Synchronous) {
    position_.reset(feedback.mechanical_angle_rad);
}
...
const double position_error = profile.position_rad - feedback.mechanical_angle_rad;
```
`FamilyFeedback::mechanical_angle_rad` vale 0 por defecto cuando `mechanical_angle_valid=false` (`control/types.hpp:65-67`). El contrato declara que un valor inválido no se sintetiza.
**Mecanismo.** Si la velocidad es válida pero el ángulo no, el perfil se reinicia a 0 y el error se calcula contra 0. En DC el lazo de posición puede comandar movimiento hacia una posición falsa.
**Impacto.** I, VI. **Corrección mínima:** si el ángulo es inválido, no reiniciar el perfil y devolver salida neutra/inválida; separar la validez de velocidad y de ángulo. **Validación:** banco DC/PMSM en posición con `mechanical_angle_valid=false`; criterio: salida neutra, sin cambio de referencia.

### F-06 — Modos de par DC/BLDC sin lazo de corriente
**Evidencia.** `control/controller.hpp:487-524` (`update_dc`) convierte la demanda en `duty=(I R+Keω)/Vbus`; no hay realimentación de corriente. `:526-561` (`update_bldc`) usa la amplitud de demanda directamente. La documentación B14-002 §6 reconoce la ausencia de lazo de corriente BLDC, pero el modo par DC se presenta como lazo de par.
**Mecanismo.** El par DC es proporcional a la corriente; al no corregir la corriente, la dinámica y la caída resistiva/inductiva no se compensan. El par real difiere del solicitado durante transitorios y con variaciones de temperatura.
**Impacto.** I, IV. **Corrección mínima:** añadir un lazo de corriente DC (o documentar el modo como "par en lazo abierto" y retirar la garantía de par). Para BLDC, lazo de corriente de fase o declarar la limitación. **Validación:** escalón de par con carga; error de corriente/par ≤5 % o declaración explícita.

### F-07 — Sin debilitamiento de campo
**Evidencia.** `control/controller.hpp:563-572` solo calcula MTPA; `:584-586` fija `d_reference` MTPA/0; `:614-619` limita por SVM. `ControllerConfig::maximum_speed_rpm=3000` (`:78-80`). Parámetros PMSM de referencia: `p=2`, `λ=0,05 Wb`, bus 24 V (`include/controlcore/api/family_runtime.hpp:551-582`).
**Verificación.** A 3000 rpm, `ωe=2·314,16=628,3 rad/s`; la FEM es `λ·ωe=31,4 V`, superior a 24 V. Aun sin resistencia, la velocidad máxima teórica es `ωe=Vbus/√3/λ=277,1 rad/s` → `1324 rpm` mecánicas; con R y L, menor. La síncrona con campo fijo tiene la misma limitación.
**Impacto.** I, IV, II. **Corrección mínima:** implementar debilitamiento de campo (`id<0` con límite de tensión y corriente) o reducir y declarar la velocidad máxima por familia. **Validación:** mapa velocidad-tensión-corriente; criterio: alcanzar la velocidad declarada con `|idq|≤Imax` y `|vdq|≤Vbus/√3`, o declarar el nuevo límite.

### F-08 — MTPA sin límite vectorial de corriente
**Evidencia.** `control/controller.hpp:584-586`: `q_reference = current_from_demand(demand)`, `d_reference = mtpa_d_current(q_reference)`. No se comprueba `√(id²+iq²)`. El límite `maximum_current_a` se aplica por eje.
**Verificación.** Con `Ld=1,5 mH`, `Lq=3 mH`, `λ=0,05 Wb`, `iq=4 A`: `id=16,667−√(277,78+16)=−0,480 A`; `|idq|=4,029 A`, un 0,72 % sobre `Imax=4 A`. Con mayor saliencia el exceso crece (≈2,5 % en un caso 1/4 mH).
**Impacto.** I, VI. **Corrección mínima:** proyectar `(id,iq)` sobre el círculo de corriente o priorizar `iq`; incluir el límite en el lazo de corriente. **Validación:** barrido de par/velocidad; criterio `|idq|≤Imax` en todo el mapa.

### F-09 — Política de frenado no actuada
**Evidencia.** `motion/braking.hpp:33-65` decide `Freewheel/Dynamic/Regenerative`; `integration/motion_task.hpp:127-134` solo asigna `braking_decision_`; `:143-150` la expone. No se escribe `BrakeEnable` ni se conmuta el puente. `FamilyBench` no habilita el frenado (`write_drive_output` no toca `BrakeEnable`).
**Mecanismo.** El modo solicitado no modifica la etapa; la energía regenerativa no se absorbe ni se disipa según la política. La decisión es informativa.
**Impacto.** I, IV. **Corrección mínima:** conectar la decisión a `BrakeEnable`/`RegenAllowed` y al chopper B8, con verificación de absorbedor; o declarar que la política es solo diagnóstico. **Validación:** solicitar regenerativo sin absorbedor y verificar freewheel; con absorbedor, verificar energía y sobretensión.

### F-10 — Sintonizador: algoritmo ignorado y PID sin derivada
**Evidencia.** `api/tuning_engine.py:22` declara `ALGORITHMS = {least_squares, imc, optimization, ziegler_nichols, frequency_response}`; `:389-424` solo lee `constraints`; `:423-424` fija `kd=0` para todos los controladores; `:552-555` valida el nombre pero no lo usa.
**Mecanismo.** Cualquier algoritmo seleccionado produce el mismo resultado (IMC + búsqueda coordenada). Los modos `pid_speed`/`pid_position` no tienen acción derivativa. El documento sellado puede declarar un método que no se ejecutó.
**Impacto.** I, IV, V (integridad del registro de ingeniería). **Corrección mínima:** implementar cada algoritmo o rechazar los no soportados; calcular `kd` o retirar los modos PID. **Validación:** mismos datos con cada nombre; criterio: resultados distinguibles y documentados, o error explícito; respuesta PID con D ≠ 0.

### F-11 — Dimensionamiento: eficiencia en cuadrante regenerativo
**Evidencia.** `api/sizing_engine.py:212-213`: `_motor_torque(load, ratio, efficiency) = load/(ratio·η)`, usado en `:404-405` para `static+friction`. `:409-414` calcula la pérdida de transmisión distinguiendo `mechanical_power>=0` y `<0`. `static` y `friction` no se validan como no negativos (`REQUIRED_INPUTS`, `:66-67`).
**Mecanismo.** Para un par resistente negativo (carga overhauling/regenerativa), el par referido al motor debe reducirse por η, no dividirse por η. El resultado sobreestima el par y la potencia requeridos, y no es coherente con la pérdida de transmisión del mismo cuadrante.
**Impacto.** I, IV, V. **Corrección mínima:** aplicar `T_motor = T_load/(ratio·η)` en motoring y `T_motor = T_load·η/ratio` en regeneración, o declarar que `static+friction` debe ser no negativo y rechazar lo contrario. **Validación:** caso con par negativo y balance de potencia; comparar con la energía de transmisión.

### F-12 — Mapa SRM tabulado: invariante y coste
**Evidencia.** `motors/srm/flux_map.hpp:129-131` solo exige que la rejilla de corriente contenga el cero; no exige `ψ(0,θ)=0`. `:205-225` calcula coenergía con 64 pasos de trapecio y par por diferencia central de coenergía. `:177-203` calcula derivadas con diferencias.
**Mecanismo.** Un flujo distinto de cero en `i=0` introduce un sesgo en `W'` y en el par; la validación lo acepta. El par tabulado cuesta ~132 evaluaciones de flujo por fase; con RK4 a 5 µs y 3 fases, ~1,6×10³ interpolaciones por paso (≈3×10⁸ s⁻¹), sin perfilado registrado.
**Impacto.** IV (M10/M11/F15), II. **Corrección mínima:** validar `ψ(0,θ)=0` (o documentar el término de imán), precomputar derivadas/coenergía o usar un mapa analítico en tiempo real. **Validación:** tabla con `ψ(0)≠0` debe rechazarse; comparar par tabulado vs analítico ≤2 %; medir coste por paso en el hardware objetivo.

### F-13 — Histéresis SRM unilateral y corriente residual a demanda cero
**Evidencia.** `control/controller.hpp:897-898`: `current_reference = |current_from_demand(demand)|`; `:931-934`:
```cpp
output.phase_duty[phase] =
    measured < current_reference + config_.srm_current_hysteresis_a ? 1.0 : 0.0;
```
**Mecanismo.** La banda es `[Iref, Iref+Δ]`, no simétrica. Con `demand=0`, `Iref=0`; mientras la fase está activa, `measured=0 < Δ` → duty 1; la corriente sube hasta `Δ` y se corta. La corriente media queda alrededor de `Δ/2` (0,1 A con Δ=0,2 A), produciendo par residual y pérdidas.
**Impacto.** I, IV, II. **Corrección mínima:** usar banda simétrica alrededor de `Iref` (`[Iref−Δ/2, Iref+Δ/2]`) y desactivar la fase si `Iref=0`; o un lazo de corriente promedio. **Validación:** demanda cero con fase activa; corriente media ≤ umbral declarado; seguimiento de `Iref` en todo el rango.

### F-14 — Desbordamiento `int32` en la medición M/T
**Evidencia.** `motion/measurement.hpp:121-131`: `delta_count = last_count - first_count` con `std::int32_t`. `hal/hardware.hpp:29-32` declara `count` y `delta` como `int32_t`.
**Verificación.** A 4000 cuentas/vuelta y 3000 rpm (50 rev/s), el contador alcanza `2^31` en `2^31/(4000·50) ≈ 10 737 s ≈ 2,98 h`. La resta de `INT32_MAX` y `INT32_MIN` es desbordamiento firmado (UB). En la práctica puede invertir el signo o producir una velocidad absurda; el estimador rechaza por encima de 1,2·ωmax, pero no siempre.
**Impacto.** I, VI. **Corrección mínima:** usar `int64_t` o diferencia modular con `uint32_t` y envolver el delta; probar el cruce de `2^31`. **Validación:** simular contador en `INT32_MAX` y `INT32_MIN`; criterio: velocidad y dirección correctas o medición inválida declarada.

### F-15 — Umbral de pérdida de potencia por derivada
**Evidencia.** `protection/limits.hpp:138`: `power_loss_derivative_v_s = −2000.0`; `protection/supervisor.hpp:505-511` dispara `PowerLoss` si `bus_derivative_v_s <= −2000`. `FamilyBench` usa `link_capacitance_f=470e-6` (`integration/family_bench.hpp:43`); `SupervisedMotionTask` calcula la derivada muestra a muestra (`supervised_motion_task.hpp:325-329`).
**Verificación.** Un escalón de carga de 1 A sobre 470 µF produce `dV/dt = 1/470e-6 = 2128 V/s`, por encima del umbral. Un escalón de 10 A produce 21 277 V/s. El detector no filtra ni exige coincidencia con subtensión.
**Impacto.** VI (disparo inmediato espurio), I. **Corrección mínima:** filtrar la derivada, exigir confirmación con tensión absoluta o elevar el umbral por encima de la dinámica de carga declarada. **Validación:** escalones de carga de 0,5–10 A sobre el bus de referencia; criterio: sin disparo para escalones dentro del dominio y disparo para pérdida real.

### F-16 — Adquisición: un canal iniciado, cuatro leídos
**Evidencia.** `integration/supervised_motion_task.hpp:254-265` (`start_sampling`) elige un solo canal y llama `analog_.start_conversion(channel)`; `:281-323` lee bus, corriente, temperatura de motor y de potencia. La interfaz `hal::AnalogInput` declara `start_conversion(int channel)` por canal (`hal/hardware.hpp:40-41`); `HostAnalogInput` cuenta conversiones por canal (`include/controlcore/firmware/host_hal.hpp:55-60`).
**Mecanismo.** Si el adaptador físico exige una conversión por canal, tres canales se leen sin conversión nueva; la salud puede marcar datos obsoletos o repetir la última muestra. El comentario afirma "inicia una secuencia", pero el contrato de la interfaz no lo garantiza.
**Impacto.** I, VI. **Corrección mínima:** iniciar explícitamente cada canal o definir un contrato de secuencia en el HAL y verificarlo; **Validación:** contador de conversiones por canal en HIL; criterio: una conversión por canal y ciclo, y detección de canal no convertido.

### F-17 — `FirmwareControl::feedback()`: efectos secundarios en `const` y corriente negativa recortada
**Evidencia.** `include/controlcore/firmware/control_task.hpp:55-105`: `feedback()` es `const` pero modifica `total_counts_`, `last_encoder_ns_` y `has_encoder_time_` (miembros `mutable`); `:68-71` recorta `phase_current_a[0] = max(0, voltage·scale)`.
**Mecanismo.** Dos llamadas con el mismo `ScanFrame` acumulan el delta dos veces; el ángulo y la velocidad se corrompen. La telemetría o un diagnóstico que llame a `feedback()` antes de `step()` altera el control. El recorte a cero elimina la corriente negativa (frenado/regeneración) y debilita la protección.
**Impacto.** I, III (contrato de interfaz), VI. **Corrección mínima:** separar una función pura de conversión de una actualización de estado con nombre explícito; no recortar corriente negativa o documentar el sensor unipolar con offset. **Validación:** dos llamadas consecutivas con el mismo frame; criterio: ángulo/velocidad no cambian; corriente negativa representada o marcada inválida.

### F-25 — Generación de compuertas en extremos de duty y expectativas del escenario open-switch/diode
**Evidencia.** `include/controlcore/power/common/modulation.hpp:100-109` usaba `gates.low = carrier > low_threshold`. Con `duty=0` y `carrier=0` la compuerta baja quedaba abierta; con `duty=1` y `carrier=1` la compuerta alta quedaba abierta y la baja cerrada. `include/controlcore/scenarios/fault_library.hpp:70-84` esperaba `open_diode_voltage ≥ +10 V` y `open_diode_recovery ≈ 0 V`.
**Mecanismo.** En el puente H explícito, los instantes de evidencia del escenario caen en el cruce del carrier; el intervalo espurio de rueda libre hacía que la recuperación del interruptor abierto midiera 0 V. Con la etapa deshabilitada y corriente positiva A→B, el camino normal es diodo bajo de A / diodo alto de B (`Vout=−Vbus`); al abrir el diodo bajo de A, A flota en `Vbus/2` y B sigue en `+Vbus` (`Vout=−Vbus/2`). Las expectativas de signo no correspondían al camino físico.
**Corrección aplicada (RMC-R25).** Extremos explícitos en `leg_gates` y corrección de las dos expectativas con KVL, tolerancia 0,5 V justificada por dispositivos ideales y bus ≈24 V. Evidencia: `test_scenarios` 272/0 y `test_power` 190/0; valores −11,999 V y −23,999 V. No se relajaron tolerancias ni se eliminaron pruebas.
**Impacto.** I, IV. **Limitaciones:** dispositivos ideales, sin recuperación inversa ni validación física.

## 5. Hallazgos de severidad baja

### F-18 — "RMS" de fase es media absoluta
`protection/family_guard.hpp:99-107` filtra `|i|` con `phase_rms = α|i| + (1−α)phase_rms`; no eleva al cuadrado ni extrae raíz. Para una sinusoide, la media absoluta es `2/π·Imax ≈ 0,637·Imax`, mientras la RMS es `0,707·Imax` (11 % menor). Los umbrales `phase_loss_fraction` y `imbalance_fraction` se aplican a esa media. **Corrección:** renombrar a `mean_absolute` o implementar RMS verdadera; recalibrar umbrales. **Impacto:** IV, I.

### F-19 — Anti-windup de sintonización distinto del runtime
`api/tuning_engine.py:200-212` usa `correction = 1−exp(−dt/Tt)`; `motion/pi.hpp:50-57` usa `(u_sat−u)·dt/Tt`. Con `dt=1 ms`, `Tt=3,3 ms`: 0,261 vs 0,303 (13,9 % menos corrección). La simulación no reproduce el runtime. **Corrección:** usar la misma discretización o documentar la diferencia y acotar su efecto. **Impacto:** I, IV.

### F-20 — Pérdida de encoder solo invalida velocidad
`integration/family_bench.hpp:600-605` fija `speed_valid = !bench_encoder_loss_`; `:634-665` mantiene `mechanical_angle_valid` y `electrical_angle_valid` en `true`. Si la inyección representa pérdida del encoder, el ángulo sigue declarándose válido. **Corrección:** invalidar ambos canales o renombrar la inyección a "pérdida de velocidad". **Impacto:** I, VI.

### F-21 — Ambigüedad del lado de referencia de la carga
`motors/mechanical/mechanical.hpp:21-27` documenta `constant_load_torque` y `external_torque` como "motor side"; `:53-66` los suma y divide por `gear_ratio`. El par externo de entrada del motor se resta aparte en cada modelo. **Corrección:** fijar y documentar el lado (motor o carga), alinear comentarios y pruebas. **Impacto:** IV, III.

### F-22 — `voltage_to_svm` con entrada no finita
`control/modulation.hpp:127-139`: si `alpha`/`beta` son NaN, `magnitude` es NaN; `modulation_index` queda 0, `angle_rad` es NaN y `limited` no se activa. El consumidor puede recibir un ángulo no finito. **Corrección:** validar entradas y devolver `limited=true`/error explícito. **Impacto:** I, VI.

### F-23 — Perfil sin límite de jerk
`control/position_profile.hpp` limita velocidad y aceleración, pero no jerk; la aceleración cambia por escalones en el arranque y la parada. **Corrección:** S-curve o límite de jerk si el requisito lo exige. **Impacto:** I (calidad de movimiento), no es un defecto del contrato actual.

### F-24 — Sin observador de estados
No existe observador de flujo, par, velocidad sensorless ni estimador de carga. El "observador" de B12 es un callback de escenario. **Corrección:** propuesta de I+D, no correctiva. **Impacto:** I, IV; ausencia declarada.

## 6. Coherencia entre subsistemas

| Interfaz | Coherencia observada | Evidencia |
| --- | --- | --- |
| Referencia → controlador | Rampa y límites de velocidad consistentes; la envolvente usa el perfil DC. | `motion/reference.hpp`, `speed_loop.hpp`. |
| Controlador → accionamiento | PMSM/síncrona usan `modulation_index` + ángulo; BLDC/paso a paso/SRM usan duties de fase; DC usa duty. | `controller.hpp`, `family_bench.hpp:530-584`. |
| Accionamiento → motor | El inversor resta la secuencia cero; el motor BLDC resta el neutro; el motor de inducción usa su propio ángulo de estator. | `three_phase_drive.hpp`, `inverter.hpp`, `bldc_motor.hpp`. |
| Motor → realimentación | dq/abc y ángulo eléctrico se reconstruyen; la pérdida de encoder no invalida el ángulo en el banco (F-20). | `family_bench.hpp:598-717`. |
| Protección → control | B15 limita/deshabilita; B14 no recibe anti-windup del límite (F-04). | `supervised_motion_task.hpp:409-416`. |
| Frenado → etapa | La política B14 no se actuúa (F-09). | `motion_task.hpp:127-134`. |
| Herramientas → control | El sintonizador no aplica parámetros; B17 es la única vía. | `tuning_engine.py:1-7`, `engineering_service.py`. |

**Conclusión de coherencia:** las interfaces nominales son consistentes y están cubiertas por pruebas de simulación. Las inconsistencias demostradas se concentran en los límites de saturación (F-02, F-04), la validez de realimentación (F-05, F-20) y la actuación de frenado (F-09).

## 7. Aproximaciones, singularidades y constantes

| Elemento | Diagnóstico |
| --- | --- |
| Fricción seca `tanh(ω/ε)` | Aproximación declarada; no hay stiction exacta. `ε=1e-3` es numérico. |
| FEM trapezoidal | Aproximación declarada; la transición de 60° evita la discontinuidad previa (D-03). |
| Mapa SRM `tanh(i/isat)` | Aproximación declarada; `log cosh` evita desbordamiento (F15). |
| Saturación magnética | Solo DC serie/independiente y SRM; PM/BLDC/PMSM/inducción no la modelan. |
| Pérdidas de hierro | Lineales en `|ω|` y `ω²`; no realimentan las ecuaciones eléctricas. |
| Ángulo de estator de inducción | Doble integrador controlador/planta; alineado en operación nominal, sin sincronización explícita. |
| Constantes de campo síncrono | `0,5` y `0,5` fijos en `update_synchronous`; no configurables; no usan `field_valid`. |
| Umbrales B15 | Valores virtuales P-B35; no son límites de fabricante ni normativos. |
| `maximum_speed_rpm=3000` | Límite de consigna; no garantía de alcanzabilidad en PMSM/síncrona (F-07). |
| `maximum_voltage_v=20` | Incompatible con SVM lineal a 24 V (F-02). |
| Histéresis SRM 0,2 A | Banda unilateral (F-13). |
| `phase_loss_fraction=0,10`, `imbalance_fraction=0,80` | Aplicados a media absoluta, no RMS (F-18). |

No se identificaron errores dimensionales en las ecuaciones principales: las formas DC, PMSM, inducción, síncrona, paso a paso, SRM, mecánica y térmica conservan unidades SI y los factores `3/2` de Park de amplitud invariante. La revisión dimensional se apoya en las filas M01–M13 y F01–F41 de `TRACEABILITY.md`.

## 8. Impacto sobre los seis fundamentos

| Fundamento | Hallazgos principales | Valoración |
| --- | --- | --- |
| I — Corrección técnica y funcional | F-01, F-02, F-04, F-05, F-06, F-09, F-10, F-11, F-13, F-14, F-17 | El control nominal funciona en simulación; los límites de saturación, la validez de realimentación y la actuación de frenado requieren corrección antes de uso industrial. |
| II — Eficiencia computacional | F-02, F-07, F-08, F-12, F-13 | El coste del mapa SRM tabulado no está perfilado; el windup y la corriente residual añaden pérdidas. No hay presupuesto de tiempo real por familia. |
| III — Calidad arquitectónica | F-17, F-21 | El contrato `const` de `feedback()` y la ambigüedad del lado de carga son defectos de interfaz; el resto de la separación B6/B7/B8/B14/B15/B16 se conserva. |
| IV — Validación científica integral | F-02, F-07, F-08, F-10, F-11, F-12, F-18, F-19, F-21 | Las formulaciones principales están trazadas; las correcciones propuestas deben revalidar las filas afectadas (C03, C06, C08, F07, F15, M11, T02). |
| V — Integridad, persistencia y datos | F-10, F-11 | Los resultados de sintonización/dimensionamiento se sellan; un método declarado no ejecutado o un cuadrante incorrecto afecta la integridad del registro de ingeniería, no la base de datos. |
| VI — Seguridad y resiliencia | F-01, F-02, F-03, F-05, F-08, F-14, F-15, F-16, F-17, F-20, F-22 | Las rutas de reset, saturación, pérdida de encoder y pérdida de potencia requieren revisión antes de cualquier energización. No se declara seguridad funcional. |

## 9. Prioridad y propuesta de validación independiente

| Prioridad | Hallazgos | Acción inmediata |
| --- | --- | --- |
| P0 | F-01, F-02, F-03 | No activar el perfil de producción de firmware; revisar la ruta de reset y la saturación antes de cualquier HIL. |
| P1 | F-04, F-05, F-06, F-07, F-09, F-10, F-11, F-13, F-15, F-17 | Corregir anti-windup, validez, par, frenado, herramientas y histéresis; añadir pruebas focalizadas. |
| P2 | F-08, F-12, F-14, F-16, F-19, F-20 | Robustez de corriente, mapa SRM, contador, adquisición y simulación de sintonización. |
| P3 | F-18, F-21, F-22, F-23, F-24 | Terminología, contrato, robustez de entrada y capacidades futuras. |

**Validación independiente propuesta (no ejecutada):**

1. **Revisión estática cruzada** por un revisor distinto sobre los archivos citados, con checklist de límites y validez.
2. **Pruebas unitarias focalizadas** para cada defecto: saturación de firmware, SVM/anti-windup, reset de guarda, ángulo inválido, histéresis SRM, contador M/T, cuadrante de dimensionamiento.
3. **Simulación determinista B6–B21** con escenarios de carga, saturación, pérdida de fase, pérdida de encoder y pérdida de potencia; comparar digestos y métricas.
4. **HIL** con el firmware compilado, ADC/PWM simulados y bus de 24 V; medir jitter, latencia y comportamiento de enable.
5. **Banco físico** solo tras autorización de makeAutomatic, con análisis de riesgos, protecciones eléctricas y supervisión; no se autoriza energización en este documento.

## 10. Lo que no se declara

- No se declara estabilidad global, robustez, observabilidad ni controlabilidad demostradas; los márgenes existentes son lineales y de un punto de operación.
- No se declara conformidad normativa, PL/SIL, aptitud industrial ni seguridad funcional.
- No se declara que las pruebas existentes cubran los escenarios de falla identificados; solo se cita la evidencia registrada.
- No se declara que las correcciones propuestas sean suficientes sin revalidación científica y experimental.

## 11. Limitaciones del diagnóstico

- Inspección estática; sin ejecución de pruebas, HIL, banco físico ni mediciones.
- Sin datos de fabricante, mapas SRM reales, curvas térmicas ni parámetros identificados.
- Las filas `E` de `TRACEABILITY.md` impiden cerrar requisitos normativos.
- La aceptación de hallazgos, prioridades y correcciones corresponde a makeAutomatic.
