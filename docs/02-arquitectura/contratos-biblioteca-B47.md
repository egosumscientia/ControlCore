# Contratos de la biblioteca de componentes dinámicos — B47

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Extensiones aditivas de contratos espaciales y de informes
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06

---

## 1. Regla general de compatibilidad

Las extensiones B47 son **aditivas** sobre `controlcore.spatial/1`,
`controlcore.symbols/1` y `controlcore.scene/1`. No se cambia la versión mayor.
Un documento o catálogo que no declare los campos nuevos conserva exactamente su
canonicalización, su SHA-256 y sus validaciones. Los campos nuevos son
opcionales; un consumidor que no los conozca los conserva sin interpretarlos.

## 2. Dominios de conexión ampliados

| Dominio | Tipos admitidos |
|---|---|
| `electrical` | `power_ac`, `power_dc`, `control_signal`, `field`, `earth` |
| `mechanical` | `shaft`, `coupling`, `linear`, `mount`, `brake`, `belt`, `rope`, `lead_screw`, `rack`, `guide` |
| `communication` | `ethernet`, `modbus_rtu`, `modbus_tcp`, `profinet`, `opc_ua`, `spi`, `i2c`, `uart` |
| `containment` | `cable_tray`, `conduit` |
| `hydraulic` | `hydraulic_pressure`, `hydraulic_return`, `hydraulic_line` |
| `pneumatic` | `air_supply`, `air_exhaust`, `vacuum` |

Invariantes: el dominio y el tipo de la ruta deben coincidir con el puerto; no
se excede `max_connections`; no hay extremos huérfanos salvo `unconnected`
explícito; una ruta no crea red ni comportamiento físico.

## 3. `controlcore.symbols/1` — extensión

Campos opcionales nuevos en `SymbolDefinition`:

```json
{
  "category_group": "transmission",
  "dimensions_mm": {"width": 700, "height": 500, "depth": 320},
  "moving_parts": [
    {
      "part_id": "rotor",
      "label": "Rotor",
      "kind": "rotor",
      "pivot_mm": {"x": 0, "y": 0},
      "axis": "z",
      "default_ratio": 1,
      "default_unit": "deg",
      "primitives": [
        {"type": "line", "x1": -180, "y1": 0, "x2": 180, "y2": 0, "stroke": "contrast", "strokeWidth": 18}
      ]
    }
  ]
}
```

Reglas:

- `part_id` único dentro del símbolo; `primitives` usa la lista blanca existente.
- Las primitivas de una parte móvil se dibujan en una capa visual propia; no
  forman parte de la geometría editable ni de la física.
- `default_ratio` es una relación de presentación, no una constante física.
- El símbolo de reserva y los 66 símbolos existentes no cambian.

## 4. `controlcore.spatial/1` — extensión `bindings.visual[]`

```json
{
  "binding_id": "vb-pump-rotor",
  "spatial_id": "pump-1",
  "property": "rotation",
  "part_id": "impeller",
  "quantity": "shaft_angle_deg",
  "unit": "deg",
  "integration": "direct",
  "sign": 1,
  "scale": 1.0,
  "offset": 0.0,
  "clamp": {"min": -100000, "max": 100000},
  "stale_after_ms": 1500
}
```

Propiedades admitidas: `rotation`, `translation_x`, `translation_y`,
`scale_x`, `scale_y`, `flow`, `state`, `visibility`.

Magnitudes y unidades admitidas (registro B47.2):

| Magnitud | Unidades | Uso visual |
|---|---|---|
| `shaft_angle_deg` | `deg` | rotación |
| `shaft_speed_rpm` | `rpm` | rotación integrada, flujo |
| `angular_acceleration_rad_s2` | `rad/s2` | rotación (indicador) |
| `position_mm` | `mm` | traslación |
| `velocity_mm_s` | `mm/s` | traslación integrada |
| `acceleration_mm_s2` | `mm/s2` | traslación (indicador) |
| `torque_nm` | `N·m` | indicador/estado |
| `pressure_bar` | `bar`, `kPa`, `MPa` | indicador/estado |
| `flow_l_min` | `L/min`, `m3/h` | flujo |
| `tension_n` | `N` | indicador |
| `diameter_mm` | `mm` | escala de bobina |
| `temperature_c` | `°C` | estado |
| `operating_state` | `1` | estado |

