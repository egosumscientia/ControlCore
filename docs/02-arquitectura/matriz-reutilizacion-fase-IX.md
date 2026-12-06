# Matriz de reutilización — Fase IX (B41.0)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Matriz interna de reutilización y procedencia para la Fase IX
**Versión:** 1.0
**Estado:** B41.0 aceptado formalmente; corrección de procedencia SimEnergy registrada
**Fase:** Fase IX
**Bloque:** B41.0 — exclusivamente documental
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito y límite

Esta matriz registra, de forma **interna y trazable**, qué implementaciones propias de makeAutomatic se evaluaron para la Fase IX, qué parte es efectivamente reutilizable, qué adaptación requiere y qué incompatibilidades o ausencias se demostraron. No es documentación de producto: los nombres de repositorios, rutas, commits, checksums y vocabulario de origen **no se trasladan** a código, contratos, UI ni documentación de usuario de ControlCore.

La reutilización efectiva es la estrategia preferente. Se reimplementa solo lo técnicamente incompatible y se desarrolla solo lo ausente. B41.0 no copia código; define el inventario y las reglas para B41.1–B46.4.

## 2. Método

1. Se consultaron en modo de solo lectura las ramas indicadas de los repositorios de origen, sin modificarlos, sin crear ramas, sin commits y sin push.
2. Se verificó el commit de cada repositorio con `git rev-parse HEAD`.
3. Se inspeccionaron selectivamente los archivos indicados y se calculó SHA-256 sobre el contenido consultado.
4. Se clasificó cada artefacto según la leyenda de §3.
5. Se identificaron incompatibilidades de modelo de datos, vocabulario, autenticación, persistencia y dominio.
6. Se asignó cada reutilización a una etapa y a una regla de adaptación.

La verificación se realizó el 2026-12-06. Los checksums corresponden a los archivos consultados en los commits indicados; no son checksums de una futura copia adaptada.

## 3. Leyenda de clasificación

| Clase | Significado |
|---|---|
| **R** | Reutilización directa de un módulo con adaptación mínima de nombres y configuración |
| **A** | Adaptación: el algoritmo o patrón es reutilizable, pero el modelo de datos, vocabulario o contrato debe reescribirse |
| **P** | Reutilización de patrón de diseño, sin copia literal de código |
| **N** | Desarrollo nuevo: la capacidad no existe o la incompatibilidad es total |
| **X** | No reutilizable para la Fase IX: dominio, seguridad o dependencia incompatible |

## 4. Líneas base de origen

| Origen interno | Repositorio | Rama | Commit verificado | Fecha |
|---|---|---|---|---|
| Gemelo de fábrica y PLC virtual | `egosumscientia/FactoryTwin` | `main` | `8dfcb961c22fffa1cc6a8b27775c72cd6b084987` | 2026-12-06 |
| Monitoreo energético y contratos de medida | `egosumscientia/SmartEnergy` | `main` | `55674f45cb55b8061ebf8bbc4717a07f15baef0d` | 2026-12-06 |
| Simulador de sistemas eléctricos | `egosumscientia/SmartEnergy` | `feature/SimEnergy` | `77f3ce54592a404bfd86766017ea8f773bb9da10` | 2026-12-06 |
| Monitoreo textil y flota de máquinas | `egosumscientia/ControlTextile` | `main` | `4a13c697fd22c22b4bf126a0d85253fd1abf6836` | 2026-12-06 |

Los repositorios se consultaron en directorios separados y no se modificó su contenido, rama, configuración ni historial.

## 5. Inventario — FactoryTwin

Commit `8dfcb961c22fffa1cc6a8b27775c72cd6b084987`.

