# DEC-B24-001 — Alcance software de firmware e integración

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Decisión:** DEC-B24-001
**Fecha:** 2026-12-06
**Autoridad:** mandato del responsable del proyecto de finalizar los alcances
software B24, B25 y B27 antes de cualquier actividad física
**Estado:** registrada y aplicada

## 1. Contexto

B22 v0.3 fue aceptado. B23 y los alcances físicos de B24/B25/B27 permanecen
suspendidos. El mandato exige completar todo el desarrollo realizable mediante
código sin compras, diseño electrónico, montaje, flasheo, conexión ni
energización.

## 2. Decisión

1. B24 se ejecuta en dos alcances separados: **software** (firmware portable,
   adaptadores compilables, SCL y pruebas host) y **físico** (adaptación no
   energizada y verificación), este último suspendido. La compilación ESP32-S3
   se completó el 2026-12-06 con ESP-IDF v5.4.5; no constituye validación física.
2. B25 software integra el firmware con el laboratorio virtual mediante una
   frontera `AxisDeviceBackend`; no se declara backend HIL/real inexistente.
3. B27 software mide y verifica el firmware en host y simulación; no declara
   WCET, jitter, consumo objetivo ni confiabilidad física.
4. El mapa de proceso pasa a `communication/process_image.hpp` como definición
   única para firmware, PLC y plataforma virtual.
5. La vigilancia de enlace y la aplicación de comandos se extraen a reglas únicas
   (`TransportGovernor`, `ProcessImageApplier`) compartidas por firmware y
   plataforma virtual.
6. Se extiende `hal::Actuation` con `direction_line()` opcional para el puente
   único VNH5019, sin romper adaptadores existentes.
7. Se corrige la parada externa de `FamilyBench`, que permanecía en `STOPPING`
   porque la solicitud se borraba antes de que el supervisor la iniciara.

## 3. Consecuencias

- No se modifican contratos aprobados de forma incompatible.
- La plataforma virtual B19/B21 se ejecutó de nuevo sin fallos tras las
  extracciones.
- Los adaptadores ESP-IDF están compilados y enlazados; el SCL sigue bloqueado
  por la herramienta propietaria. La compilación no valida hardware.
- No se autoriza ninguna actividad física.

## 4. Trazabilidad

`docs/04-modulos/firmware-B24.md`, `integracion-software-B25.md`,
`robustez-B27.md`, `docs/05-validacion/matriz-cumplimiento-B24-B27.md`,
`tests/test_firmware.cpp`, `tests/test_integration_link.cpp`,
`tests/test_robustness.cpp`.
