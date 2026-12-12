# ControlCore — White paper científico y tecnológico

**Empresa:** makeAutomatic
**Documento:** ControlCore — Fundamentos científicos, modelado electromecánico, control de accionamientos industriales y validación computacional independiente
**Versión:** 1.1
**Año:** 2026
**Línea base:** `6e696f5d1317552b1904dd7033ff24d89a883184`

## Entregables

| Archivo | Contenido |
| --- | --- |
| [`ControlCore-White-Paper-ES.pdf`](ControlCore-White-Paper-ES.pdf) | Publicación institucional, 36 páginas |
| [`fuentes/generar.py`](fuentes/generar.py) | Fuente reproducible del documento |
| [`fuentes/requirements.txt`](fuentes/requirements.txt) | Dependencias de generación |
| [`VERIFICACION.md`](VERIFICACION.md) | Registro de verificación científica, bibliográfica y editorial |
| [`CC-WP-01-21.md`](CC-WP-01-21.md) | Resolución individual de los 21 hallazgos de la revisión v1.0 |
| [`manifiesto.sha256`](manifiesto.sha256) | Huellas SHA-256 de los entregables |

## Contenido

El documento desarrolla los fundamentos de álgebra Clarke/Park, circuitos y electrónica de potencia, mecánica, térmica, siete familias y 16 variantes de máquinas, PWM, integración numérica, control PI/PID, FOC, MTPA, anti-windup, estabilidad, observadores, protecciones, dimensionamiento y multieje. Incluye 43 ecuaciones numeradas, ocho figuras, 32 tablas y 35 referencias. La versión 1.1 resuelve los 21 hallazgos CC-WP-01–21.

La evidencia CC-IVV se consolida con 103 capacidades inventariadas, 100 con experimento directo, 91 registros, 35 contrastes externos de la formulación, 25 controles analíticos, 14 pruebas funcionales o sondas, 13 controles numéricos y cuatro auditorías. Treinta y dos registros verifican una salida de ControlCore; no hay un experimento que combine runtime y herramienta externa. El margen normalizado máximo corregido es 0,583. Las tres NC-B iniciales se revalidaron con la métrica de régimen pre-registrada y el bloqueo IVV-11-05 se resolvió con una sonda C++ aislada. No se modificó código funcional.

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
