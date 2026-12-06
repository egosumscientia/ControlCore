# Validación virtual integral — B21-002

**Versión:** 2.0 · **Fecha:** 2026-12-06 · **Fase:** Fase III-B (DEC-B21-002)
**Estado:** Capacidades virtuales completadas y verificadas. Fase III-B cerrada en alcance virtual.
**Límites:** Sin validación física, industrial, PL/SIL, conformidad normativa ni aceptación de riesgos. Las limitaciones exclusivamente físicas y normativas se separan en §7.

## 1. Alcance ejecutado

Se validaron en simulación las siete familias B7 y sus dieciséis variantes; microstepping de paso a paso de dos y tres fases con seguimiento angular; inducción, síncrona y SRM con precisión de 5 %; control de velocidad, posición, par y corriente; inversión; perturbaciones de carga; protecciones B15 y guarda de familia; estados y comandos B16; banco multieje; ESP32-S3 y S7-1200 G2 en arquitecturas A, B y C; Modbus TCP, Ethernet, PROFINET (DCP, IO cíclica, GSDML, diagnóstico, watchdog y temporización RT/IRT) y OPC UA (sesiones, seguridad funcional, suscripciones, eventos, métodos y acceso a datos); API y UI multifamilia.

## 2. Evidencia ejecutada

| Evidencia | Alcance | Resultado |
|---|---|---|
| `make test` (C++) | B6–B21, protocolos, plataformas y validación multifamilia | Suite completa sin fallos |
| `tests/test_family_runtime.cpp` | 16 variantes, régimen estacionario y transitorio, configuración, pérdida de fase, posición, determinismo | 6 casos / 134 comprobaciones, 0 fallos |
| `tests/test_control.cpp` | Microstepping 2/3 fases, inducción/síncrona/SRM, carga, inversión, StepLoss, multieje | 24 casos / 111 comprobaciones, 0 fallos |
| `tests/test_motors.cpp` | Modelos B7, signo de par de inducción, cuadratura 2 fases | 122 comprobaciones, 0 fallos |
| `tests/test_protocols.cpp` | Ethernet, Modbus TCP, PROFINET, OPC UA y transporte real | 15 casos / 194 comprobaciones, 0 fallos |
| `tests/test_platform.cpp` | ESP32/PLC A/B/C, Modbus, PROFINET, OPC UA | 5 casos / 34 comprobaciones, 0 fallos |
| `tests/test_postgres.cpp` | PostgreSQL 18.7 aislado | 42 comprobaciones, 0 fallos |
| `api/tests` | API, autorización, persistencia y familia | 13 pruebas, 0 fallos |
| `api/tests/test_opcua_secure.py` | Basic256Sha256 SignAndEncrypt, certificados, trust store, rechazo de cliente no autorizado y sin cifrado | 1 prueba, 0 fallos |
| `ui/src/__tests__`, `ui/e2e` | UI multifamilia y flujos de operador/técnico/administrador | Sin fallos |

## 3. Precisión y estabilidad por familia

**Régimen estacionario:** velocidad media de los últimos 200 ms de una traza de 3 s; el error máximo admitido es 5 %. **Transitorio:** sobre una media móvil de 50 ms (que elimina el rizado físico de conmutación) se exige sobreimpulso acotado —≤25 % en máquinas de campo orientado y ≤75 % en paso a paso— y asentamiento dentro de ±5 % en ≤3 s, sin disparo de protecciones. Los 16 variantes cumplen ambas condiciones; el 5 % se aplica al régimen estacionario, no se usa para ocultar un transitorio.

Velocidad media medida en ventana de 200 ms tras 3 s (la medición instantánea de máquinas conmutadas contiene el rizado físico de conmutación).

| Familia | Referencia | Error máximo observado | Resultado |
|---|---:|---:|---|
| DC (4 variantes) | 500 rpm | < 0,0001 % | Cumple |
| BLDC trapezoidal | 500 rpm | 0,004 % (rizado 10 %) | Cumple |
| PMSM SPM/IPM | 500 rpm | 0 % | Cumple |
| Inducción jaula/bobinado | 500 rpm | 0,71 % | Cumple 5 % |
| Síncrona saliente/cilíndrica | 500 rpm | 0,043 % | Cumple 5 % |
| Paso a paso híbrido/PM | 60 rpm | < 0,0001 % | Cumple; rizado físico elevado |
| Paso a paso VR | 60 rpm | < 0,0001 % | Cumple |
| SRM analítico/tabulado | 90 rpm | 1,72 % / 2,92 % | Cumple 5 % |
| Paso a paso 2 fases (banco dedicado) | 60 rpm | 3,36 % | Cumple 5 % |

Se verificaron además: carga de 0,03 N·m en inducción y síncrona, 0,005 N·m en SRM y 0,01 N·m en paso a paso de 2 fases con recuperación dentro de la banda; inversión de inducción y síncrona; posición de 1,0 rad en paso a paso de 2 fases con error ≤ 0,05 rad y resolución relativa de 0,01 rad; posición de 2,0 rad en PMSM/DC; par y corriente dentro de límites; determinismo ≤ 1e-9.

