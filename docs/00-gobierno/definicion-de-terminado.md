# Definición de terminado — ControlCore

**Versión:** 1.1 · **Estado:** Aprobado — resumen normativo canónico · **Fecha:** 2026-12-07
**Aprobación:** DEC-GOB-009; actualización por instrucción de makeAutomatic (Fundamento VI).

Un trabajo está terminado solo cuando cumple su alcance, satisface sus requisitos y criterios, dispone de verificación y evidencia, conserva trazabilidad y no introduce riesgos ocultos. La existencia de código o documentos no equivale a terminado.

## 1. Estados

`Pendiente` → `En elaboración` → `En evaluación` → `Terminado`; puede pasar a `Requiere correcciones` o `Reabierto`. Un trabajo terminado puede reabrirse por cambio, defecto o nueva evidencia.

## 2. Condiciones generales

- Alcance definido y aprobado.
- Requisitos y criterios de aceptación satisfechos.
- Coherencia técnica y con la arquitectura aprobada.
- Calidad estructural conforme a `criterios-calidad.md`.
- Seguridad y resiliencia evaluadas conforme al Fundamento VI, con hallazgos y riesgos residuales declarados.
- Verificación ejecutada y evidencia registrada.
- Documentación e índices actualizados.
- Trazabilidad requisito–decisión–prueba–evidencia.
- Riesgos identificados y pendientes declarados.
- Aprobación de la autoridad correspondiente.

## 3. Terminado por artefacto

| Artefacto | Condición adicional |
|---|---|
| Documento de gobierno | Contenido revisado, sin contradicciones, aprobado y versionado. |
| Requisito | Verificable, prioridad asignada, criterio y método aprobados, trazabilidad completa. |
| Decisión de ingeniería | Alternativas evaluadas, justificación, consecuencias, estado y límites registrados. |
| Arquitectura | Responsabilidades, interfaces, dependencias y restricciones aprobadas. |
| Especificación de módulo | Entradas, salidas, estados, errores, interfaces y criterios completos. |
| Hardware | Diseño verificado, protecciones, robustez y banco documentados. |
| Firmware | Funciones, estados seguros, errores, recursos y pruebas documentadas. |
| Software | Funciones, interfaces, errores, pruebas y calidad estructural verificadas. |
| Interfaces | Contratos, temporización, errores y compatibilidad verificados. |
| Integración | Componentes integrados, fallas controladas y pruebas superadas. |
| Pruebas | Condiciones, procedimiento, mediciones, resultado y evidencia registrados. |
| Validación | Requisitos de uso demostrados; límites y riesgos residuales declarados. |
| Seguridad industrial | Peligros, medidas, protecciones y riesgos residuales evaluados; sin conformidad inferida. |
| Ciberseguridad y resiliencia | Amenazas, entradas inválidas, fallos, contención y recuperación evaluados; hallazgos y riesgos residuales declarados; sin garantías inferidas. |
| Documentación técnica | Única fuente canónica, vigente, trazable y sin duplicación. |
| Tarea de agente de IA | Repositorio consultado, decisiones respetadas, cambios verificados y reporte de límites. |
| Fase | Bloques cerrados, evidencia, riesgos y siguiente paso aprobados. |

## 4. Evidencia y bloqueos

La evidencia debe permitir reconstruir condiciones, configuración, procedimiento, resultados y anomalías. Una prueba no ejecutada no se declara superada. Un pendiente bloqueante impide declarar terminado; un pendiente no bloqueante se registra con responsable y condición de cierre.

## 5. Referencias

`docs/00-gobierno/criterios-calidad.md`; `docs/00-gobierno/metodologia-diseno.md`; `docs/05-validacion/estrategia-pruebas.md`; `docs/05-validacion/registro-validaciones.md`; `AGENTS.md`.

## 6. Terminado científico

Una tarea científica sólo está terminada si cada ecuación, hipótesis o algoritmo relevante tiene fuente autorizada y cita específica, o está marcado explícitamente como pendiente/bloqueado. Las pruebas numéricas no sustituyen la cita bibliográfica. Las normas no se usan para conformidad sin edición registrada y texto accesible.

## 7. Fundamento IV

La aceptación científica del Fundamento IV se registra en `docs/05-validacion/ACEPTACION_FUNDAMENTO_IV.md`. Una fila sólo se acepta si es `A` (referencia específica o derivación formal). Las filas `E` (norma sin edición/texto) no se aceptan y mantienen abierto el Fundamento; las `F` son contratos de software o presentación y quedan fuera del alcance científico. La aceptación formal definitiva corresponde a makeAutomatic. La decisión de 2026-12-07 acepta condicionalmente 108 filas A y mantiene 32 F fuera del alcance científico y 11 E bloqueadas; el Fundamento V fue aceptado formal y condicionalmente el 2026-12-07, con las obligaciones y limitaciones registradas en `ACEPTACION_FUNDAMENTO_V.md`.

## 8. Los seis fundamentos

La política permanente de calidad se ratifica en `docs/00-gobierno/fundamentos-calidad.md`: I corrección técnica y funcional; II eficiencia computacional; III calidad arquitectónica; IV validación científica integral (aceptación condicionada); V integridad, persistencia y datos (aceptación formal condicionada); VI seguridad y resiliencia (14/15 hallazgos corregidos; cierre parcial de software; F-08 abierto por validación física). Toda modificación futura debe preservarlos y revalidar los afectados. La aceptación formal corresponde a makeAutomatic.
