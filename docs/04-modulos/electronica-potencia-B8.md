# Alimentación y electrónica de potencia — B8

**Versión:** 1.0 · **Estado:** Implementado y probado en simulación — 2026-12-06 · **Fase:** B8
**Límites:** Modelos virtuales; sin controladores B14, protecciones B15, diagnóstico B18, hardware ni validación física.

## 1. Alcance

Biblioteca C++20 header-only en `include/controlcore/power/` que representa fuentes, rectificadores, enlaces DC, convertidores DC-DC, puentes H, inversores trifásicos y multifásicos, frenado, semiconductores y fallas eléctricas. Se acopla a los modelos B7 mediante un modelo compuesto que implementa `controlcore::sim::PhysicalModel`; B6 no se modificó.

## 2. Estructura

| Ruta | Responsabilidad |
|---|---|
| `common/` | Parámetros, validación, semiconductores, modulación, piernas, elementos serie, esquemas. |
| `sources/` | Fuente DC y fuentes AC monofásica/trifásica con impedancia, límites y perturbaciones. |
| `rectifiers/` | Media onda, onda completa y seis pulsos; promediado y explícito; controlado promediado. |
| `dc_link/` | Banco de condensadores, ESR, sangrado, energía almacenada y umbrales. |
| `converters/` | Buck, boost, buck-boost y bidireccional; promediado y conmutación explícita. |
| `h_bridges/` | Puente H y medio puente; unipolar/bipolar, PWM, tiempo muerto y rueda libre. |
| `inverters/` | Inversor trifásico de dos niveles y puente multifásico; SPWM/SVPWM. |
| `braking/` | Rueda libre, resistencia dinámica, chopper y regeneración. |
| `faults/` | Interruptor abierto/cortocircuitado, diodo abierto, pérdida de fase, cortocircuito de rama y pérdida de alimentación. |
| `integration/` | Adaptador de motores B7, resolución de fuente/enlace y accionamientos compuestos DC, trifásico y multifásico. |

## 3. Convenciones

- SI estricto: V, A, W, J, Ω, H, F, Hz, s, rad.
- Corriente positiva desde la fuente o el convertidor hacia la carga; la potencia negativa indica flujo inverso.
- Las tensiones de fase del inversor se refieren al neutro del motor. El inversor resta la componente de secuencia cero; es compatible con BLDC, PMSM, inducción y síncrona de B7.
- La corriente de entrada de un convertidor es positiva hacia el convertidor; la de salida, positiva hacia la carga.
- Los interruptores ideales tienen pérdidas y caídas exactamente nulas. Los modelos no ideales usan parámetros virtuales de referencia; no son datos de fabricante.

## 4. Niveles de modelado

**Promediado.** Usa el ciclo de trabajo o el índice de modulación. No representa rizado ni transiciones. Es válido cuando el estudio no requiere resolver la conmutación y el paso no pretende observar el rizado. El modelo conserva las relaciones de tensión, corriente, pérdidas y energía.

**Conmutación explícita.** Genera compuertas a partir de la portadora triangular, el ciclo de trabajo y el tiempo muerto; representa estados de interruptores y diodos de rueda libre. El paso de B6 debe resolver el período de conmutación y el tiempo muerto: `h ≤ 1/(f_sw·N_muestras)` y, si hay tiempo muerto, `h ≤ t_muerto`. `SwitchingParameters::validate_step()` rechaza configuraciones no resolubles; ningún modelo altera el paso de B6.

**Acoplamiento fuente-enlace.** El lazo fuente resistiva-condensador tiene constante `τ = (R_s + ESR)·C`. Los accionamientos compuestos exigen `h ≤ τ/5`; de lo contrario rechazan la configuración. Esto evita energía artificial por un paso demasiado grande.

## 5. Modelos

**Fuentes.** DC ideal/no ideal con resistencia serie, límite de corriente y repliegue configurable; AC monofásica/trifásica con amplitud, frecuencia, fase, impedancia resistiva, límites, modulación de amplitud y huecos de tensión. La inductancia interna se representa insertando `SeriesInductanceModel`.

**Rectificadores.** `V_oc` promediado: media onda `V_pk/π`, onda completa `2V_pk/π`, seis pulsos `3√3 V_pk/π`; controlado multiplicado por `cos α`. El explícito usa las tensiones instantáneas, la resistencia de fuente y la caída de los diodos. El rizado promediado se estima como `I_dc/(f_rizado·C_bus)`. La conmutación controlada explícita no se implementa; se rechaza expresamente.

**Enlace DC.** `C dV_c/dt = i_entrada − i_carga − i_sangrado`; ESR en serie con el condensador; sangrado resuelto algebraicamente. Energía `½CV²`; pérdidas ESR y sangrado explícitas. Bancos serie/paralelo con C y ESR efectivas. ESL mediante `SeriesInductanceModel`; precarga mediante `SeriesResistanceModel` con bypass.

**DC-DC.** Inductor con resistencia, interruptor y diodo/rueda libre. Buck `L di/dt = dV_in − V_out − caídas`; boost `L di/dt = V_in − (1−d)V_out − caídas`; buck-boost `L di/dt = dV_in − (1−d)V_out − caídas`. Conducción discontinua en modelos no síncronos. Bidireccional = buck-boost síncrono con corriente negativa admitida. El balance incluye conducción, conmutación y almacenamiento inductivo.

