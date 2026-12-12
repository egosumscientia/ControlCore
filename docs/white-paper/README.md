# ControlCore — White paper científico y tecnológico

**Empresa:** makeAutomatic
**Documento:** ControlCore — Fundamentos científicos, modelado electromecánico, control de accionamientos industriales y validación computacional independiente
**Versión:** 1.2
**Año:** 2026
**Línea base:** `ebab882f93abd11afdbfc27b5e0de88d8a132bf7`

## Entregables

| Archivo | Contenido |
| --- | --- |
| [`ControlCore-White-Paper-ES.pdf`](ControlCore-White-Paper-ES.pdf) | Publicación institucional, 40 páginas |
| [`fuentes/generar.py`](fuentes/generar.py) | Fuente reproducible del documento |
| [`fuentes/requirements.txt`](fuentes/requirements.txt) | Dependencias de generación |
| [`VERIFICACION.md`](VERIFICACION.md) | Registro de verificación científica, bibliográfica y editorial |
| [`CC-WP-V12.md`](CC-WP-V12.md) | Registro de cambios de la versión 1.2 |
| [`CC-WP-01-21.md`](CC-WP-01-21.md) | Resolución individual de los 21 hallazgos de la revisión v1.0 |
| [`manifiesto.sha256`](manifiesto.sha256) | Huellas SHA-256 de los entregables |

## Contenido

El documento desarrolla los fundamentos de álgebra Clarke/Park, circuitos y electrónica de potencia, mecánica, térmica, siete familias y 16 variantes de máquinas, PWM, integración numérica, control PI/PID, FOC, MTPA, anti-windup, estabilidad, observadores, protecciones, dimensionamiento y multieje. Incluye 43 ecuaciones numeradas, ocho figuras, 35 tablas y 35 referencias. La versión 1.2 incorpora los 42 contrastes directos de CC-IVV-21 y resuelve las incidencias residuales de la 1.1.

La evidencia consolidada es 133 registros: 91 históricos y 42 directos, sin doble contabilización. Los 42 directos comparan el código productivo con bibliotecas o referencias independientes; 32 ejecutan una biblioteca externa y 10 usan una referencia analítica o una implementación independiente en Python. El margen máximo histórico es 0,583 y el directo 0,947. Las tres NC-B se revalidaron con la métrica de régimen pre-registrada y el bloqueo IVV-11-05 se resolvió con una sonda C++ aislada. No se modificó código funcional.

## Generación

Desde la raíz del repositorio:

```sh
.venv/bin/python docs/white-paper/fuentes/generar.py
```

El generador usa ReportLab 4.4.4 y pypdf 6.4.0. Construye el PDF en dos pasadas: la primera fija la paginación con un índice de una página; la segunda inserta el índice estático con los números de página verificados. No requiere red, servicios externos ni operaciones AWS.

Las figuras y tablas se generan a partir de `validation/ivv/`, `docs/05-validacion/ivv/` y `docs/scientific/`. Los datos originales no se reejecutan.

## Alcance

El documento es una publicación científica institucional. No declara certificación, acreditación, conformidad IEC/ISO/IEEE, PL/SIL, aval universitario ni aptitud industrial. Las capacidades SEN-05 (calibración experimental), FW-04 (HIL físico) y COM-04 (conformidad PROFINET) permanecen delimitadas por acceso físico o normativo.

© makeAutomatic. Todos los derechos reservados.
