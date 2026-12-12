# CC-IVV-00 — Inventario de capacidades, modelos y algoritmos

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Inventario trazable de la línea base

**Versión:** 0.2

**Revisión:** CC-IVV-00.1 (2026-12-12) — Inventario revisado: E3-S, capacidades incorporadas por R01–R24 y F01–F03 resueltos.

**Línea base de revisión:** `c9e9f312d2b2ef53e5954a5ee20c8a4f7132fc1c`

**Estado:** Completado documentalmente — pendiente de aprobación

**Línea base original:** `ed7a8f94ded0958bf9d51d5b02cba12321f6351f`

**Fecha:** 2026-12-12

---

## 1. Método y granularidad

El inventario se construyó por inspección focalizada de la documentación
aprobada, los contratos de módulo, las matrices científicas y los archivos de
implementación citados. No se ejecutaron pruebas nuevas ni se modificó código.

La granularidad es de **capacidad verificable**. El detalle a nivel de símbolo,
ecuación y prueba de movimiento se reutiliza del inventario
[`CC-RMC-00-INVENTORY.md`](../../CC-RMC-00-INVENTORY.md) y de la matriz del
Fundamento IV; no se duplica aquí. Para el resto de módulos se referencia el
documento canónico y la fila científica aplicable.

Niveles de evidencia: E1 inspección, E2 prueba ejecutada, E3-S simulación interna
de ControlCore, E3-C contraste computacional externo independiente, E4 HIL, E5
ensayo físico, E6 operación industrial. La línea base dispone de E1–E3-S; no
existe E3-C ni E4–E6. CC-IVV produce E3-C; la validación experimental queda
fuera de su alcance.

Las rutas de implementación de las tablas son relativas a `include/controlcore/`
salvo que se indique otra cosa; las rutas de API, UI, pruebas y documentación se
indican completas.

## 2. Resumen de cobertura

| Bloque | Capacidades inventariadas | Evidencia máxima | Comparador principal |
| --- | ---: | --- | --- |
| B6 simulación y núcleo numérico | 4 | E3-S | SciPy / Octave |
| B7 máquinas eléctricas | 7 familias / 16 variantes | E3-S | motulator / OpenModelica / SciPy |
| B8 electrónica de potencia | 10 | E3-S | ngspice / OpenModelica |
| B9 mecanismos, cargas y térmica | 5 | E3-S | OpenModelica / SciPy |
| B10/B11 periféricos, buses y drivers | 3 | E3-S | Contrato / inspección |
| B14 control multifamilia | 12 | E3-S | python-control / Octave / motulator |
| B15–B16 protección y estados | 6 | E3-S | Pruebas de invariantes / inyección de fallas |
| B9/B14 sensado, medición e incertidumbre | 5 | E3-S | SciPy / mpmath |
| B24/B25/B27 firmware y HIL | 5 | E3-S / E2 | Pruebas host / HIL futuro |
| B11/B19/B38 comunicaciones | 6 | E3-S | pymodbus / open62541 / captura |
| B17/B18/B20/B39–B41 información | 9 | E3-S / E2 | PostgreSQL / pruebas de fallo |
| B41–B46 ingeniería | 8 | E3-S / E2 | SciPy / Octave / python-control |
| B40 reportes e históricos | 6 | E2 / E3-S | SciPy / PostgreSQL |
| B39/B47 espacial y animación | 8 | E2 / E3-S | Geometría analítica / Playwright |
| B20/B40/B47 interfaz | 4 | E2 | Playwright / jsdom |
| Transversales de calidad | 5 | E2 / E3-S | Auditoría y repetición |
| **Total** | **103 filas** | **E3-S** | — |

El conteo mide capacidades inventariadas, no modelos validados ni porcentaje de
conformidad.

## 3. Correspondencia con los documentos canónicos

| Documento | Capacidades | Uso en CC-IVV |
| --- | --- | --- |
| `docs/04-modulos/modelos-motores-B7.md` | 7 familias, 16 variantes | Modelos electromagnéticos |
| `docs/04-modulos/electronica-potencia-B8.md` | Fuentes, rectificadores, enlace, convertidores, puentes, frenado, fallas | Circuitos y conservación |
| `docs/04-modulos/emulacion-B9.md` | Sensores, cargas, actuadores | Emulación física |
| `docs/04-modulos/control-multifamilia-B14-002.md` | 12 controladores y perfiles | Control |
| `docs/04-modulos/proteccion-B15.md` | Guardas, supervisor, sensores | Protecciones |
| `docs/04-modulos/estados-comandos-B16.md` | Máquina de estados y arbitraje | Estados seguros |
| `docs/04-modulos/firmware-B24.md` | HAL, scan, watchdog, persistencia | Firmware |
| `docs/04-modulos/integracion-software-B25.md` | Frontera HIL y enlace | Integración |
| `docs/04-modulos/robustez-B27.md` | Recursos, ciclos, degradación | Robustez |
| `docs/04-modulos/comunicaciones-B19.md`, `protocolos-B19-002.md`, `plataformas-B19-003.md` | Modbus, Ethernet, PROFINET, OPC UA | Protocolos |
| `docs/04-modulos/configuracion-B17.md`, `diagnostico-B18.md`, `aplicacion-B20.md` | Configuración, eventos, API/UI | Información |
| `docs/04-modulos/fase-IX-B41-B46.md` | Proyectos, dimensionamiento, aplicaciones, sintonización, SFC, puesta en marcha | Ingeniería |
| `docs/04-modulos/reportes-B40.md` | 16 familias de informes | Analítica |
| `docs/04-modulos/biblioteca-B47.md` | Biblioteca dinámica, animación, composición | Espacial |
| `docs/05-validacion/matriz-cientifica-fundamento-iv.md` | 151 filas | Fundamento científico |
| `docs/CC-RMC-00-INVENTORY.md` | RMC-M/C/S/N/P/E/T/F/I/G | Detalle de movimiento |
| `docs/CC-RMC-00-DIAGNOSIS.md` | RMC-F01–RMC-F25 | Hallazgos, riesgos y limitaciones |

