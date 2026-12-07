# Aceptación del Fundamento V — propuesta técnica

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Base:** `a0d505b` · **Intervención:** V-C  
**Autoridad:** makeAutomatic. Este documento consolida evidencia y emite un dictamen técnico; **no declara** la aceptación formal.

## 1. Alcance

El Fundamento V comprende 19 hallazgos de integridad, persistencia y datos, resueltos en tres intervenciones:

- **V-A:** V-F01–V-F06, V-F08–V-F10, V-F13.
- **V-B:** V-F07, V-F11, V-F12, V-F14–V-F16.
- **V-C:** V-F17–V-F19 y restauración integral de V-F12.

**Estado técnico:** 19/19 resueltos, 0 abiertos. No se declara aceptación plena, conformidad normativa, aptitud industrial ni rendimiento AWS.

## 2. Evidencia consolidada

| Área | Evidencia |
| --- | --- |
| Migraciones | Versiones 4–10, transaccionales, checksum SHA-256, advisory lock, rollback y verificación de columnas/FKs/trigger. |
| Atomicidad | Install/create/save/clone/import engineering+spatial; sync; desactivación usuario/sesión; permisos reemplazables. |
| Auditoría | Cadena global de ingeniería verificada >1000; auditoría espacial append-only con hash por plano; advisory lock sólo en append. |
| Históricos | `value_numeric NUMERIC`; retención samples/aggregates/events/reports; archivo SHA-256 local; restauración de muestras e informes/exportaciones. |
| Conexiones | Pool acotado (10 por defecto), timeout, reset de advisory locks y descarte de conexiones defectuosas. |
| Documentos | SHA-256/bytes verificados; sustitución de revisión rechazada; CHECK de formato y tamaño. |
| Consultas | Portafolio con 2 consultas; sin N+1. |
| Dominios | CHECK de estados, roles, severidades, tipos, revisiones y dominios históricos; prevalidación de datos históricos. |
| Robustez | `gap_id` único, spool local durable/acotado/idempotente y recuperación al reiniciar; identificadores SQL autorizados. |

**Pruebas:** 36 PostgreSQL (incluye V-A, V-B, V-C y B47) y 26 no-PostgreSQL afectadas, 0 fallos, en PostgreSQL 18.7 local/macOS. Métricas V-B: auditoría 866,8 op/s p95 26,7 ms; pool 3932 op/s p95 3,6 ms; portafolio 2,03 ms.

## 3. Limitaciones residuales

1. **Infraestructura:** no se validó AWS/RDS/S3, PgBouncer, red, latencia ni costos; las cifras son locales.
2. **Spool:** límite de 10 000 entradas; no se probó muerte abrupta del proceso ni disco lleno.
3. **Restauración:** local; no se verificó S3 ni un fallo parcial entre documento y exportación.
4. **Datos históricos:** la migración 9 detecta y aborta ante valores inválidos, pero no se ensayó con una base histórica real de producción.
5. **Pool:** implementación propia; no se probaron fallos de red prolongados.
6. **Rendimiento:** sin campaña AWS; V-F07 conserva serialización residual del append de auditoría.

## 4. Dictamen

**El Fundamento V está técnicamente completo y es elegible para aceptación condicionada por makeAutomatic**, con las limitaciones anteriores explícitas. La aceptación formal no se declara en este documento; debe registrarla el responsable. No se declara conformidad normativa, seguridad funcional certificada ni aptitud industrial.

**Recomendación:** aceptar condicionalmente el alcance técnico, mantener las limitaciones como obligaciones de V-D/operación y no iniciar un fundamento posterior sin autorización.
