> **Actualización 2026-12-12:** las capacidades incorporadas por RMC-R01–R24 y la vigencia de F01–F03 se registran en [`CC-IVV-00.1-VERIFICACION-RMC.md`](05-validacion/ivv/CC-IVV-00.1-VERIFICACION-RMC.md) y en el inventario CC-IVV. Este documento conserva el estado histórico en `275cb94`.

# CC-RMC-00 — Inventario trazable de capacidades de control de movimiento

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Commit base:** `275cb941d08757ac6235b2f0a86ee75c49ac3949`
**Fecha:** 2026-12-10
**Alcance:** inventario y diagnóstico estático; no se modifica código, firmware, arquitectura, esquemas ni dependencias.
**Fuentes:** únicamente `docs/scientific/AUTHORIZED_SOURCES.md`, `TRACEABILITY.md`, `CONTRAST.md`, `CONSOLIDATION.md` y la documentación aprobada del repositorio. No se incorporan fuentes nuevas.

## 1. Método y niveles de evidencia

La inspección fue focalizada sobre los subsistemas de movimiento: `include/controlcore/motors/`, `control/`, `motion/`, `power/`, `emulation/`, `integration/`, `include/controlcore/firmware/`, `protection/`, `sim/`, `api/tuning_engine.py`, `api/sizing_engine.py` y sus pruebas. No se ejecutaron pruebas dinámicas, benchmarks, HIL ni ensayos físicos.

| Nivel | Significado |
| --- | --- |
| E1 | Inspección estática de código y documentación. |
| E2 | Prueba unitaria o de integración registrada en `tests/`. |
| E3 | Simulación determinista B6–B21 registrada. |
| E4 | HIL o hardware de laboratorio. |
| E5 | Ensayo físico, térmico, EMC o de seguridad. |
| E6 | Operación industrial validada. |

En este inventario toda fila alcanza como máximo **E3**. Ninguna fila acredita E4–E6. Las pruebas citadas son las existentes en el repositorio; no se reejecutaron.

## 2. Mapa de cobertura del alcance

| Ítem del alcance CC-RMC-00 | Capacidades inventariadas |
| --- | --- |
| 1. Modelos electromagnéticos, eléctricos, mecánicos y térmicos | RMC-M01–RMC-M12 |
| 2. Controladores de posición, velocidad, par y corriente; cascada, realimentación y desacoplamiento | RMC-C01–RMC-C12 |
| 3. Estabilidad continua y discreta, robustez, observabilidad y controlabilidad | RMC-S01–RMC-S07 |
| 4. Métodos numéricos, discretización, integración, convergencia y precisión | RMC-N01–RMC-N09 |
| 5. Electrónica de potencia, modulación, saturación, anti-windup, frenado y regeneración | RMC-P01–RMC-P10, RMC-C03 |
| 6. Estimación de estados, adquisición, filtrado, incertidumbre y calibración | RMC-E01–RMC-E07 |
| 7. Generación de trayectorias y restricciones cinemáticas y dinámicas | RMC-T01–RMC-T05 |
| 8. Firmware, comunicaciones, determinismo temporal, protecciones y estados seguros | RMC-F01–RMC-F06, RMC-S06 |
| 9. Integración referencia–controlador–accionamiento–actuador–realimentación | RMC-I01–RMC-I07, RMC-G01–RMC-G05 |

### 2.1. Cobertura de los seis fundamentos permanentes

Los seis fundamentos se tratan con igual jerarquía; este inventario no los ordena por prioridad.

| Fundamento | Capacidades inventariadas | Evidencia disponible |
| --- | --- | --- |
| I — Corrección técnica y funcional | RMC-C01–RMC-C12, RMC-I01–RMC-I07, RMC-F01–RMC-F06 | Pruebas B6–B21 y firmware; E2/E3. |
| II — Eficiencia computacional | RMC-N01–RMC-N09, RMC-P01–RMC-P10, RMC-G01/G03 | Pruebas de simulación; sin perfilado de tiempo real por familia. |
| III — Calidad arquitectónica | Separación B6/B7/B8/B14/B15/B16; RMC-C01–RMC-C12 | Contratos `PhysicalModel`, `FamilyFeedback`, `DriveOutput`; revisión estática. |
| IV — Validación científica integral | RMC-M01–RMC-M12, RMC-S01–RMC-S07, RMC-C06–RMC-C10, RMC-G01/G02 | Filas M01–M13, C01–C18, P01–P11, F01–F42, etc.; `TRACEABILITY.md`. |
| V — Integridad, persistencia y datos | RMC-G04/G05, API de configuración, auditoría y reportes | Pruebas API/PostgreSQL; Fundamento V aceptado condicionalmente. |
| VI — Seguridad y resiliencia | RMC-S04–RMC-S06, RMC-F01–RMC-F06, RMC-E03 | Pruebas de protecciones, watchdog, reset y estado seguro; sin validación física. |

## 3. Modelos de máquinas, actuadores y pérdidas

### RMC-M01 — Máquina DC y variantes
- **Código:** `include/controlcore/motors/dc/dc_motor.hpp` (`DcMotorModel`, `DcVariant`).
- **Ecuaciones e hipótesis:** `L di/dt = v − R i − Ke φ ω`; `T = Kt φ i`; campo `Lf dif/dt = vf − Rf if`; PM `φ=1`; excitación independiente/shunt `φ = f(if)` con saturación `i/√(1+(i/isat)²)` normalizada a `iref`; serie con `Ra+Rs`, `La+Ls` y campo igual a armadura.
- **Unidades y dominio:** SI estricto (A, V, Wb, H, Ω, N·m, rad/s, K). Temperaturas en K; `R` corregida por coeficiente térmico.
- **Método numérico:** EDOs integradas por RK4 de paso fijo (RMC-N01); red térmica de dos nodos (RMC-M10).
- **Trazabilidad:** filas M01, M02, M04, F40; `EM-KIRTLEY`; `ME-LYNCH-PARK` ec. (8.102); `CONSOLIDATION` §2–§3.
- **Evidencia:** `tests/test_motors.cpp` (régimen DC, rotor bloqueado, inversión, variantes, balance); E2/E3.
- **Límites:** sin debilitamiento de campo; la saturación de PM/BLDC/PMSM/inducción no está modelada; pérdidas de hierro/mecánicas no alteran las ecuaciones eléctricas.

### RMC-M02 — BLDC trapezoidal
- **Código:** `motors/bldc/bldc_motor.hpp`, `motors/common/transforms.hpp` (`trapezoid_wave`, `bldc_waveforms`).
- **Ecuaciones e hipótesis:** tres fases, `ic = −ia−ib`; FEM trapezoidal de 120° con transiciones de 60° y secuencia cero eliminada; `L_eff = L−M`; `di/dt = (v−v_n−R i−e)/L_eff`; `v_n=(Σv−Σe)/3`; `T=Kt Σ f_k i_k`.
- **Unidades y dominio:** SI; `Kt` y `Ke` son valores de meseta; la conmutación de seis pasos pertenece al controlador.
- **Trazabilidad:** M05, F03; `EM-BLDC-ACC` ecs. (1)–(4).
- **Evidencia:** `tests/test_motors.cpp` (ondas, par, determinismo); `tests/test_power.cpp` (accionamiento BLDC); E2/E3.
- **Límites:** sin saturación magnética; sin lazo de corriente de fase en el controlador (RMC-C05); la FEM trapezoidal es una aproximación declarada.