| Ruta consultada | SHA-256 | Capacidad verificada | Clase | Adaptación / decisión | Etapa |
|---|---|---|---|---|---|
| `factorytwin/simulation/machine.py` | `65b87da6610374bf291fb8b58e76b2356fc7680ff9137c9042fe324157c05888` | Máquina de estados, transiciones declaradas, ejecución de ciclo y eventos | A | Adaptar a la semántica SFC/GRAFCET y a las interfaces B16; no copiar estados ni vocabulario de producción | B45 |
| `factorytwin/simulation/line.py` | `57b1c366c576c70d5c3f4c9cbed94031f81a09b59c204e5ab5b5c6c160b98cae` | Línea industrial, operaciones, etapas y ejecución determinista | A | Reutilizar el patrón de ejecución y validación; adaptar a aplicaciones B43 y casos B46 | B43/B46 |
| `factorytwin/simulation/flow.py` | `16ec1827a73f2247c43a105ad7934d377be8b12d23334150ed1fc669617b8b59` | Grafo de flujo, buffers, transformaciones, rework acotado y genealogía | A | Reutilizar el patrón de grafo y validación; no copiar lotes, materiales ni dominio textil | B43/B46 |
| `factorytwin/simulation/scenarios.py` | `d41c34c58216aba91312fb2396aa258312dd80b3aafdbcdefc23e82a3b762951` | Ciclo de vida de escenario: borrador, publicado, archivado; retención | A | Adaptar a `scenario_ref` B12/B21 y a revisiones B41; no copiar tablas ni estados | B41/B46 |
| `factorytwin/simulation/scenario_builder.py` | `eee48038cca5b36e2b97f82292972cfb1442770020b76f95f45a1610cd3195f9` | Construcción y validación de escenarios con plantilla, versión y digest | A | Adaptar a escenarios de ControlCore y a la identidad B41/B46 | B41/B46 |
| `factorytwin/simulation/comparison.py` | `b27c44ada8a16ff33610c2bc07bf515c9899a749d0cb75478550c93551401185` | Comparación determinista de escenarios y métricas | A | Reutilizar el patrón de comparación; adaptar a magnitudes y criterios de ControlCore | B44/B46 |
| `factorytwin/simulation/control.py` | `e6f2303ea5ee8a537d424dd467f4ef868ddb7b220d0074e104028b80c5185ea1` | API de control de simulación, pausa, paso y observación | P | Reutilizar el patrón de control de ejecución; no copiar endpoints ni vocabulario | B45/B46 |
| `factorytwin/simulation/configuration.py` | `ae1940e22b0c25693c169705f26a284567ef679ea4af8efcb494fa6863399451` | Configuración validada, versionada y con referencias | A | Adaptar a proyectos/revisiones B41 y a configuración B17; no duplicar B17 | B41 |
| `factorytwin/tools/virtual_plc/runtime.py` | `4da9960bf9bd954cdfc0843e8a624bdbd50f2120ddf8517cdff6f20af3c3d8fc` | PLC virtual, scan periódico, Modbus TCP de solo lectura y eventos | P | Reutilizar el patrón de scan y banco virtual; no copiar protocolo ni direcciones | B45/B46 |
| `factorytwin/tools/virtual_plc/scan.py` | `3028b965907180c251feb25097f30ed06859c4fecca8f560d4adf376ef0f8bc7` | Imagen de proceso, direcciones y planificación de scan | P | Reutilizar el patrón de imagen y planificación; adaptar a B13/B16 | B45 |
| `factorytwin/factorytwin/organization/contracts.py` | `e9e699ffb6bc691d06a5421560591c3b01d40bc3c043a9173f98f557e0289d6a` | Ámbitos autorizados de sesión, nombres y supervisión de máquinas | P | Reutilizar el patrón de ámbito; adaptar a proyecto/instalación B41 | B41 |
| `factorytwin/factorytwin/traceability/authorization.py` | `a26bf27730ca361bbece06927f40b8839fb522a89fff7f99916dd79865deb93b` | Política de autorización por recurso y operación | P | Reutilizar el patrón; adaptar a capacidades y roles de ControlCore | B41 |

### 5.1. Evaluación del origen FactoryTwin

