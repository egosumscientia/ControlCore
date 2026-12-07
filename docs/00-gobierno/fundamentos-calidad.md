# Fundamentos de calidad — política permanente

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Versión:** 1.1 · **Fecha:** 2026-12-07 · **Autoridad:** makeAutomatic  
**Actualización:** incorporación del Fundamento VI por instrucción de makeAutomatic.  
**Ámbito:** toda modificación futura del repositorio.

## 1. Ratificación

makeAutomatic ratifica los seis fundamentos como política permanente de calidad. Una modificación no se considera terminada si degrada cualquiera de ellos sin evidencia, aprobación y revalidación. El Fundamento VI es transversal a todas las fases, componentes y desarrollos futuros de ControlCore.

| Fundamento | Exigencia permanente | Evidencia de referencia |
| --- | --- | --- |
| I — Corrección técnica y funcional | Requisitos, contratos, unidades, errores y pruebas verificables; sin regresiones. | `docs/00-gobierno/definicion-de-terminado.md`, `criterios-calidad.md`, plan maestro. |
| II — Eficiencia computacional | Presupuestos de tiempo, memoria, consultas y recursos; mediciones locales explícitas; sin extrapolar a AWS. | `docs/05-validacion/eficiencia-computacional.md`; métricas V-B/V-C.1. |
| III — Calidad arquitectónica | SRP, DRY, KISS, YAGNI, interfaces claras, dependencias justificadas y ausencia de duplicación. | `criterios-calidad.md`, `metodologia-diseno.md`, arquitectura aprobada. |
| IV — Validación científica integral | Fuente autorizada, edición, sección/ecuación, hipótesis, derivación, implementación y prueba. | `docs/scientific/POLICY.md`, `AUTHORIZED_SOURCES.md`, `TRACEABILITY.md`, `ACEPTACION_FUNDAMENTO_IV.md`. |
| V — Integridad, persistencia y datos | Migraciones versionadas, atomicidad, auditoría, retención, recuperación, seguridad y trazabilidad. | `auditoria-fundamento-v.md`, `validacion-fundamento-v-a/b/c/c1.md`, `ACEPTACION_FUNDAMENTO_V.md`. |
| VI — Seguridad y resiliencia | Protección de sistemas, datos y operaciones frente a amenazas, fallos, entradas inválidas y condiciones adversas; detección, contención, tolerancia a fallos, recuperación controlada y continuidad operativa sin comprometer la integridad de los resultados de ingeniería. | `docs/00-gobierno/criterios-calidad.md`, `AGENTS.md` §7–§8, `docs/05-validacion/auditoria-fundamento-vi.md`. |

## 2. Estado vigente

- **I–III:** vigentes; no reabiertos por la aceptación de V.
- **IV:** aceptación condicionada vigente: 108 filas A, 32 F fuera del alcance científico y 11 E bloqueadas por normas inaccesibles. No hay aceptación plena.
- **V:** aceptación formal condicionada vigente: 19/19 hallazgos técnicos, 39 pruebas PostgreSQL y 26 no-PostgreSQL. No hay aceptación plena.
- **VI:** vigente como política desde 2026-12-07. La auditoría estática inicial registró 15 hallazgos; 14 fueron corregidos y probados y F-08 permanece abierto por autorización y validación física del firmware. Se registra un cierre parcial técnico del alcance software; la aceptación integral sigue pendiente y corresponde a makeAutomatic. El estado y las pruebas constan en `docs/05-validacion/auditoria-fundamento-vi.md`. No se declaran garantías de seguridad, resiliencia ni recuperación.

## 3. Obligaciones explícitas

Se mantienen como obligaciones no satisfechas, y no pueden presentarse como garantías:

1. **Experimental:** ensayos físicos, térmicos, EMC, seguridad funcional y hardware.
2. **Normativa:** ediciones y texto de IEC/ISO/IEEE/PROFINET/Modbus/MQTT/OPC UA; sin ellas no se declara conformidad.
3. **Operativa:** recuperación entre servidores, fallos físicos, terminación abrupta del spool, disco lleno, red y desastre.
4. **AWS:** RDS/S3/PITR, latencia, costos, cuotas, IAM, backup/restore real y RPO/RTO medidos.
5. **Datos de fabricante:** parámetros térmicos, mapas SRM, masas, eficiencias y coeficientes.
6. **Rendimiento:** V-F07 conserva serialización residual del append de auditoría; las cifras son locales.
7. **Seguridad:** cierre de F-08 y de los riesgos residuales de la auditoría VI; validación dinámica, pruebas de penetración autorizadas, gestión de secretos en producción y rotación de credenciales heredadas no demostradas.
8. **Resiliencia:** recuperación ante fallos físicos, corrupción, agotamiento de recursos, caída real de PostgreSQL y pérdida de servicios; continuidad operativa y RPO/RTO no medidos.

## 4. Regla de cambio

Toda modificación futura deberá:

1. Identificar los fundamentos afectados.
2. Evaluar amenazas, entradas inválidas, modos de fallo, contención y recuperación conforme al Fundamento VI.
3. Declarar alcance, hipótesis, contratos y límites.
4. Aportar evidencia autorizada y pruebas focalizadas.
5. Revalidar los fundamentos afectados y preservar las aceptaciones vigentes.
6. Registrar limitaciones y obligaciones residuales.
7. Solicitar la aceptación de makeAutomatic; el agente no puede declararla.

## 5. Prohibiciones

- Declarar aptitud industrial, conformidad normativa, PL/SIL, certificación o rendimiento AWS no demostrados.
- Declarar seguridad, resiliencia o recuperación no demostradas, o presentar una auditoría estática como validación dinámica.
- Inventar fuentes, parámetros, métricas o resultados.
- Sustituir evidencia por una declaración de limitaciones.
- Introducir cambios incompatibles o refactorizaciones generales sin autorización.
- Ocultar defectos, pérdidas de datos o conflictos de identidad.

## 6. Vigencia

Esta política complementa `AGENTS.md`, `criterios-calidad.md`, `definicion-de-terminado.md` y `docs/05-validacion/auditoria-fundamento-vi.md`. En conflicto, prevalece la restricción más estricta y la autoridad de makeAutomatic.