### RMC-M03 — PMSM SPM/IPM
- **Código:** `motors/pmsm/pmsm_motor.hpp`.
- **Ecuaciones e hipótesis:** rotor dq; `vd = R id + Ld did/dt − ωe Lq iq`; `vq = R iq + Lq diq/dt + ωe(Ld id + λ)`; `T = 1.5 p [λ iq + (Ld−Lq) id iq]`; cobre `1.5 R (id²+iq²)`; Park de amplitud invariante.
- **Unidades y dominio:** SI; `λ` corregido por temperatura; SPM exige `Ld=Lq`; IPM exige `Lq>Ld`.
- **Trazabilidad:** M03, M06, F03; `EM-KIRTLEY` Notes 7 ecs. (17)–(19); `CONSOLIDATION` §3.
- **Evidencia:** `tests/test_motors.cpp` (saliencia y par de reluctancia); `tests/test_control.cpp` (FOC y escalón PMSM); E2/E3.
- **Límites:** sin saturación; sin debilitamiento de campo; pérdidas de hierro no incluidas en las ecuaciones eléctricas.

### RMC-M04 — Inducción jaula/bobinada
- **Código:** `motors/induction/induction_motor.hpp`.
- **Ecuaciones e hipótesis:** estados de flujo `ψds, ψqs, ψdr, ψqr`; rotor referido al estator; marco síncrono arbitrario `θs`; `dψds/dt = vds − Rs ids + ωs ψqs`; `dψqs/dt = vqs − Rs iqs − ωs ψds`; rotor con `(ωs−ωe)`; `T = −1.5 p (ψdr iqr − ψqr idr)`; cobre `1.5 Rs(...)+1.5 Rr(...)`.
- **Unidades y dominio:** SI; rotor referido al estator; matriz flujo-corriente invertida.
- **Trazabilidad:** M07, F03; `EM-KIRTLEY` ch. 10 §3.1; `CONSOLIDATION` §3.
- **Evidencia:** `tests/test_motors.cpp` (secuencia positiva, jaula/bobinado, deslizamiento); `tests/test_control.cpp` (V/f + deslizamiento); E2/E3.
- **Límites:** sin efecto piel, sin saturación de fuga; pérdidas de hierro no incluidas en las ecuaciones; el ángulo de estator se integra en el modelo y en el controlador (RMC-C07).

### RMC-M05 — Síncrona de rotor excitado
- **Código:** `motors/synchronous/synchronous_motor.hpp`.
- **Ecuaciones e hipótesis:** marco del rotor `θr=pθm`; `ψd=Ld id+Lmd if`; `ψq=Lq iq`; `ψf=1.5Lmd id+Lf if`; `dψd/dt=vd−Rs id+ωeψq`; `dψq/dt=vq−Rs iq−ωeψd`; `dψf/dt=vf−Rf if`; `T=1.5p(ψd iq−ψq id)`; cobre `1.5Rs(id²+iq²)+Rf if²`.
- **Unidades y dominio:** SI; sin devanados amortiguadores; `ωe=pωm`.
- **Trazabilidad:** M08, F04; `EM-KIRTLEY` ch. 4 y 9; `CONSOLIDATION` §3.
- **Evidencia:** `tests/test_motors.cpp` (campo/estator, marco del rotor, balance de cobre); `tests/test_control.cpp` (campo y FOC); E2/E3.
- **Límites:** sin amortiguadores (no hay arranque asíncrono autónomo); sin saturación; excitación de campo fija en el controlador (RMC-C08).

### RMC-M06 — Motor paso a paso
- **Código:** `motors/stepper/stepper_motor.hpp`.
- **Ecuaciones e hipótesis:** `Lk=L0+L1 cos(θe−offset)`; `ψk=Lk ik+ψm cos(θe−offset)`; `dik/dt=(vk−R ik−ik dLk/dθ ω−dψm/dθ ω)/Lk`; `T=Σ[0.5ik² dLk/dθ+ik dψm/dθ]−Tdet sin(Nrθ)`; 2 fases con desplazamiento de 90° eléctricos.
- **Unidades y dominio:** SI; modelo gobernado por tensión, no impone secuencia de pasos.
- **Trazabilidad:** M09; `CONSOLIDATION` §3.
- **Evidencia:** `tests/test_motors.cpp` (PM/VR/híbrido, retención, detent); `tests/test_control.cpp` (microstepping, 2 fases, posición); E2/E3.
- **Límites:** sin saturación magnética; pérdida de paso emerge de la dinámica; la fricción seca está regularizada.

### RMC-M07 — SRM con mapa analítico
- **Código:** `motors/srm/srm_motor.hpp`, `motors/srm/flux_map.hpp` (`AnalyticSrmFluxMap`).
- **Ecuaciones e hipótesis:** `ψ=L(θ) isat tanh(i/isat)`; `L(θ)=Lmin+(Lmax−Lmin)(1+cos(Nrθ))/2`; `W'=L isat² log cosh(i/isat)`; `T=∂W'/∂θ`; `log cosh` estable.
- **Unidades y dominio:** SI; aproximación analítica declarada; corriente y ángulo mecánico.
- **Trazabilidad:** M10, M11, F15; `EM-SRM-AUTOMATIKA` ecs. (3)–(5); `M-DLMF` §4.2/§4.28.
- **Evidencia:** `tests/test_motors.cpp` (coenergía, saturación, mapa analítico); `tests/test_control.cpp` (banco SRM); E2/E3.
- **Límites:** mapa virtual, no dato de fabricante; sin validación experimental.

### RMC-M08 — SRM con mapa tabulado
- **Código:** `motors/srm/flux_map.hpp` (`TabulatedFluxMap`).
- **Ecuaciones e hipótesis:** interpolación bilineal de `ψ(i,θ)`; `dψ/di` y `dψ/dθ` numéricos; coenergía por trapecio de 64 pasos; par por diferencia central de coenergía; exige rejilla de corriente estrictamente creciente y ángulo uniforme `[0,2π)`.
- **Trazabilidad:** M11; `M-FNC` §5.2; `EM-SRM-AUTOMATIKA`.
- **Evidencia:** `tests/test_motors.cpp` (mapa tabulado, saturación, fronteras); `tests/test_power.cpp` (accionamiento SRM multifásico); E2/E3.
- **Límites:** no exige `ψ(0,θ)=0`; coste O(64) por par (RMC-N09); derivadas numéricas; sin datos de fabricante.

### RMC-M09 — Mecánica y cargas
- **Código:** `motors/mechanical/mechanical.hpp`.
- **Ecuaciones e hipótesis:** `J_eq dω/dt = Te − T_load − Bω − T_dry tanh(ω/ε)`; `J_eq=J_rotor+J_load/gear²`; cargas constante, lineal, cuadrática, dependiente de posición y par externo; fricción seca regularizada.
- **Unidades y dominio:** SI; `ε` es un parámetro numérico, no una afirmación física.
- **Trazabilidad:** M12, F01, F02, F07, F16, F32, F37, F41; `ME-LYNCH-PARK` §8.9.1 y §5.2; `CONSOLIDATION` §3.
- **Evidencia:** `tests/test_motors.cpp` (inercia, carga, fricción); E2.
- **Límites:** no hay stiction exacta; el lado de referencia de `constant_load_torque`/`external_torque` es ambiguo (RMC-C12, F-21).

