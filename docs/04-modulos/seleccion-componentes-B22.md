# Selección definitiva de componentes y plataformas de control — B22

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Bloque:** B22 — Fase IV, Integración física
**Documento:** Selección de plataformas, arquitecturas, componentes y BOM
**Versión:** 0.3
**Estado:** **Propuesta reformulada v0.3 para aprobación expresa del propietario** — catálogo operativo y validación modular; B22 reactivado; no aprobada, no comprada, B23 no iniciado
**Fecha:** 2026-12-06
**Decisión asociada:** DEC-B22-001 (propuesta)
**Alcance:** Siete familias B7 y dieciséis variantes; catálogo de equipos operables; componentes propios/comunes/específicos; validación modular HIL, bancos compartidos e instalaciones externas; BOM de adquisiciones justificadas.
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito y alcance

Este documento ejecuta el bloque B22: seleccionar las plataformas de control, definir tres arquitecturas físicas y establecer el **catálogo de equipos que ControlCore puede operar**, los requisitos de compatibilidad, la separación de componentes propios/comunes/específicos y la estrategia modular de validación. B22 no construye un laboratorio de máquinas eléctricas: valida tecnología propia de control con HIL, bancos compartidos e instalaciones externas.

**Lo que este documento hace:**

- Propone plataformas, arquitecturas, componentes, referencias comerciales, cálculos y BOM.
- Extiende la selección a las siete familias y dieciséis variantes como catálogo operativo, separando componentes propios, comunes y específicos (§16).
- Define módulos de validación M0–M5 y una BOM de adquisiciones justificadas, sin presuponer la compra de todas las variantes.
- Contrasta el perfil virtual con parámetros de fabricante y con las evidencias del laboratorio virtual.
- Establece el tratamiento documental de RF-019, RF-020, RNF-005 y SR-011.
- Identifica riesgos, límites y adaptaciones necesarias para B23/B24.

**Lo que este documento no hace:**

- No aprueba las selecciones: quedan sujetas a la aprobación expresa del propietario.
- No compra componentes, no energiza equipos, no ejecuta pruebas físicas ni inicia B23.
- No restringe la selección al inventario disponible ni impone límites presupuestarios arbitrarios; los costos son estimaciones de planificación.
- No construye un laboratorio de máquinas eléctricas ni presupone la compra de todas las variantes; las máquinas e instrumentación se comparten o se validan en instalaciones externas.
- No declara aptitud industrial, conformidad normativa, PL/SIL ni aceptación de riesgos.
- No atribuye funciones de seguridad a componentes que no las poseen.
- No sustituye la evaluación de riesgos, el diseño electrónico de B23 ni la validación física de B26.

La aprobación de este documento habilitaría únicamente el inicio de B23. Toda energización seguirá requiriendo autorización independiente conforme a RES-003.

## 2. Entradas, método y supuestos económicos

### 2.1. Entradas

- Perfil virtual y pendientes P-B35-01 a P-B35-23 (`docs/04-modulos/diseno-tecnico.md`, `docs/06-decisiones/decisiones-tecnicas-pendientes.md`).
- Requisitos RF-001–RF-027, RNF-001–RNF-005, SR-001–SR-014 y RES-001–RES-007.
- Arquitectura general, firmware, software, hardware e interfaces (`docs/02-arquitectura/`).
- Resultado de B21 y límites residuales (`docs/05-validacion/matriz-cumplimiento-B21.md`).
- Hojas de datos y páginas oficiales de fabricante citadas en §14.

### 2.2. Método

1. Partir de los requisitos y del perfil virtual aprobado.
2. Identificar candidatos comerciales con documentación oficial.
3. Contrastar parámetros reales y calcular desviaciones.
4. Dimensionar potencia, térmica, bus, frenado, encoder y protecciones.
5. Elaborar BOM por arquitectura con referencias, cantidades, precios y canales.
6. Separar propuesta, diseño, implementación, prueba y validación.
7. Registrar lo no verificado y lo que requiere B23/B24/B26.

### 2.3. Supuestos económicos

| Supuesto | Valor | Nota |
|---|---:|---|
| Tipo de cambio | 1 USD = 4.000 COP | Referencia de trabajo; no cotización oficial |
| Tipo de cambio EUR | 1 EUR = 4.350 COP | Solo para referencias europeas |
| Precios | Ex-works, sin IVA | Referencia de diciembre de 2026 |
| Logística e importación | 12 % del subtotal | Estimación; no incluye aranceles específicos |
| IVA | 19 % sobre bienes + logística | Estimación Colombia |
| Mano de obra de integración | No incluida | B23/B24 |
| Vigencia | 30 días | Los precios requieren cotización formal |

La disponibilidad en Colombia se expresa como **canal estimado**; no se verificó stock en tiempo real. Toda compra requerirá cotización y confirmación de referencia, plazo y autenticidad.

## 3. Plataformas de control seleccionadas

### 3.1. ESP32-S3

**Selección:** módulo `ESP32-S3-WROOM-1-N16R8` (16 MB flash, 8 MB PSRAM) sobre placa de evaluación `ESP32-S3-DevKitC-1-N16R8` para laboratorio; portadora propia en B23 para el producto.

| Parámetro | Valor | Implicación |
|---|---|---|
| CPU | Xtensa LX7 doble núcleo, hasta 240 MHz | Núcleo de control en un núcleo; comunicaciones en el otro |
| Memoria | 16 MB flash, 8 MB PSRAM, 512 KB SRAM | Núcleo, NVS, buffers y pila de red |
| Periféricos | MCPWM, PCNT, GPTimer, SPI, UART, I²C, ADC | PWM, encoder, captura temporal, RS-485, ADC externo |
| Base temporal | MCPWM capture hasta 80 MHz; GPTimer 80 MHz | M/T con resolución 12,5 ns; verificar en B24 |
| Alimentación | 3,3 V | DC-DC 24 V/5 V/3,3 V; secuencia y brownout |
| Temperatura | −40 a +85 °C (módulo) | Adecuado para laboratorio e industria moderada; placa de evaluación no es industrial |
| Herramientas | ESP-IDF 5.x, FreeRTOS, GCC, CMake | Sin costo de licencia |
| Certificación | Módulo con certificaciones de radio; **no** certificación industrial, funcional ni de seguridad | No es plataforma de seguridad |
| Ciclo de vida | Familia vigente; riesgo de obsolescencia a largo plazo | Portadora propia y aislamiento del HAL |

**Ventajas:** costo bajo, control directo de periféricos, 1 ms viable, ecosistema abierto, independencia de fabricante de PLC, base temporal suficiente para M/T.

**Límites:** no tiene PROFINET certificado; OPC UA solo mediante pila de terceros no certificada; ADC interno no se usa para señales críticas; requiere watchdog externo, aislamiento de interfaces y endurecimiento EMC en B23/B27. No se declara cumplimiento de plazo ni jitter hasta medirlo en B24.

### 3.2. PLC Siemens SIMATIC S7-1200 G2

**Selección:** CPU `6ES7214-1AH50-0XB0` — S7-1200 G2 CPU 1214C DC/DC/DC.

| Parámetro | Valor | Implicación |
|---|---|---|
| E/S integradas | 14 DI 24 V, 10 DO 24 V transistor 0,5 A | Mando, enclavamientos, señalización |
| Memoria | 250 KB programa / 750 KB datos / 20 KB retentiva | Programa SCL, DB de configuración y auditoría |
| PROFINET | 2 × RJ45, 100 Mbit/s, switch integrado | HMI, E/S remotas, SCADA |
| HSC | 6 × 100 kHz + 2 × 30 kHz; cuadratura 6 × 80 kHz + 2 × 20 kHz | **Límite crítico** para encoder de 4000 cuentas a 3000 rpm |
| PWM/PTO | 4 salidas hasta 100 kHz | PWM 20 kHz para VNH5019 |
| A/D integrada | No tiene | Requiere SM 1231 AI4 o sensores por bus |
| OPC UA | Servidor; requiere licencia Basic | SCADA/API; muestreo mínimo ~200 ms, no control |
| Modbus | TCP por CPU; RTU mediante CM 1241 | Compatibilidad con el mapa B19 |
| Programación | TIA Portal V20/V21 | Licencia STEP 7 Basic |
| Temperatura | −20 a +60 °C; IP20 | Gabinete |
| Ciclo de vida | G2 sustituye a G1; G1 en fase de salida | Seleccionar G2 evita obsolescencia |

**Ventajas:** hardware industrial, PROFINET, OPC UA, Modbus, soporte y distribución local, herramienta TIA consolidada.

**Límites:** el HSC integrado no permite 4000 cuentas/vuelta a 3000 rpm (200 kHz > 80/100 kHz); la medición a 1 ms cuantiza la velocidad; la A/D es de 13 bits y multiplexada; el OB de 1 ms tiene jitter; el PLC estándar no es PLC de seguridad; el puerto SCL duplica la lógica del núcleo y crea riesgo de divergencia. Por sí solo no satisface el perfil completo.