## 4. Registro de capacidades

### 4.1. Simulación y núcleo numérico

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| SIM-01 | Motor determinista, reloj, tareas y eventos | `sim/simulation_engine.hpp`, `scheduler.hpp`, `event_queue.hpp` | Tiempo entero, paso fijo, orden eventos → tareas → RK4, semilla y captura | `test_simulation` E2/E3-S | N01–N03, S07 | SciPy / Octave | 02 |
| SIM-02 | Integración RK4 y convergencia | `sim/rk4.hpp` | RK4 de paso fijo, orden 4 para EDO suave no rígida | `test_simulation` E2 | N01, N08 | SciPy `solve_ivp` / Octave | 02 |
| SIM-03 | Interpolación y derivadas numéricas | `motors/srm/flux_map.hpp` | Bilineal, diferencias centrales, coenergía trapezoidal | `test_motors` E2 | N05, M08 | SciPy | 02, 06 |
| SIM-04 | Determinismo, semilla e integridad | `sim/`, captura SHA-256 | Repetición bit a bit, digest de evidencia | `test_simulation` E2/E3-S | S07, F35, H11 | mpmath / hashlib | 18 |

### 4.2. Máquinas eléctricas

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| MOD-01 | DC con escobillas y variantes | `motors/dc/dc_motor.hpp` | PMDC, independiente, shunt, serie; saturación de campo; RK4 | `test_motors` E2/E3-S | M01, M02 | OpenModelica MSL / SciPy | 05–06 |
| MOD-02 | BLDC trapezoidal | `motors/bldc/bldc_motor.hpp` | Tres fases, FEM trapezoidal 120°/60°, `L_eff`, par | `test_motors`, `test_power` E2/E3-S | M05 | SciPy / OpenModelica | 05–06 |
| MOD-03 | PMSM SPM/IPM | `motors/pmsm/pmsm_motor.hpp` | dq, Park amplitud invariante, par con reluctancia | `test_motors`, `test_control` E2/E3-S | M03, M06 | motulator | 05–06 |
| MOD-04 | Inducción jaula/bobinada | `motors/induction/induction_motor.hpp` | Flujos dq, rotor referido, par, cobre | `test_motors`, `test_control` E2/E3-S | M07 | motulator / OpenModelica | 05–06 |
| MOD-05 | Síncrona de rotor excitado | `motors/synchronous/synchronous_motor.hpp` | Marco del rotor, flujos dq/f, campo, par | `test_motors`, `test_control` E2/E3-S | M08 | OpenModelica MSL | 05–06 |
| MOD-06 | Paso a paso PM/VR/híbrido | `motors/stepper/stepper_motor.hpp` | Inductancia dependiente de ángulo, flujo de imán, detent | `test_motors`, `test_control` E2/E3-S | M09 | SciPy / OpenModelica | 05–06 |
| MOD-07 | SRM analítico y tabulado | `motors/srm/srm_motor.hpp`, `flux_map.hpp` | `ψ(i,θ)`, coenergía, par, saturación `tanh` | `test_motors`, `test_power` E2/E3-S | M10, M11 | SciPy | 05–06 |

**Variantes implementadas (16):** DC PMDC, independiente, shunt y serie; BLDC
trifásica trapezoidal; PMSM SPM e IPM; inducción jaula y rotor bobinado;
síncrona rotor excitado saliente y cilíndrica; paso a paso PM, VR e híbrido;
SRM con mapa analítico y tabulado.

### 4.3. Electrónica de potencia

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| POW-01 | Fuentes DC/AC | `power/sources/sources.hpp` | Fuente ideal/no ideal, límite y foldback; AC monofásica/trifásica, huecos | `test_power` E2/E3-S | P01 | ngspice / OpenModelica | 03, 07 |
| POW-02 | Rectificadores | `power/rectifiers/rectifier.hpp` | Promediado, controlado, explícito, rizado | `test_power` E2/E3-S | P02, P11 | ngspice | 03, 07 |
| POW-03 | Enlace DC | `power/dc_link/dc_link.hpp` | `C dV/dt`, ESR, energía, banco, sangrado | `test_power` E2/E3-S | P03, P04 | ngspice / OpenModelica | 03, 07 |
| POW-04 | Convertidores DC-DC | `power/converters/dc_dc.hpp` | Buck, boost, buck-boost, DCM, bidireccional | `test_power` E2/E3-S | P05, P06 | ngspice | 03, 07 |
| POW-05 | Puente H | `power/h_bridges/h_bridge.hpp` | Cuatro cuadrantes, dead time, rueda libre, pérdidas | `test_power` E2/E3-S | P07, P08 | ngspice | 03, 07–08 |
| POW-06 | Inversor trifásico | `power/inverters/inverter.hpp` | Seis interruptores, SPWM/SVPWM, dead time, secuencia cero | `test_power` E2/E3-S | P08, F23 | ngspice | 03, 07–08 |
| POW-07 | Puente multifásico | `power/inverters/multiphase_bridge.hpp` | 2–8 fases, medio puente/puente completo | `test_power` E2/E3-S | P09 | ngspice / SciPy | 03, 07 |
| POW-08 | Frenado y regeneración | `power/braking/braking.hpp`, integraciones | Rueda libre, resistencia dinámica, chopper, regeneración | `test_power` E2/E3-S | P10 | ngspice / OpenModelica | 03, 15 |
| POW-09 | Fallas eléctricas | `power/faults/faults.hpp`, `common/leg.hpp` | Interruptor/diodo abierto, pérdida de fase, cortocircuito, pérdida de alimentación | `test_power` E2/E3-S | P06, F25, F26, F36 | ngspice | 07 |
| POW-10 | Acoplamiento fuente–enlace–accionamiento | `power/integration/*` | Resolución algebraica, punto fijo, balance | `test_power` E2/E3-S | P11, F12, H03 | ngspice / OpenModelica | 03, 07 |

