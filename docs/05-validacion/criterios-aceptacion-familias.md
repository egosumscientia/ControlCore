# Criterios de aceptación virtual por familia — Fase III-B

**Versión:** 2.0 · **Estado:** Criterios aplicados; Fase III-B cerrada en alcance virtual · **Fecha:** 2026-12-06 · **Decisión:** DEC-B21-002
**Límites:** Criterios del banco virtual; no son límites industriales, no sustituyen validación física y no declaran conformidad.

## 1. Condiciones comunes

- Planta B7, etapa B8 y controlador multifamilia en banco determinista; paso de simulación 5 µs; control 1 ms (paso a paso y SRM según configuración del banco).
- Sin carga externa salvo la prueba explícita de perturbación; bus 24 V nominal.
- Comando: habilitar, arrancar a la referencia, dejar estabilizar y medir la **velocidad media en una ventana de 200 ms**. La medición instantánea de máquinas conmutadas contiene rizado físico de conmutación; el regulador controla la media, como una medición industrial filtrada.
- Se exige estado RUNNING, sin enclavamiento B15, sin falla de familia y medición válida.
- **Régimen estacionario:** media de los últimos 200 ms de una traza de 3 s; error máximo 5 % respecto de la referencia.
- **Transitorio:** media móvil de 50 ms para excluir el rizado físico; sobreimpulso ≤25 % (≤75 % en paso a paso) y asentamiento dentro de ±5 % en ≤3 s, sin disparo de protecciones. El 5 % es un criterio de régimen estacionario y no se extrapola al transitorio.
- Las tolerancias no se eligen para aprobar: la banda de precisión es 5 % y las condiciones de prueba no se debilitan.

## 2. Criterios y resultados

| Familia | Referencia | Banda | Resultado |
|---|---:|---:|---|
| DC (4 variantes) | 500 rpm | ±5 % | ≤0,0001 %; cumple |
| BLDC trapezoidal | 500 rpm | ±5 % | 0,004 % medio; rizado 10 %; cumple |
| PMSM SPM/IPM | 500 rpm | ±5 % | 0 %; cumple |
| Inducción jaula/bobinado | 500 rpm | ±5 % | 0,71 %; cumple |
| Síncrona saliente/cilíndrica | 500 rpm | ±5 % | 0,043 %; cumple |
| Paso a paso 3 fases (PM/VR/híbrido) | 60 rpm | ±5 % | ≤0,0001 % medio; cumple |
| Paso a paso 2 fases (híbrido dedicado) | 60 rpm | ±5 % | 3,36 %; cumple |
| SRM analítico/tabulado | 90 rpm | ±5 % | 1,72 % / 2,92 %; cumple |

Transitorio: las 16 variantes quedan por debajo de los límites de sobreimpulso y asentamiento anteriores; no hay disparo de protecciones.

## 3. Precisión, estabilidad y perturbaciones

- Paso a paso 2 fases: velocidad ±3 rpm; posición 1,0 rad con error ≤0,05 rad; movimiento relativo de 0,01 rad (por debajo del paso completo de 0,0314 rad) con error ≤0,015 rad; carga de 0,01 N·m recuperada dentro de ±3 rpm.
- Inducción y síncrona: carga de 0,03 N·m recuperada dentro de ±25 rpm; inversión a −500 rpm dentro de ±25 rpm.
- SRM: carga de 0,005 N·m recuperada dentro de ±4,5 rpm.
- PMSM: escalón 0→500 rpm, sobreimpulso ≤25 %, asentamiento en ±5 % y perturbación de 0,05 N·m.
- DC: seguimiento B14 y posición 2 rad con error ≤0,05 rad.
- Multieje: tres ejes a 2,0/2,5/3,0 rad con error ≤0,05 rad; falla de un eje detiene el grupo.
- Determinismo: diferencia ≤1e-9 entre ejecuciones idénticas.

## 4. Protecciones y fallas

| Prueba | Criterio | Resultado |
|---|---|---|
| Pérdida de fase en inducción | FAULT y `family_latched` con `PhaseLoss` | Superado |
| Pérdida de pasos de paso a paso | `StepLoss` por error de seguimiento confirmado | Superado en guarda y banco |
| Carga excesiva en paso a paso | FAULT de familia; prioridad de sobreevelocidad | Superado |
| Pérdida de encoder | Medición inválida, parada, sin reanudación | Superado |
| Subtensión/sobretensión | FAULT/enclavamiento B15 | Superado |
| Sobreevelocidad y pérdida de campo | Guarda de familia enclava | Superado |
| Pérdida de heartbeat híbrido | ESP32 no continúa en RUNNING | Superado |

## 5. Protocolos y plataformas

- Ethernet/FCS, IPv4/UDP y Modbus TCP sobre sockets reales; PROFINET con IO cíclica, DCP Identify/Set, GSDML, diagnóstico, watchdog y planificación RT/IRT; OPC UA con sesiones, autenticación, roles, suscripciones, eventos, métodos y lectura/escritura sobre TCP real.
- El transporte de tramas Ethernet completas se ejecuta sobre un socket de datagramas local; la transmisión por NIC y las políticas cifradas OPC UA son límites físicos/normativos.

## 6. Límites

Ningún valor constituye límite industrial aprobado. La validación física, la conformidad normativa y las herramientas propietarias permanecen pendientes. La Fase III-B se cierra únicamente en alcance virtual.