### 3.3. Comparación de plataformas

| Criterio | ESP32-S3 | S7-1200 G2 | Comentario |
|---|---|---|---|
| Control 1 ms | Sí, a verificar WCET/jitter | OB 1 ms, jitter de PLC | ESP32 conserva el núcleo C++ |
| Encoder 4000 cuentas a 3000 rpm | Sí (200 kHz) | No con HSC integrado | Decisivo para arquitectura B |
| Resolución 1 rpm a 1 ms | Sí con captura M/T 80 MHz | No con HSC a 1 ms | Decisivo |
| PWM 20 kHz | Sí | Sí (100 kHz) | Ambos |
| PROFINET | No certificado | Sí | Solo PLC |
| OPC UA | open62541, no certificado | Servidor + licencia | Preferir PLC/edge |
| Modbus RTU/TCP | Sí | Sí (CM 1241 / CPU) | Ambos |
| Costo de plataforma | Bajo | Alto | BOM §8 |
| Soporte local Colombia | Importación | Distribuidor autorizado | PLC con ventaja |
| Ciclo de vida | Medio | G2 vigente | G1 en salida |
| Seguridad funcional | No | No (CPU estándar) | Relé de seguridad independiente |

### 3.4. Alternativas evaluadas y no seleccionadas

| Alternativa | Motivo de no selección |
|---|---|
| ESP32-S3 con ADC interno para corriente/tensión | Ruido, no linealidad y 12 bits; se usa ADS8688 externo |
| ESP32 + pila PROFINET `p-net` | No certificada; no se declara compatibilidad PROFINET |
| S7-1200 G1 `6ES7214-1AG40-0XB0` | En fase de salida; G2 es el sucesor |
| S7-1500 + TM Count | Eleva costo y complejidad; queda como ampliación si se exige PLC autónomo a 3000 rpm |
| Maxon RE40 148867 | Kt 0,0302 N·m/A y J 1,42×10⁻⁵ kg·m² se alejan más del perfil; alternativa calificada |
| Driver maxon ESCON 50/5 | 4 cuadrantes y 5/15 A, pero integra el lazo y desplaza al núcleo; se usa solo como referencia de caracterización |
| Puente BTS7960 | Tensión máxima 27 V; margen insuficiente frente a 27,6 V de sobretensión |
| PLC de seguridad S7-1200F | No se selecciona en B22; la evaluación PL/SIL corresponde a B23/B29 |

## 4. Arquitecturas propuestas

### 4.1. Arquitectura A — ESP32 autónomo

```text
PC (API/UI/PostgreSQL) ── Ethernet ── W5500 ── ESP32-S3
                                              │
                    ┌─────────────────────────┼──────────────────────┐
                    │                         │                      │
              ADS8688 (I, V, T)        PCNT/MCPWM (encoder)     MCPWM PWM
                    │                         │                      │
                    └───────────────► núcleo C++ ◄──────────────────┘
                                              │
                                        VNH5019 ── motor ── encoder
                                              │
                         fuente 24 V ── bus DC ── chopper
                                              │
                    E-stop ── relé de seguridad ── contactor ── habilitación
```

El ESP32 ejecuta el núcleo C++ completo: adquisición, regulación, estados, comandos, protecciones de software, configuración, diagnóstico, Modbus RTU/TCP y Ethernet. La cadena de parada de emergencia, el disparo de sobrecorriente por hardware y la habilitación son independientes del software. La API, la UI y PostgreSQL se ejecutan en un PC conectado por Ethernet.

**Uso previsto:** laboratorio mínimo, desarrollo del núcleo físico y validación HIL. **No** sustituye la integración industrial con PLC.

### 4.2. Arquitectura B — PLC autónomo

```text
TIA Portal / HMI ── PROFINET ── S7-1200 G2 ── CM 1241 ── RS-485
                                      │
                    ┌─────────────────┼──────────────────┐
                    │                 │                  │
              HSC encoder       PWM 20 kHz          SM 1231 AI4
                    │                 │                  │
                    └──────────► SCL (control) ◄─────────┘
                                      │
                                VNH5019 ── motor ── encoder
                                      │
                    E-stop ── relé de seguridad ── contactor
```

El PLC ejecuta en SCL la máquina de estados, el arbitraje de comandos, el PI, las protecciones, la configuración y la auditoría. La parada de emergencia y la habilitación siguen siendo por hardware. El PLC aporta PROFINET, OPC UA y Modbus.

**Límite demostrado:** con 4000 cuentas/vuelta, 3000 rpm producen 200 kHz; el HSC admite 80 kHz en cuadratura y 100 kHz en una fase. La velocidad máxima con 4000 cuentas es ~1200 rpm en cuadratura o ~1500 rpm en una fase; a 1 ms la cuantización es de ~15 rpm. Por tanto, la arquitectura B no satisface el perfil completo sin un contador externo o un PLC superior.

**Uso previsto:** instalaciones que acepten un perfil reducido o que prioricen un único fabricante; no se recomienda como arquitectura principal del producto.

### 4.3. Arquitectura C — PLC + ESP32 (recomendada)

```text
HMI/SCADA ── PROFINET/OPC UA ── S7-1200 G2 ── Modbus TCP ── ESP32-S3
                                      │                        │
                          habilitación/parada            núcleo C++
                          por hardware y supervisión           │
                                      │                  VNH5019 ── motor
                                      │                        │
                          E-stop ── relé de seguridad ── contactor
                                      │
                          PC (API/UI/PostgreSQL) ── Ethernet ── ESP32/PLC
```

El ESP32 conserva el control, la regulación, la adquisición rápida, las protecciones de software y la configuración. El PLC ejerce supervisión, enclavamientos, mando de planta, protocolos industriales (PROFINET, OPC UA, Modbus) y HMI. La comunicación PLC–ESP32 es Modbus TCP (ESP32 servidor, PLC cliente) con ciclo de 10 ms, heartbeat de 50 ms y respuesta segura ante pérdida. El PLC puede retirar la habilitación por hardware sin pasar por el ESP32. La API/PostgreSQL residen en un PC o gateway industrial.

**Ventajas:** rendimiento completo, protocolos industriales, una sola lógica de control (el núcleo C++), independencia de fabricante del PLC mediante Modbus TCP/OPC UA, y camino de sustitución de PLC sin reescribir el control.

**Límites:** dos plataformas, mayor costo, latencia del enlace Modbus, ciberseguridad y configuración Siemens para PROFINET/OPC UA. No se declara seguridad funcional del conjunto.

### 4.4. Asignación de funciones

| Función | A — ESP32 | B — PLC | C — Híbrida |
|---|---|---|---|
| Adquisición de corriente, tensión y temperatura | ADS8688 + ESP32 | SM 1231 AI4 (13 bits) | ADS8688 + ESP32 |
| Adquisición de encoder | PCNT + captura MCPWM | HSC 80/100 kHz | PCNT + captura MCPWM |
| Regulación PI 1 ms | ESP32 (C++) | SCL en OB 1 ms | ESP32 (C++) |
| Máquina de estados y comandos | ESP32 | SCL | ESP32 |
| Protecciones de software | ESP32 | SCL | ESP32 |
| Parada de emergencia y habilitación | Hardware | Hardware | Hardware + supervisión PLC |
| Disparo de sobrecorriente | Comparador hardware | Comparador hardware | Comparador hardware |
| Supervisión e interlocks de planta | ESP32 | PLC | PLC |
| Configuración y auditoría | NVS/FRAM + API | DB + memory card + API | NVS/FRAM + API/PostgreSQL |
| Modbus RTU | ADM2483 | CM 1241 | ADM2483 + CM 1241 |
| Modbus TCP | W5500 | CPU | W5500 (servidor) / CPU (cliente) |
| PROFINET | No | Sí | Sí (PLC) |
| OPC UA | open62541 opcional, no certificado | Servidor + licencia | Servidor PLC |
| HMI/UI | React/API en PC | HMI/PC | HMI/PC + React |
| Watchdog | Task + TPS3823 | Watchdog de PLC | Ambos |

### 4.5. Recomendación

Se recomienda la **arquitectura C** para la evolución industrial y la **arquitectura A** como configuración mínima de laboratorio. La arquitectura B se conserva como referencia de equivalencia y para clientes que exijan un PLC único, con la limitación de encoder/velocidad documentada.

## 5. Estrategia de adaptación del núcleo C++

### 5.1. ESP32