### 4.3.1. Periféricos, buses y drivers

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| PER-01 | GPIO, ADC, PWM, decoder de cuadratura y watchdog | `peripherals/` B10 | Registros, temporización, flancos, cuentas, watchdog | `test_peripherals` E2/E3-S | X08 (E) | Contrato / inspección | 16, 18 |
| PER-02 | UART/RS-485, SPI e I²C | `peripherals/`, `drivers/` B10–B11 | Tramas, transacciones, timeout, errores, CRC | `test_peripherals`, `test_drivers` E2/E3-S | X04, X10 (E) | pymodbus / inspección | 16 |
| DRV-01 | Drivers de etapa, encoder, sensor y SPI/I²C | `drivers/` B11 | Adaptadores desacoplados, mapa de registros, estado | `test_drivers` E2/E3-S | X03, X04 | Inspección / banco virtual | 16 |

### 4.4. Mecánica, cargas, térmica y actuadores

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| MEC-01 | Mecánica, inercia y cargas | `motors/mechanical/mechanical.hpp` | `J_eq dω/dt`, cargas constante/lineal/cuadrática/posicional, fricción `tanh` | `test_motors` E2/E3-S | F01, F02, F07, F16, F32, F37, F41 | OpenModelica / SciPy | 04 |
| MEC-02 | Red térmica | `motors/thermal/thermal.hpp` | Nodos RC, conductancias, ambiente | `test_motors` E2/E3-S | M13, F05 | OpenModelica / SciPy | 04–05 |
| MEC-03 | Pérdidas | `motors/common/losses.hpp` | Cobre `R i²`, hierro lineal/cuadrático, mecánicas | `test_motors` E2 | M13, D04 | OpenModelica / SciPy | 04–05 |
| MEC-04 | Actuadores emulados | `emulation/actuators/linear_actuator.hpp`, `holding_brake.hpp` | Primer orden, deadband, límites, freno de retención | `test_emulation` E2/E3-S | E10, F37 | OpenModelica / SciPy | 04, 15 |
| MEC-05 | Cargas eléctricas y acoplamiento al bus | `emulation/loads/electrical_load.hpp`, `integration/dc_bus_load.hpp` | Resistencia, corriente/potencia prescritas, límites, fallas | `test_emulation` E2/E3-S | E02 | ngspice / SciPy | 04, 07 |

### 4.5. Control

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| CTL-01 | Lazo de velocidad, filtro, rampa y envolvente | `motion/filter.hpp`, `reference.hpp`, `pi.hpp`, `envelope.hpp`, `speed_loop.hpp` | Butterworth bilineal, PI con anti-windup, rampa, envolvente | `test_motion` E2/E3-S | C03–C05, F40 | python-control / Octave | 10, 13 |
| CTL-02 | Medición M/T | `motion/measurement.hpp` | `n=Δcuentas·60/(CPR·Δt)`, ventana, obsolescencia, estados | `test_motion` E2/E3-S | C01, F30, F38 | SciPy / mpmath | 10 |
| CTL-03 | Política de frenado | `motion/braking.hpp` | `I=(dV−Keω)/R`, signo de potencia, modos | `test_motion` E2 | C04, F32 | ngspice / OpenModelica | 15 |
| CTL-04 | Controlador DC | `control/controller.hpp` | Lazo de corriente, par, duty y campo | `test_control` E2/E3-S | C07, F40 | OpenModelica / SciPy | 10–11 |
| CTL-05 | Conmutación BLDC de seis pasos | `control/modulation.hpp`, `controller.hpp` | Sectores 60°, una fase alta/baja/abierta; lazo de corriente | `test_control`, `test_power` E2/E3-S | M05, C08 | SciPy / ngspice | 08, 11 |
| CTL-06 | FOC PMSM, MTPA, SVM y debilitamiento | `control/current_loop.hpp`, `controller.hpp`, `modulation.hpp` | Clarke/Park, PI dq, desacoplo, MTPA, SVM, campo debilitado | `test_control` E2/E3-S | C06, C08, F23, P08 | motulator / SciPy | 11–12 |
| CTL-07 | V/f de inducción | `control/controller.hpp` | `ωe=pωref+k_slip Iref+trim`, boost, ángulo de estator | `test_control` E2/E3-S | C09 | motulator | 11 |
| CTL-08 | Síncrona con campo y debilitamiento | `control/controller.hpp` | FOC `id=0`, PI q, tensión de campo, debilitamiento | `test_control` E2/E3-S | C10 | OpenModelica | 11 |
| CTL-09 | Microstepping de paso a paso | `control/controller.hpp`, `modulation.hpp` | Corriente sinusoidal por fase, PM/híbrido/VR | `test_control` E2/E3-S | C11 | SciPy / OpenModelica | 11 |
| CTL-10 | Conmutación SRM | `control/controller.hpp`, `modulation.hpp` | Ventana de inductancia creciente, histéresis | `test_control` E2/E3-S | C11 | SciPy | 11 |
| CTL-11 | Perfil de posición | `control/position_profile.hpp` | Trapezoidal o S-curve con límite de velocidad, aceleración y jerk | `test_control` E2/E3-S | C05 | SciPy / OpenModelica | 10 |
| CTL-12 | Grupo multieje | `integration/multi_axis.hpp` | `ref_i=offset_i+ratio_i·master`, error, parada | `test_control`, `test_integration_link` E2/E3-S | C12 | SciPy / OpenModelica | 17 |

