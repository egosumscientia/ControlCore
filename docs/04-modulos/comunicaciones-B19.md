# Comunicaciones e integración industrial — B19

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B19
**Decisiones:** RF-014; SR-007; SS-06; ADR-002; ADR-004; DEC-B11-001; DEC-B16-001; DEC-B18-001; DEC-B19-001
**Límites:** Comunicaciones de aplicación e integración Modbus sobre B10–B18. Sin B20–B38, hardware, validación física, PL/SIL ni aceptación de riesgos.

## 1. Alcance

Biblioteca C++20 header-only:

- `include/controlcore/communication/message.hpp`: mensajes de aplicación con secuencia de trama, marca temporal, correlación e integridad SHA-256.
- `include/controlcore/communication/link.hpp`: supervisión de enlace, detección de pérdida y reconexión controlada.
- `include/controlcore/communication/task.hpp`: composición con B16, B17 y B18; intercambio bidireccional, respuesta segura y sincronización.
- `include/controlcore/communication/modbus_map.hpp`: adaptación al perfil Modbus RTU aprobado y supervisión de actividad.
- `tests/test_communication.cpp`: pruebas de integridad, supervisión, comandos, configuración, alarmas, Modbus y reutilización B12.

No implementa API HTTP/WebSocket, interfaz gráfica, autenticación de transporte, PostgreSQL ni protecciones. La API y la interfaz pertenecen a B20; las protecciones permanecen en B15 y no dependen de B19.

## 2. Separación de responsabilidades

| Componente | Responsabilidad | No implementa |
|---|---|---|
| `Message` | Contrato de datos y integridad | Validación de comandos |
| `LinkSupervisor` | Envoltura, secuencia de trama, obsolescencia, pérdida y reconexión | Duplicados o secuencia de comando |
| `CommunicationTask` | Traducción y composición con B16/B17/B18 | Segundo árbitro, configuración o registro |
| `ModbusRegisterAdapter` | Mapa de 9 entradas/5 holding y actividad Modbus | Control, protecciones o configuración |
| B15 | Protecciones y parada de seguridad | Comunicaciones |
| B16 | Validación, arbitraje, secuenciación y confirmación de comandos | Transporte |
| B17 | Autorización, criticidad, auditoría y persistencia | Transporte |
| B18 | Eventos y alarmas | Decisión de parada |

El núcleo y los módulos B13–B18 no incluyen transportes, API, PostgreSQL ni interfaz gráfica. `communication/` depende de sus contratos, no al contrario.

## 3. Mensajes e integridad

Tipos: `Heartbeat`, `Command`, `State`, `Measurements`, `Configuration`, `ConfigurationChange`, `Diagnostics`, `Alarm`, `Acknowledge`, `ResyncRequest` y `ResyncResponse`.

Cada mensaje contiene `frame_sequence`, `timestamp_ns`, `correlation` e `integrity`. La integridad es SHA-256 sobre la representación canónica de todos los campos semánticos. Un mensaje alterado, incompleto o con secuencia cero se rechaza como `Invalid`. El CRC-16 de Modbus se conserva como integridad de trama; no sustituye la integridad de aplicación.

`command_sequence` es la secuencia de negocio de B16 y no se inspecciona en B19. `frame_sequence` es la secuencia del enlace y no se reutiliza como secuencia de comando. Esta separación evita duplicar la lógica del árbitro B16.

## 4. Supervisión del enlace

`LinkSupervisor` implementa:

- **Pérdida:** ausencia de mensajes válidos durante `stale_timeout_ns` (200 ms por defecto).
- **Mensaje inválido:** integridad, tipo, secuencia cero o marca temporal futura incorrectos.
- **Duplicado:** `frame_sequence` repetida dentro de la ventana de 64 tramas.
- **Fuera de secuencia:** `frame_sequence` inferior a la última aceptada y no duplicada.
- **Obsoleto:** antigüedad superior a `stale_timeout_ns`.
- **Reconexión:** `Down → Connecting → Up`; reintentos automáticos acotados (`max_reconnect_attempts`) o solicitud explícita.
- **Sincronización:** `Up` no habilita comandos; `ResyncRequest` publica el estado completo y solo entonces se aceptan funciones críticas.

Un mensaje inválido, duplicado, obsoleto o fuera de secuencia no refresca la vitalidad. Los contadores son observables y no se presentan como mediciones físicas.

## 5. Respuesta ante pérdida

Conforme a RF-014, SR-007 y SS-06:

1. Se deshabilita la aceptación de funciones críticas remotas.
2. Se invalida la sincronización y se exige reconexión y resincronización.
3. Si el control remoto estaba activo y la máquina está `ENABLED` o `RUNNING`, se solicita una parada a través de B16. B16 valida, arbitra y ejecuta; B15 conserva prioridad y puede imponer su propia parada o enclavamiento.
4. No se reanuda el movimiento automáticamente. La recuperación no emite `Enable` ni `Start`; el operador remoto debe resincronizar y emitir comandos nuevos con secuencia válida.
5. La telemetría se clasifica como no crítica: no se usa como entrada de control y no sustituye ninguna protección.
6. B18 registra la pérdida como alarma `communication_loss` y la recuperación como evento `Recovery`. La alarma no anula protecciones ni habilita potencia.

Las protecciones B15 no consultan el enlace, la API ni PostgreSQL. La pérdida de comunicación no crea una función de seguridad ni se declara como tal.

