# Supervisión y funciones de protección — B15

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B15
**Decisiones:** ADR-003; ADR-005; P-B35-07 a P-B35-09; P-B35-12; P-B35-13
**Límites:** Protecciones virtuales sobre B6–B14. Sin estados/comandos B16, configuración B17, diagnóstico B18, comunicaciones B19, hardware, validación física, PL/SIL ni aceptación de riesgos.

## 1. Alcance

Biblioteca C++20 header-only:

- `include/controlcore/protection/limits.hpp`: umbrales, tiempos, histéresis, identificadores, severidades, respuestas y códigos de falla.
- `include/controlcore/protection/supervisor.hpp`: evaluación determinista, temporización, histéresis, enclavamiento, parada, confirmación y restablecimiento.
- `include/controlcore/protection/sensor_health.hpp`: frescura, coherencia y plausibilidad de las muestras analógicas, sin dependencia del simulador.
- `include/controlcore/integration/supervised_motion_task.hpp`: composición con `MotionTask` B14, lectura HAL, limitación de duty, deshabilitación efectiva y verificación de readback.
- `tests/test_protection.cpp`: pruebas unitarias, integración de lazo cerrado y reutilización de escenarios B12.

No implementa habilitación, árbitro de comandos, máquina de estados, configuración, diagnóstico, comunicaciones de aplicación ni protecciones de máquina o instalación.

## 2. Parámetros aprobados

| Protección | Umbral | Tiempo | Respuesta | Estado seguro |
|---|---|---:|---|---|
| OC preventiva | 5,5 A | 100 ms | Alarma y limitación | — |
| OC temporizada | 7,5 A | 100 ms | Parada controlada y enclavamiento | SS-02 |
| OC instantánea | 10 A | 5 ms | Deshabilitación y enclavamiento | SS-02 |
| Sobretensión | 27,6 V | 10 ms | Deshabilitación y enclavamiento | SS-03 |
| Subtensión | 20,4 V | 50 ms | Deshabilitación y enclavamiento | SS-03 |
| Motor | 100/115 °C | 100 ms | Aviso / parada controlada | SS-04 |
| Potencia | 80/95 °C | 100 ms | Aviso / parada controlada | SS-04 |
| Observabilidad térmica motor | muestra inválida, fuera de rango, error de lectura o no lista | 100 ms | Inhibición inmediata de habilitación; parada controlada y bloqueo térmico | SS-04 |
| Observabilidad térmica potencia | muestra inválida, fuera de rango, error de lectura o no lista | 100 ms | Inhibición inmediata de habilitación; parada controlada y bloqueo térmico | SS-04 |
| Bloqueo | desviación de la referencia con corriente ≥5,5 A | 500 ms | Deshabilitación y enclavamiento | SS-05 |
| Pérdida de carga | corriente <20 % In y velocidad >110 % ref | 200 ms | Parada controlada | — |
| Aceleración | >1,5 × perfil + 500 rpm/s | 100 ms | Parada controlada | — |
| Inversión | signo opuesto a la referencia y \|ref\| >50 rpm | 100 ms | Parada controlada | — |
| Pérdida de realimentación | sin muestra válida con potencia habilitada y \|ref\| ≥30 rpm | 20 ms | Deshabilitación; parada no confirmada | SS-01 |
| Pérdida de alimentación | bus ≤12 V o derivada ≤−2000 V/s | 10 ms | Deshabilitación; bus estable 500 ms | SS-07 |
| Sensor de corriente/tensión inválido | muestra no válida | 20 ms | Deshabilitación y enclavamiento | SS-01 |
| Falla interna / readback de habilitación | condición interna o discrepancia | 20 ms | Deshabilitación y enclavamiento | SS-08 |
| Fin de parada | <30 rpm y potencia deshabilitada | 500/200 ms | Confirmación / falla | SS-01/SS-02 |

Histéresis de 2 % al desactivar una condición y en los márgenes de restablecimiento. Prioridad de respuesta: deshabilitación inmediata > parada controlada > limitación > aviso. Ante igual prioridad se conserva la primera falla detectada; el enclavamiento no se sustituye por una falla de menor prioridad.

## 3. Definiciones operativas

