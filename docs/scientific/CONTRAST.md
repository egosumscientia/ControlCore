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
| `EM-BLDC-ACC` | ACC 2022, DOI 10.23919/ACC53348.2022.9867705 | 2026-12-07 | `6e9096…337a` | ecs. (1)–(4); 6SC y FCEM trapezoidal |
| `EM-SRM-AUTOMATIKA` | AUTOMATIKA 43(2002) 3–4 | 2026-12-07 | `757ba6…8b0e` | ecs. (3)–(5); flujo, coenergía, par |
| `CT-BONGIORNO` | Chalmers Lic. 515L, 2004 | 2026-12-07 | `bc4c8f…674c` | §3.2.4 ecs. (3.38)–(3.41) |
| `SP-GUBNER` | UW-Madison, 2007 | 2026-12-07 | `7abc32…92d0` | §7.1 ec. (7.2); §7.3 ecs. (7.7)–(7.11) |
| `MT-MT-KTU` | Elektronika ir Elektrotechnika 26(1), 2020 | 2026-12-07 | `96686a…5d4e` | definiciones M, T y M/T |
| `PE-RATA` | DAS 2016 | 2026-12-07 | `aaf12d…0327` | ecs. (1)–(6); chopper |
| `ST-MODBUS` | V1.1b3, 2012 | 2026-12-07 | `98cc87…f029` | función 03/16, PDU, excepciones |
| `ST-MQTT5` | OASIS Standard 2019 | 2026-12-07 | `e8f8e9…de20` | cabecera, CONNECT/PUBLISH, UTF-8 |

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
- **Conclusión:** F25, F36 y P07 conformes. F23/P08 quedaron conformes en IV-D.3: el límite lineal `2/√3` está implementado y el banco usa `SpaceVector`; la cabeza de tensión se aprovecha.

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
- **Conclusión:** conforme en F06, F18, F28, F31, C03, C07, C16, T02, T03, F40. El anti-windup vectorial de C06 se añadió con Bongiorno ecs. (3.38)–(3.41) y se verifica en `test_control`.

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
- **Conclusión:** A02/A03 conformes. A04/F09 conformes en IV-D.3: con propiedades de gas el modo isentrópico es el predeterminado; `flow_work` (`Q·Δp`) queda como aproximación declarada de baja razón de presiones.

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

- **Referencia:** FIPS 180-4 §6.2.2 y §5.1.1; RFC 8785 §3.2.2.3 (no aplicable al formato propio).
- **Formulación:** SHA-256 procesa bloques de 512 bits y produce un digest de 256 bits. Formato propio `CONTROLCORE-COMM`: campos separados por `;`, enteros en decimal, `double` con `std::setprecision(17)` y locale clásico; cadenas como `longitud:valor;`; actualizaciones como `parámetro,valor;`; el último campo no lleva `;`.
- **Derivación:** la serialización determinista elimina ambigüedades; 17 dígitos significativos preservan el `double` completo y evitan la colisión de 6 dígitos. El formato no es JSON, por lo que JCS no es un requisito; se documenta como contrato propio y se versiona (`v1` de 6 dígitos para evidencia histórica).
- **Implementación:** `communication/message.hpp`; `api/report_engine.py`.
- **Conclusión:** F35 `A` con FIPS 180-4. H11 parcial porque el formato de informe es de implementación.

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
- **Conclusión:** esta fuente sólo aporta DOI/resumen y no cierra el mapa SRM. M10, M11 y F15 se cerraron con EV26 (AUTOMATIKA 2002); M09 (paso a paso) sigue parcial.

### EV23 — Sin formulación científica contrastable

- **Referencia:** ninguna; es una clasificación motivada.
- **Conclusión:** F42, N03, V03, H06, H07, H09, H10, U02, U04–U07, B01, X01, X02, X05, X06, A11 son contratos de software, presentación o datos sintéticos. No se les asigna cita científica porque no contienen una ecuación física o estadística que contrastar; se conserva su verificación interna.

### EV24 — Sin texto autorizado específico

- **Referencia:** obra comercial o norma no consultada.
- **Conclusión:** E04 (actuador lineal), C02 (Butterworth digital), A07 (bobinado/web) y D05 (selección de componentes) no tienen formulación específica en las fuentes abiertas consultadas. Se registran como `D`; no se inventan ecuaciones ni parámetros.

### EV25 — BLDC trapezoidal y conmutación de seis pasos

