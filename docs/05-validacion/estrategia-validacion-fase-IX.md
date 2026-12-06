# Estrategia de validación — Fase IX (B41.0)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Estrategia de validación, presupuestos y aceptación de la Fase IX
**Versión:** 1.1
**Estado:** B41.0 aceptado; B41.1–B46.4 implementados; Fase IX cerrada técnicamente y pendiente de aceptación formal
**Fase:** Fase IX
**Bloque:** B41.0 — exclusivamente documental y arquitectónico
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito y alcance

Este documento define cómo se verificará la Fase IX, qué evidencia se exige, qué presupuestos cuantitativos se medirán y qué condiciones deben cumplirse para aceptar cada etapa y la fase completa. **B41.0 no ejecuta pruebas**: establece la estrategia y los criterios.

La validación de la Fase IX es **virtual y documental**. No autoriza pruebas físicas, energización, flasheo, compras ni programación de hardware. No declara PL/SIL, seguridad funcional, conformidad normativa ni aptitud industrial.

## 2. Principios

1. **Evidencia antes que afirmación.** Una prueba no ejecutada no se declara superada. Un resultado sin evidencia no se acepta.
2. **Determinismo.** Misma entrada, versión, configuración y semilla producen el mismo resultado y el mismo hash.
3. **Separación de dominios.** Se distingue resultado calculado, simulado, estimado y medido; una prueba virtual no se presenta como validación física.
4. **Criterios previos.** La expectativa y la tolerancia se declaran antes de ejecutar. No se ajustan para hacer pasar un resultado.
5. **Cobertura declarada.** Se informa qué se probó, qué no y qué quedó fuera de dominio.
6. **Sin falsos positivos.** Un caso `not_run` o `inconclusive` no se computa como `pass`.
7. **Trazabilidad.** Cada prueba se vincula a requisito, artefacto, revisión, ejecución y evidencia.
8. **Regresión.** Todo cambio en un bloque se verifica contra los bloques que dependen de él.

## 3. Niveles de evidencia

| Nivel | Nombre | Alcance | Autorizado en Fase IX |
|---|---|---|---|
| E0 | Documental | Inspección de arquitectura, contratos, requisitos y criterios | Sí |
| E1 | Unitaria | Funciones, validadores, cálculos y compiladores aislados | Sí |
| E2 | Contrato e integración | Contratos, API, PostgreSQL, UI y vínculos entre bloques | Sí |
| E3 | Banco virtual y extremo a extremo | Escenarios B12/B21, simulación, secuencias y puesta en marcha virtual | Sí |
| E4 | Laboratorio físico | Hardware, energización, instrumentación y banco físico | **No autorizado** |
| E5 | Industrial | Instalación real, operación y aceptación del cliente | **No autorizado** |

Una evidencia E1–E3 no promociona a E4/E5. La validación física requiere autorización independiente conforme a RES-003 y un análisis de riesgos actualizado.

## 4. Tipos de prueba por bloque

| Tipo | B41 | B42 | B43 | B44 | B45 | B46 |
|---|:-:|:-:|:-:|:-:|:-:|:-:|
| Estructural y contrato | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Unitaria y de cálculo | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Integración API/PostgreSQL | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Determinismo y reproducibilidad | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Referencia numérica | — | ✓ | ✓ | ✓ | — | ✓ |
| Semántica y validación estática | — | — | — | — | ✓ | — |
| Seguridad de mando y no elusión | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| UI y accesibilidad | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Extremo a extremo | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Rendimiento | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |
| Regresión | ✓ | ✓ | ✓ | ✓ | ✓ | ✓ |

## 5. Presupuestos cuantitativos

Equipo de referencia: 4 núcleos a 2,5 GHz, 8 GB RAM, PostgreSQL 18.7 local, Chromium actual. Los valores son **objetivos**, no resultados de B41.0. Se medirán en las etapas correspondientes.

### 5.1. B41 — Gestión de proyectos

| Operación | Presupuesto objetivo |
|---|---|
| Apertura de proyecto con 1.000 equipos | p95 ≤ 500 ms |
| Guardado de revisión con 1.000 equipos | p95 ≤ 1 s |
| Comparación de dos revisiones | p95 ≤ 1 s |
| Exportación de bundle de 50 MB | ≤ 10 s |
| Importación de bundle de 50 MB | ≤ 15 s |
| Listado paginado de 10.000 proyectos | p95 ≤ 500 ms |
| Validación de referencias rotas | ≤ 2 s para 1.000 equipos |

