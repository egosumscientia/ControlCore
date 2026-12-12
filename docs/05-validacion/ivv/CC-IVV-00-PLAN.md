# CC-IVV-00 — Plan maestro de oleadas y experimentos

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Plan maestro definitivo

**Versión:** 0.2

**Revisión:** CC-IVV-00.1 (2026-12-12) — Plan revisado: 91 experimentos, 42,5 h/4,2 GB, tolerancias y seis fundamentos.

**Línea base de revisión:** `c9e9f312d2b2ef53e5954a5ee20c8a4f7132fc1c`

**Estado:** Completado documentalmente — pendiente de aprobación

**Línea base original:** `ed7a8f94ded0958bf9d51d5b02cba12321f6351f`

**Fecha:** 2026-12-12

---

## 1. Estructura

El programa se ejecuta en 19 oleadas después de CC-IVV-00.1. Cada oleada produce
un informe, un manifiesto SHA-256 y un conjunto de resultados clasificados. Las
tolerancias se pre-registran por experimento conforme a
[`CC-IVV-00-PROTOCOLO.md`](CC-IVV-00-PROTOCOLO.md).

La matriz de capacidades está en
[`CC-IVV-00-INVENTARIO.md`](CC-IVV-00-INVENTARIO.md); los comparadores y sus
límites, en [`CC-IVV-00-COMPARADORES.md`](CC-IVV-00-COMPARADORES.md).

## 2. Oleadas

| Oleada | Dominio | Objetivo | Dependencias | Presupuesto | Cierre |
| --- | --- | --- | --- | --- | --- |
| CC-IVV-01 | Álgebra y transformaciones | Verificar Clarke/Park, marcos, unidades, geometría y serialización | CC-IVV-00 | 1 h / 100 MB | Identidades exactas; 0 NC-A/B |
| CC-IVV-02 | Métodos numéricos | Verificar orden, convergencia, interpolación, precisión y optimización | 01 | 2 h / 200 MB | Orden y convergencia dentro de clase; 0 NC-A/B |
| CC-IVV-03 | Circuitos y energía | Verificar KCL/KVL, rectificadores, enlace, convertidores y balance | 02 | 3 h / 300 MB | Balance ≤ 0,5 %; 0 NC-A |
| CC-IVV-04 | Mecánica, cargas y térmica | Verificar inercia, cargas, fricción, red térmica y multieje | 02 | 2 h / 200 MB | Régimen y transitorio en clase; 0 NC-A |
| CC-IVV-05 | Modelos electromagnéticos | Verificar las 7 familias y sus variantes | 02, 04 | 4 h / 500 MB | Cada familia en clase o NC justificada |
| CC-IVV-06 | Familias y variantes | Verificar 16 variantes, par, eficiencia y límites | 05 | 3 h / 300 MB | 16/16 cubiertas; NC registradas |
| CC-IVV-07 | Electrónica de potencia | Verificar conmutación, promediado, fallas y bus | 03 | 3 h / 300 MB | 0 NC-A; fallas clasificadas |
| CC-IVV-08 | PWM y modulación | Verificar SPWM/SVPWM, six-step, microstepping, histéresis y dead time | 07 | 2 h / 200 MB | Espectros y límites en clase; 0 NC-A |
| CC-IVV-09 | Envolventes operativas | Verificar límites de tensión, corriente, velocidad, par y aplicación | 06, 08 | 1,5 h / 100 MB | Envolventes declaradas; NC de campo registradas |
| CC-IVV-10 | Reguladores y sintonización | Verificar PI/PID, ARX, márgenes, estabilidad discreta y transitorios | 02 | 2 h / 200 MB | Márgenes y métricas en clase; 0 NC-A |
| CC-IVV-11 | Control vectorial | Verificar FOC, V/f, campo, desacoplo y límites | 05, 10 | 3 h / 300 MB | Seguimiento en clase; 0 NC-A |
| CC-IVV-12 | MTPA y optimización | Verificar MTPA, restricciones y optimalidad | 11 | 1,5 h / 100 MB | KKT y límites en clase; NC declaradas |
| CC-IVV-13 | Saturación y anti-windup | Verificar límites escalares/vectoriales, SVM, B15 y firmware | 10, 11 | 1,5 h / 100 MB | 0 NC-A nuevos; F-02/F-04 declarados |
| CC-IVV-14 | Estabilidad y robustez | Verificar márgenes, Monte Carlo, retardo, ruido y no linealidad | 10, 11 | 2 h / 200 MB | Robustez en clase; 0 NC-A |
| CC-IVV-15 | Transitorios y frenado | Verificar arranque, parada, inversión, cuatro cuadrantes y regeneración | 07, 11 | 2 h / 200 MB | Energía y límites en clase; F-09 declarado |
| CC-IVV-16 | Protecciones y fallas | Verificar guardas, supervisor, estados, watchdog, 50 fallas y protocolos | 13, 14, 15 | 2 h / 200 MB | 0 NC-A abiertas o bloqueo explícito |
| CC-IVV-17 | Ingeniería y proyectos | Verificar dimensionamiento, aplicaciones, multieje, selección, informes, espacial y SFC | 04, 06, 10 | 3 h / 300 MB | 8 aplicaciones y 8 proyectos cubiertos |
| CC-IVV-18 | Precisión y eficiencia | Verificar determinismo, p95, memoria, persistencia, seguridad y UI | Todas | 2,5 h / 300 MB | Reproducible; presupuesto medido |
| CC-IVV-19 | Auditoría y dictamen | Consolidar cobertura, NC, afirmaciones y white paper | Todas | 1,5 h / 100 MB | Dictamen sin exceso de evidencia |

