# Biblioteca multifamilia de motores — B7

**Versión:** 1.0 · **Estado:** Implementado y probado — 2026-12-06 · **Fase:** B7
**Límites:** Modelos virtuales; sin electrónica de potencia, controladores, hardware ni validación física.

## 1. Alcance

Siete familias electromagnéticas sobre el contrato `controlcore::sim::PhysicalModel` de B6, con infraestructura común mecánica y térmica. B6 no requirió extensión: estados, entradas y salidas arbitrarios ya soportan el acoplamiento.

| Familia | Cabecera | Variantes |
|---|---|---|
| DC | `motors/dc/dc_motor.hpp` | PMDC, excitación independiente, shunt, serie |
| BLDC | `motors/bldc/bldc_motor.hpp` | Trifásica trapezoidal |
| PMSM | `motors/pmsm/pmsm_motor.hpp` | SPM, IPM |
| Inducción | `motors/induction/induction_motor.hpp` | Jaula, rotor bobinado |
| Síncrona | `motors/synchronous/synchronous_motor.hpp` | Rotor excitado, saliente/cilíndrica |
| Paso a paso | `motors/stepper/stepper_motor.hpp` | Imán permanente, reluctancia variable, híbrido |
| SRM | `motors/srm/srm_motor.hpp` | Mapa analítico o tabulado |

Comunes: `mechanical/mechanical.hpp`, `thermal/thermal.hpp`, `common/transforms.hpp`, `common/losses.hpp`, `common/validation.hpp`, `common/parameter_source.hpp`.

## 2. Convenciones

- SI estricto: A, V, Wb, H, Ω, N·m, rad/s, rad, K, W, J/K.
- Par motor positivo en el sentido de velocidad positiva. Carga resistente positiva opuesta al movimiento; el par externo de entrada se resta del par electromagnético.
- Ángulos eléctricos = pares de polos × ángulo mecánico. La inducción integra `θ_s` con `ω_s` (marco síncrono); la síncrona excitada usa el marco del rotor `θ_r = pθ_m`, por lo que sus términos cruzados emplean `ω_e = pω_m`.
- Transformada de Park/Clarke invariante en amplitud; potencia trifásica = 1.5(vd id + vq iq).
- Fricción seca regularizada con `tanh(ω/ε)`; ε es numérico, no una afirmación física.
- Temperaturas en K; resistencia y flujo de imán corregidos por coeficiente térmico cuando el modelo lo declara.

## 3. Ecuaciones principales

**DC.** `L di/dt = v − R i − K_e φ ω`; `T = K_t φ i`; campo `L_f di_f/dt = v_f − R_f i_f`; φ saturada `i/√(1+(i/i_sat)²)`, normalizada a la corriente de referencia. Serie: campo = corriente de armadura y `R_a+R_s`, `L_a+L_s`. PM: φ = 1.

**BLDC.** Tres fases, `i_c = −i_a−i_b`; FEM trapezoidales con componente de secuencia cero eliminada; `L_eff = L−M`; `di/dt = (v−v_n−R i−e)/L_eff`; `T = K_t Σ f_k i_k`. La conmutación de seis pasos pertenece al controlador, no al modelo.

**PMSM.** `v_d = R i_d + L_d di_d/dt − ω_e L_q i_q`; `v_q = R i_q + L_q di_q/dt + ω_e(L_d i_d + λ)`; `T = 1.5p[λ i_q + (L_d−L_q)i_d i_q]`. SPM: `L_d=L_q`; IPM: `L_q>L_d`, par de reluctancia conservado. Entradas abc transformadas con el ángulo del rotor.

**Inducción.** Estados de flujo `ψ_ds, ψ_qs, ψ_dr, ψ_qr`; rotor referido al estator. Tensiones abc transformadas a dq con el ángulo de estator `θ_s` (estado integrado con `ω_s`). `dψ_ds/dt = v_ds − R_s i_ds + ω_s ψ_qs`, `dψ_qs/dt = v_qs − R_s i_qs − ω_s ψ_ds`, `dψ_dr/dt = v_dr − R_r i_dr + (ω_s−ω_e)ψ_qr`, `dψ_qr/dt = v_qr − R_r i_qr − (ω_s−ω_e)ψ_dr`; `T = 1.5p(ψ_dr i_qr − ψ_qr i_dr)`. Corrientes desde la matriz flujo-corriente; deslizamiento = `(ω_s−ω_e)/ω_s`. Pérdidas de cobre: `1.5R_s(i_ds²+i_qs²)` en estator y `1.5R_r(i_dr²+i_qr²)` en rotor referido al estator (Park de amplitud invariante; la normalización del rotor es la misma del par y de la matriz flujo-corriente).

**Síncrona.** Marco del rotor: `θ_r = pθ_m`; `ψ_d = L_d i_d + L_md i_f`, `ψ_q = L_q i_q`, `ψ_f = 1.5L_md i_d + L_f i_f`; `dψ_d/dt = v_d − R_s i_d + ω_e ψ_q`, `dψ_q/dt = v_q − R_s i_q − ω_e ψ_d`, `dψ_f/dt = v_f − R_f i_f`, con `ω_e = pω_m`; `T = 1.5p(ψ_d i_q − ψ_q i_d)`. Pérdidas de cobre: `1.5R_s(i_d²+i_q²)` en estator y rama monofásica `R_f i_f²` en campo. Sin devanados amortiguadores, por lo que no hay arranque asíncrono autónomo.