### RMC-M10 — Red térmica
- **Código:** `motors/thermal/thermal.hpp`.
- **Ecuaciones e hipótesis:** `Ci dTi/dt = Pi + Σj Gij(Tj−Ti) + Gamb_i(Tamb−Ti)`; 2 o 3 nodos; matriz de conductancias simétrica; capacidades positivas.
- **Trazabilidad:** M13, F05, D04; `TH-DOE-HDBK` vol. 2 ec. (2-6); `CONSOLIDATION` §2.
- **Evidencia:** `tests/test_motors.cpp` (calentamiento DC); E2/E3.
- **Límites:** parámetros agrupados a identificar; sin refrigeración por flujo; sin validación térmica física.

### RMC-M11 — Pérdidas
- **Código:** `motors/common/losses.hpp`.
- **Ecuaciones e hipótesis:** cobre `R i²`; hierro `h|ωe|+e ωe²`; mecánicas `c ω²`.
- **Trazabilidad:** M13; `TH-DOE-HDBK`; `PE-PERREAULT` lec. 16.
- **Evidencia:** `tests/test_motors.cpp` (pérdida térmica, cobre).
- **Límites:** coeficientes virtuales; pérdidas de hierro no realimentan las ecuaciones eléctricas.

### RMC-M12 — Sensores y actuadores emulados
- **Código:** `emulation/sensors/encoder.hpp`, `emulation/sensors/analog_sensor.hpp`, `emulation/actuators/linear_actuator.hpp`, `emulation/actuators/holding_brake.hpp`, `emulation/common/noise.hpp`, `emulation/common/faults.hpp`.
- **Ecuaciones e hipótesis:** encoder incremental con cuentas, cuadratura A/B, índice Z y fallas; sensor analógico con ganancia, offset, ancho de banda de primer orden, ruido determinista y saturación; actuador lineal de primer orden con deadband y límites de carrera; freno de retención con dinámica de acople/liberación y retención estática.
- **Trazabilidad:** E04–E06, E10, A07; `SP-GUBNER` §7; `MT-MT-KTU`; `ME-LYNCH-PARK` §8.9.
- **Evidencia:** `tests/test_emulation.cpp` (sensores, encoder, freno, actuador, suite integrada); E2/E3.
- **Límites:** valores virtuales; sin calibración ni curva NTC/RTD; el ruido es una señal determinista, no un modelo aleatorio.

## 4. Control

### RMC-C01 — Lazo de velocidad B14
- **Código:** `motion/filter.hpp`, `motion/reference.hpp`, `motion/pi.hpp`, `motion/envelope.hpp`, `motion/speed_loop.hpp`.
- **Ecuaciones e hipótesis:** Butterworth de 2.º orden bilineal con prewarping; rampa bidireccional con inversión por cero; PI con anti-windup por recálculo `I += ki e dt + (u_sat−u) dt/Tt`; envolvente de tensión/corriente `I=(V−Keω)/R`; duty `d ∈ [−1,1]`.
- **Trazabilidad:** C03, C04, C05, F40; `CT-ASTROM-MURRAY` §11.3–§11.5 ecs. (11.4), (11.16)–(11.18); `SP-GUBNER` §7; `ME-LYNCH-PARK` §9.2.
- **Evidencia:** `tests/test_motion.cpp` (filtro, PI, rampa, márgenes, escalones, inversión); E2/E3.
- **Límites:** el límite de envolvente se aplica después del PI sin corrección externa (F-04); el límite B15 posterior tampoco corrige el integrador.

### RMC-C02 — Medición M/T
- **Código:** `motion/measurement.hpp`.
- **Ecuaciones e hipótesis:** `n = Δcuentas·60/(CPR·Δt)`; resolución `60/(CPR·Δt)`; ventana 5 ms; obsolescencia 20 ms; estados `Ok`, `NoEdges`, `BelowResolution`, `Stale`, `Invalid`; rechazo por encima de 1.2·ωmax.
- **Trazabilidad:** C01, F30, F38; `MT-MT-KTU`.
- **Evidencia:** `tests/test_motion.cpp` (M/T positivo/negativo, baja resolución, obsolescencia, desconexión); E2/E3.
- **Límites:** la diferencia de cuentas es `int32` (F-14); la reversión dentro de la ventana reduce la velocidad neta.

### RMC-C03 — Política de frenado
- **Código:** `motion/braking.hpp`.
- **Ecuaciones e hipótesis:** `I=(dVbus−Keω)/R`; frenado si `I·ω<0`; modos libre, dinámico, regenerativo; regenerativo solo con absorbedor; `requires_current_limit` si `|I|>Imax`.
- **Trazabilidad:** C04, F32; `PE-RATA` ecs. (1)–(6); `ME-LYNCH-PARK` §8.9.1.
- **Evidencia:** `tests/test_motion.cpp` (absorbedor y flujo de potencia); E2.
- **Límites:** la decisión es informativa; no se actuúa sobre B8 (F-09).

### RMC-C04 — Controlador DC
- **Código:** `control/controller.hpp` (`update_dc`).
- **Ecuaciones e hipótesis:** demanda de par/corriente normalizada; `I=d·Imax`; `d=(I R+Keω)/Vbus`; campo separado `Vf=Ifref·Rf`; shunt `Vf=d·Vbus`.
- **Trazabilidad:** C07, F40; `ME-LYNCH-PARK` ec. (8.102).
- **Evidencia:** `tests/test_control.cpp` (banco DC, límite de corriente); E2/E3.
- **Límites:** el modo par es feedforward de corriente, no lazo de corriente (F-06); la saturación de duty no corrige el PI (F-04).

### RMC-C05 — Conmutación BLDC de seis pasos
- **Código:** `control/modulation.hpp` (`six_step_duties`), `control/controller.hpp` (`update_bldc`).
- **Ecuaciones e hipótesis:** sectores de 60°; una fase alta, una baja, una abierta; amplitud de modulación; inversión por complemento de duties.
- **Trazabilidad:** M05, C08; `EM-BLDC-ACC` ecs. (1)–(4).
- **Evidencia:** `tests/test_control.cpp` (secuencia de 120°); `tests/test_power.cpp` (BLDC); E2/E3.
- **Límites:** sin lazo de corriente de fase; la amplitud es una demanda abierta (F-06).

### RMC-C06 — FOC PMSM, MTPA y SVM
- **Código:** `control/current_loop.hpp`, `control/controller.hpp` (`update_pmsm`, `mtpa_d_current`), `control/modulation.hpp` (`voltage_to_svm`).
- **Ecuaciones e hipótesis:** Clarke/Park; PI dq con desacoplo `−ωe Lq iq`, `+ωe(Ld id+λ)`; MTPA `id=λ/(2(Lq−Ld))−√(λ²/(4(Lq−Ld)²)+iq²)`; límite vectorial de tensión; SVM con índice `|v|/(Vbus/2)` y límite lineal `2/√3`.
- **Trazabilidad:** C06, C08, F23, P08; `EM-KIRTLEY` ch. 7 ecs. (17)–(19); `CT-BONGIORNO` §3.2.4 ecs. (3.38)–(3.41); `PE-PERREAULT` lec. 20 y 23.
- **Evidencia:** `tests/test_control.cpp` (MTPA, FOC, escalón PMSM, límite vectorial, SVM); E2/E3.
- **Límites:** el límite de tensión del lazo (20 V) no coincide con el límite lineal SVM a 24 V (13,856 V) (F-02); sin debilitamiento de campo (F-07); sin límite vectorial de corriente (F-08).

