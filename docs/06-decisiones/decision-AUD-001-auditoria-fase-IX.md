# DEC-AUD-001 — Auditoría técnica de la Fase IX

**Fecha:** 2026-12-06 · **Línea base auditada:** `3ad4411613b60802064ad6a4714ba5c09a15005e` · **Estado:** auditoría ejecutada; correcciones aplicadas; 66 requisitos cumplidos y 6 parciales; Fase IX pendiente de aceptación formal

## 1. Alcance

Auditoría independiente de B41.1–B46.4 contra los 72 requisitos, los seis contratos, los criterios originales y los presupuestos del plan maestro. No se aceptó la matriz previa como prueba. No se añadieron funcionalidades fuera del alcance autorizado.

## 2. Correcciones aplicadas

1. **B46 sobre B7/B9:** los casos `core_family` ejecutan un `controlcore_core.Runtime` aislado con familia/variante reales, comandos, avance temporal, fallas y evidencia. El doble de primer orden queda solo como modelo de prueba explícito.
2. **Protocolos configurables:** la UI de B46 ya no crea casos fijos; exige escenario, permite editar el JSON de casos y solo inserta una plantilla bajo acción del usuario.
3. **UI integral:** Playwright real con Vite, API y PostgreSQL aislado recorre proyecto→dimensionamiento→aplicación→sintonización→secuencia→puesta en marcha→informe y recarga la página.
4. **p95:** arnés reproducible con 5–100 repeticiones; todos los presupuestos medidos quedan por debajo del límite local.
5. **B41 documental:** contenido en `engineering_document.content`, verificación SHA-256/tamaño y recuperación autenticada; importación de bundles valida los seis tipos de artefacto.
6. **B41 persistencia:** prueba PostgreSQL real con dos proyectos, aislamiento, reinicio del servicio y recuperación de proyecto y documento.
7. **B44:** identificación ajustada solo con el 70 % de entrenamiento; RMSE de validación sobre el 30 % restante y calidad basada en ese error.
8. **B45:** el scan consulta el estado real de B15 y fuerza estado seguro si las protecciones no están libres; prueba con falla real del laboratorio.
9. **B40:** expediente consolidado B41–B46 generado con el motor canónico B40, sin segundo sistema de informes.
10. **Reutilización:** cuantificada en 4 orígenes, 38 entradas de matriz, 15 adaptaciones, 17 patrones, 6 desarrollos nuevos, 0 módulos importados y 0 dependencias cruzadas.

## 3. Requisitos parciales

| Requisito | Motivo | Acción |
|---|---|---|
| REQ-B42-006 | El catálogo B22 aprobado no contiene un segundo motor completo; no se inventaron datos. | Se mantiene selección y márgenes; alternativas vacías justificadas. |
| REQ-B43-008 | Multieje valida coordinación y tolerancia, pero no simula acoplamiento cinemático entre ejes. | Pendiente de modelo B7/B9 específico. |
| REQ-B43-011 | El vínculo declara modelo/escenario/semilla; no resuelve el modelo contra el catálogo del núcleo. | B46 sí usa el simulador real; B43 queda parcial. |
| REQ-B44-003 | Límites de seguridad obligatorios, sin contraste automático con la envolvente B43. | Requiere vincular aplicación y experimento. |
| REQ-B45-006 | Runtime determinista en L3/API, no en el scan C++ L2. | Requiere decisión y desarrollo del runtime L2. |
| REQ-B45-010 | Alarmas de runtime disponibles, no persistidas en B18. | Requiere integración de eventos B18. |

## 4. Decisiones abiertas que requieren al responsable

- Ubicación y lenguaje del runtime SFC de producción (L2 C++ frente a L3 virtual).
- Fuente de un catálogo B22 con alternativas completas y datos verificables.
- Alcance de puesta en marcha física y análisis de riesgos asociado.
- Retención, cifrado y archivado de evidencias.
- Familia B40 específica de ingeniería si se desea semántica distinta de R-SIM-01.

## 5. Cierre

La Fase IX **no se declara aceptada**. Se mantiene pendiente de revisión del responsable. No se declaran PL/SIL, conformidad normativa ni aptitud industrial. Los repositorios fuente permanecen intactos.