**Total estimado:** 42,5 horas de CPU y 4,2 GB de artefactos, dentro del
presupuesto de 30–45 h y 5 GB. La reducción se obtiene sin recortar cobertura:
reutilización E2/E3-S, tres niveles de convergencia, parada temprana y artefactos
comprimidos. Las cifras son planificación, no medición.

## 3. Catálogo de experimentos

Cada experimento se ejecuta con las condiciones C1–C5 que le apliquen y se
clasifica con las clases del protocolo. La trazabilidad individual capacidad →
experimento está en [`CC-IVV-00.1-TRAZABILIDAD.md`](CC-IVV-00.1-TRAZABILIDAD.md).
La columna «Tol.» usa las clases TA, TN, TP-A/B/C, TC, TO, TS, TW, TI, TG o TX,
concretadas en los perfiles P1–P13 de
[`CC-IVV-00.1-TOLERANCIAS.md`](CC-IVV-00.1-TOLERANCIAS.md).

### 3.1. CC-IVV-01 — Álgebra y transformaciones

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-01-01 | Clarke/Park, amplitud invariante, potencia y par | SIM, MOD, CTL | mpmath / SciPy | Error relativo, identidad `Σi²=3/2(id²+iq²)`, potencia | TA | Conforme si ≤ 1e-12 |
| IVV-01-02 | Marcos, ángulos, signos y envoltura 2π | MOD, CTL | SciPy / mpmath | Error angular, continuidad, inversión | TA | Conforme si ≤ 1e-12 rad |
| IVV-01-03 | Unidades, dimensiones y conversiones | Todas | SI / análisis dimensional | Coherencia, factores, redondeo | TX | 100 % de filas |
| IVV-01-04 | Geometría, transformaciones y canonicalización | SPA | Python/Octave independiente | Distancias, ángulos, orden, hash | TG | Exacto; 0 discrepancia |
| IVV-01-05 | Serialización canónica y SHA-256 | SIM, INF, SPA | hashlib / vector independiente | Igualdad byte a byte | TI | Exacto |

### 3.2. CC-IVV-02 — Métodos numéricos

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-02-01 | Orden y convergencia RK4 | SIM | SciPy `solve_ivp` / Octave | Orden observado, error vs paso | TN | Orden 4 ± 0,2 |
| IVV-02-02 | Rigidez, conmutación y sensibilidad al paso | SIM, POW | SciPy Radau/LSODA | Error, estabilidad, coste | TN | Sin divergencia; error en clase |
| IVV-02-03 | Interpolación y derivadas del mapa SRM | SIM, MOD | SciPy | Error de interplación, par, coenergía | TN/TP-B | ≤ 1 % / ≤ 1 % |
| IVV-02-04 | Precisión, round-off y cancelación | SIM, CTL | mpmath | Error relativo, condición | TA | ≤ 1e-12 o justificado |
| IVV-02-05 | Optimización, sistemas y condicionamiento | SIM, ENG | SciPy / Octave | Residuo, convergencia, KKT | TO | ≤ 1e-6 |

