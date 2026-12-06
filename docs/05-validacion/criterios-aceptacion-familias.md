# Criterios de aceptación virtual por familia — Fase III-B

**Versión:** 1.1 · **Estado:** Criterios aplicados; fase no cerrada por brechas virtuales · **Fecha:** 2026-12-06 · **Decisión:** DEC-B21-002
**Límites:** Criterios del banco virtual; no son límites industriales, no sustituyen validación física y no declaran conformidad.

## 1. Condiciones comunes

- Planta B7, etapa B8 y controlador multifamilia en banco determinista; paso de simulación 5 µs; control 1 ms (SRM 50 µs).
- Sin carga externa salvo fricción/constante del modelo; bus 24 V nominal.
- Comando: habilitar, arrancar a la referencia y avanzar 1,5 s (paso a paso/SRM sus referencias específicas).
- Se exige estado RUNNING, sin enclavamiento B15, sin falla de familia y medición válida.
- Las tolerancias **no se eligen para aprobar**: se derivan de la arquitectura de control y se contrastan con la respuesta observada. Cuando la arquitectura no permite una banda de precisión razonable, se declara brecha, no se amplía el criterio.

## 2. Criterios y justificación técnica

| Familia | Referencia | Banda | Justificación | Resultado |
|---|---:|---:|---|---|
| DC | 500 rpm | ±3 % | Lazo PI de velocidad con anti-windup y envolvente B14; márgenes MF/MG ya verificados. | 499,94–499,99 rpm; cumple. |
| BLDC | 500 rpm | ±10 % | Conmutación de seis pasos con 60° eléctricos: rizado de par y ausencia de lazo de corriente de fase. | 474,11 rpm (−5,2 %); cumple. |
| PMSM | 500 rpm | ±5 % | FOC con lazos dq y SVM; respuesta al escalón verificada (sobreimpulso ≤25 %, asentamiento en ±5 %). | 500,00 rpm; cumple. |
| Inducción | 500 rpm | ±20 % | V/f escalar con compensación de deslizamiento; no hay FOC ni trim de velocidad. | 430,06 rpm (−14,0 %); cumple la envolvente V/f, **no precisión de 5 %**. |
| Síncrona | 500 rpm | ±25 % | V/f con campo regulado; modelo sin devanados amortiguadores y corrección de frecuencia limitada. | 589,94–598,74 rpm (+18–20 %); cumple la envolvente, **no precisión de 5 %**. |
| Paso a paso | 60 rpm | ±15 % | Microstepping y lazo de corriente por fase para ≥3 fases; resolución limitada por el período de control. | 60,41–64,73 rpm; cumple. |
| SRM | 90 rpm | ±25 % | Conmutación por ángulo y corte por histéresis; corriente cuantizada y par pulsante. | 91,93–95,56 rpm; cumple la envolvente, **no precisión de 5 %**. |

Las bandas de inducción, síncrona y SRM son **envolventes de estabilidad del algoritmo virtual**, no criterios de precisión. No se presentan como cumplimiento de una prestación de control preciso.

## 3. Precisión, estabilidad y perturbaciones

- PMSM: escalón 0→500 rpm con sobreimpulso ≤25 %, asentamiento en ±5 % y error estacionario ≤5 %; con carga 0,05 N·m recupera dentro de ±5 %.
- DC: márgenes y seguimiento B14 conservados; posición 2 rad con error ≤0,05 rad.
- Multieje: tres ejes a 2,0/2,5/3,0 rad con error ≤0,05 rad; falla de un eje detiene el grupo.
- Determinismo: diferencia ≤1e-9 entre ejecuciones idénticas.

## 4. Protecciones y fallas

| Prueba | Criterio | Resultado |
|---|---|---|
| Pérdida de fase en inducción | FAULT y `family_latched` con `PhaseLoss` en ≤0,4 s | Superado (API y PostgreSQL) |
| Pérdida de encoder | Medición inválida, parada, sin reanudación | Superado B15/B21 y banco |
| Subtensión de bus | FAULT/enclavamiento B15 | Superado |
| Sobreevelocidad | Guarda de familia enclava | Superado en prueba unitaria |
| Pérdida de heartbeat híbrido | ESP32 no continúa en RUNNING | Superado |
| Pérdida de fase SRM/BLDC/paso a paso | No aplica equilibrio trifásico; se conserva vigilancia de corriente/realimentación | Documentado |

## 5. Protocolos y plataformas

- Ethernet/FCS, IPv4/UDP y Modbus TCP; **Modbus TCP y OPC UA ejecutados sobre sockets TCP reales en loopback**.
- PROFINET RT_CLASS_1 virtual: controlador y dispositivo intercambian IO cíclica, DCP Identify y watchdog.
- OPC UA: subconjunto SecureChannel None/anónimo, Read/Write/Browse verificado; no es pila completa.
- ESP32/PLC A/B/C: mando por red, watchdog y parada segura.

## 6. Brechas que impiden cerrar

- Microstepping y seguimiento angular de paso a paso de **dos fases**: el modelo B7 usa desplazamiento 2π/N; la corrección a 90° y el lazo cerrado no alcanzan seguimiento estable en el banco. Se conserva paso completo y se declara brecha.
- Inducción/síncrona/SRM sin precisión de 5 %.
- PROFINET raw/IRT/GSDML y pila OPC UA completa (seguridad, suscripciones, interop de terceros).
- Validación física, instrumentación y evaluación normativa.

## 7. Límites

Ningún valor de esta tabla constituye límite industrial aprobado. La fase III-B permanece abierta.