- **Bloqueo:** referencia ≥30 rpm, velocidad <10 % de la referencia, corriente ≥5,5 A durante 500 ms. La corriente y la desviación distinguen el bloqueo del arranque normal.
- **Pérdida de carga:** referencia ≥30 rpm, velocidad >110 % de la referencia y corriente <20 % de 5 A durante 200 ms.
- **Aceleración:** aceleración medida >1,5 × perfil + 500 rpm/s durante 100 ms, solo con velocidad y aceleración válidas y movimiento esperado.
- **Inversión:** signo de velocidad opuesto a la referencia, \|ref\| >50 rpm y \|ω\| >1 rpm durante 100 ms. La histéresis temporal evita disparar en la inversión comandada.
- **Pérdida de realimentación:** muestra inválida u obsoleta durante 20 ms con potencia habilitada y referencia ≥30 rpm. Sin flancos en reposo la velocidad es desconocida, no cero; no se declara pérdida ni parada confirmada sin evidencia.
- **Pérdida de alimentación:** bus ≤12 V (50 % de 24 V) o derivada ≤−2000 V/s durante 10 ms. Es un umbral de implementación B15; los valores definitivos dependen de B22.
- **Sensor inválido (corriente/tensión):** corriente o tensión de bus no válida durante 20 ms. La habilitación y las nuevas órdenes se inhiben de inmediato (`supervision_valid=false`) y el disparo se produce a los 20 ms.
- **Observabilidad térmica:** muestra de temperatura del motor o de la potencia inválida, fuera de rango, con error de lectura o no lista (obsolescencia de conversión) durante 100 ms. La habilitación y las nuevas órdenes se inhiben de inmediato; a los 100 ms se inicia parada controlada y bloqueo térmico. Se usa el tiempo térmico aprobado de 100 ms; no se introduce un umbral nuevo. La medición inválida no se sustituye por una temperatura nominal.
- **Obsolescencia térmica:** se detecta cuando el HAL no entrega una conversión actualizada (`NotReady`, error de lectura, `valid=false` o `out_of_range`). Un valor congelado que el sensor siga declarando válido no es distinguible sin marca de tiempo o modelo de plausibilidad; se registra como brecha residual para B22/B24 y no se inventa un umbral.
- **Limitación preventiva:** el duty se acota al intervalo `(Ke·ω ± R·5,5 A)/V_bus`, preservando el signo. Es una limitación de mando, no una protección de sobrecorriente.
- **Fin de parada:** en parada controlada se dispone de 500 ms para alcanzar <30 rpm; después se exige potencia deshabilitada y 200 ms de confirmación. En deshabilitación inmediata no se aplica el plazo de 500 ms porque la caída libre desde 3000 rpm tarda 1,44 s; la parada solo se confirma con velocidad válida y potencia deshabilitada.

### 3.1. Frescura, coherencia y plausibilidad

`sensor_health.hpp` clasifica cada canal como `Fresh`, `Invalid`, `Stale`, `Implausible` o `Disabled`:

- **Frescura:** una conversión nueva mantiene el canal `Fresh`; la ausencia de conversión durante 20 ms lo declara `Stale`. Un valor constante con conversiones nuevas no se declara congelado: es un valor físicamente legítimo.
- **Invalidación:** `valid=false`, `out_of_range` o error de lectura se clasifican `Invalid`. No se sustituyen por valores nominales.
- **Coherencia de corriente:** se compara con la envolvente `(V_bus + Ke·|ω|)/R` y con el límite de cambio derivado de `L`; una violación es `Implausible`. La histéresis aprobada del 2 % se usa como banda.
- **Congelamiento de corriente:** si el modelo eléctrico predice un cambio superior al 2 % de 10 A y el `raw` no cambia, la muestra es `Implausible`. Se inhibe con comando saturado, corriente ≥9,8 A o coherencia deshabilitada. Los parámetros son los del perfil virtual y requieren identificación en B22.
- **Temperatura:** solo se clasifica por frescura y validez. Un valor constante es legítimo; un sensor congelado requiere redundancia o referencia térmica independiente y no se detecta sin ella.

El monitor no lanza ni enclava: la respuesta es la del supervisor (SensorInvalid, observabilidad térmica o inhabilitación de habilitación). La integración aporta `read_ok`, `raw` y valor; no modifica el contrato HAL ni lee banderas internas del simulador.

