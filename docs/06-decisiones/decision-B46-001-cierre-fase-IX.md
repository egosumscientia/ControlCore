# DEC-B46-001 — Cierre técnico de la Fase IX (B41.1–B46.4)

**Fecha:** 2026-12-06 · **Bloque:** B46.4 · **Estado:** **Fase IX completada técnicamente; pendiente de aceptación formal; sin actividades físicas** · **Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

## 1. Contexto

B41.0 fue aceptado formalmente y autorizó la ejecución de B41.1–B46.4. Se implementaron los seis bloques bajo una arquitectura común, sin alterar el núcleo C++20 ni el ciclo de control, con PostgreSQL propiedad de la API y reutilización adaptada de patrones internos.

## 2. Decisiones de cierre

1. **Seis contratos propios implementados:** `controlcore.project/1`, `controlcore.sizing/1`, `controlcore.application/1`, `controlcore.tuning/1`, `controlcore.sequence/1` y `controlcore.commissioning/1`, con envolvente, hash, revisión, estados y validación.
2. **B41:** jerarquía, identidad, referencias, revisiones inmutables, concurrencia optimista, escenarios con revisión y hash, documentos, capacidades, auditoría encadenada, trazabilidad y bundle determinista.
3. **B42:** cálculo electromecánico, transmisión, frenado, `T_rms`, térmica declarada, selección B22 con márgenes, sensibilidad, incertidumbre y dominio.
4. **B43:** ocho tipos de aplicación con leyes de carga deterministas, envolventes y vínculo de simulación con semilla.
5. **B44:** identificación ARX, ajuste PI/PID acotado, márgenes, transitorios, perturbaciones y aplicación/reversión exclusivamente por B17.
6. **B45:** SFC/GRAFCET propio, validación estática, compilación hasheada, runtime determinista, watchdog y protección B15 con prioridad absoluta; salidas solo simbólicas para B16.
7. **B46:** protocolos virtuales, casos, precondiciones, evidencia SHA-256, inyección de fallas simuladas, veredictos y informe B40. La ejecución física se rechaza.
8. **Persistencia normalizada:** las revisiones tipadas se almacenan en `engineering_revision` y `engineering_head`, con espejo de proyecto y auditoría; no se duplican payloads en tablas hijas. Es una desviación de implementación respecto de la lista indicativa de B41.0 y se registra aquí.
9. **La UI de ingeniería** integra proyectos, dimensionamiento, aplicaciones, sintonización, editor SFC y puesta en marcha en la pestaña «Ingeniería».
10. **Sin declaraciones de seguridad:** no se declara PL/SIL, conformidad IEC, aptitud industrial ni aceptación de riesgos.

## 3. Evidencia

- `docs/05-validacion/validacion-B41.md` a `validacion-B46.md`.
- `docs/05-validacion/matriz-cumplimiento-fase-IX.md` — 72 requisitos.
- `api/tests/test_engineering_projects.py`, `test_engineering_sizing.py`, `test_engineering_applications.py`, `test_engineering_tuning.py`, `test_engineering_sequences.py`, `test_engineering_commissioning.py`, `test_engineering_integration.py`, `test_engineering_postgres.py`.
- `ui/src/__tests__/Engineering.test.tsx` y build de producción.
- PostgreSQL 18.7 real aislado con UTF-8; auditoría encadenada válida; B17 real aplicado y revertido.

## 4. Presupuestos medidos

| Bloque | Medición local | Límite |
|---|---|---|
| B41 | 50.041.807 bytes de bundle en 0,16 s | ≤ 10 s |
| B42 | 10.000 puntos de ciclo en 0,045 s | ≤ 2 s |
| B43 | 10.000 pasos en <1 s; validación <100 ms | ≤ 1 s; ≤ 100 ms |
| B44 | 10.000 muestras en 0,024 s; 26 iteraciones en 0,105 s | ≤ 30 s; 100 iteraciones ≤ 5 s |
| B45 | 500 etapas/1.000 transiciones en 0,03 s; scan <1 ms | ≤ 2 s; ≤ 1 ms |
| B46 | 100 casos en 0,19 s; informe <30 s | ≤ 10 min; ≤ 30 s |

Las mediciones son locales y de una ejecución; no son p95 ni garantías de producción.

## 5. Desviaciones y límites

- Persistencia normalizada descrita en §2.8.
- La validación física, la conformidad normativa, la ciberseguridad industrial y la aceptación de riesgos permanecen fuera de alcance.
- El doble de simulación de B46 no es un modelo B7/B9 validado.
- Las alternativas de selección B22 están vacías porque el catálogo aprobado no declara un segundo motor completo; no se inventaron componentes.
- Las decisiones abiertas de B41.0 (capacidades, runtime SFC, perfil, catálogo, fórmulas AC/térmicas, márgenes, alcance físico, retención, bundle multieje) siguen abiertas y no bloquean el cierre técnico.

## 6. Cierre

- **B41.1–B46.4 y la Fase IX quedan completados técnicamente el 2026-12-06, pendientes de aceptación formal.**
- No se inicia ningún desarrollo posterior.
- Los repositorios de origen no fueron modificados.
- No se realizaron compras, energización, programación de hardware, pruebas físicas ni despliegues industriales.
