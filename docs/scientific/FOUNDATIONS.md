# Fundamentos científicos y fuentes autorizadas

**Fecha:** 2026-12-07 · **Intervención:** IV-E · **Base:** `5e92585`.

Este documento resume qué formulaciones tienen contraste documental específico. El detalle de cada cadena referencia → ecuación → derivación → implementación está en [`CONTRAST.md`](CONTRAST.md) y [`CONSOLIDATION.md`](CONSOLIDATION.md); el estado por fila, en [`TRACEABILITY.md`](TRACEABILITY.md).

## 1. Cobertura real

| Estado | Filas | Significado |
| --- | ---: | --- |
| A — Contrastada y conforme | 108 | Referencia específica o derivación formal concordante. |
| B — Contrastada con discrepancias | 0 | Sin divergencias abiertas. |
| C — Parcialmente contrastada | 0 | Sin componentes científicos pendientes. |
| D — Sin respaldo suficiente | 0 | Sin filas en esta categoría. |
| E — Fuente indispensable inaccesible | 11 | Norma u obra sin edición/texto registrado. |
| F — No aplicable | 32 | Contrato de software, presentación o dato sintético. |
| **Total** | **151** | 109 modelos + 42 hallazgos. |

**Citas o derivaciones específicas:** 108 filas (A+B). **Sin cierre científico:** 11 filas `E`; las 32 `F` se excluyen por no contener una formulación científica contrastable. No se declara validación experimental ni conformidad normativa.

## 2. Fundamento por dominio

| Dominio | Formulación contrastada | Referencia específica | Filas principales | Estado |
| --- | --- | --- | --- | --- |
| Máquinas y transformadas | Park, potencia `3/2`, par, flujos dq, cobre, DC, inducción, síncrona, SRM, paso a paso | Kirtley Notes 4, 6, 7, 9, 10; AUTOMATIKA 2002; ACC 2022 | M01–M13, F03–F05, F15 | A |
| Pérdidas y térmica | `I²R`, RC, pérdidas de hierro/mecánicas | Kirtley Notes 3; DOE-HDBK-1012 vol. 2 ec. (2-6); Perreault lec. 16 | M13, F05, D04 | A (coeficientes a identificar) |
| Electrónica de potencia | KCL/KVL promediados, buck/boost, rizado, puentes, dead time, SVM, chopper, fallas | Perreault lecs. 5–8, 15–17, 20, 23; Rata DAS 2016 | P01–P11, F23, F25, F26, F36 | A; P12 es contrato `F` |
| Control | Estabilidad, márgenes, PID, anti-windup vectorial, V/f, campo, SRM, gearing | Åström–Murray §5.3, §10.3, §11.3–11.5; Bongiorno §3.2.4 | C01–C12, C16, T02, T03 | A; C13–C15, C17–C18 `E`; C20 `F` |
| Métodos numéricos | Euler, RK4, estabilidad, interpolación, OLS, punto fijo, ARX, RMS | Driscoll–Braun *FNC* §3.2, §4.2, §5.2, §6.2, §6.4, §11.3 | N01, F06, F10, F17, F20, T01, D02 | A; N02–N03 `F` |
| Sensores y actuadores | Filtro, cuantización, encoder, actuador lineal, bobinado | Gubner §7; KTU 2020; MR §3.3/§5.2 | E04–E06, E10, A07 | A; E07 `F`; E09 `E` |
| Mecánica y movimiento | Estática, engranajes, inercia reflejada, perfiles, cargas, agregación | Lynch–Park §3.3, §5.2, §8.9.1, §9.2.2 | F01, F02, F07, F16, F32, F37, F41, C05, C12, D01, D03, A01–A10 | A; A11 `F` |
| Termodinámica y fluidos | Gas ideal, politrópica, isentrópica, afinidad | DOE-HDBK-1012 vol. 1 y 3; NASA; DOE motor ec. (8-6) | A02–A04, F09 | A |
| Metrología | SI, GUM, conformidad, cifras significativas, intervalos, ángulo | SI §2.3.3–2.3.4; JCGM 100 §5.1.2/§5.2.2; JCGM 106 §8.2/§8.3; NIST SP 811 cap. 7; DLMF §4.14 | D06, F08, F11, F19, F22, F27, F33, F34 | A |
| Estadística | Media, mediana, escala, cuantiles, cobertura, disponibilidad | NIST/SEMATECH §1.3.5; PostgreSQL §9.21; definiciones formales | F13, F14, H02, H05 | A; H08 `F` |
| Integridad de datos | SHA-256, serialización determinista | FIPS 180-4 §6.2.2; formato propio | F35 | A; H11 `F` |
| Normas y protocolos | Modbus; MQTT; OPC UA; IEC/ISO/PROFINET | Modbus V1.1b3; OASIS MQTT 5.0; OPC UA Online Reference | X03, X04, E09, X10 | X03/X04 A; E09/X10 `E` |
| Software y presentación | Contratos de UI, exportación, configuración, runtime, banco sintético | Sin formulación científica | F42, N02–N03, V03, H01, H04, H06–H11, U02–U07, B01, X01–X02, X05–X07, X09, A11, P12, C20, D05, E07–E08, E10 | F |

## 3. Cierre IV-E

- **F14, E04 y A07** se cerraron con definiciones formales y derivaciones físicas (CONSOLIDATION §1, §6).
- **50 filas C** se cerraron por derivación formal, parámetro identificable o contrato explícito; 14 de ellas pasaron a `F` por no contener ciencia contrastable, no por insuficiencia.
- **X03** se cerró con la especificación Modbus V1.1b3.
- **11 filas E** permanecen: F24, F29, F39, C13, C14, C15, C17, C18, E09, X08, X10.
- **32 filas F** están justificadas individualmente en CONSOLIDATION §8 o en la matriz; no se incluyen en el alcance científico aceptado.

## 4. Reglas de lectura

- Una fila `A` tiene referencia específica o derivación formal; los parámetros de fabricante pueden quedar como datos a identificar.
- Las filas `E` dependen de normas sin edición/texto; no se declara conformidad.
- Las filas `F` no contienen una formulación científica contrastable; su verificación es contractual o de presentación.
- Las aproximaciones declaradas (tanh, gas ideal, promediado, primer orden) no se presentan como modelos exactos.
- No se declara validación experimental ni aptitud industrial.
