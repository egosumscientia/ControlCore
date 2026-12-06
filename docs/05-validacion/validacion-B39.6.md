# Validación B39.6 — Persistencia e interoperabilidad

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B39.6
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fase:** Fase VII — Estación espacial 2D
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B39.6 implementa la persistencia espacial propiedad de la API, revisiones inmutables con concurrencia optimista y auditoría, y la importación/exportación atómica de `controlcore.spatial.bundle/1`. Sin cambios en el núcleo C++20 ni actividades físicas.

## 2. Persistencia PostgreSQL

| Tabla | Contenido |
|---|---|
| `spatial_document` | Documento y título |
| `spatial_revision` | `(spatial_id, revision)` único, digest SHA-256, payload y catálogo JSONB, actor y operación |
| `spatial_head` | Cabeza de concurrencia optimista |
| `spatial_audit` | Operación, resultado, actor, digest y detalle |

El esquema se inicializa al arrancar la API. `save` bloquea la cabeza con `FOR UPDATE`, rechaza una revisión esperada distinta con **409** e inserta la nueva revisión en la misma transacción. Una importación crea siempre una revisión nueva; nunca sobrescribe. El catálogo usado se conserva como snapshot por revisión.

## 3. API

| Método y ruta | Rol | Función |
|---|---|---|
| `GET /api/v1/spatial` | Operador | Lista documentos y cabeza |
| `GET /api/v1/spatial/{id}` | Operador | Documento y catálogo de la cabeza |
| `POST /api/v1/spatial` | Técnico | Crea revisión 1 |
| `PUT /api/v1/spatial/{id}` | Técnico | Guarda con `expected_revision`; 409 en conflicto |
| `GET /api/v1/spatial/{id}/revisions` | Operador | Historial paginado |
| `GET /api/v1/spatial/{id}/revisions/{n}` | Operador | Revisión inmutable |
| `POST /api/v1/spatial/import` | Técnico | Importa bundle atómico |
| `GET /api/v1/spatial/{id}/export` | Operador | Exporta bundle y SHA-256 |
| `GET /api/v1/spatial/{id}/audit` | Técnico | Auditoría de operaciones |

La UI incorpora guardar, cargar y exportar a través de `ui/src/api.ts`; el servidor vuelve a validar y canonicalizar.

## 4. Bundles

`export_bundle` genera `manifest.json`, `spatial/scene.json`, `symbols/catalog.json` y `SHA256SUMS` con fechas fijas; el mismo contenido produce el mismo SHA-256. La importación verifica contrato, rutas, ausencia de enlaces simbólicos, tamaño, checksums, digest, integridad y validez estructural antes de crear una revisión. Cualquier error rechaza el bundle completo.

## 5. Pruebas ejecutadas

- `pytest api/tests`: **22 pruebas superadas, 2 omitidas** (PostgreSQL no configurado en la ejecución por defecto).
- `test_spatial_api.py` (4): roles, creación, guardado, 409, historial, auditoría, rechazo de puerto inexistente, bundle manipulado, exportación determinista, importación atómica, path traversal y canonicalización.
- `test_spatial_postgres.py` (1, ejecutada con `CONTROLCORE_PG_URI=postgresql:///postgres`): esquema real, revisiones 1/2, conflicto 409, exportación y auditoría.
- `npm test`: 57 pruebas, 0 fallos; `tsc` y `vite build` superados.

## 6. Límites

- Sin cifrado ni firma digital en `/1`; la integridad es SHA-256.
- La importación valida estructura y referencias declaradas; no certifica corrección eléctrica, mecánica ni de seguridad.
- La UI usa el documento de demostración; la carga desde API sustituye la escena y reinicia el historial local.

## 7. Conclusión

B39.6 **satisface sus criterios técnicos**: esquema PostgreSQL, revisiones inmutables, concurrencia optimista, auditoría, importación atómica, exportación determinista y autorización verificados. Queda **pendiente de aceptación formal**.

## 8. Historial

- **1.0 — 2026-12-06 — B39.6:** persistencia PostgreSQL, API espacial, bundles e interoperabilidad; 5 pruebas nuevas.

---

**ControlCore — makeAutomatic**
**Validación B39.6 — v1.0**
