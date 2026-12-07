# Fundamentos científicos y fuentes autorizadas

**Fecha:** 2026-12-07 · **Intervención:** IV-D.3 · **Base:** `946a7b7`.

Este documento resume qué formulaciones tienen contraste documental específico tras leer el texto de las fuentes autorizadas. El detalle de cada cadena referencia → ecuación → derivación → implementación está en [`CONTRAST.md`](CONTRAST.md); el estado por fila, en [`TRACEABILITY.md`](TRACEABILITY.md).

## 1. Cobertura real

| Estado | Filas | Significado |
| --- | ---: | --- |
| A — Contrastada y conforme | 68 | Referencia específica y derivación concordante. |
| B — Contrastada con discrepancias | 0 | Sin divergencias abiertas. |
| C — Parcialmente contrastada | 50 | Algún componente con cita; otro pendiente. |
| D — Sin respaldo suficiente | 3 | No hay texto autorizado que fije la formulación. |
| E — Fuente indispensable inaccesible | 12 | Norma u obra sin edición/texto registrado. |
| F — No aplicable | 18 | Software, presentación o datos sintéticos. |
| **Total** | **151** | 109 modelos + 42 hallazgos. |

**Citas específicas verificadas:** 68 filas (A+B) con sección/ecuación/página. **Contraste parcial:** 50. **Sin cierre:** 33 (D+E+F), con impedimento individual declarado. No se declara validación experimental ni conformidad normativa.

## 2. Fundamento por dominio

| Dominio | Formulación contrastada | Referencia específica | Filas principales | Estado |
| --- | --- | --- | --- | --- |
| Máquinas y transformadas | Park, potencia `3/2`, par, flujos dq, cobre | Kirtley 6.685, Notes 9 §3 ecs. (13)–(20); Notes 7 §3.2 ecs. (2)–(19); Notes 10 §3.1; Notes 6 §1; Notes 4 §4–5 | M01–M08, F03, F04, C08 | A en M01, M02, M05–M08; C en M03, M04, M09 |
| BLDC trapezoidal | FCEM, 6SC, par | Pozo Fortunić et al., ACC 2022, ecs. (1)–(4) | M05, C07 | A |
| Pérdidas y térmica | `I²R`, reluctancia, coenergía, RC | Kirtley Notes 2 §3 y 3; DOE-HDBK-1012 vol. 2 ec. (2-6); Perreault lec. 16 | M09–M13, F05, D04 | C: estructura contrastada; coeficientes declarados |
| Electrónica de potencia | KCL/KVL promediados, buck/boost, rizado, puentes, dead time, SVM, chopper | Perreault lecs. 5–8, 15–17, 20, 23; Rata DAS 2016 ecs. (1)–(6) | P01–P12, F23, F25, F26, F36 | A en P02–P05, P07, P08, P10; C en P01, P06, P09, P11, P12 |
| Control | Estabilidad, márgenes, PID, anti-windup vectorial, muestreo | Åström–Murray §5.3, §10.3, §11.3–11.5; Bongiorno §3.2.4 ecs. (3.38)–(3.41) | C01–C18, C20, T02, T03, F06, F18, F28, F31, F40 | A en C01–C08, C16, T02, T03; C en C09–C12, C20 |
| Métodos numéricos | Euler, RK4, estabilidad absoluta, interpolación, OLS, punto fijo | Driscoll–Braun *FNC* §3.2, §4.2, §5.2, §6.2, §6.4, §11.3 | N01–N03, F10, F17, F20, T01, M11 | A en N01, F17, F20; C en T01 |
| SRM | Flujo, coenergía, saturación, par | Masic et al., AUTOMATIKA 43(2002), ecs. (3)–(5) | M10, M11, F15 | A |
| Filtros digitales | Bilineal, prewarping, Butterworth, biquad | Gubner §7.1 ec. (7.2), §7.3 ecs. (7.7)–(7.11) | C02 | A |
| Encoder M/T | M, T, M/T | Akkaya–Kazan, Elektronika ir Elektrotechnika 26(1), 2020 | C01, F30, F38 | A |
| Mecánica y movimiento | Estática, engranajes, inercia reflejada, perfiles | Lynch–Park *Modern Robotics* §3.3.1, §5.2 ec. (5.26), §8.9.1 ec. (8.102), §9.2.2 ecs. (9.14)–(9.24) | F01, F02, F07, F16, F32, F37, F41, C05, C12, C16, D01, D03, A06, A10 | A en F01/F02/F07/F16/F32/F37/F41, C05, D01, D03, A06, A10 |
| Termodinámica y fluidos | Gas ideal, politrópica, isentrópica, afinidad | DOE-HDBK-1012 vol. 1 pp. 97–101; vol. 3 Bernoulli y *Pump Laws* ecs. (3-20)–(3-25); NASA *Compressor Thermodynamics*; DOE motor ch. 8 ec. (8-6) | A02–A04, F09 | A |
| Metrología | SI, GUM, conformidad, cifras significativas | SI Brochure 9.ª §2.3.3–2.3.4; JCGM 100 §5.1.2/§5.2.2; JCGM 106 §8.2/§8.3; NIST SP 811 cap. 7 | D06, F08, F11, F19, F22, F33, F34, H01 | A en F08, F11, D06; C en límites/rango |
| Estadística | Mediana, escala, cuantiles, cobertura | NIST/SEMATECH §1.3.5.1/§1.3.5.6; PostgreSQL 18 §9.21 | F13, F14, H02, H05, H08 | A en F13/H02; D en F14 |
| Integridad de datos | SHA-256, serialización determinista | FIPS 180-4 §6.2.2; formato propio documentado | F35, H11 | A en F35 |
| Funciones elementales | Log/exp, hiperbólicas, periodicidad, interpolación | NIST DLMF §3.3, §4.2, §4.14, §4.28 | F15, F34, M11 | A en F15; C en F34 |
| Normas y protocolos | IEC/ISO/IEEE/Modbus/MQTT/OPC UA/PROFINET | Modbus V1.1b3; OASIS MQTT 5.0; OPC UA Online Reference | X03, X10, E09 | C/E: Modbus/MQTT/OPC UA citados; PROFINET sin texto |
| SRM específico | Mapa de flujo, coenergía tabulada | Masic et al.; datos de fabricante no disponibles | M10, M11, F15 | A en la formulación; datos de fabricante pendientes |

