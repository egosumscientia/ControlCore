# Matriz de cobertura virtual integral — Fase III-B

**Versión:** 1.0 · **Fecha:** 2026-12-06 · **Decisión:** DEC-B21-002  
**Estado:** Cobertura virtual ejecutada; brechas virtuales abiertas; fase no cerrada.  
**Límites:** No declara conformidad, PL/SIL, aptitud industrial ni validación física.

## 1. Criterio de lectura

- **Verificado virtual:** implementación + prueba ejecutable + resultado registrado.
- **Parcial:** implementación ejecutable con brecha virtual identificada.
- **Brecha:** capacidad prevista no cubierta completamente en lo virtual.
- **Físico:** no atribuible a simulación.

## 2. Familias y variantes

| Capacidad | Implementación | Prueba | Resultado |
|---|---|---|---|
| DC PM/independiente/shunt/serie | `control/controller.hpp`, `family_bench.hpp` | `test_family_runtime`, `test_control` | Verificado virtual, ±3 % |
| BLDC trapezoidal | conmutación seis pasos | `test_control`, `test_family_runtime` | Verificado virtual, ±10 % |
| PMSM SPM/IPM | FOC, MTPA | `test_control`, `test_family_runtime` | Verificado virtual, ±5 % |
| Inducción jaula/bobinado | V/f + deslizamiento | `test_family_runtime` | Verificado virtual, ±20 % |
| Síncrona saliente/cilíndrica | V/f + campo | `test_family_runtime` | Verificado virtual, ±25 % |
| Paso a paso PM/VR/híbrido | microstepping ≥3 fases; paso completo 2 fases | `test_control`, `test_family_runtime` | Verificado virtual, ±15 % |
| SRM analítico/tabulado | conmutación + histéresis | `test_family_runtime` | Verificado virtual, ±25 % |
| Velocidad/par/corriente | `MotorController` | `test_control` | Verificado virtual |
| Posición | perfil trapezoidal + cascada | `test_control`, `test_family_runtime` | Verificado virtual ≤0,05 rad |
| Arranque/frenado/inversión | referencia, envolvente, signo | `test_control` | Verificado virtual |
| Protecciones B15 | supervisor reutilizado | `test_protection`, `test_family_runtime` | Verificado virtual |
| Guarda de familia | `protection/family_guard.hpp` | `test_control`, `test_family_runtime` | Pérdida de fase/sobreevelocidad/latido |
| Estados/comandos B16 | `state/` reutilizado | `test_state`, `test_control` | Verificado virtual |
| Configuración B17 multifamilia | no extendida | — | **Brecha** |
| Diagnóstico B18 multifamilia persistido | no extendido | — | **Brecha** |
| Multieje | `integration/multi_axis.hpp` | `test_control` | Verificado virtual |

## 3. Protocolos y plataformas

| Capacidad | Implementación | Prueba | Resultado |
|---|---|---|---|
| Ethernet II/FCS | `communication/ethernet.hpp` | `test_protocols` | Verificado virtual |
| IPv4/UDP/TCP codec | `ethernet.hpp` | `test_protocols` | Verificado virtual |
| Modbus TCP servidor/cliente | `modbus_tcp.hpp` | `test_protocols`, `test_platform` | Verificado en proceso; socket pendiente |
| PROFINET RT/DCP | `profinet.hpp` | `test_protocols`, `test_platform` | Emulado a nivel de trama; físico pendiente |
| OPC UA sesión/Read/Write/Browse | `opcua.hpp` | `test_protocols`, `test_platform` | Subconjunto verificado; pila completa pendiente |
| ESP32-S3 arquitectura A | `platform/virtual_controller.hpp` | `test_platform` | Verificado virtual |
| S7-1200 G2 arquitectura B | `platform/virtual_controller.hpp` | `test_platform` | Verificado virtual |
| Híbrida C + heartbeat | `HybridArchitecture` | `test_platform` | Verificado virtual; parada segura |
| API multifamilia | `api/family_runtime.hpp`, `api/service.py`, `api/main.py` | `api/tests/test_api.py` | Verificado |
| UI multifamilia | `ui/src/panels.tsx` | `ui/src/__tests__`, Playwright | Verificado |

## 4. Cadena extremo a extremo

| Tramo | Evidencia | Resultado |
|---|---|---|
| UI → API | Playwright `family-flow.spec.ts` | Verificado |
| API → controlador | `test_api.py` selección/comando/avance | Verificado |
| Controlador → accionamiento | `test_family_runtime`, `test_control` | Verificado |
| Accionamiento → planta B7/B8 | `family_bench.hpp` | Verificado |
| Realimentación → control | lazos cerrados por familia | Verificado |
| Protección → estado → parada | `test_control`, `test_family_runtime`, API/Playwright | Verificado |
| Diagnóstico/eventos | EventLog/AlarmManager del banco | En memoria; persistencia **brecha** |

## 5. Requisitos

La matriz de los 53 requisitos de B21 se conserva en `matriz-cumplimiento-B21.md`. Las capacidades multifamilia se añaden a RF-001 a RF-027 con evidencia virtual; las ampliaciones estrictamente necesarias son las de las filas anteriores. No se modifican criterios aprobados ni se declaran cumplidos los límites físicos.

## 6. Brechas virtuales

1. Catálogo de configuración B17 específico por familia y su persistencia.
2. Persistencia PostgreSQL de eventos/alarmas de familia.
3. Transporte TCP real para Modbus TCP.
4. PROFINET RT sobre raw socket/IRT y GSDML.
5. OPC UA con seguridad, suscripciones, métodos e interoperabilidad.
6. Microstepping de paso a paso de 2 fases (convención B7 2π/N).
7. Ajuste fino de síncrona/SRM y lazo de corriente de fase BLDC.
8. Validación física, instrumentación, herramientas propietarias y evaluación normativa.

## 7. Conclusión

La cobertura virtual ejecutable es sustancial y trazable, pero **la fase virtual integral no se declara completa** mientras las brechas 1–7 permanezcan abiertas. La fase física B22–B32 está suspendida y no se ha iniciado ninguna adquisición, energización o prueba física.