### RMC-C07 — V/f de inducción
- **Código:** `control/controller.hpp` (`update_induction`).
- **Ecuaciones e hipótesis:** `ωe = pωref + k_slip Iref + trim`; `m=boost+(1−boost)min(1,|f|/fnom)`; ángulo de estator integrado; trim PI de velocidad; límite de frecuencia.
- **Trazabilidad:** C09; `EM-KIRTLEY` Notes 10; `CONSOLIDATION` §4.
- **Evidencia:** `tests/test_control.cpp` (V/f, deslizamiento, carga, inversión); E2/E3.
- **Límites:** V/f escalar sin lazo de corriente; el ángulo de estator se integra en controlador y planta (RMC-M04); boost no nulo a velocidad cero.

### RMC-C08 — Síncrona con campo
- **Código:** `control/controller.hpp` (`update_synchronous`).
- **Ecuaciones e hipótesis:** FOC con `id=0`; PI de corriente q; tensión de campo `Vf=Rf Ifref + 0.5e + ∫0.5e dt`, saturada a `[0,Vbus]`; límite de modulación.
- **Trazabilidad:** C10; `EM-KIRTLEY` Notes 9; `CONSOLIDATION` §4.
- **Evidencia:** `tests/test_control.cpp` (campo, carga, posición); `tests/test_motors.cpp` (marco del rotor); E2/E3.
- **Límites:** ganancias de campo fijas (0,5; 0,5), no configurables; no usa `field_valid`; sin debilitamiento de campo (F-07).

### RMC-C09 — Microstepping de paso a paso
- **Código:** `control/controller.hpp` (`update_stepper`), `control/modulation.hpp` (`stepper_phase_duties`).
- **Ecuaciones e hipótesis:** corriente sinusoidal `I cos(θe−offset)` con PI por fase; PM/híbrido con amplitud constante y ángulo de par `asin(demand)`; VR unipolar con media onda de inductancia creciente y amplitud `√|demand|·Imax`.
- **Trazabilidad:** C11; `CONSOLIDATION` §4.
- **Evidencia:** `tests/test_control.cpp` (microstepping, 2 fases, inversión, posición); E2/E3.
- **Límites:** sin saturación; sin feedforward de tensión; la posición depende de la realimentación.

### RMC-C10 — Conmutación SRM
- **Código:** `control/controller.hpp` (`update_srm`), `control/modulation.hpp` (`srm_phase_active`).
- **Ecuaciones e hipótesis:** ventana `[π,1.95π]` de inductancia creciente; excitación por ángulo; corte por histéresis `Iref+Δ`; inversión por reordenamiento de fases.
- **Trazabilidad:** C11; `EM-SRM-AUTOMATIKA`; `CONSOLIDATION` §4.
- **Evidencia:** `tests/test_control.cpp` (SRM, carga, inversión); E2/E3.
- **Límites:** histéresis unilateral (F-13); ventana fija independiente de velocidad; sin lazo de corriente promedio.

### RMC-C11 — Perfil de posición
- **Código:** `control/position_profile.hpp`.
- **Ecuaciones e hipótesis:** perfil trapezoidal con límite de velocidad y aceleración/deceleración; `stopping_distance=v²/(2a_dec)`; sin sobreimpulso por límite `max_step=distance/dt`.
- **Trazabilidad:** C05; `ME-LYNCH-PARK` §9.2.2 ecs. (9.14)–(9.24).
- **Evidencia:** `tests/test_control.cpp` (posición sin sobreimpulso); E2/E3.
- **Límites:** sin límite de jerk (F-23); la saturación de paso puede introducir cambios bruscos de velocidad.

### RMC-C12 — Grupo multieje
- **Código:** `integration/multi_axis.hpp`.
- **Ecuaciones e hipótesis:** `ref_i=offset_i+ratio_i·master`; error de seguimiento `pos−pos_ref`; parada del grupo ante falla; límite de velocidad engranada.
- **Trazabilidad:** C12; `ME-LYNCH-PARK` §8.9.1.
- **Evidencia:** `tests/test_control.cpp` (movimiento coordinado, falla); `tests/test_integration_link.cpp` (engranaje, offset, carga); E2/E3.
- **Límites:** solo engranaje electrónico; sin interpolación cinemática ni cinemática de robot.

## 5. Estabilidad, robustez y supervisión

### RMC-S01 — Márgenes continuos B14
- **Código:** `tests/test_motion.cpp` (`stability_margins_meet_approved_thresholds`), cálculo sobre `open_loop(ω)`.
- **Evidencia:** margen de fase 61,6° y ganancia 11,3 dB en el perfil aprobado; umbrales ≥45° y ≥6 dB; E2/E3.
- **Límites:** análisis lineal de un punto de operación; no cubre saturación, fricción ni retardo físico.

### RMC-S02 — Estabilidad discreta de sintonización
- **Código:** `api/tuning_engine.py` (`margins`, `_poly_roots`).
- **Ecuaciones e hipótesis:** lazo PI(D) con planta ZOH `b z^{-d}/(z−a)`; polinomio característico; radio espectral; cruces de ganancia y fase; márgenes discretos.
- **Trazabilidad:** C03, T02, T03; `M-FNC` §3.2/§6.2; `CT-ASTROM-MURRAY` §10.3.
- **Evidencia:** `api/tests/test_engineering_tuning.py` (según el repositorio); E2.
- **Límites:** sin saturación; el retardo es entero; la simulación usa una ley de anti-windup distinta del runtime (F-19).

### RMC-S03 — Anti-windup
- **Código:** `motion/pi.hpp` (`update`, `apply_external_limit`), `control/current_loop.hpp`, `motion/speed_loop.hpp`.
- **Ecuaciones e hipótesis:** recálculo `I += (u_sat−u)dt/Tt`; corrección vectorial dq; límite escalar.
- **Trazabilidad:** C03, C06; `CT-ASTROM-MURRAY` ecs. (11.16)–(11.18); `CT-BONGIORNO` ecs. (3.38)–(3.41).
- **Evidencia:** `tests/test_motion.cpp` (anti-windup); `tests/test_control.cpp` (límite vectorial dq); E2.
- **Límites:** no cubre límites externos de envolvente, B15 ni SVM (F-02, F-04).

### RMC-S04 — Guarda de familia
- **Código:** `protection/family_guard.hpp`.
- **Ecuaciones e hipótesis:** media móvil de `|i|` por fase; pérdida de fase `min<0.1·max`; desequilibrio `max|i−mean|>0.8·mean`; sobrevelocidad; pérdida de campo; pérdida de paso por error de seguimiento; confirmación 100 ms.
- **Trazabilidad:** C13/C17 (filas E, sin edición normativa); `AGENTS.md` §8.
- **Evidencia:** `tests/test_protection.cpp` (desequilibrio, pérdida de fase, sobrevelocidad); `tests/test_control.cpp` (pérdida de paso, carga excesiva); E2/E3.
- **Límites:** la "RMS" es media absoluta (F-18); el reset no verifica la persistencia de la falla (F-03).

