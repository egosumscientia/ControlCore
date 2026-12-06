# Arquitectura de firmware y núcleo — ControlCore

**Versión:** 0.1 · **Estado:** Propuesta · **Fase:** B3 · **Fecha:** 2026-12-06 · **Aprobación:** Pendiente
**Decisiones:** ADR-002; ADR-003; ADR-005

## 1. Alcance

Núcleo C++20 portable y futura adaptación física. Sin selección de microcontrolador, RTOS ni componentes; plataforma en B22, adaptación en B24.

## 2. Módulos

Planificador; máquina de estados; árbitro de comandos; movimiento; PI; medición; supervisión; protecciones; configuración/auditoría; HAL. Cada uno con una responsabilidad y sin acceso a SQLite ni UI.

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

Sin asignación dinámica en el camino de control; colas acotadas; sin excepciones no controladas ni valores de reemplazo. Configuración inválida → sin habilitación. Comunicación perdida → respuesta aprobada, sin reanudación automática. Reloj virtual, orden fijo, semilla y hash de estado.

## 7. Configuración y adaptación

Cargar → validar → verificar integridad → conservar versión anterior → aplicar en estado permitido → verificar → registrar → revertir si falla. Adaptación física: implementar IF-HAL, watchdog de hardware, verificar cadena de habilitación y protecciones independientes. No autorizada.

## 8. Pendientes

P-B35-03/04, 12, 13 y 14. Sin pruebas ejecutadas.

## 9. Historial

- 0.1 — 2026-12-06 — B3.
