# Validación B40.6 — Validación integral

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B40.6 y cierre técnico de la Fase VIII
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B40.6 verifica los 40 requisitos derivados, los 16 informes, los cuatro contratos, la adquisición, la persistencia, la recuperación, la exactitud de indicadores, los permisos, la seguridad de exportación, la accesibilidad, el CSV, el PDF, la integración espacial y los escenarios. La matriz detallada está en `docs/05-validacion/matriz-cumplimiento-B40.md`.

## 2. Pruebas ejecutadas

| Suite | Resultado |
|---|---|
| API completa (`api/tests`) | 33 superadas, 5 omitidas por PostgreSQL/OPC UA no configurados |
| PostgreSQL B40 aislado (`run_reporting_postgres_test.sh`) | 2 superadas |
| PostgreSQL B20/B21 aislado (`run_postgres_test.sh`) | 2 superadas |
| UI Vitest | 62 superadas |
| Playwright B40 (`reports-flow.spec.ts`) | 2 superadas: operario y supervisor |
| Build de producción | Superado |
| PDF representativo | 3 páginas; portada, resumen, tablas, gráficas, cabecera, pie y paginación inspeccionados |
| Medición integrada | Memoria y PostgreSQL; presupuestos superados |

## 3. Rendimiento integrado

`docs/05-validacion/rendimiento-B40.json` registra 10.080 muestras y mediciones a través de la API:

| Operación | Memoria p95 | PostgreSQL p95 | Presupuesto |
|---|---:|---:|---:|
| Vista previa | 22,80 ms | 38,09 ms | 2.000 ms |
| CSV de informe | 22,38 ms | 42,38 ms | 10.000 ms |
| PDF | 33,60 ms | 49,03 ms | 30.000 ms |
| CSV de muestras | 122,78 ms | 200,98 ms | 10.000 ms |

La medición usa el módulo integrado, no un demostrador aislado. No sustituye una prueba de carga con datos industriales ni una validación de producción.

## 4. Exactitud y condiciones de validez

- R-OPE-01: 3.600 s observados, 1.800 s en marcha, 300 s detenido, 900 s fuera de servicio, un arranque y una parada en el escenario sembrado.
- R-OPE-02: 85,71 % de disponibilidad y 100 % de cobertura; comparación con el período anterior de 50 % en la prueba dedicada.
- R-MAG-01: media 12,5 A y 48 V; estadísticos sobre muestras válidas.
- R-MAG-04: 600 W de potencia media con pares válidos; energía integrada sin extrapolación.
- R-ALR-01/02: eventos de B18; reconocida no se presenta como resuelta.
- R-SIM-02: referencia 60 muestras y evaluación 1 muestra; condiciones declaradas y sin causalidad.
- R-OPE-04: `no_disponible` sin fuente de ciclos.
- Un informe con cobertura parcial se muestra como «Parcial», aunque sus métricas tengan valor; no se oculta la falta de datos.

## 5. Seguridad y permisos

- Operador: lectura y exportación de su alcance; no archiva ni configura retención.
- Técnico: consulta, comparación, plantillas y archivo de lectura.
- Administrador: archivo, retención y auditoría.
- Los contratos validan identidad, hash, cobertura, unidades y fuentes; un documento manipulado se rechaza con 422.
- CSV: escape de fórmulas; PDF: sin recursos externos ni JavaScript.
- No se exponen JSON, hashes, trazas ni identificadores internos en la interfaz; `core-01` se presenta como «Accionamiento principal».

## 6. Accesibilidad y recorridos

- Controles con etiqueta, tablas con `caption`, encabezados `scope`, gráficas con descripción ARIA y estado por texto y color.
- Playwright verificó el recorrido de operario (consulta de turno y descarga CSV) y de supervisor (informe consolidado de instalación).
- La inspección visual de la sección confirmó lenguaje operativo, filtros legibles y ausencia de identificadores internos.
- No se certifica WCAG 2.2 AA; se declara cumplimiento técnico por diseño y pruebas.

## 7. Desviaciones

- R-OPE-04 condicional a una fuente de ciclos.
- R-MAG-04 condicional a pares válidos y a un método AC aprobado.
- PDF con Helvetica estándar; PDF/UA fuera de alcance.
- Accesibilidad sin certificación formal.
- La comparación temporal se implementó en R-OPE-02 y la de escenarios en R-SIM-02; no se generaliza a todos los informes.
- No se declara seguridad funcional, PL/SIL, conformidad normativa ni aptitud industrial.

## 8. Conclusión

B40.1–B40.6 y la Fase VIII quedan **completadas técnicamente, pendientes de aceptación formal del responsable del proyecto**. Los 40 requisitos, 16 informes y 4 contratos están cubiertos; los presupuestos integrados se superan; las desviaciones están registradas. No se inicia ningún desarrollo posterior a B40.6.

## 9. Historial

- **1.0 — 2026-12-06 — B40.6:** validación integral, rendimiento, exactitud, seguridad, accesibilidad, Playwright, PDF y cierre técnico de la Fase VIII.