### 3.3. CC-IVV-03 — Circuitos y conservación energética

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-03-01 | KCL/KVL y rectificadores | POW | ngspice | Tensión, corriente, rizado | TP-C | ≤ 5 % régimen |
| IVV-03-02 | Enlace DC, ESR y energía | POW | ngspice / OpenModelica | `V(t)`, energía, descarga | TP-C | ≤ 5 % / ≤ 0,5 % energía |
| IVV-03-03 | DC-DC CCM/DCM | POW | ngspice | Duty, tensión, corriente, pérdidas | TP-C | ≤ 5 % |
| IVV-03-04 | Puente H e inversor | POW | ngspice | Cuatro cuadrantes, dead time, armónicos | TP-C | ≤ 5 % / espectro |
| IVV-03-05 | Balance fuente–enlace–accionamiento | POW | ngspice / SciPy | Potencia instantánea y media, residual | TP-C | ≤ 0,5 % |

### 3.4. CC-IVV-04 — Mecánica, cargas y térmica

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-04-01 | Inercia, engranaje y carga reflejada | MEC, CTL | OpenModelica / SciPy | Aceleración, par, energía | TP-B | ≤ 1 % |
| IVV-04-02 | Leyes de carga constante/lineal/cuadrática/posicional | MEC, ENG | OpenModelica / SciPy | Par, potencia, dominio | TP-B | ≤ 1 % |
| IVV-04-03 | Fricción, stiction y freno de retención | MEC | OpenModelica / SciPy | Curva `T(ω)`, retención, reversión | TP-B | ≤ 3 % transitorio |
| IVV-04-04 | Red térmica y pérdidas | MEC, THM | OpenModelica / SciPy | `ΔT(t)`, `τ`, equilibrio | TP-B | ≤ 3 % / ≤ 1 K |
| IVV-04-05 | Acoplamiento multieje | CTL, ENG | OpenModelica / SciPy | Error de seguimiento, par, energía | TP-B | ≤ 3 % |

### 3.5. CC-IVV-05 — Modelos electromagnéticos

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-05-01 | DC PM/independiente/shunt/serie | MOD-01 | OpenModelica / SciPy | `i(t)`, `ω(t)`, par, campo | TP-B | ≤ 1 % régimen; ≤ 3 % transitorio |
| IVV-05-02 | BLDC trapezoidal | MOD-02 | SciPy / OpenModelica | FEM, corrientes, par, conmutación | TP-B/C | ≤ 2 % régimen; ≤ 5 % transitorio |
| IVV-05-03 | PMSM SPM/IPM | MOD-03 | motulator | dq, par, reluctancia, eficiencia | TP-B | ≤ 1 % régimen; ≤ 3 % transitorio |
| IVV-05-04 | Inducción jaula/bobinada | MOD-04 | motulator / OpenModelica | Flujos, par, deslizamiento, corriente | TP-B | ≤ 1 % régimen; ≤ 3 % transitorio |
| IVV-05-05 | Síncrona de rotor excitado | MOD-05 | OpenModelica | Campo, dq, par, corriente | TP-B | ≤ 1 % régimen; ≤ 3 % transitorio |
| IVV-05-06 | Paso a paso PM/VR/híbrido | MOD-06 | SciPy / OpenModelica | Inductancia, detent, par, pérdida de paso | TP-B | ≤ 2 % régimen; ≤ 5 % transitorio |
| IVV-05-07 | SRM analítico/tabulado | MOD-07 | SciPy | Flujo, coenergía, par, saturación | TP-B | ≤ 2 %; invariante `ψ(0)=0` |

### 3.6. CC-IVV-06 — Siete familias y 16 variantes

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-06-01 | Mapa par–velocidad de las 16 variantes | MOD, CTL | motulator / OpenModelica / SciPy | Par, potencia, velocidad, límites | TP-B/C | 16/16; ≤ 2 % (TP-B) / ≤ 5 % (TP-C) |
| IVV-06-02 | Eficiencia y pérdidas | MOD, MEC | OpenModelica / SciPy | Cobre, hierro, mecánicas, eficiencia | TP-B | ≤ 1 punto porcentual |
| IVV-06-03 | Sensibilidad a parámetros | MOD, MEC | SciPy | `∂y/∂p`, ranking, bandas | TP-B | En clase; declarar |
| IVV-06-04 | Saturación y límites de modelo | MOD | OpenModelica / SciPy | Curva de saturación, validez | TP-B | ≤ 2 % en dominio |

