# Gestión de estados y comandos — B16

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B16
**Decisiones:** ADR-003; ADR-005; RF-001; RF-002; RF-022; P-B35-12; P-B35-13
**Límites:** Estados, comandos y habilitación virtual sobre B13–B15. Sin configuración B17, diagnóstico B18, comunicaciones B19, hardware, validación física, PL/SIL ni aceptación de riesgos.

## 1. Alcance

Biblioteca C++20 header-only:

- `include/controlcore/state/state_machine.hpp`: máquina de estados aprobada, condiciones de habilitación, transiciones y registro.
- `include/controlcore/state/command.hpp`: validación, arbitraje, secuenciación, rechazo y trazabilidad de comandos.
- `include/controlcore/integration/control_task.hpp`: composición de B14, B15 y B16, cadena de habilitación efectiva y detección de discrepancias.
- `tests/test_state.cpp`: pruebas de estados, comandos, habilitación, discrepancias y prioridad de protecciones.

No implementa configuración, autenticación de usuarios, persistencia, diagnóstico de eventos, comunicaciones de aplicación ni protecciones de máquina.

## 2. Estados y transiciones

`BOOT → SELF_TEST → DISABLED → READY → ENABLED → RUNNING → STOPPING → READY/DISABLED`; `FAULT → RECOVERY → DISABLED`.

| Transición | Condición | Causa registrada |
|---|---|---|
| BOOT → SELF_TEST | Arranque | `PowerOn` |
| SELF_TEST → DISABLED | Configuración válida y autodiagnóstico correcto | `SelfTestPassed` |
| SELF_TEST → FAULT | Configuración o autodiagnóstico inválido | `SelfTestFailed` |
| DISABLED → READY | Condiciones verificadas | `ConditionsVerified` |
| READY → ENABLED | Orden válida, autorizada y siete condiciones | `EnableCommand` |
| ENABLED → RUNNING | Referencia válida y condiciones mantenidas | `StartCommand` |
| ENABLED/RUNNING → STOPPING | Parada, deshabilitación o pérdida de condición | `StopCommand`; `DisableCommand`; `ConditionsLost` |
| STOPPING → READY/DISABLED | Parada confirmada con evidencia | `StopConfirmed`; `ConditionsVerified` |
| Cualquiera → FAULT | Protección B15, falla de cadena o stop no confirmado | `ProtectionFault`; `ChainFault` |
| FAULT → RECOVERY | Reset autorizado y condiciones de seguridad | `ResetCommand` |
| RECOVERY → DISABLED | Falla eliminada y condiciones verificadas | `RecoveryComplete` |

No hay transiciones implícitas. Cada transición se registra con estado origen, destino, causa e instante. El autodiagnóstico recibe el resultado de B13/B15/B17; B16 implementa el estado y la transición, no el contenido físico del ensayo.

## 3. Condiciones de habilitación

Las siete condiciones aprobadas son:

1. Estado `READY`.
2. Configuración válida.
3. Sensores válidos (`supervision_valid` de B15: corriente, bus y ambas temperaturas).
4. Protecciones sin falla (`protections_clear`: sin disparo ni enclavamiento B15).
5. Cadena de habilitación verificada (lectura válida de la línea).
6. Autorización de la orden.
7. Sin discrepancia entre habilitación solicitada, emitida y efectiva.

`DISABLED → READY` exige las condiciones 2–5 y 7. `READY → ENABLED` exige las siete, incluida la autorización de la orden. `FAULT` y `RECOVERY` no permiten habilitación.

## 4. Comandos

| Tipo | Estados válidos | Efecto |
|---|---|---|
| `Enable` | READY | Verifica las siete condiciones y habilita la cadena |
| `Start` | ENABLED | Valida referencia y pasa a RUNNING |
| `Stop` | ENABLED/RUNNING | Parada controlada; STOPPING |
| `Disable` | READY/ENABLED/RUNNING/STOPPING | Deshabilita; desde movimiento pasa por STOPPING |
| `Reset` | FAULT/RECOVERY | Restablecimiento autorizado y condicionado |

Cada comando recorre y registra: **recepción, validación, aceptación, ejecución y resultado verificado**. El árbitro rechaza y registra:

- formato inválido (secuencia cero, referencia no finita o fuera de ±3000 rpm, marca temporal futura);
- no autorizado;
- duplicado (misma secuencia y origen);
- fuera de secuencia (secuencia menor que la última del origen);
- obsoleto (antigüedad >100 ms, ejecución máxima aprobada);
- conflicto (p. ej., `Stop`/`Disable` frente a `Start`/`Enable`);
- estado inválido;
- bloqueo de seguridad;
- cola llena;
- falla de ejecución o de verificación.

La cola es acotada y determinista. La prioridad es `Disable > Stop > Reset > Enable > Start`, con prioridad local sobre remota. Las protecciones no son comandos: B15 tiene prioridad absoluta y una orden ordinaria no puede anular una parada o un enclavamiento. La confirmación de ejecución es inmediata para transiciones de estado; la habilitación efectiva se verifica por lectura de la cadena dentro de 100 ms (≤200 ms aprobados). La retención de 90 días y el registro estructurado corresponden a B18.