### 4.6. Protección, estados y seguridad

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| PRT-01 | Guarda de familia | `protection/family_guard.hpp` | RMS real, pérdida de fase, desequilibrio, sobrevelocidad, campo, paso | `test_protection`, `test_control` E2/E3-S | C13, C17 (E) | Pruebas de invariantes | 16 |
| PRT-02 | Supervisor de protecciones | `protection/supervisor.hpp`, `limits.hpp` | Umbrales, temporizadores, histéresis, parada, reset | `test_protection` E2/E3-S | C13–C18 (E) | Inyección de fallas | 16 |
| PRT-03 | Máquina de estados y arbitraje | `state/state_machine.hpp`, `command.hpp` | BOOT…RECOVERY, comandos, prioridad, parada confirmada | `test_state`, `test_control`, `test_protection` E2/E3-S | C18 (E) | Pruebas de propiedades | 16 |
| PRT-04 | Salud de sensores | `protection/sensor_health.hpp` | Frescura, timeout, coherencia, plausibilidad, tasa | `test_protection` E2 | C13, E09 (E) | Inyección de fallas | 16 |
| PRT-05 | Inyección de fallas y escenarios | `scenarios/` B12 | 50 tipos de falla, 35 escenarios, digest | `test_scenarios` E2/E3-S | F25, F26, F36 | Ejecución dirigida | 16 |
| PRT-06 | Seguridad de firmware y saturación | `firmware/control_task.hpp`, `integration/supervised_motion_task.hpp` | Enable, saturación, watchdog, límites | `test_firmware` E2 | RMC-F01/F03 resueltos; RMC-F15/F16/F17 | Pruebas focalizadas | 16 |

### 4.7. Sensado, medición y filtrado

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| SEN-01 | Encoder incremental | `emulation/sensors/encoder.hpp` | Cuadratura, índice, cuentas, fallas | `test_emulation` E2/E3-S | E01, E04, E06 | SciPy / mpmath | 04, 10 |
| SEN-02 | Sensor analógico | `emulation/sensors/analog_sensor.hpp` | Primer orden, ganancia/offset, ruido, saturación, fallas | `test_emulation` E2/E3-S | E02, E05, E10 | SciPy | 04 |
| SEN-03 | Medición M/T y filtro | `motion/measurement.hpp`, `filter.hpp` | Ventana, cuantización, Butterworth | `test_motion` E2/E3-S | C01, E04, E05, F30, F38 | SciPy / mpmath | 10 |
| SEN-04 | Incertidumbre y sensibilidad | `api/tuning_engine.py`, `api/sizing_engine.py` | Covarianza, delta method, diferencias centrales | `test_engineering_*` E2 | F08, D06, E06 | SciPy / mpmath | 17–18 |
| SEN-05 | Calibración | No implementada como calibración experimental | — | — | E06 (parcial) | — | Bloqueada E4/E5 |

### 4.8. Firmware, HIL y robustez

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| FW-01 | Tarea de control y HAL | `firmware/`, `hal/` B13, `include/controlcore/firmware/` | Scan, feedback, PWM, ADC, encoder, watchdog | `test_firmware` E2 | X08 (E), RMC-F01 resuelto | Pruebas host | 16, 18 |
| FW-02 | Persistencia y watchdog | `firmware/` doble ranura | Escritura atómica, recuperación, watchdog | `test_firmware` E2 | F35, RMC-F03 resuelto | Inyección de fallas | 16 |
| FW-03 | Compilación ESP32-S3 | `firmware/esp32s3/` | ESP-IDF v5.4.5, xtensa-esp-elf-gcc 14.2.0 | Compilación registrada E2 | — | Inspección de artefacto | 18 |
| FW-04 | Frontera HIL y enlace de dispositivo | `integration/` B25 | Comandos, configuración, adquisición, actuación | `test_integration_link` E2/E3-S | — | HIL futuro E4 | 16, 19 |
| FW-05 | Robustez y recursos host | `robustez-B27` | 600 000 ciclos, 0 asignaciones, degradación | `test_robustness` E2 | RNF-001 | Benchmark local | 18 |

