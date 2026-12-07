# Criterios de calidad — ControlCore

**Versión:** 1.1 · **Estado:** Aprobado — resumen normativo canónico · **Fecha:** 2026-12-07
**Aprobación:** DEC-GOB-009; actualización por instrucción de makeAutomatic (Fundamento VI).

La calidad es condición de aceptación, no un atributo opcional. Un resultado que funciona pero introduce duplicación, responsabilidades superpuestas o complejidad innecesaria no está terminado.

## 1. Criterios por materia

| Materia | Criterio normativo |
|---|---|
| Requisitos | Verificables, trazables, sin ambigüedad, con criterio y método de verificación. |
| Arquitectura | Responsabilidades y límites explícitos; dependencias justificadas; contratos versionados. |
| Hardware | Integridad eléctrica, protecciones, robustez, EMC, aislamiento y mantenibilidad. |
| Firmware | Determinismo, gestión de errores, estados seguros, recursos y diagnóstico. |
| Software | SRP, DRY, KISS, YAGNI, legibilidad, pruebas y separación de responsabilidades. |
| Interfaces | Contratos claros, errores definidos, compatibilidad y ausencia de dependencias implícitas. |
| Seguridad | Peligros identificados, medidas por jerarquía, protecciones independientes y estados seguros. |
| Confiabilidad | Operación predecible, detección de fallas, recuperación controlada y ausencia de reanudación automática insegura. |
| Ciberseguridad | Autenticación, autorización, integridad, auditoría y mínimo privilegio. |
| Resiliencia | Detección, contención, tolerancia a fallos, timeouts acotados, degradación controlada, aislamiento y recuperación verificable. |
| Documentación | Única fuente canónica, vigente, trazable y sin duplicación innecesaria. |
| Trazabilidad | Necesidad–requisito–decisión–prueba–evidencia reconstruible. |
| Verificación | Pruebas reproducibles, criterios aprobados y evidencia registrada. |
| Defectos | No conformidad, causa raíz, impacto, corrección y regresión. |
| Cambios | Evaluación de impacto, aprobación y actualización documental. |
| Integración | Interfaces verificadas, fallas controladas y compatibilidad comprobada. |
| Mantenibilidad | Modularidad, diagnóstico, documentación y sustitución sin degradar contratos. |
| Agentes de IA | Consulta del repositorio, respeto de decisiones, trazabilidad y prohibición de aprobar por inferencia. |

## 2. Reglas transversales

- No se declara terminado sin verificación y evidencia.
- No se declara conformidad, PL/SIL o aptitud industrial sin evaluación y autoridad.
- No se inventan valores, resultados ni pruebas ejecutadas.
- Las pruebas virtuales se registran como simulación; no sustituyen las físicas.
- Toda no conformidad se gestiona; no se oculta ni se convierte en estado normal.
- La calidad se evalúa en cada fase: ingeniería, diseño, implementación, integración y validación.

## 3. Referencias

`docs/00-gobierno/principios-ingenieria.md`; `docs/00-gobierno/definicion-de-terminado.md`; `docs/00-gobierno/metodologia-diseno.md`; `AGENTS.md`.

## 4. Calidad científica

Una entrega científica no es aceptable si usa fuentes no autorizadas, carece de cita específica, inventa referencias o declara contraste sin texto accesible. Se exige fuente autorizada, edición, sección/ecuación, hipótesis, prueba y resultado. La autorización bibliográfica no equivale a disponibilidad ni a contenido consultado. Véase `docs/scientific/POLICY.md` y `docs/05-validacion/ACEPTACION_FUNDAMENTO_IV.md` para el alcance aceptado y las exclusiones.

## 5. Los seis fundamentos

La calidad se rige por `docs/00-gobierno/fundamentos-calidad.md`: corrección técnica y funcional, eficiencia computacional, calidad arquitectónica, validación científica integral, integridad/persistencia de datos y seguridad/resiliencia. Las aceptaciones IV y V son condicionadas; el Fundamento VI tiene 14/15 hallazgos corregidos, un cierre parcial de software y F-08 abierto por validación física. Ninguno implica aptitud industrial, conformidad normativa, rendimiento AWS, seguridad demostrada ni recuperación garantizada.