### 3.7. CC-IVV-07 — Electrónica de potencia

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-07-01 | Conmutación explícita vs promediado | POW | ngspice / OpenModelica | Rizado, media, espectro | TP-C | ≤ 5 % media; espectro declarado |
| IVV-07-02 | Fallas eléctricas | POW, PRT | ngspice | Abierto/cerrado, pérdida de fase, cortocircuito | TP-C | 0 NC-A; firma declarada |
| IVV-07-03 | Frenado dinámico y chopper | POW | ngspice | Energía, `Vbus`, corriente | TP-C | ≤ 5 % / ≤ 0,5 % energía |
| IVV-07-04 | Acoplamiento y estabilidad del bus | POW | ngspice / OpenModelica | Impedancia, oscilación, margen | TP-C | Sin divergencia; margen declarado |

### 3.8. CC-IVV-08 — PWM, conmutación y modulación

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-08-01 | SPWM/SVPWM, índice y armónicos | POW, CTL | ngspice / SciPy FFT | THD, fundamental, límite lineal | TP-C | ≤ 5 %; límite `2/√3` |
| IVV-08-02 | Six-step BLDC | CTL, MOD | SciPy / ngspice | Sectores, conmutación, par | TP-C | ≤ 5 % |
| IVV-08-03 | Microstepping e histéresis SRM | CTL, MOD | SciPy | Corriente, par, banda, residual | TP-B/C | ≤ 5 % / residual declarado |
| IVV-08-04 | Dead time, blanking y rueda libre | POW | ngspice | Distorsión, pérdida, seguridad | TP-C | ≤ 5 %; 0 NC-A |

### 3.9. CC-IVV-09 — Envolventes y restricciones

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-09-01 | Envolvente tensión/corriente/velocidad | CTL, MOD | SciPy / motulator | Región factible, violaciones | TP-B | 0 violación |
| IVV-09-02 | MTPA y límite de corriente | CTL | SciPy / mpmath | Magnitud de `idq`, ángulo, KKT | TO | ≤ 1e-6; NC si excede |
| IVV-09-03 | Debilitamiento de campo | CTL, MOD | motulator | Velocidad alcanzable, `id`, tensión | TP-B | Contraste de la envolvente implementada |
| IVV-09-04 | Envolventes de aplicación | ENG | SciPy | Límites, margen, validez | TP-B | 100 % declaradas |

### 3.10. CC-IVV-10 — Reguladores y sintonización

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-10-01 | Márgenes continuos | CTL | python-control | MF, MG, cruce | TC | ≤ 2 % / 0,5° |
| IVV-10-02 | Estabilidad discreta y retardo | CTL, ENG | Octave control | Radio espectral, márgenes | TC | ≤ 2 % / 0,5° |
| IVV-10-03 | Identificación ARX/OLS | ENG | SciPy / mpmath | Parámetros, residuo, validación | TC | ≤ 1 % / residuo blanco |
| IVV-10-04 | Sobreimpulso, asentamiento, subida y rechazo | CTL | python-control / SciPy | Métricas temporales | TC | ≤ 1 punto / ≤ 5 % |
| IVV-10-05 | Algoritmos de sintonización y PID | ENG | SciPy / Octave | Distinguibilidad, `kd`, convergencia | TC | Algoritmo declarado = ejecutado |

### 3.11. CC-IVV-11 — Control vectorial

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-11-01 | FOC PMSM | CTL, MOD | motulator | `id/iq`, par, velocidad, error | TP-B/TC | ≤ 1 % / ≤ 0,1 % |
| IVV-11-02 | V/f de inducción | CTL, MOD | motulator | Velocidad, deslizamiento, par | TP-B/TC | ≤ 2 % / ≤ 0,5 % |
| IVV-11-03 | Síncrona con campo | CTL, MOD | OpenModelica | Campo, `id/iq`, par | TP-B/TC | ≤ 1 % / ≤ 0,5 % |
| IVV-11-04 | Desacoplo dq y límites | CTL | motulator / SciPy | Error de corriente, acoplamiento | TC | ≤ 1 % |
| IVV-11-05 | Observadores y sensorless | CTL | motulator | Ángulo/velocidad estimados | TP-B | Contraste de observadores implementados |
| IVV-11-06 | Control DC, BLDC, paso a paso y SRM | CTL, MOD | OpenModelica / SciPy | Corriente, par, conmutación, seguimiento | TP-B/C | En clase; 0 NC-A |

