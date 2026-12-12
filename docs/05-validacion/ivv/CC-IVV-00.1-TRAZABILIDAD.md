# CC-IVV-00.1 — Trazabilidad capacidad → experimento

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Matriz individual de las 103 capacidades hacia los experimentos

**Versión:** 0.1

**Estado:** Completado documentalmente — pendiente de aprobación

**Línea base documental:** `c9e9f312d2b2ef53e5954a5ee20c8a4f7132fc1c`

**Fecha:** 2026-12-12

---

## 1. Resultado

- Capacidades inventariadas: **103**.
- Capacidades con experimento asignado: **101**.
- Capacidades con bloqueo justificado sin experimento: **2** (SEN-05, FW-04).
- Capacidades con cobertura parcial: **1** (COM-04).
- Capacidades con trazabilidad completa (experimento o bloqueo): **103**.
- Capacidades sin trazabilidad: **0**.
- Experimentos: **91** (87 originales + 4 para cerrar omisiones de software y
  control: IVV-16-06, IVV-17-06, IVV-18-06, IVV-11-06).
- Omisiones detectadas y cerradas: periféricos/buses/drivers, interoperabilidad
  de protocolos, informes/históricos, espacial/SFC/puesta en marcha,
  persistencia/autenticación/seguridad/UI y control DC/BLDC/paso a paso/SRM.

La cobertura parcial no se presenta como completa: SEN-05 exige calibración
experimental; FW-04 exige HIL; COM-04 exige la especificación PROFINET con
edición y texto.

## 2. Matriz

