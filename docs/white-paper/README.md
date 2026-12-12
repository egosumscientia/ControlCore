# ControlCore — White paper científico y tecnológico

**Empresa:** makeAutomatic
**Documento:** ControlCore — Fundamentos científicos, modelado electromecánico, control de accionamientos industriales y validación computacional independiente
**Versión:** 1.3.1
**Año:** 2026
**Línea base:** `50b4f6031629e6b98f3a2eaee4465b02acfe7032`

## Entregables

| Archivo | Contenido |
| --- | --- |
| [`ControlCore-White-Paper-ES.pdf`](ControlCore-White-Paper-ES.pdf) | Publicación institucional, 41 páginas |
| [`fuentes/generar.py`](fuentes/generar.py) | Fuente reproducible del documento |
| [`fuentes/requirements.txt`](fuentes/requirements.txt) | Dependencias de generación |
| [`VERIFICACION.md`](VERIFICACION.md) | Registro de verificación científica, bibliográfica y editorial |
| [`CC-WP-V131.md`](CC-WP-V131.md) | Corrección editorial WP13-01–03 de la versión 1.3.1 |
| [`CC-WP-V13.md`](CC-WP-V13.md) | Resolución de los ocho hallazgos WP12-01–08 |
| [`CC-WP-V12.md`](CC-WP-V12.md) | Registro de cambios de la versión 1.2 |
| [`CC-WP-01-21.md`](CC-WP-01-21.md) | Resolución individual de los 21 hallazgos de la revisión v1.0 |
| [`manifiesto.sha256`](manifiesto.sha256) | Huellas SHA-256 de los entregables |

## Contenido

El documento desarrolla los fundamentos de álgebra Clarke/Park, circuitos y electrónica de potencia, mecánica, térmica, siete familias y 16 variantes de máquinas, PWM, integración numérica, control PI/PID, FOC, MTPA, anti-windup, estabilidad, observadores, protecciones, dimensionamiento y multieje. Incluye 43 ecuaciones numeradas, ocho figuras, 35 tablas y 35 referencias. La versión 1.3.1 corrige la portada (41 C + 1 C*), la aritmética de manifiestos y la conservación de las corridas diagnósticas; mantiene la resolución de los ocho hallazgos WP12-01–08.

La evidencia consolidada es 133 registros: 91 históricos y 42 directos, sin doble contabilización. De los 42 directos, 41 son estrictos y CC21-2-03 es conforme con salvedad metodológica por el horizonte de asentamiento del motor DC serie. Treinta y dos contrastes ejecutan una biblioteca externa y diez usan una referencia analítica o una implementación independiente en Python. El margen máximo histórico es 0,583 y el directo 0,947. La integridad se verifica con 29 manifiestos SHA-256, 152 entradas, 24 entradas redundantes y 128 archivos únicos. No se modificó código funcional.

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
