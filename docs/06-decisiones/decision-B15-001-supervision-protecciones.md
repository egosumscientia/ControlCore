# DEC-B15-001 — Supervisión y funciones de protección

**Fecha:** 2026-12-06 · **Bloque:** B15 · **Estado:** Implementada en B15; sujeta a aprobación formal del responsable.

## 1. Contexto

El diseño técnico aprobado (`docs/04-modulos/diseno-tecnico.md`) fija las protecciones, umbrales, tiempos, histéresis del 2 %, prioridades y estados seguros. B5 aprueba SR-001 a SR-014 y SS-01 a SS-08. B13 aporta núcleo y HAL; B14 aporta el PI, la medición M/T, la envolvente y la tarea de 1 ms. B15 debe supervisar, enclavar y responder sin implementar B16–B38.

## 2. Decisión

- Separar límites (`protection/limits.hpp`), decisión determinista (`protection/supervisor.hpp`) e integración HAL (`integration/supervised_motion_task.hpp`).
- Evaluar todas las protecciones en la tarea de 1 ms, después de B14 y antes de escribir la actuación, para que la protección tenga prioridad en el mismo ciclo.
- Aplicar las respuestas aprobadas: alarma/limitación, parada controlada o deshabilitación inmediata; toda falla de parada enclava y exige restablecimiento explícito.
- Aplicar histéresis del 2 % al desactivar condiciones y al verificar el restablecimiento.
- Operacionalizar bloqueo, pérdida de carga, aceleración, inversión y pérdida de alimentación con las definiciones de `proteccion-B15.md`; no se modifican los umbrales y tiempos aprobados.
- Tratar corriente o tensión de bus inválida como `SensorInvalid` (20 ms, deshabilitación).
- Tratar la pérdida de observabilidad térmica del motor y de la electrónica de potencia como protección propia: inhibición inmediata de habilitación y nuevas órdenes; a los 100 ms (tiempo térmico aprobado), parada controlada y bloqueo térmico (SS-04). No se sustituye la medición inválida ni se introduce un umbral nuevo. El restablecimiento exige sensor válido y temperatura por debajo del aviso con histéresis del 2 %. La obsolescencia detectable por el HAL (`NotReady`, error, `valid=false`, `out_of_range`) dispara; un valor congelado declarado válido queda como brecha para B22/B24.
- Inhibir `power_enable_permitted` y `motion_permitted` de inmediato mientras `supervision_valid` sea falso (corriente, bus o temperaturas inválidas), sin esperar al temporizador de disparo.
- Verificar la deshabilitación efectiva mediante lectura de la línea de habilitación; una línea atascada alta o una lectura fallida enclava `EnableReadback`.
- Añadir a B14 el método aditivo `force_reference()` para fijar referencia y objetivo a cero y reiniciar el integrador del PI al retirar potencia; evita una reanudación con referencia o integrador obsoletos y no cambia el comportamiento previo.
- Reutilizar los 22 escenarios de planta B12; 13 exponen las variables supervisadas y se ejecutan con el observador del supervisor. No se crean escenarios nuevos.
- No implementar habilitación, árbitro de comandos, estados, configuración, diagnóstico, comunicaciones, protecciones de máquina ni parada de emergencia por hardware.

## 3. Consecuencias

- `make test` ejecuta B6–B16: 154 casos, 1563 comprobaciones, 0 fallos; B15 aporta 19 casos y 330 comprobaciones y B16 12 casos y 133 comprobaciones. La cobertura diagnóstica posterior se registra en DEC-B15-002.
- La respuesta se verifica con resolución de 1 ms en simulación; no se demuestran plazos, jitter ni niveles físicos.
- La pérdida de observabilidad térmica ya no es una brecha: dispara con parada controlada y bloqueo térmico. La cobertura diagnóstica de frescura, coherencia y plausibilidad se añade en DEC-B15-002. Permanecen como brechas el congelamiento térmico/de bus sin redundancia y la supervisión de comunicaciones (B19); la habilitación atascada baja se implementa en B16. B17–B19 conservan sus responsabilidades.
- Sin B22, B21, validación física, PL/SIL, evaluación o aceptación de riesgos. La implementación no declara aptitud industrial.

## 4. Referencias

- `docs/04-modulos/proteccion-B15.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/03-seguridad-industrial/requisitos-seguridad.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/04-modulos/control-movimiento-B14.md`
- `docs/04-modulos/escenarios-B12.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §7, §9 y §10
