# DEC-B22-001 — Selección de plataformas, arquitecturas y componentes físicos

**Fecha:** 2026-12-06 · **Bloque:** B22 · **Estado:** **Aprobada v0.3 por el responsable del proyecto (mandato 2026-12-06)** — la aprobación no autoriza compras, energización, pruebas físicas ni inicio de B23
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

## 1. Contexto

La Fase III-B se cerró en alcance virtual (plan maestro v0.26). B22 se reactiva para definir qué equipos puede operar ControlCore, con qué requisitos de compatibilidad y qué componentes propios deben desarrollarse. **B22 no construye un laboratorio de máquinas eléctricas**: el producto es tecnología de control industrial; las máquinas, cargas, instrumentación y parte de las plataformas son equipos externos.

## 2. Decisión propuesta

1. **Catálogo operativo:** las siete familias B7 y sus dieciséis variantes quedan cubiertas por siete envolventes (DC, BLDC, PMSM SPM/IPM, inducción, síncrona, paso a paso, SRM), con tensión/corriente, sensores, etapa requerida e interfaces de §16.2–§16.3 del documento técnico.
2. **Componentes propios:** núcleo C++, controlador ESP32-S3, etapas de potencia H/trifásica LV/HV/asimétrica SRM, acondicionamiento de sensores, supervisor de protecciones, configuración/diagnóstico, protocolos y adaptador HIL.
3. **Componentes externos comunes:** fuente 24/48 V, carga/dinamómetro, instrumentación, PLC/HMI, seguridad, gabinete y transformador. Se compran solo si no hay banco compartido o instalación externa.
4. **Componentes externos específicos:** máquinas, encoders/resolvers, fuente de campo y drives industriales. No se adquieren todas las variantes; se validan en banco compartido, HIL o instalación externa.
5. **Validación modular:** M0 HIL (16 variantes, sin motores); M1 potencia LV (DC PM, BLDC/PMSM SPM, paso a paso, SRM); M2 potencia HV con máquinas externas (inducción, síncrona, rotor bobinado, IPM 400 V); M3 comunicaciones (PLC/SCADA compartido); M4 EMC/térmica/seguridad en laboratorio acreditado; M5 piloto en cliente.
6. **BOM de validación:** bienes base USD 8.740 (M0 960, M1 3.580, M2 3.900, M3 300); condicionales USD 4.200 (PLC, SRM pequeña, transformador) solo si no hay banco externo; servicios externos USD 10.000. Con logística e IVA: base USD 11.649 (≈46,6 M COP), base+condicionales USD 17.246 (≈69,0 M COP). Estimación ±30 %, no cotización. No se adquieren por defecto dinamómetro, transductor de par, analizador, osciloscopio, cámara térmica, juego completo de máquinas AC, PLC/HMI ni laboratorio EMC.
7. **Plataformas y arquitecturas:** se conservan ESP32-S3 y S7-1200 G2 y las arquitecturas A/B/C, con **C recomendada** y **A como mínimo de laboratorio**.
8. **Decisiones abiertas:** socios para M2/M3/M4, arquitectura del adaptador HIL (MCU propio o DAQ comercial), PLC mínimo vs laboratorio externo, SRM pequeña vs banco externo, IPM de 48 V vs 400 V, y referencias/cotizaciones.

## 3. Alternativas consideradas

| Alternativa | Evaluación |
|---|---|
| Laboratorio completo de máquinas (v0.2) | Rechazada: no es el propósito del producto, duplica inversión y desplaza el foco a equipos que no se desarrollan |
| Solo virtual, sin hardware | Insuficiente: no valida etapas propias, sensado, EMC ni seguridad física |
| Comprar todas las variantes | Duplica adquisiciones y no aporta al producto; las máquinas se comparten o se validan externamente |
| Modular HIL + bancos compartidos + externos | **Seleccionada:** valida la tecnología propia con inversión mínima justificada y sin reducir el alcance |

## 4. Consecuencias

- B22 queda reactivado como **propuesta reformulada v0.3 pendiente de aprobación**; no se autoriza compra, energización, pruebas físicas ni B23.
- La BOM contiene solo adquisiciones justificadas; no se presupone la compra de todas las variantes.
- Las capacidades no se condicionan al inventario: si falta un banco compartido, el módulo incorpora el equipo condicional con aprobación específica.
- Persisten riesgos de disponibilidad de socios, adaptador HIL, máquinas externas, HV, EMC y seguridad funcional.
- La aprobación habilita únicamente B23; la energización requiere RES-003 y la validación física B26.

## 5. Referencias

- `docs/04-modulos/seleccion-componentes-B22.md` §16
- `docs/04-modulos/bom-B22/`
- `docs/07-roadmap/plan-maestro.md`
- `docs/05-validacion/validacion-virtual-integral-B21-002.md`
- `docs/02-arquitectura/arquitectura-hardware.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `AGENTS.md` §5, §6, §7, §9, §10, §11 y §13