## 3. Discrepancias y resoluciones

1. **D-01 (A04/F09):** resuelta. Con propiedades de gas, el compresor usa `isentropic` por defecto; sin ellas conserva `flow_work`, declarado como aproximación de baja razón de presiones.
2. **D-02 (P08/F23):** resuelta. `voltage_to_svm` acepta `m≤2/√3`; el banco usa `SpaceVector`. A 24 V, la fase máxima pasa de 12 V a 13,856 V (+15,47 %).
3. **D-03 (M05):** resuelta. El perfil trapezoidal discontinuo se sustituyó por la forma continua 120°/−120° de ACC 2022.
4. **D-04 (M10, M11, F15):** resuelta con AUTOMATIKA 2002; el mapa tanh es una aproximación declarada.
5. **D-05 (C02):** resuelta con Gubner; el biquad se deriva de la bilineal.
6. **D-06 (C01, F30, F38):** resuelta con KTU 2020; la implementación usa marcas temporales equivalentes a M2/fc.
7. **D-07 (F14):** definición formal propia; permanece `D`, sin atribución falsa.
8. **D-08 (F11):** aceptación simple (JCGM 106 §8.2) sin banda de guarda (§8.3); limitación declarada.
9. **D-09 (C06/F40):** resuelta con Bongiorno ecs. (3.38)–(3.41); ambos integradores se corrigen con la tensión vectorial aplicada.
10. **D-10 (F22/F33/F34):** convenciones propias documentadas; permanecen `C`.
11. **D-11 (D04/F05/M13):** estructura RC contrastada; coeficientes a identificar; permanecen `C`.
12. **D-12 (P10):** resuelta con Rata DAS 2016, ecs. (1)–(6).
13. **D-13 (F35):** resuelta. JCS no es requisito; el payload propio se documenta y FIPS 180-4 respalda SHA-256.

## 4. Reglas de lectura

- Una fuente puede respaldar una familia completa, pero **no** se declara una fila contrastada sin sección/ecuación y derivación.
- Las constantes y parámetros de fabricante no se cubren con estas fuentes: requieren hoja de datos autorizada y trazable.
- Las normas no se usan para declarar conformidad, PL/SIL ni aptitud industrial sin edición registrada y texto accesible.
- Las aproximaciones deliberadas (promediado, gas ideal, envolvente de mando, primer orden, mapa tanh) se declaran en la fila y no se presentan como modelo exacto.
- Las filas `F` no contienen una ecuación científica contrastable; su verificación es interna y no se eleva a validación.
