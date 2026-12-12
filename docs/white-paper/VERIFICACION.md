# Verificación del white paper — versión 1.2

**Documento:** `ControlCore-White-Paper-ES.pdf` v1.2
**Fecha:** 2026-12-12
**Línea base:** `ebab882f93abd11afdbfc27b5e0de88d8a132bf7`

## 1. Verificación editorial y visual

| Comprobación | Resultado |
| --- | --- |
| Portada azul marino, acentos dorados, tipografía serif e identificación institucional | Verificada |
| Cuatro indicadores científicos en portada | 103, 100, 133, 42/42 |
| Páginas del PDF | 40 |
| Índice paginado | Verificado contra las páginas reales |
| Marcadores PDF | 28 |
| Enlaces internos y externos | 63 anotaciones; 24 URI |
| Ecuaciones numeradas | 43 |
| Figuras | 8 |
| Tablas | 35 (22 principales y 13 de anexos) |
| Referencias bibliográficas | 35, etiquetadas C/T/N/H |
| Encabezados y pies institucionales | Verificados |
| Copyright | Presente en portada y pies |
| Resumen científico | Ocupa una sola página; sin página casi vacía |
| Figura 3 | Leyenda corregida: 35 contrastes de formulación frente a 42 directos |
| Figura 6 | Eje 0–30 y etiquetas sin solapamiento |
| Figura 7 | Etiquetas del eje y en formato 1e−7 |
| IVV-19-03 | Fragmento truncado eliminado; frase completa |
| Glifos | Signo menos en superíndices y flechas verificados |
| Contenido recortado | Sin recortes ni solapamientos en las 40 páginas |

La revisión visual se realizó sobre las 40 páginas renderizadas y muestras de
portada, índice, metodología, resultados, benchmarking, tablas de anexos y
última página. Se corrigieron la página casi vacía del resumen, la leyenda de
la Figura 3, la escala de la Figura 6, las etiquetas de la Figura 7 y el ancho
de la Tabla D.3.

## 2. Verificación científica y numérica

| Indicador | Valor |
| --- | --- |
| Capacidades inventariadas | 103 |
| Capacidades con experimento directo | 100 |
| Registros históricos CC-IVV | 91 |
| Contrastes directos CC-IVV-21 | 42 |
| Registros consolidados | 133 (91 + 42) |
| Conformidad CC-IVV-21 | 42/42 |
| Contrastes que ejecutan biblioteca externa | 32 |
| Referencias analíticas o independientes en Python | 10 |
| Contraste con motulator | 5 experimentos |
| Contraste con ngspice | 3 experimentos |
| Contraste con Octave | 5 experimentos |
| Contraste con python-control | 1 experimento |
| Contraste con SciPy | 10 experimentos |
| Contraste con mpmath | 8 experimentos |
| Margen normalizado máximo histórico | 0,583 |
| Margen normalizado máximo CC-IVV-21 | 0,947 (CC21-6-04) |
| Manifiestos | 73 históricos + 8 de oleada CC-IVV-21 + 1 global |
| Modificaciones al código funcional | 0 |
| Capacidades delimitadas | SEN-05, FW-04, COM-04 |

Los 42 contrastes directos comparan el código productivo con referencias
independientes. Treinta y dos ejecutan una biblioteca externa; diez usan una
referencia analítica o una implementación independiente en Python. No se
presentan los 133 registros como 133 contrastes internacionales independientes.

El error angular del observador back-EMF fue 0,008260 rad frente a una
tolerancia de 0,5° (0,008727 rad), margen 0,947. Los radios espectrales de
CC21-6-06 fueron 0,9753, 0,9512, 0,8825 y 0,7788 para 0,1, 0,2, 0,5 y 1 ms.
El radio 1,00000000001 de IVV-10-02 corresponde al polo z=1 del integrador en
la matriz PI+planta+retardo a 1 ms; son sistemas distintos y no se atribuye
estabilidad asintótica a ningún radio igual o superior a uno.

## 3. Verificación bibliográfica

- Las fuentes teóricas se citan por autor, edición y sección cuando la cadena
  de contraste lo permite.
- Las obras comerciales sin texto accesible no se presentan como consultadas.
- Las normas IEC/ISO se mantienen como familias de referencia; no se declara
  conformidad.
- Las herramientas se citan por su documentación oficial y versión verificada.
- motulator 0.30.0 se ejecutó en cinco experimentos de PMSM e inducción; no se
  presenta como un accionamiento completo.
- OpenModelica no se utilizó y no se le atribuye ningún resultado.
- No se inventaron referencias, DOI, ISBN, resultados ni avales institucionales.

## 4. Verificación de integridad

| Comprobación | Resultado |
| --- | --- |
| Frases de aprobación, borrador o revisión humana | Ausentes |
| Referencias a agentes de IA o prompts | Ausentes |
| Secretos o credenciales | Ausentes |
| Metadatos PDF | Título, autor, asunto y palabras clave verificados |
| Manifiesto SHA-256 | Generado sobre PDF, fuente, requisitos, README, VERIFICACION, CC-WP-V12 y CC-WP-01-21 |

## 5. Límites declarados

El documento no declara validación experimental, HIL, EMC, térmica, seguridad
funcional, certificación, acreditación, conformidad IEC/ISO/IEEE, PL/SIL, aval
universitario ni aptitud industrial. No se atribuye revisión científica humana
externa. Las capacidades SEN-05, FW-04 y COM-04 permanecen delimitadas por
acceso físico o normativo. Las variantes DC shunt, inducción de rotor bobinado,
paso a paso PM, paso a paso VR y SRM de mapa tabulado se declaran informativas
y no se extrapola su conformidad.