**Reutilizable:** patrones de máquina de estados, ejecución de línea, grafo de flujo, ciclo de vida de escenarios, comparación, configuración validada, PLC virtual, scan y autorización por ámbito.

**Incompatibilidad demostrada:** el dominio es producción/MES y gemelo de fábrica; sus modelos de lotes, materiales, calidad, órdenes y estaciones no se trasladan. Sus endpoints, tablas y vocabulario no se conservan. El PLC virtual es de solo lectura y no sustituye B16/B15.

**Ausencia:** no incluye dimensionamiento electromecánico, aplicaciones de bomba/ventilador/compresor/bobinado, sintonización automática, SFC/GRAFCET con semántica industrial ni protocolos de aceptación de accionamientos.

## 6. Inventario — SmartEnergy

Commit `55674f45cb55b8061ebf8bbc4717a07f15baef0d`.

| Ruta consultada | SHA-256 | Capacidad verificada | Clase | Adaptación / decisión | Etapa |
|---|---|---|---|---|---|
| `docs/decisiones/motor/contratos-motor.md` | `15dc28a65f73a5d97eb59d8eaa5581a45131521235e1e595e5aeb8137ec0f8a3` | Identidad de observación, unidades, semántica, incertidumbre, evidencia y conflictos | P | Reutilizar el rigor conceptual; adaptar a magnitudes y contratos de ControlCore | B42/B44/B46 |
| `docs/decisiones/motor/caracterizacion-industrial-SE-ARQ-015.md` | `2a2b50c51ec150ec08a1e2cb13887be878049c01c7e76eae9e5854c00a9751b1` | Expediente de caracterización, supuestos, evidencia y límites | P | Referencia metodológica para validez y evidencia; no copiar dominio energético | B42/B44/B46 |
| `docs/decisiones/motor/cadena-medida-criterios-metrologicos-SE-ARQ-021.md` | `e2e950e03b9c714da752fc23816736019f52986d0104ab99cd6aef6973f431e2` | Cadena de medida, exactitud, incertidumbre, temporalidad y comparabilidad | P | Reutilizar criterios de incertidumbre y comparabilidad; adaptar a B42/B44/B46 | B42/B44/B46 |
| `smartenergy/analysis/calculation_catalog.py` | `fd2e4d440edf2d0acb3f7ccaa64b800a351d7160bfce583264a792908bcbcfea` | Catálogo de cálculos, selección y ejecución determinista | A | Adaptar el patrón de catálogo y selección a B42; no copiar fórmulas eléctricas ni dominio | B42 |

### 6.1. Evaluación del origen SmartEnergy

**Reutilizable:** disciplina de identidad, unidades, incertidumbre, evidencia, validez y comparabilidad; patrón de catálogo de cálculos y selección.

**Incompatibilidad demostrada:** el dominio es medida y calidad de energía eléctrica; sus magnitudes, fórmulas, tablas, contratos y flujos no se trasladan. No es un motor de dimensionamiento mecánico.

**Ausencia:** no incluye par, inercia, transmisión, frenado, régimen térmico, selección de motor/accionamiento, aplicaciones industriales, sintonización ni secuencias.

## 7. Inventario — SimEnergy

Commit `77f3ce54592a404bfd86766017ea8f773bb9da10`, rama `feature/SimEnergy`.

