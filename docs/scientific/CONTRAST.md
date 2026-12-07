# Contraste científico documental IV-D.2-R

**Fecha:** 2026-12-07 · **Base:** `c8be57d` · **Alcance:** exclusivamente documental y bibliográfico. No se modificó código de producción ni se ejecutaron pruebas.

## 1. Método

Para cada formulación implementada se siguió la cadena **referencia específica verificada → formulación científica → derivación → símbolo de implementación → conclusión**. Se consultó el texto de las fuentes abiertas autorizadas, no sólo metadatos. Las obras comerciales y las normas sin texto accesible se registran como impedimento; no se sustituyen por conocimiento interno.

Estados usados en `TRACEABILITY.md`:

| Estado | Significado |
| --- | --- |
| A | Contrastada y conforme: referencia específica y derivación concordante. |
| B | Contrastada con discrepancias: la referencia existe y la implementación diverge en un punto demostrado. |
| C | Parcialmente contrastada: algún componente tiene cita específica y otro queda pendiente. |
| D | Sin respaldo autorizado suficiente: no hay texto autorizado que fije la formulación. |
| E | Fuente indispensable inaccesible: la formulación depende de una norma u obra sin edición/texto registrado. |
| F | No aplicable: comportamiento de software o presentación, sin formulación científica contrastable. |

## 2. Fuentes efectivamente consultadas

Las copias incorporadas al repositorio son sólo de dominio público o con licencia de redistribución. Las notas MIT, el libro de Åström–Murray, *Modern Robotics*, *FNC*, SI y JCGM se consultaron externamente y no se copian por licencia.

| Fuente | Versión / URL consultada | Acceso | SHA-256 (completo en `sources/CONSULTED.md`) | Secciones leídas |
| --- | --- | --- | --- | --- |
| `EM-KIRTLEY` | MIT 6.685, otoño 2013, Class Notes 2–10 | 2026-12-07, OCW | `cec160…6e39` (ch4), `e8968c…37be` (ch6), `5996ea…d8f9` (ch7), `9ecd9e…cc3c` (ch9), `8afed2…e927` (ch10) | Ch. 6 §1; ch. 7 §3.2; ch. 9 §3; ch. 10 §3.1; ch. 4 §4–5; ch. 2 §3 |
| `PE-PERREAULT` | MIT 6.622, primavera 2023, Lectures 5–8, 15–17, 20, 23 | 2026-12-07, OCW | `60c987…e0a3` (5), `3976a5…8460` (6), `272a8d…0512` (15), `a2a4db…f4f` (17), `21ad14…8045` (20), `7c7702…3696` (23) | Lec. 5 pp. 1–4; lec. 6 pp. 1–3; lec. 15 p. 2; lec. 17 p. 5; lec. 20; lec. 23 pp. 5–6 |
| `CT-ASTROM-MURRAY` | *Feedback Systems* 2e, PDF público 24-jul-2020 | 2026-12-07 | `e2fa69…d7ec` | §5.3; §10.3; §11.3–11.5, ecs. (11.4), (11.16)–(11.18) |
| `M-FNC` | *Fundamentals of Numerical Computation*, edición en línea | 2026-12-07, fncbook.com | páginas HTML consultadas | §3.2; §4.2; §5.2; §6.2; §6.4; §11.3 |
| `ME-LYNCH-PARK` | *Modern Robotics*, preprint mayo 2017 | 2026-12-07 | `ba8b44…efce` | §3.3.1; §5.2 ec. (5.26); §8.9.1 ecs. (8.102) y engranajes; §9.2.2 ecs. (9.14)–(9.24) |
| `TH-DOE-HDBK` | DOE-HDBK-1012-92, vols. 1–3, 1992 | 2026-12-07, energy.gov | `3c4ef4…b2c9` (1), `126193…e2b2` (2), `013519…0974` (3) | Vol. 1 *Compression Processes* pp. 97–101; vol. 2 ec. (2-6) p. 9; vol. 3 Bernoulli pp. 21–30 |
| `TH-DOE-MOTOR` | *Continuous Energy Improvement in Motor Driven Systems* | 2026-12-07, energy.gov | `2a9d6f…0f15` | Ch. 8, ec. (8-6), pp. 8-26–8-27 |
| `TH-NASA` | NASA Glenn, *Compressor Thermodynamics*, act. 2021-05-13 | copia incorporada | `9fc869…2227` | CPR, relación isentrópica y trabajo `CW` |
| `MT-BIPM-SI` | SI Brochure, 9.ª ed. 2019 | 2026-12-07, bipm.org | `1122cf…b20a` | §2.3.3–2.3.4, tablas 2–3, pp. 132–133 |
| `MT-JCGM100` | JCGM 100:2008 | 2026-12-07, bipm.org | `41bbf0…626c` | §5.1.2 ec. (10) p. 19; §5.2.2 ec. (13) |
| `MT-JCGM106` | JCGM 106:2012 | 2026-12-07, bipm.org | `ba029f…e87f` | §8.2 aceptación simple p. 19; §8.3 bandas de guarda p. 20 |
| `MT-NIST-SP811` | NIST SP 811, cap. 7 | 2026-12-07, nist.gov | HTML | §7.3–7.9, cifras significativas |
| `MT-NIST-HANDBOOK` | NIST/SEMATECH e-Handbook | 2026-12-07 | HTML | §1.3.5.1 medidas de localización; §1.3.5.6 medidas de escala |
| `TC-POSTGRES18` | PostgreSQL 18, §9.21 | 2026-12-07 | HTML | `percentile_cont`, interpolación entre elementos adyacentes |
| `TC-RFC8785` | RFC 8785 (2020) | copia incorporada | `63d522…b240` | §3.2.2.3 serialización de números |
| `TC-FIPS180-4` | FIPS 180-4 (2015) | copia incorporada | `0455b4…eb82` | §6.2.2 SHA-256; §5.1.1 padding |
| `M-DLMF` | NIST DLMF, liberación vigente | 2026-12-07 | HTML | §3.3 interpolación; §4.2 log/exp; §4.14 periodicidad; §4.28 hiperbólicas |
| `EM-IET-SRM` | DOI 10.1049/iet-epa.2020.0059 | 2026-12-07 | sólo metadatos | resumen/DOI; sin ecuaciones |

