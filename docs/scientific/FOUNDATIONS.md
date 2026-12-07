# Fundamentos científicos y fuentes autorizadas

**Fecha:** 2026-12-07. Este documento no introduce fórmulas nuevas: identifica qué familia de fuentes autorizadas respalda cada dominio ya implementado y qué falta para una cita bibliográfica cerrada.

| Dominio | Fundamento ya implementado | Fuentes autorizadas | Filas de matriz | Estado |
| --- | --- | --- | --- | --- |
| Matemáticas y métodos numéricos | Derivación, integración, interpolación, cuantiles, ecuaciones diferenciales, estabilidad de esquemas | `M-KREYSZIG`, `M-FNC`, `M-HAIRER1`, `M-HAIRER2`, `M-DLMF` | N01, N03, F06, F10, F13, F17, F18, F28, F31 | Fuente asignada; sección/ecuación pendiente |
| Electromagnetismo y máquinas | Transformadas abc/dq, flujos, par, pérdidas de cobre/hierro, saturación, SRM | `EM-KRAUSE`, `EM-CHAPMAN`, `EM-KIRTLEY`, `EM-KRISHNAN-PMSM`, `EM-KRISHNAN-SRM`, `EM-IET-SRM` | M01–M13, F03–F05, F15 | Fuente asignada; página/ecuación pendiente |
| Electrónica de potencia y accionamientos | Promediado de convertidores, conmutación, diodos, pérdidas, bus DC, SVM, inversores | `PE-ERICKSON`, `PE-MOHAN`, `PE-PERREAULT`, `PE-BOSE` | P01–P12, F20–F23, F25–F26 | Fuente asignada; página/ecuación pendiente |
| Control, identificación y estabilidad | Lazo discreto, ZOH, anti-windup, polos, márgenes, ARX, mínimos cuadrados | `CT-ASTROM-MURRAY`, `CT-OGATA`, `CT-FRANKLIN`, `CT-LJUNG`, `CT-ASTROM-HAGGLUND`, `CT-KHALIL` | C01–C18, T01–T03, F06, F18, F23, F32 | Fuente asignada; página/ecuación pendiente |
| Mecánica, cinemática y movimiento | Inercia, par, energía cinética, engranajes, trayectorias, acoplamiento multieje | `ME-LYNCH-PARK`, `ME-BUDYNAS`, `ME-CRAIG` | A01–A11, C12, C16, F01–F02, F16, F27, F32 | Fuente asignada; página/ecuación pendiente |
| Termodinámica, calor y fluidos | RC térmico, pérdidas, compresión isentrópica/politrópica, gas ideal, bombas/ventiladores | `TH-CENGEL`, `TH-BERGMAN`, `TH-WHITE`, `TH-DOE-HDBK`, `TH-DOE-MOTOR`, `TH-NASA` | D04–D06, A02–A04, F05, F09 | Fuente asignada; página/ecuación pendiente |
| Señales y procesamiento | Muestreo, filtros, cuantiles, interpolación, M/T, decodificación | `SP-OPPENHEIM`, `SP-PROAKIS`, `SP-LYONS` | C01, C02, E05–E07, F13 | Fuente asignada; página/ecuación pendiente |
| Metrología, unidades y estadística | SI, GUM, Monte Carlo, conformidad, vocabulario, estadísticos, cuantiles | `MT-BIPM-SI`, `MT-NIST-SP811`, `MT-JCGM100`, `MT-JCGM101`, `MT-JCGM106`, `MT-JCGM200`, `MT-NIST-HANDBOOK`, `MT-MONTGOMERY` | D06, H01–H11, F08, F13–F14, F18 | Fuente asignada; cláusula/sección pendiente |
| Automatización, comunicaciones y seguridad | SFC/GRAFCET, estados, watchdog, Modbus, PROFINET, OPC UA, MQTT, Ethernet, seguridad funcional | `ST-IEC61131-3`, `ST-IEC60848`, `ST-IEC61508`, `ST-IEC62061`, `ST-ISO13849`, `ST-IEC60204-1`, `ST-IEC61158`, `ST-IEC61784`, `ST-IEEE8023`, `ST-MODBUS`, `ST-PROFINET`, `ST-MQTT5`, `ST-OPCUA` | C13–C18, E09–E10, X03, X10, F24, F27, F29 | Familia autorizada; edición no registrada; sin cita normativa |
| Estándares técnicos y software | SHA-256, JSON canónico, punto flotante, PostgreSQL, integridad de mensajes | `TC-POSTGRES18`, `TC-FIPS180-4`, `TC-RFC8785`, `TC-IEEE754` | H02–H11, F12–F14, F30, F35 | Fuente asignada; sección/página pendiente |

## Reglas de lectura

- Una fuente puede respaldar una familia completa de fórmulas, pero **no** se declara que una fila concreta haya sido contrastada hasta citar sección y ecuación.
- Las constantes y parámetros de fabricante no se cubren con estas fuentes: requieren hoja de datos autorizada y trazable.
- Las normas no se usan para declarar conformidad, PL/SIL ni aptitud industrial sin edición registrada y texto accesible.
- Las aproximaciones deliberadas (promediado, gas ideal, envolvente de mando, primer orden) deben declararse en la fila y no presentarse como modelo exacto.
