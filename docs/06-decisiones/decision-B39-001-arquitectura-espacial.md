# DEC-B39-001 — Arquitectura de la estación espacial 2D

**Fecha:** 2026-12-06 · **Bloque:** B39.0 · **Estado:** **Completada técnicamente — pendiente de aceptación formal** · **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

## 1. Contexto

ControlCore dispone de núcleo determinista, simulación multifamilia, control, protecciones, configuración, diagnóstico, comunicaciones, API y UI React/TypeScript (B6–B38). No dispone de representación espacial 2D, catálogo de símbolos, editor gráfico ni persistencia de planos. El responsable del proyecto solicitó formalizar una estación espacial 2D interactiva para aplicaciones académicas e industriales, aprovechando ingeniería gráfica previa como fuente conceptual y manteniendo autonomía tecnológica completa.

B39.0 es exclusivamente documental y arquitectónico. No implementa código, no incorpora activos de referencia y no autoriza B39.1 ni actividades físicas.

## 2. Decisiones

1. **Estación como representación, no como fuente de verdad.** La geometría, la topología funcional, la simulación y el control se mantienen separados. La edición geométrica no altera implícitamente la topología ni el comportamiento físico.
2. **Cuatro contratos versionados.** `controlcore.spatial/1` (autoría), `controlcore.scene/1` (escena resuelta), `controlcore.symbols/1` (catálogo) y `controlcore.spatial.bundle/1` (contenedor). Versión mayor en el literal; versiones mayores desconocidas se rechazan.
3. **Unidades y coordenadas.** Milímetros enteros, `x` a la derecha, `y` hacia arriba y rotación antihoraria en el modelo. La inversión de `y` se aplica una sola vez en el adaptador del renderizador SVG.
4. **Componente aislado.** `ControlCoreSpatial2D` en React/TypeScript recibe escena, símbolos, modo y fuentes de datos; no llama a la API, no conoce tokens y no accede a PostgreSQL ni al núcleo. Emite intenciones de comando y cambios de escena al host.
5. **Renderizador SVG/DOM primario tras una interfaz sustituible.** Sin dependencia gráfica externa inicial. Canvas/WebGL solo se considerará si los presupuestos de rendimiento no se cumplen y con autorización.
6. **Catálogo industrial.** Siete familias y 16 variantes de motor, más accionamientos, fuentes, sensores, controladores, cargas, protecciones y conectividad; mínimo 66 entradas. El catálogo es presentación y conectividad, no límites eléctricos aprobados.
7. **Conectividad declarativa.** Rutas eléctricas, mecánicas, de comunicación y de contención con puertos tipados. Las rutas no crean redes ni topología; la pertenencia funcional se referencia, no se duplica.
8. **Dinámica sin valores en la escena.** La escena contiene solo definiciones de vínculo. La telemetría, las alarmas y las protecciones se consumen de la API existente; la frescura se conserva y la ausencia no se convierte en cero.
9. **Una sola vía de mando.** Los comandos desde la estación pasan por la API, la autorización, el arbitraje y las protecciones de B16/B15. Los modos `view`, `operate`, `edit` y `simulate` separan explícitamente la edición de la operación.
10. **Persistencia propiedad de la API.** PostgreSQL con revisiones inmutables, cabeza de concurrencia optimista, operaciones append-only, canonicalización JSON y SHA-256. Importación atómica; exportación determinista.
11. **Escenarios y plataformas reutilizados.** Los escenarios B12/B21, el multieje B37 y las arquitecturas virtuales A/B/C de B19/B33–B38 se referencian; no se duplica su lógica.
12. **Autonomía y limpieza.** No se incorporan nombres, identificadores, espacios de nombres, contratos, documentación, código, estilos ni activos de la referencia. La reutilización es conceptual y la implementación es propia.
13. **Alcance documental.** B39.0 no modifica código funcional, no mide rendimiento, no valida físicamente y no declara seguridad, PL/SIL ni aptitud industrial.

## 3. Alternativas consideradas

| Alternativa | Evaluación |
|---|---|
| Visualizador estático de planos | Insuficiente: no permite generar, editar ni vincular la estación con simulación y control |
| Copiar y adaptar el código de referencia | Rechazada: introduce dependencias, nombres y contratos ajenos; incumple la autonomía exigida |
| Renderizador 3D o motor gráfico externo | Rechazada para B39: mayor complejidad, dependencias y coste; el alcance es 2D industrial |
| Estación como SCADA/CAD completo | Rechazada: duplica funciones fuera de alcance y debilita la separación con el núcleo |
| Componente aislado + contratos propios + SVG/DOM + API existente | **Seleccionada:** mínima complejidad, trazabilidad, autonomía y reutilización del control existente |

## 4. Consecuencias

- B39.0 queda completado técnicamente y **pendiente de aceptación formal**. Cumple los criterios documentales de §19.0 de la arquitectura: contratos, separación de capas, reutilización autónoma, componente, catálogo, conectividad, dinámica, escenarios, persistencia, matriz de requisitos, presupuestos y ausencia de código funcional. La única condición pendiente es la aceptación formal.
- B39.1–B39.7 quedan definidos y **no autorizados**. B39.1 requiere autorización expresa.
- No se modifica la línea base de requisitos B2; los 26 requisitos derivados se registran en la arquitectura y requieren incorporación formal si se aprueban.
- No se reabren B1–B38 ni se alteran sus aceptaciones. B22 v0.3, B23/B26 suspendidos y los alcances físicos de B24/B25/B27 conservan su estado.
- Persisten riesgos de rendimiento, duplicación de topología, telemetría obsoleta, bundles maliciosos y falsa sensación de seguridad; se documentan con mitigaciones.
- La estación no sustituye la validación física ni las evaluaciones de seguridad.
- Las decisiones abiertas no bloqueantes se resolverán en B39.1–B39.6.

## 5. Evidencia de B39.0

- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md` v1.0.
- `docs/02-arquitectura/contratos-espaciales-B39.md` v1.0.
- `docs/07-roadmap/plan-maestro.md` v0.31.
- `docs/02-arquitectura/arquitectura-software.md` v1.1.
- Inspección del árbol: ausencia de módulo espacial previo; UI React/TypeScript y API existentes reutilizables.
- Estudio de referencia E-39-01: viabilidad de SVG/DOM, separación documento/escena/símbolos y revisiones inmutables; sin snapping, marquesina, multiselección ni deshacer/rehacer, que se especifican como desarrollo nuevo.

## 6. Referencias

- `docs/07-roadmap/plan-maestro.md` §4.7 y §7.
- `docs/02-arquitectura/arquitectura-espacial-2d-B39.md`.
- `docs/02-arquitectura/contratos-espaciales-B39.md`.
- `docs/04-modulos/modelos-motores-B7.md`.
- `docs/04-modulos/seleccion-componentes-B22.md`.
- `docs/04-modulos/aplicacion-B20.md`.
- `docs/05-validacion/validacion-integral-B21.md`.
- `docs/03-seguridad-industrial/requisitos-seguridad.md`.
