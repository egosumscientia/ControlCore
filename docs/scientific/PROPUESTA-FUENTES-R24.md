# Propuesta bibliográfica R24.1–R24.4 — Observadores y control sensorless

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Fecha:** 2026-12-10
**Base:** `66cba12`
**Estado:** propuesta. **No incorporada** a `AUTHORIZED_SOURCES.md`; no se implementó ningún algoritmo. Requiere aprobación del propietario.

## 1. Objetivo y método

Completar la cobertura científica de R24 para inducción (R24.1), SRM (R24.2), BLDC (R24.3) y síncrona de campo devanado (R24.4). Se priorizaron artículos con revisión por pares, publicaciones universitarias y documentación primaria de acceso abierto. Para cada candidato se verificaron autoría, DOI, acceso al texto completo, secciones y ecuaciones, y se evaluaron observabilidad, estabilidad/convergencia, restricciones operativas y costo computacional. La verificación se hizo contra el texto publicado (HTML/PDF) el 2026-12-10; las citas y ecuaciones corresponden a las versiones enlazadas.

**Criterio de selección:** conjunto mínimo que cubra, por familia, (a) modelo y leyes de observación, (b) observabilidad o límites demostrables, (c) estabilidad/convergencia y (d) validación o restricciones operativas. Las revisiones se aceptan para el mapa de métodos; las leyes que se implementarían deben provenir de una fuente primaria con ecuaciones.

## 2. Conjunto mínimo propuesto

