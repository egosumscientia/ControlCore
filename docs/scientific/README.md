# Biblioteca científica ControlCore

**Autoridad:** makeAutomatic. **Estado:** biblioteca inicial autorizada; no implica contraste bibliográfico completo.

Esta carpeta contiene la política científica permanente, el catálogo de fuentes autorizadas, las fichas de fuentes, la trazabilidad hacia la matriz del Fundamento IV y las discrepancias conocidas. Ninguna formulación, ecuación, hipótesis, algoritmo o decisión científica puede sustentarse en una fuente ausente de `AUTHORIZED_SOURCES.md` o en conocimiento interno del agente.

## Contenido

- [`POLICY.md`](POLICY.md): reglas obligatorias y procedimiento de autorización.
- [`AUTHORIZED_SOURCES.md`](AUTHORIZED_SOURCES.md): catálogo oficial con estado de verificación y acceso.
- [`references.bib`](references.bib): metadatos BibTeX; las entradas sin ISBN/DOI verificado no deben citarse como edición confirmada.
- [`FOUNDATIONS.md`](FOUNDATIONS.md): fundamentos por dominio y fuentes que los respaldan.
- [`TRACEABILITY.md`](TRACEABILITY.md): mapa de las 109 entradas y 42 hallazgos de la matriz a fuentes autorizadas.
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
| Consultada | El contenido fue leído y se citó sección/ecuación. **Ninguna fila de la matriz alcanza este estado en IV-D.1.** |

## Regla de incorporación

Una fuente nueva sólo entra por autorización expresa de makeAutomatic. El agente puede proponerla con metadatos, DOI/ISBN, URL, licencia y justificación; no puede usarla antes de la aprobación. Las obras protegidas se enlazan, no se copian.
