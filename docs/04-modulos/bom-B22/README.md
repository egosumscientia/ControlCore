# BOM B22 — ControlCore

**Estado:** Propuesta v0.3 para aprobación del propietario. No son cotizaciones ni autorizan compras.
**Fecha:** 2026-12-06 · **Bloque:** B22
**Documento técnico:** `docs/04-modulos/seleccion-componentes-B22.md` §16

## Archivos

| Archivo | Contenido |
|---|---|
| `bom-B22-A-esp32.csv` | Base de control — arquitectura A (ESP32 autónomo) |
| `bom-B22-B-plc.csv` | Base de control — arquitectura B (PLC Siemens autónomo) |
| `bom-B22-C-hibrida.csv` | Base de control — arquitectura C (PLC + ESP32) |
| `bom-B22-resumen.csv` | Resumen de costos de la base de control |
| `bom-B22-validacion.csv` | BOM de validación: componentes propios y mínimos externos para M0–M4 |
| `bom-B22-validacion-resumen.csv` | Resumen por módulo (base, condicional, servicio) |
| `bom-B22-validacion-resumen-general.csv` | Totales con logística e IVA |

## Enfoque

B22 no construye un laboratorio de máquinas eléctricas. La BOM de validación
contiene únicamente lo necesario para validar la **tecnología propia** de
ControlCore y el mínimo equipo externo representativo. Las máquinas de
inducción/síncrona, el dinamómetro, la instrumentación de laboratorio y el
laboratorio EMC se validan mediante bancos compartidos o instalaciones
externas; no se presupone su compra.

- **Base de control A/B/C:** plataformas ESP32-S3/S7-1200 G2, seguridad,
  fuente, encoder, puente VNH5019 y componentes ya definidos en §3–§15.
- **BOM de validación:** adaptador HIL, controlador, etapas propias LV/HV,
  sensado, máquinas mínimas DC/BLDC-PMSM/paso a paso, encoder, freno/carga y
  switch. Los elementos condicionales (PLC, SRM pequeña, transformador) solo
  se adquieren si no hay banco compartido.
- **Servicios externos:** EMC, térmica, aislamiento y evaluación de seguridad
  en laboratorio acreditado; no son bienes.

La propuesta anterior de laboratorio completo (v0.2) queda **superada** por
esta reformulación; su contenido permanece en el historial de Git.

## Módulos y costos estimados

| Módulo | Bienes base USD | Condicional USD | Servicio USD |
|---|---:|---:|---:|
| M0 — HIL | 960 | 0 | 0 |
| M1 — Potencia LV | 3.580 | 1.200 | 0 |
| M2 — Potencia HV | 3.900 | 800 | 0 |
| M3 — Comunicaciones | 300 | 2.200 | 0 |
| M4 — Ambiental/EMC | 0 | 0 | 10.000 |
| **Total** | **8.740** | **4.200** | **10.000** |

Con logística (12 %) e IVA (19 %): base **11.649 USD** (≈46,6 M COP);
base + condicionales **17.246 USD** (≈69,0 M COP); servicio externo
**10.000 USD** adicional. Estimaciones ±30 %, no cotizaciones.

## Columnas

Base A/B/C: `id`, `componente`, `fabricante`, `referencia`, `cantidad`,
`precio_unitario_usd`, `subtotal_usd`, `precio_unitario_cop`, `subtotal_cop`,
`proveedor_canal`, `disponibilidad_colombia`, `arquitecturas`, `notas`.

Validación: `id`, `modulo`, `tipo` (propio/compartido/externo),
`condicion` (base/condicional/servicio/no adquirir), `componente`,
`fabricante`, `referencia`, `cantidad`, `precio_unitario_usd`,
`subtotal_usd`, `justificacion`, `alternativa_no_adquisicion`.

## Supuestos

- 1 USD = 4.000 COP.
- Precios ex-works, diciembre de 2026, sin IVA.
- Logística e importación: 12 % del subtotal de bienes.
- IVA: 19 % sobre bienes + logística. Servicios externos cotizados aparte.
- No incluye aranceles específicos, transporte real, seguro, mano de obra,
  calibración ni pruebas.

## Límites

- Los precios, referencias y disponibilidad son estimaciones; requieren
  cotización formal.
- La BOM no sustituye el diseño electrónico de B23, la evaluación de riesgos,
  la EMC ni la validación física.
- No se compraron componentes, no se energizó equipo y no se inició B23.
- No se declara conformidad, PL/SIL ni aptitud industrial.