| ID | Referencia | DOI / acceso | Tipo y revisión | Secciones y ecuaciones verificadas | Aporte | Límites declarados |
|---|---|---|---|---|---|---|
| **B24-IM-01** | U. Sengamalai, G. Anbazhagan, T. M. Thamizh Thentral, P. Vishnuram, T. Khurshaid, S. Kamel, “Three Phase Induction Motor Drive: A Systematic Review on Dynamic Modeling, Parameter Estimation, and Control Schemes”, *Energies* 15(21):8260, 2022. | [10.3390/en15218260](https://doi.org/10.3390/en15218260); CC BY 4.0; texto completo verificado. | Revisión sistemática, revista con revisión por pares. | §2.2 modelo en marcos de referencia; §4.2.2 observador en lazo abierto, observador de flujo adaptativo, SMO, EKF, MRAS y MRAS con soft-computing; ecs. (35), (36), (41), (53), (71)–(74); §5 resultados de hardware; §7 limitaciones. | Leyes de observador de flujo/velocidad y comparación de MRAS, SMO y EKF; validación experimental; cuantifica sensibilidad a parámetros, integrador puro, chattering y carga de cómputo del EKF. | Sin análisis formal de observabilidad; estabilidad descrita por polos y Lyapunov sin demostración completa; no cuantifica coste de ejecución. |
| **B24-IM-02** | M. Koteich, G. Duc, A. Maloum, G. Sandou, “Observability of Sensorless Electric Drives”, arXiv:1602.04468 [math.DS], 2016. | [10.48550/arXiv.1602.04468](https://doi.org/10.48550/arXiv.1602.04468); texto completo en [ar5iv](https://ar5iv.labs.arxiv.org/html/1602.04468). | Preprint primario (Renault/L2S); **no es revisión por pares**. | Modelo IM (34a)–(34d); matriz de observabilidad (40); determinante (41); condición (42); línea de no observabilidad (43). WRSM (11a)–(15), (29)–(30). Validación con EKF en simulación y datos experimentales Renault. | Demuestra que la IM pierde observabilidad en frecuencia de estator nula y define la línea de no observabilidad en el plano (ωr, Tm); explica fallos de EKF/MRAS a baja velocidad. | Preprint; sin demostración formal de convergencia; el EKF depende de covarianzas sintonizadas; no cuantifica coste. Se propone como fuente de **observabilidad**, no como única base de implementación. |
| **B24-WFSM-01** | M. Koteich, A. Maloum, G. Duc, G. Sandou, “Observability Analysis of Sensorless Synchronous Machine Drives”, *14th European Control Conference (ECC)*, Linz, 2015, pp. 3560–3565. | [10.1109/ECC.2015.7331085](https://doi.org/10.1109/ECC.2015.7331085); manuscrito abierto en [arXiv:1512.03666](https://arxiv.org/abs/1512.03666). | Conferencia con revisión por pares; texto completo del autor verificado. | Modelo WRSM (4)–(11); matriz parcial (16)–(18); condición (21)–(32); inyección de campo (43); EKF (36)–(42). | Analiza la observabilidad local del WRSM y el vector de observabilidad; identifica el reposo con corrientes constantes como singular; propone inyección de alta frecuencia en el devanado de campo; valida con EKF. | Sin demostración formal de estabilidad/convergencia; validación solo en simulación; no cuantifica coste; la inyección tiene compromisos de pérdidas/vibración. |
| **B24-WFSM-02** | N. Lopac, N. Bulić, N. Vrkić, “Sliding Mode Observer-Based Load Angle Estimation for Salient-Pole Wound Rotor Synchronous Generators”, *Energies* 12(9):1609, 2019. | [10.3390/en12091609](https://doi.org/10.3390/en12091609); CC BY 4.0; texto completo verificado. | Artículo de investigación, revista con revisión por pares. | Modelo αβ (3)–(6); SMO (7)–(11); Lyapunov (12)–(17); extracción de FEM y filtros (18)–(22); ángulo de carga (23)–(26); sensibilidad (27)–(29). | Estructura SMO completa, condición de ganancia `K>max(|eα|,|eβ|)` y análisis de sensibilidad a Rs y Lq (80–120 %); alternativa de menor coste que EKF/Luenberger. | Estima ángulo de carga, no posición absoluta; sin análisis de observabilidad; sin experimentos (solo Simulink); sin coste cuantificado. |
| **B24-SRM-01** | X. Tang, X. Sun, M. Yao, “An Overview of Position Sensorless Techniques for Switched Reluctance Machine Systems”, *Applied Sciences* 12(7):3616, 2022. | [10.3390/app12073616](https://doi.org/10.3390/app12073616); CC BY 4.0; texto completo verificado. | Revisión, revista con revisión por pares. | §2.2 modelo; §3.1.1 flujo-corriente-posición; §3.1.4 observadores; §3.2 inyección de pulsos; ecs. (1)–(12); tablas comparativas. | Mapa completo de métodos por región de velocidad; modelo de flujo/inductancia y ecuaciones de inyección; criterios de selección y compromisos. | Sin análisis formal de observabilidad ni estabilidad; sin coste cuantitativo; los resultados son compilados, no un experimento único. |
| **B24-SRM-02** | A. Chaibet, M. Boukhnifer, N. Ouddah, E. Monmasson, “Experimental Sensorless Control of Switched Reluctance Motor for Electrical Powertrain System”, *Energies* 13(12):3081, 2020. | [10.3390/en13123081](https://doi.org/10.3390/en13123081); CC BY 4.0; texto completo verificado. | Artículo de investigación, revista con revisión por pares. | Modelo (1)–(3); EKF (5)–(8); SMO (9)–(25); Lyapunov (18)–(19); montaje experimental §4; Tabla 1. | Implementación completa de EKF y SMO sobre un SRM 8/6, con ensayos experimentales a 100 µs, perturbación de 2,5 N·m, variación de parámetros del 25 % y perfil NEDC; errores de velocidad SMO 0,1/0,2/2 % y EKF 3/0,15/0,1 % en baja/media/alta velocidad. | Sin análisis formal de observabilidad ni estrategia de arranque a velocidad nula; sin coste de ejecución cuantificado; el modelo requiere curvas FEM. |
| **B24-BLDC-01** | J. C. Gamazo-Real, E. Vázquez-Sánchez, J. Gómez-Gil, “Position and Speed Control of Brushless DC Motors Using Sensorless Techniques and Application Trends”, *Sensors* 10(7):6901–6947, 2010. | [10.3390/s100706901](https://doi.org/10.3390/s100706901); CC BY 3.0; texto completo verificado. | Revisión, revista con revisión por pares. | §3.1 detección de cruce por cero; §4.1 SMO; §4.2 EKF; §4.3 MRAS; §4.4 observadores adaptativos; ecs. (3)–(11); §5 comparación y arranque. | Cubre ZCD, tercer armónico, integración de FEM, SMO/EKF/MRAS/AFFO, estabilidad Popov/Lyapunov, arranque en lazo abierto, rangos de velocidad y limitaciones de coste/ruido. | Sin análisis de observabilidad formal; la mayoría de resultados son compilados; el ZCD exige sensado de tensión de fase y filtrado con retardo. |

## 3. Aplicabilidad a los modelos existentes

### R24.1 — Inducción

- **Modelo actual:** `InductionMotorModel` en marco estatórico, control V/f y `FamilyBench` con tensiones/corrientes de fase. Los observadores de B24-IM-01 usan el modelo en αβ/dq y alimentación de tensión/corriente, por lo que son acoplables al banco sin cambiar la planta.
- **Observabilidad:** B24-IM-02 demuestra la singularidad en `ωs=0` (ec. 42) y la línea de no observabilidad (ec. 43). Cualquier implementación debe declarar inválida la estimación en esa región y no sustituirla por un valor sintético.
- **Estabilidad/convergencia:** B24-IM-01 reúne leyes MRAS/SMO con Lyapunov/polos; B24-IM-02 no demuestra convergencia. La ley concreta debe citarse de una fuente primaria con análisis; el conjunto propuesto es suficiente para diseñar y contrastar, no para declarar estabilidad global.
- **Coste:** el EKF es el de mayor carga; MRAS y SMO son más ligeros. B24-IM-01 lo describe cualitativamente; el coste real debe medirse en el hardware objetivo.

### R24.2 — SRM

- **Modelo actual:** `SrmMotorModel`, `FluxMap` y control por histéresis. B24-SRM-01 §3.1.1 usa exactamente la inversión flujo-corriente-posición; B24-SRM-02 usa un modelo con curvas FEM y EKF/SMO.
- **Observabilidad:** ninguna de las dos fuentes la analiza formalmente. La física del SRM (FEM y flujo nulos sin excitación) exige inyección o excitación para estimar a baja velocidad; el conjunto no permite demostrar observabilidad en reposo, solo declarar la región no observable.
- **Estabilidad/convergencia:** B24-SRM-02 aporta Lyapunov para el SMO y validación experimental; B24-SRM-01 describe el principio de convergencia al modo deslizante sin demostración.
- **Coste:** B24-SRM-02 no lo cuantifica; B24-SRM-01 solo complejidad algorítmica. Debe medirse.

### R24.3 — BLDC

- **Modelo actual:** control de seis pasos y puente trifásico; no se mide tensión terminal de fase en el HAL actual, solo bus y corrientes. La detección ZCD de B24-BLDC-01 requiere esa tensión (o un neutro virtual), por lo que su implementación exigiría una extensión de HAL, fuera del alcance de esta propuesta.
- **Observabilidad:** sin sección formal; la FEM es proporcional a la velocidad y nula en reposo; el arranque en lazo abierto es obligatorio (B24-BLDC-01 §5.2).
- **Estabilidad/convergencia:** SMO con Popov y observadores adaptativos con Lyapunov (B24-BLDC-01 §§4.1, 4.4); EKF y MRAS con sus limitaciones.
- **Coste:** la revisión describe el coste del EKF y del filtrado ZCD, pero no da cifras de ejecución.

### R24.4 — Síncrona de campo devanado

- **Modelo actual:** `SynchronousMotorModel` con corriente de campo medida y lazo PI de campo; `FamilyBench` puede inyectar corriente de campo. B24-WFSM-01 usa el devanado de campo para la inyección de alta frecuencia y el EKF; B24-WFSM-02 usa la FEM de la máquina y un SMO.
- **Observabilidad:** B24-WFSM-01 demuestra que el reposo con corrientes constantes es singular y que la inyección en el campo hace rotar el vector de observabilidad; B24-WFSM-02 no la analiza. La región observable queda definida por B24-WFSM-01.
- **Estabilidad/convergencia:** B24-WFSM-02 aporta Lyapunov y condición de ganancia; B24-WFSM-01 no demuestra convergencia (solo simulación).
- **Coste:** el EKF requiere Jacobianos e inversión 3×3; el SMO es más simple. Ninguna fuente cuantifica tiempos.

## 4. Contraste con `AUTHORIZED_SOURCES.md`

- Ninguna de las siete referencias está en el catálogo autorizado actual. En las secciones consultadas de `EM-KIRTLEY`, `CT-ASTROM-MURRAY`, `ME-LYNCH-PARK` y `M-FNC` no constan las leyes específicas de MRAS, SMO, EKF o inyección de campo con el detalle de ecuación requerido; las nuevas fuentes cubren ese hueco sin sustituir el modelo físico ni la teoría general de observadores ya autorizados.
- `EM-KIRTLEY` sigue siendo la fuente del modelo físico de las máquinas; `CT-ASTROM-MURRAY` cubre observadores/realimentación de estado de forma general; `M-FNC` cubre la discretización y estabilidad numérica. Las nuevas fuentes aportan las leyes específicas y la observabilidad por familia.
- No se propone sustituir ninguna fuente existente ni declarar conformidad normativa.

## 5. Cobertura y huecos del conjunto

| Criterio | IM | SRM | BLDC | WFSM |
|---|---|---|---|---|
| Autoría/DOI verificados | Sí | Sí | Sí | Sí |
| Texto completo accesible | Sí | Sí | Sí | Sí |
| Ecuaciones del observador | Sí | Sí | Sí | Sí |
| Observabilidad formal | Sí (preprint) | No | No | Sí (ECC) |
| Estabilidad/convergencia | Parcial | Sí (SMO) | Sí (SMO/adaptativos) | Sí (SMO) |
| Restricciones operativas | Sí | Sí | Sí | Sí |
| Coste computacional cuantificado | No | No | No | No |
| Validación experimental | Sí | Sí | Compilada | No (ECC), sí datos Renault en el preprint |

**Huecos que el propietario debe aceptar o resolver:** (i) el único análisis formal de observabilidad de la IM es un preprint; (ii) no hay análisis formal de observabilidad para SRM ni BLDC; (iii) ninguna fuente cuantifica el coste de ejecución en el hardware objetivo; (iv) la validación WFSM del SMO es solo simulación.

## 6. Alternativas evaluadas y no seleccionadas

- **Lefebvre et al., “Observability-Index-Based Control Strategy for Induction Machine Sensorless Drive at Low Speed”, IEEE TIE 64(3):1929–1938, 2017, DOI 10.1109/TIE.2016.2619662.** Fuente peer-reviewed muy pertinente para R24.1; el PDF abierto de HAL y la versión Elsevier no fueron accesibles en este entorno (Anubis/403). No se selecciona hasta verificar el texto completo y las ecuaciones.
- **Xiao et al., “Position-Sensorless Control of Switched Reluctance Motor Drives: A Review”, IEEE TTE 8(1):1209–1227, 2022, DOI 10.1109/TTE.2021.3110867.** Revisión autorizada por pares pero de pago; no se verificó el texto completo.
- **Park, Ban, Doh, “Hybrid Reaching Law of Sliding Mode Position-Sensorless Speed Control for SRM”, Electronics 14(3):577, 2025, DOI 10.3390/electronics14030577.** Abierto y con Lyapunov, pero solo simulación y sin observabilidad; sería complemento, no sustituto de B24-SRM-02.
- **Choi & Nam, “Wound Synchronous Machine Sensorless Control Based on Signal Injection into the Rotor Winding”, Energies 11(12):3278, 2018, DOI 10.3390/en11123278.** Abierto y útil para el arranque/standstill, pero es inyección de señal, no un observador; complemento opcional de B24-WFSM-01, no incluido en el mínimo.

## 7. Recomendación

Aprobar el conjunto de siete referencias como base para R24.1–R24.4. Orden de implementación propuesto, condicionado a la aprobación y a una nueva etapa:

1. **R24.1:** MRAS/observador de flujo adaptativo para inducción, con la región de no observabilidad de B24-IM-02 y validación experimental del banco.
2. **R24.4:** SMO de B24-WFSM-02 y EKF/inyección de campo de B24-WFSM-01, con la condición de observabilidad explícita.
3. **R24.2:** EKF/SMO de B24-SRM-02 sobre el mapa de flujo existente; declarar la región no observable y exigir excitación/inyección.
4. **R24.3:** ZCD/observadores de B24-BLDC-01; requiere una extensión de HAL para tensión terminal de fase, que debe autorizarse por separado.

No se implementó ningún algoritmo, no se modificó código funcional y no se ejecutaron regresiones. **Se espera la autorización del propietario para incorporar las referencias al catálogo y para abrir la etapa de implementación.**
