# Procedencia del núcleo espacial adaptado — B39.1

Registro interno de trazabilidad. No forma parte de la interfaz de usuario ni del
contrato público. Los nombres de origen se conservan solo aquí para atribución y
verificación; el código funcional, los eventos, las clases CSS y los contratos usan
el espacio de ControlCore.

**Titular:** makeAutomatic. Los módulos de origen son desarrollo propio, sin avisos
de terceros, y su reutilización selectiva fue autorizada el 2026-12-05.

**Origen:** `https://github.com/egosumscientia/SmartEnergy`, rama `feature/SimEnergy`,
commit `0e32d85083b8be4e041b837b871d03871f4cb657`, ruta
`simenergy/interfaces/spatial2d/static/`; copia vendorizada en `main` (commit
`cc435064561c94b1fea4bf83a392b29456ab933e`, ruta
`frontend/vendor/simenergy-spatial/1.0.0/`).

## Correspondencia

| Origen | Adaptado | Tratamiento |
|---|---|---|
| `spatial2d-geometry.js` | `core/geometry.js` | Copia con namespace propio; lógica geométrica conservada |
| `spatial2d-scene.js` | `core/scene-core.js` | Funciones puras reutilizadas y adaptadas a mm/y-arriba |
| `spatial2d-renderer.js` | `core/renderer.js` | Copia adaptada: vocabulario, capas, LOD mm, índice espacial, anotaciones, área de impacto |
| `spatial2d-component.js` | `core/component.js` | Copia adaptada: namespace, eventos, vocabulario, LOD |
| `spatial2d-symbols.v1.js` | `core/symbols.js` | Motor conservado; catálogo reemplazado por 57 símbolos industriales de demostración |
| `spatial2d.css` | `core/styles.css` | Prefijos y tokens adaptados; accesibilidad conservada |

El validador y el constructor de escena del origen no se reutilizaron porque su
esquema de documento es incompatible con `controlcore.spatial/1`. Se implementó
`ui/src/spatial/scene-builder.ts` sobre las funciones puras reutilizadas.

Las comprobaciones de integridad de los seis archivos de origen están registradas
en `DEC-B39-001` §5. Las sumas de los archivos adaptados se actualizan al cierre de
B39.1 en `SHA256SUMS`.

## Extensión B47.3

`core/renderer.js` se amplía de forma aditiva para representar partes móviles y
flujo: grupo de movimiento, partes declaradas por el símbolo, transformaciones
visuales por parche y rutas animadas individuales. No se altera la geometría, el
contrato de escena ni el dominio; la animación sigue siendo presentación pura.

## Adaptaciones posteriores autorizadas (programa CC-UX)

Las modificaciones siguientes son exclusivamente de presentación, se realizaron
sobre copias adaptadas ya registradas en la tabla «Correspondencia» y no tocan
geometría de dominio, contrato de escena, física ni animación determinista:

- **CC-UX-03** (`4a95553`): refinamiento gráfico del renderizado SVG, símbolos,
  etiquetas, magnitudes, estilos y ayuda de lectura (`core/renderer.js`,
  `core/component.js`, `core/styles.css`).
- **CC-UX-03B** (`a0e818c`): soporte de proyección isométrica ilustrativa 2.5D y
  paneles comparativos sincronizados (`core/renderer.js`, `core/component.js`).
- **CC-UX-04** (`8f99cde`): reserva de colisión de etiquetas según la rotación
  real del equipo en `_layoutLabels` (`core/renderer.js`).
- **CC-UX-FINAL**: helpers de encuadre y seguimiento (`getFitViewport`,
  `getItemsBounds`, `getItemsViewport`, `getItemsClientBounds` y `_fitTarget` en
  `core/component.js`) para la cámara y el modo grabación. `core/renderer.js`
  no cambia en este bloque.
- **CC-UX-C02**: criterios de legibilidad por densidad/escala y reserva de
  colisión precisa para etiquetas, anotaciones y rótulos de área/nivel en
  `_layoutLabels` (`core/renderer.js`). No modifica geometrías ni topología.

`SHA256SUMS` registra las sumas vigentes únicamente de los archivos adaptados;
los módulos no modificados conservan las sumas originales de B39.1. El titular,
el origen y las comprobaciones de integridad de partida se conservan sin
cambios en este documento.
