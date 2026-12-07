# Discrepancias y vacíos bibliográficos

**Fecha:** 2026-12-07 · **Intervención:** IV-D.2-R · **Base:** `c8be57d` · **Estado:** contraste documental realizado; 58 filas con cita específica y 59 parciales.

## 1. Discrepancias demostradas

| ID | Fila(s) | Referencia | Discrepancia | Tratamiento |
| --- | --- | --- | --- | --- |
| D-01 | A04, F09 | NASA Glenn, *Compressor Thermodynamics*: `CW = cp·Tt2[(CPR)^((γ−1)/γ)−1]/ηc` | El modo por defecto `flow_work` usa `Q·Δp/η`, válido sólo como aproximación de baja razón de presiones. | Se declara la aproximación; el modo `isentropic` implementado coincide con NASA. No se corrige código en esta intervención. |
| D-02 | P08, F23 | Perreault 6.622 lec. 23, pp. 5–6: `m = Vpk/(Vdc/2)`, SPWM `m≤1`, SVM/tercera armónica `2/√3` | El código satura el índice en `0,5·Vbus` (`m=1`); no implementa la cabeza de tensión de SVM plena. | Se registra. La convención de índice es correcta; la función es SPWM-equivalente, no SVM plena. |
| D-03 | M05 | Kirtley 6.685, Notes 7 §3.2 | Kirtley desarrolla PM brushless senoidal; la proyección trapezoidal de FCEM y la conmutación de seis pasos no están en la fuente. | Fila `C`; no se inventa ecuación trapezoidal. |
| D-04 | M09–M11, F15 | Davarpanah et al., DOI 10.1049/iet-epa.2020.0059 (sólo DOI/resumen) | El principio de coenergía está contrastado, pero el mapa de flujo y la tabla SRM específicos no tienen texto autorizado. | Filas `C`; se requiere el PDF o EM-KRISHNAN-SRM. |
| D-05 | C02 | Ninguna fuente abierta consultada | El biquad Butterworth por transformación bilineal no está en FBS/FNC/Kirtley/Perreault. | Fila `D`; se requiere CT-FRANKLIN, CT-OGATA o SP-*. |
| D-06 | C01, F30, F38 | MR §8.9 (encoder) y FBS §11.5 (muestreo) | La definición de velocidad y el muestreo están contrastados; el estimador M/T con ventana de plausibilidad no. | Filas `C`; se requiere SP-OPPENHEIM/SP-PROAKIS. |
| D-07 | F14 | NIST/SEMATECH §1.3.5 y PostgreSQL §9.21 | La exposición `activo·tiempo/(ventana·población)` y la unión de intervalos son definiciones matemáticas; ninguna fuente consultada fija el denominador. | Fila `D`; se documenta la definición y no se declara cita estadística. |
| D-08 | F11 | JCGM 106 §8.2 vs §8.3 | La regla implementada es aceptación simple, sin banda de guarda ni incertidumbre de conformidad. | Fila `A` por el muestreo/horizonte; la ausencia de guarda se declara como limitación. |
| D-09 | C06, F40 | FBS ec. (11.17) | El anti-windup escalar está contrastado; el lazo dq vectorial no tiene formulación única en la fuente. | `C06` parcial; `F40` conforme en la conversión de corriente, con anti-windup vectorial pendiente. |
| D-10 | F22, F33, F34 | SI Brochure §2.3.3; DLMF §4.14 | SI fija dimensiones, no el convenio de intervalo cerrado ni el rango `[0,360)`. | Filas `C`; convención declarada. |
| D-11 | D04, F05, M13 | DOE-HDBK-1012 vol. 2 ec. (2-6) | La estructura RC está contrastada; `η`, `Rth`, `Cth` y la segmentación de pérdidas son parámetros declarados o calibrables. | Filas `C`; no se inventan coeficientes. |
| D-12 | P10 | Perreault lecs. 8, 11, 20 | La topología y el bus están contrastados; la ecuación específica de absorción regenerativa/chopper no. | Fila `C`. |
| D-13 | F35 | RFC 8785 §3.2.2.3; FIPS 180-4 §6.2.2 | FIPS respalda SHA-256 y 17 dígitos evita la colisión, pero el payload es un formato propio con `;`, no JSON; RFC 8785 exige la serialización JSON canónica de ECMAScript (representación más corta que round-trips), no 17 dígitos fijos. | Fila `B`; la corrección de colisión se conserva, la base JCS no se declara implementada. |

## 2. Alias heredados de la matriz

Se conservan para no romper la trazabilidad histórica:

