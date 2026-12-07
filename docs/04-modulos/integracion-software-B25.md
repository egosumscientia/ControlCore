# Integración software firmware–laboratorio virtual — B25 (alcance software)

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Bloque:** B25 — Integración hardware-software · **Fase:** software previa a B23
**Versión:** 0.1 · **Fecha:** 2026-12-06
**Estado:** alcance software implementado y verificado en simulación. **Sin integración física, HIL real, flasheo ni energización.**

## 1. Objetivo

Integrar el firmware portable B24 con el banco virtual B6–B20 mediante una única
frontera de dispositivo, verificar equivalencia funcional y dejar preparada la
sustitución del dispositivo emulado por uno real o HIL sin modificar el firmware,
los comandos ni las protecciones.

## 2. Frontera de dispositivo (HIL)

`integration::AxisDeviceBackend` define:

- disponibilidad, tipo (`VirtualBench`, `HardwareInTheLoop`, `Real`) y propiedad
  del tiempo;
- `enable/start_speed/stop/reset/disable`;
- `measure()` con estado, velocidad, corriente, posición, bus, temperatura y
  banderas de protección;
- inyección de fallas, que un backend real rechaza con `false` en lugar de
  simular una falla física.

`VirtualBenchDevice` adapta el `FamilyBench` existente. **No se implementa un
adaptador HIL/real**: B23 no existe y declararlo sería ficticio. El contrato y la
prueba con un doble no disponible demuestran que el enlace permanece seguro y no
comanda un dispositivo ausente.

## 3. Enlace

`integration::PlatformDeviceLink` ejecuta por ciclo:

1. medición del backend;
2. `firmware::ScanEngine` con comando, consigna, heartbeat, validez de entradas,
   persistencia y protección;
3. parada segura única si hay fallo, watchdog o enclavamiento;
4. aplicación de comandos por `ProcessImageApplier` (misma regla que la
   plataforma virtual B19);
5. avance del tiempo solo si el backend lo posee (virtual); en HIL el tiempo es
   externo.

La configuración B17 se consume como veredicto (`set_configuration_ok`), sin
duplicar validación ni autorización.

## 4. Cobertura

`tests/test_integration_link.cpp` recorre las **siete familias y las 16
variantes** del catálogo con el mismo enlace y el mismo banco, sin duplicar
algoritmos:

| Caso | Comprobación |
|---|---|
| 16 variantes | RUNNING, velocidad no nula, sin fallos, sin enclavamiento |
| Pérdida de heartbeat | watchdog, parada, sin reanudación con heartbeat |
| Nuevo comando | stop explícito, confirmación de parada y arranque solo con orden nueva |
| Configuración inválida | parada y bloqueo; recuperación sin arranque automático |
| Protección | sobretensión visible, parada y bloqueo de comandos |
| Equivalencia | mismo estado, velocidad y corriente que `VirtualController` tras 1000 ciclos |
| HIL no disponible | estado seguro, cero comandos, sin avance de tiempo, inyección rechazada |

Resultado: **6 casos, 100 comprobaciones, 0 fallos**.

## 5. Límites

- La equivalencia es funcional en simulación, no eléctrica ni temporal.
- No hay backend HIL/real; solo el contrato y el doble de indisponibilidad.
- No se sustituyó ningún dispositivo emulado por hardware.
- La cobertura de las 16 variantes usa el banco virtual B14–B16; no valida
  sensores, puentes ni actuadores físicos.

## 6. Calidad y reutilización

- Reutilizados: `FamilyBench`, `VirtualController`, `ScanEngine`,
  `ProcessImageApplier` y el catálogo B21.
- Nuevos: `AxisDeviceBackend`, `VirtualBenchDevice`, `PlatformDeviceLink`.
- Sin duplicación de control, protección, estado ni mapa de proceso.
- Acceso de solo lectura `FamilyRuntime::bench()` añadido para integrar el mismo
  banco sin crear una segunda planta.
- Riesgo: el enlace aún no se ejecuta sobre firmware compilado para ESP32/PLC;
  esa unión requiere B24 compilado y B23.

## 7. Actualización IV-D (2026-12-07)

`VirtualController::advance_ms` conserva ahora el resto parcial entre llamadas: con un periodo de scan de 10 ms, `advance_ms(15)` ejecuta un ciclo y retiene 5 ms; la llamada siguiente de 5 ms completa el segundo ciclo. Antes el resto se descartaba y el horizonte avanzado podía ser menor que la suma solicitada. Prueba `virtual_controller_retains_partial_scan_remainder` en `tests/test_platform.cpp`. Sigue siendo una interfaz de scans enteros; no se simula un sub-scan físico ni jitter de hardware.

**Actualización IV-D adicional:** F19 eliminó la doble conversión de corriente/temperatura en el arranque ESP32-S3 (el runtime ya aplica ganancia/offset) y F33 recorta la entrada analógica host a 16 bits. F27 evita el disparo falso de seguimiento multieje en modo velocidad. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-d`.
