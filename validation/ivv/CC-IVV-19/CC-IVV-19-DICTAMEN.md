> **Actualización CC-IVV-20:** las tres NC-B fueron revalidadas con la métrica de régimen de 200 ms y `IVV-11-05` se resolvió con una sonda aislada. Dictamen actualizado: [`../CC-IVV-20/CC-IVV-20-DICTAMEN.md`](../CC-IVV-20/CC-IVV-20-DICTAMEN.md). Este documento conserva el estado original de CC-IVV-19.

# CC-IVV — Dictamen científico consolidado

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Línea base:** `8b09027188b020512a139729947c12cad74de74a`

**Estado:** Ejecución completa de CC-IVV-01–19; pendiente de aceptación de makeAutomatic

## 1. Cobertura

- Experimentos planificados: 91.
- Experimentos 01–18 ejecutados: 87.
- Registros de auditoría 19: 4.
- Faltantes: 0.
- Capacidades inventariadas: 103.
- Con experimento: 100.
- Bloqueadas/parciales: 3 (SEN-05, FW-04, COM-04).

## 2. Resultados (01–18)

- Conformes: 83.
- No conformes: 3 NC-B.
- Bloqueados: 1.
- Informativos: 0.
- No aplicables: 0.

La auditoría 19 añade cuatro registros; el total planificado es 91.

No conformidades:

- `IVV-05-06`: {"position_rad": 17.476926, "position_ref_rad": 18.849555921538755, "E": 1.3830333806604864, "speed_rpm": 97.299589}
- `IVV-06-01`: {"variants": 16, "conforming": 14, "failures": ["stepper/hybrid", "stepper/permanent_magnet"]}
- `IVV-11-06`: {"families": 4, "failures": ["stepper/hybrid"]}

Bloqueos:

- `IVV-11-05`: Requiere sonda C++ o API específica; se bloquea sin ampliar alcance.

## 3. Lectura de las no conformidades

Las tres NC-B corresponden al mismo fenómeno: el paso a paso híbrido y de imán permanente reporta 97,3 rpm con referencia de 60 rpm, mientras la posición media es compatible con una velocidad cercana a 60 rpm. La causa probable es la estimación/telemetría de velocidad, no el movimiento; no se corrigió código. Las variantes de reluctancia variable y el SRM cumplen.

## 4. Seis fundamentos

| Fundamento | Evidencia |
| --- | --- |
| I Corrección | 83 C y 3 NC-B en 01–18; suites C++/API/UI |
| II Eficiencia | p95 de avance 0,97 ms; snapshot 4,3 µs; RSS 18,4 MB |
| III Arquitectura | Separación y contratos conservados; sin cambios de código |
| IV Ciencia | 91 experimentos; comparadores mpmath/SciPy/python-control/ngspice/motulator |
| V Integridad | 60 archivos verificados; 0 discrepancias SHA-256 |
| VI Seguridad | Suites de protección, firmware, fallas y estados sin fallos |

## 5. Recursos

- Artefactos: 98 archivos, 5.7 MB.
- Ventana de ejecución registrada: 2026-12-12T15:08:42Z a 2026-12-12T15:37:36Z.
- Presupuesto: 42,5 h/4,2 GB; no agotado.

## 6. Límites

- Sin validación experimental, HIL, EMC, térmica ni seguridad funcional.
- Sin conformidad IEC/ISO/IEEE, PL/SIL ni aptitud industrial.
- PROFINET, SCL, sensores/observadores no expuestos y datos de fabricante permanecen bloqueados.
- El white paper definitivo no se elabora hasta la aceptación de este dictamen.