### RMC-S05 — Supervisor de protecciones B15
- **Código:** `protection/supervisor.hpp`, `protection/limits.hpp`.
- **Ecuaciones e hipótesis:** umbrales de corriente, tensión, temperatura, bloqueo, pérdida de carga, aceleración, inversión, realimentación, potencia; temporizadores; histéresis; parada controlada/inmediata; confirmación de parada.
- **Trazabilidad:** C13, C14, C17, C18 (filas E); `AGENTS.md` §8; `CONSOLIDATION` §4.
- **Evidencia:** `tests/test_protection.cpp` (sobrecorriente, tensión, térmica, bloqueo, parada, reset, límite preventivo); E2/E3.
- **Límites:** umbrales virtuales, no normativos; el detector de pérdida de potencia por derivada es sensible a escalones de carga (F-15); no hay funciones de seguridad certificadas.

### RMC-S06 — Máquina de estados y arbitraje
- **Código:** `state/state_machine.hpp`, `state/command.hpp`, `integration/family_bench.hpp`.
- **Ecuaciones e hipótesis:** estados Boot/SelfTest/Disabled/Ready/Enabled/Running/Stopping/Fault/Recovery; comandos autorizados, prioridad, secuencia; parada confirmada por velocidad y realimentación.
- **Trazabilidad:** C18 (E); `ST-IEC61131-3` (familia sin edición); `AGENTS.md` §8.
- **Evidencia:** `tests/test_state.cpp`, `tests/test_control.cpp` (falla y latch), `tests/test_protection.cpp` (parada); E2/E3.
- **Límites:** sin conformidad IEC 61131-3/61508/61800; sin análisis de riesgos cuantitativo.

### RMC-S07 — Determinismo
- **Código:** `sim/simulation_engine.hpp`, `sim/scheduler.hpp`, `sim/event_queue.hpp`.
- **Ecuaciones e hipótesis:** tiempo entero en ns; paso fijo; orden eventos → tareas → RK4; semilla; SHA-256 de captura.
- **Trazabilidad:** N02, N03; `M-FNC` §6.2; `TC-FIPS180-4` §6.2.2.
- **Evidencia:** `tests/test_simulation.cpp` (repetibilidad bit a bit, orden, reset); `tests/test_control.cpp` (determinismo); E2/E3.
- **Límites:** el determinismo virtual no demuestra plazos ni jitter físicos.

## 6. Métodos numéricos

### RMC-N01 — RK4 de paso fijo
- **Código:** `sim/rk4.hpp`.
- **Ecuaciones e hipótesis:** `k1..k4`; `u_{i+1}=u_i+(h/6)(k1+2k2+2k3+k4)`; orden 4 para EDO suave no rígida.
- **Trazabilidad:** N01; `M-FNC` def. 6.4.2, ec. (6.4.14).
- **Evidencia:** `tests/test_simulation.cpp` (solución analítica, orden 4); E2.
- **Límites:** sin control adaptativo; sistemas rígidos o conmutados exigen paso menor; no hay estimación de error local.

### RMC-N02 — Tiempo y planificación
- **Código:** `sim/time.hpp`, `sim/scheduler.hpp`.
- **Ecuaciones e hipótesis:** tiempo entero; `next_due += period`; periodos y offsets múltiplos del paso; orden `(prioridad, registro)`.
- **Trazabilidad:** N03; `M-FNC` §6.2.
- **Evidencia:** `tests/test_simulation.cpp` (multirritmo, orden, alineación); E2.
- **Límites:** no hay planificación de prioridades físicas ni análisis de respuesta temporal.

### RMC-N03 — Cola de eventos
- **Código:** `sim/event_queue.hpp`.
- **Ecuaciones e hipótesis:** orden `(tiempo, prioridad, secuencia)`; eventos one-shot; alineación al paso.
- **Evidencia:** `tests/test_simulation.cpp` (orden determinista); E2.

### RMC-N04 — Filtro Butterworth
- **Código:** `motion/filter.hpp`.
- **Ecuaciones e hipótesis:** bilineal `s=2(z−1)/(T(z+1))`; prewarping `k=tan(π fc T)`; coeficientes biquad; estabilidad para `fc<fs/2`.
- **Trazabilidad:** C02; `SP-GUBNER` §7.1 ec. (7.2), §7.3 ecs. (7.7)–(7.11).
- **Evidencia:** `tests/test_motion.cpp` (fase a 43 rad/s, respuesta); E2.
- **Límites:** el filtro introduce fase; no hay compensación de retardo.

### RMC-N05 — Interpolación y derivadas del mapa SRM
- **Código:** `motors/srm/flux_map.hpp` (`TabulatedFluxMap`).
- **Ecuaciones e hipótesis:** bilineal; diferencias centrales/laterales; coenergía trapezoidal de 64 pasos.
- **Trazabilidad:** M11; `M-FNC` §5.2; `M-DLMF` §3.3.
- **Evidencia:** `tests/test_motors.cpp` (mapa tabulado, fronteras); E2.
- **Límites:** coste y precisión (F-12).

### RMC-N06 — Aritmética decimal en herramientas
- **Código:** `api/tuning_engine.py`, `api/sizing_engine.py`.
- **Ecuaciones e hipótesis:** `Decimal` para entradas y resultados; `math` para raíces y simulación; cuantización a 6 decimales en la presentación.
- **Trazabilidad:** F08, F13; `MT-JCGM100` §5.1.2 ec. (10), §5.2.2 ec. (13); `MT-NIST-SP811` cap. 7.
- **Evidencia:** `api/tests/test_engineering_tuning.py`, `test_engineering_sizing.py`; E2.
- **Límites:** las raíces y la simulación usan `float`; la incertidumbre se propaga solo en el modelo identificado.

### RMC-N07 — Validación de pasos de conmutación
- **Código:** `power/common/modulation.hpp` (`SwitchingParameters::validate_step`), integraciones B8.
- **Ecuaciones e hipótesis:** `h ≤ 1/(fsw·Nmuestras)`; `h ≤ t_dead`; `h ≤ τ/5` en fuente-enlace.
- **Trazabilidad:** P04, P07; `PE-PERREAULT` lec. 20.
- **Evidencia:** `tests/test_power.cpp` (resolución de conmutación, convergencia PWM); E2.
- **Límites:** el promediado no resuelve rizado; la conmutación explícita exige pasos de 1 µs o menores.

### RMC-N08 — Estabilidad numérica del motor
- **Código:** `sim/rk4.hpp`, modelos B7, `integration/family_bench.hpp`.
- **Ecuaciones e hipótesis:** paso fijo; el motor y la etapa comparten paso; no hay subpaso por subsistema.
- **Evidencia:** `tests/test_power.cpp` (convergencia con el paso); E2/E3.
- **Límites:** no hay análisis de rigidez por familia; el paso de 5 µs es una elección de banco, no un límite validado.

### RMC-N09 — Coste del mapa SRM tabulado
- **Código:** `motors/srm/flux_map.hpp` (`coenergy`, `torque`).
- **Ecuaciones e hipótesis:** 64 pasos de trapecio por coenergía; dos coenergías por par; derivadas por diferencias.
- **Evidencia:** E1; no hay perfilado registrado.
- **Límites:** en un paso RK4 de 5 µs y 3 fases, el orden de magnitud es ~1,6×10³ interpolaciones por paso (≈3×10⁸ s⁻¹), no apto para tiempo real sin perfilado o precomputación.

## 7. Electrónica de potencia

