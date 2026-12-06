# DEC-B19-001 — Comunicaciones e integración industrial

**Fecha:** 2026-12-06 · **Bloque:** B19 · **Estado:** Implementada en B19; sujeta a aprobación formal del responsable.

## 1. Contexto

RF-014, SR-007 y SS-06 exigen detectar desconexiones, timeouts, mensajes inválidos, duplicados, obsoletos y fuera de secuencia; distinguir funciones críticas y no críticas; y aplicar una respuesta segura sin reanudación automática. La arquitectura aprueba Modbus RTU sobre RS-485 (ADR-004) y separa HAL, drivers, transportes y dispositivos (ADR-002). B10/B11 implementaron periféricos, buses, Modbus y drivers; B13–B18 aportaron núcleo, control, protecciones, estados/comandos, configuración y diagnóstico. B16 ya posee validación, arbitraje, secuenciación y confirmación de comandos; B17 la matriz de configuración; B18 eventos y alarmas.

## 2. Decisión

- Implementar mensajes de aplicación con tipos explícitos, secuencia de trama, marca temporal, correlación e integridad SHA-256.
- Supervisar el enlace con detección de pérdida, mensaje inválido, duplicado, obsoleto y fuera de secuencia, sin reinterpretar la secuencia de comando.
- Mantener `frame_sequence` separada de `command_sequence`: la primera pertenece a B19 y la segunda a B16.
- Exigir reconexión controlada y resincronización antes de aceptar funciones críticas. La recuperación no emite comandos de habilitación ni arranque.
- Delegar comandos en B16, configuración en B17 y alarmas en B18, sin segundos árbitros, matrices ni registros.
- Aplicar la respuesta segura de SS-06: inhibir funciones críticas y solicitar parada a B16 si el control remoto estaba activo y la máquina está habilitada o en marcha. B15 conserva prioridad absoluta.
- Integrar Modbus RTU reutilizando los drivers B11 y el mapa aprobado. Una lectura válida sincroniza el estado; tras una pérdida, el comando se rechaza hasta la lectura de entradas.
- Rechazar escrituras directas a los registros holding de aceleración, desaceleración y modo: son parámetros B17 y no admiten autorización/auditoría por Modbus crudo.
- Exponer `MeasurementSnapshot` de solo lectura desde B14/B15 para telemetría, sin conferir autoridad de control.

## 3. Consecuencias

- `tests/test_communication.cpp`: 15 casos y 127 comprobaciones, 0 fallos.
- La suite B6–B19 y PostgreSQL 18.7 se conservan sin regresiones.
- Los escenarios de comunicación B12 se reutilizan como evidencia de interoperabilidad Modbus.
- Persisten la API e interfaz B20, la autenticación de transporte, la validación física, el hardware B22–B27 y la evaluación PL/SIL. No se declara aptitud industrial.
- La semántica operativa de los registros holding 2–4 queda pendiente de decisión si se requiere escritura directa.

## 4. Referencias

- `docs/04-modulos/comunicaciones-B19.md`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/01-requisitos/requisitos-funcionales.md` — RF-014
- `docs/03-seguridad-industrial/requisitos-seguridad.md` — SR-007, SS-06
- `docs/06-decisiones/decision-B11-001-drivers-protocolos.md`
- `docs/06-decisiones/decision-B16-001-estados-comandos.md`
- `docs/06-decisiones/decision-B18-001-diagnostico-eventos-alarmas.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §7, §9, §10 y §13
