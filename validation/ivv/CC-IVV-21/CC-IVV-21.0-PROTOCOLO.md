# CC-IVV-21.0 — Protocolo y pre-registro del contraste directo

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Pre-registro de la campaña CC-IVV-21

**Versión:** 0.2

**Línea base:** `96a7e0e09ce0143653113f08181403d2992db34d`

**Fecha:** 2026-12-12

**Revisión 0.2:** 6-05 se contrasta con una integración independiente de la ley del observador en SciPy, no con python-control: el PLL forma parte de un observador no lineal y una función de transferencia lineal no representa la misma condición. python-control se usa en 6-03 y en la discretización de 6-06. No cambia ninguna tolerancia.

---

## 1. Objeto

CC-IVV-21 ejecuta contrastes computacionales directos entre las salidas de la
implementación productiva de ControlCore y herramientas científicas externas.
Complementa los 91 registros históricos; no los sustituye ni los revalida.

Cada experimento cumple las cuatro condiciones del encargo:

1. La salida de ControlCore procede del código original (cabeceras C++20,
   `FamilyRuntime`, `MotorController` o sonda aislada que enlaza el código).
2. La referencia procede de una herramienta externa ejecutada.
3. Ambos sistemas reciben los mismos parámetros, unidades, condiciones
   iniciales y dominio físico.
4. La comparación es cuantitativa y se registra con las salidas originales.

No se sustituye ControlCore por una reimplementación. La sonda
`validation/ivv/CC-IVV-21/sondas/cc21_probe.cpp` incluye las cabeceras del
producto y solo lee sus salidas. El comparador puede implementar la formulación
de referencia en su propio lenguaje porque esa formulación es la referencia
externa, no la salida del producto.

## 2. Equivalencia de modelos

Antes de cada experimento se declara la correspondencia:

| Familia | Modelo del producto | Referencia externa | Correspondencia |
| --- | --- | --- | --- |
| DC | `DcMotorModel` | SciPy `solve_ivp` sobre las ecuaciones de máquina DC | Ecuaciones del capítulo de máquinas DC; mismos R, L, K, J |
| BLDC | `BldcMotorModel` | SciPy + serie de Fourier trapezoidal (mpmath) | Fases abc, FEM trapezoidal, inductancia propia y mutua |
| PMSM | `PmsmMotorModel` | motulator 0.30.0 `SynchronousMachinePars` | dq rotor, Ld, Lq, ψf, R, p; vectores de amplitud pico |
| Inducción | `InductionMotorModel` | motulator 0.30.0 `InductionMachinePars` (Γ) | Lm(CC)=Ls(mot), Ls(CC)=Ls(mot), Lr(CC)=Ls+Lσ; rotor referido |
| Síncrona | `SynchronousMotorModel` | SciPy/Octave sobre ecuaciones dq con campo | Ld, Lq, Lf, Lm, Rf, p; campo en el rotor |
| Paso a paso | `StepperMotorModel` | SciPy sobre R–L–FEM y par de detent | R, L0, ΔL, ψm, Td, Nr |
| SRM | `SrmMotorModel` + `AnalyticSrmFluxMap` | mpmath/SciPy sobre coenergía | ψ(i,θ)=L(θ)Is tanh(i/Is); T=∂W′/∂θ |
| Potencia | `ThreePhaseInverterModel`, `RectifierModel`, `DcDcConverterModel` | ngspice 47 / Octave 11.3.0 | Circuitos equivalentes con los mismos dispositivos y fuentes |
| Control | `CurrentLoop`, `MotorController`, `BackEmfObserver` | python-control 0.10.2 / SciPy / Octave control 4.3.0 | Misma ley PI, mismo anti-windup, misma discretización |
| MTPA | `MotorController` (modo par, PMSM/IPM) | SciPy `optimize` + mpmath | Mismo objetivo de par y misma restricción de corriente |

Las diferencias de formulación (Γ frente a T, vectores pico frente a RMS,
referencia de rotor, signo de par) se documentan y se eliminan antes de
comparar. Una diferencia de convención no se cuenta como error del producto.

## 3. Pre-registro de experimentos

Perfiles de tolerancia: los de `CC-IVV-00.1-TOLERANCIAS.md` (P1 identidad en doble, P2 precisión arbitraria, P3 EDO,
P4 físico continuo, P5 conmutado, P6 control, P7 optimización). No se relaja
ningún perfil. `E = |x−r|/(atol+rtol|r|) ≤ 1`; en series se exige además
NRMS dentro del perfil.

### 21.1 Transformaciones, integración y convergencia

| ID | Salida del producto | Comparador | Perfil |
| --- | --- | --- | --- |
| CC21-1-01 | `abc_to_dq` en rejilla de ángulos | matriz de Clarke–Park en mpmath 1.4.1 | P1 |
| CC21-1-02 | `dq_to_abc` (ida y vuelta) | inversa analítica en mpmath | P1 |
| CC21-1-03 | invariancia de potencia dq/abc | identidad en mpmath | P1 |
| CC21-1-04 | `Rk4Integrator` sobre PMSM, 3 pasos | SciPy 1.18.1 `solve_ivp` DOP853, rtol 1e-12 | P3, p=4±0,2 |
| CC21-1-05 | `Rk4Integrator` sobre DC, transitorio | SciPy `solve_ivp` DOP853 | P3 |
| CC21-1-06 | `trapezoid_wave`/`bldc_waveforms` | serie de Fourier en mpmath (999 armónicos) | P4 |

### 21.2 Máquinas DC y BLDC

