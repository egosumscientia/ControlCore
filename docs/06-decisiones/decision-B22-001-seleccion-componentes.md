# DEC-B22-001 — Selección de plataformas, arquitecturas y componentes físicos

**Fecha:** 2026-12-06 · **Bloque:** B22 · **Estado:** **Propuesta multifamilia v0.2 — pendiente de aprobación expresa del propietario**
**Autoridad requerida:** Responsable del proyecto ControlCore — makeAutomatic

## 1. Contexto

La Fase III-B se cerró en alcance virtual (plan maestro v0.26). B22 se reactiva por mandato del propietario para extender la selección física a las **siete familias B7 y sus dieciséis variantes**, sin comprar, energizar, probar físicamente ni iniciar B23.

## 2. Decisión propuesta

1. **Plataformas:** ESP32-S3 (`ESP32-S3-WROOM-1-N16R8`, evaluación `ESP32-S3-DevKitC-1-N16R8`) y Siemens SIMATIC S7-1200 G2 (`6ES7214-1AH50-0XB0`, CPU 1214C DC/DC/DC).
2. **Arquitecturas:** A — ESP32 autónomo; B — PLC autónomo; C — PLC + ESP32. Se recomienda **C**; **A** es el mínimo de laboratorio; **B** conserva la limitación de encoder/velocidad.
3. **Base reutilizada de B22 v0.1:** motor DC PM GR63x55 24 V, encoder 1000 ppr, puente VNH5019, fuente 24 V/20 A, chopper, relé de seguridad, contactor, e-stop, freno Ogura, módulo de E/S y arquitecturas A/B/C.
4. **Banco multifamilia (nuevo):**
   - Común: PC edge, switch gestionado, transductor de par HBM T40B 5 N·m, dinamómetro Magtrol HD-510 5 N·m/6000 rpm, analizador de potencia, osciloscopio, sondas, cámara térmica, comprobador de aislamiento, base mecánica, guardas, volantes, ampliación de seguridad, monitor de aislamiento y cableado.
   - Compartido por grupo: fuente 48 V/20 A e inversor LV para BLDC/PMSM; transformador 3 kVA, bus DC 540 V, precarga, chopper, inversor HV (Infineon FS15R12YT3), sensado LEM y encoder 2500 ppr para inducción/síncrona; puentes de paso a paso; fuente de campo; puente asimétrico del SRM.
   - Específico: máquina DC compound 0,3 kW (separada/shunt/serie), BLDC 24 V, PMSM SPM 48 V, PMSM IPM (48 V o 400 V), inducción jaula 0,37 kW, inducción rotor bobinado 0,37 kW, síncrona saliente 0,3 kW, síncrona cilíndrica 0,3 kW, híbrido 2 fases NEMA 23, híbrido 3 fases, PM 2 fases, VR 3 fases y SRM 6/4 0,5 kW.
5. **Operación secuencial por familia** sobre una base mecánica e instrumentación compartida; el dinamómetro sustituye la carga del banco y la Ogura queda como respaldo. No se duplican adquisiciones.
6. **Comunicaciones:** Modbus RTU/TCP, Ethernet, PROFINET (PLC), OPC UA del PLC y OPC UA seguro en el PC edge con asyncua Basic256Sha256 SignAndEncrypt, certificados X.509 y trust store. OPC UA no se usa para control.
7. **Costos estimados:** delta multifamilia USD 85.300 (común/compartido 51.550 + específico 33.750). Totales con logística e IVA: A 118.179 USD, B 120.952 USD, C 120.725 USD (instrumentos nuevos); con instrumentos existentes: A 105.385, B 108.157, C 107.930 USD. Estimación ±25 %, no cotización.
8. **Decisiones abiertas:** referencia/disponibilidad del PMSM IPM de 48 V (o IPM 400 V con inversor HV), proveedor/construcción de la SRM, rotores saliente/cilíndrico o intercambiables, híbrido de 3 fases y VR, rango del dinamómetro/transductor, inventario de instrumentos, y evaluación PL/SIL, HV, EMC y mecánica en B23/B27/B29.

## 3. Alternativas consideradas

| Alternativa | Evaluación |
|---|---|
| Solo ESP32 | Menor costo; sin PROFINET/OPC UA certificados; adecuada para laboratorio |
| Solo PLC | Industrial y local; HSC 80/100 kHz no alcanza 4000 cuentas a 3000 rpm; SCL duplica la lógica |
| PLC + ESP32 | Rendimiento completo, protocolos industriales y núcleo único; **recomendada** |
| Una máquina por variante | Cobertura literal pero duplica adquisiciones; se prefiere una máquina representativa por construcción electromagnética |
| Solo máquinas de 24 V | No hay oferta industrial razonable de inducción/síncrona a 24 V; se usa 230/400 V con reescalado y B24 reidentifica |

## 4. Consecuencias

- B22 queda reactivado como **propuesta multifamilia pendiente de aprobación**; no se autoriza compra, energización, pruebas físicas ni B23.
- La BOM multifamilia es adicional a la base A/B/C y reutiliza motor PM, encoder, puente, fuente, chopper, seguridad y carga; evita duplicaciones.
- Los precios son estimaciones de planificación; requieren cotización formal y confirmación de disponibilidad.
- Persisten riesgos de disponibilidad de IPM/SRM/máquinas de laboratorio, diferencias virtual-físico, HV, EMC, seguridad funcional y plazos de importación.
- La aprobación habilita únicamente B23; la energización requiere RES-003 y la validación física B26.

## 5. Referencias

- `docs/04-modulos/seleccion-componentes-B22.md` (§16, alcance multifamilia)
- `docs/04-modulos/bom-B22/`
- `docs/07-roadmap/plan-maestro.md`
- `docs/05-validacion/validacion-virtual-integral-B21-002.md`
- `docs/02-arquitectura/arquitectura-hardware.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `AGENTS.md` §5, §6, §7, §9, §10, §11 y §13