### RMC-P01 — Fuentes DC/AC
- **Código:** `power/sources/sources.hpp`.
- **Ecuaciones e hipótesis:** fuente ideal/no ideal con resistencia serie, límite de corriente y foldback; AC monofásica/trifásica con amplitud, frecuencia, fase, impedancia, huecos.
- **Trazabilidad:** P01; `PE-PERREAULT` lecs. 5–8.
- **Evidencia:** `tests/test_power.cpp`; E2/E3.

### RMC-P02 — Rectificadores
- **Código:** `power/rectifiers/rectifier.hpp`.
- **Ecuaciones e hipótesis:** promediado `Vpk/π`, `2Vpk/π`, `3√3Vpk/π`; controlado `cos α`; explícito con diodos y resistencia de fuente; rizado `Idc/(frizado Cbus)`.
- **Trazabilidad:** P02, P11; `PE-PERREAULT`.
- **Evidencia:** `tests/test_power.cpp`; E2/E3.
- **Límites:** sin inductancia de conmutación ni recuperación inversa dinámica; controlado explícito no implementado.

### RMC-P03 — Enlace DC
- **Código:** `power/dc_link/dc_link.hpp`.
- **Ecuaciones e hipótesis:** `C dVc/dt = i_in − i_load − i_bleed`; ESR; `Vt = Vc + ESR·ic`; energía `½CV²`; banco serie/paralelo; sangrado.
- **Trazabilidad:** P03, P04; `PE-PERREAULT` lec. 20.
- **Evidencia:** `tests/test_power.cpp` (carga/descarga, ESR, banco, precharge); E2/E3.

### RMC-P04 — Convertidores DC-DC
- **Código:** `power/converters/dc_dc.hpp`.
- **Ecuaciones e hipótesis:** buck `L di/dt=dVin−Vout−caídas`; boost `Vin−(1−d)Vout−caídas`; buck-boost; DCM en no síncronos; bidireccional síncrono.
- **Trazabilidad:** P05, P06; `PE-PERREAULT` lecs. 5–8.
- **Evidencia:** `tests/test_power.cpp` (buck/boost, DCM, pérdidas, balance); E2/E3.

### RMC-P05 — Puente H
- **Código:** `power/h_bridges/h_bridge.hpp`.
- **Ecuaciones e hipótesis:** cuatro cuadrantes; promediado con corrección de dead time; explícito con portadora; rueda libre; pérdidas.
- **Trazabilidad:** P07, P08; `PE-PERREAULT` lec. 17 y 23.
- **Evidencia:** `tests/test_power.cpp` (cuatro cuadrantes, dead time, PWM explícito); E2/E3.

### RMC-P06 — Inversor trifásico
- **Código:** `power/inverters/inverter.hpp`, `power/common/modulation.hpp`.
- **Ecuaciones e hipótesis:** seis interruptores y diodos; SPWM/SVPWM; dead time; `v=d·Vbus` por media rama; límite lineal `Vbus/√3`; secuencia cero eliminada.
- **Trazabilidad:** P08, F23; `PE-PERREAULT` lec. 20 y 23.
- **Evidencia:** `tests/test_power.cpp` (SPWM/SVPWM, secuencia, dead time, balance, freewheel); E2/E3.
- **Límites:** sin sobremodulación; el límite es circular/lineal, no el hexágono completo.

### RMC-P07 — Puente multifásico
- **Código:** `power/inverters/multiphase_bridge.hpp`.
- **Ecuaciones e hipótesis:** 2–8 fases; medio puente o puente completo; SRM y paso a paso.
- **Trazabilidad:** P09; `EM-SRM-AUTOMATIKA`.
- **Evidencia:** `tests/test_power.cpp` (paso a paso, SRM); E2/E3.

### RMC-P08 — Frenado y regeneración
- **Código:** `power/braking/braking.hpp`, `power/integration/dc_motor_drive.hpp`, `three_phase_drive.hpp`.
- **Ecuaciones e hipótesis:** rueda libre; resistencia dinámica; chopper proporcional; regeneración; `PRb=D·Ppeak`; `RB=Vbus²/Ppeak`.
- **Trazabilidad:** P10; `PE-RATA` ecs. (1)–(6).
- **Evidencia:** `tests/test_power.cpp` (chopper, absorción, sobretensión); E2/E3.
- **Límites:** la política B14 no se conecta al accionamiento (F-09); el chopper no es una protección B15.

### RMC-P09 — Fallas eléctricas
- **Código:** `power/faults/faults.hpp`, `power/common/leg.hpp`, integraciones.
- **Ecuaciones e hipótesis:** interruptor abierto/cerrado, diodo abierto, pérdida de fase, cortocircuito de rama, pérdida de alimentación; detección por umbral expuesta, sin respuesta.
- **Trazabilidad:** P06, F25, F26, F36.
- **Evidencia:** `tests/test_power.cpp` (fallas, pérdida de fase, cortocircuito, sobrecorriente); E2/E3.
- **Límites:** la pérdida de fase en B7 no fuerza a cero la corriente interna; el residual energético se documenta.

### RMC-P10 — Acoplamiento fuente-enlace-accionamiento
- **Código:** `power/integration/three_phase_drive.hpp`, `dc_motor_drive.hpp`, `multiphase_drive.hpp`, `motor_adapter.hpp`.
- **Ecuaciones e hipótesis:** resolución algebraica de fuente/enlace; iteración de punto fijo en DC-DC; balance de potencia y residual instantáneo.
- **Trazabilidad:** P11, F12, H03; `PE-PERREAULT` lec. 21.
- **Evidencia:** `tests/test_power.cpp` (integración con siete familias, balance, determinismo); E2/E3.
- **Límites:** el residual no es nulo con discontinuidades no resueltas; no hay validación de dispositivo.

## 8. Estimación, adquisición y filtrado

### RMC-E01 — Encoder incremental
- **Código:** `emulation/sensors/encoder.hpp`.
- **Ecuaciones e hipótesis:** `dcount/dt = ω·CPR/(2π)`; posición `count·2π/CPR`; cuadratura; índice Z; fallas de desconexión, bloqueo, pérdida A/B, índice.
- **Trazabilidad:** E04, E06; `MT-MT-KTU`; `ME-LYNCH-PARK` §3.3.
- **Evidencia:** `tests/test_emulation.cpp`; E2/E3.
- **Límites:** cuantización; la ventana de índice exige paso resoluble.

### RMC-E02 — Sensor analógico
- **Código:** `emulation/sensors/analog_sensor.hpp`.
- **Ecuaciones e hipótesis:** primer orden `dx/dt=2πfb(x_target−x)`; ganancia/offset; ruido determinista; saturación; fallas de desconexión, bloqueo, ganancia, offset, ruido, fuera de rango.
- **Trazabilidad:** E05, E10; `SP-GUBNER` §7.
- **Evidencia:** `tests/test_emulation.cpp`; E2/E3.
- **Límites:** el ruido no es aleatorio; no hay curva de sensor real.

### RMC-E03 — Salud de sensores
- **Código:** `protection/sensor_health.hpp`.
- **Ecuaciones e hipótesis:** frescura, timeout, coherencia de corriente con el modelo DC, plausibilidad de envolvente, tasa de cambio; `SampleStatus`.
- **Trazabilidad:** C13, E09 (E); `AGENTS.md` §8.
- **Evidencia:** `tests/test_protection.cpp` (frescura, coherencia, constante, temperatura obsoleta); E2.
- **Límites:** la coherencia usa parámetros DC; no hay redundancia ni modelo térmico independiente.

