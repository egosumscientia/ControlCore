# Puerto SCL del PLC — B24

**Estado:** implementación funcional SCL; no compilada ni ejecutada en este
entorno (TIA Portal y S7-1200 G2 ausentes). Sin descarga, flasheo ni
energización.

`FB_ControlCoreAxis.scl` reimplementa únicamente la capa de proceso que
`controlcore::firmware::ScanEngine` implementa en C++:

| Regla | C++ | SCL |
|---|---|---|
| Actividad por comando/consigna/heartbeat | `TransportGovernor::observe` | FB, observación inicial |
| Watchdog de enlace | `TransportGovernor::evaluate` | `tonWatchdog` |
| Enclavamiento sin reanudación automática | `ScanEngine::tick` | `xLatched` |
| Salida segura y banderas | `ScanEngine::Output` | `wCommandOut`/`wStatusWord` |

El mapa de proceso es el de `include/controlcore/communication/process_image.hpp`
(command 0..3, fault flags 0x0001..0x0080).

## Prueba pendiente

La equivalencia SCL↔C++ requiere TIA Portal, PLC o PLCSIM y una secuencia de
prueba con: watchdog, cambio de comando, fallo de entradas, fallo de
persistencia, referencia fuera de rango y ausencia de reanudación automática.
No se declara superada.
