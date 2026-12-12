# CC-IVV-21.8 — Dictamen consolidado del contraste directo

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Línea base:** `96a7e0e09ce0143653113f08181403d2992db34d`

**Fecha:** 2026-12-12

---

## 1. Resultado

Se ejecutaron **42 contrastes directos producto–comparador** en las siete
familias de máquina y en los dominios de transformación, integración, potencia,
control, observación y optimización. **42/42** resultaron
conformes con la tolerancia pre-registrada. No se relajó ninguna tolerancia ni
se repitió un experimento conforme sin causa.

La salida del producto procede del código original: cabeceras C++20 incluidas
por la sonda `sondas/cc21_probe.cpp`, `PmsmMotorModel`, `DcMotorModel`,
`BldcMotorModel`, `InductionMotorModel`, `SynchronousMotorModel`,
`StepperMotorModel`, `SrmMotorModel`, `CurrentLoop`, `MotorController`,
`PiController`, `BackEmfObserver`, `ThreePhaseInverterModel`, `RectifierModel`
y `DcDcConverterModel`. No se sustituyó por una reimplementación.

## 2. Distribución por oleada

| Oleada | Experimentos | Conformes | Comparadores |
| --- | --- | --- | --- |
| 21.1 | 6 | 6 | SciPy, mpmath |
| 21.2 | 6 | 6 | SciPy, analytic |
| 21.3 | 6 | 6 | SciPy, motulator |
| 21.4 | 6 | 6 | SciPy, analytic, mpmath |
| 21.5 | 7 | 7 | GNU Octave, ngspice |
| 21.6 | 6 | 6 | GNU Octave control, SciPy, analytic, python-control |
| 21.7 | 5 | 5 | SciPy, mpmath |

## 3. Cobertura

| Familia | Variantes contrastadas | Experimentos |
| --- | --- | --- |
| DC | PM, excitación separada, serie | 2-01, 2-02, 2-03, 2-06 |
| BLDC | trapezoidal | 2-04, 2-05 |
| PMSM | SPM e IPM | 3-01, 3-02, 3-05, 6-03, 7-01–7-05 |
| Inducción | jaula de ardilla | 3-03, 3-04, 3-06 |
| Síncrona | saliente y cilíndrica | 4-01, 4-02 |
| Paso a paso | híbrido; RL de fase | 4-03, 4-04 |
| SRM | mapa analítico | 4-05, 4-06 |

Las variantes no ejecutadas (shunt, rotor bobinado, PM, reluctancia variable,
mapa tabulado) comparten modelo y solo cambian parámetros o mapa; se declaran
informativas y no se cuentan como contraste directo.

## 4. Independencia

| Comparador | N | I | M | Uso |
| --- | --- | --- | --- | --- |
| motulator 0.30.0 | N2 | I2 | M1 | PMSM e inducción |
| SciPy 1.18.1 | N2 | I2 | — | ODE, raíces, optimización, observador |
| mpmath 1.4.1 | N2 | I2 | — | Álgebra, cuadratura, forma cerrada |
| python-control 0.10.2 | N2 | I2 | M0 | Lazo de corriente |
| Octave 11.3.0 + control 4.3.0 | N1 | I2 | M0 | PWM, autovalores |
| ngspice 47 | N2 | I2 | M1 | Inversor, buck, rectificador |

El mínimo exigido N1+I1+M1 se cumple en los contrastes físicos. Las
comparaciones puramente algebraicas declaran M no aplicable y no se presentan
como independencia de modelo físico.

## 5. Coste computacional medido

| Escenario | Pasos | Pared (s) | Real (s) | RSS (MB) |
| --- | --- | --- | --- | --- |
| pmsm_20000 | 20000 | 0.014 | 0.01 | 1.84 |
| induction_10000 | 10000 | 0.007 | - | 1.85 |
| dc_10000 | 10000 | 0.014 | 0.01 | 2.00 |