### 3.12. CC-IVV-12 — MTPA y optimización restringida

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-12-01 | MTPA analítico vs numérico | CTL | SciPy / mpmath | `id`, `iq`, par, error | TO | ≤ 1e-6 |
| IVV-12-02 | Óptimo con corriente y tensión | CTL | SciPy `optimize` | KKT, violación, objetivo | TO | ≤ 1e-6 |
| IVV-12-03 | Campo debilitado y límites | CTL | motulator | Región, `id`, velocidad | TP-B | Contraste de MTPV y envolvente |

### 3.13. CC-IVV-13 — Saturación, anti-windup y limitación vectorial

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-13-01 | Anti-windup escalar/vectorial | CTL | python-control / SciPy | Integrador, recuperación, error | TC | ≤ 2 % / sin windup |
| IVV-13-02 | SVM y límite del lazo dq | CTL | SciPy | Magnitud de `vdq` aplicada, integrador | TC | ≤ 2 %; NC si excede |
| IVV-13-03 | Límites B15 y envolvente | CTL, PRT | SciPy / host | Duty, corriente, recuperación | TC | ≤ 2 %; 0 NC-A |
| IVV-13-04 | Saturación de firmware y enable | FW, PRT | Host tests | Enable, duty, saturación | TC | 0 NC-A; F-01 declarado |

### 3.14. CC-IVV-14 — Estabilidad, dinámica y robustez

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-14-01 | Márgenes y robustez paramétrica | CTL | python-control / Octave | MF, MG, sensibilidad | TC | ≤ 2 % / 0,5° |
| IVV-14-02 | Monte Carlo e incertidumbre | CTL, ENG | SciPy / JCGM 101 | Distribución, cuantiles, cobertura | TS | Cobertura declarada |
| IVV-14-03 | Retardo, ruido y cuantización | CTL, SEN | SciPy | Margen, error, jitter virtual | TC | ≤ 5 % |
| IVV-14-04 | No linealidad, saturación y fricción | CTL, MEC | SciPy / OpenModelica | Estabilidad, ciclos límite | TC | Sin divergencia; declarar |

### 3.15. CC-IVV-15 — Transitorios, frenado y regiones

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-15-01 | Arranque, parada e inversión | CTL, MOD | SciPy / OpenModelica | Tiempo, corriente, par, energía | TP-B | ≤ 3 % |
| IVV-15-02 | Frenado dinámico y regenerativo | POW, CTL | ngspice / OpenModelica | Energía, `Vbus`, tiempo | TP-C | ≤ 5 % / ≤ 0,5 % energía |
| IVV-15-03 | Cuatro cuadrantes | POW, CTL | ngspice / motulator | Potencia, par, corriente | TP-C | ≤ 5 % |
| IVV-15-04 | Límites de regeneración | POW | ngspice | Absorción, sobretensión | TP-C | 0 NC-A; límite declarado |

### 3.16. CC-IVV-16 — Protecciones, estados y fallas

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-16-01 | Umbrales, temporizadores e histéresis | PRT | Invariantes / host | Disparo, retardo, reset | TC | 0 NC-A |
| IVV-16-02 | Máquina de estados y arbitraje | PRT | Propiedades / host | Transiciones, prioridad, parada | TC | 0 NC-A |
| IVV-16-03 | 50 tipos de falla / 35 escenarios | PRT, COM | Ejecución dirigida | Detección, efecto, digest | TC | Cobertura 50/50 declarada |
| IVV-16-04 | Watchdog, reset y estado seguro | FW, PRT | Host / fallas | Tiempo, enclavamiento, recuperación | TC | 0 NC-A |
| IVV-16-05 | Regresión RMC-F01/F02/F03 | FW, PRT, CTL | Pruebas focalizadas | Enable, SVM, reset | TC | Sin regresión; verificado en CC-IVV-00.1 |
| IVV-16-06 | Periféricos, buses, drivers e interoperabilidad | PER, DRV, COM | pymodbus / open62541 / contrato | Tramas, CRC, tiempos, errores | TW | Byte-exacto; interoperabilidad declarada |