Invariantes:

- `binding_id` único en todo el documento.
- `spatial_id` debe existir; `part_id` debe existir si el símbolo declara partes.
- `unit` debe pertenecer a la magnitud; `scale`, `offset` y `clamp` finitos.
- `stale_after_ms > 0`.
- La ausencia de lectura se representa como `unknown`/`stale`; nunca como cero.
- El vínculo no almacena valores ni series.

## 5. `controlcore.spatial/1` — extensión `relations[]`

```json
{
  "relation_id": "rel-gear-1",
  "kind": "gear",
  "from": {"placement_id": "motor-1", "port_id": "shaft"},
  "to": {"placement_id": "reducer-1", "port_id": "input"},
  "ratio": 2.5,
  "unit": "ratio",
  "sign": -1,
  "source": "explicit_model",
  "model_ref": "B43:gear-pair",
  "metadata": {"note": "relación declarada"}
}
```

Tipos: `gear`, `belt`, `coupling`, `pulley`, `lead_screw`, `rack_pinion`,
`hoist`.

Invariantes:

- `relation_id` único; extremos existentes; no hay auto-relación.
- `ratio` finito y distinto de cero; `unit` en `ratio` o `mm/rev`.
- `source` debe ser `explicit_model`; una ruta gráfica por sí sola **no**
  autoriza una relación.
- El grafo de relaciones no contiene ciclos.
- `lead_screw` exige `unit: "mm/rev"`.
- Una relación no crea ni modifica telemetría, órdenes ni protecciones.

## 6. `controlcore.scene/1` — extensión de elemento

`SceneItem.visual` es opcional y derivado; nunca se persiste:

```json
{
  "rotation_deg": 42.5,
  "translate_mm": {"x": 12, "y": 0},
  "scale": {"x": 1.1, "y": 1.0},
  "parts": {
    "impeller": {"rotation_deg": 42.5},
    "belt": {"translate_mm": {"x": 8, "y": 0}},
    "drum": {"scale": {"x": 1.2, "y": 1.2}}
  },
  "flow": {"active": true, "phase": 0.4, "direction": 1},
  "opacity": 1
}
```

La escena resuelta sigue sin contener `bindings` ni valores físicos. `visual`
es un parche de presentación generado en el cliente.

## 7. Canonicalización y digest

- Los campos nuevos se ordenan canónicamente cuando están presentes.
- Si `relations` está ausente o vacío y `bindings.visual` está ausente o vacío,
  el documento se serializa exactamente como antes de B47.
- Si están presentes, forman parte del payload y del SHA-256.
- `integrity` continúa al final y se recalcula con `sealSpatialDocument`.

## 8. Informes `controlcore.report/1` — familia `R-ESP-01`

Nueva familia aditiva:

| Tipo | Título |
|---|---|
| `spatial_evidence` | Evidencia espacial 2D de máquina |

Secciones: plano, inventario, dimensiones y vinculaciones, movimiento y
sincronización, estados y evidencias, trazabilidad. Las figuras se declaran en
`section.figures[]` con `figure_id`, `title`, `kind: "svg"` y `svg` acotado; el
CSV omite figuras y conserva tablas; el PDF dibuja la figura con primitivas
seguras. Los 25 tipos B40 existentes no se alteran.

## 9. Versionado y rechazo

- Una versión mayor desconocida se rechaza.
- Una extensión aditiva desconocida se conserva.
- Los validadores de servidor son la autoridad; los del cliente mejoran la
  experiencia.
- Un documento inválido no se persiste parcialmente.

---

**ControlCore — makeAutomatic**
**Contratos B47 — v1.0 — 2026-12-06**
