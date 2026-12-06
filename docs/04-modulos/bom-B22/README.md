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
| `bom-B22-resumen.csv` | Resumen de costos por arquitectura |

## Columnas

- `id`: identificador de la línea.
- `componente`, `fabricante`, `referencia`: descripción y referencia comercial propuesta.
- `cantidad`: unidades.
- `precio_unitario_usd`, `subtotal_usd`: precio de referencia en USD.
- `precio_unitario_cop`, `subtotal_cop`: conversión a COP.
- `proveedor_canal`: canal estimado; no es una orden de compra.
- `disponibilidad_colombia`: estimación; **no se verificó stock en tiempo real**.
- `arquitecturas`: A, B, C o combinación.
- `notas`: condición o pendiente.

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