**Puente H.** Cuatro cuadrantes. Promediado con corrección de tiempo muerto; explícito con portadora, modulación unipolar/bipolar, diodos y pérdidas. La salida incluye la caída de los dispositivos. Con `enable=false` la corriente rueda libre por los diodos y la energía se disipa en el puente/carga.

**Inversor trifásico.** Seis interruptores y diodos antiparalelo. SPWM y SVPWM; tiempo muerto por pierna; tensiones de fase y línea; corriente de bus. El explícito usa la portadora y los estados de las piernas. Cargas trifásicas de tres hilos (`Σi=0`).

**Puente multifásico.** 2–8 fases, medio puente o puente completo por fase. Cubre SRM (medio puente) y paso a paso (puente completo).

**Frenado.** Rueda libre, resistencia dinámica, chopper proporcional y regeneración. El chopper es un actuador físico, no una protección B15. La sobretensión se señaliza; la energía no se elimina ni se crea artificialmente.

## 6. Fallas

`FaultSchedule` aplica fallas por tiempo con representación física: interruptor abierto, interruptor permanentemente cerrado (incluye cortocircuito de pierna), diodo abierto, cortocircuito de rama, pérdida de fase y pérdida de alimentación. La detección por umbral (sobrecorriente, sobretensión, subtensión) se expone como salida; no se implementa respuesta de protección. Las fallas son deterministas y se pueden alinear con el paso de B6.

La pérdida de fase se representa en los terminales del inversor: la tensión de la fase se anula y la corriente de esa fase no se contabiliza. El modelo B7 no tiene entrada de desconexión de fase, por lo que la corriente interna de la fase abierta no se fuerza a cero; el residual energético durante esa falla se documenta como limitación. El cortocircuito de rama añade corriente y pérdida de falla al bus; su energía se contabiliza.

## 7. Integración con B6 y B7

- `DcMotorDriveModel`: fuente DC → enlace → puente H → motor DC B7; frenado opcional.
- `ThreePhaseDriveModel`: fuente DC directa, DC-DC o AC+rectificador → enlace → inversor → BLDC/PMSM/inducción/síncrona B7.
- `MultiPhaseDriveModel`: fuente DC → enlace → puente multifásico → paso a paso/SRM B7.

`MotorAdapter` resuelve los puertos B7 por nombre (sin índices fijos): tensión de armadura o fases, corrientes abc o dq, ángulo de rotor/estator, campo, velocidad síncrona y frecuencia de estator. Los accionamientos exponen salidas `motor_*`, tensión de bus, corrientes, pérdidas, energía almacenada, residual instantáneo y banderas de falla.

El residual instantáneo se define como potencia de fuente menos potencia eléctrica del motor, pérdidas de etapa/enlace/frenado y variación de energía del enlace. Las pruebas comprueban que permanece dentro de la tolerancia del método y del paso; no se declara conservación exacta en presencia de discontinuidades no resueltas.

## 8. Verificación ejecutada

`make test` ejecuta B6 (13 casos, 53 comprobaciones), B7 (16 casos, 117 comprobaciones) y B8 (29 casos, 177 comprobaciones): **347 comprobaciones, 0 fallos**.

B8 cubre: fuentes ideales/no ideales, límites, huecos y trifásica; elementos serie, precarga y descarga por sangrado; enlace DC con ESR, banco y energía; rectificadores promediado/explícito/controlado y balance; buck/boost/buck-boost, DCM, pérdidas y balance; puente H en cuatro cuadrantes, inversión de corriente, tiempo muerto, PWM explícito y pérdidas; inversor SPWM/SVPWM, secuencia, tiempo muerto, explícito y balance; frenado, chopper regenerativo, absorción y sobretensión; fallas y estados de pierna; rechazo de pasos no resolubles y convergencia de PWM explícito; integración con las siete familias B7 y con front-end DC-DC; pérdida de alimentación, cortocircuito de pierna, fase abierta, rama cortocircuitada, sobrecorriente y determinismo bit a bit.

No se contrastaron hojas de datos, mediciones físicas ni normas. Las pruebas usan relaciones analíticas, invariantes y balances internos.

## 9. Límites y pendientes

- Sin validación física, ni datos de fabricante, ni declaración de aptitud industrial.
- Sin controladores B14 (FOC, PI, conmutación de seis pasos), protecciones B15, diagnóstico B18 ni interfaz B20.
- Sin saturación magnética adicional en B8; se hereda la de B7.
- Rectificador explícito sin inductancia de conmutación ni recuperación inversa dinámica; el controlado explícito no se implementa.
- Pérdida de fase limitada por la interfaz B7; el residual durante esa falla no es nulo.
- Los valores de referencia son virtuales; no son límites de aplicación.
- La conmutación explícita requiere pasos de 1 µs o menores para 20 kHz; el promediado no resuelve rizado.

## 10. Referencias

- `include/controlcore/power/`
- `tests/test_power.cpp`
- `docs/04-modulos/motor-simulacion-B6.md`
- `docs/04-modulos/modelos-motores-B7.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/07-roadmap/plan-maestro.md`

## Actualización IV-D (2026-12-07)

F23 alineó `voltage_to_svm` con la convención documentada y consumida por los inversores (`m=Vpk/(Vbus/2)`). F25 corrigió el signo de corriente de la rama B en puentes completos diferenciales. F26 corrigió la tensión de bloqueo y el dispositivo de rueda libre en el buck. F20–F21 corrigieron el punto fijo del cortocircuito de bus y la resistencia mínima de carga de potencia constante. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-d`.