## 4. Arquitectura y prioridad

`SupervisedMotionTask` ejecuta en una tarea de 1 ms: (1) B14 actualiza medición y duty; (2) B15 lee bus, corriente y temperaturas del HAL; (3) el supervisor evalúa las protecciones; (4) B15 puede limitar el duty, ordenar parada o retirar potencia en el mismo ciclo. Las órdenes de regulación nunca prevalecen sobre una falla enclavada o una parada de protección; `set_target_rpm` devuelve `ProtectionActive` mientras el movimiento no está permitido.

La habilitación y la aceptación de nuevas órdenes requieren `supervision_valid`: corriente, tensión de bus y ambas temperaturas válidas. La pérdida de observabilidad térmica no espera al disparo de 100 ms para inhibir; `power_enable_permitted` y `motion_permitted` se anulan de inmediato y el disparo enclava la parada controlada al completarse el tiempo térmico aprobado. La configuración debe declarar ambos canales térmicos; una configuración sin ellos no satisface RF-016 y no permite habilitación.

La deshabilitación efectiva escribe duty neutro (500 ‰), `set_enabled(false)`, línea de habilitación a nivel bajo y línea de falla activa. Tras escribir la deshabilitación se lee la línea: si permanece alta o la lectura falla, se enclava `EnableReadback`. B15 no habilita potencia ni reinicia movimiento.

La adquisición analógica usa una secuencia iniciada una vez por ciclo y leída en el ciclo siguiente, compatible con el ADC B10 y con un pipeline determinista de 1 ms. Solo una muestra `Fresh` del monitor de salud habilita la protección correspondiente; `Invalid`, `Stale` e `Implausible` se tratan como supervisión inválida. Los umbrales y tiempos de la tabla se verifican directamente sobre el supervisor con resolución de 1 ms; la prueba de lazo cerrado verifica la actuación considerando ese ciclo de adquisición.

Para evitar una reanudación con referencia o integrador obsoletos, B15 añade a B14 el método aditivo `force_reference()`, que fija referencia y objetivo a cero y reinicia el integrador del PI al retirar potencia o restablecer. No cambia el comportamiento previo de B14.

El restablecimiento es explícito y solo se acepta con la falla eliminada, histéresis cumplida, bus estable 500 ms en fallas de tensión/alimentación, temperaturas por debajo del umbral de aviso y realimentación válida cuando corresponda. Para las fallas de observabilidad térmica se exige sensor válido y temperatura por debajo del umbral de aviso con histéresis del 2 %; un sensor que vuelve a ser válido pero con temperatura alta no permite el restablecimiento. No hay reanudación automática. Restablecer una falla eléctrica no confirma la parada: sin realimentación válida, `speed_known` y `stop_confirmed` permanecen falsos y B16 no debe habilitar potencia.

## 5. Cobertura efectiva y relación con B12

La cobertura B15 es cobertura de **detección, respuesta y recuperación**, no cobertura de inyección. B12 acredita 50/50 tipos de falla con activación, efecto observable y digest; B15 acredita que las variables supervisadas producen la respuesta aprobada.

| Requisito | Protecciones B15 | Peligros | Falla F-01–F-12 | Escenarios B12 reutilizados |
|---|---|---|---|---|
| RF-015 / SR-008 | OC preventiva, temporizada, instantánea; OV; UV | HZ-007, HZ-009, HZ-010, HZ-019 | F-03, F-04, F-05, F-06 | `electrical_switch_short_transient`, `electrical_power_loss_persistent`, `electrical_phase_loss_branch_short`, `electrical_open_switch_diode` |
| RF-016 / SR-009 | Aviso/parada térmica y pérdida de observabilidad térmica de motor y potencia | HZ-012 | — (térmica no figura en F-01–F-12) | `thermal_overload_high_ambient`, `thermal_cooling_degraded` |
| RF-017 / SR-010 | Bloqueo, pérdida de carga | HZ-007, HZ-008 | F-08, F-09 | `mechanical_load_jam_transient`, `mechanical_load_loss_persistent`, `mechanical_brake_stuck` |
| RF-018 / SR-005 | Aceleración, inversión | HZ-005, HZ-006 | — | Pruebas B15 de lazo cerrado |
| RF-019 / SR-011 | Sensor inválido, falla interna, readback | HZ-015, HZ-016 | F-11 | `sensory_sensor_disconnected`, `sensory_sensor_stuck_and_out_of_range` |
| RF-020 / RNF-005 | Falla interna y respuesta segura | HZ-016 | F-11 | Pruebas B15 |
| RF-021 / SR-012 | Pérdida de alimentación; bus estable 500 ms | HZ-011, HZ-018 | F-12 | `electrical_power_loss_persistent` |
| RF-022 / SR-003 | Enclavamiento, restablecimiento, sin reanudación | HZ-018 | — | Pruebas B15 |
| RF-011–RF-013 / SR-006 | Pérdida de realimentación; velocidad desconocida | HZ-004, HZ-013 | F-01 | `sensory_encoder_disconnect` |

