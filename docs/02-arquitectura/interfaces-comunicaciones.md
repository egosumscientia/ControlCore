# Interfaces y comunicaciones — ControlCore

**Versión:** 1.2 · **Estado:** Línea base B3/B4 aprobada; compatibilidad B22 v0.3 aprobada · **Fase:** B3/B4/B22 · **Fecha:** 2026-12-06 · **Aprobación B3/B4:** DEC-GOB-033 · **Decisión B22:** DEC-B22-001 (aprobada v0.3)
**Decisiones:** ADR-002; ADR-004; ADR-006; P-B35-10; P-B35-14 a P-B35-19

## 1. Convenciones

`IF-*` con versión `MAJOR.MINOR`; incompatible → `MAJOR`. Unidades SI; escalado explícito. Toda operación devuelve estado y valor o error; sin valores ficticios. Errores: `INVALID_ARGUMENT`, `OUT_OF_RANGE`, `NOT_READY`, `BUSY`, `TIMEOUT`, `IO_ERROR`, `CRC_ERROR`, `INTEGRITY_ERROR`, `CONFIG_INVALID`, `PROTECTION_ACTIVE`, `UNSUPPORTED`, `INTERNAL`. Comandos con identificador, origen, secuencia y tiempo; duplicados y obsoletos rechazados.

## 2. Contratos

| ID | Responsabilidad |
|---|---|
| IF-HAL-GPIO/PWM/ADC/ENC/UART/SPI/I2C | Periféricos; el HAL no decide protecciones |
| IF-DEV-MOTOR | Habilitar, deshabilitar, consigna, corriente, estado |
| IF-DEV-PWR | Tensión, temperatura, fallas |
| IF-DEV-SENSOR | Valor, validez, diagnóstico |
| IF-DEV-LOAD | Perfil, par, estado |
| IF-EMU-CONTROL/FAULT | Cargar, semilla, iniciar/pausar/paso, estado, hash; inyectar fallas |
| IF-CORE-COMMAND/STATE/CONFIG/EVENT | Comandos, estado, configuración, eventos |

El controlador no escribe registros del dispositivo. El emulador recibe estímulos físicos y fallas, no comandos de control.

## 3. API local

`/api/v1`: `GET health`, `GET state`, `GET config`, `GET config/versions`, `POST commands`, `POST config/validate`, `PUT config`, `POST config/apply`, `GET events`, `GET audit`; `GET /ws/v1/telemetry|events`.

Roles: Operador, Técnico, Administrador técnico. Local por defecto. Error: `code`, `message`, `correlation_id`, `details`. Latencias propuestas: comando ≤100 ms; estado ≤50 ms; telemetría 10 Hz; eventos ≤200 ms.

## 4. Modbus RTU

RTU, RS-485, 115 200 8E1, esclavo 1, CRC-16, funciones 0x03/0x04/0x06/0x10; timeout 50 ms; 3 intentos (150 ms); obsoleto 200 ms; heartbeat 50 ms. Tres intentos de 100 ms superarían la obsolescencia. Registros con signo en complemento a dos. Modbus no es función de seguridad.

Entradas (0x04): 0 estado; 1 falla; 2 velocidad rpm; 3 referencia rpm; 4 corriente 0,01 A; 5 tensión 0,01 V; 6 temperatura 0,1 °C; 7 duty 0,01 %; 8 secuencia.

Holding (0x03/0x06/0x10): 0 comando; 1 referencia rpm; 2 aceleración rpm/s; 3 desaceleración rpm/s; 4 modo.

## 5. Persistencia

PostgreSQL central 18.7 (verificado en B18): `config_version`, `config_audit`, `event_log`, `alarm_state`, `test_run`; SHA-256 canónico; migraciones 1/2; auditoría y eventos append-only. Retención: eventos operativos 90 días; fallas, alarmas y auditoría 1 año. La configuración vigente se guarda en dos ranuras del controlador con escritura atómica; PostgreSQL conserva versiones, auditoría y evidencia, y no está en el camino de control.

## 6. Compatibilidad B22 (aprobada v0.3)

| Protocolo | ESP32-S3 | S7-1200 G2 | Uso |
|---|---|---|---|
| Modbus RTU | ADM2483 aislado, 115200 8E1 | CM 1241 `6ES7241-1CH32-0XB0` | Mapa B19 y respaldo |
| Modbus TCP | W5500, servidor | CPU, cliente/servidor | Enlace PLC–ESP32 |
| Ethernet | W5500 10/100 | 2 × PROFINET 10/100 | API/UI, telemetría |
| PROFINET | No certificado | Integrado | HMI, E/S remotas |
| OPC UA | open62541 opcional, no certificado | Servidor + licencia Basic | SCADA/API; no control |

El enlace primario PLC–ESP32 de la arquitectura híbrida es Modbus TCP; Modbus RTU se conserva para el mapa B19. PROFINET no se implementa en ESP32. OPC UA no se usa para el lazo de control. Ningún protocolo se considera función de seguridad. Detalle en `docs/04-modulos/seleccion-componentes-B22.md` §6.

## 7. Pendientes

P-B35-01 a P-B35-19 en `docs/06-decisiones/decisiones-tecnicas-pendientes.md`. La compatibilidad física y las latencias se verifican en B24/B25.

## 8. Historial

- 0.1 — 2026-12-06 — B3/B4.
- 0.2 — 2026-12-06 — Timeout Modbus coherente con obsolescencia; PostgreSQL.
- 0.3 — 2026-12-06 — B22: matriz de compatibilidad ESP32/S7-1200 G2 para Modbus RTU/TCP, Ethernet, PROFINET y OPC UA; límites de certificación y uso.