- **Referencia:** Pozo Fortunić et al., ACC 2022, DOI 10.23919/ACC53348.2022.9867705, ecs. (1)–(4).
- **Formulación:** `v = R i + L di/dt + e`, `θe=npθ`, `e=Ke np ω [f(θe), f(θe−2π/3), f(θe+2π/3)]ᵀ`, perfil trapezoidal `f` por serie de Fourier, par `τe=(ea ia+eb ib+ec ic)/ω`.
- **Derivación:** la potencia electromagnética `eᵀi` dividida por `ω` da el par; el perfil `f` tiene 120° de meseta y transiciones de 60°.
- **Implementación:** `motors/common/transforms.hpp` (`trapezoid_wave`, `bldc_waveforms`); `motors/bldc/bldc_motor.hpp`.
- **Conclusión:** el perfil anterior tenía una discontinuidad en `2π/3` y no coincidía con la serie trapezoidal; se corrigió a la forma continua 120°/−120° con transiciones de 60°. Caso θe=90°, ia=1 A, ib=−1 A: par 1,5→2,0·Kt (+33 %). M05 conforme; D-03 resuelta.

### EV26 — SRM: flujo, coenergía, saturación y par

- **Referencia:** Masic, Corda y Smaka, AUTOMATIKA 43(2002) 3–4, 109–117, §2.1–2.3, ecs. (3)–(5).
- **Formulación:** `Wco(θ,i)=∫₀^i Ψ(θ,i′)di′`; `T(θ,i)=∂Wco/∂θ|i`; `v=Ri+dΨ/dt`; tabla `Ψ(θ,i)` con saturación.
- **Derivación:** la coenergía es la integral del flujo respecto de la corriente; el par es su derivada parcial a corriente constante. El mapa analítico `Ψ=L(θ)i_sat tanh(i/i_sat)` tiene `Wco=L i_sat² log cosh(i/i_sat)` y `T=dL/dθ i_sat² log cosh(...)`, que satisface ambas relaciones.
- **Implementación:** `motors/srm/flux_map.hpp`; `motors/srm/srm_motor.hpp`.
- **Conclusión:** M10, M11 y F15 conformes. El mapa tanh es una aproximación declarada, no un mapa de fabricante; la tabla interpolada usa FNC §5.2.

### EV27 — Butterworth, bilineal y biquad

- **Referencia:** Gubner, *An Introduction to Discrete-Time Signal Processing*, 2007, §7.1 ec. (7.2), §7.3 ecs. (7.7)–(7.11).
- **Formulación:** `s=2(z−1)/(T(z+1))`; `|H(jω)|²=H₀²/[1+(ω/ωc)^{2n}]`; prewarping `ω=2 tan(π f T)/T`; polos `sk=ωc e^{jπ(n+2k−1)/(2n)}`.
- **Derivación:** para `n=2`, `H(s)=1/(s²+√2s+1)`; sustituir la bilineal y normalizar da `b0=k²/(1+√2k+k²)`, `b1=2b0`, `b2=b0`, `a1=2(k²−1)/(...)`, `a2=(1−√2k+k²)/(...)` con `k=tan(π fc T)`.
- **Implementación:** `motion/filter.hpp` (`Butterworth2`).
- **Conclusión:** C02 conforme; D-05 resuelta. El filtro es de segundo orden; no se generaliza a órdenes superiores sin nuevo diseño.

### EV28 — Encoder M/T

- **Referencia:** Akkaya y Kazan, *Elektronika ir Elektrotechnika* 26(1), 2020, DOI 10.5755/j01.eie.26.1.25307, descripción de M, T y M/T.
- **Formulación:** M cuenta pulsos en una ventana; T mide el periodo entre pulsos; M/T combina ambos. Con `M1` pulsos, `M2` pulsos de reloj de frecuencia `fc` y `Z` pulsos por revolución, `n=60 fc M1/(Z M2)`.
- **Derivación:** `T=M2/fc`; `n=60 M1/(Z T)=60 fc M1/(Z M2)`. La implementación usa marcas temporales en ns, equivalentes a `M2/fc`.
- **Implementación:** `motion/measurement.hpp` (`MtSpeedEstimator`); `firmware/control_task.hpp`.
- **Conclusión:** C01, F30 y F38 conformes; D-06 resuelta. La ventana de plausibilidad y el rechazo son reglas de validez del contrato, no una ecuación de la fuente.

### EV29 — Límite vectorial y anti-windup dq

- **Referencia:** Bongiorno, Chalmers Licentiate 515L, 2004, §3.2.4, ecs. (3.38)–(3.41).
- **Formulación:** límite de la tensión de referencia al hexágono/MAE; back-calculation `i_er=(u_r*−u_ff−Δu_i)/kp`; corrección del integrador cuando la tensión aplicada difiere de la demandada.
- **Derivación:** la tensión del VSC está limitada por el bus; si el vector demandado excede el límite, la tensión aplicada se reduce y el integrador debe corregirse con la diferencia para no acumular error.
- **Implementación:** `control/current_loop.hpp`; `motion/pi.hpp` (`apply_external_limit`).
- **Conclusión:** C06 conforme tras corregir ambos integradores con la tensión vectorial aplicada; D-09 resuelta. El límite es circular (`|u|≤Vmax`), no el hexágono MAE completo; se declara.

