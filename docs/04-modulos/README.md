# Módulos de ControlCore

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Índice de especificaciones de módulos
**Versión:** 0.21
**Estado:** Índice — B6–B21 implementados; B14–B21 y B33–B38 con alcance virtual; B22 v0.3 aprobado; alcances software B24/B25/B27 implementados y verificados en host; alcances físicos y B23/B26/B28–B32 suspendidos
**Fase:** Fase III-B cerrada en alcance virtual (DEC-B21-002); Fase III-C software (DEC-B24-001); fase física suspendida
**Fecha de revisión:** 2026-12-06
**Aprobación:** Diseño técnico aprobado por DEC-GOB-033; B6–B21 autorizados e implementados

---

## 1. Propósito

Este directorio está destinado a contener las especificaciones de los módulos individuales de ControlCore.

Cada especificación deberá describir un módulo concreto del producto y permitir su diseño, implementación, verificación y mantenimiento sin trasladar decisiones esenciales al implementador.

## 2. Estado actual

El directorio se creó para resolver la referencia documental del repositorio.

No se ha definido ni aprobado ninguna especificación de módulo del producto. B6 es infraestructura de simulación, no un módulo de control del producto.

No existen especificaciones de módulos de producto aprobadas en esta fase.

B4 incorporó `docs/04-modulos/diseno-tecnico.md`, aprobado por DEC-GOB-033 como línea base de diseño técnico del primer incremento. No es una especificación de módulo ni autoriza implementación.

B6 implementó el motor de simulación genérico descrito en `docs/04-modulos/motor-simulacion-B6.md`; su contrato está en `include/controlcore/sim/`.

B7 implementó la biblioteca multifamilia descrita en `docs/04-modulos/modelos-motores-B7.md`; sus cabeceras están en `include/controlcore/motors/`. Incluye modelos virtuales, no electrónica de potencia, controladores ni pruebas físicas.

B8 implementó la alimentación y electrónica de potencia descrita en `docs/04-modulos/electronica-potencia-B8.md`; sus cabeceras están en `include/controlcore/power/`. Incluye fuentes, rectificadores, enlaces DC, convertidores, puentes, inversores, frenado, semiconductores y fallas; no incluye controladores B14, protecciones B15, hardware ni validación física.

B9 implementó los sensores, cargas y actuadores descritos en `docs/04-modulos/emulacion-B9.md`; sus cabeceras están en `include/controlcore/emulation/`. Incluye sensores analógicos y encoder, cargas eléctricas y mecánicas, freno, actuador lineal, fallas e integración con B6/B7/B8; no incluye periféricos B10, diagnóstico B12/B15, hardware ni validación física.

B10 implementó los periféricos, buses e interfaces descritos en `docs/04-modulos/perifericos-B10.md`; sus cabeceras están en `include/controlcore/peripherals/`. Incluye GPIO, ADC, PWM, decoder de cuadratura, watchdog, UART/RS-485, SPI e I2C con registros, temporización, transacciones y errores; no incluye drivers o protocolos B11, hardware ni validación física.

B11 implementó los drivers y protocolos descritos en `docs/04-modulos/drivers-B11.md`; sus cabeceras están en `include/controlcore/drivers/`. Incluye Modbus RTU maestro/esclavo sobre UART/RS-485, mapa de registros, drivers de etapa de potencia, encoder, sensor analógico y dispositivo SPI/I2C, y adaptadores B10. Los drivers no dependen de simulación; no incluye hardware, control B13/B14, protecciones B15 ni validación física.

B12 implementó los escenarios descritos en `docs/04-modulos/escenarios-B12.md`; sus cabeceras están en `include/controlcore/scenarios/`. Incluye plan de fallas B8–B10, ejecutor B6 con evidencias SHA-256, ejecutor Modbus/UART B10–B11, 35 escenarios nominales y de falla, y catálogo de cobertura 50/50 con criterios observables. No incluye control B14, protecciones B15, B21, hardware ni validación física.

B13 implementó el núcleo y la HAL descritos en `docs/04-modulos/nucleo-B13.md`; sus cabeceras están en `include/controlcore/hal/`, `core/` e `integration/`. Incluye contratos de reloj, adquisición, encoder, actuación y comunicación, ejecutor determinista, kernel portable, adaptadores B10/B11 y enganche a B6; no incluye protección B15, estados/comandos B16, configuración B17, diagnóstico B18, comunicaciones B19, hardware ni validación física.