| Contrato HAL | Implementación propuesta | Verificación |
|---|---|---|
| `IF-HAL-GPIO` | `driver/gpio` de ESP-IDF; entradas con filtro RC y Schmitt | B24/B25 |
| `IF-HAL-PWM` | MCPWM (20 kHz), salida complementaria/dirección a VNH5019 | B24: frecuencia, dead time, jitter |
| `IF-HAL-ADC` | ADS8688 por SPI (16 bits, 500 kSPS); no ADC interno | B24: linealidad, ruido, calibración |
| `IF-HAL-ENC` | PCNT para cuadratura; captura MCPWM para M/T | B24: 200 kHz, 4000 cuentas, 1 rpm |
| `IF-HAL-UART` | UART + ADM2483 (RS-485 aislado) | B24/B25: 115200 8E1, timeout |
| `IF-HAL-SPI` | SPI2/SPI3 para ADS8688, W5500, FRAM, microSD | B24: frecuencia y CRC |
| `IF-HAL-I2C` | I²C para FRAM y sensores auxiliares | B24 |
| Watchdog | Task watchdog + TPS3823 externo | B24: disparo y recuperación |
| Persistencia | NVS dos ranuras + FRAM FM24CL64B | B24: escritura atómica, corrupción |
| Tiempo | GPTimer/esp_timer; tarea de control prioritaria | B24: WCET y jitter |

**Planificación propuesta:** núcleo de control en un núcleo de CPU a prioridad alta; comunicaciones y red en el otro; tarea de integración de 100 µs y control/protección de 1 ms; sin asignación dinámica en el camino de control; colas acotadas; pila estática; sin excepciones no controladas. El determinismo bit a bit no se traslada al físico: B24 debe medir plazo y jitter. La compilación será C++20 con ESP-IDF; las pruebas de host reutilizan los mocks de B13–B21.

**Riesgo de punto flotante:** el núcleo usa doble precisión; el ESP32-S3 tiene FPU de precisión simple. B24 debe medir el coste de `double` y decidir entre mantener doble con presupuesto verificado o migrar el lazo a `float` con análisis de error. No se declara equivalencia numérica.

### 5.2. PLC y SCL/TIA Portal

| Función del núcleo | Equivalente SCL/TIA | Límite |
|---|---|---|
| Planificador 1 ms | OB30 cíclico 1 ms | Jitter y prioridad del PLC |
| Máquina de estados | FB de estados y transiciones | Reimplementación, no reutilización |
| Arbitraje de comandos | FB de validación y secuencia | Debe replicar B16 |
| PI y anti-windup | FB propio o `PID_Compact` | Sintonía y muestreo distintos |
| Protecciones | FB de umbrales, histéresis y latch | Debe replicar B15 |
| Configuración | DB retentiva + memory card | Sin SHA-256 nativo; implementar huella |
| Auditoría | DB/archivo + OPC UA/HMI | Retención y append-only a verificar |
| Encoder | HSC | 80/100 kHz; límite de 1200/1500 rpm |
| PWM | Salida PTO/PWM 20 kHz | Resolución y jitter |
| Modbus RTU | `MB_COMM_LOAD`/`MB_MASTER` + CM 1241 | Mapa B19 |
| Modbus TCP | `MB_CLIENT`/`MB_SERVER` | Mapa B19 |
| OPC UA | Servidor del CPU + licencia Basic | Muestreo ≥200 ms; no control |

La adaptación a SCL es una **reimplementación funcional**, no una traducción automática del C++. Exige pruebas de equivalencia por función y un análisis de divergencia. No se declara equivalencia hasta B24/B25.

### 5.3. Independencia de fabricante

- El núcleo C++ y sus contratos permanecen independientes del PLC y del fabricante.
- La integración con PLC usa Modbus RTU/TCP y OPC UA, no APIs propietarias.
- El puerto SCL/TIA se aísla como adaptador de plataforma; no se convierte en la lógica principal.
- Cualquier PLC con Modbus TCP/OPC UA puede sustituir al Siemens en la arquitectura C sin cambiar el núcleo.
- Las funciones específicas de Siemens (PROFINET, OPC UA, TIA) quedan en el PLC, no en el núcleo.

## 6. Protocolos y compatibilidad efectiva

| Protocolo | ESP32-S3 | S7-1200 G2 | Uso propuesto | Límite |
|---|---|---|---|---|
| Modbus RTU | Sí, ADM2483, 115200 8E1 | Sí, CM 1241 | Mapa B19, sensores, enlace de respaldo | No es función de seguridad |
| Modbus TCP | Sí, W5500, servidor | Sí, CPU, cliente/servidor | PLC–ESP32, API/SCADA | Latencia y pérdida de enlace |
| Ethernet | 10/100, W5500 | 2 × PROFINET 10/100 | API/UI, telemetría | Sin switch gestionado en B22 |
| PROFINET | No certificado | Sí, IO controller/device | HMI, E/S remotas, SCADA | Solo PLC |
| OPC UA | open62541 opcional, no certificado | Servidor + licencia Basic | SCADA/API | Muestreo ≥200 ms; no control |

**Decisiones de compatibilidad:**

- Modbus TCP es el enlace primario PLC–ESP32 en la arquitectura C; Modbus RTU queda para el mapa B19 y como respaldo.
- PROFINET no se implementa en ESP32; no se declara compatibilidad con una pila no certificada.
- OPC UA se sirve desde el PLC o un gateway; no se usa para el lazo de control.
- Modbus no se considera función de seguridad; la parada de emergencia y la habilitación son por hardware.

## 7. Componentes físicos seleccionados

### 7.1. Motor y carga

**Selección:** Dunkermotoren `GR63x55`, bobinado 24 V, escobillas de grafito, 3350 rpm nominales, 4,9 A, 0,27 N·m. Referencia de familia; el código de pedido exacto, eje, brida y opción de sensor térmico se confirman con el distribuidor.

| Parámetro | Virtual P-B35-01 | Real GR63x55 24 V | Desviación |
|---|---:|---:|---:|
| Tensión nominal | 24 V | 24 V | 0 |
| Corriente nominal | 5 A | 4,9 A | −2 % |
| Par nominal | 0,275 N·m (5 A) | 0,27 N·m (4,9 A) | −2 % |
| Velocidad nominal | 3000 rpm | 3350 rpm | +12 % |
| `K_t` / `K_e` | 0,055 | 0,064 | +16 % |
| `R` | 1,2 Ω | 0,6 Ω | −50 % |
| `L` | 4 mH | 1,5 mH | −62,5 % |
| `J` | 5×10⁻⁴ kg·m² | 7,5×10⁻⁵ kg·m² | −85 % (se compensa con disco) |
| `B` (de fricción) | 5×10⁻⁵ | ≈5,2×10⁻⁵ | +4 % |
| `T_L` | 0,1 N·m | Freno Ogura HB-0.5, 0,5 N·m, reducción 2:1; máximo 0,25 N·m referido | A calibrar |

**Ajuste de inercia:** disco de acero de 90 mm de diámetro × 8 mm de espesor, masa ≈0,40 kg, `J ≈ 4,05×10⁻⁴ kg·m²`; con el rotor y el acoplamiento se alcanza `J ≈ 5×10⁻⁴ kg·m²`, próximo al perfil virtual. La constante mecánica resulta `τ_m = J/B ≈ 9,6 s`, frente a 10 s virtuales.

**Punto de operación real a 3000 rpm:** `E = K_e·ω = 20,1 V`; con 24 V y `R = 0,6 Ω`, la corriente máxima es `(24 − 20,1)/0,6 = 6,5 A` y el par máximo `0,416 N·m`. A 5 A el par es `0,320 N·m`. El motor real tiene más margen de par que el virtual a 3000 rpm, pero su corriente continua nominal es 4,9 A; se limita a 4,9 A y se aplica derating provisional a 4,4 A a 40 °C, a confirmar en B26.

**Rampas:** para 6000 rpm/s (628 rad/s²), `T = J·α + T_L + fricción = 0,314 + 0,124 = 0,438 N·m`; la envolvente `T_max(ω) = 2,56 − 0,006827·ω` permite 6000 rpm/s hasta ≈2970 rpm. Para 1000 rpm/s, `T ≈ 0,176 N·m`, factible en todo el rango. Las ganancias PI aprobadas no se reutilizan sin verificación: con el motor real y el disco, el polo dominante es ≈13,8 rad/s y `G_dc ≈ 372 rad/s` por unidad de duty; un cálculo provisional para `ω_c = 33,3 rad/s` da `K_p ≈ 0,0065` y `K_i ≈ 0,0895`. **B24 debe identificarlos y verificarlos.**

**Carga:** freno de histéresis Ogura HB-0.5 de 0,5 N·m, 24 V, baja inercia, acoplado por reducción 2:1. A 3000 rpm el freno gira a 1500 rpm y el par disponible referido al motor es 0,25 N·m; el punto de 0,1 N·m es el 40 % del nominal. La calibración, histéresis térmica y deriva se verifican en B24.

### 7.2. Etapa de potencia

**Selección:** STMicroelectronics `VNH5019A-E`, puente H completo con drivers, bomba de carga, sensado de corriente, protección de cruce, subtensión, sobretensión y apagado térmico.

