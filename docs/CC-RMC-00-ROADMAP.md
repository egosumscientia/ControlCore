# CC-RMC-00 — Hoja de ruta de refinamiento del control de movimiento

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Commit base:** `275cb941d08757ac6235b2f0a86ee75c49ac3949`
**Fecha:** 2026-12-10
**Documentos de referencia:** [`CC-RMC-00-INVENTORY.md`](CC-RMC-00-INVENTORY.md), [`CC-RMC-00-DIAGNOSIS.md`](CC-RMC-00-DIAGNOSIS.md)

## 1. Principios

1. **Riesgo primero:** ninguna capacidad nueva se inicia mientras existan hallazgos P0/P1 abiertos que afecten movimiento, protecciones o integridad de resultados.
2. **Corrección mínima:** cada acción corrige una causa demostrada, preserva contratos y no reorganiza módulos.
3. **Sin ampliación silenciosa:** toda acción que cambie arquitectura, interfaces públicas, formatos o dependencias requiere autorización de makeAutomatic.
4. **Revalidación científica:** toda corrección que afecte una ecuación, umbral o método debe revalidar la fila de `TRACEABILITY.md` y la prueba asociada antes de declarar cierre.
5. **Evidencia proporcional:** una acción no se considera cerrada por compilar o por una prueba unitaria aislada; requiere la evidencia del nivel declarado.
6. **Sin declaraciones de aptitud:** la hoja de ruta no declara seguridad funcional, conformidad normativa, PL/SIL ni aptitud industrial.

## 2. Orden de ejecución

| Fase | Objetivo | Hallazgos | Criterio de salida |
| --- | --- | --- | --- |
| **P0 — Integridad de control y protección** | Eliminar rutas que pueden desenergizar, rearmar o saturar incorrectamente. | F-01, F-02, F-03 | Pruebas focalizadas superadas; revisión cruzada; sin cambio de arquitectura. |
| **P1 — Corrección funcional del lazo** | Cerrar límites, validez, par, frenado y herramientas. | F-04–F-07, F-09–F-11, F-13, F-15, F-17 | Criterios cuantitativos de §5; sin regresiones B6–B21. |
| **P2 — Robustez y eficiencia** | Corregir corriente, mapa SRM, contador, adquisición y simulación. | F-08, F-12, F-14, F-16, F-19, F-20 | Pruebas de frontera y perfilado; presupuesto de tiempo real declarado. |
| **P3 — Capacidades y validación** | Terminología, contratos, jerk, observador y plan físico. | F-18, F-21–F-24 | Documentación alineada; plan de validación aprobado. |

La secuencia P0→P1→P2→P3 es una recomendación; makeAutomatic puede reordenar. Las acciones P0 no dependen de datos de fabricante. Las acciones P1 de frenado y par dependen de la autorización de la arquitectura de potencia.

## 3. Acciones propuestas

### P0 — Integridad de control y protección

#### RMC-R01 — No desenergizar por saturación de control
- **Hallazgo:** F-01.
- **Cambio mínimo:** en `FirmwareControl::step`, separar `saturation` de `fault`; mantener `pwm.set_enabled(true)` y `enable_line` mientras no exista protección, watchdog, pérdida de realimentación o parada; limitar el duty y reportar saturación.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** con escalón 0→velocidad nominal y carga creciente, la etapa permanece habilitada; el duty se limita; no hay disparo de protección; la velocidad sigue la referencia dentro de la banda declarada.
- **Validación:** prueba unitaria de `FirmwareControl` con saturación forzada; simulación de firmware; HIL posterior.
- **Bloqueo:** el perfil de producción no debe activarse hasta cerrar esta acción.

#### RMC-R02 — Alinear el límite de tensión dq con el límite SVM
- **Hallazgo:** F-02.
- **Cambio mínimo:** definir `maximum_voltage_v` como `min(configurado, Vbus/√3)` o corregir el integrador dq con la tensión realmente aplicada tras SVM; no cambiar la formulación del SVM ni la convención de índice.
- **Dependencias:** RMC-R01 no es requisito; sí lo es la revisión de `CurrentLoopConfig` y `family_runtime`.
- **Criterio de aceptación:** a 24 V y 32 V, `|v_dq|` aplicado ≤ `Vbus/√3`; integradores acotados; error de corriente en régimen permanente ≤5 %; sin sobrecorriente en el barrido.
- **Validación:** barrido velocidad-carga; prueba de saturación de tensión; comparación con la formulación de Bongiorno ecs. (3.38)–(3.41).
- **Revalidación científica:** C06, F23, P08; `CT-BONGIORNO`, `PE-PERREAULT` lec. 20/23.

