# CC-IVV — Evidencia de ejecución

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Línea base:** `8b09027188b020512a139729947c12cad74de74a`

**Estado:** CC-IVV-01–19 ejecutados; dictamen pendiente de aceptación

## Resultado

- 91 experimentos planificados; 87 ejecutados en 01–18 y 4 registros de auditoría 19.
- 83 conformes, 3 NC-B y 1 bloqueado en 01–18.
- 100 capacidades con experimento; 3 bloqueadas/parciales (SEN-05, FW-04, COM-04).
- Evidencia: 5,7 MB; ventana 2026-12-12 15:08–15:37 UTC.
- Dictamen: [`CC-IVV-19/CC-IVV-19-DICTAMEN.md`](CC-IVV-19/CC-IVV-19-DICTAMEN.md).

## Oleadas

| Oleada | Dominio | Informe |
| --- | --- | --- |
| 01 | Álgebra y transformaciones | [CC-IVV-01](CC-IVV-01/informe.md) |
| 02 | Métodos numéricos | [CC-IVV-02](CC-IVV-02/informe.md) |
| 03 | Circuitos y energía | [CC-IVV-03](CC-IVV-03/informe.md) |
| 04 | Mecánica, cargas y térmica | [CC-IVV-04](CC-IVV-04/informe.md) |
| 05 | Modelos electromagnéticos | [CC-IVV-05](CC-IVV-05/informe.md) |
| 06 | Familias y variantes | [CC-IVV-06](CC-IVV-06/informe.md) |
| 07 | Electrónica de potencia | [CC-IVV-07](CC-IVV-07/informe.md) |
| 08 | PWM y modulación | [CC-IVV-08](CC-IVV-08/informe.md) |
| 09 | Envolventes operativas | [CC-IVV-09](CC-IVV-09/informe.md) |
| 10 | Reguladores y sintonización | [CC-IVV-10](CC-IVV-10/informe.md) |
| 11 | Control vectorial | [CC-IVV-11](CC-IVV-11/informe.md) |
| 12 | MTPA y optimización | [CC-IVV-12](CC-IVV-12/informe.md) |
| 13 | Saturación y anti-windup | [CC-IVV-13](CC-IVV-13/informe.md) |
| 14 | Estabilidad y robustez | [CC-IVV-14](CC-IVV-14/informe.md) |
| 15 | Transitorios y frenado | [CC-IVV-15](CC-IVV-15/informe.md) |
| 16 | Protecciones y fallas | [CC-IVV-16](CC-IVV-16/informe.md) |
| 17 | Ingeniería y proyectos | [CC-IVV-17](CC-IVV-17/informe.md) |
| 18 | Precisión y eficiencia | [CC-IVV-18](CC-IVV-18/informe.md) |
| 19 | Auditoría y dictamen | [CC-IVV-19](CC-IVV-19/informe.md) |

Cada oleada conserva `resultados.json`, `crudo/` y `manifiesto.sha256`. No se
declara validación experimental, HIL, conformidad normativa, PL/SIL ni aptitud
industrial.

## CC-IVV-20 — Cierre de discrepancias

- Las tres NC-B (`IVV-05-06`, `IVV-06-01`, `IVV-11-06`) se debían a comparar
  velocidad instantánea contra una tolerancia de régimen. La media de 200 ms y
  la posición cumplen; se revalidaron con la métrica original y pasan a C.
- `IVV-11-05` se resolvió con una sonda C++ aislada del observador back-EMF:
  error de ángulo 0,0087 rad y de velocidad 0,4895 rad/s.
- Octave 11.3.0 + control 4.3.0 reprodujo los márgenes de python-control.
  OpenModelica no se usó por ausencia de una brecha que lo requiriera.
- Dictamen actualizado: [`CC-IVV-20/CC-IVV-20-DICTAMEN.md`](CC-IVV-20/CC-IVV-20-DICTAMEN.md).

## White paper científico v1.0

La publicación institucional que consolida la campaña está en
[`docs/white-paper/ControlCore-White-Paper-ES.pdf`](../../docs/white-paper/ControlCore-White-Paper-ES.pdf),
con fuente reproducible, registro de verificación y manifiesto SHA-256 en
[`docs/white-paper/`](../../docs/white-paper/).