## 5. Habilitación efectiva y discrepancias

`ControlTask` calcula:

- **solicitada:** estado `ENABLED`/`RUNNING` y B15 permite potencia;
- **emitida:** escritura en PWM y línea de habilitación;
- **efectiva:** lectura de la línea.

Si la habilitación es solicitada y emitida pero la lectura permanece baja durante 100 ms, se enclava `ChainFault` y se pasa a `FAULT` (habilitación atascada baja). Si se solicita deshabilitar y la línea permanece alta durante 20 ms, se enclava la misma falla (atascada alta). Una lectura fallida durante 100 ms también produce falla. B15 conserva su propia detección `EnableReadback`; B16 no la sustituye.

En `FAULT` la potencia se escribe deshabilitada y no se vuelve a habilitar automáticamente. El reset exige autorización, autodiagnóstico superado, configuración válida, falla B15 eliminada, cadena leída baja y condiciones de seguridad; después pasa por `RECOVERY → DISABLED`, nunca directamente a `ENABLED`.

## 6. Integración y prioridad

`ControlTask` ejecuta en la tarea de 1 ms:

1. B14/B15 (`SupervisedMotionTask`) actualiza regulación, medición y protecciones.
2. B16 construye la vista de seguridad desde B15.
3. La máquina de estados procesa condiciones y transiciones.
4. El árbitro procesa como máximo un comando pendiente.
5. Se aplica la habilitación efectiva y se verifica la cadena.

B15 se ejecuta primero y puede retirar potencia; B16 nunca habilita si hay disparo, enclavamiento, supervisión inválida o discrepancia. Una parada B15 se refleja en `STOPPING` o `FAULT` según haya enclavamiento. `STOPPING → READY/DISABLED` solo ocurre con `stop_confirmed` de B15; sin evidencia de velocidad no se declara parada. `Stop`/`Disable` usan la parada externa de B15 y no sustituyen su lógica.

## 7. Verificación ejecutada

`make test` ejecuta B6–B16: **154 casos y 1563 comprobaciones, 0 fallos**. B16 aporta **12 casos y 133 comprobaciones**.

B16 cubre: transiciones permitidas y prohibidas; autodiagnóstico correcto/fallido; las siete condiciones por separado; `READY`/`ENABLED`/`RUNNING`/`STOPPING`/`FAULT`/`RECOVERY`; comandos válidos, no autorizados, duplicados, fuera de secuencia, obsoletos, conflictivos, con referencia inválida, en estado inválido y con cola llena; etapas recepción/validación/aceptación/ejecución/verificación; habilitación efectiva; atascada baja y alta; reset durante falla presente, después de eliminarla y tras autodiagnóstico fallido; prioridad de B15; parada sin evidencia; ausencia de reanudación automática.

Las pruebas usan HAL simulado y no demuestran plazos, jitter, niveles eléctricos ni comportamiento de la cadena física.

## 8. Trazabilidad

| Requisito | Aporte B16 | Límite |
|---|---|---|
| RF-001 | Siete condiciones, habilitación efectiva y discrepancias | Configuración B17; cadena física B22/B24 |
| RF-002 | Validación, arbitraje, secuencia, rechazo y etapas | Retención 90 días y registro B18; origen/autorización de usuario B17 |
| RF-003 | Parada normal, controlada y de protección distinguibles | Matriz física de paradas en B22 |
| RF-004 | Parada confirmada solo con evidencia B15 | Validación física B26 |
| RF-022 | Reset autorizado, falla eliminada y `RECOVERY → DISABLED` | Autorizaciones concretas B17/B22 |
| SR-001 | Habilitación solo con condiciones y sin fallas latcheadas | Independencia física B22 |
| SR-002 | Comandos validados, arbitrados y rechazados | Autenticación y permisos B17 |
| SR-003 | Protecciones prevalecen sobre comandos | Sin validación física |
| SR-004 | No se declara parada sin evidencia | B15/B22 |

## 9. Límites y pendientes

- Sin B17: configuración, autorización de usuarios, persistencia y criticidad quedan fuera.
- Sin B18: registro estructurado, correlación y retención de 90 días quedan fuera; B16 conserva un historial acotado en memoria.
- Sin B19: comunicaciones de aplicación, timeouts y origen remoto real quedan fuera.
- El autodiagnóstico recibe un resultado; su contenido físico pertenece a B13/B15/B17/B22.
- Sin hardware ni B22/B24: no se demuestran plazos, jitter, niveles de la línea de habilitación, cadena de seguridad ni protecciones independientes.
- Sin B21, validación física, PL/SIL, evaluación o aceptación de riesgos. No se declara aptitud industrial.

## 10. Referencias

- `include/controlcore/state/`
- `include/controlcore/integration/control_task.hpp`
- `tests/test_state.cpp`
- `docs/02-arquitectura/arquitectura-firmware.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/04-modulos/proteccion-B15.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/03-seguridad-industrial/requisitos-seguridad.md`
- `docs/06-decisiones/decision-B16-001-estados-comandos.md`
- `docs/07-roadmap/plan-maestro.md`