#### RMC-R03 — Reset condicionado de la guarda de familia
- **Hallazgo:** F-03.
- **Cambio mínimo:** `FamilyGuard::reset` debe recibir la realimentación actual y rechazar el reset si una condición de falla sigue presente; `FamilyBench` no debe limpiar el latch antes de la comprobación.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** con pérdida de fase permanente, `Reset` es rechazado y `Enable` bloqueado; con falla transitoria, el reset se acepta solo después del tiempo de confirmación; no se reinicia movimiento.
- **Validación:** prueba de falla persistente y transitoria; simulación B12/B15; HIL.
- **Revalidación:** C13, C17, C18; `AGENTS.md` §8.

### P1 — Corrección funcional del lazo

#### RMC-R25 — Compuertas en extremos de duty y expectativas open-switch/diode
- **Hallazgo:** F-25.
- **Cambio mínimo:** en `leg_gates`, asignar explícitamente el dispositivo activo para `duty<=0` y `duty>=1`; conservar el blanking para `0<duty<1`. Corregir las expectativas `open_diode_voltage` y `open_diode_recovery` a `−Vbus/2` y `−Vbus` con KVL; no relajar tolerancias.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** `electrical_open_switch_diode` pasa sus cinco criterios; `test_power` y `test_scenarios` sin fallos; la reproducibilidad conserva un digest estable.
- **Validación:** `test_scenarios` 272/0 y `test_power` 190/0; regresión `explicit_gate_extremes_keep_the_active_device_on`.
- **Revalidación:** P05–P07; `PE-PERREAULT` lecs. 5–8, 15–17, 20 y 23.

#### RMC-R04 — Anti-windup para límites externos
- **Hallazgo:** F-04.
- **Cambio mínimo:** aplicar la corrección de anti-windup con el duty realmente aplicado por la envolvente y por B15; reutilizar `PiController::apply_external_limit` o una función equivalente; no duplicar lógica.
- **Dependencias:** RMC-R02 (para el límite de tensión).
- **Criterio de aceptación:** con límite de corriente activo, el integrador no supera el valor que produce el límite; al liberar, la salida se recupera en ≤20 ms sin sobreimpulso >5 %.
- **Validación:** prueba de escalón con límite B15; medición de integrador y recuperación.
- **Revalidación:** C03, C06; FBS ecs. (11.16)–(11.18); Bongiorno (3.38)–(3.41).

#### RMC-R05 — Validez de ángulo en modo posición
- **Hallazgo:** F-05.
- **Cambio mínimo:** no usar `mechanical_angle_rad` si `mechanical_angle_valid=false`; no reiniciar el perfil con un valor inválido; devolver salida neutra/inválida y mantener el perfil hasta recuperar la medida.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** con `speed_valid=true` y `mechanical_angle_valid=false`, la salida es neutra, el perfil no cambia y no se comanda movimiento; al recuperar el ángulo, el perfil continúa desde la posición medida.
- **Validación:** prueba DC/PMSM en posición; inyección de pérdida de ángulo.
- **Revalidación:** C05, F27; `ME-LYNCH-PARK` §9.2.

#### RMC-R06 — Contrato explícito del modo par
- **Hallazgo:** F-06.
- **Cambio mínimo:** opción A: añadir lazo de corriente DC y de fase BLDC; opción B: declarar el modo como "par en lazo abierto" y retirar la garantía de par. La opción A requiere autorización de arquitectura y una fuente de corriente; la B es documental.
- **Dependencias:** RMC-R04 (anti-windup), RMC-R02 (límite de tensión).
- **Criterio de aceptación:** si se implementa lazo: error de par/corriente ≤5 % en escalón y carga; si se declara abierto: la documentación, la UI y los informes dejan de presentarlo como lazo cerrado.
- **Validación:** banco DC/BLDC con transductor de par o corriente; simulación.
- **Revalidación:** C07, C08, F40; MR ec. (8.102); `EM-BLDC-ACC`.

