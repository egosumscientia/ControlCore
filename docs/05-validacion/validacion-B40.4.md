# Validación B40.4 — Exportaciones CSV/PDF

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B40.4
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B40.4 implementa la exportación CSV de informes y muestras filtradas, la exportación PDF profesional, el manifiesto de exportación y la integración con la interfaz. UI, CSV y PDF usan el mismo documento canónico.

## 2. Implementación

| Componente | Archivo | Responsabilidad |
|---|---|---|
| Exportación | `api/report_export.py` | CSV, PDF, manifiesto y escape de fórmulas |
| API | `api/main.py` | `/api/v1/reports/export` y `/api/v1/history/export.csv` |
| Servicio | `api/service.py` | Composición, exportación y registro del manifiesto |
| UI | `ui/src/reports.tsx` | Botones de exportación y descarga |
| Dependencias | `api/requirements.txt` | ReportLab 4.4.4 y Pillow 13.0.0 |

## 3. CSV

- UTF-8 con BOM, coma, punto decimal y CRLF; compatible con Excel y LibreOffice.
- Columnas de métricas, series y celdas de tabla; incluye sección, magnitud, unidad, período, valor, cobertura, calidad, modo de datos, fuente y limitación.
- Exportación de muestras filtradas con instalación, equipo, eje, magnitud, unidad, período, zona horaria, valor, estado, calidad, modo, sesión y origen.
- Escape de fórmulas: toda celda que comience por `=`, `+`, `@`, tabulador o retorno se prefija con apóstrofo; un número negativo válido se conserva.
- Orden determinista y memoria acotada; el límite de exportación de muestras es 100.000 filas.

## 4. PDF

- Identidad ControlCore/makeAutomatic, portada, título, instalación, período, zona horaria, fecha de emisión y estado.
- Resumen, conclusiones deterministas, secciones, tablas, gráficas vectoriales y limitaciones.
- Cabecera y pie con marca y numeración; tipografía Helvetica estándar del motor PDF.
- Sin recursos externos, JavaScript, enlaces no aprobados ni identificadores internos de presentación.
- `rl_config.invariant = 1` y metadatos fijos para reproducibilidad.
- Generado desde el documento canónico; el hash del PDF es adicional y se registra en el manifiesto.

## 5. Manifiesto

`controlcore.report.export/1` registra `export_id`, `report_id`, revisión, `content_hash`, formato, período, alcance, filtros, archivos con SHA-256 y tamaño, límites y limitaciones. Se persiste en `report_export` y se devuelve en cabeceras `X-Report-Id`, `X-Content-Hash` y `X-Export-Id`.

## 6. Pruebas ejecutadas

| Prueba | Resultado |
|---|---|
| `api/tests/test_exports.py` — CSV, fórmulas, manifiesto, PDF determinista y endpoints | 3 superadas |
| PDF de R-MAG-01 — 3 páginas, texto extraíble y secciones | Inspeccionado |
| PDF de R-OPE-02 — portada, identidad y limitaciones | Inspeccionado visualmente |
| Regresión API, históricos, informes y UI | 62 UI y pruebas API superadas |
| `npm run build` | Superado |

La prueba de determinismo genera dos PDF del mismo documento y exige bytes idénticos. La inspección visual confirmó portada, tablas, gráficas, cabecera, pie y paginación.

## 7. Licencia y compatibilidad

- ReportLab 4.4.4: licencia BSD, verificada en el paquete instalado.
- Pillow 13.0.0: dependencia de ReportLab, licencia HPND; se usa solo para el motor PDF.
- No se incorporan fuentes ni recursos de terceros al repositorio.
- PDF/UA y etiquetado quedan fuera de alcance.

## 8. Desviaciones y límites

- El PDF usa Helvetica estándar; no se incrusta una fuente corporativa externa.
- Las tablas del PDF muestran hasta 40 filas; el CSV contiene el conjunto completo.
- La exportación síncrona se limita a 100.000 filas o 50 MB; por encima se requiere operación asíncrona.
- No se declara accesibilidad PDF/UA ni conformidad documental.

## 9. Conclusión

B40.4 queda **completado técnicamente, pendiente de aceptación formal**. CSV y PDF son deterministas, seguros y coherentes con la interfaz; el manifiesto conserva integridad y trazabilidad.

## 10. Historial

- **1.0 — 2026-12-06 — B40.4:** CSV, PDF, manifiesto, escape de fórmulas, API, UI y pruebas.