### 4.9. Comunicaciones e integración industrial

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| COM-01 | Modbus RTU | `communication/modbus*`, drivers B11 | CRC, PDU, función 03/16, excepciones, timeout | `test_communication`, `test_drivers` E2/E3-S | X03, X10 (E) | pymodbus | 16 |
| COM-02 | Modbus TCP | `protocols` B19/B38 | MBAP, socket TCP, excepciones | `test_protocols` E2/E3-S | X03 | pymodbus | 16 |
| COM-03 | Ethernet/IPv4/UDP | `protocols` B19 | FCS, IPv4, UDP, loopback | `test_protocols` E2/E3-S | X04 | Inspección / captura | 16 |
| COM-04 | PROFINET | `protocols` B19/B38 | DCP, GSDML, IO, watchdog, RT/IRT temporal | `test_protocols` E2/E3-S | F39 (E), X10 (E) | Bloqueado por especificación | 16 |
| COM-05 | OPC UA | `api/opcua_secure.py`, `protocols` B19 | Sesiones, roles, suscripciones, eventos, métodos, Basic256Sha256 | `test_opcua_secure`, `test_protocols` E2/E3-S | X10 (E) | open62541 | 16 |
| COM-06 | Arquitecturas ESP32/PLC/híbridas | `plataformas-B19-003` | A, B, C; imagen de proceso; heartbeat | `test_platform` E2 | X08 (E) | Inspección / HIL futuro | 16 |

No se inventaria MQTT como capacidad implementada: la fuente `ST-MQTT5` está
autorizada, pero no se encontró implementación en la línea base.

### 4.10. Información, persistencia y seguridad

| ID | Capacidad | Implementación | Algoritmos / contratos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| INF-01 | Configuración versionada y doble ranura | `config/` B17 | SHA-256, esquema, atomicidad, recuperación, roles | `test_config`, `test_postgres_api` E2/E3-S | RF-023, RF-024, RF-026 | PostgreSQL / fallos | 18 |
| INF-02 | Diagnóstico, eventos y alarmas | `diagnostics/`, B18 | Eventos, alarmas, retención, integridad, reconexión | `test_diagnostics`, `test_postgres` E2/E3-S | RF-027, H06 | PostgreSQL | 18 |
| INF-03 | Persistencia PostgreSQL | `api/persistence.py`, `migrations.py` | Migraciones, transacciones, append-only, FKs, advisory locks | Pruebas PostgreSQL E2/E3-S | Fundamento V | PostgreSQL / pg_dump | 18 |
| INF-04 | Auditoría e integridad | B17/B18/B39/B41 | Cadena SHA-256, revisión inmutable, concurrencia optimista | Pruebas PostgreSQL E2 | F35, H11 | PostgreSQL / hashlib | 18 |
| INF-05 | Autenticación, roles y sesiones | `api/security.py`, `auth_store.py` | PBKDF2, tokens, expiración, bloqueo, roles | `test_api`, `test_cc_prod` E2 | F42 | Playwright / API | 18 |
| INF-06 | Adquisición histórica, retención y archivo | `api/history_*` | Cola acotada, huecos, cobertura, retención, archivo | `test_history`, PostgreSQL E2/E3-S | H01, H04 | PostgreSQL / SciPy | 17–18 |
| INF-07 | Motor de informes y exportaciones | `api/report_engine.py`, `report_export.py` | 16 familias, estadísticos, CSV/PDF, manifiesto SHA-256 | `test_reports`, `test_exports` E2 | H02–H11 | SciPy / PostgreSQL | 17–18 |
| INF-08 | Persistencia de ingeniería y revisiones | `api/engineering_store.py` | Proyectos, revisiones, concurrencia, auditoría | `test_engineering_*` E2/E3-S | F42, H09 | PostgreSQL | 17–18 |
| INF-09 | Seguridad y observabilidad | `api/observability.py`, hardening VI/CC-PROD | CSP, HSTS, rate limit, logs JSON, Prometheus | `test_cc_prod`, Playwright E2 | F42 | Pruebas de seguridad | 18 |

### 4.11. Ingeniería, dimensionamiento, sintonización y secuencias

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| ENG-01 | Proyectos, instalaciones y equipos | `api/engineering_service.py`, `engineering_contract.py` | Jerarquía, identidad, referencias, revisiones | `test_engineering_projects` E2/E3-S | F42 | PostgreSQL / contrato | 17 |
| ENG-02 | Dimensionamiento electromecánico | `api/sizing_engine.py` | Par, potencia, inercia, aceleración, transmisión, frenado, `T_rms`, térmica | `test_engineering_sizing` E2 | D01–D06 | SciPy / Octave | 17 |
| ENG-03 | Aplicaciones industriales | `api/application_engine.py` | Transportador, bomba, ventilador, compresor, elevación, posicionamiento, bobinado, multieje | `test_engineering_applications` E2 | A01–A10 | OpenModelica / SciPy | 17 |
| ENG-04 | Identificación y sintonización | `api/tuning_engine.py` | ARX/OLS, IMC, PI/PID, márgenes, simulación | `test_engineering_tuning` E2 | T01–T03 | python-control / Octave | 10, 17 |
| ENG-05 | SFC/GRAFCET: diseño, compilación y runtime | `api/sequence_engine.py`, runtime C++ | Alcanzabilidad, conflictos, artefacto, scan, watchdog | `test_sequence_l2`, `test_sfc_runtime` E2/E3-S | F29 (E), X05 | Pruebas de propiedades | 16–17 |
| ENG-06 | Puesta en marcha virtual | `api/commissioning_engine.py` | Precondiciones, casos, muestreo, decisión, semilla, evidencia | `test_engineering_commissioning` E2/E3-S | V01–V03 | SciPy / contrato | 17 |
| ENG-07 | Portafolio y ocho proyectos | `api/portfolio_service.py`, B47 C01–C05 | Referencias analíticas, telemetría, persistencia | `test_portfolio_*` E2/E3-S | X01, A11 | SciPy / PostgreSQL | 17 |
| ENG-08 | Informes de ingeniería | `api/report_engine.py` | 9 informes R-ING-01, dossiers, cobertura | `test_engineering_reports` E2 | H09 | SciPy / PostgreSQL | 17 |