Los 35 escenarios B12 se conservan sin modificación. B15 reutiliza los 22 de planta: trece exponen bus, corriente, velocidad o temperatura y se ejecutan con el observador del supervisor; los nueve restantes son modelos de dispositivo (actuador, freno, carga, encoder o sensor aislado) sin las variables de planta supervisadas. Los 5 escenarios de comunicación y los 8 de periféricos no se duplican: su supervisión corresponde a B18/B19 y su ejecución permanece en B12. No se añadieron escenarios B12 nuevos: las pruebas de tiempo, histéresis, prioridad, parada y restablecimiento se ejecutan sobre el supervisor y sobre lazo cerrado B6/B7/B14.

### 5.1. Contraste con requisitos y estados seguros

| Referencia | Contraste |
|---|---|
| RF-002 | Las órdenes no se ejecutan con supervisión inválida: `motion_permitted=false` de inmediato y `set_target_rpm` devuelve `ProtectionActive`. |
| RF-013 | Se detectan desconexión, fuera de rango, error de lectura y falta de conversión actualizada; el valor inválido no se sustituye. |
| RF-016 | La pérdida de observabilidad térmica no elimina la protección: parada controlada y bloqueo térmico. El restablecimiento exige sensor válido y temperatura por debajo del aviso. |
| SR-001 | La habilitación se inhibe mientras `supervision_valid` sea falso. |
| SR-006 | La realimentación inválida produce respuesta segura y registrada; no se inventa una medición. |
| SR-009 | La respuesta térmica aprobada se extiende a la indisponibilidad de la medición térmica. |
| SS-04 | Parada controlada y bloqueo térmico para motor y electrónica de potencia. |
| SS-01 | No se sustituye la medición ni se confirma la parada sin evidencia; sin realimentación válida, `speed_known` y `stop_confirmed` permanecen falsos. |

## 6. Verificación ejecutada

`make test` ejecuta B6–B16: **154 casos y 1563 comprobaciones, 0 fallos**. B15 aporta **19 casos y 330 comprobaciones**; B16 aporta 12 casos y 133 comprobaciones.

B15 cubre: umbrales y ordenación; histéresis al activar/desactivar; OC preventiva, temporizada e instantánea con tiempos de 100/100/5 ms; OV 10 ms; UV 50 ms; pérdida de alimentación 10 ms y bus estable 500 ms; avisos y paradas térmicas 100 ms; pérdida de observabilidad térmica de motor y potencia (inválida y no lista/obsoleta) con inhibición inmediata de habilitación, respuesta durante operación y restablecimiento condicionado; bloqueo 500 ms; pérdida de carga 200 ms; aceleración e inversión 100 ms; pérdida de realimentación 20 ms con velocidad desconocida; sensores de corriente/tensión inválidos; falla interna y readback; límites de duty preventivos; prioridad y enclavamiento; parada controlada 500/200 ms; parada no confirmada; restablecimiento con falla presente y ausente; ausencia de reanudación automática; deshabilitación efectiva y detección de habilitación atascada; lazo cerrado nominal con escalón +100 rpm sin disparos indebidos y sobrecorriente inducida; frescura, obsolescencia de conversión, invalidez, coherencia de corriente, congelamiento de corriente con excitación, valores constantes legítimos y ausencia de falsos positivos; escenarios B12 de salud de sensores sin usar banderas de inyección; reutilización de los 22 escenarios de planta B12 con 13 aplicables.