#### RMC-R07 — Debilitamiento de campo o límite de velocidad declarado
- **Hallazgo:** F-07.
- **Cambio mínimo:** opción A: `id<0` con límite de tensión/corriente; opción B: reducir `maximum_speed_rpm` por familia y documentar la envolvente. La opción A requiere validación científica y autorización.
- **Dependencias:** RMC-R02, RMC-R04.
- **Criterio de aceptación:** A: alcanzar la velocidad declarada con `|idq|≤Imax` y `|vdq|≤Vbus/√3`, con margen de fase ≥30° en el punto de operación; B: mapa velocidad-tensión que demuestre que el límite declarado es alcanzable y que la UI lo muestra.
- **Validación:** barrido de velocidad y tensión; simulación; banco físico posterior.
- **Revalidación:** C06/C08; Kirtley ch. 7; `CONSOLIDATION` §4.

#### RMC-R08 — Límite vectorial de corriente
- **Hallazgo:** F-08.
- **Cambio mínimo:** proyectar `(id,iq)` sobre el círculo `Imax` o priorizar `iq`; aplicar en `update_pmsm` y `update_synchronous`; no duplicar el límite del PI.
- **Dependencias:** RMC-R02, RMC-R04.
- **Criterio de aceptación:** `√(id²+iq²) ≤ Imax·(1+1e-9)` en todo el mapa de operación; sin degradación del seguimiento fuera del límite.
- **Validación:** barrido de par/velocidad; prueba de corriente.
- **Revalidación:** C08; Kirtley ecs. (17)–(19).

#### RMC-R09 — Actuación de la política de frenado
- **Hallazgo:** F-09.
- **Cambio mínimo:** conectar `BrakingDecision` a `BrakeEnable`/`RegenAllowed` y al chopper B8; verificar absorbedor antes de regenerar; no crear una segunda política.
- **Dependencias:** RMC-R02; autorización de la topología de potencia.
- **Criterio de aceptación:** regenerativo sin absorbedor → freewheel y código `Unsupported`; con absorbedor → energía absorbida y bus dentro de límites; dinámico → resistencia/chopper activo; sin cambio de la política B15.
- **Validación:** simulación B8/B14; balance de energía; HIL.
- **Revalidación:** C04, P10; `PE-RATA` ecs. (1)–(6).

#### RMC-R10 — Sintonizador: algoritmo y acción derivativa
- **Hallazgo:** F-10.
- **Cambio mínimo:** implementar los algoritmos declarados o rechazar los no soportados con error explícito; calcular `kd` para PID o retirar los modos PID; registrar el método realmente ejecutado en el documento sellado.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** cada nombre de `ALGORITHMS` produce un resultado distinguible o un error; `kd` ≠ 0 cuando el controlador es PID; el campo `method` del resultado coincide con el algoritmo.
- **Validación:** pruebas de API para cada algoritmo; comparación de resultados; revisión de integridad del documento.
- **Revalidación:** T02, T03; FBS ecs. (11.4), (11.16)–(11.18).

#### RMC-R11 — Dimensionamiento en cuadrante regenerativo
- **Hallazgo:** F-11.
- **Cambio mínimo:** aplicar `T_motor=T_load/(ratio·η)` en motoring y `T_motor=T_load·η/ratio` en regeneración; o exigir `static+friction ≥0` y rechazar lo contrario; mantener la pérdida de transmisión por cuadrante.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** caso con par negativo: balance `P_motor + P_loss = P_load` dentro de 0,1 %; par requerido no sobreestimado; documentación y validación alineadas.
- **Validación:** prueba de dimensionamiento con carga overhauling; comparación con la fórmula de pérdida.
- **Revalidación:** F07, F21; MR §8.9.1.

#### RMC-R12 — Histéresis SRM simétrica y demanda cero
- **Hallazgo:** F-13.
- **Cambio mínimo:** banda `[Iref−Δ/2, Iref+Δ/2]`; si `Iref=0`, no excitar la fase; conservar la ventana de inductancia creciente.
- **Dependencias:** RMC-R04 (si se añade lazo de corriente).
- **Criterio de aceptación:** demanda cero → corriente media de fase ≤0,02 A (o umbral declarado); seguimiento de `Iref` con error ≤5 % en el régimen evaluado; sin par residual.
- **Validación:** banco SRM; medición de corriente y par; simulación.
- **Revalidación:** C11; `EM-SRM-AUTOMATIKA`.

