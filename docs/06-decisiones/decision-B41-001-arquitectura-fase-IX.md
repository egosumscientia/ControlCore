# DEC-B41-001 — Arquitectura integral de la Fase IX

**Fecha:** 2026-12-06 · **Bloque:** B41.0 · **Estado:** **B41.0 aceptado formalmente el 2026-12-06 por autorización del responsable; corrección documental de procedencia SimEnergy; Fase IX abierta; B41.1–B46.4 autorizados y en ejecución** · **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

## 1. Contexto

ControlCore dispone de núcleo determinista, simulación multifamilia, control, protecciones, estados y comandos, configuración, diagnóstico, comunicaciones, API, UI React/TypeScript, catálogo B22, estación espacial B39 y reportes B40. No dispone de gestión de proyectos de ingeniería, dimensionamiento electromecánico, aplicaciones industriales parametrizables, sintonización automática, secuencias SFC/GRAFCET ni puesta en marcha virtual con protocolos de aceptación.

El responsable del proyecto solicitó formalizar la Fase IX como ingeniería integral de máquinas y accionamientos, con seis bloques B41–B46, preservando las aceptaciones anteriores y los estados pendientes de B39/B40. B41.0 es exclusivamente documental y arquitectónico.

La reutilización efectiva de patrimonio propio de makeAutomatic es la estrategia preferente. Se evaluaron cuatro implementaciones propias en modo de solo lectura; el detalle de procedencia, commits, rutas y checksums se conserva en la matriz interna y en §5.

## 2. Decisiones

1. **Fase IX con seis bloques y arquitectura común.** B41 proyectos, B42 dimensionamiento, B43 aplicaciones, B44 sintonización, B45 secuencias y B46 puesta en marcha virtual. B41.0 fija responsabilidades, fronteras, dependencias, contratos, identidades, unidades, persistencia, permisos, revisiones y flujos.
2. **Separación estricta de planos.** Diseño, simulación, ejecución, supervisión y protección permanecen separados. El diseño no manda; la simulación no sustituye la planta; la ejecución no anula protecciones; la supervisión no corrige; la protección no depende del diseño ni de la secuencia.
3. **Seis contratos propios versionados.** `controlcore.project/1`, `controlcore.sizing/1`, `controlcore.application/1`, `controlcore.tuning/1`, `controlcore.sequence/1` y `controlcore.commissioning/1`. Una versión mayor desconocida se rechaza. Ningún contrato de origen se conserva.
4. **Revisiones inmutables y trazabilidad.** Todo artefacto tiene identidad, revisión, hash, estado y aprobación. La concurrencia es optimista; una revisión aprobada no se sobrescribe. La trazabilidad cubre requisito, artefacto, evidencia y ejecución.
5. **Datos clasificados por origen.** Se distingue `calculado`, `simulado`, `estimado`, `medido`, `declarado` y `seleccionado`. No se promociona un resultado virtual a medición ni una simulación a validación física.
6. **Unidades, validez e incertidumbre explícitas.** Todo valor numérico lleva unidad, clase, dominio y, cuando exista, incertidumbre. Sin unidad no se publica un número. Fuera de dominio no se usa para selección.
7. **B41 no controla.** La gestión de proyectos publica artefactos; no ejecuta comandos ni modifica configuraciones del controlador. La aplicación de configuración y secuencia sigue las vías B17/B45.
8. **B42 calcula y propone, no certifica.** El dimensionamiento usa fórmulas versionadas y el catálogo B22. La selección es una propuesta con márgenes; no es compra, certificación ni validación física.
9. **B43 parametriza, no duplica.** Las aplicaciones describen leyes de carga y envolventes sobre B7/B9/B22; no recrean modelos físicos ni geometría/topología B39.
10. **B44 identifica y propone, no aplica.** La sintonización se ejecuta en modos offline, banco virtual o puesta en marcha autorizada. Las ganancias se aplican solo por B17, con autorización, verificación y reversión. Producción no está autorizada.
11. **B45 ejecuta por la vía única.** Las acciones son simbólicas y se resuelven por B16; B15 conserva prioridad absoluta. No hay código arbitrario, acceso directo a hardware ni anulación de enclavamientos. La semántica es determinista y el artefacto compilado tiene hash.
12. **B46 valida en virtual, no en físico.** Los protocolos, casos, tolerancias y evidencias se ejecutan en simulación o banco virtual autorizado. Un caso sin evidencia no es `pass`. La validación física requiere autorización separada.
13. **PostgreSQL propiedad de la API.** Migraciones aditivas, revisiones, auditoría y evidencias; el núcleo no accede a la base. No se duplican tablas de B17/B18/B39/B40.
14. **Permisos por capacidades.** Se reutilizan los roles existentes; B41.0 no modifica el modelo de roles. La API autoriza y audita; la UI solo oculta. La separación autor/aprobador queda sujeta a aprobación.
15. **Reutilización efectiva y autonomía.** Se copian y adaptan selectivamente patrones propios de proyecto/revisión, escenarios, comparación, PLC virtual, evidencia, catálogo de cálculos y modelos. Se renombran, desacoplan y prueban. No se crean dependencias entre productos.
16. **Sin LLM ni servicios remotos en algoritmos.** Cálculos, identificación, ajuste, compilación y ejecución son deterministas, reproducibles y auditables.
17. **Alcance documental.** B41.0 no incorpora código, no instala dependencias, no modifica bases de datos, no realiza actividades físicas y no declara PL/SIL, conformidad normativa ni aptitud industrial.