### 5.2. B42 — Dimensionamiento

| Operación | Presupuesto objetivo |
|---|---|
| Cálculo de punto de operación | ≤ 50 ms |
| Cálculo de 10.000 puntos de ciclo de trabajo | ≤ 2 s |
| Selección sobre 100 componentes B22 | ≤ 1 s |
| Propagación de incertidumbre de 1.000 muestras | ≤ 5 s |
| Repetibilidad | Mismo hash con mismas entradas y versión |
| Error numérico frente a referencia cerrada | ≤ 0,1 % en el dominio declarado |

### 5.3. B43 — Aplicaciones

| Operación | Presupuesto objetivo |
|---|---|
| Validación de parámetros | ≤ 100 ms |
| Evaluación de un paso de modelo | ≤ 100 µs |
| Simulación de 10.000 pasos | ≤ 1 s |
| Cambio de tipo de aplicación | ≤ 500 ms |
| Repetibilidad | Mismo hash con mismos parámetros y semilla |

### 5.4. B44 — Sintonización

| Operación | Presupuesto objetivo |
|---|---|
| Identificación con 10.000 muestras | ≤ 30 s |
| Ajuste de 100 iteraciones | ≤ 5 s |
| Cálculo de márgenes y respuesta | ≤ 1 s |
| Comparación de 10 configuraciones | ≤ 5 s |
| Repetibilidad | Mismo hash con misma entrada, semilla y versión |

### 5.5. B45 — Secuencias

| Operación | Presupuesto objetivo |
|---|---|
| Compilación de 500 etapas y 1.000 transiciones | ≤ 2 s |
| Validación estática del mismo documento | ≤ 2 s |
| Ejecución de un scan | Dentro del ciclo de 1 ms |
| Transiciones por scan | ≤ 32, configurables y declaradas |
| Dependencia de reloj de pared | 0 en ejecución determinista |
| Apertura del editor con 1.000 elementos | p95 ≤ 1 s |

### 5.6. B46 — Puesta en marcha

| Operación | Presupuesto objetivo |
|---|---|
| Ejecución de 100 casos virtuales | ≤ 10 min |
| Captura y hash de evidencia | ≤ 1 s por artefacto |
| Generación de informe B40 | ≤ 30 s |
| Reproducción de una ejecución | Mismo hash con misma semilla, configuración y versión |
| Cobertura de casos declarados | 100 % ejecutados o `not_run` justificado |

Si un presupuesto no se cumple, la etapa registra desviación, causa y mitigación. No se ajusta retroactivamente sin aprobación.

## 6. Criterios de aceptación por etapa

| Etapa | Evidencia mínima | Criterio |
|---|---|---|
| B41.1 | E1/E2 | Jerarquía, identidad, referencias B22/B39 y validación estructural |
| B41.2 | E1/E2 | Revisiones inmutables, concurrencia optimista, escenarios y rollback |
| B41.3 | E1/E2 | Capacidades, auditoría, documentos y trazabilidad |
| B41.4 | E2/E3 | Bundle determinista, clonación, archivo, UI y validación B41 |
| B42.1 | E1/E2 | Fórmulas, unidades, validez y referencia numérica |
| B42.2 | E1/E2 | Frenado, `T_rms`, ciclo de trabajo y térmica |
| B42.3 | E1/E2 | Selección B22, márgenes, alternativas y trazabilidad |
| B42.4 | E2/E3 | Sensibilidad, incertidumbre, dominio y validación B42 |
| B43.1 | E1/E2 | Catálogo, esquemas, leyes y validación estructural |
| B43.2 | E1/E2 | Transportadores, bombas y ventiladores |
| B43.3 | E1/E2 | Compresores, elevación y posicionamiento |
| B43.4 | E2/E3 | Bobinado, multieje, simulación y validación B43 |
| B44.1 | E1/E2 | Identificación, experimento, validación y límites |
| B44.2 | E1/E2 | Ajuste determinista, restricciones y convergencia |
| B44.3 | E1/E2 | Estabilidad, transitorios, perturbaciones y métricas |
| B44.4 | E2/E3 | Comparación, propuesta B17, reversión y validación B44 |
| B45.1 | E1/E2 | Modelo, editor y validación estructural |
| B45.2 | E1/E2 | Validación estática y compilación verificable |
| B45.3 | E2/E3 | Runtime determinista, watchdog, B16/B15 y supervisión |
| B45.4 | E2/E3 | Temporización, paralelismo, sincronización, multieje y validación B45 |
| B46.1 | E1/E2 | Protocolos, casos, precondiciones y roles |
| B46.2 | E2/E3 | Ejecución automatizada, evidencia, hash y resultados |
| B46.3 | E2/E3 | Inyección de fallas, tolerancias, veredicto y cobertura |
| B46.4 | E2/E3 | Informes B40, trazabilidad, regresión y validación integral |

