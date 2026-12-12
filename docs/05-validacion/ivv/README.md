# CC-IVV — Programa de Validación Científica y Tecnológica Internacional

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Estado:** CC-IVV-00 y CC-IVV-00.1 completados documentalmente — pendientes de aprobación

**Línea base de CC-IVV-00:** `ed7a8f94ded0958bf9d51d5b02cba12321f6351f`

**Línea base de CC-IVV-00.1:** `c9e9f312d2b2ef53e5954a5ee20c8a4f7132fc1c`

**Fecha:** 2026-12-12

---

## 1. Objetivo

Establecer y ejecutar progresivamente una campaña de verificación y validación
matemática, física, algorítmica, computacional, técnica y tecnológica de
ControlCore, con comparadores independientes, evidencia reproducible y
trazabilidad científica.

## 2. Documentos

| Documento | Contenido |
| --- | --- |
| [`CC-IVV-00-PROTOCOLO.md`](CC-IVV-00-PROTOCOLO.md) | Método, evidencia, independencia, tolerancias, clasificación y cierre |
| [`CC-IVV-00-INVENTARIO.md`](CC-IVV-00-INVENTARIO.md) | 103 capacidades inventariadas y su evidencia |
| [`CC-IVV-00-COMPARADORES.md`](CC-IVV-00-COMPARADORES.md) | Herramientas, versiones, licencias, independencia y brechas |
| [`CC-IVV-00-PLAN.md`](CC-IVV-00-PLAN.md) | 19 oleadas, 91 experimentos, presupuesto y riesgos |
| [`CC-IVV-00-FUENTES.md`](CC-IVV-00-FUENTES.md) | Fuentes y documentación de comparadores |
| [`CC-IVV-00.1-VERIFICACION-RMC.md`](CC-IVV-00.1-VERIFICACION-RMC.md) | Vigencia de RMC-F01/F02/F03 y refinamientos posteriores |
| [`CC-IVV-00.1-TOLERANCIAS.md`](CC-IVV-00.1-TOLERANCIAS.md) | Tolerancias por experimento, normalización, convergencia e incertidumbre |
| [`CC-IVV-00.1-TRAZABILIDAD.md`](CC-IVV-00.1-TRAZABILIDAD.md) | Matriz individual de las 103 capacidades hacia los 91 experimentos |

## 3. Resultado de CC-IVV-00 y CC-IVV-00.1

1. Línea base de 00.1: `c9e9f31`; `main` local = `origin/main` = GitHub,
   directorio limpio al inicio.
2. Inventario de 103 capacidades en 16 dominios, con referencia a 151 filas del
   Fundamento IV (108 A, 11 E, 32 F) y a los 25 hallazgos de CC-RMC-00.
3. Siete familias y 16 variantes de máquinas inventariadas.
4. RMC-F01, RMC-F02 y RMC-F03 verificados resueltos por RMC-R01/R02/R03, con
   pruebas focalizadas; se retira la precondición P0 y se conserva la regresión
   en CC-IVV-13/16.
5. Independencia separada en numérica (N), de implementación (I) y de modelo
   físico (M); evidencia separada en E3-S interna, E3-C externa y E4–E6
   experimentales.
6. Tolerancias por experimento con criterio combinado `atol+rtol·|ref|`, NRMS,
   convergencia de tres niveles e incertidumbre con banda de guarda.
7. Trazabilidad 103/103; cuatro omisiones cerradas con IVV-16-06, IVV-17-06,
   IVV-18-06 e IVV-11-06; total 91 experimentos.
8. Presupuesto reducido a 42,5 h de CPU y 4,2 GB, sin recortar cobertura.
9. Cuatro fuentes nuevas incorporadas previa verificación y categoría `TOOL-*`;
   no se adquirieron documentos ni licencias.
10. Sin ejecución de experimentos, sin modificaciones de código y sin
    declaraciones de conformidad.

## 4. Estado de evidencia