| ID | Salida | Comparador | Perfil |
| --- | --- | --- | --- |
| CC21-2-01 | PMDC: corriente y velocidad de régimen | solución analítica + SciPy | P4 |
| CC21-2-02 | excitación separada: transitorio de inducido y campo | SciPy `solve_ivp` | P3 |
| CC21-2-03 | serie: régimen con carga | SciPy raíz de régimen | P4 |
| CC21-2-04 | BLDC: corrientes de fase en seis pasos | SciPy `solve_ivp` sobre el modelo de referencia | P5 |
| CC21-2-05 | BLDC: FEM y par a velocidad constante | mpmath/Octave serie trapezoidal | P4 |
| CC21-2-06 | observador de FEM DC: velocidad estimada | modelo de Luenberger en python-control | P6 |

### 21.3 PMSM e inducción frente a motulator

| ID | Salida | Comparador | Perfil |
| --- | --- | --- | --- |
| CC21-3-01 | SPM: id, iq, par en régimen | motulator `SynchronousMachinePars` + SciPy | P4 |
| CC21-3-02 | IPM: id, iq, par con saliencia | motulator + SciPy | P4 |
| CC21-3-03 | inducción: par y corriente de estátor en régimen | motulator `InductionMachinePars` + SciPy | P4 |
| CC21-3-04 | inducción: transitorio de corriente de estátor | SciPy `solve_ivp` sobre el modelo T de referencia | P3 |
| CC21-3-05 | PMSM: par a partir de flujos y corrientes | motulator `magnetic_map` | P1 |
| CC21-3-06 | inducción: curva par–deslizamiento (5 puntos) | motulator `magnetic_map` + SciPy | P4 |

### 21.4 Síncrona, paso a paso y SRM

| ID | Salida | Comparador | Perfil |
| --- | --- | --- | --- |
| CC21-4-01 | síncrona saliente: régimen con campo | SciPy raíz de las ecuaciones dq | P4 |
| CC21-4-02 | síncrona cilíndrica: transitorio de campo | SciPy `solve_ivp` | P3 |
| CC21-4-03 | paso a paso híbrido: par de retención | analítico + mpmath | P4 |
| CC21-4-04 | paso a paso: escalón de corriente de fase | SciPy R–L | P4 |
| CC21-4-05 | SRM: coenergía frente a ∫ψ di | mpmath cuadratura | P4 |
| CC21-4-06 | SRM: par frente a ∂W′/∂θ | mpmath derivada numérica | P7 |

### 21.5 Electrónica de potencia, convertidores y PWM

| ID | Salida | Comparador | Perfil |
| --- | --- | --- | --- |
| CC21-5-01 | `sine_phase_duties` | Octave 11.3.0 analítico | P1 |
| CC21-5-02 | `six_step_duties` | Octave tabla de sectores | P1 |
| CC21-5-03 | `voltage_to_svm` y límite lineal | Octave 2/√3 | P1 |
| CC21-5-04 | inversor: tensiones de fase promedio | ngspice 47, puente conmutado promediado | P5 |
| CC21-5-05 | buck: régimen y rizado de corriente | ngspice 47 | P5 |
| CC21-5-06 | rectificador trifásico: tensión media | ngspice 47 | P5 |
| CC21-5-07 | rectificador: estimación de rizado | Octave analítico | P5 |

### 21.6 Regulación, estabilidad, dinámica y observadores

| ID | Salida | Comparador | Perfil |
| --- | --- | --- | --- |
| CC21-6-01 | `CurrentLoop` con retroalimentación prescrita | implementación SciPy de la misma ley | P6 |
| CC21-6-02 | `PiController` con saturación y anti-windup | simulación SciPy | P6 |
| CC21-6-03 | lazo de corriente cerrado sobre PMSM | python-control 0.10.2 | P6 |
| CC21-6-04 | `BackEmfObserver`: ángulo y velocidad | verdad analítica del generador | P6 |
| CC21-6-05 | observador frente a PLL de referencia | integración independiente en SciPy de la ley declarada | P6 |
| CC21-6-06 | autovalores de estabilidad discreta | Octave `eig` | P6 |

### 21.7 MTPA, debilitamiento y límites

| ID | Salida | Comparador | Perfil |
| --- | --- | --- | --- |
| CC21-7-01 | `MotorController` IPM: id, iq de MTPA | SciPy `optimize.minimize` (SLSQP) | P7 |
| CC21-7-02 | par estimado en el punto MTPA | mpmath forma cerrada | P7 |
| CC21-7-03 | límite de tensión en debilitamiento | SciPy raíz | P7 |
| CC21-7-04 | reparto bajo límite de corriente | SciPy proyección | P7 |
| CC21-7-05 | anti-windup con referencia saturada | SciPy simulación | P6 |

## 4. Reglas de ejecución

- Todos los resultados originales se conservan; los fallos no se borran.
- Una discrepancia se diagnostica antes de repetir; no se repiten experimentos
  conformes sin causa.
- No se modifica código funcional. Si aparece un defecto del producto se
  documenta y se detiene la prueba dependiente.
- Las tolerancias se fijan aquí y no se cambian después de ver los resultados.
- Cada oleada deja `resultados.json`, `informe.md`, crudo y manifiesto SHA-256.

## 5. Herramientas y aislamiento

Ejecutadas: SciPy 1.18.1, mpmath 1.4.1, python-control 0.10.2, motulator
0.30.0, GNU Octave 11.3.0 con control 4.3.0, ngspice 47. OpenModelica/MSL no se
instala: no aporta una equivalencia física que no cubran las herramientas ya
presentes y su instalación no está justificada para esta campaña. Se declara
como limitación y no se simula su uso.

Todas las herramientas viven en `.controlcore/ivv-venv`, `.controlcore/octave`
y los binarios del sistema; no se incorporan al producto ni a sus dependencias.
