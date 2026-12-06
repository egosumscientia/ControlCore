# Plataformas virtuales ESP32/PLC — B19-003

**Versión:** 1.0 · **Estado:** Implementado y validado en simulación — 2026-12-06 · **Fase:** B19/B38 reabiertos (DEC-B21-002)  
**Límites:** Sin hardware, firmware real, Wi-Fi/Ethernet físico, PROFINET IRT ni PLC físico.

## 1. Arquitecturas

| Arquitectura | Controlador | Alcance virtual |
|---|---|---|
| A | ESP32-S3 | Eje completo: proceso, watchdog, Modbus TCP y OPC UA; banco B7/B8/B14–B16. |
| B | Siemens S7-1200 G2 | Eje completo: proceso, PROFINET RT + Modbus TCP/OPC UA; banco B7/B8/B14–B16. |
| C | PLC + ESP32 | PLC supervisor y ESP32 ejecutor; heartbeat, contrato de mando y parada segura ante pérdida. |

## 2. Imagen de proceso

Registros holding: comando (enable/start/stop/reset), referencia de velocidad, referencia de posición, modo y heartbeat. Registros de entrada: estado, velocidad, corriente, posición, banderas de falla, contador de scan y watchdog.

## 3. Comportamiento

- Scan periódico (ESP32 1 ms; PLC 10 ms en el banco) y watchdog configurable.
- Comandos por flanco desde Modbus TCP, OPC UA o PROFINET; no se inyectan por debajo de B16.
- Pérdida de refresco de mando o heartbeat: parada solicitada a B16/B15; no hay reanudación automática.
- PROFINET: IO cíclica, DataStatus y salida segura ante ausencia de tramas.
- OPC UA: variables de proceso espejadas; escritura de mando y referencia.

## 4. Evidencia

`tests/test_platform.cpp`: 5 casos/34 comprobaciones, 0 fallos; incluye ESP32 por Modbus, watchdog, PLC con PROFINET, PLC por OPC UA y arquitectura híbrida con pérdida de heartbeat. `ui/e2e/family-flow.spec.ts` verifica la cadena UI/API → banco → guarda de familia.

## 5. Límites

Los controladores son modelos de proceso y comunicaciones, no firmware ni PLC reales. La temporización, el determinismo y las interfaces son virtuales. La integración física, la certificación PROFINET/OPC UA y la validación de safety quedan pendientes.