### RMC-E04 — Medición M/T
- **Código:** `motion/measurement.hpp`.
- **Trazabilidad:** C01, F30, F38; `MT-MT-KTU`.
- **Evidencia:** `tests/test_motion.cpp`; E2/E3.
- **Límites:** F-14.

### RMC-E05 — Filtro de velocidad
- **Código:** `motion/filter.hpp`, `control/controller.hpp` (filtro de primer orden para paso a paso/SRM).
- **Trazabilidad:** C02; `SP-GUBNER`.
- **Evidencia:** `tests/test_motion.cpp`; E2.
- **Límites:** fase y retardo; no hay observador.

### RMC-E06 — Incertidumbre y calibración
- **Código:** `api/tuning_engine.py` (covarianza y delta method), `api/sizing_engine.py` (sensibilidad).
- **Trazabilidad:** F08, D06; `MT-JCGM100`; `MT-JCGM106`.
- **Evidencia:** `api/tests/test_engineering_tuning.py`, `test_engineering_sizing.py`; E2.
- **Límites:** cobertura 1σ; no hay calibración experimental ni trazabilidad metrológica.

### RMC-E07 — Observadores de estado
- **Código:** no existe un observador de estados, flujo, par o sensorless. El "observador" de B12 es un callback de escenario (`scenarios/runner.hpp`), no un estimador.
- **Trazabilidad:** ausencia; no hay fila científica que la respalde.
- **Evidencia:** E1.
- **Límites:** capacidad ausente, no defecto demostrado.

## 9. Trayectorias

### RMC-T01 — Rampa de velocidad
- **Código:** `motion/reference.hpp`.
- **Ecuaciones e hipótesis:** rampa bidireccional; inversión por cero; límite por envolvente; `rate` de aceleración/deceleración.
- **Trazabilidad:** C04, C05; `ME-LYNCH-PARK` §9.2.
- **Evidencia:** `tests/test_motion.cpp`; E2/E3.

### RMC-T02 — Perfil trapezoidal de posición
- **Código:** `control/position_profile.hpp`.
- **Trazabilidad:** C05; `ME-LYNCH-PARK` ecs. (9.14)–(9.24).
- **Evidencia:** `tests/test_control.cpp`; E2/E3.
- **Límites:** sin jerk (F-23).

### RMC-T03 — Inversión y cruce por cero
- **Código:** `motion/reference.hpp`, `motion/speed_loop.hpp`.
- **Evidencia:** `tests/test_motion.cpp` (inversión); E2/E3.

### RMC-T04 — Restricciones cinemáticas/dinámicas
- **Código:** `motion/envelope.hpp`, `control/position_profile.hpp`.
- **Ecuaciones e hipótesis:** límites de velocidad, aceleración, deceleración y duty; no hay límite de jerk, sacudida ni esfuerzo.
- **Trazabilidad:** C04, C05, F41; `ME-LYNCH-PARK` §8.9.1.
- **Límites:** envolvente DC; no generaliza a todas las familias.

### RMC-T05 — Trayectorias multieje
- **Código:** `integration/multi_axis.hpp`.
- **Ecuaciones e hipótesis:** engranaje electrónico `ratio/offset`; no hay interpolación cartesiana, cinemática inversa ni planificación de caminos.
- **Trazabilidad:** C12; `ME-LYNCH-PARK` §8.9.1.
- **Evidencia:** `tests/test_control.cpp`, `tests/test_integration_link.cpp`; E2/E3.
- **Límites:** ausencia de planificación de trayectorias multieje.

## 10. Firmware, comunicaciones y determinismo

### RMC-F01 — Tarea de control de firmware
- **Código:** `include/controlcore/firmware/control_task.hpp` (`FirmwareControl`).
- **Ecuaciones e hipótesis:** periodo de scan; `duty` DC; dirección; lectura de encoder; velocidad por delta/Δt; habilitación.
- **Trazabilidad:** X05, X08 (E); `ST-IEC61131-3` (familia sin edición).
- **Evidencia:** `tests/test_firmware.cpp`; E2.
- **Límites:** solo DC; el perfil de producción no está activado; F-01, F-17.

### RMC-F02 — Motor de scan
- **Código:** `include/controlcore/firmware/scan_engine.hpp`.
- **Ecuaciones e hipótesis:** watchdog; palabra de comando; referencia x10; latch de estado seguro; clearing solo por nuevo comando.
- **Trazabilidad:** X05, X08, X10 (E); `ST-MODBUS` V1.1b3 (consulta).
- **Evidencia:** `tests/test_firmware.cpp`; E2.
- **Límites:** no hay sincronización de ciclo distribuido.

### RMC-F03 — Gobierno de transporte
- **Código:** `include/controlcore/firmware/transport_governor.hpp`.
- **Ecuaciones e hipótesis:** actividad por cambio de comando/referencia/heartbeat; timeout; falla latch; nuevo comando la limpia.
- **Trazabilidad:** X05, X08 (E); `ST-MODBUS`, `ST-OPCUA`, `ST-PROFINET`.
- **Evidencia:** `tests/test_firmware.cpp`, `tests/test_integration_link.cpp`; E2/E3.

### RMC-F04 — HAL de firmware
- **Código:** `include/controlcore/firmware/host_hal.hpp`, `hal/hardware.hpp`, `include/controlcore/firmware/hardware_profile.hpp`.
- **Ecuaciones e hipótesis:** ADC, PWM, líneas digitales, encoder, red; perfiles de hardware y validación de conflictos.
- **Trazabilidad:** E09 (E); `ST-IEC61131-3`.
- **Evidencia:** `tests/test_firmware.cpp`; E2.
- **Límites:** sin validación eléctrica ni EMC.

### RMC-F05 — Integración firmware–control
- **Código:** `include/controlcore/firmware/runtime.hpp`, `include/controlcore/firmware/control_task.hpp`.
- **Ecuaciones e hipótesis:** scan, safe state, watchdog, persistencia, comando; `FirmwareControl` mapea `DriveOutput` a un puente único.
- **Trazabilidad:** X08 (E); `ST-IEC61131-3`.
- **Evidencia:** `tests/test_firmware.cpp`; E2.
- **Límites:** multi-fase no soportado; F-01.

### RMC-F06 — Determinismo temporal
- **Código:** `sim/simulation_engine.hpp`, `include/controlcore/firmware/runtime.hpp`, `core/executor.hpp`.
- **Evidencia:** `tests/test_simulation.cpp`, `tests/test_firmware.cpp`; E2/E3.
- **Límites:** no hay medición de jitter físico.

## 11. Integración completa

### RMC-I01 — Tarea de movimiento B14
- **Código:** `integration/motion_task.hpp`.
- **Función:** encoder → M/T → filtro → rampa → PI → envolvente → PWM; política de frenado informativa.
- **Evidencia:** `tests/test_motion.cpp`; E2/E3.
- **Límites:** F-09; la tarea no habilita potencia.

### RMC-I02 — Tarea supervisada B14/B15
- **Código:** `integration/supervised_motion_task.hpp`.
- **Función:** movimiento + supervisor + adquisición + límite de duty + parada + disable verificado.
- **Evidencia:** `tests/test_protection.cpp`; E2/E3.
- **Límites:** F-04, F-16; la adquisición inicia un solo canal.