### 4.12. Reportes, históricos y analítica

| ID | Capacidad | Implementación | Ecuaciones / algoritmos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| REP-01 | Catálogo de 16 familias de informes | `reportes-B40.md`, `report_engine.py` | R-OPE, R-MAG, R-ALR, R-MNT, R-ACT, R-SIM | `test_reports` E2 | H01–H11 | Contrato / PostgreSQL | 17 |
| REP-02 | Estadísticos y agregación | `history_store.py`, `report_engine.py` | Media, extremos, cuantiles, ventanas, cobertura | `test_history` E2/E3-S | H02, F13 | SciPy / PostgreSQL | 17 |
| REP-03 | Disponibilidad, MTBF y MTTR | `report_engine.py` | Marcha/denominador, cobertura, fallas resueltas | `test_reports` E2 | H04, H05 | SciPy / PostgreSQL | 17 |
| REP-04 | Potencia y energía histórica | `history_store.py`, `report_engine.py` | `P=V·I`, `E=ΣPΔt`, pares por identidad | `test_history` E2/E3-S | H03, F12 | SciPy / PostgreSQL | 17 |
| REP-05 | Comparaciones y cobertura | `report_engine.py` | Diferencias, cobertura, calidad, DST | `test_reports` E2 | H08, F14 | SciPy | 17 |
| REP-06 | Informes espaciales y figuras | `report_engine.py`, `report_export.py` | Plano, inventario, SVG/PDF, geometría | `test_b47_report`, `test_exports` E2 | H10 | Playwright / PDF | 17 |

### 4.13. Espacial, animación y biblioteca dinámica

| ID | Capacidad | Implementación | Algoritmos / contratos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| SPA-01 | Contratos espaciales y canonicalización | `api/spatial_contract.py` | `spatial/1`, `scene/1`, `symbols/1`, mm, 0,001°, SHA-256 | `test_spatial_api` E2 | X07, U01 | Geometría analítica / hashlib | 01, 17 |
| SPA-02 | Geometría y topología | `ui/src/spatial/vendor/`, `editor.ts` | Transformaciones afines, rutas, capas, snapping | `test_spatial*` E2 | U01, U02 | Octave / Python | 01, 17 |
| SPA-03 | Catálogo 7 familias/16 variantes/66 símbolos | `ui/src/spatial/catalog.ts` | Puertos, dominios, dimensiones, símbolos | `test_spatial_api` E2 | B39.2 | Contrato | 17 |
| SPA-04 | Editor interactivo | `ui/src/spatial/SpatialWorkspace.tsx` | Selección, rotación, alineación, snapping, undo | UI tests E2 | U02 | Playwright | 17 |
| SPA-05 | Dinámica, telemetría y control | `ui/src/spatial/`, B39.5 | Frescura, estados, alarmas, comandos B16/B15 | `test_spatial*` E2 | U03, U04 | Playwright / contrato | 17 |
| SPA-06 | Persistencia y bundles | `api/spatial_store.py` | Revisiones, concurrencia, auditoría, bundle SHA-256 | `test_spatial_postgres` E2 | X07 | PostgreSQL | 17 |
| SPA-07 | Biblioteca dinámica y animación | `ui/src/spatial/` B47 | Bindings, integración, gear/belt/pulley/lead/rack/hoist | `test_b47*`, UI E2 | U03, U04 | Playwright / jsdom | 17 |
| SPA-08 | Ocho proyectos y evidencia gráfica | `ui/src/spatial/demo/`, C01–C05 | Referencias analíticas por proyecto | `test_portfolio*`, C05 | X01, A11, H10 | SciPy / Playwright | 17 |

### 4.14. Interfaz y accesibilidad

| ID | Capacidad | Implementación | Contratos | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- | --- |
| UI-01 | Aplicación, autenticación y navegación | `ui/src/App.tsx`, B20 | Roles, sesiones, vistas, estados | UI tests, Playwright E2 | F42 | Playwright | 18 |
| UI-02 | Interfaz de reportes | `ui/src/reports.tsx` | Filtros, KPI, gráficas SVG, tablas, estados vacíos | UI tests E2 | U05, U06 | Playwright | 17–18 |
| UI-03 | Interfaz de ingeniería | `ui/src/engineering/` | Formularios, tablas, editor SFC, protocolos | UI tests E2 | U06, C08 | Playwright | 17–18 |
| UI-04 | Accesibilidad y regresión | `ui/e2e/` | WCAG 2.2 AA, teclado, contraste, roles | Playwright E2 | — | Playwright / axe | 18 |

