# CC-WP-V13 — Resolución de los ocho hallazgos WP12-01–08

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Documento:** White paper científico y tecnológico, versión 1.3

**Línea base:** `2f240ec43bd0cc06af8b4edf8a8b9a89fc1bc610`

**Fecha:** 2026-12-12

---

## 1. WP12-01 — Motor DC serie e integridad metodológica

Las corridas de 2 s y 30 s fueron diagnósticas: no alcanzaron el régimen
permanente. En la de 30 s los márgenes fueron 8,7 en corriente y 10,2 en
velocidad. La linealización en el punto de operación (i=0,42639 A;
ω=484,40 rad/s; R=1,5 Ω; L=0,104 H; K<sub>e</sub>=K<sub>t</sub>=0,055;
J=0,001 kg·m²) da el polo lento λ=−0,03909 s⁻¹, τ=25,58 s. Los horizontes de
2 s y 30 s equivalen a 0,08τ y 1,17τ; 300 s equivalen a 11,7τ y dejan un
residuo e⁻¹¹·⁷=8,3×10⁻⁶, dentro de P4.

El protocolo no pre-registró el horizonte ni un criterio explícito de
asentamiento. La extensión fue posterior a las corridas diagnósticas y estas
no se conservaron como artefactos separados. Se declara una desviación
metodológica: CC21-2-03 se clasifica **C\*** (conforme con salvedad), la
tolerancia P4 no cambió y el resultado final se conserva. La conformidad
consolidada se expresa como 41 estrictos + 1 con salvedad, no como 42/42 sin
matiz.

## 2. WP12-02 — Utilización efectiva de motulator

Se corrigieron las dos afirmaciones contradictorias:

- Sección 3.5 y Tabla 2: en CC-IVV-01–20 motulator fue una herramienta
  verificada sin contraste directo; en CC-IVV-21 se ejecutó en cinco
  contrastes de PMSM e inducción mediante sus funciones magnéticas.
- Tabla 12 y Anexo E.3: participación de 5 experimentos, sin atribuirle
  accionamientos, controladores o convertidores completos.
- OpenModelica no se ejecutó en ninguna campaña.

## 3. WP12-03 — Atribución incorrecta a SciPy

CC21-7-05 se describe como contraste contra una implementación independiente
en Python, no como ejecución de SciPy. Coincide con la clasificación del
Anexo D.3 y con el conteo de 10 referencias analíticas o independientes.

## 4. WP12-04 — Clasificación de CC21-3-04

La fila D.3 de CC21-3-04 muestra los valores originales: NRMS id
5,0×10⁻¹¹, NRMS iq 1,7×10⁻¹⁰, máximo id 8,9×10⁻¹⁰ y máximo iq
1,9×10⁻⁹, con perfil P3 (1e−9 + 1e−7|r|). No se reconstruyó ningún dato.

## 5. WP12-05 — Margen máximo de mpmath

El valor 0,00268 de CC21-1-06 es el error absoluto máximo, no el margen
normalizado. Con P4 (atol 1e−3, rtol 1e−2) el margen es 0,244; el NRMS es
3,3×10⁻⁴. La Tabla E.3 se corrigió de «m ≤ 1e−3» a «m ≤ 0,25 (NRMS
3,3×10⁻⁴)». El resto de experimentos mpmath tiene márgenes menores.

## 6. WP12-06 — Integridad y manifiestos SHA-256

| Categoría | Valor |
| --- | --- |
| Manifiestos históricos | 20 archivos; 73 entradas |
| Manifiestos de oleada CC-IVV-21 | 8 archivos; 24 entradas |
| Manifiesto global CC-IVV-21 | 1 archivo; 55 entradas |
| Total de manifiestos | 29 archivos |
| Total de entradas | 152 |
| Archivos únicos verificados | 128 (73 históricos + 55 de CC-IVV-21) |
| Artefactos CC-IVV-21 | 56 archivos; 345,4 KiB |

Los 24 artefactos de oleada y los 8 manifiestos de oleada aparecen también
en el manifiesto global: 32 archivos están cubiertos por más de un manifiesto.
El manifiesto global se excluye a sí mismo. No se suma «82»: esa cifra
mezclaba entradas históricas con manifiestos nuevos.

## 7. WP12-07 — Paginación de la Figura 2

La cascada de control y su leyenda se agruparon con `KeepTogether`; ambas
aparecen en la página 12. El párrafo de ciclo de control se movió después de
la figura para no dejar una página semivacía.

## 8. WP12-08 — Consistencia editorial

El estilo H3 tiene `keepWithNext`; «3.5.1 Máquina DC» aparece con su ecuación
en la página 7. Se verificaron referencias cruzadas, índice, marcadores,
enlaces y paginación.

## 9. Verificación final

| Comprobación | Resultado |
| --- | --- |
| Páginas | 41 |
| Ecuaciones numeradas | 43 |
| Figuras | 8 |
| Tablas | 35 |
| Referencias | 35 |
| Marcadores | 28 |
| Enlaces | 63 anotaciones |
| Conformidad CC-IVV-21 | 41 estrictos + 1 con salvedad |
| Modificaciones al código | 0 |
| Frases prohibidas | Ausentes |
| Inspección visual | 41 páginas; sin recortes ni figuras sin leyenda |

## 10. Archivos actualizados

`ControlCore-White-Paper-ES.pdf`, `fuentes/generar.py`, `README.md`,
`VERIFICACION.md`, `manifiesto.sha256` y este registro.
