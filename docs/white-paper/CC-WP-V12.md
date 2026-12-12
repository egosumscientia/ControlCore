# CC-WP-V12 — Registro de la revisión 1.2

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Documento:** White paper científico y tecnológico, versión 1.2

**Línea base:** `ebab882f93abd11afdbfc27b5e0de88d8a132bf7`

**Fecha:** 2026-12-12

---

## 1. Objetivo

Consolidar en el white paper los resultados de CC-IVV-21, campaña
complementaria de contraste directo entre el código productivo y comparadores
independientes, preservando la estructura, la identidad gráfica y los
resultados históricos de la versión 1.1.

## 2. Cambios científicos

| Cambio | Ubicación | Contenido |
| --- | --- | --- |
| Nueva subsección 7.2 | Sección 7 | Cadena experimental, siete oleadas, 42/42, clasificación exacta de comparadores |
| Tabla 9 | Sección 7 | 91 históricos + 42 directos = 133; márgenes 0,583 / 0,947 |
| Tabla 10 | Sección 7 | Resultados representativos de las siete familias directas |
| Tabla 12 y Figura 6 | Sección 8 | Participación de herramientas histórica + CC-IVV-21 |
| Tabla 15 | Sección 9 | Márgenes directos, observador 0,947, radios discretos |
| Tablas 17 y 18; Anexo G.3 | Sección 10 | Sonda PMSM/inducción/DC: 0,014/0,007/0,014 s; 1,85/1,85/2,02 MB |
| Tabla 21 | Sección 12 | Evidencia de los seis fundamentos actualizada a 133 registros |
| Anexo D.3 | Anexo D | 42 resultados individuales con comparador, métrica, perfil y dictamen |
| Anexo E.3 | Anexo E | Clasificación por herramienta efectivamente ejecutada |
| Anexo B | Anexo B | Trazabilidad de CC-IVV-21 y manifiesto global |

La clasificación verificada es: 32 contrastes ejecutan una biblioteca externa
(5 motulator, 3 ngspice, 5 Octave, 1 python-control, 10 SciPy, 8 mpmath) y 10
usan una referencia analítica o una implementación independiente en Python.
No se atribuye a SciPy ni a mpmath un modelo que no ejecutaron.

## 3. Correcciones residuales de la versión 1.1

| Incidencia | Corrección |
| --- | --- |
| Página casi vacía del resumen | Resumen compactado; ocupa una sola página |
| Leyenda de la Figura 3 | Distingue 35 contrastes de formulación de los 42 directos del producto |
| Fragmento truncado de IVV-19-03 | Resultado reemplazado por una frase completa |
| Tolerancias del paso a paso | Conciliadas con la métrica de régimen de 200 ms y sin reabrir NC-B |
| Glifos faltantes | Signo menos en superíndices y flechas con ArialUnicode |
| Figura 6 | Eje 0–30 y etiquetas sin solapamiento |
| Figura 7 | Etiquetas del eje y en formato 1e−7, sin marcado interpretado |
| Tabla D.3 | Ancho de columnas y exclusión del registro de auditoría |

## 4. Verificación

| Comprobación | Resultado |
| --- | --- |
| Páginas | 40 |
| Ecuaciones numeradas | 43 |
| Figuras | 8 |
| Tablas | 35 (22 principales y 13 de anexos) |
| Referencias | 35 |
| Marcadores PDF | 28 |
| Enlaces | 63 anotaciones |
| Índice paginado | Verificado contra las páginas reales |
| Inspección visual | 40 páginas revisadas; sin recortes, solapamientos ni ecuaciones ilegibles |
| Frases prohibidas | Ausentes |
| Manifiesto SHA-256 | Generado sobre PDF, fuente, requisitos, README, VERIFICACION y este registro |

## 5. Integridad científica

- Los 91 registros históricos no se reejecutaron ni se reetiquetaron.
- Los 42 contrastes directos conservan sus resultados originales y manifiestos.
- No se modificó código funcional: 0 cambios en `include`, `src`, `api` y
  `bindings` respecto de la línea base.
- No se repitieron benchmarks; las mediciones de la sonda se citan de
  CC-IVV-21 y las históricas de CC-IVV-18/B27/CC-PROD.
- No se atribuye ningún resultado a OpenModelica.
- No se declara certificación, acreditación, conformidad IEC/ISO/IEEE, PL/SIL,
  aval universitario ni aptitud industrial.

## 6. Archivos actualizados

`ControlCore-White-Paper-ES.pdf`, `fuentes/generar.py`, `README.md`,
`VERIFICACION.md`, `manifiesto.sha256` y este registro.