### 4.15. Transversales de calidad

| ID | Capacidad | Implementación | Evidencia | Fila IV | Comparador | Ola |
| --- | --- | --- | --- | --- | --- | --- |
| QLT-01 | Determinismo y reproducibilidad | B6, B21, B27, CC-PROD | `test_simulation`, `test_robustness`, hashes E2/E3-S | S07, N02 | mpmath / hashlib | 18 |
| QLT-02 | Eficiencia computacional | B27, B40, CC-PROD | Benchmarks, p95, allocations, memory E2/E3-S | RNF-001 | Benchmark local | 18 |
| QLT-03 | Integridad y persistencia | Fundamento V | 39 PostgreSQL + 26 no-PostgreSQL E2 | F35, H11 | PostgreSQL / fallos | 18 |
| QLT-04 | Seguridad y resiliencia | Fundamento VI | 14/15 hallazgos corregidos; F-08 abierto E1/E2 | F42 | Pruebas de seguridad | 18 |
| QLT-05 | Trazabilidad documental | Fundamento IV, CC-RMC | 151 filas; 108 A, 11 E, 32 F E1 | — | Auditoría documental | 19 |

## 5. Capacidades incorporadas, limitadas o bloqueadas

Los refinamientos RMC-R01 a RMC-R24 incorporaron capacidades que el diagnóstico
inicial marcaba como ausentes. Se registran como implementadas con evidencia
E2/E3-S; su contraste independiente E3-C queda pendiente y no se declara
validación.

| Área | Estado actual | Verificación CC-IVV |
| --- | --- | --- |
| Debilitamiento de campo | Incorporado; RMC-R07/R07.1–R07.3 | 09, 12 |
| Observadores y control sensorless | Incorporado; RMC-R24/R24.1–R24.11 | 11, 16 |
| Lazo de corriente DC/BLDC | Incorporado; RMC-R06 | 11, 16 |
| Límite vectorial de corriente MTPA | Incorporado; RMC-R08/R08.1–R08.3 | 12 |
| Actuación de frenado regenerativo | Incorporada; RMC-R09 | 15 |
| Perfil S con jerk limitado | Incorporado; RMC-R23 | 10 |
| RMS real de fase | Incorporada; RMC-R20 | 16 |
| Lado de referencia del par de carga | Corregido; RMC-R21 | 04 |
| Mapa SRM y cuadratura numérica | Corregido; RMC-R15 | 06 |
| Contador M/T | Corregido; RMC-R16 | 10 |
| Adquisición ADC por canal | Corregida; RMC-R17 | 16 |
| Pérdida de alimentación | Confirmada por tensión; RMC-R13 | 16 |
| Sintonización declarada y anti-windup | Corregidos; RMC-R10/R18 | 10, 17 |
| Dimensionamiento en regeneración | Corregido; RMC-R11 | 17 |
| F01–F03 | Verificados resueltos; CC-IVV-00.1 | 13, 16 |

Limitaciones y bloqueos persistentes:

| Área | Estado | Consecuencia para CC-IVV |
| --- | --- | --- |
| HIL y hardware real | No disponible | E4–E6 no alcanzables. |
| SCL/PLC | Bloqueado por TIA Portal | No se valida SCL. |
| PROFINET completo | Parcial; F39/X10 | Bloqueado por especificación sin edición/texto. |
| MQTT | No implementado | NA; no se inventaria como capacidad. |
| Seguridad funcional PL/SIL | No evaluada | No se declara. |
| AWS desplegado | No ejecutado | No se declara producción AWS. |
| Normas IEC/ISO | 11 filas E | No se declara conformidad. |
| Datos de fabricante | No disponibles | Parámetros virtuales; conclusiones condicionales. |
| Validación física | No ejecutada | No se declara aptitud industrial. |
| Saturación y pérdidas | Limitaciones de modelo declaradas | Se contrastan dentro del dominio; no se extrapolan. |

## 6. Evidencia existente reutilizable

| Evidencia | Alcance | Nivel | Reutilización |
| --- | --- | --- | --- |
| Fundamento IV | 151 filas: 108 A, 11 E, 32 F | E1 | Fundamento bibliográfico; no sustituye contraste. |
| CC-RMC-00 | 25 hallazgos: 3 alta, 15 media, 7 baja | E1 | Inventario y precondiciones; defectos y limitaciones. |
| CC-IVV-00.1 | Verificación de F01–F03 y refinamientos R01–R24 | E1/E2 | Precondición P0 retirada; regresión en 13/16. |
| Suites C++ B6–B47 | Pruebas unitarias, integración y escenarios | E2/E3-S | Línea base; repetición focalizada. |
| Suites API/PostgreSQL | API, persistencia, migraciones, seguridad | E2/E3-S | Línea base; repetición focalizada. |
| Suites UI/Playwright | UI, accesibilidad, flujos | E2 | Línea base; repetición focalizada. |
| Fundamento V | 19/19 hallazgos, 39 PostgreSQL + 26 no-PostgreSQL | E2 | Integridad y persistencia; condicionada. |
| Fundamento VI | 14/15 hallazgos | E1/E2 | Seguridad; F-08 abierto. |
| CC-PROD | Carga, PostgreSQL, respaldo, PITR, Prometheus | E2/E3-S | Producción local; no AWS. |
| Fase IX | 72/72 requisitos técnicos | E2/E3-S | Ingeniería; aceptación formal pendiente. |
| B39, B40, B47 | 26, 40 y 17 requisitos | E2/E3-S | Contratos y rendimiento. |

