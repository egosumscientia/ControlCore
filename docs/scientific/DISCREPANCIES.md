# Discrepancias y vacíos bibliográficos

**Fecha:** 2026-12-07 · **Base:** `0450eea` · **Estado:** biblioteca inicial; contraste página/ecuación pendiente.

## 1. Alias heredados de la matriz

La matriz usaba códigos abreviados. Se conservan para no romper la trazabilidad histórica y se mapean así:

| Alias histórico | Fuente(s) autorizada(s) | Observación |
| --- | --- | --- |
| `MIT-M` | `EM-KIRTLEY`, `EM-KRAUSE` | Notas MIT y libro de máquinas; la fila concreta no cita ecuación. |
| `MIT-P` | `PE-PERREAULT`, `PE-ERICKSON` | Dos convenciones de electrónica de potencia; falta fijar cuál respalda cada fórmula. |
| `DOE-T` | `TH-DOE-HDBK`, `TH-CENGEL` | Termodinámica/transferencia; no se cotejó capítulo. |
| `DOE-M` | `TH-DOE-MOTOR`, `TH-WHITE` | Guía DOE de motores y fluidos; uso limitado a bombas/ventiladores. |
| `NASA-C` | `TH-NASA`, `TH-CENGEL` | Página NASA incorporada; falta cita de ecuación. |
| `SRM` | `EM-IET-SRM`, `EM-KRISHNAN-SRM` | DOI verificado; texto completo no descargado. |
| `FB` | `CT-ASTROM-MURRAY` | Libro en línea; no se citó sección. |
| `FNC` | `M-FNC` | Libro en línea; no se citó sección. |
| `MR` | `ME-LYNCH-PARK`, `ME-CRAIG` | Dos textos de robótica; falta fijar ecuación. |
| `NSTAT` | `MT-NIST-HANDBOOK`, `MT-MONTGOMERY` | Estadística; no se citó capítulo. |
| `NINT`, `NQUAD` | `M-DLMF` | Interpolación/cuadratura; no se citó ecuación. |
| `BIPM-SI` | `MT-BIPM-SI`, `MT-NIST-SP811` | SI; falta tabla/sección concreta. |
| `GUM`, `GUM-D` | `MT-JCGM100`, `MT-JCGM106` | Incertidumbre/conformidad; falta cláusula. |
| `PG` | `TC-POSTGRES18` | `percentile_cont`; falta sección exacta. |
| `IEC-P`, `IEC-S`, `IEC-L`, `IEC-G`, `IEC-M` | Familias IEC/ISO correspondientes | **Edición aplicable no registrada**; no aptas para conformidad. |

## 2. Verificación de identidad

- **DOI:** `10.1049/iet-epa.2020.0059` verificado en Crossref el 2026-12-07; autores Davarpanah, Mohammadi y Kirtley; revista *IET Electric Power Applications*; 2020.
- **ISBN:** no se verificó ISBN de las obras comerciales. La tabla usa “ISBN no verificado”; no se debe citar una edición/ISBN como confirmada.
- **Edición/año:** declarados según la lista autorizada; OpenLibrary corroboró título, autor y año de varias obras, pero no sustituye el cotejo de la edición impresa.
- **Normas:** sólo se autoriza la familia; no hay edición, cláusula ni texto accesible registrado.
- **Disponibilidad:** las obras comerciales y normas no están disponibles en el repositorio; sólo se conservan metadatos y enlaces legítimos.

## 3. Fuentes incorporadas

| Archivo | Fuente | Licencia | SHA-256 |
| --- | --- | --- | --- |
| `sources/rfc8785.txt` | RFC 8785 | IETF Trust Legal Provisions | `63d52294eb0e3f0014174288186d388b4ddbf2c67d1ce8af1d9726eb0c3ab240` |
| `sources/NIST.FIPS.180-4.pdf` | NIST FIPS 180-4 | Obra del Gobierno de EE. UU. (dominio público) | `0455b406d89648d20cbde375561e19c245b9815e894164c2670772e3d54deb82` |
| `sources/nasa-compressor.html` | NASA Glenn Compressor Thermodynamics | Obra del Gobierno de EE. UU. (dominio público) | `9fc86938d0104436285075570a07b9897106ece542d4caa00915ece2c9ae2227` |

No se incorporaron PDF de obras comerciales, normas IEC/ISO/IEEE, BIPM/JCGM, Modbus, MQTT, OPC UA ni PROFINET: su licencia no permite distribución o no se dispone de texto autorizado.

## 4. Filas con respaldo insuficiente o sólo aproximado

Todas las 143 filas tienen un mapa de fuente, pero **ninguna** tiene cita de sección/ecuación verificada en IV-D.1. Requieren atención prioritaria:

- `E04` (actuador lineal): cinemática heurística; no hay ecuación de fuerza/energía validada.
- `P06`/`P11`: modelos de rama y acople de accionamientos; la fuente autorizada no se cotejó por ecuación.
- `X04`: norma de corriente dq vs RMS/pico; la matriz ya advierte ambigüedad y no hay cláusula citada.
- `A11` y `U07`: fixtures de portafolio y presentación; son datos sintéticos, no validación física.
- `F19`–`F34`: correcciones numéricas verificadas con pruebas, pero la cita bibliográfica es de familia, no de sección/ecuación.
- `F17`, `F18`, `F20`, `F21`, `F28`, `F31`: apoyo en métodos numéricos; falta página/ecuación de `M-FNC` o `M-HAIRER`.

## 5. Vacíos de política que quedan cubiertos por `POLICY.md`

- Autorización de fuentes nuevas sólo por makeAutomatic.
- Prohibición de citas inventadas y de conocimiento interno como fuente.
- Registro obligatorio de edición normativa antes de uso.
- Revalidación científica tras cambios.