#### RMC-R13 — Umbral de pérdida de potencia robusto
- **Hallazgo:** F-15.
- **Cambio mínimo:** filtrar la derivada, exigir coincidencia con tensión absoluta o elevar el umbral por encima de la dinámica de carga declarada; no cambiar el tiempo de confirmación sin revalidar B15.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** escalones de carga de 0,5–10 A sobre 470 µF no disparan `PowerLoss`; una caída real de alimentación dispara dentro del tiempo declarado (≤10 ms) y no se enmascara.
- **Validación:** simulación B8/B15; HIL; inyección de caída de bus.
- **Revalidación:** C13, C14; `AGENTS.md` §8.

#### RMC-R14 — `FirmwareControl::feedback` puro y corriente bidireccional
- **Hallazgo:** F-17.
- **Cambio mínimo:** separar la conversión pura de la actualización de estado del encoder; no recortar corriente negativa o documentar el sensor unipolar y su offset; mantener el contrato `const`.
- **Dependencias:** RMC-R01.
- **Criterio de aceptación:** dos llamadas consecutivas con el mismo `ScanFrame` no cambian ángulo ni velocidad; corriente negativa se representa o se marca inválida; prueba de encoder y de corriente.
- **Validación:** unitaria de firmware; HIL.
- **Revalidación:** X05, X08; `AGENTS.md` §8.

### P2 — Robustez y eficiencia

#### RMC-R15 — Mapa SRM tabulado: invariante y coste
- **Hallazgo:** F-12.
- **Cambio mínimo:** validar `ψ(0,θ)=0` (o declarar el término de imán); precomputar derivadas/coenergía o usar un mapa analítico en el lazo de tiempo real; no cambiar la interfaz `FluxMap`.
- **Dependencias:** RMC-R12.
- **Criterio de aceptación:** tabla con `ψ(0)≠0` rechazada; par tabulado vs analítico ≤2 % en la rejilla; coste por paso medido y dentro del presupuesto declarado (a fijar antes de aceptar).
- **Validación:** unitaria de mapa; perfilado en hardware objetivo; simulación.
- **Revalidación:** M11, F15; `M-FNC` §5.2; `M-DLMF` §3.3.

#### RMC-R16 — Contador M/T de 64 bits y envolvente
- **Hallazgo:** F-14.
- **Cambio mínimo:** usar `int64_t` o diferencia modular `uint32_t`; mantener el rechazo por 1,2·ωmax; documentar la envolvente.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** cruce de `INT32_MAX→INT32_MIN` produce velocidad y dirección correctas o `Invalid`; reversión dentro de la ventana no invierte el signo; prueba de 3 h simuladas a 3000 rpm.
- **Validación:** unitaria de M/T; simulación de largo horizonte.
- **Revalidación:** C01, F30, F38; KTU 2020.

#### RMC-R17 — Contrato de adquisición multicanal
- **Hallazgo:** F-16.
- **Cambio mínimo:** iniciar cada canal o definir en el HAL una operación de secuencia explícita; la tarea debe verificar que cada canal fue convertido antes de leerlo.
- **Dependencias:** ninguna.
- **Criterio de aceptación:** una conversión por canal y ciclo; un canal no convertido se marca inválido/obsoleto; no se lee una muestra vieja como fresca.
- **Validación:** contador de conversiones en HIL; prueba de canal fallido.
- **Revalidación:** E09 (E), X08 (E); `AGENTS.md` §8.

#### RMC-R18 — Simulación de sintonización alineada con el runtime
- **Hallazgo:** F-19.
- **Cambio mínimo:** usar la misma discretización de anti-windup que `motion/pi.hpp` o documentar y acotar la diferencia; no cambiar la ley del runtime sin revalidar C03.
- **Dependencias:** RMC-R10.
- **Criterio de aceptación:** para `dt=1 ms`, `Tt=3,3 ms`, la simulación y el runtime coinciden en la corrección dentro de 1 % o la diferencia está declarada y su efecto en sobreimpulso es ≤1 %.
- **Validación:** comparación numérica; prueba de simulación vs runtime.
- **Revalidación:** T02; FBS ecs. (11.16)–(11.18).