## 6. Comandos, configuración y alarmas

**Comandos.** B19 traduce el mensaje a `state::Command` con origen remoto y lo entrega a `CommandArbiter`. La autorización proviene de la sesión remota (rol Operador o superior). B16 decide formato, autorización, duplicado, secuencia, obsolescencia, conflicto, estado y cola. B19 publica `Acknowledge` con las etapas de B16: aceptado, ejecutado y verificado.

**Configuración.** `ConfigurationChange` se traduce a `config::ChangeRequest` y se entrega a B17. B17 aplica rol, autorización explícita, motivo, criticidad, estado, validación, doble ranura, auditoría y persistencia central. B19 exige sesión de Técnico o superior y sincronización, pero no reproduce la matriz C1/C2/C3.

**Alarmas.** `Acknowledge` se entrega a B18 con el actor de la sesión. B18 conserva el ciclo de alarma; B19 no puede resolver protecciones ni rearmar B16.

## 7. Modbus RTU

Se reutilizan `ModbusRtuMaster`, `ModbusRtuSlave`, el mapa aprobado y los adaptadores B10 de B11. `ModbusRegisterAdapter` expone:

- Entradas 0–8: estado, falla, velocidad, referencia, corriente 0,01 A, tensión 0,01 V, temperatura 0,1 °C, duty 0,01 % y secuencia de comando.
- Holding 0: comando (1 `Enable`, 2 `Start`, 3 `Stop`, 4 `Disable`, 5 `Reset`, 0 sin acción).
- Holding 1: referencia en rpm, aplicada por `Start`.
- Holding 2–4: aceleración, desaceleración y modo. Se leen como cero y no se aceptan escrituras directas: son parámetros de configuración B17 y no pueden cumplir su autorización y auditoría por Modbus crudo.

La supervisión de actividad Modbus considera una lectura válida como sincronización de estado. Tras una pérdida, la primera escritura de comando se rechaza hasta que el maestro lea las entradas. La pérdida de actividad durante 200 ms produce la misma respuesta segura que el enlace de aplicación. Modbus sigue sin ser una función de seguridad.

## 8. Verificación ejecutada

`make test` ejecuta B6–B19 sin regresiones. B19 aporta **15 casos y 127 comprobaciones, 0 fallos**.

Cubre: integridad y manipulación de mensajes; reconexión controlada; duplicado, fuera de secuencia, obsoleto, inválido y pérdida; límite de reintentos; comandos remotos con autorización y resincronización; rechazo por B16 de duplicado, secuencia y obsolescencia; confirmación aceptado/ejecutado/verificado; parada por pérdida sin reanudación; ausencia de parada cuando el control es local; reenvío de configuración a B17; reconocimiento de alarma en B18; publicación sellada de estado, mediciones, configuración, diagnóstico y alarmas; mapa Modbus de telemetría y comandos; rechazo de registros de configuración; pérdida de actividad Modbus con parada segura; reutilización de cinco escenarios de comunicación B12.

Las pruebas usan HAL simulado y tiempo virtual. No demuestran jitter, plazos físicos, niveles RS-485, aislamiento, autenticación de transporte ni comportamiento en planta.

## 9. Trazabilidad

| Requisito | Aporte B19 | Límite |
|---|---|---|
| RF-014 | Pérdida, timeout, mensaje inválido, duplicado, obsoleto, fuera de secuencia y respuesta por criticidad | Plazos físicos y aplicación externa B22–B27 |
| SR-007 | Inhibición de funciones críticas, parada vía B16 y ausencia de reanudación | Sin validación física ni PL/SIL |
| SS-06 | Respuesta segura según criticidad sin depender de servicios externos | La criticidad concreta de la máquina pertenece al análisis de riesgos |
| RF-002 | Comandos remotos validados, arbitrados, secuenciados y confirmados por B16 | Autenticación de transporte B20 |
| RF-023–RF-026 | Configuración remota encaminada a B17 sin duplicar su matriz | Aplicación física y auditoría central ya verificadas en B17/B18 |
| RF-027 | Eventos y alarmas de comunicación en B18 | Retención y PostgreSQL ya verificados en B18 |

## 10. Límites y pendientes

- Sin B20: no hay API, WebSocket, interfaz gráfica ni autenticación de transporte.
- Sin hardware ni B22–B27: no se demuestran plazos, jitter, niveles eléctricos, aislamiento, CEM ni comportamiento de un enlace RS-485 real.
- La sesión remota es un contrato de simulación; la autenticación y el control de acceso de red pertenecen a B20 y a la arquitectura de despliegue.
- Los registros Modbus de aceleración, desaceleración y modo quedan reservados a configuración B17; su semántica operativa requiere decisión si se desea escritura directa.
- Sin B21, validación física, PL/SIL, evaluación o aceptación de riesgos. No se declara aptitud industrial.

## 11. Referencias

- `include/controlcore/communication/`
- `tests/test_communication.cpp`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/04-modulos/drivers-B11.md`
- `docs/04-modulos/nucleo-B13.md`
- `docs/04-modulos/estados-comandos-B16.md`
- `docs/04-modulos/configuracion-B17.md`
- `docs/04-modulos/diagnostico-B18.md`
- `docs/06-decisiones/decision-B19-001-comunicaciones-integracion.md`
- `docs/07-roadmap/plan-maestro.md`
