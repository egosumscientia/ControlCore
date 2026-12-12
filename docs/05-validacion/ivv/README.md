# CC-IVV — Programa de Validación Científica y Tecnológica Internacional

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Estado:** CC-IVV-00 completado documentalmente — pendiente de aprobación

**Línea base:** `ed7a8f94ded0958bf9d51d5b02cba12321f6351f`

**Fecha:** 2026-12-12

---

## 1. Objetivo

Establecer y ejecutar progresivamente una campaña de verificación y validación
matemática, física, algorítmica, computacional, técnica y tecnológica de
ControlCore, con comparadores independientes, evidencia reproducible y
trazabilidad científica.

## 2. Documentos de CC-IVV-00

| Documento | Contenido |
| --- | --- |
| [`CC-IVV-00-PROTOCOLO.md`](CC-IVV-00-PROTOCOLO.md) | Método, evidencia, independencia, tolerancias, clasificación y cierre |
| [`CC-IVV-00-INVENTARIO.md`](CC-IVV-00-INVENTARIO.md) | 103 capacidades inventariadas y su evidencia |
| [`CC-IVV-00-COMPARADORES.md`](CC-IVV-00-COMPARADORES.md) | Herramientas, versiones, licencias, independencia y brechas |
| [`CC-IVV-00-PLAN.md`](CC-IVV-00-PLAN.md) | 19 oleadas, 87 experimentos, presupuesto y riesgos |
| [`CC-IVV-00-FUENTES.md`](CC-IVV-00-FUENTES.md) | Fuentes nuevas y consultas propuestas, no autorizadas |

## 3. Resultado de CC-IVV-00

1. Línea base verificada: `ed7a8f94ded0958bf9d51d5b02cba12321f6351f`,
   `main` local = `origin/main` = GitHub, directorio limpio al inicio.
2. Inventario de 103 capacidades en 16 dominios, con referencia a 151 filas del
   Fundamento IV (108 A, 11 E, 32 F) y a los 25 hallazgos de CC-RMC-00.
3. Siete familias y 16 variantes de máquinas inventariadas.
4. Nueve herramientas científicas verificadas o identificadas; dos
   comparadores de protocolo propuestos.
5. Plan de 19 oleadas y 87 experimentos con métricas, tolerancias y criterios.
6. Brechas declaradas: 11 filas E, datos de fabricante, HIL, térmica, EMC,
   PROFINET completo y seguridad funcional.
7. Tres defectos P0 de CC-RMC abiertos (RMC-F01, RMC-F02, RMC-F03): bloquean
   HIL y cualquier afirmación de seguridad hasta corrección autorizada.
8. Sin ejecución de experimentos, sin modificaciones de código y sin
   declaraciones de conformidad.

## 4. Estado de evidencia

| Nivel | Disponibilidad |
| --- | --- |
| E1 inspección | Sí |
| E2 pruebas ejecutadas | Sí, línea base |
| E3 simulación determinista | Sí, línea base |
| E4 HIL | No |
| E5 ensayo físico | No |
| E6 operación industrial | No |

La campaña no reutiliza E1 como si fuera E2/E3. La simulación no se presenta
como medición física.

## 5. Decisión solicitada

Se solicita a makeAutomatic:

1. Aprobar el cierre de CC-IVV-00.
2. Aprobar el protocolo, el inventario, la matriz de comparadores y el plan.
3. Decidir sobre las fuentes nuevas y las consultas propuestas.
4. Autorizar o rechazar el inicio de CC-IVV-01.
5. Mantener bloqueadas las actividades físicas, AWS, compras y energización.

Sin aprobación expresa, no se inicia CC-IVV-01.

## 6. Lo que no se declara

- No se declara que ControlCore sea seguro, conforme, certificable o apto para
  uso industrial.
- No se declara validación experimental, HIL, EMC, térmica ni de seguridad
  funcional.
- No se declara conformidad IEC/ISO/IEEE, PL/SIL ni aval universitario.
- No se declara que los 87 experimentos hayan sido ejecutados.
- No se declara que las tolerancias propuestas sean definitivas sin el
  pre-registro de cada experimento.