| Parámetro | Valor | Margen |
|---|---:|---|
| Tensión de operación | 5,5–24 V | 24 V nominal; 27,6 V de OVP queda sobre operación y bajo 41 V absolutos |
| Corriente continua | 30 A | 10 A pico: 3× |
| Límite de corriente | 30–70 A | Fusible 15 A y limitación de software |
| `R_DS(on)` total | 18 mΩ típico | Conducción 1,8 W a 10 A; 2,7 W a 150 °C |
| PWM | Hasta 20 kHz | 20 kHz |
| Sensado | Salida CS proporcional | Se complementa con INA240 y shunt de 5 mΩ |
| Protecciones | Térmica, UV, OV, cortocircuito, cruce | No es función de seguridad |

**SOA y térmica:** a 10 A, conducción 1,8 W típica / 2,7 W en caliente; conmutación estimada `0,5·V·I·(t_r+t_f)·f ≈ 0,48 W`; total 2,3–3,2 W. Con `R_th(j-a) ≈ 20–25 K/W` (PCB con cobre y disipador), `ΔT ≈ 46–80 K`; `T_j` queda por debajo de 150 °C con ambiente de 25–50 °C. A 5 A la disipación es ≈0,7–1,2 W. El pico de 10 A/5 ms es térmicamente despreciable. La SOA de cortocircuito no se declara: se usan fusible, límite de corriente, apagado térmico y disparo por hardware; B23/B26 deben verificarlo.

**Alternativa de referencia:** maxon `ESCON 50/5` (5 A continuos, 15 A pico, 10–50 V, 4 cuadrantes, encoder, USB, ~USD 364). No se selecciona como etapa del núcleo porque integra el lazo y desplaza al controlador; se reserva para caracterización del motor y comparación.

### 7.3. Alimentación, bus DC y absorción regenerativa

**Selección:** Mean Well `SDR-480-24`, 24 V, 20 A, 480 W, riel DIN, PFC, entrada 90–264 VAC.

| Carga | Corriente |
|---|---:|
| Motor, pico | 10 A |
| Freno de histéresis | 0,5 A |
| Lógica, ESP32/PLC, relés | 1,0 A |
| Contactor y señalización | 0,2 A |
| **Total pico** | **11,7 A** |
| Margen sobre 20 A | 8,3 A (41 %) |

**Bus DC:** `C_bus = 2200 µF / 35 V`. Rizado a 20 kHz: `ΔV = I·d/(C·f) = 5·0,5/(0,0022·20 000) ≈ 0,057 V` a 5 A; 0,114 V a 10 A. La capacidad entre 24 y 27,6 V absorbe `0,5·C·(27,6² − 24²) ≈ 0,20 J`.

**Frenado regenerativo:** la energía cinética a 3000 rpm con `J = 5×10⁻⁴` es `0,5·J·ω² ≈ 24,7 J`. Sin absorbedor, el bus subiría a `√(24² + 2·24,7/0,0022) ≈ 152 V`, destructivo. **El chopper es obligatorio.** Chopper propuesto: MOSFET `IRFP260N`, comparador `LM393`, umbral 27,0 V con histéresis 26,5/27,2 V, resistencia `10 Ω / 100 W`; a 27 V disipa 72,9 W y evacúa 24,7 J en ≈0,34 s. La resistencia de 100 W cubre el pulso con margen; B23 debe verificar el pulso y la temperatura. TVS `SMBJ33A` y fusible de 15 A como protección de respaldo.

**Nota:** la fuente SDR-480-24 no es regenerativa; el chopper evita que la energía vuelva a la fuente. No se declara que la fuente absorba regeneración.

### 7.4. Encoder, base temporal y observabilidad

**Selección:** Autonics `E40S8-1000-3-T-24`, incremental, 1000 ppr, canales A/B/Z, salida totem 24 V, 300 kHz, 5000 rpm, eje 8 mm, IP50, −10 a +70 °C.

- Resolución: `1000 × 4 = 4000 cuentas/vuelta` ≥ 3000.
- A 3000 rpm: 50 rev/s × 4000 = 200 000 cuentas/s; 5 µs entre cuentas.
- ESP32: captura MCPWM a 80 MHz (12,5 ns); ventana M/T de 1 ms → error relativo `12,5 ns/1 ms = 1,25×10⁻⁵` → `0,0375 rpm` a 3000 rpm. Cumple ≤1 rpm.
- PLC: HSC 80 kHz en cuadratura o 100 kHz en una fase; 200 kHz excede el límite. Velocidad máxima ≈1200 rpm (cuadratura) o ≈1500 rpm (una fase); a 1 ms la cuantización es ≈15 rpm. **No cumple el perfil completo.**
- Acondicionamiento: 24 V → 3,3 V con divisor, `74HCT14` y clamp; cable apantallado y <2 m en laboratorio; terminación y filtro en B23.

**Observabilidad independiente:** se añade un sensor inductivo `NJ2-12GM-N` con rueda de 60 dientes y un observador de fuerza contraelectromotriz basado en tensión/corriente. La rueda da 1 pulso por diente (50 rpm de resolución a 3000 rpm), suficiente para presencia, sobrevelocidad y plausibilidad, no para 1 rpm. Si se pierde el encoder, la velocidad sigue siendo desconocida y la parada no se confirma; la evidencia independiente es eléctrica (corriente, tensión, modelo), no una segunda medida de 1 rpm. No se atribuye certificación a esta observabilidad.

### 7.5. Sensores eléctricos y térmicos

| Señal | Componente | Rango / precisión | Interfaz |
|---|---|---|---|
| Corriente de motor | `INA240A1` + shunt `5 mΩ / 1 % / 3 W` | ±10 A → ±1 V; 400 kHz | ADS8688 |
| Tensión de bus | Divisor 100 kΩ/10 kΩ + RC | 0–40 V → 0–3,6 V | ADS8688 |
| Temperatura de motor | PT1000 clase A + `MAX31865` | −40 a +150 °C; ±0,5 °C típico | SPI |
| Temperatura de potencia | NTC 10 kΩ en disipador + ADS8688 | −40 a +125 °C | ADS8688 |
| Temperatura de ambiente | NTC 10 kΩ | −20 a +80 °C | ADS8688 |
| Velocidad independiente | `NJ2-12GM-N` + rueda 60 dientes | Presencia/sobrevelocidad | GPIO/timer |

El ADS8688 es de 16 bits, 8 canales, 500 kSPS, entrada ±10 V, SPI; sustituye al ADC interno del ESP32 para señales críticas. La corriente se mide en el camino del motor; la tensión de bus se filtra y se valida contra el estado del PWM. El PT1000 se monta en el bobinado o en la carcasa según la opción de fábrica; el punto de medida y la clase térmica se confirman en B23/B26.

### 7.6. Almacenamiento, E/S e interfaces

| Función | Componente | Nota |
|---|---|---|
| Configuración no volátil | NVS de ESP32, dos ranuras + `FM24CL64B` FRAM | Escritura atómica, SHA-256, recuperación |
| Registro local | microSD industrial 8 GB | Eventos y evidencia; extraíble |
| Configuración PLC | DB retentiva + memory card 4 MB | `6ES7954-8LC04-0AA0` |
| Persistencia central | PostgreSQL 18.7 en PC/gateway | Fuera del camino de control |
| RS-485 | `ADM2483BRWZ` aislado 2,5 kV | 115200 8E1, 120 Ω, bias, TVS |
| Ethernet | `W5500` SPI 10/100 | Modbus TCP/API; no PROFINET |
| Ethernet PLC | 2 × PROFINET integrado | HMI/SCADA |
| USB | `ADuM3160` | Programación aislada |
| Entradas digitales 24 V | 2 × `LTV-847S` (8 canales optoacoplados) | E-stop, modo, límites, realimentación de contactor |
| Salidas digitales | 4 × relé `G5LE-1-DC24` + `ULN2803A` | Contactor, habilitación, señalización |
| E/S del PLC | 14 DI / 10 DO integradas; SM 1231 AI4 en arquitectura B | Mando y supervisión |

El módulo de E/S `S19` de la BOM agrupa 8 entradas optoacopladas y 4 salidas a relé; el PLC usa sus E/S integradas y, en arquitectura B, el `SM 1231 AI4`.

### 7.7. Protecciones y cadena de seguridad

| Función | Implementación | ¿Certificada? |
|---|---|---|
| Parada de emergencia | Pulsador `XALK178G` → relé `PNOZ s4` → contactor `LC1D12BD` | El relé es de seguridad; el conjunto no se declara PL/SIL |
| Habilitación | Contacto del relé en serie con la bobina del contactor; realimentación a PLC/ESP32 | Hardware; no software |
| Sobrecorriente instantánea | Comparador de shunt 10 A + latch → cadena de habilitación | Hardware; no certificado como PL |
| Sobrecorriente temporizada | Software B15 + fusible 15 A | Software + fusible |
| Sobretensión | TVS 33 V + chopper 27 V + protección VNH5019 | Hardware/software |
| Subtensión | VNH5019 UV + software B15 | Hardware/software |
| Sobretemperatura | PT1000/NTC + apagado VNH5019 | Hardware/software |
| Watchdog | TPS3823 externo + task watchdog | Hardware/software |
| Polaridad inversa | MOSFET P + fusible | Hardware |
| Aislamiento de red | Transformador 500 VA + RCD + breaker | Instalación |

