# Verificación del white paper — versión 1.3.1

**Documento:** `ControlCore-White-Paper-ES.pdf` v1.3.1
**Fecha:** 2026-12-12
**Línea base:** `50b4f6031629e6b98f3a2eaee4465b02acfe7032`

## 1. Verificación editorial y visual

| Comprobación | Resultado |
| --- | --- |
| Portada azul marino, acentos dorados, tipografía serif e identificación institucional | Verificada |
| Cuatro indicadores en portada | 103, 100, 133, 42/42; sin línea inferior ni notas |
| Páginas del PDF | 41 |
| Índice paginado | Verificado contra las páginas reales |
| Marcadores PDF | 28 |
| Enlaces internos y externos | 63 anotaciones; 24 URI |
| Ecuaciones numeradas | 43 |
| Figuras | 8 |
| Tablas | 35 (22 principales y 13 de anexos) |
| Referencias bibliográficas | 35, etiquetadas C/T/N/H |
| Encabezados y pies institucionales | Verificados |
| Copyright | Presente en portada y pies |
| Identidad corporativa | «ControlCore by makeAutomatic» en portada; «ControlCore · White paper» en encabezados; sin mayúsculas forzadas |
| Resumen ejecutivo | Ocupa una sola página; sin página casi vacía |
| Figura 2 | Cascada de control y leyenda en la página 12 |
| «3.5.1 Máquina DC» | Encabezado y ecuación en la página 7 |
| Figura 3 | Leyenda distingue 35 contrastes de formulación y 42 directos |
| Figura 6 | Eje 0–30 y etiquetas sin solapamiento |
| Figura 7 | Etiquetas del eje y en formato 1e−7 |
| IVV-19-03 | Fragmento truncado eliminado |
| Glifos | Signo menos en superíndices y flechas verificados |
| Inspección visual | 41 páginas sin recortes, solapamientos ni ecuaciones ilegibles |

## 2. Verificación técnica y numérica

| Indicador | Valor |
| --- | --- |
| Capacidades inventariadas | 103 |
| Capacidades con experimento directo | 100 |
| Registros históricos CC-IVV | 91 |
| Contrastes directos CC-IVV-21 | 42 |
| Conformidad estricta | 41 |
| Conformidad con salvedad | 1 (CC21-2-03) |
| Registros consolidados | 133 (91 + 42) |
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
| Manifiestos SHA-256 | 29 archivos |
| Entradas de verificación | 152 |
| Entradas redundantes | 24 |
| Archivos con cobertura múltiple | 24 artefactos |
| Archivos únicos verificados | 128 |
| Evidencia CC-IVV-21 | 56 archivos; 345,4 KiB |
| Modificaciones al código funcional | 0 |
| Capacidades delimitadas | SEN-05, FW-04, COM-04 |

CC21-2-03 (motor DC serie) se contrastó con la raíz de régimen. El polo lento
linealizado es λ=−0,03909 s⁻¹ (τ=25,58 s); las corridas de 2 s y 30 s fueron
diagnósticas y no estacionarias (márgenes 8,7 y 10,2 en la de 30 s). El
horizonte de 300 s es 11,7τ y deja un residuo 8,3×10⁻⁶, dentro de P4. El
protocolo no pre-registró el horizonte ni un criterio de asentamiento; se
declara desviación metodológica y la fila se clasifica C\*. No se cambió la
tolerancia ni se repitió un experimento conforme.

El error angular del observador back-EMF fue 0,008260 rad frente a 0,5°
(0,008727 rad), margen 0,947. Los radios espectrales de CC21-6-06 fueron
0,9753, 0,9512, 0,8825 y 0,7788 para 0,1, 0,2, 0,5 y 1 ms. El radio
1,00000000001 de IVV-10-02 corresponde al polo z=1 del integrador en la
matriz PI+planta+retardo a 1 ms; son sistemas distintos y no se atribuye
estabilidad asintótica a ningún radio igual o superior a uno.

## 3. Verificación bibliográfica y de atribución

- motulator 0.30.0: verificado en CC-IVV-01–20 sin contraste directo;
  ejecutado en cinco contrastes de PMSM e inducción en CC-IVV-21 mediante sus
  funciones magnéticas. No se le atribuyen accionamientos, controladores ni
  convertidores completos.
- OpenModelica no se utilizó y no se le atribuye ningún resultado.
- CC21-7-05 se identifica como implementación independiente en Python, no como
  ejecución de SciPy.
- CC21-3-04 conserva NRMS id 5,0×10⁻¹¹, NRMS iq 1,7×10⁻¹⁰, máximo id
  8,9×10⁻¹⁰ y máximo iq 1,9×10⁻⁹, perfil P3.
- CC21-1-06 tiene margen 0,244 y NRMS 3,3×10⁻⁴; la Tabla E.3 declara
  m ≤ 0,25 para mpmath.
- Las fuentes teóricas se citan por autor, edición y sección cuando la cadena
  de contraste lo permite. No se inventaron referencias, DOI, ISBN, resultados
  ni avales institucionales.

## 4. Verificación de integridad

| Comprobación | Resultado |
| --- | --- |
| Frases de aprobación, borrador o revisión humana | Ausentes |
| Referencias a agentes de IA o prompts | Ausentes |
| Secretos o credenciales | Ausentes |
| Metadatos PDF | Título, autor, asunto y palabras clave verificados |
| Manifiesto SHA-256 | Generado sobre PDF, fuente, requisitos, README, VERIFICACION, CC-WP-V131, CC-WP-V13, CC-WP-V12 y CC-WP-01-21 |
| Manifiestos de evidencia | 29 archivos; 152 entradas; 24 redundantes; 128 archivos únicos; 0 discrepancias |

## 5. Límites declarados

El documento no declara validación experimental, HIL, EMC, térmica, seguridad
funcional, certificación, acreditación, conformidad IEC/ISO/IEEE, PL/SIL, aval
universitario ni aptitud industrial. No se atribuye revisión humana
externa. Las capacidades SEN-05, FW-04 y COM-04 permanecen delimitadas por
acceso físico o normativo. Las variantes DC shunt, inducción de rotor bobinado,
paso a paso PM, paso a paso VR y SRM de mapa tabulado se declaran informativas
y no se extrapola su conformidad.
