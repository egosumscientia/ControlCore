# Matriz de cobertura virtual integral — Fase III-B

**Versión:** 1.1 · **Fecha:** 2026-12-06 · **Decisión:** DEC-B21-002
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
| Configuración B17 multifamilia | `config/parameter.hpp`, `api/family_runtime.hpp`, `api/runtime.hpp` | `test_config`, API/PostgreSQL | Verificado: validación, autorización, aplicación, auditoría y recuperación |
| Diagnóstico B18 multifamilia persistido | `alarm.hpp`, `family_runtime.hpp`, `persistence.py` | API/PostgreSQL, UI | Verificado: eventos/alarmas de familia en `event_log`/`alarm_state` |
| Multieje | `integration/multi_axis.hpp` | `test_control` | Verificado virtual |

## 3. Protocolos y plataformas

| Capacidad | Implementación | Prueba | Resultado |
|---|---|---|---|
| Ethernet II/FCS | `communication/ethernet.hpp` | `test_protocols` | Verificado virtual |
| IPv4/UDP/TCP codec | `ethernet.hpp` | `test_protocols` | Verificado virtual |
| Modbus TCP servidor/cliente | `modbus_tcp.hpp`, `tcp_socket.hpp` | `test_protocols`, `test_platform` | Verificado sobre socket TCP real |
| PROFINET RT/DCP | `profinet.hpp` | `test_protocols`, `test_platform` | Controlador-dispositivo virtual con IO/DCP/watchdog; raw/IRT pendiente |
| OPC UA sesión/Read/Write/Browse | `opcua.hpp`, `tcp_socket.hpp` | `test_protocols`, `test_platform` | Subconjunto verificado sobre TCP real; pila completa pendiente |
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
| Diagnóstico/eventos | EventLog/AlarmManager + PG | Verificado hasta UI/API/PostgreSQL |

## 5. Requisitos

La matriz de los 53 requisitos de B21 se conserva en `matriz-cumplimiento-B21.md`. Las capacidades multifamilia se añaden a RF-001 a RF-027 con evidencia virtual; las ampliaciones estrictamente necesarias son las de las filas anteriores. No se modifican criterios aprobados ni se declaran cumplidos los límites físicos.

## 6. Brechas virtuales

1. Microstepping y seguimiento angular de paso a paso de 2 fases (convención B7 2π/N).
2. Precisión de inducción/síncrona/SRM (envolventes de ±20–25 %, no 5 %).
3. PROFINET RT sobre raw socket/IRT y GSDML.
4. OPC UA con seguridad, suscripciones, métodos e interoperabilidad de terceros.
5. Lazo de corriente de fase BLDC.
6. Validación física, instrumentación, herramientas propietarias y evaluación normativa.

**Cerradas:** configuración B17 multifamilia persistente; diagnóstico B18 persistido; transporte TCP real para Modbus TCP y OPC UA; interoperabilidad virtual controlador-dispositivo PROFINET.

## 7. Conclusión

La cobertura virtual ejecutable es sustancial y trazable, pero **la fase virtual integral no se declara completa** mientras las brechas 1–5 permanezcan abiertas. Las brechas 3–4 requieren pila/protocolo completo o entorno físico; 1–2 son virtuales y 5 es una mejora de control. La fase física B22–B32 está suspendida y no se ha iniciado ninguna adquisición, energización o prueba física.
