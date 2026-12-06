# Interfaces y comunicaciones — ControlCore

**Versión:** 0.1 · **Estado:** Propuesta · **Fase:** B3/B4 · **Fecha:** 2026-12-06 · **Aprobación:** Pendiente
**Decisiones:** ADR-002; ADR-004; ADR-006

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

RTU, RS-485, 115 200 8E1, esclavo 1, CRC-16, funciones 0x03/0x04/0x06/0x10; timeout 100 ms; 3 reintentos; obsoleto 200 ms. Modbus no es función de seguridad.

Entradas (0x04): 0 estado; 1 falla; 2 velocidad rpm; 3 referencia rpm; 4 corriente 0,01 A; 5 tensión 0,01 V; 6 temperatura 0,1 °C; 7 duty 0,01 %; 8 secuencia.

Holding (0x03/0x06/0x10): 0 comando; 1 referencia rpm; 2 aceleración rpm/s; 3 desaceleración rpm/s; 4 modo.

## 5. Persistencia

Tablas: `config_version`, `config_audit`, `event_log`, `test_run`. SHA-256 canónico; escritura atómica; dos ranuras; migración versionada; auditoría append-only. Retención propuesta: eventos 90 días; fallas y auditoría 1 año.

## 6. Pendientes

P-B35-01 a P-B35-19 en `docs/06-decisiones/decisiones-tecnicas-pendientes.md`.

## 7. Historial

- 0.1 — 2026-12-06 — B3/B4.