| Nivel | Disponibilidad |
| --- | --- |
| E1 inspección | Sí |
| E2 pruebas ejecutadas | Sí, línea base |
| E3-S simulación interna | Sí, línea base |
| E3-C contraste externo | No; objetivo de CC-IVV |
| E4 HIL | No |
| E5 ensayo físico | No |
| E6 operación industrial | No |

La campaña no reutiliza E1 como E2/E3-S ni E3-S como E3-C. La simulación no se
presenta como medición física.

## 5. Decisión solicitada

Se solicita a makeAutomatic:

1. Aprobar el cierre de CC-IVV-00.1 y el plan revisado.
2. Aprobar las tolerancias, la trazabilidad y la verificación de F01–F03.
3. Confirmar las fuentes incorporadas y la categoría `TOOL-*`.
4. Autorizar o rechazar el inicio de CC-IVV-01.
5. Mantener bloqueadas las actividades físicas, AWS, compras y energización.

Sin aprobación expresa, no se inicia CC-IVV-01.

## 6. Lo que no se declara

- No se declara que ControlCore sea seguro, conforme, certificable o apto para
  uso industrial.
- No se declara validación experimental, HIL, EMC, térmica ni de seguridad
  funcional.
- No se declara conformidad IEC/ISO/IEEE, PL/SIL ni aval universitario.
- No se declara que los 91 experimentos hayan sido ejecutados.
- No se declara que las tolerancias sean resultados; son límites pre-registrados.

## 7. Ejecución CC-IVV-01–19 (2026-12-12)

La campaña fue ejecutada con comparadores independientes y evidencia en
`validation/ivv/`.

- Experimentos planificados: 91.
- Experimentos 01–18 ejecutados: 87; registros de auditoría 19: 4.
- Resultados 01–18: 83 conformes, 3 NC-B, 1 bloqueado.
- Capacidades: 100 con experimento, 3 bloqueadas/parciales (SEN-05, FW-04, COM-04).
- No conformidades: `IVV-05-06`, `IVV-06-01` e `IVV-11-06`, todas asociadas al
  paso a paso híbrido/PM: reporta 97,3 rpm con referencia de 60 rpm, mientras la
  posición media es compatible con ~60 rpm. No se modificó código.
- Bloqueo: `IVV-11-05` (observadores/sensorless no expuestos en FamilyRuntime).
- Artefactos: 98 archivos, 5,7 MB; ventana registrada 15:08–15:37 UTC.
- Presupuesto: 42,5 h/4,2 GB no agotado; no se instrumentó CPU por oleada.
- Dictamen: [`CC-IVV-19-DICTAMEN.md`](../../../validation/ivv/CC-IVV-19/CC-IVV-19-DICTAMEN.md).

No se declara validación experimental, HIL, conformidad normativa, PL/SIL ni
aptitud industrial. El white paper definitivo no se elabora hasta la aceptación
del dictamen.

## 8. CC-IVV-20 — Cierre de discrepancias

La campaña de cierre revalidó las tres NC-B con la media de régimen de 200 ms
pre-registrada y resolvió `IVV-11-05` con una sonda C++ aislada del observador
back-EMF. Resultado: 91/91 experimentos conformes; 3 capacidades permanecen
bloqueadas/parciales por acceso físico o normativo (SEN-05, FW-04, COM-04).
Octave 11.3.0 + control 4.3.0 confirmó los márgenes de python-control;
OpenModelica no fue necesario. Dictamen actualizado:
[`CC-IVV-20-DICTAMEN.md`](../../../validation/ivv/CC-IVV-20/CC-IVV-20-DICTAMEN.md).

## 9. White paper científico v1.0

La publicación institucional definitiva consolida los fundamentos, la campaña
CC-IVV, el benchmarking, el rendimiento y los seis fundamentos:
[`ControlCore-White-Paper-ES.pdf`](../../../docs/white-paper/ControlCore-White-Paper-ES.pdf).
La fuente reproducible, el registro de verificación y el manifiesto están en
[`docs/white-paper/`](../../../docs/white-paper/).
