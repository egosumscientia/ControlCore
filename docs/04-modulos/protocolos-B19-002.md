# Protocolos industriales — B19-002

**Versión:** 2.0 · **Estado:** Capacidades virtuales completadas y verificadas — 2026-12-06 · **Fase:** B19/B38 (DEC-B21-002)
**Límites:** Sin Ethernet físico ni NIC raw, sin IRT real, sin conformidad de terceros ni perfiles cifrados OPC UA.

## 1. Alcance y clasificación

| Protocolo | Implementación | Clasificación virtual | Pendiente físico/normativo |
|---|---|---|---|
| Modbus RTU | B11 sobre UART/RS-485 emulado | Ejecutado sobre dispositivo emulado | RS-485, temporización y ruido reales |
| Modbus TCP | MBAP+PDU, servidor/cliente, FC 3/4/6/16, excepciones | Ejecutado sobre socket TCP real en loopback | TLS/proxy, concurrencia, despliegue |
| Ethernet II | Trama MAC, EtherType, FCS CRC-32 | Ejecutado | NIC, PHY, switch |
| Ethernet raw local | `raw_ethernet.hpp`: tramas completas sobre socket de datagramas real | Ejecutado localmente | AF_PACKET/BPF privilegiado y NIC física |
| IPv4/UDP/TCP | Cabeceras, checksums, puertos, segmento TCP; socket POSIX | Ejecutado en loopback | Red física, firewall, pérdida real |
| PROFINET RT | FrameID, IO cíclica, contador, DataStatus, watchdog; controlador y dispositivo | Interoperabilidad virtual ejecutada | RT_CLASS real sobre raw socket |
| PROFINET DCP | Identify/Set con nombre e IP persistentes y XID | Ejecutado | Conformance DCP |
| PROFINET GSDML | Subconjunto: identidad, nombre, longitudes de IO, SendClock, reducción | Ejecutado | Esquema GSDML completo y herramientas |
| PROFINET diagnóstico | Diagnóstico por canal, indicador de problema, alarmas al controlador | Ejecutado | Alarmas/registros según conformance |
| PROFINET RT/IRT temporal | Planificador RT_CLASS_1/3, jitter, banda IRT y ciclos perdidos | Emulación temporal sobre reloj virtual | Sincronización, timestamping y hardware IRT |
| OPC UA datos/sesiones | SecureChannel None, sesión anónima o usuario/contraseña, roles, Read/Write/Browse | Ejecutado sobre TCP real | Conformidad OPC UA |
| OPC UA suscripciones/eventos/métodos | CreateSubscription, MonitoredItems, Publish, eventos y Call | Ejecutado funcionalmente | Perfil completo de terceros |
| OPC UA seguridad cifrada | `api/opcua_secure.py` con asyncua 2.2.0: Basic256Sha256 SignAndEncrypt, X.509, trust store | Verificado: conexión segura y rechazo de certificado no autorizado/cliente sin cifrado | Conformidad OPC UA formal |

## 2. Contratos

- `ethernet.hpp`: `MacAddress`, `EthernetFrame`, `Ipv4Header`, `UdpDatagram`, `TcpSegment`.
- `raw_ethernet.hpp`: `RawEthernetLink`, `probe_kernel_raw_ethernet`.
- `modbus_tcp.hpp`: `ModbusTcpAdu`, `ModbusRegisterBank`, `ModbusTcpServer`, `ModbusTcpClient`, `ModbusException`.
- `profinet.hpp`: `ProfinetRtFrame`, `ProfinetDcpMessage`, `ProfinetIoDevice`, `ProfinetIoController`, `ProfinetVirtualNetwork`, `ProfinetCycleTiming`, `ProfinetCycleScheduler`.
- `gsdml.hpp`: `GsdmlDeviceDescription`, `parse_gsdml`.
- `tcp_socket.hpp`: `TcpListener`, `TcpConnection`, `tcp_connect`.
- `opcua.hpp`: `NodeId`, `Variant`, `DataValue`, `AddressSpace`, `Server`, `Client`, `ServerSecurityConfig`, `MonitoredItemRequest`, `PublishNotification`.

## 3. Comportamiento verificado

- Ethernet: ida/vuelta y rechazo por FCS alterado; tramas PROFINET completas sobre socket de datagramas real.
- IPv4/UDP: ida/vuelta, checksum y longitud.
- Modbus TCP: lectura/escritura, excepciones y socket TCP real.
- PROFINET: tramas RT, IO de entrada/salida, rechazo de ciclo duplicado, watchdog con salida segura, DCP Identify/Set con XID, GSDML, diagnóstico/alarmas y planificación RT/IRT.
- OPC UA: Hello/Ack, OpenSecureChannel None, sesiones, autenticación de usuario y roles, Read/Write/Browse, suscripciones con cambios de datos y keepalive, eventos, métodos, borrado de suscripciones y servicio no soportado. En la capa API, asyncua ejecuta Basic256Sha256 SignAndEncrypt con certificados X.509, trust store y rechazo de clientes no autorizados o sin cifrado.
- Transporte real: Modbus TCP y OPC UA sobre TCP loopback; PROFINET sobre enlace local de tramas completas.

## 4. Evidencia

`tests/test_protocols.cpp`: 15 casos / 194 comprobaciones, 0 fallos. `tests/test_platform.cpp`: 5 casos / 34 comprobaciones, 0 fallos.

## 5. Límites

No se declara conformidad Modbus, PROFINET ni OPC UA. El cifrado OPC UA se ejecuta mediante asyncua (biblioteca madura) y no mediante criptografía propia; la conformidad formal, el esquema GSDML completo, la interoperabilidad con pilas de terceros, el IRT real y las herramientas propietarias son límites normativos o físicos. La validación física corresponde a B23–B27 y permanece suspendida.