### 3.17. CC-IVV-17 — Dimensionamiento, multieje y proyectos

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-17-01 | Dimensionamiento electromecánico | ENG | SciPy / Octave | Par, potencia, inercia, `T_rms`, térmica | TP-B | ≤ 0,1 % fórmula; ≤ 1 % modelo |
| IVV-17-02 | Ocho aplicaciones industriales | ENG | OpenModelica / SciPy | Ley de carga, par, potencia, límites | TP-B | 8/8; ≤ 2 % |
| IVV-17-03 | Multieje y ocho proyectos | ENG, SPA | SciPy / Playwright | Sincronización, error, reproducibilidad | TP-B | ≤ 3 % |
| IVV-17-04 | Selección y márgenes | ENG | SciPy | Margen, veredicto, alternativas | TP-B | 100 % trazable |
| IVV-17-05 | Incertidumbre y sensibilidad | ENG | SciPy / mpmath | Jacobiano, RSS, cobertura | TS | ≤ 1e-6 / cobertura declarada |
| IVV-17-06 | Informes, históricos, espacial, SFC y puesta en marcha | INF, REP, SPA, ENG, UI | PostgreSQL / Playwright / contrato | Cobertura, determinismo, figuras, estados | TS/TG/TX | 100 % trazable; determinista |

### 3.18. CC-IVV-18 — Precisión, reproducibilidad y eficiencia

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-18-01 | Determinismo y reproducibilidad | QLT | hashlib / repetición | Hash, diferencias | TI | Bit a bit |
| IVV-18-02 | Eficiencia y p95 | QLT | Benchmark local | Tiempo, p95, throughput | TS | Presupuesto declarado |
| IVV-18-03 | Memoria y asignaciones | QLT | Benchmark local | RSS, allocs, heap | TS | 0 allocs en control |
| IVV-18-04 | Precisión numérica | QLT | mpmath | Error, condición | TA | ≤ 1e-12 o justificado |
| IVV-18-05 | Integridad de artefactos | QLT | hashlib | SHA-256, manifiesto | TI | Exacto |
| IVV-18-06 | Persistencia, autenticación, seguridad y UI | INF, QLT, UI | PostgreSQL / Playwright / fallos | Invariantes, roles, sesiones, accesibilidad | TI/TC/TX | 0 NC-A; cobertura declarada |

### 3.19. CC-IVV-19 — Auditoría y dictamen

| ID | Experimento | Capacidades | Comparador | Métricas | Tol. | Criterio |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-19-01 | Cobertura y trazabilidad | Todas | Auditoría documental | Filas cubiertas, enlaces | TX | 100 % |
| IVV-19-02 | No conformidades | Todas | Auditoría | NC abiertas, severidad | TX | 0 NC-A/B |
| IVV-19-03 | Auditoría de afirmaciones | Todas | Revisión independiente | Afirmación → evidencia | TX | Sin exceso |
| IVV-19-04 | Dictamen y white paper | Todas | makeAutomatic | Decisión | TX | Aprobado |

## 4. Tolerancias y justificación

Las clases y bandas están en el protocolo §6. La asignación concreta por
experimento, con `atol`, `rtol`, normalización, convergencia e incertidumbre,
está en [`CC-IVV-00.1-TOLERANCIAS.md`](CC-IVV-00.1-TOLERANCIAS.md). Reglas
adicionales:

1. **TP-A** solo se usa cuando el comparador implementa las mismas ecuaciones de
   forma independiente; no se usa para modelos con saturación o conmutación.
2. **TP-B** es la clase por defecto para modelos físicos con formulación
   independiente.
3. **TP-C** se usa para conmutación, promediado, dead time y rizado; la banda del
   5 % se justifica por la diferencia entre modelo promediado y circuito
   explícito, no por tolerancia arbitraria.
4. **TC** se usa para control; cuando el comparador es lineal y el sistema tiene
   saturación, se declara la diferencia y se usa el límite superior.
5. **TO** se usa para optimización; una violación de restricción es NC aunque el
   objetivo sea cercano.
6. **TS/TI/TW/TG** son exactos o contractuales; no admiten relajación sin
   aprobación.

La notación **TP-B/C** indica que se aplica TP-B a la formulación continua y
TP-C a la conmutada o promediada, según el caso concreto. Cada protocolo de
experimento fija el valor concreto antes de ejecutar. Un cambio de tolerancia
crea una nueva versión y conserva el resultado original.