**Separación control/servicio de seguridad:** la parada de emergencia, el disparo de sobrecorriente por hardware y la habilitación no pasan por el software. El software no es barrera única. El relé de seguridad `PNOZ s4` es un componente certificado, pero **no certifica** el conjunto motor-controlador-instalación. La CPU S7-1200 G2 estándar no es CPU F; el ESP32 no es plataforma de seguridad; el VNH5019 no es un driver de seguridad. No se atribuye PL/SIL al sistema.

### 7.8. Aislamiento y EMC

- SELV 24 V; aislamiento reforzado en RS-485 (`ADM2483`, 2,5 kV) y USB (`ADuM3160`).
- Separación ≥8 mm entre red y SELV en fuente, borneras y gabinete; tierra de protección única.
- Cable de motor apantallado, pantalla a tierra en ambos extremos; ferritas; lazo de corriente pequeño.
- PWM a 20 kHz; filtro RC en sensores; separación de potencia y señal; plano de tierra.
- Transformador de aislamiento 500 VA, breaker 2P 10 A y RCD para el banco.
- EMC, disposición, creepage, clearances y ensayos: B23/B27. No se declara cumplimiento EMC en B22.

## 8. BOM y costos

Las BOM completas están en `docs/04-modulos/bom-B22/`:

- `bom-B22-A-esp32.csv`
- `bom-B22-B-plc.csv`
- `bom-B22-C-hibrida.csv`
- `bom-B22-resumen.csv`

### 8.1. Resumen por arquitectura

| Arquitectura | Bienes USD | Logística 12 % | IVA 19 % | Total USD | Total COP |
|---|---:|---:|---:|---:|---:|
| A — ESP32 autónomo | 3.370,00 | 404,40 | 717,14 | 4.491,54 | **17.966.160** |
| B — PLC autónomo | 5.450,00 | 654,00 | 1.159,76 | 7.263,76 | **29.055.040** |
| B + HMI KTP400 | 6.150,00 | 738,00 | 1.308,72 | 8.196,72 | **32.786.880** |
| C — PLC + ESP32 | 5.284,00 | 634,08 | 1.124,44 | 7.042,52 | **28.170.080** |
| C + HMI KTP400 | 5.984,00 | 718,08 | 1.273,40 | 7.975,48 | **31.901.920** |

**Componentes compartidos:** 3.186 USD en bienes (motor, encoder, etapa de potencia, fuente, chopper, relé de seguridad, e-stop, contactor, protecciones, freno de histéresis Ogura HB-0.5, sensor inductivo, gabinete, aisladores, disco, transformador, cableado y módulo de E/S de 8 DI/4 DO).

**Diferencia por arquitectura:**

- A añade 184 USD: ESP32, W5500, microSD, portadora de control y cable USB.
- B añade 2.264 USD: CPU G2, CM 1241, SM 1231 AI4, TIA Basic, memory card, licencia OPC UA, switch, cable PROFINET y montaje.
- C añade 1.914 USD: ESP32/portadora (184) + CPU G2, CM 1241, TIA Basic, memory card, licencia OPC UA, switch, cable y montaje (1.730), sin SM 1231 AI4.

**Lectura económica:** A es la opción de menor costo (≈64 % de C) y cubre el desarrollo del núcleo; C cuesta ligeramente menos que B porque no requiere módulo analógico, y ofrece el perfil completo y protocolos industriales. B solo se justifica si se exige un PLC único y se acepta el límite de encoder/velocidad.

### 8.2. Configuración mínima viable del laboratorio

- Arquitectura A + PC existente + fuente + cadena de seguridad + motor/encoder/carga.
- Costo estimado: **17,97 millones COP** (bienes, logística e IVA).
- Cubre: núcleo C++ físico, 1 ms, M/T, PI, protecciones de software, Modbus RTU/TCP, configuración y diagnóstico.
- No cubre: PROFINET, OPC UA certificado, HMI industrial ni validación de PLC.

### 8.3. Alternativas de ampliación

| Ampliación | Costo incremental estimado | Uso |
|---|---:|---|
| PLC + ESP32 (C) | +10,2 millones COP sobre A | Integración industrial y protocolos |
| HMI KTP400 Basic | +3,7 millones COP | Operación local sin PC |
| PC industrial edge | +4,0 millones COP (USD 900) | API/PostgreSQL 24/7 |
| Segundo motor/encoder/carga | +5–8 millones COP | Comparación de familias B33–B36 |
| Fuente reversible o chopper de mayor potencia | +2–4 millones COP | Frenado regenerativo intensivo |

Los valores son estimaciones de planificación; no son cotizaciones.

### 8.4. Catálogo operativo y validación modular

La reformulación de §16 sustituye la propuesta de laboratorio completo por un catálogo de equipos operables, requisitos de compatibilidad, módulos de validación M0–M5 y una BOM de adquisiciones justificadas (`bom-B22-validacion.csv` / `bom-B22-validacion-resumen.csv`). La base A/B/C se conserva como plataforma de control; no se presupone la compra de máquinas, dinamómetro, instrumentación ni laboratorio EMC.

## 9. Resolución documental de P-B35-01 a P-B35-23

| ID | Resolución B22 | Evidencia / límite |
|---|---|---|
| P-B35-01 | Confirmado con Dunkermotoren GR63x55 24 V: 4,9 A, 0,27 N·m, 3350 rpm, `K_t` 0,064, `R` 0,6 Ω, `L` 1,5 mH, `J` 7,5×10⁻⁵. Se añade disco para `J ≈ 5×10⁻⁴`. | Diferencias de `K_t`, `R`, `L`; PI y envolvente se recalculan en B24. |
| P-B35-02 | Encoder 1000 ppr ×4 = 4000; captura 80 MHz; M/T 1 ms → 0,0375 rpm. | PLC limitado a 1200/1500 rpm; B24 verifica 200 kHz y 1 rpm. |
| P-B35-03 | ESP32: integración 100 µs, control 1 ms; sin determinismo bit-exacto. | WCET/jitter se miden en B24; no se declara plazo. |
| P-B35-04 | Tareas 1/10/100 ms; watchdog 10 ms + TPS3823; PWM 20 kHz. | B24 mide jitter y desviación. |
| P-B35-05 | ±3000 rpm; 6000 rpm/s hasta ≈2970 rpm; 1000 rpm/s en todo el rango. | B24 verifica rampas y saturación. |
| P-B35-06 | Ganancias virtuales no reutilizables; cálculo provisional `K_p ≈ 0,0065`, `K_i ≈ 0,0895` para `ω_c ≈ 33,3 rad/s`. | B24 identifica y valida MF/MG/sobreimpulso. |
| P-B35-07 | OC 10 A hardware + 5,5/7,5/10 A software; OV 27,6 V; UV 20,4 V; térmicas; fusible 15 A; VNH5019 30 A. | SOA y térmica a verificar en B23/B26. |
| P-B35-08 | Parada por caída libre, rampa o chopper; encoder válido para confirmar; sin encoder, parada no confirmada. | Tiempos y energía se miden en B24/B26. |
| P-B35-09 | Freno de histéresis Ogura HB-0.5 con reducción 2:1; carga referida 0,25 N·m; perfil ajustable. | Calibración y deriva en B24. |
| P-B35-10 | Modbus 115200 8E1; timeout 50 ms; 3 intentos; heartbeat 50 ms. | Compatible con ADM2483/CM 1241; B25 verifica. |
| P-B35-11 | Escala 4×4 sin cambios; no se asigna PL/SIL. | Evaluación inicial/residual pendiente B23/B29. |
| P-B35-12 | SS-01: deshabilitación, velocidad desconocida y parada no confirmada; observabilidad independiente por sensor inductivo y modelo. | No es medida certificada; B24/B26. |
| P-B35-13 | E-stop, OC por hardware y habilitación por contactor; software no es barrera única. | Relé PNOZ s4 certificado; conjunto no certificado. |
| P-B35-14 | ESP32 NVS dos ranuras + FRAM; PLC DB retentiva + memory card. | Corrupción y escritura atómica en B24. |
| P-B35-15 | Sin cambio; retención en API/PostgreSQL. | B23/B24. |
| P-B35-16 | Sin cambio; autenticación local. | B23/B24. |
| P-B35-17 | Modbus RTU 115200 8E1; CM 1241 y ADM2483. | Mapa B19; B25. |
| P-B35-18 | API/UI en PC o gateway; comando ≤100 ms, estado ≤50 ms, telemetría 10 Hz. | B25 mide latencias. |
| P-B35-19 | PostgreSQL 18.7 en PC/gateway; fuera del camino de control. | B23/B25. |
| P-B35-20 | Pruebas por unidad; evidencia SHA-256; repetición solo virtual. | B24/B25/B26. |
| P-B35-21 | Prioridades sin cambio. | — |
| P-B35-22 | Acto de aprobación conservado. | — |
| P-B35-23 | Hardware seleccionado en este documento. | **Pendiente de aprobación del propietario**; B23 no iniciado. |