## 3. Evidencia específica

### EV01 — Transformadas abc/dq, potencia y par

- **Referencia:** Kirtley, 6.685, Class Notes 9, §3, ecs. (13)–(20), pp. 2–4; Class Notes 10, §3.1, p. 7.
- **Formulación:** `T(θ)` y `T⁻¹`; para un conjunto equilibrado `Σxabc² = 3/2(xd²+xq²)`; potencia `P = 3/2(vd id + vq iq) + 3v0 i0`; par `Te = 3/2·p(λd iq − λq id)`.
- **Derivación:** la matriz de Park de Kirtley mapea amplitudes de fase a dq; la potencia trifásica se conserva con el factor `3/2` (ec. 14). La identidad de suma de cuadrados se sigue de la ortogonalidad de la transformada. El par se obtiene de `P = Te·ω/p + dW/dt` (ec. 15).
- **Implementación:** `motors/common/transforms.hpp`; `motors/pmsm/pmsm_motor.hpp`; `motors/induction/induction_motor.hpp`; nodo de cobre `1.5·R(id²+iq²)`.
- **Conclusión:** conforme. El factor `3/2` en cobre y par es obligatorio; usar sólo `R(id²+iq²)` subestima un tercio. Filas M01, M06, M07, M08, F03, F04, C08.

### EV02 — Máquinas DC y enlace par-corriente