## 3. Alternativas consideradas

| Alternativa | Evaluación |
|---|---|
| Suite monolítica de ingeniería dentro del núcleo C++20 | Rechazada: acopla diseño, persistencia, UI y control; rompe la separación y el determinismo |
| Herramienta externa de PLM/CAE como dependencia | Rechazada: dependencia, licencia, nube y pérdida de autonomía; no trazable en el repositorio |
| Cálculos y secuencias generados por LLM | Rechazada: no determinista, no auditable y contraria al mandato |
| Copiar módulos de otros productos sin adaptación | Rechazada: conserva dominio, contratos, tablas y vocabulario ajenos |
| Integrar los repositorios de origen como submódulos o dependencias | Rechazada: crea acoplamiento, versiones y riesgo de contaminación |
| Un único contrato monolítico para toda la fase | Rechazada: mezcla responsabilidades y dificulta versionado y validación |
| Arquitectura de seis bloques con contratos propios, separación de planos y reutilización adaptada | **Seleccionada:** preserva determinismo, autonomía, trazabilidad y separación con el control |

## 4. Consecuencias

- **B41.0 queda aceptado formalmente el 2026-12-06 por autorización expresa del responsable del proyecto.** Cumple los criterios documentales: arquitectura, contratos, especificaciones, requisitos, reutilización, validación, decisión, plan maestro y actualización de arquitecturas.
- **La Fase IX queda abierta.** B41.1–B46.4 no se autorizan hasta aceptación formal y autorización expresa.
- No se reabren B1–B40 ni se alteran sus aceptaciones. B39.1–B39.7 y B40.0–B40.6 conservan su estado de completados técnicamente, pendientes de aceptación formal.
- No se modifica la línea base de requisitos B2; los 72 requisitos derivados se registran en la especificación y requieren incorporación formal si se aprueban.
- Se conservan decisiones abiertas no bloqueantes: asignación de capacidades, ubicación del runtime de secuencia, perfil SFC/GRAFCET, fuente de catálogo, fórmulas AC/térmicas, márgenes de estabilidad, alcance físico, retención de evidencias, bundle de proyecto y tratamiento de multieje/bobinado.
- Persisten riesgos de modelo no válido en la máquina real, datos de catálogo incompletos, selección presentada como definitiva, sintonización inestable, secuencia con bloqueo o elusión, falsa aceptación, inyección de fallas en producción, duplicación de identidad y contaminación entre productos; se documentan con mitigaciones.
- La Fase IX no sustituye la validación física ni las evaluaciones de seguridad. No se declara PL/SIL ni aptitud industrial.

## 5. Procedencia y alcance de reutilización

Registro interno de trazabilidad. Los nombres, rutas y checksums de esta sección **no se trasladan** a código, contratos, UI ni documentación de producto; se conservan solo para atribución y verificación.