Medición directa de la sonda sobre el código original en el equipo de trabajo
(Apple M2, macOS 27.2.1). No incluye el tiempo de los comparadores ni del
análisis. Artefactos de pre-registro y de las oleadas 21.1–21.7: **54 archivos, 339.0 KiB**.

## 6. Manifiestos

| Oleada | Archivos | SHA-256 |
| --- | --- | --- |
| 1 | 3 | válido |
| 2 | 3 | válido |
| 3 | 3 | válido |
| 4 | 3 | válido |
| 5 | 3 | válido |
| 6 | 3 | válido |
| 7 | 3 | válido |

Cada oleada tiene su manifiesto sobre resultados, informe y crudo. El
`MANIFIESTO-GLOBAL.sha256` cubre además protocolo, inventario, sonda, scripts,
netlists y referencias de Octave. Los resultados originales, incluidas las
corridas de diagnóstico, se conservan.

## 7. Seis fundamentos

| Fundamento | Evidencia CC-IVV-21 |
| --- | --- |
| I Corrección | 42/42 contrastes directos conformes; errores dentro de P1–P7 |
| II Eficiencia | Sonda medida; 339.0 KiB de evidencia; sin dependencias nuevas en el producto |
| III Arquitectura | 0 cambios en `include`, `src`, `api` y `bindings`; sonda aislada |
| IV Ciencia | 6 herramientas externas ejecutadas; equivalencia de modelos declarada |
| V Integridad | 7 manifiestos válidos; crudo preservado; SHA-256 verificable |
| VI Seguridad | Sin declaraciones de seguridad funcional, EMC, HIL ni certificación |

## 8. Separación de los 91 registros históricos

CC-IVV-21 añade **42 registros nuevos** con identificador propio
`CC21-*`. No reutiliza, reetiqueta ni duplica los 91 registros `IVV-*`; estos
permanecen intactos en `validation/ivv/CC-IVV-01..20`. La cifra consolidada del
programa es 91 históricos + 42 directos, sin doble contabilización.

## 9. Atribución del radio espectral unitario

El radio 1,00000000001 documentado en IVV-10-02 corresponde al polo z=1 del
integrador PI en la matriz de lazo cerrado PI+planta+retardo discretizada por
ZOH a 1 ms, con exceso de 1e−11 por redondeo de doble precisión. Es estabilidad
marginal del integrador, no inestabilidad del lazo. En CC21-6-06 el lazo de
corriente con anti-windup, sin retardo explícito, presenta radios 0,9753,
0,9512, 0,8825 y 0,7788 para 0,1, 0,2, 0,5 y 1 ms; no hay radio unitario. Las
dos afirmaciones describen sistemas distintos y no se contradicen.

## 10. Conciliación de las tolerancias del paso a paso

La revalidación de CC-IVV-20 usó la media de régimen de 200 ms con la métrica
pre-registrada y no cambió tolerancias. CC21-4-03 y CC21-4-04 contrastan el
modelo del paso a paso a nivel de par de retención y de escalón R–L con P4;
son evidencia nueva y no sustituyen la métrica de régimen ni reabren las NC-B.
Los registros originales de CC-IVV-05/06/11 se conservan.

## 11. Limitaciones

- Sin validación experimental, HIL, EMC, térmica, seguridad funcional ni
  certificación. No se declara conformidad IEC/ISO/IEEE.
- OpenModelica y MSL no se ejecutaron; no se presenta salida suya.
- Las variantes informativas no se contrastaron individualmente.
- El contraste es computacional: verifica formulación, implementación y
  números, no el comportamiento físico de un prototipo.
- SEN-05, FW-04 y COM-04 siguen delimitadas.

## 12. Dictamen

La limitación metodológica del white paper v1.1 queda cerrada para el alcance
computacional: existe contraste directo entre las salidas del código productivo
y herramientas externas independientes en las siete familias, con
42/42 conformes, evidencia original preservada y cero
modificaciones al código funcional. La evidencia es complementaria de los 91
registros históricos y no autoriza declaraciones de aptitud industrial.