- **Referencia:** Kirtley, Class Notes 6, §1, pp. 2–3; Lynch–Park, §8.9.1, ec. (8.102), p. 307.
- **Formulación:** `Te = G·Ia·If`, `Eb = G·Ω·If`, `Va = Ra·Ia + G·Ω·If`; para imán permanente `Te = Kt·I`, `Eb = Ke·ω`, `Kt = Ke` en SI. MR: `V = kt·ω + I·R + L·dI/dt`.
- **Derivación:** la potencia electromagnética `Eb·Ia = Te·Ω` obliga a que `Kt` y `Ke` coincidan numéricamente en SI.
- **Implementación:** `motors/dc/dc_motor.hpp`; `control/controller.hpp`; `motion/braking.hpp`.
- **Conclusión:** conforme en M02; parcial en M03–M04 (dinámica de campo/serie y saturación no están en la fuente). Conformes C04, C07, C16 y F40 por la relación par-corriente y la envolvente de tensión.

### EV03 — PM brushless y PMSM

- **Referencia:** Kirtley, Class Notes 7, §3.2, ecs. (2)–(19), pp. 7–10.
- **Formulación:** flujos `λd = Ld·Id + λf`, `λq = Lq·Iq`; par `T = (q/2)·p[λf + (Ld−Lq)Id]Iq`; para `q=3`, `T = 3/2·p[λf + (Ld−Lq)Id]Iq`.
- **Derivación:** la potencia (ec. 14) y la energía almacenada (ec. 15) dan el par (ec. 16); sustituir los flujos da la ec. (19).
- **Implementación:** `motors/pmsm/pmsm_motor.hpp`; `motors/bldc/bldc_motor.hpp`.
- **Conclusión:** PMSM conforme (M06, C08). BLDC trapezoidal sólo parcialmente: Kirtley desarrolla PM brushless senoidal; la proyección trapezoidal de FCEM no está en la fuente (M05, estado C).

### EV04 — Máquina de inducción

- **Referencia:** Kirtley, Class Notes 10, §3.1, pp. 6–8.
- **Formulación:** `[λdS, λdR]ᵀ = [[LS,M],[M,LR]]·[idS,idR]ᵀ`; `Te = 3/2·p(λdS·iqS − λqS·idS)`; `ωslip = ω − p·Ωm`.
- **Derivación:** transformada de Park aplicada a las ecuaciones de estator y rotor; la ec. (7) del capítulo da el par con el factor `3/2` para valores de pico.
- **Implementación:** `motors/induction/induction_motor.hpp`.
- **Conclusión:** conforme. Filas M07, C09 (modelo); la estrategia V/f concreta no está en la fuente, por lo que C09 queda parcial.

### EV05 — Máquina síncrona excitada

- **Referencia:** Kirtley, Class Notes 4, §4–5, pp. 4–6; Class Notes 9, §3.
- **Formulación:** coenergía `W' = ½LsIs² + ½LrIr² + M(φ)IsIr`; `T = ∂W'/∂φ`; en dq `Te = 3/2·p(λd·iq − λq·id)`.
- **Derivación:** derivada de la coenergía respecto del ángulo mecánico; la transformada ligada al rotor usa `pθm`.
- **Implementación:** `motors/synchronous/synchronous_motor.hpp`.
- **Conclusión:** conforme en el modelo y el par (M08). La regulación de campo y los límites de excitación son de implementación (C10 parcial).

### EV06 — Circuitos magnéticos, reluctancia y pérdidas

- **Referencia:** Kirtley, Class Notes 2, §3 (reluctancia); Class Notes 3 (pérdidas por corrientes parásitas).
- **Formulación:** `ℛ = MMF/Φ`; `W' = ∫λ di`; `T = ∂W'/∂θ`; pérdidas de cobre `I²R` y de hierro proporcionales a la frecuencia y al cuadrado de la inducción.
- **Derivación:** analogía reluctancia–resistencia; la coenergía es la integral del flujo respecto de la corriente.
- **Implementación:** `motors/stepper/stepper_motor.hpp`; `motors/srm/*`; `motors/common/thermal.hpp`.
- **Conclusión:** el principio de par por reluctancia y la coenergía están contrastados (M09, M10); el mapa SRM específico no (sólo DOI, EV22). Las formas empíricas de pérdida de hierro/mecánica quedan con coeficientes declarados (M13, C).

