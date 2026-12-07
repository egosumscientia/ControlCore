# Fundamentos científicos y fuentes autorizadas

**Fecha:** 2026-12-07 · **Intervención:** IV-D.2-R · **Base:** `c8be57d`.

Este documento resume qué formulaciones tienen contraste documental específico tras leer el texto de las fuentes autorizadas. El detalle de cada cadena referencia → ecuación → derivación → implementación está en [`CONTRAST.md`](CONTRAST.md); el estado por fila, en [`TRACEABILITY.md`](TRACEABILITY.md).

## 1. Cobertura real

| Estado | Filas | Significado |
| --- | ---: | --- |
| A — Contrastada y conforme | 53 | Referencia específica y derivación concordante. |
| B — Contrastada con discrepancias | 5 | Referencia específica y divergencia demostrada. |
| C — Parcialmente contrastada | 59 | Algún componente con cita; otro pendiente. |
| D — Sin respaldo suficiente | 4 | No hay texto autorizado que fije la formulación. |
| E — Fuente indispensable inaccesible | 12 | Norma u obra sin edición/texto registrado. |
| F — No aplicable | 18 | Software, presentación o datos sintéticos. |
| **Total** | **151** | 109 modelos + 42 hallazgos. |

**Citas específicas verificadas:** 58 filas (A+B) con sección/ecuación/página. **Contraste parcial:** 59 filas. **Sin contraste cerrado:** 34 filas (D+E+F), con impedimento individual declarado. No se declara validación experimental ni conformidad normativa.

## 2. Fundamento por dominio

| Dominio | Formulación contrastada | Referencia específica | Filas principales | Estado |
| --- | --- | --- | --- | --- |
| Máquinas y transformadas | Park, potencia `3/2`, par, flujos dq, cobre | Kirtley 6.685, Class Notes 9 §3 ecs. (13)–(20); Notes 7 §3.2 ecs. (2)–(19); Notes 10 §3.1; Notes 6 §1; Notes 4 §4–5 | M01–M08, F03, F04, C08 | A en M01–M02, M06–M08; C en M03–M05 |
| Pérdidas y térmica | `I²R`, reluctancia, coenergía, RC | Kirtley Notes 2 §3 y 3; DOE-HDBK-1012 vol. 2 ec. (2-6); Perreault lec. 16 | M09–M13, F05, D04 | C: estructura contrastada; coeficientes declarados |
| Electrónica de potencia | KCL/KVL promediados, buck/boost, rizado, puentes, dead time, SVM | Perreault 6.622 lecs. 5–8, 15–17, 20, 23 | P01–P12, F23, F25, F26, F36 | A en P02–P05, P07; B en P08/F23 |
| Control | Estabilidad, márgenes, PID, anti-windup, muestreo | Åström–Murray §5.3, §10.3, §11.3–11.5 ecs. (11.4), (11.16)–(11.18) | C01–C18, C20, T02, T03, F06, F18, F28, F31, F40 | A en C03–C08, C16, T02, T03; C en C06/C09/C10 |
| Métodos numéricos | Euler, RK4, estabilidad absoluta, interpolación, OLS, punto fijo | Driscoll–Braun *FNC* §3.2, §4.2, §5.2, §6.2, §6.4, §11.3 | N01–N03, F10, F17, F20, T01, M11 | A en N01, F17, F20; C en T01, M11 |
| Mecánica y movimiento | Estática, engranajes, inercia reflejada, perfiles | Lynch–Park *Modern Robotics* §3.3.1, §5.2 ec. (5.26), §8.9.1 ec. (8.102), §9.2.2 ecs. (9.14)–(9.24) | F01, F02, F07, F16, F32, F37, F41, C05, C12, C16, D01, D03, A06, A10 | A en F01/F02/F07/F16/F32/F37/F41, C05, D01, D03, A06, A10 |
| Termodinámica y fluidos | Gas ideal, politrópica, isentrópica, afinidad | DOE-HDBK-1012 vol. 1 pp. 97–101; vol. 3 Bernoulli pp. 21–30 y *Pump Laws* ecs. (3-20)–(3-25); NASA *Compressor Thermodynamics*; DOE motor ch. 8 ec. (8-6) | A02–A04, F09 | A en A02/A03; B en A04/F09 |
| Metrología | SI, GUM, conformidad, cifras significativas | SI Brochure 9.ª §2.3.3–2.3.4; JCGM 100 §5.1.2/§5.2.2; JCGM 106 §8.2/§8.3; NIST SP 811 cap. 7 | D06, F08, F11, F19, F22, F33, F34, H01 | A en F08, F11, D06; C en límites/rango |
| Estadística | Mediana, escala, cuantiles, cobertura | NIST/SEMATECH §1.3.5.1/§1.3.5.6; PostgreSQL 18 §9.21 | F13, F14, H02, H05, H08 | A en F13/H02; D en F14 |
| Integridad de datos | SHA-256 y serialización determinista | FIPS 180-4 §6.2.2; RFC 8785 §3.2.2.3 | F35, H11 | B en F35: SHA-256 conforme; JCS no implementado |
| Funciones elementales | Log/exp, hiperbólicas, periodicidad, interpolación | NIST DLMF §3.3, §4.2, §4.14, §4.28 | F15, F34, M11 | C: fórmula estable contrastada; modelo SRM pendiente |
| Normas y protocolos | IEC/ISO/IEEE/Modbus/PROFINET/MQTT/OPC UA | Sin edición ni texto registrado | F24, F29, F39, C13–C18, E09, X03, X08, X10 | E |
| SRM específico | Mapa de flujo, coenergía tabulada | Davarpanah et al., DOI 10.1049/iet-epa.2020.0059 (sólo DOI) | M09–M11, F15 | C/E: principio general A; mapa específico no |

## 3. Discrepancias registradas

1. **A04/F09:** `Q·Δp/η` (modo `flow_work`) frente a `CW = cp·Tt2[(CPR)^((γ−1)/γ)−1]/ηc` (NASA). El modo `isentropic` coincide; el modo por defecto es aproximado.
2. **P08/F23:** el código satura el índice en `m=1` (SPWM); la SVM plena llega a `2/√3`. La convención es correcta, la cabeza de tensión no está implementada.
3. **M05:** PM brushless senoidal contrastado; proyección trapezoidal BLDC no.
4. **M09–M11/F15:** coenergía general contrastada; mapa SRM específico sin texto.
5. **C02:** Butterworth digital sin texto autorizado.
6. **C01/F30/F38:** encoder y muestreo contrastados; estimador M/T específico no.
7. **F14:** exposición/unión definidas matemáticamente, sin cláusula estadística autorizada.
8. **F11:** aceptación simple (JCGM 106 §8.2) sin banda de guarda (§8.3).
9. **C06/F40:** anti-windup escalar contrastado; vectorial dq pendiente.
10. **F22/F33/F34:** convenio de límites y rango angular no fijado por SI.

## 4. Reglas de lectura

- Una fuente puede respaldar una familia completa, pero **no** se declara una fila contrastada sin sección/ecuación y derivación.
- Las constantes y parámetros de fabricante no se cubren con estas fuentes: requieren hoja de datos autorizada y trazable.
- Las normas no se usan para declarar conformidad, PL/SIL ni aptitud industrial sin edición registrada y texto accesible.
- Las aproximaciones deliberadas (promediado, gas ideal, envolvente de mando, primer orden) se declaran en la fila y no se presentan como modelo exacto.
- Las filas `F` no contienen una ecuación científica contrastable; su verificación es interna y no se eleva a validación.