## 7. Validación integral de la Fase IX

La Fase IX se considerará **completada técnicamente** cuando:

1. La matriz de 72 requisitos derivados (`REQ-B41-001` a `REQ-B46-012`) esté cubierta con evidencia E1–E3 y las brechas estén registradas.
2. Los siete escenarios de extremo a extremo de `docs/04-modulos/fase-IX-B41-B46.md` §10 se ejecuten en entorno virtual y produzcan evidencia reproducible.
3. La regresión de B6–B40 se mantenga: núcleo, API, UI, PostgreSQL, espacial y reportes sin regresiones no justificadas.
4. Los presupuestos de §5 se midan y las desviaciones se registren con causa y mitigación.
5. La seguridad de mando se verifique: ninguna secuencia, sintonización, aplicación o puesta en marcha puede eludir B16/B15.
6. La separación virtual/física se verifique: ningún resultado virtual se presente como validación física.
7. La matriz de reutilización se cumpla: código adaptado renombrado, sin dependencias cruzadas y con procedencia interna.
8. La aceptación formal del responsable del proyecto se registre por separado. **La completitud técnica no equivale a aceptación formal.**

## 8. Evidencia y trazabilidad

Cada prueba conserva:

- Identificador de requisito y artefacto.
- Revisión y `content_hash` del artefacto.
- Versión de modelo, configuración, semilla y dominio de reloj.
- Entorno de ejecución y fecha.
- Resultado, tolerancia, desviación y veredicto.
- Evidencia (traza, tabla, PDF, CSV, log) con SHA-256.
- Limitaciones y causas de `not_run` o `inconclusive`.

La evidencia se registra en B40 cuando aplique: informes, históricos y exportaciones comparten el documento canónico. No se crea una segunda definición de indicadores.

## 9. Seguridad de la validación

- Las pruebas de fallas se ejecutan solo en simulación o banco virtual autorizado.
- Las pruebas de secuencia verifican que B15 conserva prioridad y que B16 arbitra todos los comandos.
- Las pruebas de sintonización verifican límites de excitación, aborto y reversión.
- Las pruebas de puesta en marcha verifican que un caso sin evidencia no es `pass`.
- Las pruebas de permisos verifican que la UI no es autoridad y que la API rechaza operaciones no autorizadas.
- Las pruebas de persistencia verifican inmutabilidad, concurrencia, auditoría y ausencia de borrado silencioso.

## 10. Prohibiciones

- Declarar una prueba como superada sin ejecutarla o sin evidencia.
- Presentar una simulación como medición o validación física.
- Ajustar tolerancias después de conocer el resultado para obtener `pass`.
- Declarar PL/SIL, seguridad funcional, conformidad normativa o aptitud industrial.
- Ejecutar pruebas físicas, energización, flasheo o compras sin autorización expresa.
- Modificar repositorios de origen o incorporar dependencias entre productos.
- Usar LLM, servicios remotos o aleatoriedad no declarada en la validación de algoritmos.

## 11. Referencias

- `docs/02-arquitectura/arquitectura-fase-IX.md`.
- `docs/02-arquitectura/contratos-fase-IX.md`.
- `docs/04-modulos/fase-IX-B41-B46.md`.
- `docs/02-arquitectura/matriz-reutilizacion-fase-IX.md`.
- `docs/05-validacion/estrategia-pruebas.md`.
- `docs/05-validacion/criterios-aceptacion.md`.
- `docs/05-validacion/registro-validaciones.md`.
- `docs/03-seguridad-industrial/requisitos-seguridad.md`.
- `docs/01-requisitos/restricciones-sistema.md` (RES-003, RES-005).

## 12. Historial

- **1.0 — 2026-12-06 — B41.0:** estrategia de validación de la Fase IX; niveles de evidencia E0–E5, tipos de prueba, presupuestos cuantitativos, criterios por etapa, validación integral, evidencia, seguridad y prohibiciones. Sin pruebas ejecutadas ni actividades físicas.