### EV07 — Promediado de convertidores y bus DC

- **Referencia:** Perreault, 6.622, Lecture 5, pp. 1–4; Lecture 6, pp. 1–3.
- **Formulación:** KCL/KVL promediados; `⟨vL⟩ = 0` en régimen permanente; buck `V2 = D·V1`; boost `V2 = V1/(1−D)`; `P = V²/R`.
- **Derivación:** integración sobre un periodo de conmutación; las reglas de KCL/KVL se aplican a valores medios.
- **Implementación:** `power/converters/dc_dc.hpp`; `emulation/integration/dc_bus_load.hpp`; `emulation/loads/electrical_load.hpp`.
- **Conclusión:** conforme para P02–P05 y P11; P01/P06/P10 quedan parciales por perturbaciones, fallas y chopper sin ecuación específica.

### EV08 — Convertidores, rizado y semiconductores

- **Referencia:** Perreault, Lectures 6–8, 15.
- **Formulación:** celda de conmutación, continuidad de corriente del inductor, relaciones de rizado, implementación de interruptores (MOSFET/IGBT/diodo) y pérdidas de conducción/conmutación.
- **Derivación:** la topología y el estado de los interruptores determinan `vL`; el promedio por duty produce las relaciones de conversión.
- **Implementación:** `power/converters/dc_dc.hpp`; `power/h_bridges/*`.
- **Conclusión:** conforme en P05, F26; P06 y P10 parciales por caminos de falla y chopper.

### EV09 — Pérdidas de conmutación y recuperación inversa

- **Referencia:** Perreault, Lecture 15, p. 2; Lecture 38 (recuperación inversa).
- **Formulación:** `Psw,fet ≈ ½(tf·IL·Vin + tr·IL·Vin)·fsw`; pérdida de conducción `I²·Rds,on` o `⟨id⟩·Vd,on`.
- **Derivación:** integración lineal de `v(t)·i(t)` durante las transiciones; la recuperación inversa del diodo añade carga `Qrr` al dispositivo que conmuta.
- **Implementación:** `power/converters/dc_dc.hpp` (buck).
- **Conclusión:** la estructura de pérdida está contrastada (F26); el coeficiente `Qrr` es dato declarado.

### EV10 — Puentes, dead time e inversores

- **Referencia:** Perreault, Lecture 17, p. 5; Lecture 19; Lecture 23, pp. 5–6.
- **Formulación:** media rama `⟨var⟩ = d·Vdc`; `m = Vpk/(Vdc/2)`; SPWM `m ≤ 1`; inyección de tercera armónica/SVM plena `m ≤ 2/√3 ≈ 1,1547`; neutro flotante `Vnr = (Var+Vbr+Vcr)/3`; dead time con diodos antiparalelos.
- **Derivación:** promedio de la onda cuadrada de la rama; para carga equilibrada, la suma de fases fija el neutro; los diodos conducen durante el dead time.
- **Implementación:** `power/h_bridges/h_bridge.hpp`; `power/inverters/inverter.hpp`; `control/modulation.hpp`.
- **Conclusión:** F25, F36 y P07 conformes. F23/P08 con discrepancia: el código satura en `m=1` (SPWM) aunque la función se denomine SVM; no implementa la cabeza `2/√3`.

### EV11 — Rectificadores y rizado de bus

- **Referencia:** Perreault, Lecture 20.
- **Formulación:** rectificador monofásico/trifásico y controlado; `Vdc` de circuito equivalente; rizado `ΔV ≈ I/(C·f)`; energía del condensador `½C(Vmax²−Vmin²)`.
- **Derivación:** balance de carga en el condensador durante el intervalo sin conducción.
- **Implementación:** `power/sources/*`; `emulation/integration/dc_bus_load.hpp`.
- **Conclusión:** conforme para P03/P04; P10 parcial por el chopper.

### EV12 — Térmica y pérdidas