**Paso a paso.** `L_k = L_0 + L_1 cos(θ_e−offset)`; `ψ_k = L_k i_k + ψ_m cos(θ_e−offset)`; `di_k/dt = (v_k − R i_k − i_k dL_k/dθ ω − dψ_m/dθ ω)/L_k`; `T = Σ[0.5i_k² dL_k/dθ + i_k dψ_m/dθ] − T_det sin(N_r θ)`. El modelo es gobernado por tensión: no impone la secuencia de pasos.

**SRM.** `ψ = ψ(i,θ)` desde `FluxMap`; `di/dt = (v − R i − ∂ψ/∂θ ω)/(∂ψ/∂i)`; `T = Σ ∂W'/∂θ`, con coenergía `W' = ∫ψ di`. `AnalyticSrmFluxMap` usa `ψ = L(θ) i_sat tanh(i/i_sat)` y `L(θ)=L_min+(L_max−L_min)(1+cos(N_rθ))/2`. `TabulatedFluxMap` interpola datos bilinealmente; derivadas y coenergía son numéricas. La coenergía y el par usan `log cosh` estable (`|x|+log1p(e^(−2|x|))−log 2`); el mapa tabulado exige flujo estrictamente creciente con la corriente, contiene el cero, rechaza corrientes fuera del dominio y calcula `dψ/di` unidireccional en las fronteras.

**Mecánica.** `J_eq dω/dt = T_em − T_carga − Bω − T_seca tanh(ω/ε)`; `dθ/dt=ω`. `J_eq = J_rotor + J_carga/relación²`. Cargas constante, lineal, cuadrática, dependiente de posición y par externo configurables.

**Térmica.** `C_i dT_i/dt = P_i + Σ_j G_ij(T_j−T_i) + G_amb_i(T_amb−T_i)`. Nodos configurables (2 o 3). Pérdidas Joule, hierro y mecánicas se asignan a nodos declarados.

## 4. Parámetros y procedencia

Todos los conjuntos de prueba son **reference-virtual**: reproducibles, no datos de fabricante ni límites industriales. `ParameterMetadata` distingue `ReferenceVirtual`, `Manufacturer` y `Experimental`; los parámetros de fabricante e identificados quedan para B22/B26. El perfil DC de referencia de B4 se conserva como caso de prueba (24 V, 5 A, 3000 rpm, R 1,2 Ω, L 4 mH, Ke=Kt 0,055, J 0,0005, B 5e−5, TL 0,1 N·m); no se universaliza.

## 5. Verificación ejecutada

`make test` ejecuta B6 (13 casos, 53 comprobaciones) y B7 (16 casos, 117 comprobaciones), 0 fallos.

B7 cubre: transformadas abc/dq y ondas trapezoidales; carga mecánica e inercia; red térmica; DC régimen de referencia, rotor bloqueado, inversión, PM/independiente/shunt/serie, balance de potencia y pérdida térmica; BLDC ondas, par y determinismo; PMSM SPM/IPM y par de reluctancia; inducción jaula/bobinada, deslizamiento y respuesta dinámica; síncrona campo/estator; paso a paso PM/VR/híbrido, retención y detent; SRM coenergía, saturación, mapa analítico y tabulado; validación de parámetros inválidos.

Las pruebas usan soluciones analíticas, invariantes y consistencia interna. **No** se contrastaron casos numéricos publicados ni hojas de datos; esa validación requiere B22/B26.

## 6. Límites y pendientes

- Sin B8 (electrónica de potencia), B12 (fallas), B14 (controladores), B20 (UI) ni hardware.
- Sin saturación magnética de PM/BLDC/PMSM/inducción; el SRM y el campo DC serie/independiente sí la incluyen.
- Pérdidas de hierro y mecánicas son lumped y térmicas; no modifican las ecuaciones eléctricas salvo donde se declara.
- Síncrona sin amortiguadores; inducción sin efecto piel ni saturación de fuga.
- Los mapas SRM tabulados usan derivadas numéricas; para producción se requieren datos verificables y ajuste.
- La fricción seca está regularizada; no se declara stiction exacta.
- Sin validación física, PL/SIL, conformidad ni aptitud industrial.

## 7. Referencias de las formas estándar

Las ecuaciones implementadas son formas estándar de máquinas eléctricas. Referencias de consulta: A. E. Fitzgerald, C. Kingsley y S. D. Umans, *Electric Machinery*; P. C. Krause, O. Wasynczuk y S. D. Sudhoff, *Analysis of Electric Machinery and Drive Systems*; T. J. E. Miller, *Switched Reluctance Motors and Their Control*; P. P. Acarnley, *Stepping Motors: A Guide to Theory and Practice*. No se tomaron valores numéricos, curvas ni resultados de estas obras; los casos de prueba son analíticos o de consistencia interna.

