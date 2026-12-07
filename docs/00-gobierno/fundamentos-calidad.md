# Fundamentos de calidad — política permanente

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Versión:** 1.0 · **Fecha:** 2026-12-07 · **Autoridad:** makeAutomatic  
**Ámbito:** toda modificación futura del repositorio.

## 1. Ratificación

makeAutomatic ratifica los cinco fundamentos como política permanente de calidad. Una modificación no se considera terminada si degrada cualquiera de ellos sin evidencia, aprobación y revalidación.

| Fundamento | Exigencia permanente | Evidencia de referencia |
| --- | --- | --- |
| I — Corrección técnica y funcional | Requisitos, contratos, unidades, errores y pruebas verificables; sin regresiones. | `docs/00-gobierno/definicion-de-terminado.md`, `criterios-calidad.md`, plan maestro. |
| II — Eficiencia computacional | Presupuestos de tiempo, memoria, consultas y recursos; mediciones locales explícitas; sin extrapolar a AWS. | `docs/05-validacion/eficiencia-computacional.md`; métricas V-B/V-C.1. |
| III — Calidad arquitectónica | SRP, DRY, KISS, YAGNI, interfaces claras, dependencias justificadas y ausencia de duplicación. | `criterios-calidad.md`, `metodologia-diseno.md`, arquitectura aprobada. |
| IV — Validación científica integral | Fuente autorizada, edición, sección/ecuación, hipótesis, derivación, implementación y prueba. | `docs/scientific/POLICY.md`, `AUTHORIZED_SOURCES.md`, `TRACEABILITY.md`, `ACEPTACION_FUNDAMENTO_IV.md`. |
| V — Integridad, persistencia y datos | Migraciones versionadas, atomicidad, auditoría, retención, recuperación, seguridad y trazabilidad. | `auditoria-fundamento-v.md`, `validacion-fundamento-v-a/b/c/c1.md`, `ACEPTACION_FUNDAMENTO_V.md`. |

## 2. Estado vigente

- **I–III:** vigentes; no reabiertos por la aceptación de V.
- **IV:** aceptación condicionada vigente: 108 filas A, 32 F fuera del alcance científico y 11 E bloqueadas por normas inaccesibles. No hay aceptación plena.
- **V:** aceptación formal condicionada vigente: 19/19 hallazgos técnicos, 39 pruebas PostgreSQL y 26 no-PostgreSQL. No hay aceptación plena.

## 3. Obligaciones explícitas

Se mantienen como obligaciones no satisfechas, y no pueden presentarse como garantías:

1. **Experimental:** ensayos físicos, térmicos, EMC, seguridad funcional y hardware.
2. **Normativa:** ediciones y texto de IEC/ISO/IEEE/PROFINET/Modbus/MQTT/OPC UA; sin ellas no se declara conformidad.
3. **Operativa:** recuperación entre servidores, fallos físicos, terminación abrupta del spool, disco lleno, red y desastre.
4. **AWS:** RDS/S3/PITR, latencia, costos, cuotas, IAM, backup/restore real y RPO/RTO medidos.
5. **Datos de fabricante:** parámetros térmicos, mapas SRM, masas, eficiencias y coeficientes.
6. **Rendimiento:** V-F07 conserva serialización residual del append de auditoría; las cifras son locales.

## 4. Regla de cambio

Toda modificación futura deberá:

1. Identificar los fundamentos afectados.
2. Declarar alcance, hipótesis, contratos y límites.
3. Aportar evidencia autorizada y pruebas focalizadas.
4. Revalidar los fundamentos afectados y preservar las aceptaciones vigentes.
5. Registrar limitaciones y obligaciones residuales.
6. Solicitar la aceptación de makeAutomatic; el agente no puede declararla.

## 5. Prohibiciones

- Declarar aptitud industrial, conformidad normativa, PL/SIL, certificación o rendimiento AWS no demostrados.
- Inventar fuentes, parámetros, métricas o resultados.
- Sustituir evidencia por una declaración de limitaciones.
- Introducir cambios incompatibles o refactorizaciones generales sin autorización.
- Ocultar defectos, pérdidas de datos o conflictos de identidad.

## 6. Vigencia

Esta política complementa `AGENTS.md`, `criterios-calidad.md` y `definicion-de-terminado.md`. En conflicto, prevalece la restricción más estricta y la autoridad de makeAutomatic.
