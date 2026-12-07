# Discrepancias y vacíos bibliográficos

**Fecha:** 2026-12-07 · **Intervención:** IV-D.3 · **Base:** `946a7b7` · **Estado:** 68 filas A+B, 50 parciales, 3 sin respaldo, 12 con fuente inaccesible y 18 no aplicables.

## 1. Resolución de D-01 a D-13

| ID | Estado | Resolución y evidencia |
| --- | --- | --- |
| D-01 | Resuelta | Con propiedades de gas, `isentropic` es el modelo predeterminado; sin ellas se conserva `flow_work`, declarado como aproximación de baja razón de presiones. Caso 100→300 kPa, 0,01 m³/s, η=0,7: 2857,14 → 1843,69 W (−35,47 %). |
| D-02 | Resuelta | `voltage_to_svm` admite `m≤2/√3`; el banco usa `SpaceVector`. A 24 V, la tensión de fase máxima pasa de 12 V a 13,856 V (+15,47 %). |
| D-03 | Resuelta | El perfil trapezoidal anterior tenía una discontinuidad en `2π/3`; se sustituyó por la forma continua 120°/−120° con transiciones de 60° (ACC 2022, ecs. (1)–(4)). Caso θe=90°, ia=1 A, ib=−1 A: par 1,5→2,0·Kt (+33 %). |
| D-04 | Resuelta | AUTOMATIKA 2002, ecs. (3)–(5): `Wco=∫Ψdi`, `T=∂Wco/∂θ`; mapa tanh y tabla interpolada contrastados. |
| D-05 | Resuelta | Gubner §7.1 ec. (7.2) y §7.3 ecs. (7.7)–(7.11): bilineal, prewarping y Butterworth; coeficientes biquad derivados. |
| D-06 | Resuelta | KTU 2020: M, T y M/T; `n=60fcM1/(ZM2)`; la implementación usa marcas temporales equivalentes. |
| D-07 | Definición formal | La exposición y la unión de intervalos se justifican como definiciones matemáticas propias; F14 permanece `D` y no se atribuye a una fuente. |
| D-08 | Documentada | JCGM 106 §8.2 aceptación simple; §8.3 banda de guarda no implementada. Limitación metrológica declarada. |
| D-09 | Resuelta | Bongiorno §3.2.4 ecs. (3.38)–(3.41); ambos integradores se corrigen con la tensión vectorial aplicada. Prueba `dq_current_loop_vector_limit_corrects_both_integrators`. |
| D-10 | Convención | SI fija dimensiones; intervalo cerrado y `[0,360)` son convenciones propias documentadas. F22/F33/F34 permanecen `C`. |
| D-11 | Identificación | La estructura RC (DOE vol. 2 ec. (2-6)) y los mecanismos de pérdida (Kirtley Notes 3) están contrastados; `η`, `Rth`, `Cth` y la segmentación son parámetros a identificar. No se inventan coeficientes. |
| D-12 | Resuelta | Rata DAS 2016, ecs. (1)–(6): `PRb=D·Ppeak`, `RB=VDC²/Ppeak`; el chopper promedio es conforme. |
| D-13 | Resuelta | JCS no es requisito: el payload es un formato propio con `;`, no JSON. Se documenta el formato y se elimina la atribución a RFC 8785; FIPS 180-4 §6.2.2 respalda SHA-256. |

## 2. Nuevas fuentes autorizadas

