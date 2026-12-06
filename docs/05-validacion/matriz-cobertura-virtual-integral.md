# Matriz de cobertura virtual integral — Fase III-B

**Versión:** 2.0 · **Fecha:** 2026-12-06 · **Decisión:** DEC-B21-002
**Estado:** Cobertura virtual completa; Fase III-B cerrada en alcance virtual.
**Límites:** No declara conformidad, PL/SIL, aptitud industrial ni validación física.

## 1. Criterio de lectura

- **Verificado virtual:** implementación + prueba ejecutable + resultado registrado.
- **Parcial:** implementación ejecutable con brecha virtual identificada.
- **Físico/normativo:** no atribuible a simulación; separado en §6.

## 2. Familias y variantes

| Capacidad | Implementación | Prueba | Resultado |
|---|---|---|---|
| DC PM/independiente/shunt/serie | `control/controller.hpp`, `family_bench.hpp` | `test_family_runtime`, `test_control` | Verificado virtual, ≤0,0001 % |
| BLDC trapezoidal | conmutación seis pasos | `test_control`, `test_family_runtime` | Verificado virtual, 0,004 % medio (rizado 10 %) |
| PMSM SPM/IPM | FOC, MTPA | `test_control`, `test_family_runtime` | Verificado virtual, 0 % |
| Inducción jaula/bobinado | V/f con ajuste de frecuencia | `test_family_runtime`, `test_control` | Verificado virtual, 0,71 %; carga e inversión |
| Síncrona saliente/cilíndrica | FOC en marco del rotor + campo | `test_family_runtime`, `test_control` | Verificado virtual, 0,043 %; carga e inversión |
| Paso a paso PM/VR/híbrido (3 fases) | microstepping + conmutación cerrada | `test_control`, `test_family_runtime` | Verificado virtual, ≤0,0001 % medio |
| Paso a paso 2 fases | cuadratura, regulación por fase, ángulo de par | `test_control`, `test_motors` | Verificado virtual, 3,36 %; posición ≤0,05 rad; resolución 0,01 rad |
| SRM analítico/tabulado | conmutación + histéresis, lazo amortiguado | `test_family_runtime`, `test_control` | Verificado virtual, 1,72–2,92 %; carga |
| Velocidad/par/corriente | `MotorController` | `test_control` | Verificado virtual |
| Posición | perfil trapezoidal + siembra desde posición medida | `test_control`, `test_family_runtime` | Verificado virtual ≤0,05 rad |
| Arranque/frenado/inversión | referencia, envolvente, signo | `test_control` | Verificado virtual (DC, inducción, síncrona, paso a paso) |
| Protecciones B15 | supervisor reutilizado | `test_protection`, `test_control` | Verificado virtual |
| Guarda de familia | `protection/family_guard.hpp` | `test_control`, `test_family_runtime` | Pérdida de fase, sobreevelocidad, campo, pérdida de pasos |
| Estados/comandos B16 | `state/` reutilizado | `test_state`, `test_control` | Verificado virtual |
| Configuración B17 multifamilia | `config/parameter.hpp`, `api/family_runtime.hpp` | `test_config`, API/PostgreSQL | Verificado: validación, autorización, aplicación, auditoría y recuperación |
| Diagnóstico B18 multifamilia | `alarm.hpp`, `family_runtime.hpp`, `persistence.py` | API/PostgreSQL, UI | Verificado |
| Multieje | `integration/multi_axis.hpp` | `test_control` | Verificado virtual |

## 3. Protocolos y plataformas

| Capacidad | Implementación | Prueba | Resultado |
|---|---|---|---|
| Ethernet II/FCS | `communication/ethernet.hpp` | `test_protocols` | Verificado virtual |
| Ethernet raw local | `raw_ethernet.hpp` (socket de datagramas con tramas completas) | `test_protocols` | Ejecutado localmente; NIC/AF_PACKET/BPF físico |
| Modbus TCP servidor/cliente | `modbus_tcp.hpp`, `tcp_socket.hpp` | `test_protocols`, `test_platform` | Verificado sobre TCP real |
| PROFINET RT/DCP/IO | `profinet.hpp` | `test_protocols`, `test_platform` | IO cíclica, DCP Identify/Set, watchdog y diagnóstico |
| GSDML (subconjunto) | `communication/gsdml.hpp` | `test_protocols` | Identidad, nombre, IO y SendClock; esquema completo fuera de alcance |
| RT/IRT temporal | `ProfinetCycleScheduler` | `test_protocols` | RT_CLASS_1/3 evaluados sobre reloj virtual; cable/IRT hardware pendiente |
| OPC UA sesiones/datos (C++) | `opcua.hpp`, `tcp_socket.hpp` | `test_protocols`, `test_platform` | TCP real; autenticación y roles; SecurityPolicy None |
| OPC UA suscripciones/eventos/métodos | `opcua.hpp` | `test_protocols` | Verificado funcionalmente |
| OPC UA cifrado/firma/certificados | `api/opcua_secure.py` con asyncua 2.2.0 | `api/tests/test_opcua_secure.py` | Basic256Sha256 SignAndEncrypt, X.509, trust store; rechazo de certificado no autorizado y cliente sin cifrado |
| Conformidad e interoperabilidad OPC UA de terceros | — | — | Normativo/herramientas; no se declara |
| ESP32-S3 / S7-1200 G2 / híbrida | `platform/virtual_controller.hpp` | `test_platform` | Verificado A/B/C con parada segura |
| API/UI multifamilia | `api/`, `ui/` | API, UI, Playwright | Verificado |

## 4. Cadena extremo a extremo

UI → API → controlador → accionamiento → planta B7/B8 → realimentación → protección → estado → diagnóstico/eventos, verificado con pruebas de familia, API/UI, Playwright y PostgreSQL.

## 5. Requisitos

La matriz de los 53 requisitos de B21 se conserva en `matriz-cumplimiento-B21.md`. Las capacidades multifamilia y de protocolos se añaden con evidencia virtual. No se modificaron criterios aprobados ni se declaran cumplidos los límites físicos/normativos.

## 6. Límites separados

1. Hardware: sensores, encoder, SOA/térmica, EMC, aislamiento, fuentes, protecciones, NIC/PHY/switch, firmware ESP32/PLC.
2. Normativo/herramientas: conformidad Modbus/PROFINET/OPC UA, GSDML completo, IRT real, interoperabilidad con pilas de terceros, certificaciones, PL/SIL y aceptación de riesgos. El cifrado OPC UA se ejecuta con asyncua; no se declara conformidad formal.

## 7. Conclusión

Todas las brechas virtuales identificadas quedaron resueltas con implementación y prueba ejecutable. La Fase III-B se cierra en alcance virtual; B22–B32 permanecen suspendidos y la validación física queda pendiente de autorización independiente.
