# CC-IVV-19 — Auditoría y dictamen

| ID | Estado | Nota |
| --- | --- | --- |
| IVV-01-01 | C | Identidad de Park de amplitud invariante y potencia 3/2. |
| IVV-01-02 | C | Envoltura angular y periodicidad 2π. |
| IVV-01-03 | C | Homogeneidad dimensional de las ecuaciones principales. |
| IVV-01-04 | C | Invariancia de distancia y cuantización mm/0.001°. |
| IVV-01-05 | C | Serialización canónica y SHA-256. |
| IVV-02-01 | C | Orden observado de RK4 y convergencia. |
| IVV-02-02 | C | Sistema conmutado; la banda TP-C es la aplicable. |
| IVV-02-03 | C | Coenergía y par del mapa SRM analítico. |
| IVV-02-04 | C | Pérdida de precisión en suma acumulada. |
| IVV-02-05 | C | KKT y optimalidad de un problema cuadrático. |
| IVV-03-01 | C | Rectificador de media onda; media Vpk/pi. |
| IVV-03-02 | C | Descarga RC del enlace DC. |
| IVV-03-03 | C | Buck CCM con D=0.5. |
| IVV-03-04 | C | Puente H con D=0.8; media diferencial. |
| IVV-03-05 | C | Balance de energía del enlace DC. |
| IVV-04-01 | C | J_eq = J_rotor + J_load/ratio². |
| IVV-04-02 | C | Leyes de carga constante, lineal, cuadrática y posicional. |
| IVV-04-03 | C | Fricción regularizada tanh; no se declara stiction exacta. |
| IVV-04-04 | C | Red térmica de dos nodos; equilibrio estacionario. |
| IVV-04-05 | C | Acoplamiento flexible sin excitación externa tras el estado inicial. |
| IVV-05-01 | C | PMDC a 600 rpm con carga 0.1 N·m. |
| IVV-05-02 | C | BLDC trapezoidal a 600 rpm. |
| IVV-05-03 | C | SPM sin carga; iq compensa fricción. |
| IVV-05-04 | C | Inducción jaula a 500 rpm. |
| IVV-05-05 | C | Síncrona cilíndrica a 500 rpm. |
| IVV-05-06 | NC-B | Posición media compatible con 60 rpm; la velocidad reportada se evalúa en 06-01. |
| IVV-05-07 | C | SRM con mapa analítico a 90 rpm. |
| IVV-06-01 | NC-B | Agregado de las 16 variantes; las filas individuales documentan cada caso. |
| IVV-06-02 | C | Eficiencia electromagnética del PMDC sin pérdidas de hierro. |
| IVV-06-03 | C | Sensibilidad de la corriente a Kt. |
| IVV-06-04 | C | Comando 660 rpm; el perfil DC limita a 600 rpm. |
| IVV-07-01 | C | Boost CCM con D=0.5; explícito vs promediado. |
| IVV-07-02 | C | Apertura de interruptor; salida cae a cero. |
| IVV-07-03 | C | Resistencia de frenado dinámico. |
| IVV-07-04 | C | Carga de potencia constante; raíz estable del bus. |
| IVV-08-01 | C | SPWM con m=0.8; fundamental y THD. |
| IVV-08-02 | C | Six-step; fundamental 2Vbus/pi. |
| IVV-08-03 | C | Microstepping; seguimiento de corriente sinusoidal. |
| IVV-08-04 | C | Error de tensión por tiempo muerto. |
| IVV-09-01 | C | PMSM a 600 rpm; tensión requerida frente al límite lineal SVM. |
| IVV-09-02 | C | MTPA y límite vectorial de corriente. |
| IVV-09-03 | C | Debilitamiento de campo requerido a 1400 rpm. |
| IVV-09-04 | C | Envolvente de aplicación; no sustituye B15/B22. |
| IVV-10-01 | C | Márgenes continuos del lazo B14 con bus 24 V. |
| IVV-10-02 | C | Estabilidad discreta a 1 ms. |
| IVV-10-03 | C | Identificación ARX de primer orden. |
| IVV-10-04 | C | Sobreimpulso y asentamiento del lazo cerrado. |
| IVV-10-05 | C | Los algoritmos declarados producen ganancias distinguibles. |
| IVV-11-01 | C | FOC PMSM a 600 rpm. |
| IVV-11-02 | C | V/f de inducción a 500 rpm. |
| IVV-11-03 | C | Síncrona con campo a 500 rpm. |
| IVV-11-04 | C | Desacoplo dq en SPM sin carga. |
| IVV-11-05 | B | Requiere sonda C++ o API específica; se bloquea sin ampliar alcance. |
| IVV-11-06 | NC-B | Control de las familias no vectoriales; el paso a paso híbrido falla la velocidad reportada. |
| IVV-12-01 | C | MTPA analítico frente a optimización numérica. |
| IVV-12-02 | C | Óptimo con corriente y tensión restringidas. |
| IVV-12-03 | C | Frontera de debilitamiento a 1400 rpm. |
| IVV-13-01 | C | Anti-windup reduce el error residual tras saturación. |
| IVV-13-02 | C | PMSM a 600 rpm sin falla ni saturación. |
| IVV-13-03 | C | Protecciones, límites y reset ejecutados. |
| IVV-13-04 | C | Saturación operativa mantiene la etapa habilitada. |
| IVV-14-01 | C | Robustez de márgenes ante R, L y J. |
| IVV-14-02 | C | Cobertura del 5% inferior de márgenes. |
| IVV-14-03 | C | Retardo de 1 ms y cuantización discreta. |
| IVV-14-04 | C | No linealidad de saturación y fricción. |
| IVV-15-01 | C | Arranque, parada e inversión. |
| IVV-15-02 | C | Energía disponible en el enlace para frenado. |
| IVV-15-03 | C | Signos de potencia en cuatro cuadrantes. |
| IVV-15-04 | C | La energía excede la absorción del bus; se declara absorbedor/chopper requerido. |
| IVV-16-01 | C | Umbrales, temporizadores e histéresis |
| IVV-16-02 | C | Máquina de estados y arbitraje |
| IVV-16-03 | C | 50 fallas / 35 escenarios |
| IVV-16-04 | C | Watchdog, reset y estado seguro |
| IVV-16-05 | C | F01 y F03 ejecutados; F02 verificado por inspección y prueba citada. |
| IVV-16-06 | C | Periféricos, buses, drivers y protocolos. |
| IVV-17-01 | C | Dimensionamiento de transportador. |
| IVV-17-02 | C | Ocho aplicaciones industriales. |
| IVV-17-03 | C | Relación maestro-esclavo y offset. |
| IVV-17-04 | C | Selección con margen positivo. |
| IVV-17-05 | C | Propagación RSS de incertidumbres independientes. |
| IVV-17-06 | C | Informes, históricos, espacial, SFC y puesta en marcha. |
| IVV-18-01 | C | Dos ejecuciones idénticas producen el mismo JSON. |
| IVV-18-02 | C | p95 de avance de 1 ms y snapshot. |
| IVV-18-03 | C | Memoria residente máxima del proceso de prueba. |
| IVV-18-04 | C | Precisión de una suma acumulada. |
| IVV-18-05 | C | Integridad de todos los artefactos de las oleadas. |
| IVV-18-06 | C | Persistencia, autenticación, seguridad y UI. |

Experimentos planificados: 91; ejecutados 01–18: 87; registros de auditoría 19: 4; faltantes: 0.

Conteo: {'C': 83, 'NC-B': 3, 'B': 1}. NC-B: ['IVV-05-06', 'IVV-06-01', 'IVV-11-06']. Bloqueados: ['IVV-11-05'].
