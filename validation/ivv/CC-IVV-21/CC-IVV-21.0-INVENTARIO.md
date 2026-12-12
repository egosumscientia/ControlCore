# CC-IVV-21.0 — Inventario contrastable

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Documento:** Cobertura de familias, variantes y capacidades en el contraste directo

**Versión:** 0.1 · **Fecha:** 2026-12-12

**Línea base:** `96a7e0e09ce0143653113f08181403d2992db34d`

---

## 1. Familias y variantes

| Familia | Variantes | Modelo del producto | Experimentos CC-IVV-21 | Estado |
| --- | --- | --- | --- | --- |
| DC | PM, excitación separada, shunt, serie | `DcMotorModel` | 2-01, 2-02, 2-03, 2-06 | Cubierta |
| BLDC | trapezoidal | `BldcMotorModel` | 2-04, 2-05 | Cubierta |
| PMSM | SPM, IPM | `PmsmMotorModel` | 1-04, 3-01, 3-02, 3-05, 6-03, 7-01–7-05 | Cubierta |
| Inducción | jaula de ardilla, rotor bobinado | `InductionMotorModel` | 3-03, 3-04, 3-06 | Cubierta (jaula); rotor bobinado informativo |
| Síncrona | saliente, cilíndrica | `SynchronousMotorModel` | 4-01, 4-02 | Cubierta |
| Paso a paso | PM, reluctancia variable, híbrido | `StepperMotorModel` | 4-03, 4-04 | Cubierta (híbrido y VR); PM informativo |
| SRM | mapa analítico, mapa tabulado | `SrmMotorModel`, `FluxMap` | 4-05, 4-06 | Cubierta (analítico); tabulado informativo |

Las variantes marcadas «informativas» comparten ecuaciones con la variante
contrastada y solo cambian parámetros o el mapa; no se declara un contraste
directo que no se ejecutó.

## 2. Capacidades con contraste directo nuevo

| Capacidad | Evidencia CC-IVV-21 | Tipo |
| --- | --- | --- |
| SIM-01, SIM-02 | 1-04, 1-05 | Integración y convergencia |
| SIM-03 | 1-06, 2-05 | Interpolación y forma de onda |
| MOD-01 | 2-01, 2-02, 2-03 | DC |
| MOD-02 | 2-04, 2-05 | BLDC |
| MOD-03 | 3-01, 3-02, 3-05 | PMSM |
| MOD-04 | 3-03, 3-04, 3-06 | Inducción |
| MOD-05 | 4-01, 4-02 | Síncrona |
| MOD-06 | 4-03, 4-04 | Paso a paso |
| MOD-07 | 4-05, 4-06 | SRM |
| POW-01–POW-10 | 5-01–5-07 | PWM, inversor, rectificador, DC-DC |
| CTL-01–CTL-11 | 6-01–6-06, 7-01–7-05 | Lazos, observadores, límites |
| SEN-03 | 6-04, 6-05 | Observación de posición y velocidad |
| MEC-03 | 4-06 | Par y coenergía |
| QLT-01 | 1-04, 1-05 | Determinismo numérico |

No se declaran cubiertas las capacidades que no tienen salida contrastable:
SEN-05 (calibración), FW-04 (HIL), COM-04 (PROFINET), protecciones normativas,
EMC y térmica experimental. Permanecen delimitadas como en CC-IVV-20.

## 3. Herramientas ejecutadas

| Herramienta | Versión | Uso | Aislamiento |
| --- | --- | --- | --- |
| SciPy | 1.18.1 | ODE, optimización, raíces, estadística | `.controlcore/ivv-venv` |
| mpmath | 1.4.1 | Precisión arbitraria y cuadratura | `.controlcore/ivv-venv` |
| python-control | 0.10.2 | LTI, lazos, observadores | `.controlcore/ivv-venv` |
| motulator | 0.30.0 | PMSM e inducción | `.controlcore/ivv-venv` |
| GNU Octave | 11.3.0 | Álgebra, PWM, autovalores | sistema |
| Octave control | 4.3.0 | Márgenes y discretización | `.controlcore/octave` |
| ngspice | 47 | Circuitos conmutados | sistema |

OpenModelica y MSL no se ejecutan. No se presenta ninguna salida suya.

## 4. Resultado esperado y criterio de cierre

El cierre exige: contraste directo real en las siete familias, al menos un
comparador externo por dominio, resultados originales conservados, manifiestos
válidos y un dictamen que distinga esta evidencia de los 91 registros
históricos. Una discrepancia no se convierte en conformidad por cambio de
tolerancia.
