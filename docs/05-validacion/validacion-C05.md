# Validación C05 — Validación final y preparación audiovisual

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06
**Línea base:** `f04263c2e52b54bc291810a8d098b36ca2753c84`

---

## 1. Corrección del bloqueo REPORT_HASH_MISMATCH

**Causa demostrada:** el navegador serializa con `JSON.stringify`; un valor
numérico entero almacenado como flotante (`700.0`) se emite como `700`. Python
lo conservaba como `700.0`, por lo que la forma canónica y el hash diferían al
almacenar desde la interfaz. La validación no se desactivó.

**Corrección mínima:** `report_contract._normalize_zero` normaliza cualquier
flotante entero a entero antes de canonicalizar, incluidos los anidados en
listas y tuplas. El mismo documento genera el mismo SHA-256 en servidor y
navegador. Se preservan integridad, trazabilidad y contrato B40.

**Verificación focalizada:** `e2e/portfolio-reports.spec.ts`, prueba «admin
archives and recovers the canonical spatial report»: **1/1 superada**.
Comprobaciones directamente afectadas: `test_b47_report.py` (5/5) y
`test_portfolio_api.py` (2/2).

## 2. Proyectos operativos

CC-P01–CC-P08 permanecen instalados en `controlcore_operational`. No se
reinstalaron ni se eliminaron. Reinicios sucesivos de la API conservaron los
ocho proyectos, sus artefactos y sus ejecuciones.

## 3. Navegador real

- `portfolio-all.spec.ts`: apertura, simulación, parada y perturbación/falla de
  los **8/8** proyectos.
- `portfolio-flow.spec.ts`: instalación idempotente y operación de CC-P01.
- `portfolio-reports.spec.ts`: vista previa, exportación PDF/CSV, archivado y
  recuperación del documento canónico.

## 4. PostgreSQL aislado

`api/run_b47_postgres_test.sh` con UTF-8: persistencia B47 y portfolio con
reinicio. Resultado: **4/4**.

## 5. Informes y PDF

Ocho PDF generados desde la instancia operativa y renderizados con PDFKit.
Se inspeccionaron visualmente los ocho planos: símbolos, orientaciones,
conexiones por dominio, huellas, estados e inventarios. CSV sin SVG y PDF con
plano vectorial.

## 6. Rendimiento y control

- Escena S1: p95 **4,32 ms**; frame **0,40 ms**; parche de 250 equipos
  **6,13 ms** (163 fps); telemetría 1.000 vínculos **4,28 ms**.
- PDF por proyecto: 17,9–20,0 kB, generación inferior a 1 s.
- SFC L2: 1.000.000 scans, 0 asignaciones, p99 **1,167 µs**.
- Núcleo C++20 y runtime SFC sin cambios.

## 7. Disponibilidad y límites

Los ocho proyectos están disponibles desde la interfaz para el propietario.
Las demostraciones son virtuales; no se declaran PL/SIL, conformidad ni aptitud
industrial. B47 y C01–C05 quedan aceptados formalmente en alcance técnico de software y laboratorio virtual (DEC-B47-002); la revisión manual integral de UX y de los proyectos de ingeniería permanece pendiente.
