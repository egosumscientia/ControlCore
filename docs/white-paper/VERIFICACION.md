# Verificación del white paper — versión 1.1

**Documento:** `ControlCore-White-Paper-ES.pdf` v1.1
**Fecha:** 2026-12-12
**Línea base:** `6e696f5d1317552b1904dd7033ff24d89a883184`

## 1. Verificación editorial y visual

| Comprobación | Resultado |
| --- | --- |
| Portada azul marino, acentos dorados, tipografía serif e identificación institucional | Verificada |
| Cuatro indicadores científicos en portada | 103, 100, 91/91, 73 |
| Páginas del PDF | 36 |
| Índice paginado | Verificado contra las páginas reales |
| Marcadores PDF | 28 |
| Enlaces internos y externos | 63 anotaciones de enlace |
| Ecuaciones numeradas | 43 |
| Figuras | 8 |
| Tablas | 32 (22 principales y 10 de anexos) |
| Referencias bibliográficas | 35, etiquetadas C/T/N/H |
| Encabezados y pies institucionales | Verificados |
| Copyright | Presente en portada y pies |
| Contenido recortado | Corregido tras revisión de hojas de contacto de las 36 páginas y muestras a 100–110 dpi |

La revisión visual se realizó sobre hojas de contacto de las 36 páginas y muestras de portada, índice, fundamentos, tablas, anexos y última página. Se corrigieron los recortes detectados en tablas, la separación del índice y el ancho de la columna de identificadores del Anexo D.

## 2. Verificación científica y numérica

| Indicador | Valor |
| --- | --- |
| Capacidades inventariadas | 103 |
| Capacidades con experimento directo | 100 |
| Registros planificados | 91 |
| Registros conformes tras revalidación | 91/91 |
| Contrastes externos de la formulación | 35 (26 matemáticos/numéricos, 8 físicos, 1 integridad) |
| Verificaciones de salida de ControlCore | 32 |
| Controles analíticos | 25 |
| Pruebas funcionales o sondas | 14 |
| Controles numéricos o invariantes | 13 |
| Auditorías | 4 |
| Margen normalizado máximo corregido | 0,583 |
| Manifiestos SHA-256 | 73 archivos, 0 discrepancias |
| Hallazgos CC-WP-01–21 resueltos | 21/21 |
| Modificaciones al código funcional | 0 |
| Capacidades delimitadas | SEN-05, FW-04, COM-04 |

Las tres NC-B originales (IVV-05-06, IVV-06-01, IVV-11-06) se explican por el uso de velocidad instantánea frente a la tolerancia de régimen. La media de 200 ms es 60,000 rpm; la derivada de posición es 59,580 rpm. La revalidación aplica la métrica pre-registrada. Los resultados originales se conservan. La resolución individual de los 21 hallazgos está en `CC-WP-01-21.md`.

## 3. Verificación bibliográfica

- Las fuentes teóricas se citan por autor, edición y sección cuando la cadena de contraste lo permite.
- Las obras comerciales sin texto accesible no se presentan como consultadas.
- Las normas IEC/ISO se mantienen como familias de referencia; no se declara conformidad.
- Las herramientas se citan por su documentación oficial y versión verificada.
- motulator 0.30.0 se verificó pero no produjo resultados directos; OpenModelica no se utilizó.
- No se inventaron referencias, DOI, ISBN, resultados ni avales institucionales.

## 4. Verificación de integridad

| Comprobación | Resultado |
| --- | --- |
| Frases de aprobación, borrador o revisión humana | Ausentes |
| Referencias a agentes de IA o prompts | Ausentes |
| Secretos o credenciales | Ausentes |
| Metadatos PDF | Título, autor, asunto y palabras clave verificados |
| Manifiesto SHA-256 | Generado sobre PDF, fuente, requisitos, README y este registro |

## 5. Límites declarados

El documento no declara validación experimental, HIL, EMC, térmica, seguridad funcional, certificación, acreditación, conformidad IEC/ISO/IEEE, PL/SIL, aval universitario ni aptitud industrial. No se atribuye revisión científica humana externa. Las capacidades SEN-05, FW-04 y COM-04 permanecen delimitadas por acceso físico o normativo.