| Ruta consultada | SHA-256 | Capacidad verificada | Clase | Adaptación / decisión | Etapa |
|---|---|---|---|---|---|
| `simenergy/application/projects.py` | `05c6e0892be3b7a10ce0ed009a0c2055587e1146e3d01b0567e4311fbcfc1544` | Proyecto, revisiones inmutables, bundle/1 y bundle/2, artefacto espacial, concurrencia optimista | A | Adaptar a `controlcore.project/1` y PostgreSQL propiedad de la API; no copiar SQLite, esquemas ni literales | B41 |
| `simenergy/application/runs.py` | `67b9c64e430e6b4e1eb7e1ce9eb69175de71ee1df05b4a4cd918b2b22a93b8ef` | Plan de ejecución determinista, replay, semilla, instrumentos, eventos y presupuesto de salida | A | Adaptar a experimentos B44 y ejecuciones B46; no copiar dominio eléctrico | B44/B46 |
| `simenergy/dynamics/machines.py` | `62270ec9ea27659dd393a6f3a143d923c3cc6a6303ce239158ae1e03a8747195` | Modelos DC, inducción, síncrono, campo bobinado, inercia, fricción y balance energético | P/A | Referencia de estructura y validación; ControlCore ya dispone de B7; no duplicar modelos | B42/B43/B44 |
| `simenergy/dynamics/drive.py` | `ddb353171999d5201802d9f1b6a93edd4872d47e4e90577ccdb9aa3910c5760b` | Accionamiento promediado con enlace DC, frenado y eficiencia | P/A | Referencia para comprobaciones de potencia y frenado; no copiar parámetros ni dominio | B42 |
| `simenergy/network/flow.py` | `d20bff2ffe301321aaae11bb1acb344482771b5b32ccb4039ad091f3284f2bad` | Solver nodal disperso con Jacobiano analítico y criterios de convergencia | P | Reutilizar el patrón de solver y diagnóstico; no aplica directamente a mecánica | B42 |
| `simenergy/spatial/contract.py` | `b736c76157070bb29bbe1972dbeac9af13f18216389fe6b1df00a23d7e59caa3` | Validación de documento espacial y referencias | P | Referencia de validación; B39 ya dispone de contratos propios | B41/B46 |
| `simenergy/analysis/simulator_scenarios.py` | `754f2c809984adce3d2d63cfa2b10dc02ca60081a743236eb8a37a841b81c29d` | Escenarios, perfiles y parámetros de simulación | A | Adaptar a escenarios B12/B21 y a semilla B46; no copiar vocabulario | B41/B46 |

### 7.1. Evaluación del origen SimEnergy

**Reutilizable:** patrón de proyecto con revisiones inmutables y bundles, plan de ejecución determinista con semilla y replay, instrumentos y presupuesto de salida, modelos dinámicos como referencia de validación, solver y validación espacial.

**Incompatibilidad demostrada:** el dominio es simulación eléctrica y de redes; su modelo de datos, magnitudes, unidades de red, persistencia SQLite y contratos no se trasladan. ControlCore ya dispone de B7/B9/B13/B39; no se duplican modelos ni contratos.

**Ausencia:** no incluye dimensionamiento mecánico completo, aplicaciones de bomba/ventilador/compresor/bobinado, sintonización de controladores, SFC/GRAFCET ni protocolos de aceptación.

## 8. Inventario — ControlTextile

Commit `4a13c697fd22c22b4bf126a0d85253fd1abf6836`.

| Ruta consultada | SHA-256 | Capacidad verificada | Clase | Adaptación / decisión | Etapa |
|---|---|---|---|---|---|
| `app/motor_core.py` | `8a5fa70381812bd1c7bc0396bc8510ea9a37662a6a1bec58b00d106b2f534b03` | Evidencia operativa, estados observados, detección de parada y confianza | P | Reutilizar el patrón de evidencia y estados; no copiar dominio textil ni umbrales | B46 |
| `app/motor_capability.py` | `3285255a339ccafd9b5bb4afd780c681b9dc0fd020331f09ea6a4f3aa2692977` | Capacidad operativa y perfiles de adquisición | P | Referencia para perfiles y capacidades; adaptar a B41/B46 | B41/B46 |
| `app/motor_repository.py` | `0b16f974af5e256370c1041773c22e0fe6440b69e8c07011fa006bd8fe6eccdd` | Persistencia, evidencia e integridad de máquinas | A/P | Reutilizar patrón de repositorio y evidencia; adaptar a PostgreSQL de ControlCore | B41/B46 |
| `app/inventory_repository.py` | `a067c5a74bec5f57037831bbd50fa14dd15d1e1dec0776bc27a207f586117d49` | Inventario de máquinas y incorporación de activos | A/P | Reutilizar patrón de inventario; adaptar a proyecto/instalación/equipo B41 | B41 |
| `app/counter_onboarding.py` | `5b3ad8e5c4f86daee9ee81593c8f89591173109db39c4b104f6d58748be637b8` | Incorporación de dispositivos y verificación de identidad | P | Reutilizar patrón de onboarding; adaptar a equipos y referencias B22/B39 | B41 |

