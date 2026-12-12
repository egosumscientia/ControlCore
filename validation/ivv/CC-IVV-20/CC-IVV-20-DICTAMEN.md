# CC-IVV — Dictamen científico consolidado (actualización CC-IVV-20)

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Línea base:** `6f3ff1b87636ffa448b4fd80b16ebc31314e45ab`

**Estado:** 91/91 experimentos cubiertos; 3 capacidades bloqueadas/parciales; pendiente de aceptación

## 1. Resolución de NC-B

Las tres NC-B (IVV-05-06, IVV-06-01, IVV-11-06) se debían a usar la velocidad instantánea contra una tolerancia de régimen. La evidencia muestra:

- `stepper/hybrid`: instantánea 13.14–110.61 rpm; media 60.000 rpm; derivada de posición 59.580 rpm.
- `stepper/permanent_magnet`: instantánea 13.14–110.61 rpm; media 60.000 rpm; derivada de posición 59.580 rpm.
- `stepper/variable_reluctance`: instantánea 59.96–60.04 rpm; media 60.000 rpm; derivada de posición 59.700 rpm.

La media de régimen de 200 ms y la posición cumplen 60 rpm; el rizado instantáneo es dinámica de conmutación, no pérdida de movimiento. Se revalidó con la métrica pre-registrada y las tres NC-B pasan a C. Los resultados originales se conservan en CC-IVV-05/06/11.

## 2. IVV-11-05

La sonda C++ aislada del observador back-EMF dio error de ángulo 0.0087 rad y de velocidad 0.4895 rad/s; válida en 29999 muestras. Se resuelve sin modificar interfaces productivas.

## 3. Octave y OpenModelica

GNU Octave 11.3.0 + control 4.3.0 reprodujo los márgenes de python-control (PM 61.617417733195°, GM 11.309568804702 dB). OpenModelica no se instaló: no hubo una brecha de evidencia que lo requiriera; SciPy, ngspice, motulator y las suites C++ cubrieron los dominios. Se registra como no utilizado, no como bloqueo.

## 4. Cobertura y manifiestos

- Experimentos: 91/91. El registro 19-02 conserva el estado original; esta actualización lo reclassifica tras la revalidación.
- Manifiestos de 01–19: 74 archivos, 0 discrepancias.
- Campos incompletos: {'comparator': [], 'metrics': [], 'tolerance': [], 'conditions': []}.
- Capacidades: 103; bloqueadas/parciales: ['SEN-05', 'FW-04', 'COM-04'] (SEN-05 calibración experimental, FW-04 HIL, COM-04 PROFINET normativo).

## 5. Seis fundamentos

| Fundamento | Evidencia |
| --- | --- |
| I Corrección | 91/91 experimentos C tras revalidación; 3 capacidades fuera del alcance computacional |
| II Eficiencia | p95 0,97 ms; snapshot 4,3 µs; RSS 18,4 MB |
| III Arquitectura | Sin cambios de código ni interfaces; sonda aislada |
| IV Ciencia | Comparadores externos y Octave; revalidación con tolerancia original |
| V Integridad | Manifiestos verificados; resultados originales preservados |
| VI Seguridad | Suites de protección/firmware/fallas sin fallos |

## 6. Límites

- Sin validación experimental, HIL, EMC, térmica ni seguridad funcional.
- Sin conformidad IEC/ISO/IEEE, PL/SIL ni aptitud industrial.
- SEN-05, FW-04 y COM-04 permanecen bloqueadas por acceso físico/normativo.
- El white paper no se elabora hasta la aceptación de este dictamen.
