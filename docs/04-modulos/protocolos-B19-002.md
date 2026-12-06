# Protocolos industriales — B19-002

**Versión:** 1.1 · **Estado:** Implementado y validado en simulación; pila completa pendiente — 2026-12-06 · **Fase:** B19/B38 reabiertos (DEC-B21-002)
**Límites:** Sin Ethernet físico ni raw sockets, sin IRT, sin pila OPC UA completa ni conformidad de terceros.

## 1. Alcance y clasificación

| Protocolo | Implementación | Clasificación virtual | Pendiente físico |
|---|---|---|---|
| Modbus RTU | B11 existente sobre UART/RS-485 emulado | Ejecutado sobre dispositivo emulado | RS-485, temporización y ruido reales |
| Modbus TCP | MBAP+PDU, servidor/cliente, FC 3/4/6/16, excepciones | Ejecutado sobre socket TCP real en loopback | TLS/proxy, concurrencia, despliegue |
| Ethernet II | Trama MAC, EtherType, FCS CRC-32 | Ejecutado | NIC, PHY, switch, temporización |
| IPv4/UDP/TCP | Cabeceras, checksums IPv4, puertos, segmento TCP; socket POSIX | Ejecutado en loopback | Red física, firewall, pérdida real |
| PROFINET RT | FrameID, IO cíclica, contador, DataStatus, watchdog; DCP Identify; controlador y dispositivo | Interoperabilidad virtual ejecutada | Raw socket, RT_CLASS, IRT, GSDML, conformance |
| OPC UA | Cabecera, SecureChannel None, sesión anónima, Read/Write/Browse | Subconjunto ejecutado sobre socket TCP real | Políticas cifradas, suscripciones, métodos, interoperabilidad de terceros |

## 2. Contratos

- `ethernet.hpp`: `MacAddress`, `EthernetFrame`, `Ipv4Header`, `UdpDatagram`, `TcpSegment`.
- `modbus_tcp.hpp`: `ModbusTcpAdu`, `ModbusRegisterBank`, `ModbusTcpServer`, `ModbusTcpClient`, `ModbusException`.
- `profinet.hpp`: `ProfinetRtFrame`, `ProfinetDcpMessage`, `ProfinetIoDevice`, `ProfinetIoController`, `ProfinetVirtualNetwork`.
- `tcp_socket.hpp`: `TcpListener`, `TcpConnection`, `tcp_connect`.
- `opcua.hpp`: `NodeId`, `Variant`, `DataValue`, `AddressSpace`, `Message`, `Server`, `Client`.

## 3. Comportamiento verificado

- Ethernet: ida/vuelta y rechazo por FCS alterado.
- IPv4/UDP: ida/vuelta, checksum y longitud; rechazo de cabecera corrupta.
- Modbus TCP: lectura de entrada, escritura simple/múltiple, lectura de holding, excepción por dirección inválida, función no soportada, identidad de transacción/unidad.
- PROFINET: ida/vuelta de trama RT, IO de entrada/salida, rechazo de ciclo duplicado, watchdog con salida segura y DCP Identify con nombre/IP.
- OPC UA: Hello/Ack, OpenSecureChannel (None), CreateSession/ActivateSession, Write/Read de variable, rechazo de escritura no permitida y NodeId desconocido, Browse, CloseSession, servicio no soportado.
- Transporte real: Modbus TCP y OPC UA sobre `TcpListener`/`tcp_connect` POSIX en loopback; PROFINET controlador-dispositivo intercambia IO cíclica, DCP y watchdog en red virtual.

## 4. Evidencia

`tests/test_protocols.cpp`: 10 casos/87 comprobaciones, 0 fallos. `tests/test_platform.cpp` verifica el uso de Modbus TCP, PROFINET y OPC UA desde los controladores virtuales ESP32/PLC.

## 5. Límites

No se declara conformidad Modbus, PROFINET ni OPC UA. La fase virtual mantiene abiertas las brechas de transporte real, seguridad OPC UA, suscripciones, IRT y herramientas propietarias. La validación física corresponde a B23–B27.
