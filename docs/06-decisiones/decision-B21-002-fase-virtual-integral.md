# DEC-B21-002 — Fase virtual integral y reordenamiento de B33–B38

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Decisión:** DEC-B21-002  
**Fecha:** 2026-12-06  
**Estado:** Aprobada por mandato expreso del responsable del proyecto  
**Alcance:** Planificación, desarrollo virtual, validación virtual e interfaz  
**Bloques afectados:** B14–B21 (reapertura), B22–B32 (suspensión), B33–B38 (reordenamiento virtual)

## 1. Contexto

El cierre de B21 declaró la Fase III completada en simulación y difirió B33–B38 hasta después de la integración física y la liberación comercial (B32). Esa secuencia no cubría íntegramente las capacidades previstas del producto antes de adquirir componentes, energizar equipos o iniciar integración física. La desviación impedía validar el control, la regulación y la integración de las siete familias de motores, el control multieje, las arquitecturas ESP32/PLC y los protocolos industriales previstos.

## 2. Decisión

1. **Reabrir B14–B21** en su alcance multifamilia y de validación virtual integral, sin invalidar las evidencias existentes de B6–B21. Las evidencias previas se conservan y las nuevas pruebas se añaden.
2. **Reordenar el alcance virtual de B33–B38 antes de B22**, conservando sus identificadores, trazabilidad, historial y dependencias. El alcance físico de esos bloques permanece pendiente y sujeto a autorización independiente.
3. **Suspender B22–B32** hasta completar la fase virtual integral. La documentación y los BOM de B22 se conservan como referencias no aprobadas.
4. **No iniciar B22, no comprar componentes, no energizar equipos y no ejecutar integración física.** La validación virtual no sustituye la validación física.
5. La fase virtual solo podrá declararse completa cuando todas las capacidades previstas estén implementadas e integradas, con criterios virtuales superados y sin brechas virtuales pendientes. Las verificaciones que requieran hardware, instrumentación, herramientas propietarias o evaluación normativa se mantendrán separadas.

## 3. Consecuencias

- La secuencia vigente es: B14–B21 reabiertos → B33–B38 virtuales → cierre virtual integral; B22–B32 permanecen suspendidos.
- El plan maestro pasa a versión 0.23 y registra la Fase III-B.
- El alcance de B33–B38 virtual incluye paso a paso, BLDC, servomotores, inducción/síncronos, control multieje e interfaces/protocolos adicionales.
- Las decisiones de componentes de B22 no se consideran aprobadas ni habilitan adquisiciones.
- Toda brecha virtual demostrada mantiene abierta la fase; no se reduce el alcance para declarar cumplimiento.

## 4. Trazabilidad

- Plan maestro: `docs/07-roadmap/plan-maestro.md` §4.3.1 y §7.
- Requisitos: `docs/01-requisitos/requisitos-funcionales.md`, `requisitos-no-funcionales.md`, `restricciones-sistema.md`.
- Criterios: `docs/05-validacion/criterios-aceptacion.md` y `criterios-aceptacion-familias.md`.
- Evidencia: `docs/05-validacion/validacion-virtual-integral-B21-002.md` y `matriz-cobertura-virtual-integral.md`.
- Implementación: `include/controlcore/control/`, `integration/family_bench.hpp`, `integration/multi_axis.hpp`, `communication/`, `platform/`, `api/family_runtime.hpp`.
- Registro: `docs/06-decisiones/registro-decisiones.md`.

## 5. Límites

La decisión no declara aptitud industrial, conformidad normativa, PL/SIL ni aceptación de riesgos. No autoriza energización ni pruebas físicas. Los parámetros del banco virtual no son límites industriales aprobados.

## 6. Ampliación 2026-12-06 — brechas B17/B18/B19/B33

Se completaron y verificaron: configuración multifamilia persistente (B17) con validación, autorización, aplicación, auditoría y recuperación PostgreSQL; diagnóstico de familia persistido y visible por API/UI (B18); Modbus TCP y OPC UA sobre socket TCP real; PROFINET controlador-dispositivo virtual con IO cíclica, DCP y watchdog; corrección de la dependencia circular B21/B33–B38.

La fase III-B **no se cierra**: persisten el microstepping y seguimiento angular de paso a paso de dos fases, la precisión de inducción/síncrona/SRM y las pilas completas PROFINET/OPC UA. Estas brechas se documentan en `docs/05-validacion/matriz-cobertura-virtual-integral.md`. B22–B32 permanecen suspendidos; no hay compras, energización ni integración física.

## 7. Cierre 2026-12-06 — Fase III-B en alcance virtual

Se completaron y verificaron las brechas virtuales restantes:

1. Paso a paso de dos fases con referencias sinusoidales en cuadratura, regulación por fase, conmutación cerrada sobre el ángulo medido, seguimiento angular, resolución relativa de 0,01 rad y detección de pérdida de pasos.
2. Corrección demostrada de los modelos y reguladores: signo del par de inducción, modelo síncrono en el marco del rotor con control orientado por campo, ajuste de frecuencia y amortiguamiento del SRM. Los errores medios quedan en 0,71 % (inducción), 0,043 % (síncrona) y 1,72–2,92 % (SRM), con carga, inversión y estabilidad verificadas.
3. PROFINET: IO cíclica, DCP Identify/Set, GSDML, diagnóstico/alarmas, watchdog, RT/IRT temporal y transporte de tramas completas sobre socket local real.
4. OPC UA: sesiones, autenticación y autorización por rol, suscripciones, eventos, métodos, datos y transporte TCP real; las políticas cifradas y la conformidad se separan como límites normativos.
5. Validación integral de las dieciséis variantes, multieje, arquitecturas ESP32/PLC y cadena B13–B20.

La Fase III-B queda **cerrada en alcance virtual**. Las limitaciones exclusivamente físicas y normativas se mantienen separadas y no se les atribuye cumplimiento. B22–B32 siguen suspendidos; no hay compras, energización ni integración física.