B14 implementó la regulación descrita en `docs/04-modulos/control-movimiento-B14.md`; sus cabeceras están en `include/controlcore/motion/` e `integration/motion_task.hpp`. Incluye PI, filtro, rampas, inversión, envolvente, medición M/T, frenado y tarea de 1 ms; no incluye protecciones B15, estados/comandos B16, configuración B17, diagnóstico B18, comunicaciones B19, hardware ni validación física.

B15 implementó la supervisión y las protecciones descritas en `docs/04-modulos/proteccion-B15.md`; sus cabeceras están en `include/controlcore/protection/` e `integration/supervised_motion_task.hpp`. Incluye protecciones eléctricas, térmicas, de observabilidad térmica, mecánicas, de realimentación, sensores, alimentación y falla interna; frescura, coherencia y plausibilidad; enclavamiento, parada, confirmación y restablecimiento; no incluye configuración B17, diagnóstico B18, comunicaciones B19, hardware, PL/SIL ni validación física.

B16 implementó los estados y comandos descritos en `docs/04-modulos/estados-comandos-B16.md`; sus cabeceras están en `include/controlcore/state/` e `integration/control_task.hpp`. Incluye la máquina BOOT/SELF_TEST/DISABLED/READY/ENABLED/RUNNING/STOPPING/FAULT/RECOVERY, validación y arbitraje de comandos, habilitación efectiva, atascada baja/alta, prioridad de B15, reset condicionado y ausencia de reanudación automática; no incluye configuración B17, diagnóstico B18, comunicaciones B19, hardware, PL/SIL ni validación física.

B17 implementó la configuración, persistencia y acceso descritos en `docs/04-modulos/configuracion-B17.md`; sus cabeceras están en `include/controlcore/config/`, `include/controlcore/api/` e `integration/configuration_task.hpp`. Incluye configuración versionada con SHA-256, validación, doble ranura no volátil, escritura atómica, recuperación y reprovisión controlada, matriz C1/C2/C3, aplicación verificada y reversión, roles con sesión, auditoría append-only con retención anual, frontera PostgreSQL propiedad de la API y bloqueo de cambios ante indisponibilidad central; no incluye B19–B38, hardware, PL/SIL ni validación física; PostgreSQL real se verificó en B18.

B18 implementó el diagnóstico, los eventos y las alarmas descritos en `docs/04-modulos/diagnostico-B18.md`; sus cabeceras están en `include/controlcore/diagnostics/`, `include/controlcore/api/postgres_diagnostics_repository.hpp` e integración con B13–B17. Incluye eventos operativos, fallas, protecciones, alarmas y transiciones con identificación, tiempo, severidad, origen, estado, código, causa, contexto, correlación e integridad SHA-256; ciclo de alarma con activación, reconocimiento, resolución y persistencia sin anular protecciones; retención de 90 días y un año; consulta cronológica autorizada; diagnóstico pasivo; PostgreSQL 18.7 real aislado con migraciones, transacciones, append-only, indisponibilidad y reconexión; no incluye B19–B38, hardware, PL/SIL ni validación física.

B19 implementó las comunicaciones y la integración industrial descritas en `docs/04-modulos/comunicaciones-B19.md`; sus cabeceras están en `include/controlcore/communication/` e integración con B10–B18. Incluye mensajes de aplicación con secuencia de trama, marca temporal, correlación e integridad SHA-256; supervisión de pérdida, mensajes inválidos, duplicados, obsoletos y fuera de secuencia; reconexión controlada y resincronización; comandos encaminados a B16, configuración a B17 y alarmas a B18 sin duplicar su lógica; respuesta segura ante pérdida sin reanudación automática; Modbus RTU sobre el mapa aprobado y supervisión de actividad; reutilización de drivers B11 y escenarios B12; no incluye B20–B38, hardware, PL/SIL ni validación física.

B20 implementó la aplicación y la interfaz descritas en `docs/04-modulos/aplicacion-B20.md`; sus artefactos están en `api/`, `ui/`, `bindings/` e `include/controlcore/api/runtime.hpp`. Incluye API FastAPI REST/WS, autenticación local con sesiones, token y bloqueo, roles Operador/Técnico/Administrador, interfaz React/TypeScript, comandos con etapas, configuración y auditoría B17, eventos y alarmas B18, comunicación y degradación visibles, y persistencia PostgreSQL 18.7 propiedad de la API con append-only. No incluye B21–B38, hardware, validación física, PL/SIL ni validación de producción.

