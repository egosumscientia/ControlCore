# DEC-B47-002 — Aceptación formal B47 y consolidación C01–C05

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Decisión:** Aceptación formal de B47.0–B47.7 y C01–C05 en alcance técnico de software y laboratorio virtual
**Fecha:** 2026-12-06
**Estado:** **Aceptado formalmente**
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic
**Línea base:** `24140a77dc3a16ae09678d959f72448d51deac02`
**Plan maestro:** v0.56

---

## 1. Contexto

B47.0–B47.7 y la consolidación C01–C05 fueron completados técnicamente y
verificados. El responsable del proyecto solicita formalizar su aceptación en
el alcance técnico de software y laboratorio virtual, preservando las
evidencias existentes y los estados de B39, B40 y Fase IX.

## 2. Alcance aceptado

1. **B47.0–B47.7** completados técnicamente: arquitectura y contratos aditivos,
   catálogo industrial, vinculación física, animación determinista, composición,
   interfaz gráfica, persistencia y ampliación documental B40.
2. **17 requisitos B47** cumplidos técnicamente, con la matriz
   `docs/05-validacion/matriz-cumplimiento-B47.md`.
3. **CC-P01–CC-P08** entregados como proyectos demostrativos permanentes,
   diferenciados y recuperables, instalados en PostgreSQL operativo, con
   requisitos, dimensionamiento, aplicaciones, secuencias, escenarios,
   protocolos, simulaciones e informes.
4. **R-ESP-01** integrado en el módulo general de B40, con vista previa,
   almacenamiento, recuperación y exportación PDF/CSV del mismo documento
   canónico; se registra la corrección de `REPORT_HASH_MISMATCH` por
   canonicalización de flotantes enteros.
5. **Evidencias conservadas:** validación, persistencia, rendimiento,
   trazabilidad, PDF inspeccionados, navegador real y PostgreSQL aislado.

## 3. Límites de la aceptación

- La aceptación es **técnica de software y laboratorio virtual**.
- **No se extiende a B39, B40 ni Fase IX**, que conservan su estado actual.
- **No declara** validación física, conformidad normativa, PL/SIL ni aptitud
  industrial.
- **No modifica código funcional ni datos operativos.**
- Los ocho proyectos operativos, sus revisiones, históricos e informes se
  conservan sin reinstalación, restauración ni eliminación.

## 4. Pendiente explícito

Queda **pendiente la revisión manual integral de la experiencia de usuario y de
los proyectos de ingeniería**. Esta revisión es un control de calidad separado;
no altera la aceptación técnica registrada en esta decisión.

## 5. Evidencia

- `docs/02-arquitectura/arquitectura-biblioteca-B47.md`
- `docs/02-arquitectura/contratos-biblioteca-B47.md`
- `docs/04-modulos/biblioteca-B47.md`
- `docs/05-validacion/validacion-B47.md`
- `docs/05-validacion/validacion-C01.md` a `validacion-C05.md`
- `docs/05-validacion/matriz-cumplimiento-B47.md`
- `docs/05-validacion/matriz-cumplimiento-consolidacion-B47.md`
- `docs/05-validacion/rendimiento-B47.json`
- `docs/04-modulos/guia-demostracion-C05.md`
- `docs/06-decisiones/decision-B47-001-biblioteca-componentes.md`

## 6. Consecuencias

B47 y C01–C05 quedan **aceptados formalmente** en su alcance técnico de
software y laboratorio virtual. La revisión manual de UX y de los proyectos de
ingeniería permanece pendiente. No se reabren ni aceptan B39, B40 o Fase IX.

---

**ControlCore — makeAutomatic**
**DEC-B47-002 — v1.0 — 2026-12-06**
