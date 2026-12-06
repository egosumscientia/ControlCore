# Protocolos industriales — B19-002

**Versión:** 1.0 · **Estado:** Implementado y validado en simulación — 2026-12-06 · **Fase:** B19/B38 reabiertos (DEC-B21-002)  
**Límites:** Sin sockets crudos, sin Ethernet físico, sin IRT, sin pila OPC UA completa ni conformidad de terceros.

## 1. Alcance y clasificación

| Protocolo | Implementación | Clasificación virtual | Pendiente físico |
|---|---|---|---|
| Modbus RTU | B11 existente sobre UART/RS-485 emulado | Ejecutado sobre dispositivo emulado | RS-485, temporización y ruido reales |
| Modbus TCP | MBAP+PDU, servidor/cliente, FC 3/4/6/16, excepciones | Ejecutado en proceso | Transporte TCP real, TLS/proxy, concurrencia |
| Ethernet II | Trama MAC, EtherType, FCS CRC-32 | Ejecutado | NIC, PHY, switch, temporización |
| IPv4/UDP/TCP | Cabeceras, checksums IPv4, puertos, segmento TCP | Codec ejecutado | Pila de transporte/sockets del sistema |
| PROFINET RT | FrameID, IO cíclica, contador, DataStatus, watchdog; DCP Identify | Emulado a nivel de trama | Raw socket, RT_CLASS, IRT, GSDML, conformance |
| OPC UA | Cabecera, SecureChannel None, sesión anónima, Read/Write/Browse | Subconjunto ejecutado en proceso | Políticas cifradas, suscripciones, métodos, interoperabilidad |

## 2. Contratos

- `ethernet.hpp`: `MacAddress`, `EthernetFrame`, `Ipv4Header`, `UdpDatagram`, `TcpSegment`.
- `modbus_tcp.hpp`: `ModbusTcpAdu`, `ModbusRegisterBank`, `ModbusTcpServer`, `ModbusTcpClient`, `ModbusException`.
- `profinet.hpp`: `ProfinetRtFrame`, `ProfinetDcpMessage`, `ProfinetIoDevice`.
- `opcua.hpp`: `NodeId`, `Variant`, `DataValue`, `AddressSpace`, `Message`, `Server`, `Client`.

## 3. Comportamiento verificado

- Ethernet: ida/vuelta y rechazo por FCS alterado.
- IPv4/UDP: ida/vuelta, checksum y longitud; rechazo de cabecera corrupta.
- Modbus TCP: lectura de entrada, escritura simple/múltiple, lectura de holding, excepción por dirección inválida, función no soportada, identidad de transacción/unidad.
- PROFINET: ida/vuelta de trama RT, IO de entrada/salida, rechazo de ciclo duplicado, watchdog con salida segura y DCP Identify con nombre/IP.
- OPC UA: Hello/Ack, OpenSecureChannel (None), CreateSession/ActivateSession, Write/Read de variable, rechazo de escritura no permitida y NodeId desconocido, Browse, CloseSession, servicio no soportado.

## 4. Evidencia

`tests/test_protocols.cpp`: 7 casos/61 comprobaciones, 0 fallos. `tests/test_platform.cpp` verifica el uso de Modbus TCP, PROFINET y OPC UA desde los controladores virtuales ESP32/PLC.

## 5. Límites

No se declara conformidad Modbus, PROFINET ni OPC UA. La fase virtual mantiene abiertas las brechas de transporte real, seguridad OPC UA, suscripciones, IRT y herramientas propietarias. La validación física corresponde a B23–B27.