### 8.1. Evaluación del origen ControlTextile

**Reutilizable:** patrones de inventario, incorporación, evidencia operativa, estados observados y persistencia con integridad.

**Incompatibilidad demostrada:** el dominio es monitoreo textil; sus máquinas, turnos, paradas, confianza, producción y umbrales no se trasladan. No es un motor de bobinado ni de ingeniería de accionamientos.

**Ausencia:** no incluye dimensionamiento, aplicaciones parametrizables, sintonización, SFC/GRAFCET ni puesta en marcha virtual.

## 9. Consolidado de reutilización

| Capacidad de la Fase IX | Origen principal | Clase | Etapa |
|---|---|---|---|
| Proyecto, revisión y bundle | SimEnergy | A | B41 |
| Inventario e incorporación de activos | ControlTextile | A/P | B41 |
| Permisos por ámbito y auditoría | FactoryTwin | P | B41 |
| Configuración validada | FactoryTwin | A | B41 |
| Catálogo de cálculos y selección | SmartEnergy | A | B42 |
| Modelos de máquina y accionamiento | SimEnergy + ControlCore B7 | P/A | B42/B43/B44 |
| Solver y validación numérica | SimEnergy | P | B42 |
| Escenarios, línea y flujo | FactoryTwin | A/P | B43/B46 |
| Comparación determinista | FactoryTwin + SimEnergy | A | B44/B46 |
| PLC virtual y scan | FactoryTwin | P | B45/B46 |
| Evidencia operativa e integridad | ControlTextile | P/A | B46 |
| Identidad, incertidumbre y metrología | SmartEnergy | P | B42/B44/B46 |
| Editor/compilador/runtime SFC/GRAFCET | — | N | B45 |
| Motor de dimensionamiento | — | N | B42 |
| Biblioteca de aplicaciones | — | N | B43 |
| Motor de sintonización | — | N | B44 |
| Protocolos de puesta en marcha | — | N | B46 |
| Contratos `controlcore.*` | — | N | B41–B46 |

## 10. Incompatibilidades demostradas

| Incompatibilidad | Evidencia | Consecuencia |
|---|---|---|
| Contratos y vocabulario de origen | Cada producto usa literales, familias y modelos propios | No se copian contratos; la Fase IX define `controlcore.*` |
| Modelo de datos distinto | FactoryTwin usa producción/MES; SmartEnergy energía; SimEnergy redes; ControlTextile monitoreo textil | Se adapta la infraestructura, no el modelo |
| Autenticación y roles distintos | Cada producto tiene usuarios, permisos y sesiones propios | Se usa `api/security.py` y capacidades de ControlCore |
| Persistencia distinta | SQLite, tablas y migraciones propias | PostgreSQL propiedad de la API; migraciones aditivas |
| Dominio físico distinto | No hay motor de dimensionamiento mecánico ni aplicaciones de bomba/ventilador/compresor/bobinado | Se desarrolla nuevo sobre B7/B9/B22 |
| SFC/GRAFCET ausente | No se identificó editor, compilador ni runtime SFC/GRAFCET | Se desarrolla nuevo con perfil propio |
| Sintonización ausente | No se identificó motor de identificación/ajuste de controladores | Se desarrolla nuevo sobre B13/B14/B15/B17 |
| Puesta en marcha ausente | No se identificó motor de protocolos de aceptación de accionamientos | Se desarrolla nuevo sobre B12/B21/B39/B40 |
| PLC virtual de solo lectura | El origen no permite escritura ni sustituye B16/B15 | Se usa solo como patrón de banco y scan |
| Dependencia PDF/XLSX | El origen de informes usa XLSX; B40 usa CSV/PDF | No se incorpora XLSX en la Fase IX |

