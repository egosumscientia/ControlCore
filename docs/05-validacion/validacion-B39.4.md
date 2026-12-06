# Validación B39.4 — Equipamiento y conectividad

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B39.4
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fase:** Fase VII — Estación espacial 2D
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B39.4 implementa la validación de puertos y rutas de los dominios eléctrico, mecánico, de comunicación y de contención, la comprobación de referencias contra la topología funcional existente y el informe de cobertura. Sin cambios en API, PostgreSQL, núcleo C++20 ni repositorios de origen. Sin actividades físicas.

## 2. Implementación

| Artefacto | Ruta | Función |
|---|---|---|
| Conectividad | `ui/src/spatial/connectivity.ts` | Dominio/tipo, puertos, cardinalidad, extremos, buses, ciclos mecánicos, informe y puerto funcional |
| Validación | `ui/src/spatial/validation.ts` | Integra la conectividad en la validación estructural |
| Editor | `ui/src/spatial/editor.ts` | `rebind` explícito con validación de dominio/tipo |
| Estación | `ui/src/spatial/SpatialWorkspace.tsx` | Panel de conectividad y verificación de topología |
| Pruebas | `__tests__/connectivity.test.ts` | 4 pruebas nuevas |

`FunctionalTopologyPort` es de solo lectura: lista equipos y conexiones y valida vínculos. La estación no escribe topología ni crea redes. Una referencia funcional ausente produce diagnóstico; no se repara automáticamente.

## 3. Reglas verificadas

- Dominio y `connection_type` pertenecen al conjunto normativo y coinciden con el puerto del extremo.
- `max_connections` por puerto no se excede; la cardinalidad cuenta usos de todos los extremos.
- Extremos `port` exigen colocación y puerto existentes; `anchor` exige marco y punto finitos.
- `bus_ref` solo se admite en comunicación; sin `bus_ref` la comunicación es punto a punto.
- Un acoplamiento mecánico no forma ciclos.
- `rebind` exige puerto compatible y emite `route:rebind`; no altera `functional_connection_ref` ni bindings.
- Mover, rotar o redimensionar no cambia la topología ni el informe de conectividad.

## 4. Pruebas ejecutadas

- `npm test`: **49 pruebas superadas, 0 fallos** (4 nuevas de B39.4; 45 previas).
- Documento de demostración: tres dominios presentes, cero diagnósticos.
- Casos inválidos: dominio/tipo incompatible, puerto ausente, overflow, bus mal ubicado y ciclo mecánico.
- Referencias funcionales: válidas, huérfanas y conexión obsoleta, en modo estricto y compatible.
- Invariante geométrica: mover/rotar conserva bindings, referencias de conexión e informe.
- `npx tsc -b` y `npx vite build`: superados.

## 5. Límites

- La validación es estructural y de dominio; **no** certifica corrección eléctrica, coordinación de protecciones, rigidez mecánica ni seguridad.
- El puerto funcional se prueba con una implementación de prueba; su adaptador API se integra en B39.5/B39.6.
- La contención se modela, pero no se exige en todas las escenas.

## 6. Conclusión

B39.4 **satisface sus criterios técnicos**: puertos y rutas de los tres dominios, integridad referencial, rebind validado y ausencia de topología implícita verificados. Queda **pendiente de aceptación formal**.

## 7. Historial

- **1.0 — 2026-12-06 — B39.4:** conectividad estructural, puerto funcional de solo lectura y rebind auditables; 4 pruebas nuevas (49 en total).

---

**ControlCore — makeAutomatic**
**Validación B39.4 — v1.0**