### EV30 — Frenado dinámico y chopper

- **Referencia:** Rata y Rata, DAS 2016, ecs. (1)–(6).
- **Formulación:** `TB=J Δω/tB`; `Ppeak=TB ω`; `D=tB/tC`; `PRb=D Ppeak`; `RB=VDC²/Ppeak`.
- **Derivación:** la energía cinética se disipa en el resistor; la potencia media es la potencia pico por el ciclo de servicio; la resistencia se dimensiona para la tensión de bus y la potencia pico.
- **Implementación:** `power/braking/braking.hpp`.
- **Conclusión:** P10 conforme para el chopper promedio y la absorción por resistor; D-12 resuelta. La inhibición regenerativa a red es una decisión de topología, no una ecuación de la fuente.

### EV31 — Protocolos oficiales

- **Referencia:** Modbus V1.1b3 (2012), funciones 03/16 y excepciones; OASIS MQTT 5.0 (2019), cabecera fija, CONNECT/PUBLISH y UTF-8; OPC UA Online Reference, NodeId, codificación binaria y códigos de estado.
- **Conclusión:** X03/X10 y los aspectos de trama de E09 tienen referencia oficial. PROFINET/DCP sigue sin texto oficial gratuito; F39 y la parte DCP de X10 permanecen `E`. MQTT no está implementado; su ficha se conserva como referencia, sin contraste de código.

### EV32 — Consolidación formal y contractual IV-E

- **Referencia:** [`CONSOLIDATION.md`](CONSOLIDATION.md), §1–§9; fuentes ya verificadas EV01–EV31.
- **Contenido:** definiciones formales (cobertura, RMS, ARX, disponibilidad, envolvente, geometría), cierres de máquinas DC/paso a paso, control V/f/campo/SRM, sensores/fallas/puentes, actuador lineal, bobinado, fuentes/cargas/convenciones y protocolo Modbus.
- **Derivación:** cada grupo parte de una ley física ya contrastada (Kirchhoff, Newton, Park, coenergía, KCL/KVL, SI) o de una definición matemática explícita; los parámetros de fabricante se declaran como datos a identificar.
- **Implementación:** símbolos citados en `CONSOLIDATION.md` y en las notas de `TRACEABILITY.md`.
- **Conclusión:** 40 filas pasan a `A` (incluidas F14, E04, A07); 14 contratos de software pasan a `F`; X03 se cierra con Modbus V1.1b3. Las 11 filas `E` permanecen bloqueadas por normas sin texto.

## 4. Resolución de D-01 a D-13

| ID | Estado | Resolución |
| --- | --- | --- |
| D-01 | Resuelta | Con propiedades de gas, el compresor usa `isentropic` por defecto; sin ellas conserva `flow_work`, declarado como aproximación de baja razón de presiones. Caso 100→300 kPa, 0,01 m³/s, η=0,7: 2857,14 W (`flow_work`) → 1843,69 W (isentrópico, −35,47 %). |
| D-02 | Resuelta | `voltage_to_svm` acepta el dominio lineal completo `m≤2/√3`; el banco usa modulación `SpaceVector`. A 24 V, la tensión de fase máxima pasa de 12 V a 13,856 V (+15,47 %). |
| D-03 | Resuelta | El perfil trapezoidal anterior tenía una discontinuidad en `2π/3`; se sustituyó por la forma continua 120°/−120° con transiciones de 60° (ACC 2022, ecs. (1)–(4)). |
| D-04 | Resuelta | AUTOMATIKA 2002, ecs. (3)–(5): `Wco=∫Ψdi`, `T=∂Wco/∂θ`; el mapa tanh y la tabla interpolada quedan contrastados. |
| D-05 | Resuelta | Gubner §7.1/§7.3: bilineal y Butterworth; los coeficientes biquad se derivan y coinciden con `Butterworth2`. |
| D-06 | Resuelta | KTU 2020: M, T y M/T; `n=60fcM1/(ZM2)`; la implementación usa marcas temporales equivalentes. |
| D-07 | Definición formal | La exposición y la unión de intervalos se justifican como definiciones matemáticas propias; no se atribuyen a una fuente estadística. F14 permanece `D` y no se declara cita. |
| D-08 | Documentada | JCGM 106 §8.2 aceptación simple; §8.3 banda de guarda no implementada. Se declara limitación metrológica, no conformidad. |
| D-09 | Resuelta | Bongiorno §3.2.4 ecs. (3.38)–(3.41); se corrigieron ambos integradores con la tensión vectorial aplicada. Prueba `dq_current_loop_vector_limit_corrects_both_integrators`. |
| D-10 | Convención | SI fija dimensiones; el intervalo cerrado y `[0,360)` son convenciones propias documentadas. F22/F33/F34 permanecen `C`. |
| D-11 | Identificación | La estructura RC (DOE vol. 2 ec. (2-6)) y los mecanismos de pérdida (Kirtley Notes 3) están contrastados; `η`, `Rth`, `Cth` y la segmentación son parámetros a identificar. No se inventan coeficientes. |
| D-12 | Resuelta | Rata y Rata, DAS 2016, ecs. (1)–(6): `PRb=D·Ppeak`, `RB=VDC²/Ppeak`; el chopper promedio es conforme. |
| D-13 | Resuelta | JCS no es un requisito: el payload es un formato propio con `;`, no JSON. Se documenta el formato y se elimina la atribución a RFC 8785; FIPS 180-4 §6.2.2 respalda SHA-256. F35 pasa a `A`. |