| Alias histórico | Fuente(s) autorizada(s) | Observación |
| --- | --- | --- |
| `MIT-M` | `EM-KIRTLEY`, `EM-KRAUSE` | Se usó Kirtley; Krause sigue sin texto. |
| `MIT-P` | `PE-PERREAULT`, `PE-ERICKSON` | Se usó Perreault; Erickson sigue sin texto. |
| `DOE-T` | `TH-DOE-HDBK`, `TH-CENGEL` | Se usó DOE vol. 1–2; Çengel sigue sin texto. |
| `DOE-M` | `TH-DOE-MOTOR`, `TH-WHITE` | Se usó la guía DOE; White sigue sin texto. |
| `NASA-C` | `TH-NASA`, `TH-CENGEL` | Página NASA leída; Çengel sigue sin texto. |
| `SRM` | `EM-IET-SRM`, `EM-KRISHNAN-SRM` | Sólo DOI; sin ecuaciones. |
| `FB` | `CT-ASTROM-MURRAY` | PDF 24-jul-2020 leído; §§5.3, 10.3, 11.3–11.5. |
| `FNC` | `M-FNC` | Edición en línea leída; §§3.2, 4.2, 5.2, 6.2, 6.4, 11.3. |
| `MR` | `ME-LYNCH-PARK` | Preprint mayo 2017 leído; §§5.2, 8.9.1, 9.2.2. |
| `NSTAT` | `MT-NIST-HANDBOOK`, `MT-MONTGOMERY` | NIST §1.3.5 leído; Montgomery sin texto. |
| `NINT`, `NQUAD` | `M-DLMF` | DLMF §3.3 leído; cuadratura específica no citada. |
| `BIPM-SI` | `MT-BIPM-SI`, `MT-NIST-SP811` | SI §2.3.3–2.3.4 y SP 811 cap. 7 leídos. |
| `GUM`, `GUM-D` | `MT-JCGM100`, `MT-JCGM106` | GUM §5.1.2/§5.2.2 y JCGM 106 §8.2/§8.3 leídos. |
| `PG` | `TC-POSTGRES18` | §9.21 `percentile_cont` leído. |
| `IEC-P`, `IEC-S`, `IEC-L`, `IEC-G`, `IEC-M` | Familias IEC/ISO correspondientes | Sin edición aplicable ni texto. |

## 3. Fuentes incorporadas

| Archivo | Fuente | Licencia | SHA-256 |
| --- | --- | --- | --- |
| `sources/rfc8785.txt` | RFC 8785 | IETF Trust Legal Provisions | `63d52294eb0e3f0014174288186d388b4ddbf2c67d1ce8af1d9726eb0c3ab240` |
| `sources/NIST.FIPS.180-4.pdf` | NIST FIPS 180-4 | Dominio público (Gobierno EE. UU.) | `0455b406d89648d20cbde375561e19c245b9815e894164c2670772e3d54deb82` |
| `sources/nasa-compressor.html` | NASA Glenn | Dominio público (Gobierno EE. UU.) | `9fc86938d0104436285075570a07b9897106ece542d4caa00915ece2c9ae2227` |
| `sources/DOE-HDBK-1012-92_VOL1.pdf` | DOE Thermodynamics | Dominio público | `3c4ef4ad700cfd64444677404956ec2237bb5e24e31f7e591b1767526ec0b2c9` |
| `sources/DOE-HDBK-1012-92_VOL2.pdf` | DOE Heat Transfer | Dominio público | `1261936f3985477e85c694f27dd8ffd56ca95130e44f3f1bbc64d30de540e2b2` |
| `sources/DOE-HDBK-1012-92_VOL3.pdf` | DOE Fluid Flow | Dominio público | `0135196976fc613fa7e0129776e9fd74ead03e6cc3a37bab65803d5484140974` |
| `sources/DOE-motor-systems-guidebook.pdf` | DOE Motor Systems | Dominio público | `2a9d6f4dab49926c40f2e656890f8f7c0ff8d255a40989e0a83c7ce7b7240f15` |

No se copiaron notas MIT, *Feedback Systems*, *Modern Robotics*, *FNC*, SI ni JCGM: se consultaron externamente por licencia. Sus SHA-256 de consulta están en `CONTRAST.md`.

## 4. Filas sin cierre específico

- **D (4):** F14, E04, C02, A07.
- **E (12):** F24, F29, F39, C13, C14, C15, C17, C18, E09, X03, X08, X10.
- **F (18):** F42, N03, V03, H06, H07, H09, H10, U02, U04–U07, B01, X01, X02, X05, X06, A11.
- **C (59):** tienen al menos un componente específico y otro pendiente; el detalle está en `TRACEABILITY.md`.

## 5. Publicaciones indispensables

Para cerrar el 100 %: IEC 61800, IEC 61131-3, IEC 60848, IEC 61508, ISO 13849, IEC 62061, PROFINET/DCP, Modbus V1.1b3, MQTT 5.0, OPC UA, IEEE 754-2019, CT-FRANKLIN/CT-OGATA/SP-OPPENHEIM/SP-PROAKIS, EM-KRISHNAN-SRM, ME-CRAIG/ME-BUDYNAS. Sin edición y texto no se declara conformidad.

## 6. Vacíos de política

- Autorización de fuentes nuevas sólo por makeAutomatic.
- Prohibición de citas inventadas y de conocimiento interno como fuente.
- Registro obligatorio de edición normativa antes de uso.
- Revalidación científica tras cambios.

## 7. Limitaciones de esta intervención

No se modificó código ni se ejecutaron pruebas. Las discrepancias D-01 y D-02 quedan registradas sin corregir. No se declara contraste experimental ni conformidad normativa.
