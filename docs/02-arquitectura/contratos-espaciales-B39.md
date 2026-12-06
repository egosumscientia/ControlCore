# Contratos espaciales — B39.0

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Especificación normativa de los contratos espaciales
**Versión:** 1.5
**Estado:** Completado técnicamente — pendiente de aceptación formal (DEC-B39-001)
**Fase:** Fase VII — Estación espacial 2D
**Bloque:** B39.0 — exclusivamente documental y arquitectónico
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance y convenciones

Este documento define los cuatro contratos de la estación espacial 2D:

1. `controlcore.spatial/1` — documento de autoría espacial.
2. `controlcore.scene/1` — escena resuelta para renderizado.
3. `controlcore.symbols/1` — catálogo declarativo de símbolos.
4. `controlcore.spatial.bundle/1` — contenedor portátil de importación/exportación.

Son contratos **de datos**, no de comportamiento físico ni de control. Ninguno contiene código ejecutable, expresiones, comandos, parámetros físicos aprobados ni valores de telemetría.

Los cuatro contratos son **propios de ControlCore** y se definen en este documento. B39.1 puede reutilizar y adaptar código compatible de geometría, escena, renderizado, símbolos e interacción, pero los validadores se adaptan a estos contratos. Ningún literal de contrato, esquema, identificador, espacio de nombres o formato de almacenamiento de un producto de origen forma parte de `controlcore.*`.

### 1.1. Convenciones comunes

| Convención | Regla |
|---|---|
| Codificación | UTF-8, normalización NFC |
| Longitudes | Enteros en milímetros (`mm`) |
| Ángulos | Grados decimales, hasta 0,001°, normalizados a `[0, 360)` |
| Coordenadas | `x` a la derecha, `y` hacia arriba; rotación antihoraria positiva |
| Identificadores | `^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$`; estables e inmutables |
| Fechas | RFC 3339 en UTC |
| Nulos | Prohibidos en el documento; un campo opcional se omite |
| Campos desconocidos | Se conservan si son aditivos; no se interpretan |
| Versión mayor | El literal `/N` es obligatorio; `/N` desconocido se rechaza |
| Digest | SHA-256 sobre la forma canónica, excluyendo el propio bloque `integrity` |
| Límites | Profundidad JSON ≤ 64; cadena ≤ 64 KiB; array ≤ 100.000; documento ≤ 64 MiB |

### 1.2. Tipos comunes

