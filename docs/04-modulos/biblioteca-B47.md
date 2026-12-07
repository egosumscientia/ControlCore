# Módulo — Biblioteca de componentes industriales dinámicos (B47)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06

---

## 1. Componentes implementados

| Archivo | Responsabilidad |
|---|---|
| `ui/src/spatial/catalog.ts` | Catálogo industrial ampliado; 66 símbolos conservados + componentes nuevos |
| `ui/src/spatial/physical-bindings.ts` | Registro de magnitudes, validación de unidades y vínculos visuales |
| `ui/src/spatial/animation.ts` | Motor determinista de animación visual y reproducción |
| `ui/src/spatial/composition.ts` | Composición, relaciones cinemáticas explícitas y validación |
| `ui/src/spatial/SpatialWorkspace.tsx` | Biblioteca, inserción, inspector, modos y controles |
| `ui/src/spatial/demo/industrial-projects.ts` | Ocho proyectos demostrativos y referencias analíticas |
| `ui/src/spatial/report-figure.ts` | Figura 2D determinista para documentos y PDF |
| `api/spatial_contract.py` | Dominios y campos aditivos, validación de relaciones y vínculos |
| `api/report_engine.py` | Familia `R-ESP-01` sobre el motor B40 |
| `api/report_export.py` | Figura espacial en PDF; CSV tabular sin figuras |

## 2. Flujo de datos

```
modelo/simulación B6–B12/B43 → telemetría con unidad, calidad y frescura
        │
        ▼
SpatialTelemetryAdapter (B39) → lecturas por spatial_id/magnitud
        │
        ▼
AnimationEngine (B47.3) + Composition relations (B47.4)
        │ parches visuales deterministas
        ▼
Renderizador SVG (B39) → partes móviles, flujo y estados
```

La animación no escribe en la API, en PostgreSQL ni en el núcleo. Los comandos
siguen exclusivamente la vía B16/B15.

## 3. Catálogo

Los 66 símbolos existentes se crean con el mismo código, IDs y puertos. Los
componentes nuevos se agrupan por categoría (`transmission`, `fluid`,
`conveying`, `air`, `lifting`, `pneumatic`, `winding`, `motion`) y declaran:

- geometría específica y dimensiones;
- puertos con dominio y tipo de conexión;
- partes móviles con pivote, eje y primitivas;
- metadatos de compatibilidad sin límites operativos aprobados.

## 4. Vinculación física

`physical-bindings.ts` contiene el registro de magnitudes, unidades y
propiedades. `validateVisualBindings` detecta:

- colocación o parte inexistente;
- magnitud o unidad no admitida;
- propiedad incompatible con la magnitud;
- `binding_id` duplicado;
- frescura inválida;
- límites no finitos o invertidos.

`resolveReading` aplica `direct`/`integrate`, `sign`, `scale`, `offset` y
`clamp`. Sin lectura válida devuelve `null` y estado de calidad; no produce un
valor ficticio.

## 5. Animación

`AnimationEngine`:

- `advance(dtMs)` avanza el tiempo de simulación y los integradores;
- `seek(tMs)` reconstruye de forma determinista;
- `frame(readings)` devuelve parches por colocación;
- reproduce, pausa, cambia velocidad y avanza paso a paso.

La rotación integrada usa velocidad angular y `dt` de simulación. La traslación
integrada usa velocidad lineal. La fase de flujo se calcula con el tiempo de
simulación y la magnitud de caudal/velocidad. Las relaciones `gear`, `belt`,
`pulley`, `lead_screw`, `rack_pinion` y `hoist` derivan el movimiento del
componente acoplado.

## 6. Composición

`buildComposition` resume componentes, conexiones y relaciones.
`validateComposition` valida extremos, dominios, cardinalidad, unidades, ratio,
ciclos y distingue:

- **conexión gráfica:** ruta del documento; estructura visual;
- **relación funcional:** `relations[]` con `source: "explicit_model"`.

`deriveCoupledMotion` devuelve relaciones resueltas para animación. Una ruta sin
relación nunca genera movimiento acoplado.

## 7. Ocho proyectos demostrativos

| ID | Proyecto | Referencia analítica |
|---|---|---|
| P1 | Sistema de bombeo | ángulo = 2π·n/60·t; caudal = k·n |
| P2 | Transportadora industrial | producto x = v·t; rodillo θ = v·t/r |
| P3 | Sistema de ventilación | ventilador θ = 2π·n/60·t; compuerta 0–1 |
| P4 | Sistema de elevación | cable = 2π·r·n/60·t; carga y = −cable |
| P5 | Aire comprimido | rotor θ = 2π·n/60·t; presión simulada directa |
| P6 | Bobinadora industrial | θ = (2v/k)·ln(d/d0) con d = d0 + k·t |
| P7 | Mesa de posicionamiento | x = θ/(2π)·paso |
| P8 | Máquina multieje coordinada | x = f(θ1), y = f(θ2), error de sincronización |

Los proyectos son virtuales, deterministas y no constituyen validación física.

## 8. Persistencia

Se reutilizan las tablas y servicios B39. Las extensiones viajan en el JSONB y
conservan revisions, cabeza, concurrencia optimista, auditoría, importación,
exportación y recuperación. El catálogo se versiona con snapshot en el bundle.

## 9. Informes

`R-ESP-01 / spatial_evidence` usa el sobre canónico B40, hash, validación y
exportación. Incluye plano, inventario, dimensiones, vinculaciones, gráficas de
movimiento, estados, evidencias y trazabilidad. El PDF dibuja la figura con
primitivas seguras; el CSV contiene solo datos tabulares.

## 10. Limitaciones

- La animación es representación; no valida física, seguridad ni normativa.
- Los componentes no declaran límites operativos aprobados.
- Los ocho proyectos son virtuales y no sustituyen pruebas de laboratorio.
- No se modifica el núcleo C++20 ni el runtime SFC.
- No se declara PL/SIL, conformidad ni aptitud industrial.

---

**ControlCore — makeAutomatic**
**Módulo B47 — v1.0 — 2026-12-06**