#### RMC-R19 — Pérdida de encoder: velocidad y ángulo
- **Hallazgo:** F-20.
- **Cambio mínimo:** invalidar también el ángulo en la inyección de pérdida de encoder, o renombrar la inyección a "pérdida de velocidad" y documentar la diferencia.
- **Dependencias:** RMC-R05.
- **Criterio de aceptación:** con pérdida de encoder, `speed_valid=false` y `mechanical/electrical_angle_valid=false`; la salida es neutra; el diagnóstico refleja la falla.
- **Validación:** prueba de banco PMSM/SRM/paso a paso.
- **Revalidación:** C13, F30; `AGENTS.md` §8.

### P3 — Terminología, contratos y capacidades

#### RMC-R20 — "RMS" de fase
- **Hallazgo:** F-18.
- **Cambio mínimo:** renombrar a `mean_absolute` o implementar RMS verdadera; recalibrar `phase_loss_fraction`/`imbalance_fraction` si cambia la métrica.
- **Criterio de aceptación:** la documentación y el código usan el mismo término; la prueba con sinusoide equilibrada coincide con la definición elegida dentro de 1 %.
- **Revalidación:** C13, C17; `AGENTS.md` §8.

#### RMC-R21 — Contrato del lado de carga
- **Hallazgo:** F-21.
- **Cambio mínimo:** fijar el lado de referencia de `constant_load_torque` y `external_torque`; alinear comentarios, modelos y pruebas; no cambiar la ecuación sin revalidar F01/F02.
- **Criterio de aceptación:** una prueba con `gear_ratio≠1` y par externo conocido produce el par motor esperado; la documentación no se contradice.
- **Revalidación:** F01, F02, F07, F41; MR §8.9.1.

#### RMC-R22 — Entradas no finitas en SVM
- **Hallazgo:** F-22.
- **Cambio mínimo:** validar `alpha`/`beta` y devolver `limited=true`/error; no propagar un ángulo NaN.
- **Criterio de aceptación:** entrada NaN/Inf → modulación 0, ángulo 0, `limited=true`; el consumidor no escribe NaN.
- **Validación:** unitaria de `voltage_to_svm`.

#### RMC-R23 — Perfil con jerk limitado
- **Hallazgo:** F-23.
- **Cambio mínimo:** S-curve o límite de jerk si el requisito de proceso lo exige; no cambiar el perfil trapezoidal por defecto sin autorización.
- **Criterio de aceptación:** jerk máximo declarado; posición, velocidad y aceleración continúan dentro de límites; sin sobreimpulso.
- **Revalidación:** C05; MR §9.2.

#### RMC-R24 — Observador de estados / sensorless
- **Hallazgo:** F-24.
- **Cambio mínimo:** propuesta de I+D, no correctiva. Requiere fuente autorizada para el observador elegido y una validación específica.
- **Criterio de aceptación:** por definir con makeAutomatic; no se declara observabilidad ni control sensorless sin evidencia.

## 4. Criterios cuantitativos globales

| Métrica | Umbral propuesto | Aplica a |
| --- | --- | --- |
| Margen de fase | ≥45° (B14) / ≥30° (familia) | RMC-R02, R07 |
| Margen de ganancia | ≥6 dB | RMC-R02, R07 |
| Error de velocidad en régimen | ≤5 % o ≤0,1 % del perfil aprobado | RMC-R04, R06 |
| Error de corriente/par | ≤5 % en el régimen evaluado | RMC-R02, R06, R08 |
| Recuperación de anti-windup | ≤20 ms sin sobreimpulso >5 % | RMC-R04 |
| Corriente vectorial | `√(id²+iq²) ≤ Imax` | RMC-R08 |
| Tensión dq aplicada | ≤ `Vbus/√3` | RMC-R02 |
| Corriente residual SRM a demanda cero | ≤0,02 A (o umbral declarado) | RMC-R12 |
| Falso disparo de pérdida de potencia | 0 en escalones 0,5–10 A | RMC-R13 |
| Detección de pérdida de potencia | ≤10 ms | RMC-R13 |
| Contador M/T | correcto en cruce de 2^31 y reversión | RMC-R16 |
| Canal ADC | 1 conversión/canal/ciclo | RMC-R17 |
| Coste del mapa SRM | presupuesto a fijar antes de aceptar | RMC-R15 |

