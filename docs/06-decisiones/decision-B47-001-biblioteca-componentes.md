# DEC-B47-001 — Biblioteca de componentes industriales dinámicos (Fase X)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Decisión:** Apertura de la Fase X — B47.0 a B47.7
**Fecha:** 2026-12-06
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic
**Línea base:** `afae868d097056a2734cd01cd5b1e4f6273e949e`
**Plan maestro:** v0.54

---

## 1. Contexto

La estación espacial 2D de B39 representa colocaciones, rutas, capas y vínculos
funcionales. B40 produce informes operativos y de ingeniería. B41–B46 aportan
proyectos, dimensionamiento, aplicaciones, sintonización, secuencias SFC y puesta
en marcha virtual. B47 convierte la estación 2D en un entorno de representación
dinámica de máquinas industriales: componentes reconocibles, vinculación física,
animación, composición, interfaz, persistencia, proyectos demostrativos e
informes con evidencia gráfica.

## 2. Decisión

Se abre la Fase X con las etapas B47.0–B47.7, ejecutadas secuencialmente y con
un commit independiente por etapa. La Fase X:

1. Reutiliza el catálogo, el renderizador SVG, el editor espacial, la telemetría,
   los modelos B43, el runtime SFC L2 y el motor de informes B40 sin duplicarlos.
2. Amplía el catálogo con componentes industriales de transmisión, fluidos,
   transporte, ventilación, elevación, neumática, bobinado y movimiento multieje.
3. Extiende los contratos `controlcore.spatial/1` y `controlcore.symbols/1` de
   forma **aditiva y compatible**: los 66 símbolos y documentos existentes
   conservan su forma, sus digests y sus validaciones.
4. Mantiene separados geometría, física, simulación, control y presentación. La
   animación es exclusivamente visual; no modifica resultados físicos ni el
   ciclo de control de 1 ms.
5. Persiste mediante PostgreSQL y los mecanismos B39/B17 existentes.
6. Genera evidencia gráfica en el motor B40 preservando sus 25 tipos existentes.

## 3. Alcance y límites

**Incluido:** B47.0 documentación y contratos; B47.1 catálogo industrial;
B47.2 vinculación física; B47.3 animación; B47.4 composición; B47.5 interfaz;
B47.6 persistencia y ocho proyectos demostrativos; B47.7 ampliación documental
B40.

**Excluido:** hardware, compras, energización, validación física, declaraciones
PL/SIL, conformidad normativa, aptitud industrial, CAD de sólidos, cálculo de
redes eléctricas, SCADA y modificación del núcleo C++20 o del runtime SFC.

## 4. Alternativas consideradas

| Alternativa | Descripción | Ventajas | Riesgos | Resultado |
|---|---|---|---|---|
| A | Nuevo catálogo y nuevo renderizador independientes | Aislamiento aparente | Duplica B39, rompe presupuestos y trazabilidad | Rechazada |
| B | Extensión aditiva de B39/B40 con contratos versionados | Reutilización efectiva, compatibilidad, menor riesgo | Requiere disciplina de validación y migración aditiva | **Seleccionada** |
| C | Animación mediante vídeo o assets externos | Aspecto visual inmediato | Dependencia externa, no determinista, no editable, no auditable | Rechazada |

## 5. Consecuencias

- Los símbolos existentes no se renombran ni se alteran; los nuevos usan IDs
  propios `cc.<familia>.<componente>`.
- Los documentos sin `relations` ni `bindings.visual` conservan su digest.
- Los nuevos dominios hidráulico y neumático son aditivos; una herramienta que
  no los conozca los conserva sin interpretarlos.
- La animación consume magnitudes ya calculadas; no contiene ecuaciones físicas.
- Los ocho proyectos demostrativos son virtuales, reproducibles y no constituyen
  validación industrial.

## 6. Criterios de aceptación de la decisión

- [x] Auditoría focalizada del catálogo, renderizador, editor, telemetría, B43,
      runtime SFC y motor B40.
- [x] Contratos aditivos documentados con invariantes, versionado y validación.
- [x] Matriz de requisitos, presupuestos cuantitativos y criterios por etapa.
- [x] Plan maestro v0.54 con Fase X y preservación de aceptaciones anteriores.
- [x] Aceptación formal del responsable del proyecto — DEC-B47-002 (alcance técnico de software y laboratorio virtual).

## 7. Trazabilidad

- `docs/02-arquitectura/arquitectura-biblioteca-B47.md`
- `docs/02-arquitectura/contratos-biblioteca-B47.md`
- `docs/04-modulos/biblioteca-B47.md`
- `docs/05-validacion/estrategia-validacion-B47.md`
- `docs/05-validacion/matriz-cumplimiento-B47.md`
- `docs/07-roadmap/plan-maestro.md` v0.54

---

**ControlCore — makeAutomatic**
**DEC-B47-001 — v1.0 — 2026-12-06**