### RMC-I03 — Banco multifamilia B14-002
- **Código:** `integration/family_bench.hpp`.
- **Función:** planta B7 + etapa B8 + controlador + B15 + guarda + B16 + diagnóstico; 7 familias/16 variantes.
- **Evidencia:** `tests/test_control.cpp`, `tests/test_family_runtime.cpp`; E2/E3.
- **Límites:** F-20; sin hardware.

### RMC-I04 — Grupo multieje
- **Código:** `integration/multi_axis.hpp`.
- **Evidencia:** `tests/test_control.cpp`, `tests/test_integration_link.cpp`; E2/E3.
- **Límites:** solo engranaje.

### RMC-I05 — Enlace de plataforma / HIL
- **Código:** `integration/platform_device_link.hpp`, `integration/device_backend.hpp`, `integration/virtual_hal.hpp`.
- **Evidencia:** `tests/test_integration_link.cpp`; E2/E3.
- **Límites:** HIL no ejecutado; backend físico no disponible.

### RMC-I06 — Runtime API
- **Código:** `include/controlcore/api/family_runtime.hpp`, `api/service.py`, `api/main.py`.
- **Función:** catálogo, comandos, telemetría, configuración, persistencia, informes.
- **Evidencia:** `api/tests/`; E2.
- **Límites:** no es un controlador de tiempo real; la telemetría no tiene autoridad de control.

### RMC-I07 — UI y reportes
- **Código:** `ui/src/`, `api/report_engine.py`.
- **Función:** supervisión, comandos por API, reportes; evidencia visual.
- **Evidencia:** `ui/src/__tests__/`, `ui/e2e/`; E2.
- **Límites:** no sustituye validación de control.

## 12. Herramientas de ingeniería

### RMC-G01 — Dimensionamiento
- **Código:** `api/sizing_engine.py`.
- **Ecuaciones e hipótesis:** inercia reflejada; aceleración; par; potencia; RMS de par; frenado; pérdida de transmisión por cuadrante; térmica RC de ciclo; pérdida de cobre en retención; sensibilidad.
- **Trazabilidad:** D01–D06, F05, F07, F09, F21, F41; `ME-LYNCH-PARK` §8.9.1; `M-FNC` §3.2; `MT-JCGM100`.
- **Evidencia:** `api/tests/test_engineering_sizing.py`; E2.
- **Límites:** F-11; catálogo B22 fijo; no es un modelo físico validado.

### RMC-G02 — Identificación
- **Código:** `api/tuning_engine.py` (`identify`).
- **Ecuaciones e hipótesis:** ARX de primer orden `y[k]=a y[k−1]+b u[k−1]+c`; MCO; covarianza; delta method; train/test.
- **Trazabilidad:** T01; `M-FNC` §3.2; `MT-JCGM100`.
- **Evidencia:** `api/tests/test_engineering_tuning.py`; E2.
- **Límites:** solo primer orden; sin validación de estructura; `c` no se reporta como sesgo.

### RMC-G03 — Sintonización
- **Código:** `api/tuning_engine.py` (`tune`, `margins`, `_simulate`).
- **Ecuaciones e hipótesis:** IMC inicial; búsqueda coordenada acotada; simulación ZOH; márgenes discretos; restricciones de sobreimpulso/asentamiento; perturbación.
- **Trazabilidad:** T02, T03; `CT-ASTROM-MURRAY`; `M-FNC` §6.2.
- **Evidencia:** `api/tests/test_engineering_tuning.py`; E2.
- **Límites:** F-10, F-19.

### RMC-G04 — Informes de ingeniería
- **Código:** `api/report_engine.py`, `api/report_export.py`.
- **Función:** informes deterministas, CSV/PDF, identidad y hash.
- **Trazabilidad:** H09, H11 (F); `TC-FIPS180-4`.
- **Evidencia:** `api/tests/test_reports.py`, `ui`; E2.
- **Límites:** la veracidad depende de los resultados de G01/G03.

### RMC-G05 — Persistencia y auditoría
- **Código:** `api/engineering_store.py`, `api/engineering_contract.py`, `api/persistence.py`.
- **Función:** revisiones, hash, autorización, auditoría, PostgreSQL.
- **Trazabilidad:** V (Fundamento V); `TC-POSTGRES18`.
- **Evidencia:** `api/tests/test_engineering_postgres.py`, `test_postgres_api.py`; E2.
- **Límites:** no se declara rendimiento AWS ni recuperación entre servidores.

## 13. Evidencia de validación existente

| Bloque | Evidencia registrada | Nivel máximo |
| --- | --- | --- |
| B6 | 13 casos/53 comprobaciones; RK4, determinismo, orden | E2 |
| B7 | 16 casos/117 comprobaciones; siete familias y variantes | E2 |
| B8 | 29 casos/177 comprobaciones; fuentes, convertidores, inversores, fallas | E2 |
| B9 | 15 casos/110 comprobaciones; sensores, cargas, actuadores | E2 |
| B14 | 7 casos/61 comprobaciones; lazo, márgenes, inversión, M/T | E2/E3 |
| B14-002 | 24 casos/111 comprobaciones de control; 6/102 de runtime de familia | E2/E3 |
| B15 | `tests/test_protection.cpp` (20 casos listados) | E2/E3 |
| B16 | `tests/test_state.cpp` | E2 |
| B24 | `tests/test_firmware.cpp` (11 casos) | E2 |
| B39–B47 | API/UI/PostgreSQL y Playwright | E2 |

**Conclusión de evidencia:** el repositorio acredita corrección de software y simulación determinista; no acredita HIL, banco físico, EMC, térmica real, seguridad funcional ni operación industrial. Las cifras de pruebas se toman de la documentación existente; no se reejecutaron.

## 14. Ausencias de capacidad (no defectos)

Se registran como ausencias, no como hallazgos demostrados:

1. Observador de estados/flujo/par y control sensorless (RMC-E07).
2. Debilitamiento de campo y operación sobre la velocidad base (RMC-C06, RMC-C08).
3. Lazo de corriente de fase en BLDC y lazo de corriente DC en modo par (RMC-C04, RMC-C05).
4. Límite vectorial de corriente y priorización id/iq (RMC-C06).
5. Actuación de los modos de frenado B14 sobre B8 (RMC-C03, RMC-P08).
6. Perfil de posición con jerk limitado / S-curve (RMC-C11).
7. Interpolación cartesiana, cinemática inversa y planificación multieje (RMC-T05).
8. Sincronización de ciclo distribuido (EtherCAT/PROFINET IRT) y marcas de tiempo de hardware (RMC-F02, RMC-F06).
9. Funciones de seguridad STO/SS1 y análisis PL/SIL (RMC-S05, RMC-S06).
10. Validación física, térmica, EMC y de seguridad (todos los bloques).

Estas ausencias limitan la aptitud industrial, pero no se declaran defectos mientras no exista un requisito aprobado que las exija.

## 15. Limitaciones del inventario

- La inspección es estática; no se ejecutaron pruebas dinámicas ni se midió jitter, latencia o rendimiento.
- No se dispone de datos de fabricante, mapas SRM reales, curvas térmicas ni parámetros identificados.
- Las filas `E` de `TRACEABILITY.md` (F24, F29, F39, C13–C18, E09, X08, X10) impiden declarar conformidad normativa.
- El inventario no sustituye la revisión de arquitectura ni la aceptación de makeAutomatic.
