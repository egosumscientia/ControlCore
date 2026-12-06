# DEC-B22-001 — Selección de plataformas, arquitecturas y componentes físicos

**Fecha:** 2026-12-06 · **Bloque:** B22 · **Estado:** **Propuesta — pendiente de aprobación expresa del propietario**
**Autoridad requerida:** Responsable del proyecto ControlCore — makeAutomatic

## 1. Contexto

B21 cerró la Fase III en simulación. B22 debe seleccionar las plataformas de control y los componentes físicos del primer incremento, definir arquitecturas y resolver documentalmente los pendientes P-B35 aplicables, sin comprar, energizar, probar físicamente ni iniciar B23.

## 2. Decisión propuesta

1. **Plataformas:** ESP32-S3 (`ESP32-S3-WROOM-1-N16R8`, evaluación `ESP32-S3-DevKitC-1-N16R8`) y Siemens SIMATIC S7-1200 G2 (`6ES7214-1AH50-0XB0`, CPU 1214C DC/DC/DC).
2. **Arquitecturas:** A — ESP32 autónomo; B — PLC autónomo; C — PLC + ESP32. Se recomienda **C** para la evolución industrial y **A** como mínimo de laboratorio; **B** se conserva con la limitación documentada de encoder/velocidad.
3. **Cadena de control:** núcleo C++ en ESP32; PLC para supervisión, enclavamientos, PROFINET/OPC UA y HMI; enlace Modbus TCP; cadena de seguridad por hardware.
4. **Componentes principales:** motor Dunkermotoren GR63x55 24 V; encoder Autonics E40S8-1000-3-T-24 (4000 cuentas); puente VNH5019A-E con INA240A1 y ADS8688; fuente Mean Well SDR-480-24; chopper 10 Ω/100 W; relé de seguridad Pilz PNOZ s4; contactor Schneider LC1D12BD; freno de histéresis Ogura HB-0.5 (0,5 N·m, reducción 2:1); sensor inductivo independiente; módulo de E/S 24 V (8 DI optoacopladas + 4 DO a relé).
5. **Protocolos:** Modbus RTU/TCP, Ethernet, PROFINET y OPC UA según la matriz de compatibilidad de `seleccion-componentes-B22.md` §6. Modbus no es función de seguridad; OPC UA no se usa para control.
6. **Pendientes:** resolución documental de P-B35-01 a P-B35-23, con verificación física diferida a B24/B25/B26.
7. **Requisitos parciales:** RF-019, RF-020, RNF-005 y SR-011 reciben medidas de diseño y plan de verificación; permanecen parciales hasta B24/B25/B26. No se declara PL/SIL.

## 3. Alternativas consideradas

| Alternativa | Evaluación |
|---|---|
| Solo ESP32 | Menor costo; sin PROFINET/OPC UA certificados; adecuada para laboratorio |
| Solo PLC | Industrial y local; HSC 80/100 kHz no alcanza 4000 cuentas a 3000 rpm; SCL duplica la lógica |
| PLC + ESP32 | Rendimiento completo, protocolos industriales y núcleo único; mayor integración; **recomendada** |
| PLC superior S7-1500 + TM Count | Podría habilitar PLC autónomo; mayor costo y complejidad; ampliación futura |
| maxon RE40 / ESCON 50/5 | Referencias de contraste; el motor se aleja más del perfil y el driver integra el lazo |

## 4. Consecuencias

- BOM A: **17.966.160 COP**; B: **29.055.040 COP**; C: **28.170.080 COP** (con HMI: B 32.786.880; C 31.901.920), bajo los supuestos económicos del documento técnico.
- Se habilitaría B23 solo tras aprobación expresa; no se autoriza compra, energización ni pruebas físicas.
- Persisten riesgos de ciclo de vida del ESP32, límite del HSC del PLC, margen de tensión del VNH5019, diferencias del motor real, importación, EMC y seguridad funcional.
- La aprobación no sustituye la evaluación de riesgos, el diseño electrónico, la validación física ni la conformidad normativa.

## 5. Referencias

- `docs/04-modulos/seleccion-componentes-B22.md`
- `docs/04-modulos/bom-B22/`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md`
- `docs/02-arquitectura/arquitectura-hardware.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §6, §7, §9, §10, §11 y §13