## 5. Impedimentos y publicaciones indispensables

Para cerrar las filas que aún dependen de normas o textos no accesibles, makeAutomatic debe adquirir o autorizar:

- **IEC 61800** (edición aplicable): F24, C13, C14, C17, C18, X08 y límites de accionamientos.
- **IEC 61131-3 y IEC 60848** (edición aplicable): C15, C18, F29, E09.
- **IEC 61508 / ISO 13849 / IEC 62061** (edición aplicable): seguridad funcional y paradas de grupo.
- **PROFINET/DCP** (edición aplicable): F39 y X10; no hay texto oficial gratuito.
- **IEEE 754-2019** (texto): representación de punto flotante.
- **Datos de fabricante**: mapas SRM, coeficientes térmicos/pérdidas, masas y μ; son datos a identificar, no ecuaciones.

No se declara conformidad normativa, validación experimental ni aptitud industrial. Las citas son documentales; las pruebas focalizadas se ejecutaron sólo en macOS y no sustituyen ensayos físicos.

## 6. Cierre IV-E

Las 65 filas pendientes se resolvieron así: 36 C y 3 D pasaron a A mediante las derivaciones de `CONSOLIDATION.md`; X03 pasó de E a A con Modbus V1.1b3; 14 C se clasificaron F por ser contratos de software; 11 E permanecen. Cobertura final: 108 A, 0 B/C/D, 11 E, 32 F. El dictamen está en `docs/05-validacion/ACEPTACION_FUNDAMENTO_IV.md`.

## Actualización R24 (2026-12-10)

| Fuente | Versión / URL consultada | Acceso | Secciones leídas |
| --- | --- | --- | --- |
| `EM-IM-SENSORLESS` | Energies 15(21):8260, CC BY 4.0 | 2026-12-10, mdpi.com | §2.2; §4.2.2 (observador en lazo abierto, flujo adaptativo, SMO, EKF, MRAS), ecs. (35), (36), (41), (53), (71)–(74); §5; §7 |
| `CT-OBS-IM` | arXiv:1602.04468, DOI 10.48550/arXiv.1602.04468 | 2026-12-10, ar5iv/arxiv | Modelo IM (34a)–(34d); determinante (41); condición (42); línea de no observabilidad (43); WRSM (11)–(30); validación EKF |
| `CT-OBS-WRSM` | ECC 2015, DOI 10.1109/ECC.2015.7331085; manuscrito arXiv:1512.03666 | 2026-12-10, arXiv | Modelo (4)–(11); observabilidad (16)–(32); inyección (43); EKF (36)–(42) |
| `EM-WRSM-SMO` | Energies 12(9):1609, CC BY 4.0 | 2026-12-10, mdpi.com | Modelo (3)–(6); SMO (7)–(11); Lyapunov (12)–(17); filtros (18)–(22); ángulo (23)–(26); sensibilidad (27)–(29) |
| `EM-SRM-SENSORLESS` | Applied Sciences 12(7):3616, CC BY 4.0 | 2026-12-10, mdpi.com | §2.2; §3.1.1; §3.1.4; §3.2; ecs. (1)–(12) |
| `EM-SRM-EKF` | Energies 13(12):3081, CC BY 4.0 | 2026-12-10, mdpi.com | Modelo (1)–(3); EKF (5)–(8); SMO (9)–(25); Lyapunov (18)–(19); §4; Tabla 1 |
| `EM-BLDC-SENSORLESS` | Sensors 10(7):6901–6947, CC BY 3.0 | 2026-12-10, mdpi.com | §3.1; §4.1–4.4; ecs. (3)–(11); §5 |

**Conclusión R24:** las siete fuentes cubren las leyes de observación y sus límites; `CT-OBS-IM` es preprint y `CT-OBS-WRSM`/`EM-WRSM-SMO` no cuantifican coste. No se declara conformidad normativa.