## 5. Dependencias y precondiciones

| Precondición | Afecta | Estado | Condición de desbloqueo |
| --- | --- | --- | --- |
| RMC-F01 (enable por saturación) | 13, 16 | Resuelta y verificada (CC-IVV-00.1) | Regresión focalizada en 16 |
| RMC-F02 (SVM vs lazo dq) | 11, 13, 16 | Resuelta y verificada (CC-IVV-00.1) | Regresión focalizada en 16 |
| RMC-F03 (reset de guarda) | 16 | Resuelta y verificada (CC-IVV-00.1) | Regresión con falla persistente en 16 |
| Datos de fabricante | 05, 06, 09, 17 | No disponibles | B22/B26 o datos identificados |
| Normas IEC/ISO/PROFINET | 16, 19 | Bloqueadas | Edición y texto autorizados |
| HIL/hardware | 16, 18, 19 | No disponible | Autorización física y banco |
| OpenModelica/MSL fijados | 03–07, 17 | Pendiente | Instalación y versión fijada |
| SciPy/mpmath/control/motulator | 01–19 | Pendiente | Instalación en `.venv-ivv` |
| Octave control 3.5.0 | 10, 14 | Pendiente | Instalación local |
| pymodbus/open62541 | 16 | Autorizados `TOOL-*` | Instalación y versión fijada |

## 6. Riesgos

| ID | Riesgo | Impacto | Mitigación |
| --- | --- | --- | --- |
| R-01 | Deriva de versiones de herramientas | Reproducibilidad | Lockfile, hash, verificación al inicio de oleada |
| R-02 | Licencia copyleft (Octave, ngspice, OpenModelica) | Uso o distribución | Uso standalone, sin incorporación al producto |
| R-03 | Modelos comparadores comparten literatura | Falsa independencia | Declarar N/I/M; usar formulación alternativa y oráculos analíticos |
| R-04 | Datos de fabricante ausentes | Conclusiones condicionales | Declarar; no extrapolar; B22/B26 |
| R-05 | Regresión de F01–F03 | NC-A y bloqueo | Regresión focalizada en 16; no reabrir sin evidencia |
| R-06 | Normas inaccesibles | Conformidad bloqueada | No declarar; registrar E |
| R-07 | Ampliación de alcance | Coste y dispersión | Congelar inventario; cambios por aprobación |
| R-08 | Presupuesto computacional | Retraso | Oleadas pequeñas, reutilización, límites |
| R-09 | Exceso de confianza en simulación | Afirmaciones indebidas | Separar E3-S/E3-C/E4/E5; auditoría de afirmaciones |
| R-10 | Pérdida o corrupción de evidencia | Trazabilidad | Manifiesto SHA-256, copia, control de versiones |

## 7. Entregables por oleada

Cada oleada entrega:

1. `protocolo.md` con pre-registro.
2. `entorno.json` y `manifiesto.sha256`.
3. `crudo/` y `resultados/`.
4. `informe.md` con clasificación C/NC/I/B/NA.
5. Registro de NC y cambios de alcance.
6. Actualización de la matriz de cobertura.
7. Tabla de evidencia de los seis fundamentos de calidad.

## 8. Criterios de cierre de la campaña

1. 100 % de las 103 capacidades inventariadas con experimento o justificación.
2. 100 % de los experimentos aplicables ejecutados.
3. 0 NC-A y 0 NC-B abiertas en el alcance aceptado.
4. NC-C resueltas o aceptadas.
5. Casos bloqueados con condición de desbloqueo.
6. Trazabilidad completa capacidad → experimento → resultado → conclusión.
7. Cada oleada documenta los seis fundamentos de calidad con evidencia.
8. Sin afirmaciones que excedan la evidencia.
9. Dictamen y white paper aprobados por makeAutomatic.

## 9. Lo que no se autoriza

Este plan no autoriza:

- Modificar código, firmware, esquemas o contratos.
- Corregir código o reabrir hallazgos resueltos; las correcciones de hallazgos abiertos requieren autorización independiente.
- Comprar componentes, energizar, flashear o ejecutar AWS.
- Declarar conformidad, PL/SIL, seguridad funcional o aptitud industrial.
- Usar fuentes no autorizadas.
- Iniciar CC-IVV-01 antes de la aprobación expresa de CC-IVV-00.1.