Las pruebas verifican tiempos con resolución de 1 ms en el entorno virtual. No demuestran plazos, jitter, captura física, niveles eléctricos ni eficacia de protecciones independientes.

## 7. Límites y brechas residuales

- Sin hardware ni B22: escalado de sensores, SOA del puente, absorbedor, base temporal del encoder, aislamiento y niveles eléctricos no verificados. El arranque de la secuencia usa el primer canal configurado y lee todos los canales del ADC B10; el muestreo por canal de un HAL físico se define en B22/B24.
- La obsolescencia de adquisición (`NotReady`, error de lectura), la invalidez y el fuera de rango disparan. El congelamiento de corriente se detecta con el modelo eléctrico aprobado y excitación; un valor congelado en régimen permanente o con la coherencia deshabilitada no es distinguible de un valor legítimo.
- El congelamiento de temperatura y de tensión de bus no se detecta sin redundancia sensorial o referencia independiente; se documenta como limitación para B22/B24, sin inventar umbrales.
- La coherencia de corriente usa los parámetros del perfil virtual (R, L, Ke, 10 A, 2 %). Si B22 identifica otros parámetros, deben actualizarse o deshabilitar la coherencia; no se declara cobertura con parámetros no identificados.
- La habilitación atascada baja no se detecta en B15; B16 la implementa en `control_task.hpp` (100 ms) junto con la atascada alta (20 ms). B15 conserva su verificación de deshabilitación.
- La supervisión de comunicaciones (SR-007, SS-06) pertenece a B19; la habilitación y el árbitro de comandos (SR-001/SR-002) a B16; configuración y auditoría a B17; diagnóstico y registro a B18.
- No se implementan protecciones de máquina, resguardos, parada de emergencia por hardware ni protecciones eléctricas independientes; P-B35-13 las sitúa fuera de la barrera software única.
- La pérdida de realimentación en reposo es ambigua por diseño: sin flancos la velocidad es desconocida; no se declara cero ni parada confirmada.
- Los valores son parámetros del banco virtual; no son límites de fabricante ni de aplicación industrial.
- Sin B21, validación física, validación industrial, PL/SIL, evaluación de riesgos ni aceptación de riesgos.

## 8. Trazabilidad

| Requisito | Aporte B15 | Límite |
|---|---|---|
| RF-015, SR-008 | Protecciones de corriente y tensión con umbrales y tiempos aprobados | SOA y protecciones independientes en B22 |
| RF-016, SR-009 | Aviso, parada y pérdida de observabilidad térmica de motor y potencia | Punto de medida y clase térmica en B22; congelamiento térmico requiere redundancia |
| RF-017, SR-010 | Bloqueo y pérdida de carga discriminados | Validación con carga física en B26 |
| RF-018, SR-005 | Aceleración e inversión detectadas en 100 ms | Sin validación física |
| RF-019, SR-011 | Sensor inválido, frescura, coherencia, falla interna y readback | Congelamiento térmico/bus requiere redundancia; registro B18 |
| RF-020, RNF-005 | Respuesta segura a falla interna | Watchdog y plataforma en B22/B24 |
| RF-021, SR-012 | Pérdida de alimentación y recuperación con bus estable | Comportamiento físico de fuente en B22 |
| RF-022, SR-003 | Enclavamiento y restablecimiento condicionado | Estados/comandos en B16 |
| RF-011–RF-013, SR-006 | Pérdida de realimentación, frescura y velocidad desconocida | Captura física en B22/B24 |
| SR-001, SR-002 | Rechazo de órdenes con protección activa | Habilitación y árbitro en B16 |
| SR-004 | Confirmación de parada solo con evidencia | Validación física en B26 |

## 9. Referencias

- `include/controlcore/protection/`
- `include/controlcore/protection/sensor_health.hpp`
- `include/controlcore/integration/supervised_motion_task.hpp`
- `include/controlcore/integration/motion_task.hpp`
- `tests/test_protection.cpp`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/03-seguridad-industrial/requisitos-seguridad.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/04-modulos/control-movimiento-B14.md`
- `docs/04-modulos/escenarios-B12.md`
- `docs/06-decisiones/decision-B15-001-supervision-protecciones.md`
- `docs/06-decisiones/decision-B15-002-diagnostico-sensores.md`
- `docs/07-roadmap/plan-maestro.md`