- **Referencia:** DOE-HDBK-1012-92, vol. 2, ec. (2-6), p. 9; Perreault, Lecture 16.
- **Formulación:** `Q̇ = ΔT/Rth`; analogía eléctrica; balance nodal `Cth·dT/dt = P − (T−Ta)/Rth`.
- **Derivación:** la ecuación de Fourier en forma de resistencia térmica; la capacidad térmica convierte el balance en una EDO de primer orden.
- **Implementación:** `motors/common/thermal.hpp`; `api/sizing_engine.py`; `emulation/actuators/*`.
- **Conclusión:** la estructura RC está contrastada; la segmentación de pérdidas y los valores de `η`, `Rth`, `Cth` son declarados o calibrables (F05, C; D04, C; M13, C).

### EV13 — Control, estabilidad, PID y anti-windup

- **Referencia:** Åström–Murray, §5.3 (teorema 5.1), §10.3, §11.3–11.5, ecs. (11.4), (11.16)–(11.18).
- **Formulación:** estabilidad de un sistema lineal por autovalores; márgenes de ganancia y fase sobre `L(jω)`; PID ideal `C(s)=kp+ki/s+kd·s`; implementación discreta `I(tk+1)=I(tk)+ki·h·e(tk)+h/Taw·(sat(ua)−ua)`; derivada por diferencia backward.
- **Derivación:** linealización y criterio de Nyquist; la integral se aproxima por suma y la derivada por diferencia backward, que es estable para todo `h>0` con `Tf/(Tf+h)<1`.
- **Implementación:** `control/controller.hpp`; `motion/pi.hpp`; `api/tuning_engine.py`; `integration/family_bench.hpp`; `integration/platform_device_link.hpp`.
- **Conclusión:** conforme en F06, F18, F28, F31, C03, C07, C16, T02, T03, F40 (anti-windup escalar). El anti-windup vectorial dq de C06 sigue pendiente y se declara.

### EV14 — Métodos numéricos

- **Referencia:** Driscoll–Braun, *FNC*: §3.2 def. 3.2.1 ec. (3.2.3); §4.2 obs. 4.2.1 y teorema 4.2.1; §5.2 def. 5.2.1 ec. (5.2.1); §6.2 def. 6.2.1 ec. (6.2.5); §6.4 def. 6.4.2 ec. (6.4.14); §11.3 def. 11.3.2 ecs. (11.3.5)–(11.3.6).
- **Formulación:** Euler `u_{i+1}=u_i+h·f(t_i,u_i)`; RK4; interpolación lineal; ecuaciones normales `AᵀAx=Aᵀb`; punto fijo converge si `|g'|<1`; estabilidad absoluta `|1+ζ|≤1`.
- **Derivación:** truncamiento de Taylor y polinomio característico; la región de estabilidad se obtiene de `|R(ζ)|≤1`.
- **Implementación:** `simulation/*`; `integration/virtual_controller.hpp`; `api/tuning_engine.py`; `api/history_store.py`; `motors/srm/*`.
- **Conclusión:** conforme en N01, F06, F17, F18, F20, F28, F31, T01 (OLS). La estructura ARX concreta y la interpolación bilineal SRM quedan parciales (T01, M11).

### EV15 — Mecánica, cinemática, engranajes y trayectorias

- **Referencia:** Lynch–Park, *Modern Robotics*, preprint mayo 2017: §3.3.1; §5.2 ec. (5.26); §8.9.1 ec. (8.102) y relaciones de engranaje; §9.2.2 ecs. (9.14)–(9.24).
- **Formulación:** equilibrio estático `τ = JᵀF`; motor DC `V = kt·ω + I·R + L·dI/dt`; engranaje `ωgear = ωmotor/G`, `τgear = ηG·τmotor`, inercia reflejada `G²·Irotor`; perfil trapezoidal con límites de velocidad y aceleración.
- **Derivación:** balance de potencia `τᵀθ̇ = FᵀV`; conservación de potencia en el engranaje; integración de aceleración constante por fases.
- **Implementación:** `integration/multi_axis.hpp`; `motion/braking.hpp`; `motion/profile.hpp`; `emulation/actuators/holding_brake.hpp`; `api/application_engine.py`.
- **Conclusión:** conforme en F01, F02, F07, F16, F27 (semántica), F32, F37, F41, C05, C12, C16, D01, D03, A06, A10. La fricción `tanh` y la proyección de velocidad son decisiones empíricas (M12, A09, C).