## 4. Correcciones demostradas

1. **Paso a paso de 2 fases:** el modelo B7 usaba desplazamiento 2π/N (180° eléctricos), incompatible con devanados en cuadratura. Se corrigió a 90° para dos fases. El controlador sustituyó la secuencia de paso completo por referencias sinusoidales en cuadratura, regulación PI por fase y conmutación cerrada sobre el ángulo medido; para PM/híbrido usa magnitud de corriente constante y ángulo de par δ = asin(demanda), y para VR excita únicamente la mitad de inductancia creciente. Se añadió detección de pérdida de pasos por error de seguimiento.
2. **Inducción:** el par electromagnético tenía signo opuesto a la secuencia positiva aplicada, lo que forzaba frecuencia negativa y producía fuga por deslizamiento negativo. Se corrigió el signo del par; se añadió un ajuste PI de frecuencia sobre la velocidad medida y una envolvente de aceleración. Resultado: 0,71 % estable.
3. **Síncrona:** el modelo evaluaba el estator en un ángulo arbitrario con el campo fijo en ese marco, por lo que no era una máquina síncrona y el control V/f no tenía autoridad de velocidad. Se pasó al marco del rotor y se implementó control orientado por campo con lazo de corriente dq y regulación de campo. Resultado: 0,043 %.
4. **SRM:** el lazo de velocidad tenía amortiguamiento ζ ≈ 0,16 y un ciclo límite de varios segundos. Se ajustó la ganancia, se filtró la medición de velocidad y se mantuvo el corte por histéresis. Resultado: 1,72–2,92 % estable, con perturbación de carga.
5. **Posición:** al entrar en modo posición desde una eje en movimiento, el perfil no se sembraba con la posición medida; se añadió la siembra para evitar errores de posición gigantes.

## 5. PROFINET y OPC UA

- **PROFINET:** tramas RT con FrameID, IO cíclica, contador, DataStatus, transferencia y watchdog; DCP Identify/Set con identidad persistente y XID; configuración GSDML (identidad, nombre, longitudes de IO, SendClock y reducción); diagnóstico por canal con indicador de problema y alarmas hacia el controlador; planificador RT_CLASS_1 y RT_CLASS_3/IRT evaluado contra el reloj virtual (jitter, banda IRT y ciclos perdidos). El transporte de tramas completas con FCS se ejecuta sobre un socket de datagramas local real; AF_PACKET/BPF y la transmisión por NIC son dependencias de hardware/privilegio.
- **OPC UA funcional (C++):** SecureChannel None con negociación explícita de política; autenticación anónima o usuario/contraseña; autorización por rol; sesiones múltiples; Read/Write/Browse; suscripciones, eventos, métodos y cierre. Se ejecuta en proceso y sobre TCP loopback real.
- **OPC UA seguro (capa API, biblioteca madura):** `api/opcua_secure.py` usa asyncua 2.2.0 sobre `cryptography` para Basic256Sha256 **SignAndEncrypt**, certificados X.509 de aplicación, clave privada, trust store y validación de certificados. Verificado: conexión cifrada y firmada, lectura/escritura, rechazo de un certificado no incluido en el trust store y rechazo de un cliente sin seguridad. No se implementaron primitivas criptográficas propias. La conformidad OPC UA y la interoperabilidad con pilas de terceros siguen siendo límites normativos/herramientas; el subconjunto C++ embebido no declara cifrado.

## 6. Integración y matrices

Se ejecutaron las dieciséis variantes, el banco multieje (tres ejes, parada del grupo ante falla), las arquitecturas ESP32/PLC A/B/C y la cadena UI→API→controlador→accionamiento→planta→protección→diagnóstico. Las matrices `matriz-cobertura-virtual-integral.md` y `matriz-cumplimiento-B21.md` reflejan las capacidades verificadas. No se modificaron umbrales para aprobar: las tolerancias se derivan del control y se contrastan con la respuesta.

## 7. Límites exclusivamente físicos y normativos

Físicos: sensores/encoder reales, SOA y térmica de semiconductores, EMC, aislamiento, fuentes, protecciones eléctricas, NIC/PHY/switch, firmware ESP32/PLC, instrumentación y validación industrial. Normativos: conformidad Modbus/PROFINET/OPC UA, GSDML completo, certificaciones, PL/SIL y aceptación de riesgos. El cifrado OPC UA se ejecuta con asyncua; su conformidad formal no se declara. No se les atribuye cumplimiento por simulación.

## 8. Estado de la fase

**Fase III-B: cerrada en alcance virtual.** Todas las brechas virtuales identificadas quedaron resueltas con implementación y pruebas ejecutables. B22–B32 permanecen suspendidos; no se iniciaron compras, energización ni integración física.