## 10. Tratamiento de RF-019, RF-020, RNF-005 y SR-011

| Requisito | Medida B22 | Cobertura propuesta | Verificación | Residual |
|---|---|---|---|---|
| RF-019 — pérdida de control y fallas de potencia | VNH5019 con FAULT/CS, INA240 + shunt, divisor de bus, coherencia PWM–corriente–tensión, detección de circuito abierto y cortocircuito | Clases observables: sobrecorriente, cortocircuito, circuito abierto, bus caído, conmutación incoherente | Inyección de fallas B24/B25; análisis B23 | Cobertura y tiempos no verificados; no es función de seguridad |
| RF-020 — fallas internas del controlador | TPS3823 externo, task watchdog, brownout, CRC de configuración, pila/colas acotadas, comprobación de plazo; PLC con watchdog y diagnóstico | Ejecución, memoria, temporización y recursos | B24/B25; análisis de cobertura | Cobertura y tiempos pendientes; no PL/SIL |
| RNF-005 — detección de fallas internas y disponibilidad de protecciones | Watchdog físico + cadena de habilitación + relé de seguridad + protecciones independientes | Las protecciones críticas no dependen del software | B24/B25/B26 | Disponibilidad y eficacia no verificadas |
| SR-011 — pérdida de control y fallas de potencia observables | PF-010; medidas anteriores; respuesta: deshabilitar, latch, estado seguro, registro | Detección y respuesta observable | Análisis y prueba B24/B25 | Sin evaluación de riesgos ni PL/SIL; aceptación pendiente |

**Conclusión:** B22 aporta medidas de diseño y un plan de verificación, no evidencia de cumplimiento. RF-019, RF-020, RNF-005 y SR-011 permanecen **parciales** hasta B24/B25/B26. No se declara que las fallas sean detectadas en todos los casos ni que las protecciones sean suficientes para uso industrial.

## 11. Riesgos de selección

| ID | Riesgo | Causa | Consecuencia | Mitigación | Estado |
|---|---|---|---|---|---|
| R-B22-01 | ESP32 no es plataforma industrial certificada y su ciclo de vida es medio | Módulo de consumo, placa de evaluación | Obsolescencia, EMC, temperatura | Portadora propia, módulo industrial, watchdog externo, HAL aislado, plan de reemplazo | Abierto |
| R-B22-02 | PLC autónomo no alcanza 3000 rpm con 4000 cuentas | HSC 80/100 kHz | Perfil reducido o pérdida de resolución | Arquitectura C o contador externo/PLC superior | Documentado |
| R-B22-03 | VNH5019 opera a 24 V y la OVP llega a 27,6 V | Margen de tensión | Estrés del puente | TVS, chopper, abs. max 41 V, verificación B23 | Abierto |
| R-B22-04 | Motor real difiere del virtual (`K_t`, `R`, `L`, `J`) | Catálogo vs perfil | PI, rampas y métricas distintas | Disco de inercia, recálculo y verificación B24 | Abierto |
| R-B22-05 | Dependencia de importación y plazos | Proveedores únicos, logística Colombia | Retraso y sobrecosto | Dos fuentes, cotización, stock local, compra anticipada | Abierto |
| R-B22-06 | Brecha de seguridad funcional | Componentes no certificados para PL/SIL | Falsa confianza | Relé de seguridad, cadena independiente, evaluación B23/B29 | Abierto |
| R-B22-07 | Licencias y versiones TIA/OPC UA | Dependencia de software Siemens | Costo y compatibilidad | TIA Basic V20, licencia OPC UA, inventario | Abierto |
| R-B22-08 | ESP32 sin PROFINET/OPC UA certificados | Pilas no certificadas | Integración limitada | PLC o gateway para protocolos industriales | Documentado |
| R-B22-09 | Freno de histéresis con deriva térmica | Carga térmica y control | Perfil de carga no reproducible | Calibración y límite de duty en B24 | Abierto |
| R-B22-10 | EMC y puesta a tierra | PWM 20 kHz, cables de motor | Ruido en sensores y encoder | Cable apantallado, filtros, layout B23, ensayos B27 | Abierto |
| R-B22-11 | G2 es producto nuevo | Madurez y disponibilidad | Plazos o firmware | Distribuidor autorizado, TIA V20/V21, plan de respaldo | Abierto |
| R-B22-12 | Componentes falsificados | Canales grises | Fallo o riesgo | Compra en distribuidor autorizado, trazabilidad | Abierto |

No se asigna probabilidad ni severidad: la evaluación de riesgos inicial y residual sigue pendiente conforme a B5/B23.

## 12. Trazabilidad

| Selección B22 | Requisitos | Pendientes | Verificación |
|---|---|---|---|
| ESP32-S3 + HAL | RF-001–RF-027; RNF-001; RNF-005 | P-B35-03/04/12/14 | B24/B25 |
| S7-1200 G2 + TIA | RF-014; RF-019; RF-020; RNF-005 | P-B35-13; P-B35-18/19 | B24/B25 |
| Arquitectura C | RF-014; RF-019–RF-022; SR-011 | P-B35-23 | B23/B25 |
| VNH5019 + INA240 + ADS8688 | RF-012–RF-015; RF-019 | P-B35-07 | B23/B24/B26 |
| Motor GR63x55 + disco + freno | RF-005–RF-013; SR-005 | P-B35-01/05/06/09 | B24/B26 |
| Encoder 4000 + captura M/T | RF-011–RF-013; SR-006 | P-B35-02 | B24/B26 |
| Chopper + fuente + bus | RF-015; RF-021; SR-008; SR-012 | P-B35-07/08 | B23/B24/B26 |
| Relé PNOZ s4 + contactor + e-stop | RF-003; RF-004; SR-003; SR-011; SR-014 | P-B35-13 | B23/B26/B29 |
| NVS/FRAM + memory card + PostgreSQL | RF-023–RF-027; RNF-002–RNF-004 | P-B35-14/19 | B24/B25 |
| Modbus RTU/TCP + OPC UA/PROFINET | RF-014; RNF-005 | P-B35-10/17/18 | B25 |
| RF-019 / RF-020 / RNF-005 / SR-011 | Críticos | P-B35-07/13 | B24/B25/B26 |

## 13. Limitaciones y solicitud de aprobación

### 13.1. Limitaciones

- Los precios son referencias de diciembre de 2026, no cotizaciones; no incluyen aranceles específicos, transporte real ni mano de obra.
- La disponibilidad en Colombia es estimada por canal; no se verificó stock en tiempo real.
- Las hojas de datos confirman parámetros típicos, no el comportamiento del conjunto.
- No se ejecutaron pruebas eléctricas, térmicas, EMC, de vibración, de aislamiento ni de seguridad funcional.
- No se midió WCET, jitter, latencia Modbus, precisión del encoder ni comportamiento del chopper.
- No se verificó la compatibilidad mecánica motor-encoder-disco-freno; es B23.
- No se evaluó PL/SIL ni la conformidad con ISO 13849-1, IEC 62061 o IEC 60204-1.
- La alternativa de PLC autónomo no cumple el perfil completo de encoder/velocidad.
- El ESP32 no es plataforma de seguridad ni tiene PROFINET/OPC UA certificados.
- No se compraron componentes ni se energizó ningún equipo.
- Las máquinas de inducción y síncrona se seleccionan en 230/400 V; los modelos virtuales normalizados a 24 V no constituyen validación eléctrica de la máquina física. B24 debe reidentificar y reescalar.
- Las referencias de PMSM IPM, SRM, síncrona, híbrido de 3 fases y VR requieren cotización y confirmación de disponibilidad.
- La instalación de 400 V, la EMC, la compatibilidad mecánica y la seguridad funcional son B23/B27/B29; no están verificadas.

### 13.2. Solicitud de aprobación

Se solicita al propietario aprobar expresamente:

1. Las plataformas **ESP32-S3** y **Siemens S7-1200 G2 CPU 1214C DC/DC/DC**.
2. Las arquitecturas A, B y C, con **C como recomendada** y **A como mínimo de laboratorio**.
3. La lista de componentes y referencias de §7 y las BOM de §8.
4. El presupuesto de referencia de la **base de control** A/B/C: A **17,97 M COP**; B **29,06 M COP**; C **28,17 M COP** (con HMI: B 32,79 M; C 31,90 M). La BOM de validación se aprueba en el punto 8 y no presupone el laboratorio completo.
5. La resolución documental de P-B35-01 a P-B35-23 de §9.
6. El tratamiento de RF-019, RF-020, RNF-005 y SR-011 de §10, con verificación pendiente en B24/B25/B26.
7. La reformulación de §16: catálogo operativo, requisitos de compatibilidad y separación propios/comunes/específicos.
8. La estrategia modular M0–M5 y la BOM de validación de §16.6, con bienes base, condicionales y servicios externos.
9. La compra por módulos, sin presuponer todas las variantes ni imponer un límite presupuestario.