### EV16 — Termodinámica, compresores, bombas y ventiladores

- **Referencia:** DOE-HDBK-1012-92 vol. 1, *Compression Processes*, pp. 97–101, ecs. (1-40), (1-43), (1-44)–(1-47); vol. 3, Bernoulli pp. 21–30 y *Pump Laws* pp. 49–51, ecs. (3-20)–(3-25); NASA Glenn, *Compressor Thermodynamics*; DOE motor guide, ch. 8, ec. (8-6), pp. 8-26–8-27.
- **Formulación:** gas ideal `P·v = R·T`; compresión politrópica `P·Vⁿ = cte`; NASA `Tt3/Tt2 = (pt3/pt2)^((γ−1)/γ)`, `CW = cp·Tt2[(CPR)^((γ−1)/γ)−1]/ηc`; afinidad DOE ecs. (3-20)–(3-22): `V̇∝n`, `Hp∝n²`, `p∝n³`.
- **Derivación:** conservación de energía en flujo estacionario y relación isentrópica; la potencia de bomba/ventilador se obtiene de `ρgQH/η` y las leyes de afinidad de la semejanza geométrica.
- **Implementación:** `api/application_engine.py` (`_compressor_model`); `api/sizing_engine.py`.
- **Conclusión:** A02/A03 conformes; A04/F09 con discrepancia en el modo por defecto `flow_work` (`Q·Δp`), mientras el modo `isentropic` coincide con NASA. La aproximación queda declarada.

### EV17 — Metrología, unidades e incertidumbre

- **Referencia:** BIPM SI Brochure 9.ª ed., §2.3.3–2.3.4, tablas 2–3, pp. 132–133; JCGM 100:2008 §5.1.2 ec. (10) p. 19 y §5.2.2 ec. (13); JCGM 106:2012 §8.2 p. 19 y §8.3 p. 20; NIST SP 811 cap. 7 §7.9.
- **Formulación:** dimensiones `dim Q = T^α L^β M^γ I^δ Θ^ε N^ζ J^η`; `uc² = Σ(∂f/∂xi)²u²(xi)`; con correlación `+2ρij u(xi)u(xj)∂f/∂xi∂f/∂xj`; aceptación simple vs banda de guarda; dígitos significativos.
- **Derivación:** linealización de Taylor de primer orden (GUM); las dimensiones se obtienen de las ecuaciones físicas; la aceptación simple compara el valor medido con el límite sin banda.
- **Implementación:** `api/sizing_engine.py`; `api/commissioning_engine.py`; `emulation/sensors/analog_sensor.hpp`; `firmware/host_hal.hpp`; `api/spatial_contract.py`.
- **Conclusión:** conforme en F08, F11, D06; parcial en F19, F22, F33, F34, H01, X04, X09 porque el convenio de límites/rango no está fijado por una cláusula.

### EV18 — Estadística, cuantiles y cobertura

- **Referencia:** NIST/SEMATECH e-Handbook §1.3.5.1 (media, mediana) y §1.3.5.6 (varianza, desviación estándar); PostgreSQL 18 §9.21 (`percentile_cont`).
- **Formulación:** mediana; desviación estándar; cuantil continuo `percentile_cont` con interpolación lineal entre elementos adyacentes; media y extremos.
- **Derivación:** el cuantil `p` se evalúa en `h=(n−1)p` y se interpola linealmente; PostgreSQL documenta exactamente esa interpolación.
- **Implementación:** `api/history_store.py`; `api/report_engine.py`.
- **Conclusión:** F13 y H02 conformes. F14 (`D`) no tiene fuente que fije el denominador de exposición/unión; H05 y H08 son descriptivos (C).

