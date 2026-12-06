# Criterios de aceptación virtual por familia — Fase III-B

**Versión:** 1.0 · **Estado:** Criterios virtuales aplicados — 2026-12-06 · **Decisión:** DEC-B21-002  
**Límites:** Criterios del banco virtual; no son límites industriales, no sustituyen validación física y no declaran conformidad.

## 1. Condiciones comunes

- Planta B7, etapa B8 y controlador multifamilia en banco determinista; paso de simulación 5 µs; control 1 ms (SRM 50 µs).
- Sin carga externa salvo la fricción/constante del modelo; bus 24 V nominal.
- Comando: habilitar, arrancar a la referencia y avanzar 1,5 s.
- Se exige estado RUNNING, sin enclavamiento B15, sin falla de familia y medición válida.
- Cualquier valor no válido o no medido se reporta como inválido; no se sustituye por un valor ficticio.

## 2. Criterios cuantitativos

| Familia | Referencia | Banda de velocidad | Criterio adicional |
|---|---:|---:|---|
| DC | 500 rpm | ±3 % | Posición 2 rad con error ≤0,05 rad; par/corriente válidos. |
| BLDC | 500 rpm | ±10 % | Conmutación de seis pasos; par y corriente de fase válidos. |
| PMSM | 500 rpm | ±5 % | FOC; id≈0 en SPM y MTPA (id<0) en IPM. |
| Inducción | 500 rpm | ±20 % | V/f con deslizamiento; rotor bobinado ejecuta. |
| Síncrona | 500 rpm | ±25 % | Campo regulado; corriente de campo >0,2 A. |
| Paso a paso | 60 rpm | ±15 % | Microstepping ≥3 fases; paso completo en 2 fases. |
| SRM | 90 rpm | ±25 % | Conmutación por ángulo y corte por histéresis. |

## 3. Protecciones y fallas

| Prueba | Criterio | Resultado |
|---|---|---|
| Pérdida de fase en inducción | FAULT y `family_latched` con `PhaseLoss` en ≤0,4 s | Superado |
| Pérdida de encoder | Medición inválida, parada, sin reanudación | Superado en B15/B21 y banco |
| Subtensión de bus | FAULT/enclavamiento B15 | Superado |
| Sobreevelocidad | Guarda de familia enclava | Superado en prueba unitaria |
| Pérdida de heartbeat híbrido | ESP32 no continúa en RUNNING | Superado |

## 4. Multieje

- Tres ejes con destinos 2,0/2,5/3,0 rad alcanzan el objetivo con error ≤0,05 rad.
- Falla en un eje: el grupo se declara fallado y ningún eje permanece en RUNNING.
- El avance de ejes conserva una base de tiempo común de 1 ms.

## 5. Protocolos y plataformas

- Ethernet: ida/vuelta y rechazo por FCS.
- Modbus TCP: lectura/escritura, excepciones y transacción.
- PROFINET: trama RT, IO, watchdog y DCP.
- OPC UA: sesión anónima, Read/Write/Browse y rechazo de acceso no permitido.
- ESP32/PLC A/B/C: mando por red, watchdog y parada segura.

## 6. Determinismo

Dos ejecuciones idénticas del mismo escenario producen velocidad, corriente y posición con diferencia ≤1e-9.

## 7. Límites

Las bandas anteriores son criterios del banco virtual. No se extienden a hardware, no son límites de protección aprobados y no declaran aptitud industrial.