### 6.1. Los seis fundamentos de calidad

| Fundamento | Capacidades que lo evidencian | Evidencia existente | Experimentos CC-IVV |
| --- | --- | --- | --- |
| I — Corrección técnica y funcional | SIM, MOD, POW, MEC, CTL, PRT, SEN, FW, COM, INF, ENG, SPA, UI | Suites E2/E3-S B6–B47; CC-PROD | 01–17 |
| II — Eficiencia computacional | SIM-02, FW-05, QLT-02, REP-01 | B27, B40, CC-PROD; p95, allocs, memoria | 02, 18 |
| III — Calidad arquitectónica | Contratos B6–B47; separación control/protección/persistencia/UI | E1/E2; matrices de reutilización | 19 |
| IV — Fundamentación y validación científica | MOD, CTL, ENG, REP, SPA | 108 filas A; `CONTRAST`, `CONSOLIDATION` | 01–17 |
| V — Integridad y persistencia | INF-01–INF-09, QLT-03 | Fundamento V; 39 PostgreSQL + 26 no-PostgreSQL | 18 |
| VI — Seguridad y resiliencia | PRT-01–PRT-06, FW-01–FW-05, COM, QLT-04 | Fundamento VI; 14/15 hallazgos; F-08 abierto | 13–16, 18 |

La tabla no ordena los fundamentos por prioridad. Cada uno conserva la misma
jerarquía y sus evidencias se declaran por separado.

## 7. Cobertura y límites del inventario

1. **Cobertura de módulos:** B6, B7, B8, B9, B10, B11, B12, B13, B14, B15,
   B16, B17, B18, B19, B20, B21, B24, B25, B27, B33–B38, B39, B40, B41–B46,
   B47 y C01–C05 están representados por al menos una fila. B33–B38 se
   representan mediante las filas de MOD, CTL, COM y ENG que integran las
   familias; no se duplican filas de integración.
2. **Cobertura de variantes:** las 7 familias y 16 variantes de B7 están
   inventariadas.
3. **Cobertura científica:** las 151 filas del Fundamento IV se referencian
   desde las capacidades correspondientes; el Anexo A garantiza que ninguna
   familia de filas queda fuera. Las 11 filas E y 32 F se conservan como
   límites.
4. **Cobertura de pruebas:** las suites citadas son las registradas en la línea
   base; no se reejecutaron en CC-IVV-00.
5. **Granularidad:** este inventario no enumera cada símbolo, función o endpoint;
   el detalle de movimiento está en CC-RMC-00 y el detalle científico en la
   matriz del Fundamento IV.
6. **Datos de fabricante:** no se dispone de hojas de datos, curvas térmicas,
   mapas SRM reales ni parámetros identificados; los modelos son virtuales.
7. **Validación física:** no existe; ninguna fila alcanza E4–E6.

## 8. Conclusión del inventario

La línea base contiene 103 capacidades inventariadas en 16 dominios. Todas las
capacidades implementadas y documentadas tienen al menos una fila; las que no
pueden contrastarse computacionalmente se declaran limitadas, bloqueadas o no
aplicables. El inventario no declara conformidad ni valida ningún modelo: fija el
universo que CC-IVV debe cubrir y las precondiciones que deben resolverse antes
de cualquier afirmación industrial.

## Anexo A — Correspondencia con las 151 filas del Fundamento IV

La matriz del Fundamento IV conserva el estado individual de cada fila. Este
anexo garantiza que ninguna familia queda fuera del inventario; la auditoría
fila por fila se ejecuta en CC-IVV-19.

| Familia | Filas | Capacidades del inventario |
| --- | --- | --- |
| Modelos de máquinas | M01–M13 | MOD-01–MOD-07, MEC-01–MEC-03, SEN-01–SEN-02 |
| Control | C01–C18, C20 | CTL-01–CTL-12, PRT-01–PRT-03, ENG-04 |
| Electrónica de potencia | P01–P12 | POW-01–POW-10, MEC-05 |
| Emulación, sensores y actuadores | E01–E10 | SEN-01–SEN-05, MEC-04 |
| Métodos numéricos | N01–N03 | SIM-01–SIM-04 |
| Dimensionamiento | D01–D06 | ENG-02 |
| Aplicaciones industriales | A01–A11 | ENG-03, ENG-07 |
| Sintonización | T01–T03 | ENG-04 |
| Puesta en marcha | V01–V03 | ENG-06 |
| Históricos e informes | H01–H11 | INF-06, INF-07, REP-01–REP-06 |
| Interfaz y geometría | U01–U07 | SPA-01–SPA-08, UI-01–UI-04 |
| Bindings de runtime | B01 | SIM-01, ENG-07 |
| Transversales | X01–X10 | COM-01–COM-06, INF-01–INF-09, SPA-01, QLT-01–QLT-05 |
| Hallazgos F01–F42 | F01–F42 | PRT-01–PRT-06, FW-01–FW-05, CTL-01–CTL-12, ENG-02–ENG-06, REP-01–REP-06, SPA-01–SPA-08 |

Las filas E (F24, F29, F39, C13, C14, C15, C17, C18, E09, X08, X10) y las 32
filas F se conservan en la matriz con su estado; no se convierten en conformidad
por aparecer en este anexo.