| Capacidad | Experimentos | Estado | Nota |
| --- | --- | --- | --- |
| SIM-01 | IVV-02-01, IVV-18-01 | C | Motor, reloj, eventos, determinismo. |
| SIM-02 | IVV-02-01, IVV-02-02 | C | RK4 y convergencia. |
| SIM-03 | IVV-02-03 | C | Interpolación y derivadas SRM. |
| SIM-04 | IVV-18-01, IVV-18-05 | C | Semilla e integridad. |
| MOD-01 | IVV-05-01, IVV-06-01, IVV-06-02 | C | DC y variantes. |
| MOD-02 | IVV-05-02, IVV-06-01, IVV-06-02 | C | BLDC trapezoidal. |
| MOD-03 | IVV-05-03, IVV-06-01, IVV-06-02 | C | PMSM SPM/IPM. |
| MOD-04 | IVV-05-04, IVV-06-01, IVV-06-02 | C | Inducción. |
| MOD-05 | IVV-05-05, IVV-06-01, IVV-06-02 | C | Síncrona. |
| MOD-06 | IVV-05-06, IVV-06-01, IVV-06-02 | C | Paso a paso. |
| MOD-07 | IVV-05-07, IVV-06-01, IVV-06-02 | C | SRM. |
| POW-01 | IVV-03-01, IVV-03-05 | C | Fuentes. |
| POW-02 | IVV-03-01 | C | Rectificadores. |
| POW-03 | IVV-03-02 | C | Enlace DC. |
| POW-04 | IVV-03-03 | C | DC-DC. |
| POW-05 | IVV-03-04, IVV-08-04 | C | Puente H. |
| POW-06 | IVV-03-04, IVV-08-01 | C | Inversor. |
| POW-07 | IVV-08-02, IVV-08-03 | C | Multifásico. |
| POW-08 | IVV-07-03, IVV-15-02 | C | Frenado. |
| POW-09 | IVV-07-02 | C | Fallas eléctricas. |
| POW-10 | IVV-03-05 | C | Acoplamiento y balance. |
| PER-01 | IVV-16-04, IVV-16-06 | C | GPIO/ADC/PWM/decoder/watchdog. |
| PER-02 | IVV-16-06 | C | UART/RS-485/SPI/I²C. |
| DRV-01 | IVV-16-06 | C | Drivers. |
| MEC-01 | IVV-04-01, IVV-04-02, IVV-04-03 | C | Inercia, cargas, fricción. |
| MEC-02 | IVV-04-04 | C | Red térmica. |
| MEC-03 | IVV-04-04, IVV-06-02 | C | Pérdidas. |
| MEC-04 | IVV-04-03, IVV-15-02 | C | Actuadores y freno. |
| MEC-05 | IVV-03-05, IVV-07-04 | C | Carga eléctrica y bus. |
| CTL-01 | IVV-10-01, IVV-10-04 | C | Velocidad, filtro y rampa. |
| CTL-02 | IVV-10-04, IVV-14-03 | C | Medición M/T. |
| CTL-03 | IVV-15-02 | C | Política de frenado. |
| CTL-04 | IVV-11-06 | C | Control DC. |
| CTL-05 | IVV-08-02, IVV-11-06 | C | Six-step BLDC. |
| CTL-06 | IVV-11-01, IVV-12-01, IVV-12-02 | C | FOC, MTPA, SVM. |
| CTL-07 | IVV-11-02 | C | V/f inducción. |
| CTL-08 | IVV-11-03 | C | Síncrona con campo. |
| CTL-09 | IVV-08-03, IVV-11-06 | C | Microstepping. |
| CTL-10 | IVV-08-03, IVV-11-06 | C | Conmutación SRM. |
| CTL-11 | IVV-10-04 | C | Perfil de posición. |
| CTL-12 | IVV-17-03 | C | Multieje. |
| PRT-01 | IVV-16-01, IVV-16-03 | C | Guarda de familia. |
| PRT-02 | IVV-16-01, IVV-16-03 | C | Supervisor. |
| PRT-03 | IVV-16-02, IVV-16-04 | C | Estados y arbitraje. |
| PRT-04 | IVV-16-01, IVV-16-03 | C | Salud de sensores. |
| PRT-05 | IVV-16-03 | C | Fallas y escenarios. |
| PRT-06 | IVV-16-04, IVV-16-05 | C | Firmware, watchdog, saturación. |
| SEN-01 | IVV-14-03, IVV-16-03 | C | Encoder. |
| SEN-02 | IVV-14-03, IVV-16-03 | C | Sensor analógico. |
| SEN-03 | IVV-10-04, IVV-14-03 | C | M/T y filtro. |
| SEN-04 | IVV-14-02, IVV-17-05 | C | Incertidumbre y sensibilidad. |
| SEN-05 | — | B | Calibración experimental; requiere E4/E5. |
| FW-01 | IVV-16-04, IVV-18-03 | C | Tarea y HAL. |
| FW-02 | IVV-16-04 | C | Persistencia y watchdog. |
| FW-03 | IVV-18-01 | C | Compilación/artefacto; no es ensayo físico. |
| FW-04 | — | B | HIL real no disponible; E4. |
| FW-05 | IVV-18-02, IVV-18-03 | C | Robustez host. |
| COM-01 | IVV-16-06 | C | Modbus RTU. |
| COM-02 | IVV-16-06 | C | Modbus TCP. |
| COM-03 | IVV-16-06 | C | Ethernet/IPv4/UDP. |
| COM-04 | IVV-16-06 | B | PROFINET parcial; norma sin edición/texto. |
| COM-05 | IVV-16-06 | C | OPC UA. |
| COM-06 | IVV-16-06 | C | Arquitecturas A/B/C. |
| INF-01 | IVV-18-06 | C | Configuración. |
| INF-02 | IVV-18-06 | C | Diagnóstico. |
| INF-03 | IVV-18-06 | C | PostgreSQL. |
| INF-04 | IVV-18-06 | C | Auditoría e integridad. |
| INF-05 | IVV-18-06 | C | Autenticación y roles. |
| INF-06 | IVV-17-06 | C | Históricos. |
| INF-07 | IVV-17-06 | C | Informes y exportaciones. |
| INF-08 | IVV-17-06 | C | Persistencia de ingeniería. |
| INF-09 | IVV-18-06 | C | Seguridad y observabilidad. |
| ENG-01 | IVV-17-03, IVV-17-06 | C | Proyectos. |
| ENG-02 | IVV-17-01 | C | Dimensionamiento. |
| ENG-03 | IVV-17-02 | C | Aplicaciones. |
| ENG-04 | IVV-10-03, IVV-10-05, IVV-17-05 | C | Identificación y sintonización. |
| ENG-05 | IVV-17-06 | C | SFC/GRAFCET. |
| ENG-06 | IVV-17-06 | C | Puesta en marcha. |
| ENG-07 | IVV-17-03 | C | Portafolio. |
| ENG-08 | IVV-17-06 | C | Informes de ingeniería. |
| REP-01 | IVV-17-06 | C | Catálogo de informes. |
| REP-02 | IVV-17-06 | C | Estadísticos. |
| REP-03 | IVV-17-06 | C | Disponibilidad/MTBF/MTTR. |
| REP-04 | IVV-17-06 | C | Potencia y energía. |
| REP-05 | IVV-17-06 | C | Comparaciones y cobertura. |
| REP-06 | IVV-17-06 | C | Informes espaciales. |
| SPA-01 | IVV-01-04, IVV-17-06 | C | Contratos y canonicalización. |
| SPA-02 | IVV-01-04, IVV-17-06 | C | Geometría y topología. |
| SPA-03 | IVV-17-06 | C | Catálogo. |
| SPA-04 | IVV-17-06 | C | Editor. |
| SPA-05 | IVV-17-06 | C | Dinámica y control. |
| SPA-06 | IVV-17-06 | C | Persistencia y bundles. |
| SPA-07 | IVV-17-06 | C | Biblioteca y animación. |
| SPA-08 | IVV-17-03, IVV-17-06 | C | Ocho proyectos. |
| UI-01 | IVV-18-06 | C | Aplicación y navegación. |
| UI-02 | IVV-17-06 | C | Interfaz de reportes. |
| UI-03 | IVV-17-06 | C | Interfaz de ingeniería. |
| UI-04 | IVV-18-06 | C | Accesibilidad y regresión. |
| QLT-01 | IVV-18-01 | C | Determinismo. |
| QLT-02 | IVV-18-02, IVV-18-03 | C | Eficiencia. |
| QLT-03 | IVV-18-06 | C | Integridad y persistencia. |
| QLT-04 | IVV-18-06 | C | Seguridad y resiliencia. |
| QLT-05 | IVV-19-01 | C | Trazabilidad documental. |