B21 validó integralmente B6–B20 en simulación y cerró la Fase III en alcance virtual; la evidencia, la matriz de 53 requisitos y las anomalías corregidas están en `docs/05-validacion/validacion-integral-B21.md` y `docs/05-validacion/matriz-cumplimiento-B21.md`. Incluye Playwright, persistencia de usuarios/sesiones, autonomía e indisponibilidad de PostgreSQL, determinismo y prioridad de protecciones. Sin validación física, industrial, PL/SIL ni aceptación de riesgos; B22–B38 pendientes de autorización.

B14-002 implementó el control de las siete familias y dieciséis variantes en `docs/04-modulos/control-multifamilia-B14-002.md`; cabeceras en `include/controlcore/control/`, `protection/family_guard.hpp`, `integration/family_bench.hpp`, `integration/multi_axis.hpp` y `api/family_runtime.hpp`. Reabre B14–B21 sin invalidar evidencias y no declara la fase virtual completa.

B19-002 implementó Ethernet, Modbus TCP, PROFINET RT y el subconjunto OPC UA en `docs/04-modulos/protocolos-B19-002.md`; cabeceras en `include/controlcore/communication/`.

B19-003 implementó las plataformas virtuales ESP32-S3 y S7-1200 G2 en arquitecturas A, B y C en `docs/04-modulos/plataformas-B19-003.md`; cabecera en `include/controlcore/platform/`.

B22 v0.3 fue aprobado: catálogo de equipos operables para las siete familias y 16 variantes, requisitos eléctricos/térmicos/mecánicos/de sensado/comunicaciones, separación de componentes propios y externos, validación modular M0–M5 (HIL, potencia LV, potencia HV con máquinas externas, comunicaciones compartidas, EMC/seguridad acreditados y piloto) y BOM de adquisiciones justificadas en `docs/04-modulos/bom-B22/`. La aprobación no autoriza compras, energización, pruebas físicas ni inicio de B23.

B24 software implementó el firmware portable y los adaptadores descritos en `docs/04-modulos/firmware-B24.md`; cabeceras en `include/controlcore/firmware/` y fuentes en `firmware/esp32s3/` y `firmware/plc-scl/`. Incluye runtime sobre el núcleo C++20, HAL host/ESP32, persistencia de doble ranura, watchdog, estado seguro y equivalente SCL. B25 software implementó la frontera HIL y el enlace de dispositivo en `docs/04-modulos/integracion-software-B25.md`; cabeceras en `include/controlcore/integration/device_backend.hpp` y `platform_device_link.hpp`. B27 software documentó robustez y métricas en `docs/04-modulos/robustez-B27.md`. Los adaptadores ESP32-S3 fueron compilados y enlazados con ESP-IDF v5.4.5; el SCL sigue bloqueado por la ausencia de TIA Portal propietario. No hay flasheo, energización, HIL real, WCET, jitter ni validación física.

Los archivos que se incorporen en el futuro deberán contar con la autorización correspondiente y no deberán interpretarse como especificaciones aprobadas por el solo hecho de encontrarse en el repositorio.

## 3. Contenido esperado de cada especificación

Cuando se autorice el desarrollo de un módulo, su especificación deberá establecer, según corresponda:

- Propósito y alcance.
- Responsabilidades y límites.
- Requisitos aplicables.
- Entradas y salidas.
- Interfaces y contratos.
- Estados y comportamiento esperado.
- Condiciones de error y comportamiento ante fallas.
- Restricciones técnicas y de seguridad.
- Dependencias.
- Criterios de verificación y aceptación.

La especificación deberá cumplir la definición de terminado establecida en `docs/00-gobierno/definicion-de-terminado.md`.

## 4. Relación con otros documentos

- `README.md`
- `AGENTS.md`
- `docs/00-gobierno/metodologia-diseno.md`
- `docs/00-gobierno/definicion-de-terminado.md`
- `docs/02-arquitectura/`
- `docs/03-seguridad-industrial/`
- `docs/05-validacion/`

## 5. Criterio de incorporación

La incorporación de un módulo requerirá:

1. Alcance autorizado por el responsable del proyecto.
2. Requisitos e interfaces suficientemente definidos.
3. Identificación de riesgos aplicables.
4. Criterios de aceptación verificables.
5. Registro de las decisiones relevantes.

La existencia de este índice no autoriza la implementación de ningún módulo ni selecciona tecnologías o componentes.

---

**ControlCore — makeAutomatic**
*Ingeniería, automatización y desarrollo de soluciones industriales.*
