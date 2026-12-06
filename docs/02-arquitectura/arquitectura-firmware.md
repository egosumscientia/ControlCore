# Arquitectura de firmware y núcleo — ControlCore

**Versión:** 1.1 · **Estado:** Línea base B3 aprobada; adaptación B22 en propuesta · **Fase:** B3/B22 · **Fecha:** 2026-12-06 · **Aprobación B3:** DEC-GOB-033 · **Decisión B22:** DEC-B22-001 (propuesta)
**Decisiones:** ADR-002; ADR-003; ADR-005; P-B35-01 a P-B35-23

## 1. Alcance

Núcleo C++20 portable y futura adaptación física. Sin selección de microcontrolador, RTOS ni componentes; plataforma en B22, adaptación en B24.

## 2. Módulos

Planificador; máquina de estados; árbitro de comandos; movimiento; PI; medición; supervisión; protecciones; configuración/auditoría; HAL. Cada uno con una responsabilidad y sin acceso a PostgreSQL ni UI.

## 3. Estados

`BOOT → SELF_TEST → DISABLED → READY → ENABLED → RUNNING → STOPPING → READY/DISABLED`; `FAULT → RECOVERY`.

| Transición | Condición |
|---|---|
| SELF_TEST → DISABLED | Configuración válida y autodiagnóstico correcto |
| DISABLED → READY | Condiciones de habilitación verificadas |
| READY → ENABLED | Orden válida y autorizada |
| ENABLED → RUNNING | Referencia válida y condiciones mantenidas |
| RUNNING → STOPPING | Parada o pérdida de condición |
| Cualquiera → FAULT | Protección o falla crítica |
| FAULT → RECOVERY → DISABLED | Falla eliminada, condiciones y autorización |

Sin transiciones implícitas. Toda transición registra causa y resultado.

## 4. Planificación

Protecciones 1 ms (prioridad 1); control y medición 1 ms (2); supervisión 10 ms (3); configuración/telemetría 100 ms (4); watchdog 10 ms independiente. La protección no espera al control y no puede posponerse.

## 5. Separación

| Responsabilidad | Deshabilita potencia | Omisible |
|---|---|---|
| Control | No por sí solo | No en operación |
| Supervisión | No directamente | No |
| Protección | Sí | Nunca |
| Cadena física | Sí | Nunca, si el riesgo lo exige |

## 6. Memoria, errores y determinismo

Sin asignación dinámica en el camino de control; colas acotadas; sin excepciones no controladas ni valores de reemplazo. Configuración inválida → sin habilitación. Comunicación perdida → respuesta aprobada, sin reanudación automática. Reloj virtual, orden fijo, semilla y hash de estado. La identidad bit a bit aplica solo al entorno virtual; en físico se exige plazo de 1 ms y jitter acotado, verificable en B24.

## 7. Configuración y adaptación

Cargar → validar → verificar integridad → conservar versión anterior en la ranura no activa del controlador → aplicar en estado permitido → verificar → registrar → revertir si falla. Las ranuras no dependen de PostgreSQL. Adaptación física: implementar IF-HAL, watchdog de hardware, verificar cadena de habilitación y protecciones independientes. No autorizada.

## 8. Adaptación física B22 (propuesta)

| Contrato | Implementación propuesta |
|---|---|
| GPIO/PWM | ESP-IDF GPIO y MCPWM a 20 kHz; dirección y habilitación a VNH5019 |
| ADC | ADS8688 por SPI, 16 bits, 8 canales; no ADC interno para señales críticas |
| Encoder | PCNT para cuadratura; captura MCPWM a 80 MHz para M/T |
| UART/RS-485 | UART + ADM2483 aislado, 115200 8E1 |
| SPI/I²C | ADS8688, W5500, FRAM, microSD; FRAM y sensores auxiliares |
| Persistencia | NVS dos ranuras + FRAM; SHA-256; escritura atómica |
| Watchdog | Task watchdog + TPS3823 externo sobre la cadena de habilitación |
| Tiempo | Tarea de control prioritaria a 1 ms; integración 100 µs; medir WCET y jitter en B24 |

El núcleo mantiene doble precisión; el ESP32-S3 tiene FPU de precisión simple. B24 debe medir el coste de `double` y decidir entre mantenerlo con presupuesto verificado o migrar el lazo a `float` con análisis de error. No se declara equivalencia numérica ni determinismo físico.

El puerto SCL/TIA es una reimplementación funcional para el PLC, no una traducción automática; requiere pruebas de equivalencia y análisis de divergencia. La integración industrial usa Modbus TCP/OPC UA; el núcleo no depende de APIs Siemens. Detalle en `docs/04-modulos/seleccion-componentes-B22.md` §5.

## 9. Pendientes

P-B35-03/04, 12, 13 y 14. B6 verificado en simulación; sin pruebas físicas ni de firmware real. La adaptación ESP32, el watchdog físico, la persistencia y el puerto SCL se verifican en B24/B25.

## 10. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — Determinismo virtual frente a garantías físicas; ranuras locales.
- 0.3 — 2026-12-06 — B22: adaptación propuesta a ESP32-S3 y equivalencia SCL/TIA; límites de punto flotante, watchdog y determinismo; sin implementación ni pruebas.