| ID | Referencia | Acceso | Uso |
| --- | --- | --- | --- |
| `EM-BLDC-ACC` | Pozo Fortunić et al., ACC 2022, DOI 10.23919/ACC53348.2022.9867705 | PDF de autor, consulta externa | M05, C07 |
| `EM-SRM-AUTOMATIKA` | Masic, Corda y Smaka, AUTOMATIKA 43(2002) 3–4 | PDF abierto, consulta externa | M10, M11, F15 |
| `CT-BONGIORNO` | Bongiorno, Chalmers Lic. 515L, 2004 | PDF abierto, consulta externa | C06, D-09 |
| `SP-GUBNER` | Gubner, *An Introduction to Discrete-Time Signal Processing*, 2007 | notas abiertas, consulta externa | C02 |
| `MT-MT-KTU` | Akkaya y Kazan, Elektronika ir Elektrotechnika 26(1), 2020 | PDF abierto, consulta externa | C01, F30, F38 |
| `PE-RATA` | Rata y Rata, DAS 2016 | PDF abierto, consulta externa | P10, D-12 |

Los SHA-256 completos están en `sources/CONSULTED.md`. No se incorporaron copias por licencia.

## 3. Fuentes incorporadas

| Archivo | Fuente | Licencia | SHA-256 |
| --- | --- | --- | --- |
| `sources/rfc8785.txt` | RFC 8785 | IETF Trust Legal Provisions | `63d52294eb0e3f0014174288186d388b4ddbf2c67d1ce8af1d9726eb0c3ab240` |
| `sources/NIST.FIPS.180-4.pdf` | NIST FIPS 180-4 | Dominio público | `0455b406d89648d20cbde375561e19c245b9815e894164c2670772e3d54deb82` |
| `sources/nasa-compressor.html` | NASA Glenn | Dominio público | `9fc86938d0104436285075570a07b9897106ece542d4caa00915ece2c9ae2227` |
| `sources/DOE-HDBK-1012-92_VOL1.pdf` | DOE Thermodynamics | Dominio público | `3c4ef4ad700cfd64444677404956ec2237bb5e24e31f7e591b1767526ec0b2c9` |
| `sources/DOE-HDBK-1012-92_VOL2.pdf` | DOE Heat Transfer | Dominio público | `1261936f3985477e85c694f27dd8ffd56ca95130e44f3f1bbc64d30de540e2b2` |
| `sources/DOE-HDBK-1012-92_VOL3.pdf` | DOE Fluid Flow | Dominio público | `0135196976fc613fa7e0129776e9fd74ead03e6cc3a37bab65803d5484140974` |
| `sources/DOE-motor-systems-guidebook.pdf` | DOE Motor Systems | Dominio público | `2a9d6f4dab49926c40f2e656890f8f7c0ff8d255a40989e0a83c7ce7b7240f15` |

## 4. Filas sin cierre

- **D (3):** F14, E04, A07.
- **E (12):** F24, F29, F39, C13, C14, C15, C17, C18, E09, X03, X08, X10.
- **F (18):** F42, N03, V03, H06, H07, H09, H10, U02, U04–U07, B01, X01, X02, X05, X06, A11.
- **C (50):** componentes contrastados con un eslabón pendiente; detalle en `TRACEABILITY.md`.

## 5. Impedimentos residuales

- **Normas:** IEC 61800/61131-3/60848/61508, ISO 13849, IEC 62061, PROFINET/DCP, IEEE 754-2019. No se declara conformidad sin edición y texto.
- **Datos de fabricante:** mapas SRM, coeficientes térmicos y de pérdidas; son datos, no ecuaciones.
- **Hardware:** escala de perfil frente a umbrales (requiere acondicionamiento de placa), instante de conversión ADC (requiere contrato de historial de entradas) y validación experimental.
- **Fixtures:** escalas de bobinado/posición y duración multieje requieren radio, transmisión o contrato de alcanzabilidad declarados; son datos demostrativos, no formulaciones científicas.
- **Contrato:** `move_master_to` mantiene semántica de ventana; no garantiza alcanzabilidad.
- **Presentación:** F42 y U04–U07 son contratos de UI, sin formulación científica.

## 6. Limitaciones de esta intervención

No se declara validación experimental ni conformidad normativa. Las pruebas son focalizadas en macOS. El Fundamento IV permanece abierto; IV-E no se inició.