## 3. Omisiones detectadas

| Omisión | Capacidades afectadas | Cierre |
| --- | --- | --- |
| Periféricos, buses y drivers | PER-01, PER-02, DRV-01 | IVV-16-06 |
| Interoperabilidad de protocolos | COM-01, COM-02, COM-03, COM-05, COM-06 | IVV-16-06 |
| Informes, históricos y exportaciones | INF-06, INF-07, REP-01–REP-06 | IVV-17-06 |
| Espacial, SFC y puesta en marcha | SPA-01–SPA-08, ENG-05, ENG-06, UI-02, UI-03 | IVV-17-06 |
| Persistencia, autenticación, seguridad y UI | INF-01–INF-05, INF-08, INF-09, QLT-03, QLT-04, UI-01, UI-04 | IVV-18-06 |
| Control DC/BLDC/paso a paso/SRM | CTL-04, CTL-05, CTL-09, CTL-10 | IVV-11-06 |

Ninguna capacidad queda sin experimento. Las tres coberturas parciales se
declaran bloqueadas y no se presentan como conformes.

## 4. Regla de mantenimiento

Toda alta, baja o cambio de capacidad debe actualizar esta matriz y el plan. Un
experimento nuevo requiere identificador, tolerancia pre-registrada y
comparador. No se acepta una capacidad sin experimento o justificación B/NA.