```json
{
  "point_mm": {"x": 1200, "y": 3400},
  "rect_mm": {"x": 100, "y": 200, "width": 800, "height": 600},
  "transform": {"x": 1200, "y": 3400, "rotation_deg": 90, "scale_x": 1, "scale_y": 1},
  "provenance": {
    "origin": "manual",
    "actor": "technician",
    "created_at": "2026-12-06T12:00:00Z",
    "source_ref": "optional"
  },
  "diagnostic": {
    "code": "SPATIAL_PORT_DOMAIN_MISMATCH",
    "severity": "error",
    "message": "El dominio del puerto no coincide con la ruta.",
    "path": "/routes/12",
    "item_id": "rt-012"
  },
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

`provenance.origin` admite `manual`, `template`, `import`, `generation`, `migration`. No implica veracidad física.

## 2. `controlcore.spatial/1` — documento de autoría

### 2.1. Raíz

```json
{
  "contract": "controlcore.spatial/1",
  "schema_version": 1,
  "spatial_id": "sp-plant-a",
  "revision": 12,
  "title": "Planta A — línea 1",
  "units": {"length": "mm", "angle": "deg"},
  "coordinate_system": {"x": "right", "y": "up", "rotation": "counterclockwise"},
  "frames": [],
  "placements": [],
  "routes": [],
  "layers": [],
  "annotations": [],
  "groups": [],
  "bindings": {"equipment": [], "telemetry": [], "alarms": [], "controls": []},
  "metadata": {"author": "technician", "created_at": "2026-12-06T12:00:00Z", "tags": []},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

Campos obligatorios: `contract`, `schema_version`, `spatial_id`, `revision`, `units`, `coordinate_system`, `frames`, `placements`, `routes`, `layers`, `bindings`, `metadata`, `integrity`.

### 2.2. Marcos

Un árbol de marcos con transformación local. La transformación mundial es la composición desde la raíz.

```json
{
  "frame_id": "level:1",
  "kind": "level",
  "parent_id": "building:main",
  "name": "Planta 1",
  "origin_mm": {"x": 0, "y": 0},
  "rotation_deg": 0,
  "extent_mm": {"x": 0, "y": 0, "width": 24000, "height": 16000},
  "elevation_mm": 0
}
```

- `kind ∈ {site, building, level, area, station}`.
- La raíz tiene `parent_id` ausente y `kind = site`.
- Sin ciclos; profundidad máxima 8.
- `extent_mm` es local al marco; se valida que sea finito y no negativo.
- `elevation_mm` es metadato; no se usa para renderizado 2D.
- La transformación local es `{origin_mm, rotation_deg}`; no se admiten escalas por marco.

### 2.3. Colocaciones

```json
{
  "placement_id": "motor-axis-1",
  "frame_id": "level:1",
  "equipment_ref": "family:dc_pm:axis-1",
  "symbol_id": "cc.motor.dc.pm",
  "anchor_mm": {"x": 4200, "y": 3100},
  "rotation_deg": 90,
  "footprint_mm": {"x": -80, "y": -60, "width": 160, "height": 120},
  "layer_id": "equipment",
  "z_index": 10,
  "provenance": {"origin": "manual"},
  "metadata": {}
}
```

- `placement_id` identifica el objeto espacial; `equipment_ref` identifica la entidad funcional y es opaco para la escena.
- `equipment_ref` puede omitirse en un layout sin topología.
- `footprint_mm` es local al ancla; el ancla no tiene que ser el centro.
- `rotation_deg` se normaliza a `[0, 360)`.
- `z_index` ordena dentro de la capa; empate por `placement_id`.
- Una entidad funcional tiene como máximo una colocación primaria. Las vistas adicionales usan `alias_of` explícito y no cuentan como colocación primaria.
- Un `symbol_id` inexistente es un error de validación, no una sustitución silenciosa.

### 2.4. Rutas

```json
{
  "route_id": "rt-axis-1-power",
  "domain": "electrical",
  "connection_type": "power_dc",
  "layer_id": "connection",
  "from": {"kind": "port", "placement_id": "drive-axis-1", "port_id": "dc_out"},
  "to": {"kind": "port", "placement_id": "motor-axis-1", "port_id": "dc_in"},
  "waypoints_mm": [
    {"x": 4500, "y": 2900},
    {"x": 4200, "y": 2900},
    {"x": 4200, "y": 3040}
  ],
  "functional_connection_ref": "conn:axis-1-power",
  "bus_ref": "optional-communication-bus",
  "provenance": {"origin": "manual"}
}
```

- `domain ∈ {electrical, mechanical, communication, containment}`.
- `connection_type` debe pertenecer al dominio (véase §2.8).
- Extremos: `port`, `anchor` o `unconnected`. `port` exige `placement_id` y `port_id`; `anchor` exige `frame_id` y `point_mm`.
- `waypoints_mm` tiene al menos 2 puntos; el orden se conserva.
- `functional_connection_ref` es opcional. Si existe, debe resolver a una conexión del modelo funcional; la escena no la crea.
- `bus_ref` es opcional y solo para comunicación; varias rutas con el mismo `bus_ref` representan un bus. Sin `bus_ref`, la comunicación es punto a punto.
- Una ruta no crea una red eléctrica, un acoplamiento físico ni un enlace de comunicación. Solo representa su geometría y sus extremos declarados.

### 2.5. Capas

```json
{
  "layer_id": "equipment",
  "name": "Equipos",
  "kind": "equipment",
  "order": 30,
  "visible": true,
  "locked": false,
  "opacity": 1.0
}
```

- `kind ∈ {structure, equipment, connection, annotation, overlay, diagnostic}`.
- `order` es único; orden ascendente. Empate no permitido.
- `visible` y `locked` son presentacionales; no alteran la semántica.
- `opacity` en `[0, 1]`.
- Capas obligatorias en una escena: al menos `structure` y `equipment`. Las demás son opcionales.

### 2.6. Anotaciones y grupos

```json
{
  "annotation_id": "note-01",
  "layer_id": "annotation",
  "frame_id": "level:1",
  "anchor_mm": {"x": 1000, "y": 1000},
  "kind": "text",
  "text": "Zona de ensayo",
  "rotation_deg": 0,
  "style_ref": "annotation.default"
}
```

- `kind ∈ {text, callout, dimension, note}`.
- El texto es datos, no marcado; se escapa al renderizar.
- Las dimensiones son anotaciones, no mediciones verificadas.

```json
{"group_id": "grp-line-1", "name": "Línea 1", "placement_ids": ["motor-axis-1", "drive-axis-1"], "layer_id": "equipment"}
```

- Un grupo es un conjunto de selección; no tiene transformación propia ni altera la jerarquía de marcos.
- Un `placement_id` puede pertenecer a varios grupos.

### 2.7. Vínculos declarativos

```json
{
  "bindings": {
    "equipment": [
      {"spatial_id": "motor-axis-1", "functional_id": "family:dc_pm:axis-1", "role": "motor", "catalog_ref": "cc.motor.dc.pm"}
    ],
    "telemetry": [
      {"binding_id": "tel-speed-1", "spatial_id": "motor-axis-1", "quantity": "speed_rpm", "unit": "rpm", "source": "runtime", "aggregation": "instant", "stale_after_ms": 1000}
    ],
    "alarms": [
      {"binding_id": "alm-axis-1", "spatial_id": "motor-axis-1", "source": "family:dc_pm:axis-1"}
    ],
    "controls": [
      {"spatial_id": "motor-axis-1", "surface": "family", "commands": ["start", "stop", "reset"]}
    ]
  }
}
```

Reglas:

- `equipment.functional_id` es opaco; la API lo valida contra el modelo funcional.
- `equipment.role ∈ {motor, drive, supply, sensor, controller, load, protection, connectivity}`.
- `telemetry.quantity` es único por `spatial_id`; `unit` es obligatorio; `aggregation ∈ {instant, mean, max, min, sum}`.
- `alarms` no almacena estado, código de alarma ni marca temporal; solo el origen.
- `controls.commands` enumera comandos admitidos; no los ejecuta ni define su lógica.
- Ningún vínculo contiene valores, series, estados ni resultados.
- Un vínculo huérfano es un error de validación.

### 2.8. Tipos de conexión

| Dominio | Tipos |
|---|---|
| `electrical` | `power_ac`, `power_dc`, `control_signal`, `field`, `earth` |
| `mechanical` | `shaft`, `coupling`, `linear`, `mount`, `brake` |
| `communication` | `ethernet`, `modbus_rtu`, `modbus_tcp`, `profinet`, `opc_ua`, `spi`, `i2c`, `uart` |
| `containment` | `cable_tray`, `conduit` |

### 2.9. Invariantes

1. IDs únicos en todas las colecciones.
2. Marcos sin ciclos, con padre existente y profundidad ≤ 8.
3. Colocaciones con marco y símbolo existentes; huella positiva y finita.
4. Rutas con ≥ 2 puntos y extremos resolubles.
5. Dominio y tipo de ruta compatibles con los puertos de los extremos.
6. `max_connections` de cada puerto no excedido.
7. Acoplamientos mecánicos sin ciclos dentro de un mismo eje.
8. Comunicación punto a punto con exactamente dos extremos; un bus se representa con varias rutas que comparten `bus_ref` y cada una conserva dos extremos.
9. Capas con `order` único.
10. Vínculos que referencian colocaciones existentes.
11. Ninguna ruta o vínculo crea topología funcional.
12. Los campos numéricos son finitos; no se admiten `NaN` ni `Infinity`.

### 2.10. Canonicalización

- Claves ordenadas lexicográficamente en todo el documento.
- UTF-8 NFC; sin BOM.
- Longitudes enteras; ángulos a 0,001°; `-0` normalizado a `0`.
- Arrays de IDs ordenados por ID, salvo `waypoints_mm` y `placement_ids` de grupo, que conservan el orden declarado.
- Sin espacios insignificantes en la serialización canónica.
- `integrity` se excluye del cálculo y se inserta al final.
- El digest de una escena sin cambios es estable entre exportaciones.

## 3. `controlcore.scene/1` — escena resuelta

La escena resuelta es **derivada** de `spatial/1` + `symbols/1` + viewport + LOD. No es fuente de verdad y no se edita. Se permite caché si se verifica `source.digest`.

### 3.1. Raíz

```json
{
  "contract": "controlcore.scene/1",
  "schema_version": 1,
  "source": {
    "contract": "controlcore.spatial/1",
    "spatial_id": "sp-plant-a",
    "revision": 12,
    "digest": "hex"
  },
  "symbols": {"catalog_id": "controlcore.industrial", "catalog_version": "1.0.0", "digest": "hex"},
  "units": {"length": "mm", "angle": "deg"},
  "frames": [],
  "items": [],
  "bounds_mm": {"x": 0, "y": 0, "width": 24000, "height": 16000},
  "lod": {"thresholds_px_per_mm": [0.00035, 0.0008, 0.0025], "level": 2},
  "diagnostics": [],
  "stats": {"frames": 6, "placements": 250, "routes": 500, "annotations": 50},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

### 3.2. Marcos resueltos

```json
{
  "frame_id": "level:1",
  "parent_id": "building:main",
  "world_matrix": [1, 0, 0, 1, 0, 0],
  "bounds_mm": {"x": 0, "y": 0, "width": 24000, "height": 16000}
}
```

`world_matrix` es afín `[a, b, c, d, e, f]`:

```
x' = a·x + c·y + e
y' = b·x + d·y + f
```

La inversión de y para SVG no se aplica en la escena; se aplica en el adaptador de viewport del renderizador.

### 3.3. Elementos resueltos

```json
{
  "item_id": "motor-axis-1",
  "kind": "equipment",
  "layer_id": "equipment",
  "order": 10,
  "world_transform": {"x": 4200, "y": 3100, "rotation_deg": 90, "scale_x": 1, "scale_y": 1},
  "geometry": {"type": "rect", "rect_mm": {"x": -80, "y": -60, "width": 160, "height": 120}},
  "bounds_mm": {"x": 4120, "y": 3040, "width": 120, "height": 160},
  "symbol_id": "cc.motor.dc.pm",
  "lod_min": "L1",
  "lod_max": "L3",
  "selectable": true,
  "entity_ref": "family:dc_pm:axis-1",
  "label": "M1",
  "accessible_label": "Motor DC PM, eje 1",
  "status": "stopped",
  "provenance": {"origin": "manual"}
}
```

- `kind ∈ {frame, space, equipment, route, annotation, aggregate}`.
- `geometry.type ∈ {rect, polygon, polyline, point}`.
- `bounds_mm` es el AABB mundial; para rotaciones puede sobreestimar.
- `status` es un estado visual derivado de telemetría o alarma; nunca se persiste en `spatial/1`.
- `aggregate` representa un grupo colapsado por LOD; su `item_id` es `aggregate:<frame_id>`.

### 3.4. Diagnósticos y estadísticas

- `diagnostics` usa el tipo común; una escena con diagnósticos `error` no se renderiza como válida.
- `stats` informa conteos y elementos omitidos por virtualización; nunca oculta truncamientos.
- Si se supera el presupuesto de nodos, la escena incluye `aggregated: true` y el detalle de qué se agregó.

### 3.5. Invariantes

1. `source.digest` coincide con el documento de autoría.
2. Todo `item_id` es único.
3. Todo `frame_id` referenciado existe.
4. `world_matrix` es finita y no singular.
5. `bounds_mm` contiene la geometría resuelta.
6. `lod.level` es un entero `0`–`3`, correspondiente a `L0`–`L3`.
7. Las alarmas y enclavamientos no se omiten por LOD.
8. La escena no contiene bindings, valores de telemetría ni comandos.

## 4. `controlcore.symbols/1` — catálogo de símbolos

### 4.1. Raíz

```json
{
  "contract": "controlcore.symbols/1",
  "schema_version": 1,
  "catalog_id": "controlcore.industrial",
  "catalog_version": "1.0.0",
  "symbols": [],
  "metadata": {"author": "makeAutomatic", "created_at": "2026-12-06T12:00:00Z"},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

### 4.2. Símbolo

```json
{
  "symbol_id": "cc.motor.dc.pm",
  "version": "1.0.0",
  "label": "Motor DC PM",
  "category": "motor",
  "equipment_kind": "motor",
  "family": "dc",
  "variant": "pm",
  "bbox_mm": {"x": -80, "y": -60, "width": 160, "height": 120},
  "anchor_mm": {"x": 0, "y": 0},
  "rotation_policy": "free",
  "ports": [
    {
      "port_id": "dc_in",
      "label": "Alimentación DC",
      "domain": "electrical",
      "connection_types": ["power_dc"],
      "position_mm": {"x": -80, "y": 0},
      "direction": "left",
      "max_connections": 1
    }
  ],
  "lod": {
    "L0": {"primitives": [{"type": "rect", "x": -80, "y": -60, "width": 160, "height": 120, "role": "body"}]},
    "L1": {"primitives": []},
    "L2": {"primitives": []},
    "L3": {"primitives": []}
  },
  "states": {
    "default": {"body": "body", "stroke": "stroke"},
    "running": {"body": "running", "stroke": "stroke"},
    "fault": {"body": "fault", "stroke": "fault"}
  },
  "status_ring": {"radius_mm": 100, "stroke_mm": 8},
  "metadata": {}
}
```

- `symbol_id` es único y estable; `version` permite evolución.
- `equipment_kind ∈ {motor, drive, supply, sensor, controller, load, protection, connectivity, structure, annotation}`.
- `family` y `variant` solo aplican a motores; en otros equipos se omiten.
- `rotation_policy ∈ {free, 90, fixed}`.
- `bbox_mm` es local al ancla; `anchor_mm` está dentro de la caja.
- Los puertos usan coordenadas locales al ancla.
- `direction ∈ {left, right, up, down, bidirectional}`.
- `max_connections >= 1`.
- `lod` puede omitir niveles; se usa el nivel inferior disponible.
- `states` solo define estilos visuales; no define comportamiento.

### 4.3. Primitivas permitidas

`rect`, `circle`, `line`, `polyline`, `polygon`, `path`, `text`.

Atributos permitidos: posición, dimensiones, radio, puntos, `d` de path con comandos absolutos, rol de color (`body`, `stroke`, `contrast`, `running`, `fault`, `warning`, `muted`), ancho de trazo, dash, texto y anclaje. Prohibidos: `script`, `foreignObject`, `on*`, `href`, `xlink:href`, `style` con `url()`, filtros externos, imágenes remotas y fuentes remotas.

### 4.4. Precedencia de símbolo

1. `placement.symbol_id` explícito.
2. `catalog_ref` explícito en el vínculo de equipo.
3. Correspondencia por `family`/`variant`.
4. Correspondencia por `equipment_kind`.
5. Símbolo de reserva `cc.fallback`.

Una sustitución por reserva genera un diagnóstico `SPATIAL_SYMBOL_FALLBACK`; no es silenciosa.

### 4.5. Invariantes

1. `symbol_id` único.
2. Puertos con `port_id` único dentro del símbolo.
3. `connection_types` coherentes con `domain`.
4. Geometría finita y dentro de límites razonables (≤ 10.000 mm por lado).
5. Sin contenido ejecutable ni referencias externas.
6. Toda entrada de catálogo tiene símbolo o declaración explícita de fallback.

## 5. `controlcore.spatial.bundle/1` — contenedor portátil

### 5.1. Estructura

```
manifest.json
spatial/scene.json
symbols/catalog.json
assets/<archivo>            (opcional; solo si el catálogo lo declara)
scenarios/scenarios.json    (opcional; solo referencias)
SHA256SUMS
```

- El manifiesto es obligatorio y se valida primero.
- `SHA256SUMS` contiene una línea por entrada, con digest y ruta relativa.
- No se admiten rutas absolutas, `..`, enlaces simbólicos, duplicados ni colisiones de mayúsculas.
- No se admiten ejecutables, macros, scripts, HTML ni SVG con contenido activo.

### 5.2. Manifiesto

```json
{
  "contract": "controlcore.spatial.bundle/1",
  "schema_version": 1,
  "bundle_id": "bnd-20261206-001",
  "created_at": "2026-12-06T12:00:00Z",
  "created_by": "technician",
  "entries": [
    {"path": "spatial/scene.json", "media_type": "application/json", "bytes": 12345, "sha256": "hex"},
    {"path": "symbols/catalog.json", "media_type": "application/json", "bytes": 23456, "sha256": "hex"}
  ],
  "spatial": {"path": "spatial/scene.json", "contract": "controlcore.spatial/1", "digest": "hex"},
  "symbols": {"path": "symbols/catalog.json", "catalog_id": "controlcore.industrial", "catalog_version": "1.0.0", "digest": "hex"},
  "scenarios": [{"scenario_id": "sc-axis-nominal", "digest": "hex"}],
  "limits": {"max_entries": 512, "max_uncompressed_bytes": 67108864}
}
```

- `bundle_id` es único por exportación.
- `entries` ordenadas por `path`; sin duplicados.
- Cada `sha256` se verifica antes de importar.
- `spatial.digest` y `symbols.digest` deben coincidir con los documentos embebidos.
- `scenarios` solo referencia escenarios existentes; no incluye resultados ni valores.

### 5.3. Importación

1. Verificar manifiesto, versión, rutas y límites.
2. Verificar checksums de todas las entradas.
3. Validar `spatial/1` y `symbols/1`.
4. Resolver referencias funcionales; las referencias desconocidas son error, no advertencia.
5. Validar que la escena no crea topología ni parámetros físicos.
6. Crear una revisión nueva en una transacción; nunca sobrescribir.
7. Registrar operación, actor, digest y resultado.

Cualquier error rechaza el bundle completo. No hay importación parcial.

### 5.4. Exportación

- Exporta el documento canónico y el catálogo utilizado (snapshot), no el catálogo vivo completo.
- Incluye checksums y digest.
- El mismo contenido produce los mismos digests de entrada; el contenedor puede variar en metadatos de compresión.
- No exporta telemetría, alarmas, credenciales, rutas absolutas ni información de sesión.

### 5.5. Límites y seguridad

| Límite | Valor |
|---|---|
| Entradas | 512 |
| Documento descomprimido | 64 MiB |
| Bundle comprimido | 32 MiB |
| Profundidad JSON | 64 |
| Cadena | 64 KiB |
| Entidades | 10.000 |
| Rutas | 20.000 |
| Activo individual | 8 MiB |

- Rechazo de bombas de descompresión por ratio y tamaño.
- Rechazo de enlaces simbólicos y rutas que escapan del contenedor.
- Validación de tipo MIME declarado frente a contenido.
- Sin cifrado ni firma en `/1`; la integridad es SHA-256. La firma digital, si se requiere, será un contrato posterior.

## 6. Versionado y migración

- `/1` es la versión normativa inicial. Un cambio incompatible requiere `/2` y un migrador explícito.
- Campos aditivos opcionales pueden añadirse sin cambiar la versión mayor; los consumidores los conservan si no los interpretan.
- Un campo obligatorio nuevo requiere versión mayor.
- La migración se prueba con: escena vacía, S1, S2, bundle exportado, bundle con extensión desconocida y bundle inválido.
- Una migración fallida no altera la revisión de origen.
- No se eliminan campos históricos sin registrar la decisión y conservar trazabilidad.

## 7. Validación

### 7.1. Niveles

| Nivel | Efecto |
|---|---|
| `error` | Rechaza el documento o la importación |
| `warning` | Acepta con diagnóstico visible |
| `info` | Acepta sin efecto |

### 7.2. Códigos mínimos

| Código | Nivel | Causa |
|---|---|---|
| `SPATIAL_SCHEMA_VERSION` | error | Versión mayor desconocida |
| `SPATIAL_DUPLICATE_ID` | error | ID repetido |
| `SPATIAL_FRAME_CYCLE` | error | Ciclo de marcos |
| `SPATIAL_FRAME_DEPTH` | error | Profundidad > 8 |
| `SPATIAL_FRAME_MISSING` | error | Marco padre o de colocación inexistente |
| `SPATIAL_SYMBOL_MISSING` | error | Símbolo inexistente |
| `SPATIAL_SYMBOL_FALLBACK` | warning | Símbolo de reserva aplicado |
| `SPATIAL_PORT_MISSING` | error | Puerto inexistente |
| `SPATIAL_PORT_DOMAIN_MISMATCH` | error | Dominio/tipo incompatible |
| `SPATIAL_PORT_OVERFLOW` | error | `max_connections` excedido |
| `SPATIAL_ROUTE_DEGENERATE` | error | Menos de 2 puntos |
| `SPATIAL_ROUTE_ORPHAN` | error | Extremo no resoluble |
| `SPATIAL_MECHANICAL_CYCLE` | error | Ciclo mecánico en un eje |
| `SPATIAL_BINDING_ORPHAN` | error | Vínculo sin colocación |
| `SPATIAL_BINDING_DUPLICATE` | error | Cantidad duplicada por equipo |
| `SPATIAL_BINDING_TYPE` | error | Rol, dominio o agregación inválidos |
| `SPATIAL_LIMIT_EXCEEDED` | error | Límite de tamaño/entidades |
| `SPATIAL_UNKNOWN_FIELD` | info | Extensión aditiva conservada |
| `SPATIAL_INTEGRITY_MISMATCH` | error | Digest no coincide |
| `SPATIAL_REFERENCE_STALE` | warning | Referencia funcional ya no existe |

### 7.3. Perfiles

- `strict`: rechaza cualquier campo desconocido obligatorio y cualquier `warning` crítico configurado.
- `compatible`: conserva extensiones aditivas y acepta advertencias; se usa para importación de bundles de versión menor.
- `server`: siempre `strict` para persistencia; la UI puede usar `compatible` para mostrar diagnósticos.

## 8. Relación con la API y la persistencia

- La API valida y canonicaliza; la UI valida para experiencia.
- La API es la autoridad de referencias funcionales y de autorización.
- El documento persistido es `spatial/1` canónico; `scene/1` se deriva y no se persiste como autoridad.
- El catálogo `symbols/1` se versiona y se conserva el snapshot usado por cada revisión.
- Los endpoints propuestos se especifican en B39.6; B39.0 no los implementa.
- No se crea un canal de control nuevo: los comandos usan la API existente (B16/B20).
- La adaptación de código reutilizable no modifica los contratos: el código se ajusta a `controlcore.*`, no al contrario.

## 9. Historial

- **1.0 — 2026-12-06 — B39.0:** definición normativa de `controlcore.spatial/1`, `controlcore.scene/1`, `controlcore.symbols/1` y `controlcore.spatial.bundle/1`; convenciones, invariantes, canonicalización, validación, versionado y límites. Documental; sin implementación.
- **1.1 — 2026-12-06 — Reutilización efectiva:** se aclara que los contratos son propios de ControlCore; B39.1 puede adaptar código compatible, pero ningún contrato, esquema o identificador de origen se traslada. Sin cambios de esquema.
- **1.5 — 2026-12-06 — B39.7:** contratos verificados en la validación integral; sin cambios de esquema.
- **1.4 — 2026-12-06 — B39.6:** persistencia PostgreSQL y bundles implementados; la API revalida, canonicaliza y conserva el snapshot del catálogo; sin cambios de esquema.
- **1.3 — 2026-12-06 — B39.2:** canonicalización y SHA-256 implementados; validadores de `spatial/1`, `scene/1` y `symbols/1`; catálogo de 66 entradas; sin cambios de esquema.
- **1.2 — 2026-12-06 — B39.1:** corrección de los umbrales LOD de `scene/1` a la escala en milímetros (`0,00035/0,0008/0,0025 px/mm`), equivalentes a `0,35/0,8/2,5 px/m`; sin cambios estructurales.

---

**ControlCore — makeAutomatic**
**Contratos espaciales — B39.0–B39.7 — v1.5**
