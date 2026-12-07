# Aceptación formal del Fundamento V

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Base:** `e77847e` · **Intervención:** V-C.1 / aceptación formal
**Autoridad:** makeAutomatic. Este documento registra su decisión formal y conserva la evidencia y limitaciones.

## 1. Alcance

El Fundamento V comprende 19 hallazgos de integridad, persistencia y datos, resueltos en tres intervenciones y una validación complementaria:

- **V-A:** V-F01–V-F06, V-F08–V-F10, V-F13.
- **V-B:** V-F07, V-F11, V-F12, V-F14–V-F16.
- **V-C:** V-F17–V-F19 y restauración integral de V-F12.
- **V-C.1:** validaciones de pool, restauración atómica, spool, portafolio 100 y respaldo/restauración local.

**Decisión:** makeAutomatic acepta **formal y condicionalmente** el Fundamento V en su alcance técnico local demostrado: **19/19 hallazgos resueltos**, **39 pruebas PostgreSQL y 26 no-PostgreSQL aprobadas**, cero fallos.

**Condiciones:** (1) no declarar aptitud industrial, conformidad normativa, PL/SIL ni rendimiento AWS; (2) mantener las obligaciones de validación experimental, normativa, operativa y AWS; (3) completar recuperación entre servidores, fallos físicos y terminación abrupta del spool; (4) conservar las limitaciones y evidencias de V-A/V-B/V-C/V-C.1. La aceptación es condicionada, no plena.

## 1.1 Estado consolidado de los fundamentos I–V

| Fundamento | Estado |
| --- | --- |
| I — Corrección técnica y funcional | Vigente; no reabierto por esta decisión. Evidencia en el plan maestro y registros de validación. |
| II — Eficiencia computacional | Vigente; presupuestos y mediciones locales en `docs/05-validacion/eficiencia-computacional.md`; sin rendimiento AWS declarado. |
| III — Calidad arquitectónica | Vigente; criterios en `docs/00-gobierno/criterios-calidad.md` y arquitectura aprobada. |
| IV — Validación científica integral | Aceptación condicionada vigente: 108 filas A, 32 F excluidas y 11 E bloqueadas. |
| V — Integridad, persistencia y datos | Aceptación formal condicionada: 19/19 hallazgos, 39 pruebas PostgreSQL y 26 no-PostgreSQL. |

Los cinco se ratificaron como política permanente de calidad en `docs/00-gobierno/fundamentos-calidad.md`. El Fundamento VI — seguridad y resiliencia se incorporó el 2026-12-07 y no forma parte de esta aceptación histórica.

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
| Robustez | `gap_id` único, spool local durable/acotado/idempotente y recuperación al reiniciar; identificadores SQL autorizados; saturación y disco lleno simulados. |
| V-C.1 | Pool con timeout/terminación/recuperación; restauración atómica de informes/exportaciones; 100 proyectos sintéticos en una consulta (28,6 ms); respaldo local 86 165 B, dump 0,069 s, restore 0,079 s, cadenas verificadas. |

**Pruebas:** 39 PostgreSQL (incluye V-A, V-B, V-C, V-C.1 y B47) y 26 no-PostgreSQL afectadas, 0 fallos, en PostgreSQL 18.7 local/macOS. Métricas: auditoría 866,8 op/s p95 26,7 ms; pool 3932 op/s sin health-check y 2670 op/s p95 5,1 ms con health-check; portafolio 100 sintético 28,6 ms/2,8 MiB.

## 3. Limitaciones residuales

1. **Infraestructura y AWS:** no se validó AWS/RDS/S3, PgBouncer, red, latencia ni costos; no se probó recuperación entre servidores, fallos físicos ni desastre. Las cifras son locales.
2. **Spool:** límite de 10 000 entradas; saturación y disco lleno simulados; no se probó muerte abrupta del proceso ni un disco físico lleno.
3. **Restauración:** atómica y con fallo FK entre documento/exportación verificado; no se verificó S3 ni recuperación entre hosts.
4. **Datos históricos:** la migración 9 detecta y aborta ante valores inválidos, pero no se ensayó con una base histórica real de producción.
5. **Pool:** implementación propia; terminación simulada con `pg_terminate_backend`; no se probaron fallos de red prolongados.
6. **Rendimiento:** sin campaña AWS; V-F07 conserva serialización residual del append de auditoría.
7. **Experimental/normativo:** no hay validación física ni conformidad normativa; las obligaciones siguen abiertas.

## 4. Dictamen

**Aceptación formal condicionada del Fundamento V (2026-12-07).** El alcance técnico local queda aceptado con las limitaciones y obligaciones anteriores. No se declara aceptación plena, conformidad normativa, seguridad funcional certificada, aptitud industrial ni rendimiento AWS.

**Vigencia:** la aceptación se mantiene mientras se preserven las evidencias; cualquier modificación futura debe revalidar los fundamentos vigentes conforme a `docs/00-gobierno/fundamentos-calidad.md`.