### EV19 — Integridad, serialización y hash

- **Referencia:** RFC 8785 §3.2.2.3; FIPS 180-4 §6.2.2 y §5.1.1.
- **Formulación:** serialización JSON de números según ECMAScript/IEEE 754; SHA-256 procesa bloques de 512 bits y produce un digest de 256 bits.
- **Derivación:** la canonicalización elimina ambigüedades de representación; el hash de 256 bits hace inviable la colisión práctica. Serializar sólo 6 dígitos destruye información antes del hash.
- **Implementación:** `communication/message.hpp`; `api/report_engine.py`.
- **Conclusión:** F35 `B`: FIPS 180-4 respalda SHA-256 y el sello de 17 dígitos evita la colisión, pero el payload es un formato propio con `;`, no JSON; RFC 8785 §3.2.2.3 exige la serialización JSON canónica de ECMAScript (representación más corta que round-trips), no 17 dígitos fijos. H11 parcial porque el formato de informe es de implementación.

### EV20 — Funciones elementales estables

- **Referencia:** NIST DLMF §3.3 (interpolación), §4.2 (logaritmo/exponencial), §4.14 (periodicidad trigonométrica), §4.28 (funciones hiperbólicas).
- **Formulación:** `log(cosh x) = |x| + log(1+e^(−2|x|)) − log 2`; `cosh x = (e^x+e^(−x))/2`; periodicidad `2π`.
- **Derivación:** factorizar `e^|x|` en `cosh`; la forma evita `cosh` grande antes del logaritmo. La periodicidad justifica `360°≡0`.
- **Implementación:** `motors/srm/*`; `api/spatial_contract.py`.
- **Conclusión:** F15 parcial (la fórmula estable está contrastada; el mapa SRM no); F34 parcial (periodicidad sí, rango de presentación no).

### EV21 — Normas y protocolos sin texto accesible

- **Referencia:** familias IEC 60034/61800/61131-3/60848/61508/62061, ISO 13849, IEC 60204-1/61158/61784, IEEE 802.3, Modbus, PROFINET, MQTT 5, OPC UA.
- **Estado:** autorizadas como familia, pero sin edición aplicable, cláusula ni texto registrado. No se declara conformidad.
- **Conclusión:** filas F24, F29, F39, C13–C18, E09, X03, X08, X10 quedan `E`. Las correcciones internas (p. ej. DCP) son verificables por golden, no por cláusula.

### EV22 — SRM: artículo con DOI pero sin texto

- **Referencia:** Davarpanah, Mohammadi y Kirtley, *Modelling of switched reluctance machines*, IET EPA, 2020, DOI 10.1049/iet-epa.2020.0059.
- **Estado:** DOI y autores verificados en Crossref; texto completo no descargado; no se citan ecuaciones.
- **Conclusión:** M09–M11 y F15 no pueden cerrar el mapa de flujo/coenergía SRM con esta fuente; se usa el principio general de coenergía (EV06) y se marca la parte específica como pendiente.

### EV23 — Sin formulación científica contrastable

- **Referencia:** ninguna; es una clasificación motivada.
- **Conclusión:** F42, N03, V03, H06, H07, H09, H10, U02, U04–U07, B01, X01, X02, X05, X06, A11 son contratos de software, presentación o datos sintéticos. No se les asigna cita científica porque no contienen una ecuación física o estadística que contrastar; se conserva su verificación interna.

### EV24 — Sin texto autorizado específico

- **Referencia:** obra comercial o norma no consultada.
- **Conclusión:** E04 (actuador lineal), C02 (Butterworth digital), A07 (bobinado/web) y D05 (selección de componentes) no tienen formulación específica en las fuentes abiertas consultadas. Se registran como `D`; no se inventan ecuaciones ni parámetros.

## 4. Discrepancias demostradas