## 11. Capacidades ausentes que se desarrollan nuevas

- Jerarquía de proyecto de ingeniería con referencias B22/B39/B17/B12.
- Motor de dimensionamiento electromecánico, térmico y de selección.
- Biblioteca de aplicaciones industriales parametrizables.
- Motor de identificación y sintonización automática.
- Editor, validador, compilador y runtime SFC/GRAFCET.
- Motor de protocolos de puesta en marcha virtual y evidencia.
- Contratos `controlcore.project/1`, `sizing/1`, `application/1`, `tuning/1`, `sequence/1` y `commissioning/1`.
- Espacio de trabajo de ingeniería React/TypeScript.
- Integración con B22/B39/B40 y con la configuración B17.
- Pruebas de determinismo, validez, seguridad de mando y reproducibilidad.

## 12. Reglas de incorporación

1. **Copia con procedencia.** Cada archivo adaptado conserva un registro interno con origen, commit, ruta, SHA-256, titularidad y fecha.
2. **Renombrado completo.** No se conservan nombres de producto, módulos, clases, constantes, eventos, CSS, literales ni contratos del origen.
3. **Contratos propios.** Los validadores se adaptan a `controlcore.*`; ningún contrato de origen se conserva.
4. **Dominio inyectado.** Magnitudes, familias, estados, eventos, permisos y catálogo se inyectan desde ControlCore.
5. **Sin dependencias cruzadas.** No se usan submódulos, paquetes remotos, `import` entre repositorios ni rutas externas.
6. **Pruebas de caracterización.** Antes de adaptar se captura el comportamiento; después se compara. Todo cambio es intencional y documentado.
7. **Sin duplicación.** No se copian tablas, eventos, alarmas, configuración, identidad, geometría ni catálogo existentes.
8. **Licencia.** El titular es makeAutomatic y no hay avisos de terceros en los módulos verificados. Cualquier activo de terceros exige revisión legal y atribución.

## 13. Verificación y evidencia

| Verificación | Resultado |
|---|---|
| Repositorios consultados sin modificación | Sí; solo lectura, directorios separados |
| Commits verificados | Sí; los cuatro commits registrados en §4 |
| Checksums calculados | Sí; SHA-256 de cada archivo consultado |
| Código copiado en B41.0 | No |
| Contratos de origen trasladados al producto | No |
| Dependencias nuevas incorporadas | No |
| Actividades físicas | No |
| Modificaciones en repositorios de origen | No |
| Base de datos modificada | No |

## 14. Riesgos de reutilización

| Riesgo | Mitigación |
|---|---|
| Copia sin adaptación que conserva vocabulario de origen | Renombrado completo y revisión en B41.1–B46.4 |
| Duplicación de identidad, configuración o eventos | Fuentes únicas B17/B18/B22/B39 y pruebas de no duplicación |
| Dependencia de SQLite o de un esquema ajeno | PostgreSQL propio; migraciones aditivas |
| Complejidad importada innecesaria | KISS/DRY/YAGNI; solo se adapta lo que aporta capacidad |
| Pérdida de trazabilidad de procedencia | Registro interno con commit y SHA-256 |
| Confundir patrón con implementación validada | Clasificación P/A y pruebas propias |
| Modelo de simulación presentado como máquina real | Dominio de validez y separación de validación física |

## 15. Historial

- **1.0 — 2026-12-06 — B41.0:** matriz interna de reutilización con cuatro orígenes, ramas, commits, checksums, clasificación, consolidado, incompatibilidades, ausencias y reglas de incorporación. Sin código copiado ni modificaciones en repositorios de origen.