**Titularidad:** desarrollo propio de makeAutomatic, sin avisos de terceros en los módulos verificados.

**Orígenes verificados el 2026-12-06, solo lectura:**

| Origen | Rama | Commit | Uso |
|---|---|---|---|
| FactoryTwin | `main` | `8dfcb961c22fffa1cc6a8b27775c72cd6b084987` | Máquina de estados, línea, flujo, escenarios, comparación, configuración, PLC virtual, autorización |
| SmartEnergy | `main` | `55674f45cb55b8061ebf8bbc4717a07f15baef0d` | Identidad de medida, incertidumbre, evidencia, catálogo de cálculos |
| SmartEnergy | `feature/SimEnergy` | `77f3ce54592a404bfd86766017ea8f773bb9da10` | Proyecto/revisión/bundle, ejecución determinista, modelos, solver, escenarios |
| ControlTextile | `main` | `4a13c697fd22c22b4bf126a0d85253fd1abf6836` | Inventario, incorporación, evidencia operativa, persistencia |

La matriz completa con cada ruta, SHA-256, capacidad, clase, adaptación y etapa está en `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md`. Los checksums no son de una copia adaptada; identifican el contenido consultado.

**Clasificación consolidada:** la mayor parte es adaptación (A) o patrón (P). No se identificó código directamente importable (R) ni se adoptó ningún módulo como dependencia. El motor de dimensionamiento, la biblioteca de aplicaciones, la sintonización, el editor/compilador/runtime SFC/GRAFCET, los protocolos de puesta en marcha y los contratos `controlcore.*` son desarrollo nuevo (N).

**Reglas:** copia con procedencia; renombrado completo; contratos propios; dominio inyectado; sin submódulos ni `import` entre repositorios; pruebas de caracterización; sin duplicación de fuentes; licencia y atribución verificadas.

## 6. Evidencia de B41.0

- `docs/02-arquitectura/arquitectura-fase-IX.md` v1.0.
- `docs/02-arquitectura/contratos-fase-IX.md` v1.0.
- `docs/04-modulos/fase-IX-B41-B46.md` v1.0.
- `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md` v1.0.
- `docs/05-validacion/estrategia-validacion-fase-IX.md` v1.0.
- `docs/07-roadmap/plan-maestro.md` v0.47.
- `docs/02-arquitectura/arquitectura-general.md` actualizado.
- `docs/02-arquitectura/arquitectura-software.md` actualizado.
- Inspección del árbol de ControlCore: ausencia de los módulos de la Fase IX; API, UI, autenticación, PostgreSQL, catálogo, identidad espacial y reportes reutilizables.
- Consulta de solo lectura de cuatro repositorios de origen; ramas, commits y checksums registrados en §5 y en la matriz.
- 72 requisitos derivados y criterios de aceptación por etapa.
- Sin código funcional, sin dependencias nuevas y sin actividades físicas.

## 7. Cierre

- **B41.0 aceptado formalmente el 2026-12-06.** La aceptación fue otorgada por autorización expresa del responsable del proyecto en el mandato de implementación B41.1–B46.4.
- **B41.1–B46.4 no iniciados.** No se inicia ningún desarrollo posterior a B41.0 sin autorización expresa.
- La aceptación de B41.0, cuando ocurra, no autoriza actividades físicas ni declara seguridad, PL/SIL o aptitud industrial.
- Las modificaciones de la Fase IX pertenecen exclusivamente a ControlCore. Los repositorios de origen no fueron modificados.

## 8. Referencias

- `docs/07-roadmap/plan-maestro.md` §4.9 y §7.
- `docs/02-arquitectura/arquitectura-fase-IX.md`.
- `docs/02-arquitectura/contratos-fase-IX.md`.
- `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md`.
- `docs/04-modulos/fase-IX-B41-B46.md`.
- `docs/05-validacion/estrategia-validacion-fase-IX.md`.
- `docs/02-arquitectura/arquitectura-general.md`.
- `docs/02-arquitectura/arquitectura-software.md`.
- `docs/03-seguridad-industrial/requisitos-seguridad.md`.
- `docs/03-seguridad-industrial/normas-aplicables.md`.