1. **A04/F09 — compresor.** El modo por defecto `flow_work` usa `Q·Δp/η`; NASA da `CW = cp·Tt2[(CPR)^((γ−1)/γ)−1]/ηc`. El modo `isentropic` implementado coincide con NASA; el modo por defecto es una aproximación de baja razón de presiones y debe declararse como tal. No se corrige código en esta intervención.
2. **P08/F23 — SVM.** Perreault lec. 23 documenta `m = Vpk/(Vdc/2)`, SPWM `m≤1` y tercera armónica/SVM hasta `2/√3`. El código satura el índice en `0,5·Vbus` (`m=1`); la convención es coherente con SPWM, no con SVM plena. Queda registrado.
3. **M05 — BLDC trapezoidal.** Kirtley desarrolla PM brushless senoidal; la proyección trapezoidal de FCEM no está en la fuente. Parcial.
4. **M09–M11/F15 — SRM/paso a paso.** El principio de coenergía está contrastado; el mapa de flujo, la tabla y la conmutación específicos no tienen texto abierto. El artículo autorizado sólo aporta DOI/resumen.
5. **C02 — Butterworth digital.** No hay texto autorizado consultado que fije el diseño biquad por transformación bilineal; se requiere `CT-FRANKLIN`, `CT-OGATA` o `SP-*`.
6. **C01/F30/F38 — M/T.** La definición de velocidad y el encoder están contrastados; el estimador M/T con ventana de plausibilidad no está en las fuentes abiertas.
7. **F14 — cobertura.** La exposición y la unión de intervalos son definiciones matemáticas, pero ninguna fuente autorizada consultada fija el denominador; se marca `D`.
8. **F11 — aceptación.** JCGM 106 §8.2 admite aceptación simple; el código la usa sin banda de guarda (§8.3). Es una limitación declarada, no una conformidad metrológica.
9. **C06/F40 — anti-windup vectorial.** FBS ec. (11.17) cubre el anti-windup escalar; el lazo dq vectorial no tiene una formulación única en la fuente y sigue pendiente.
10. **F22/F33/F34 — límites y ángulo.** SI fija dimensiones, no el convenio de intervalo cerrado ni el rango `[0,360)`. Se mantienen como convenciones declaradas.
11. **D04/F05 — térmica.** La estructura RC está contrastada; `η`, `Rth`, `Cth` y la segmentación de pérdidas son parámetros declarados o calibrables, no valores de la fuente.
12. **P10 — chopper/regeneración.** La topología y el bus están contrastados; la ecuación específica de absorción regenerativa no está en la fuente consultada.

## 5. Impedimentos y publicaciones indispensables

Para cerrar el 100 % documental, makeAutomatic debe adquirir o autorizar el texto de:

- **IEC 61800** (edición aplicable): F24, C13–C18, X08 y límites de accionamientos.
- **IEC 61131-3 y IEC 60848** (edición aplicable): C15, C18, F29, E09.
- **IEC 61508 / ISO 13849 / IEC 62061** (edición aplicable): seguridad funcional y paradas de grupo.
- **PROFINET/DCP** (edición aplicable): F39 y X10.
- **Modbus V1.1b3** (texto): X03, E09, E10.
- **MQTT 5.0 y OPC UA** (texto): X10 y protocolos.
- **IEEE 754-2019** (texto): serialización y punto flotante.
- **CT-FRANKLIN / CT-OGATA / SP-OPPENHEIM / SP-PROAKIS**: C02 y estimador M/T.
- **EM-KRISHNAN-SRM**: mapa SRM específico (M09–M11, F15).
- **ME-CRAIG / ME-BUDYNAS**: actuador lineal y bobinado (E04, A07).
- **FNC / FBS / MR / Kirtley / Perreault**: ya consultados en ediciones abiertas; se conservan como referencia principal.

No se declara conformidad normativa, validación experimental ni aptitud industrial. Las citas anteriores son documentales; las pruebas internas existentes no se reejecutaron en esta intervención.