Los umbrales de margen y error son los ya usados en B14/B14-002; los demás se proponen como criterios de aceptación y requieren aprobación de makeAutomatic. No se declaran como límites industriales.

## 5. Cobertura de los seis fundamentos

| Fundamento | Acciones | Evidencia de cierre |
| --- | --- | --- |
| I — Corrección técnica y funcional | R01–R06, R08, R09, R12, R14–R16, R19, R22, R25 | Pruebas focalizadas y simulación; sin regresiones. |
| II — Eficiencia computacional | R02, R07, R12, R15 | Perfilado del mapa SRM y del lazo; presupuesto declarado. |
| III — Calidad arquitectónica | R14, R21 | Contratos `const` y de lado de carga alineados; sin duplicación. |
| IV — Validación científica integral | R02, R06–R08, R10–R12, R15, R18, R20, R21, R23, R25 | Revalidación de filas C03/C06/C08/F07/F15/M11/T02; citas existentes. |
| V — Integridad, persistencia y datos | R10, R11 | Método y cuadrante correctos en documentos sellados; hash y auditoría. |
| VI — Seguridad y resiliencia | R01–R03, R05, R08, R13–R17, R19, R22, R25 | Rutas de reset, saturación, encoder, potencia y adquisición probadas; sin declarar seguridad funcional. |

## 6. Bloqueos y autorizaciones

| Bloqueo | Impacto | Autorización necesaria |
| --- | --- | --- |
| Sin validación física/HIL | Ningún hallazgo puede cerrarse como apto para uso industrial. | makeAutomatic: plan de ensayos, análisis de riesgos, protecciones eléctricas. |
| B22 aprobado pero componentes no adquiridos | No hay datos de fabricante, mapas SRM reales ni curvas térmicas. | makeAutomatic: compra y caracterización. |
| Filas `E` (F24, F29, F39, C13–C18, E09, X08, X10) | No se puede declarar conformidad IEC/ISO/PROFINET. | makeAutomatic: edición, acceso y cláusulas. |
| Sin fuente autorizada para debilitamiento/observador | R07 opción A y R24 no pueden cerrarse científicamente. | makeAutomatic: autorizar fuentes y método. |
| Perfil de producción de firmware no activado | F-01/F-17 no tienen exposición actual, pero bloquean la activación. | makeAutomatic: autorización tras R01/R14. |
| Sin presupuesto de tiempo real por familia | R15 y R02 no pueden declararse cerrados en hardware. | makeAutomatic: plataforma objetivo y presupuesto. |
| Sin análisis de riesgos cuantitativo | Las protecciones siguen siendo software, no funciones de seguridad. | makeAutomatic: análisis y evaluación independiente. |

## 7. Validación independiente propuesta

1. **Revisión estática cruzada** de los archivos citados por un revisor distinto del autor del diagnóstico.
2. **Pruebas unitarias** de cada corrección, con casos de frontera y de falla; no se acepta solo el caso nominal.
3. **Simulación determinista** B6–B21 con los escenarios de carga, saturación, pérdida de fase, pérdida de encoder, pérdida de potencia y rearme; comparar digestos.
4. **HIL** con firmware compilado, ADC/PWM simulados y bus de 24 V; medir jitter, latencia, enable y protecciones.
5. **Banco físico** solo después de la autorización de makeAutomatic y del análisis de riesgos; no se autoriza energización en este documento.

## 8. Prohibiciones de esta hoja de ruta

- No autoriza implementación, compra, energización, pruebas físicas ni despliegue.
- No declara aceptación de hallazgos ni cierre de fundamentos.
- No introduce fuentes nuevas ni cambia la arquitectura aprobada.
- No propone refactorizaciones generales; cada acción es mínima y trazable.
- No sustituye la revisión de makeAutomatic.

## 9. Próximo paso recomendado

Someter RMC-R01, RMC-R02 y RMC-R03 a revisión y autorización de makeAutomatic. Si se aprueban, ejecutar primero las pruebas focalizadas de saturación, SVM/anti-windup y reset de guarda; no iniciar R06/R07/R09 (par, debilitamiento, frenado) hasta resolver las dependencias de arquitectura y fuente científica. No activar el perfil de producción de firmware ni realizar ensayos físicos con la evidencia actual.
