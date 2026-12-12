# Biblioteca científica ControlCore

**Autoridad:** makeAutomatic. **Estado:** biblioteca autorizada con validación consolidada IV-E; no implica validación experimental ni conformidad normativa.

Esta carpeta contiene la política científica permanente, el catálogo de fuentes autorizadas, las fichas de fuentes, la trazabilidad hacia la matriz del Fundamento IV y las discrepancias conocidas. Ninguna formulación, ecuación, hipótesis, algoritmo o decisión científica puede sustentarse en una fuente ausente de `AUTHORIZED_SOURCES.md` o en conocimiento interno del agente.

## Contenido

- [`POLICY.md`](POLICY.md): reglas obligatorias y procedimiento de autorización.
- [`AUTHORIZED_SOURCES.md`](AUTHORIZED_SOURCES.md): catálogo oficial con estado de verificación y acceso.
- [`TOOL_SOURCES.md`](TOOL_SOURCES.md): documentación de comparadores `TOOL-*`; no son fuentes de ecuaciones del producto.
- [`references.bib`](references.bib): metadatos BibTeX; las entradas sin ISBN/DOI verificado no deben citarse como edición confirmada.
- [`FOUNDATIONS.md`](FOUNDATIONS.md): fundamentos por dominio y cobertura real.
- [`CONTRAST.md`](CONTRAST.md): cadenas referencia → ecuación → derivación → implementación y discrepancias demostradas.
- [`CONSOLIDATION.md`](CONSOLIDATION.md): cierre formal de las 65 filas pendientes y clasificación de contratos de software.
- [`TRACEABILITY.md`](TRACEABILITY.md): estado de las 151 filas (109 modelos + 42 hallazgos) con cita y derivación.
- [`DISCREPANCIES.md`](DISCREPANCIES.md): alias heredados, vacíos, fuentes inaccesibles y afirmaciones aún sin cita específica.
- [`source_cards/`](source_cards/README.md): fichas de fuentes verificadas o abiertas.
- [`sources/`](sources/README.md): sólo documentos cuya licencia permite incorporación; manifiesto y SHA-256.

## Estados que no deben confundirse

| Estado | Significado |
| --- | --- |
| Autorizada | La obra está en el catálogo y puede proponerse como fundamento. |
| Metadatos verificados | Título, autoría, editorial y año cotejados; no implica texto consultado. |
| DOI verificado | El identificador resuelve al registro editorial correcto. |
| Descargada | Existe copia lícita en `sources/` con SHA-256. |
| Consultada | El contenido fue leído y se citó sección/ecuación. En IV-E, 108 filas alcanzan cita o derivación específica; 11 quedan bloqueadas por normas y 32 son contratos F. |

## Regla de incorporación

Una fuente nueva sólo entra por autorización expresa de makeAutomatic. El agente puede proponerla con metadatos, DOI/ISBN, URL, licencia y justificación; no puede usarla antes de la aprobación. Las obras protegidas se enlazan, no se copian.

## Programa CC-IVV

La campaña de validación científica y tecnológica CC-IVV reutiliza este catálogo. Las cuatro fuentes incorporadas el 2026-12-12 y la categoría `TOOL-*` se registran en [`../05-validacion/ivv/CC-IVV-00-FUENTES.md`](../05-validacion/ivv/CC-IVV-00-FUENTES.md) y [`TOOL_SOURCES.md`](TOOL_SOURCES.md). La autorización no implica consulta del texto ni conformidad.
