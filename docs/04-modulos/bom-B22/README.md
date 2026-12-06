# BOM B22 — ControlCore

**Estado:** Propuesta para aprobación del propietario. No son cotizaciones ni autorizan compras.
**Fecha:** 2026-12-06 · **Bloque:** B22
**Documento técnico:** `docs/04-modulos/seleccion-componentes-B22.md`

## Archivos

| Archivo | Contenido |
|---|---|
| `bom-B22-A-esp32.csv` | Arquitectura A — ESP32 autónomo |
| `bom-B22-B-plc.csv` | Arquitectura B — PLC Siemens autónomo |
| `bom-B22-C-hibrida.csv` | Arquitectura C — PLC + ESP32 |
| `bom-B22-resumen.csv` | Resumen de costos de la base de un eje |
| `bom-B22-multifamilia.csv` | Componentes comunes, compartidos y específicos para las siete familias y 16 variantes |
| `bom-B22-multifamilia-resumen.csv` | Costos combinados base + multifamilia |

## Columnas

Base A/B/C (`bom-B22-A/B/C*.csv`): `id`, `componente`, `fabricante`,
`referencia`, `cantidad`, `precio_unitario_usd`, `subtotal_usd`,
`precio_unitario_cop`, `subtotal_cop`, `proveedor_canal`,
`disponibilidad_colombia`, `arquitecturas`, `notas`.

Multifamilia (`bom-B22-multifamilia.csv`): `id`, `grupo`, `componente`,
`fabricante`, `referencia`, `cantidad`, `precio_unitario_usd`,
`subtotal_usd`, `familias_variantes`, `reutiliza_base`, `notas`. La columna
`grupo` distingue común, compartido por grupo y específico; `reutiliza_base`
evita duplicar componentes de la base A/B/C.

## Composición multifamilia

La BOM multifamilia es **adicional** a la base A/B/C. Reutiliza el motor DC PM,
encoder, puente VNH5019, fuente 24 V, chopper, cadena de seguridad y carga de
la base; no los duplica. Agrega:

- **Común:** PC edge, switch gestionado, transductor de par, dinamómetro,
  instrumentación, base mecánica, ampliación de seguridad y cableado.
- **Compartido por grupo:** bus de 48 V e inversor LV; transformador, bus DC
  de 540 V, inversor HV y sensado para inducción/síncrona; puentes de paso a
  paso; fuente de campo; encoder de 2500 ppr.
- **Específico:** máquinas DC compound, BLDC, PMSM SPM/IPM, inducción jaula/
  rotor bobinado, síncrona saliente/cilíndrica, paso a paso híbrido 2f/3f, PM,
  VR y SRM; puente asimétrico del SRM.

La operación es **secuencial por familia** sobre una base mecánica y de
instrumentación compartida. El dinamómetro sustituye la carga para el banco
multifamilia; la Ogura de la base queda como carga de respaldo y no se compra
una segunda. La carga de 4 cuadrantes (PMSM + drive) es opcional y no está
incluida en el total.

## Resumen combinado (estimación ±25 %, no cotización)

| Escenario | Bienes USD | Total con logística e IVA USD | Total COP |
|---|---:|---:|---:|
| A + multifamilia, instrumentos nuevos | 88.670 | 118.179 | 472.717.504 |
| B + multifamilia, instrumentos nuevos | 90.750 | 120.952 | 483.806.400 |
| C + multifamilia, instrumentos nuevos | 90.580 | 120.725 | 482.900.096 |
| A + multifamilia, instrumentos existentes | 79.070 | 105.385 | 421.537.984 |
| B + multifamilia, instrumentos existentes | 81.150 | 108.157 | 432.626.880 |
| C + multifamilia, instrumentos existentes | 80.980 | 107.930 | 431.720.576 |

Los escenarios con instrumentos existentes descuentan analizador de potencia,
osciloscopio, cámara térmica y comprobador de aislamiento; deben verificarse
antes de comprar para evitar adquisiciones duplicadas. Los precios son
estimaciones de planificación y requieren cotización formal.

## Supuestos

- 1 USD = 4.000 COP.
- Precios ex-works, diciembre de 2026, sin IVA.
- Logística e importación: 12 % del subtotal de bienes.
- IVA: 19 % sobre bienes + logística.
- No incluye aranceles específicos, transporte real, seguro, mano de obra, calibración ni pruebas.

## Límites

- Los precios y referencias requieren cotización formal y confirmación de disponibilidad.
- Las referencias de motor y freno requieren confirmar código de pedido y opciones.
- La BOM no sustituye el diseño electrónico de B23 ni la evaluación de riesgos.
- No se compraron componentes ni se energizó ningún equipo.
