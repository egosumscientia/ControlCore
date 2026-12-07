# Estrategia de validación — Fase X (B47)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Completada técnicamente — pendiente de aceptación formal
**Fecha:** 2026-12-06

---

## 1. Principio

La validación de B47 comprueba que la representación dinámica reutiliza B39/B40,
que los contratos son aditivos y que la animación no altera física ni control.
No se declara validación física, PL/SIL ni aptitud industrial.

## 2. Pruebas por etapa

| Etapa | Pruebas |
|---|---|
| B47.0 | Revisión documental, trazabilidad y actualización del plan maestro |
| B47.1 | Catálogo: 66 símbolos intactos; ≥ 28 nuevos; puertos y partes móviles válidos; build |
| B47.2 | Registro de magnitudes; unidades; identidad; frescura; ausencia de valores ficticios |
| B47.3 | Determinismo; directo/integrado; rotación/traslación/flujo/bobina; pausa/velocidad/seek; no interferencia |
| B47.4 | Composición; relaciones explícitas; compatibilidad; cardinalidad; ciclos; gráfico ≠ funcional |
| B47.5 | Componente de biblioteca, inserción, inspector, modos, indicadores y controles |
| B47.6 | Ocho proyectos contra referencias analíticas; persistencia en memoria y PostgreSQL aislado; aislamiento y recuperación; p95/p99 y memoria |
| B47.7 | Informe espacial: plano, inventario, dimensiones, vinculaciones, gráficas, estados, trazabilidad; CSV/PDF; 25 tipos preservados |

## 3. Referencias analíticas

Las referencias se calculan en el propio banco de pruebas con fórmulas
independientes de la representación:

- cinemática angular: θ(t) = θ₀ + 2π·n/60·t;
- traslación de banda: x(t) = x₀ + v·t;
- elevación: L(t) = 2π·r·n/60·t;
- husillo: x(t) = θ(t)/(2π)·paso;
- bobinado con diámetro lineal: θ(t) = (2v/k)·ln((d₀+k·t)/d₀);
- coordinación multieje: relaciones de ratio y signo declaradas.

La tolerancia es 1×10⁻⁶ en valores adimensionales y 1×10⁻³ mm/° en geometría.
Una diferencia mayor se registra como desviación.

## 4. Persistencia y aislamiento

- Store en memoria para pruebas rápidas de contrato y digest.
- PostgreSQL 18.7 real, instancia temporal aislada, para creación, guardado,
  revisión, recuperación, importación/exportación y aislamiento entre proyectos.
- No se reutiliza una base de datos de desarrollo ni se publican datos.

## 5. Rendimiento

Se miden con escenas S1 y con los ocho proyectos:

- render inicial y parche;
- cálculo de animación p95/p99 por frame;
- frecuencia gráfica efectiva;
- memoria del documento y del historial;
- telemetría concurrente con descarte por secuencia;
- guardado y listado de revisiones.

Se conservan los presupuestos de `arquitectura-espacial-2d-B39.md` §17 y el
ciclo de control de 1 ms. El núcleo y el runtime SFC no se modifican; la
preservación del ciclo se verifica por ausencia de cambios y por la prueba
focalizada existente del runtime L2.

## 6. Seguridad y límites

- Símbolos declarativos con lista blanca; sin `script`, `foreignObject`,
  manejadores ni `href` externos.
- Validación de servidor para autoridad; cliente para experiencia.
- La animación no ejecuta comandos ni escribe en la API.
- Los informes no incluyen contenido ejecutable.
- No se declaran PL/SIL, conformidad ni aptitud industrial.

## 7. Evidencia

- Pruebas Vitest del catálogo, vinculación, animación, composición y proyectos.
- Pruebas pytest del contrato, persistencia y familia de informes.
- Build de producción de la UI.
- Medición de presupuestos en JSON y registro de desviaciones.
- Matriz `matriz-cumplimiento-B47.md`.

---

**ControlCore — makeAutomatic**
**Estrategia de validación B47 — v1.0 — 2026-12-06**
