# Validación B39.2 — Modelo espacial y catálogo

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B39.2
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fase:** Fase VII — Estación espacial 2D
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B39.2 completa los validadores de `controlcore.spatial/1`, `controlcore.scene/1` y `controlcore.symbols/1`, la canonicalización con SHA-256, la generación determinista desde plantilla/catálogo y el catálogo industrial de 66 entradas. Sin cambios en API, PostgreSQL, núcleo C++20 ni repositorios de origen. Sin actividades físicas.

## 2. Implementación

| Artefacto | Ruta | Función |
|---|---|---|
| Canonicalización y digest | `ui/src/spatial/contracts.ts`, `digest.ts` | Claves/IDs ordenados, mm enteros, ángulos a 0,001°, SHA-256, sellado y verificación |
| Validadores | `ui/src/spatial/validation.ts` | Marcos, colocaciones, rutas, capas, grupos, anotaciones y vínculos |
| Catálogo | `ui/src/spatial/catalog.ts` | 66 entradas, 7 familias, 16 variantes, puertos tipados y reserva |
| Generación | `ui/src/spatial/generation.ts` | Plantillas site/building/level/electrical_room/bench, rejilla determinista, no colocados explícitos |
| Pruebas | `ui/src/spatial/__tests__/validation.test.ts`, `generation.test.ts` | 17 pruebas nuevas |

La validación de escena comprueba IDs únicos, marcos referenciados, cajas finitas, LOD entero 0–3 y ausencia de bindings. La validación de catálogo comprueba contrato, unicidad, primitivas permitidas, puertos y cardinalidad.

## 3. Cobertura del catálogo

| Categoría | Entradas |
|---|---:|
| Motores (7 familias, 16 variantes) | 16 |
| Accionamientos y variadores | 7 |
| Fuentes y potencia | 7 |
| Sensores | 10 |
| Controladores | 5 |
| Cargas | 8 |
| Protecciones | 8 |
| Conectividad | 5 |
| **Total** | **66** |

Cada entrada declara `catalog_id`, símbolo, rol funcional, puertos con dominio, tipos, dirección, posición y `max_connections`, y metadatos de compatibilidad que **no** son límites eléctricos aprobados. El símbolo de reserva `cc.fallback` existe y se diagnostica.

## 4. Pruebas ejecutadas

- `npm test`: **28 pruebas superadas, 0 fallos** (17 nuevas de B39.2; 11 de B39.1).
- Canonicalización: digest estable, round-trip sin pérdida, orden de IDs, normalización de ángulo/longitud y detección de manipulación.
- Validación: documento válido; IDs duplicados; marcos ausentes, cíclicos y con profundidad > 8; capas obligatorias, orden duplicado y opacidad; símbolo inexistente; huella inválida; dominio/puerto/cardinalidad; ciclos mecánicos; rutas degeneradas; vínculos huérfanos y cantidades duplicadas.
- Catálogo: 66 entradas, 7 familias, 16 variantes, catálogo inválido rechazado.
- Generación: mismo insumo → mismo digest; equipos sin catálogo no colocados; conexiones sin extremos omitidas; `no_space` explícito; escena resultante válida.
- `npx tsc -b` y `npx vite build`: superados.

## 5. Límites

- La generación usa una rejilla determinista; no optimiza pasillos, rutas ni obstáculos.
- La validación es estructural y de dominio; no certifica corrección eléctrica, mecánica ni de seguridad.
- La cobertura de puertos se prueba con rutas de los tres dominios; la validación funcional de topología corresponde a B39.4.

## 6. Conclusión

B39.2 **satisface sus criterios técnicos**: validadores, round-trip, digest, 66 entradas y generación determinista verificados. Queda **pendiente de aceptación formal**. B39.3 no se inicia sin completar el punto de control.

## 7. Historial

- **1.0 — 2026-12-06 — B39.2:** modelo espacial, canonicalización, catálogo de 66 entradas y generación determinista; 17 pruebas nuevas.

---

**ControlCore — makeAutomatic**
**Validación B39.2 — v1.0**