La aprobación habilita B23 (diseño electrónico y banco), no la compra, la energización ni las pruebas físicas. B23 requiere autorización separada; las pruebas físicas requieren RES-003.

## 14. Referencias

- `README.md`
- `AGENTS.md`
- `docs/07-roadmap/plan-maestro.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/06-decisiones/decisiones-tecnicas-pendientes.md`
- `docs/02-arquitectura/arquitectura-general.md`
- `docs/02-arquitectura/arquitectura-hardware.md`
- `docs/02-arquitectura/arquitectura-firmware.md`
- `docs/02-arquitectura/arquitectura-software.md`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/03-seguridad-industrial/analisis-riesgos.md`
- `docs/03-seguridad-industrial/requisitos-seguridad.md`
- `docs/05-validacion/matriz-cumplimiento-B21.md`
- Dunkermotoren GR 63x55: <https://www.dunkermotoren.com/en/products/brush-commutated-dc-motors/>
- maxon RE 40 148867: <https://www.maxongroup.com/maxon/view/product/148867>
- maxon ESCON 50/5: <https://www.maxongroup.com/maxon/view/product/control/4-Q-Servokontroller/409510>
- ST VNH5019A-E: <https://www.st.com/en/motor-drivers/vnh5019a-e.html>
- TI INA240: <https://www.ti.com/product/INA240>
- TI ADS8688: <https://www.ti.com/product/ADS8688>
- Autonics E40S8: <https://www.autonics.com/>
- Mean Well SDR-480: <https://www.meanwell.com/>
- Pilz PNOZ s4: <https://www.pilz.com/>
- Siemens S7-1200 G2 CPU 1214C: <https://support.industry.siemens.com/cs/products?mlfb=6ES7214-1AH50-0XB0>
- Siemens CM 1241: <https://support.industry.siemens.com/cs/products?mlfb=6ES7241-1CH32-0XB0>
- Siemens SM 1231 AI4: <https://support.industry.siemens.com/cs/products?mlfb=6ES7231-4HD32-0XB0>
- Siemens TIA Portal Basic V20: <https://support.industry.siemens.com/cs/products?mlfb=6ES7822-0AA24-0YA5>
- Espressif ESP32-S3: <https://www.espressif.com/en/products/socs/esp32-s3>
- WIZnet W5500: <https://www.wiznet.io/product-item/w5500/>
- Analog Devices ADM2483: <https://www.analog.com/en/products/adm2483.html>
- Analog Devices MAX31865: <https://www.analog.com/en/products/max31865.html>
- open62541: <https://www.open62541.org/>

## 15. Historial

- **0.1 — 2026-12-06 — B22:** propuesta de plataformas ESP32-S3 y S7-1200 G2; arquitecturas A/B/C; selección de motor, puente, fuente, encoder, sensores, almacenamiento y protecciones; cálculos de SOA, bus, frenado y M/T; BOM A/B/C; resolución documental de P-B35-01 a P-B35-23; tratamiento de RF-019, RF-020, RNF-005 y SR-011; riesgos y trazabilidad. **No aprobada; sin compras, energización, pruebas físicas ni inicio de B23.**
- **0.2 — 2026-12-06 — B22 multifamilia (superada por 0.3):** propuesta de laboratorio completo con máquinas, etapas, dinamómetro, instrumentación y base mecánica; no aprobada. Se conserva como antecedente en el historial; su BOM de laboratorio completo queda sustituida por la BOM de validación de 0.3.
- **0.3 — 2026-12-06 — Reformulación B22:** catálogo de equipos operables para las siete familias y dieciséis variantes; requisitos de compatibilidad; separación de componentes propios, comunes y específicos; estrategia modular M0–M5 con HIL, bancos compartidos e instalaciones externas; BOM de adquisiciones justificadas (bienes base, condicionales y servicios externos). **No aprobada; sin compras, energización, pruebas físicas ni inicio de B23.**

## 16. Reformulación B22 v0.3 — catálogo operativo y validación modular

### 16.1. Propósito y cambio de enfoque

B22 no debe construir un laboratorio de máquinas eléctricas. ControlCore desarrolla **tecnología propia de control industrial**: núcleo de control, etapas de potencia, sensado, protecciones, configuración, diagnóstico y comunicaciones. Las máquinas, dinamómetros, instrumentación y parte de las plataformas industriales son **equipos externos** que ControlCore debe poder operar, no productos a desarrollar.

Esta reformulación entrega: (1) catálogo de equipos operables; (2) requisitos de compatibilidad; (3) componentes propios, comunes y específicos; (4) estrategia modular de validación con HIL, bancos compartidos e instalaciones externas; y (5) BOM de las adquisiciones estrictamente justificadas. Conserva la base válida de §3–§15, el desarrollo virtual y las evidencias B6–B21. **No se compra, no se energiza y no se inicia B23.**

### 16.2. Catálogo de equipos que ControlCore puede operar

El catálogo define compatibilidad funcional, no propiedad ni adquisición. ControlCore aporta el controlador, el núcleo C++, las etapas de potencia, el sensado, las protecciones y los protocolos; el equipo externo aporta la máquina, su carga y, cuando corresponda, el accionamiento industrial.

| Familia / variantes | Envolvente eléctrica soportada | Sensores | Etapa requerida | Interfaces | Observaciones |
|---|---|---|---|---|---|
| DC escobillas: PM, excitada, shunt, serie | 12–48 V, 0–30 A, 1–4 cuadrantes | Encoder/tacómetro, I, V, T | Puente H | PWM, ADC, encoder, GPIO | Campo separado/shunt/serie en variantes excitadas |
| BLDC trapezoidal | 12–48 V, 0–20 A, 3 fases | Hall + encoder, I, V, T | Inversor trifásico LV | PWM 20 kHz, captura, SPI | Seis pasos o FOC |
| PMSM SPM/IPM | 12–48 V propio; 230/400 V con accionamiento externo | Encoder/resolver, I, V, T | Inversor trifásico LV/HV | PWM, encoder, SPI | FOC, MTPA, debilitamiento de campo |
| Inducción jaula/bobinado | 230/400 V, 0,1–7,5 kW, 3 fases | Encoder opcional, I, V, T | Inversor trifásico HV o drive industrial externo | PWM, Modbus/OPC UA si el drive es externo | V/f, FOC; rotor bobinado con resistencias |
| Síncrona saliente/cilíndrica | 230/400 V, campo 0–150 V | Encoder/resolver, I, V, T, campo | Inversor trifásico HV + fuente de campo | PWM, encoder, SPI | FOC; campo por anillos |
| Paso a paso híbrido 2f/3f, PM, VR | 12–48 V, 0–10 A, 2/3 fases | Encoder de seguimiento opcional, I, V | Puente dual H o trifásico | PWM, SPI, GPIO | Microstepping, conmutación por ángulo |
| SRM 3 fases 6/4 | 12–48 V o 230 V, 0–15 A | Encoder, I, V, T | Puente asimétrico 3 fases | PWM, captura, SPI | Corriente por histéresis, mapa analítico/tabulado |

Las dieciséis variantes del catálogo B7 se cubren con estas siete envolventes. La variante tabulada del SRM comparte máquina y etapa con la analítica; las variantes DC excitada/shunt/serie comparten una máquina con campos accesibles; el híbrido de 2 y 3 fases comparte banco, pero no máquina ni puente.

### 16.3. Requisitos técnicos de compatibilidad

- **Eléctricos:** tensión y corriente dentro de la envolvente; aislamiento y categoría de sobretensión; precharge y chopper en HV; límite de corriente y fusibles; compatibilidad de campo (DC excitada/síncrona); cuatro cuadrantes o frenado según el equipo.
- **Sensado:** encoder incremental, absoluto o resolver según la máquina; corriente de fase y bus; tensión; temperatura de bobinado y disipador; par cuando el módulo lo requiera. Resolución y ancho de banda se declaran por familia.
- **Interfaces:** PWM, ADC, SPI, UART, Ethernet, RS-485, Modbus RTU/TCP, PROFINET (PLC), OPC UA (PLC/edge). El control no depende de OPC UA; la parada de emergencia y la habilitación son por hardware.
- **Mecánicos:** eje, brida, acoplamiento, alineación, carga axial/radial, guardas y velocidad crítica. Los adaptadores son específicos por máquina.
- **Seguridad:** cadena de parada por hardware, contactor, enclavamientos, monitor de aislamiento en HV y guardas. No se declara PL/SIL.
- **Ambientales:** temperatura, humedad, EMC y grado de protección; la verificación ambiental es externa (M4).

### 16.4. Componentes propios, comunes y específicos

| Categoría | Elementos | Decisión |
|---|---|---|
| Propios de ControlCore | Núcleo C++, controlador ESP32-S3, etapas de potencia (H, trifásica LV/HV, asimétrica SRM), acondicionamiento de sensores, supervisor de protecciones, configuración/diagnóstico, protocolos, adaptador HIL | Desarrollar y validar; son el producto |
| Externos comunes | Fuente 24/48 V, carga/dinamómetro, instrumentación, PLC/HMI, relé de seguridad/contactores, gabinete, transformador, cableado | Comprar solo lo mínimo; preferir banco compartido o instalación externa |
| Externos específicos | Máquinas DC/BLDC/PMSM/inducción/síncrona/paso a paso/SRM, encoders/resolvers, fuente de campo, drives industriales | No adquirir todas las variantes; usar banco compartido, HIL o instalación externa |
| Específicos propios | Adaptadores de montaje y cableado de potencia, firmware por familia, mapas de sensores, accesorios de puesta en marcha | Desarrollar con el módulo correspondiente |

La regla es: **ControlCore desarrolla lo que es tecnología propia; compra o comparte lo que es equipo de máquina o instrumentación**. Un equipo externo no se convierte en requisito de inventario: si no está disponible, el módulo se valida en banco externo o se adquiere después con aprobación específica, sin reducir el alcance.

### 16.5. Estrategia modular de validación

| Módulo | Objeto | Método | Equipos externos | Adquisición justificada |
|---|---|---|---|---|
| M0 — HIL | Núcleo, protecciones, estados, configuración, protocolos, fallas, las 16 variantes | Controlador real + planta virtual B6–B12 mediante adaptador HIL | Ninguno | Adaptador HIL, controlador, seguridad mínima |
| M1 — Potencia LV | Etapas propias DC, trifásica LV, paso a paso y SRM; sensado | Banco LV con máquinas representativas | DC PM, BLDC/PMSM, paso a paso, SRM (compartido/externo) | Etapas propias; mínimo de máquinas |
| M2 — Potencia HV | Etapa propia HV, campo, sensado aislado | Banco externo o instalación de socio con inducción/síncrona | Inducción jaula/bobinado, síncrona, IPM 400 V, transformador | Prototipo HV, campo y adaptador; no máquinas |
| M3 — Comunicaciones | Modbus, PROFINET, OPC UA, PLC/SCADA, seguridad OPC UA | Laboratorio de socio o PLC mínimo | PLC/HMI/SCADA, switch | PLC/switch solo si no hay banco compartido |
| M4 — Ambiental/EMC/seguridad | EMC, térmica, aislamiento, evaluación de riesgos | Laboratorio acreditado | Cámara EMC, instrumentación | Servicio externo; no bienes |
| M5 — Piloto | Integración en equipo del cliente | Instalación externa | Máquina y proceso del cliente | Ninguno por defecto |

**Cobertura por variante:**

| Variante | M0 HIL | Validación física |
|---|---|---|
| dc/pmdc | Sí | M1, máquina DC PM propia/compartida |
| dc/separately_excited, dc/shunt, dc/series | Sí | Banco LV compartido con máquina DC compound; no se compra por defecto |
| bldc/trapezoidal | Sí | M1, servo BLDC/PMSM |
| pmsm/spm | Sí | M1, servo BLDC/PMSM |
| pmsm/ipm | Sí | M2 con IPM 400 V o banco LV compartido con IPM 48 V |
| induction/squirrel_cage | Sí | M2, máquina externa |
| induction/wound_rotor | Sí | M2, máquina externa con rotor bobinado |
| synchronous/salient, cylindrical | Sí | M2, máquina externa |
| stepper/hybrid | Sí | M1 para 2 fases; 3 fases en banco compartido |
| stepper/permanent_magnet | Sí | Banco compartido (máquina PM) |
| stepper/variable_reluctance | Sí | Banco compartido (máquina VR) |
| srm/analytic_map, tabulated_map | Sí | M1 si se adquiere la SRM condicional; si no, banco externo |

**Cobertura:** M0 cubre las 16 variantes en control, protecciones y protocolos. M1 cubre DC PM, BLDC, PMSM SPM, paso a paso de 2 fases y SRM con etapa propia. M2 cubre inducción, síncrona, rotor bobinado e IPM de 400 V con etapa propia y máquinas externas. Las variantes DC excitada/shunt/serie, paso a paso PM/VR y híbrido de 3 fases se validan en banco compartido. M3 cubre interoperabilidad. M4 y M5 no se sustituyen por simulación.

La validación física no exige comprar todas las variantes: exige demostrar que el controlador y las etapas propias operan cada envolvente. Las máquinas que no se adquieren se validan en banco compartido, instalación de socio o cliente, con el mismo controlador y los mismos requisitos de compatibilidad.

### 16.6. BOM de validación — solo adquisiciones justificadas

La BOM está en `docs/04-modulos/bom-B22/bom-B22-validacion.csv` y el resumen en `bom-B22-validacion-resumen.csv`. Distingue:

- **Base:** componentes propios y mínimos externos cuya adquisición es necesaria para M0–M2.
- **Condicional:** equipos que se adquieren solo si no existe banco compartido o instalación externa (PLC, SRM pequeña, transformador). No se presuponen.
- **Servicio externo:** EMC, térmica, seguridad y evaluaciones acreditadas; no son bienes.

| Módulo | Bienes base USD | Bienes condicionales USD | Servicio externo USD |
|---|---:|---:|---:|
| M0 — HIL | 960 | 0 | 0 |
| M1 — Potencia LV | 3.580 | 1.200 | 0 |
| M2 — Potencia HV | 3.900 | 800 | 0 |
| M3 — Comunicaciones | 300 | 2.200 | 0 |
| M4 — Ambiental/EMC | 0 | 0 | 10.000 |
| **Total** | **8.740** | **4.200** | **10.000** |

Los bienes base con logística (12 %) e IVA (19 %) estiman **11.649 USD** (≈46,6 M COP); si se activan todos los condicionales, **17.246 USD** (≈69,0 M COP) en bienes. Los servicios externos se cotizan aparte. Son estimaciones de planificación ±30 %, no cotizaciones; no imponen un límite presupuestario. La compra puede aprobarse por módulo y los condicionales solo si el banco compartido no está disponible.

**No se adquieren por defecto:** dinamómetro, transductor de par, analizador de potencia, osciloscopio, cámara térmica, juego completo de máquinas de inducción/síncrona, PLC/HMI ni laboratorio de EMC. Se usan bancos compartidos, instrumentación existente o instalaciones externas; si no existen, se incorporan como condicionales con aprobación específica.

### 16.7. Justificación de compartición y no adquisición

- **HIL:** valida el núcleo, las protecciones, los protocolos y las 16 variantes sin comprar máquinas; es la primera barrera y reduce el coste de la validación física.
- **Bancos compartidos:** universidades, laboratorios de socios y clientes aportan máquinas de inducción/síncrona, dinamómetros, instrumentación y EMC. ControlCore aporta su controlador y sus etapas; el socio aporta la máquina y la carga.
- **Equipos externos específicos:** las máquinas no son tecnología de ControlCore; comprar todas las variantes duplicaría inversión y no aportaría al producto. Se adquiere solo el mínimo representativo para M1.
- **Condicionales:** si no hay banco compartido, el módulo puede adquirir el equipo faltante con aprobación separada; esto no reduce el alcance ni condiciona la capacidad al inventario actual.
- **Propio:** las etapas de potencia, el controlador, el adaptador HIL y el firmware son el producto; su desarrollo y validación sí se justifican.

### 16.8. Decisiones pendientes y solicitud de aprobación

Se solicita al propietario aprobar:

1. La reformulación de B22 como catálogo operativo y validación modular, no como laboratorio de máquinas.
2. El catálogo de equipos operables de §16.2 y los requisitos de compatibilidad de §16.3.
3. La separación propios/comunes/específicos de §16.4 y la estrategia modular M0–M5 de §16.5.
4. La BOM de validación de §16.6, con bienes base, condicionales y servicios externos.
5. Las plataformas ESP32-S3 y S7-1200 G2 y las arquitecturas A/B/C ya propuestas, con C recomendada y A como mínimo de laboratorio.

Decisiones abiertas: socios para M2/M3/M4, arquitectura del adaptador HIL (MCU propio o DAQ comercial), PLC mínimo vs laboratorio externo, SRM pequeña vs banco externo, IPM de 48 V vs 400 V, y referencias/cotizaciones. La evaluación PL/SIL, la instalación HV, la EMC y la compatibilidad mecánica pertenecen a B23/B27/B29.

La aprobación habilita únicamente B23; **no autoriza compra, energización ni pruebas físicas**. B23 requiere autorización separada y las pruebas físicas RES-003.

### 16.9. Límites

- No se compraron componentes, no se energizó equipo y no se inició B23.
- El catálogo declara compatibilidad funcional, no validación física ni certificación.
- Precios, referencias y disponibilidad son estimaciones; requieren cotización.
- Las máquinas de inducción/síncrona y el IPM de 400 V se validan preferentemente en instalaciones externas; no se presupone su compra.
- Los modelos virtuales no se presentan como validación física; B24 reidentifica parámetros.
- No se declara PL/SIL, conformidad normativa, aptitud industrial ni aceptación de riesgos.
