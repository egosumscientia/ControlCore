# Diseño técnico — ControlCore

**Versión:** 1.2 · **Estado:** Línea base de diseño técnico aprobada; B22 v0.3 aprobado · **Fase:** B4/B22 · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033 · **Decisión B22:** DEC-B22-001 (aprobada v0.3)
**Decisiones:** ADR-003; ADR-004; ADR-005; ADR-006; P-B35-01 a P-B35-23
**Cambios 1.0:** aprobación de los valores y mecanismos de P-B35-01 a P-B35-23; se conserva la corrección técnica de la versión 0.2.

## 1. Perfil de referencia

Valores virtuales aprobados para el banco configurable (P-B35-01 a P-B35-23); no son límites de fabricante ni de aplicación industrial.

| Parámetro | Valor |
|---|---:|
| `V_nom` / `I_n` / `I_pk` | 24 V / 5 A / 10 A |
| `R` / `L` | 1,2 Ω / 4 mH (`τ_e` 3,33 ms) |
| `K_e` / `K_t` | 0,055 V·s/rad / 0,055 N·m/A |
| `J` / `B` | 0,0005 kg·m² / 5×10⁻⁵ N·m·s (`τ_m` 10 s) |
| `T_L` | 0,1 N·m constante, opuesto al movimiento |
| `R_th` / `C_th` | 2,5 K/W / 80 J/K (`τ_th` 200 s) |
| Encoder | ≥3000 cuentas/vuelta (p. ej., 1000 líneas ×4 = 4000); a confirmar en B22 |
| PWM / ADC | 20 kHz / 12 bits |

```text
L di/dt = d·V_bus - R i - K_e ω
J dω/dt = K_t i - B ω - T_L·sgn(ω)
C_th dT/dt = R i² + P_sw - (T - T_amb)/R_th
```

Fricción seca: `T_L·sgn(ω)` no está definido en ω = 0. Se usa una formulación de pegado: si |ω| < 0,5 rad/s y |T_em| ≤ `T_L`, entonces ω = 0 y la ecuación eléctrica `L di/dt = u − R i` sigue vigente; `i = u/R` es solo el equilibrio estacionario, no un valor impuesto. Si |T_em| > `T_L`, el movimiento arranca con el signo del par neto. Fuera de la banda se usa `sgn(ω)` con detección de cruce por cero, sin cambio de signo dentro de un paso. `T_L` = 0,1 N·m es parámetro agrupado, a confirmar en B7/B22.

### 1.1. Puntos de operación y curvas

| Punto | Condición | Resultado |
|---|---|---|
| Rotor bloqueado | `d` = 1, ω = 0 | 20 A / 1,1 N·m; la protección limita a 10 A (0,55 N·m) |
| Régimen 3000 rpm | `T_L` + fricción | 2,10 A; 19,80 V; duty 0,825; 0,116 N·m de equilibrio; 0,308 máximos disponibles |
| Par continuo | 5 A térmicos | 0,275 N·m |
| Par pico | 10 A | 0,55 N·m hasta 2084 rpm; después cae con la envolvente |

Envolvente por tensión: `T_max(ω) = K_t(V_bus − K_e ω)/R = 1,10 − 0,00252·ω` (N·m, ω en rad/s). Envolvente por corriente: `T ≤ K_t·10 A = 0,55 N·m`. El límite efectivo es el menor de ambos. A 3000 rpm el par de equilibrio es 0,116 N·m (2,10 A); los 0,308 N·m son el máximo disponible con 24 V (5,6 A), no el par operativo. Con `K_e` = 0,07 el punto de 5 A a 3000 rpm exigiría 28,0 V y a 3000 rpm solo quedarían 1,65 A: por eso se corrige el perfil.

### 1.2. Balances energéticos

Balance instantáneo del motor: `u·i = R·i² + L·i·di/dt + T_em·ω`, con `T_em = K_t·i`. `u·i` es la potencia eléctrica terminal, `L·i·di/dt` el almacenamiento magnético y `T_em·ω` la potencia electromecánica. En el convertidor promediado ideal, `P_bus = V_bus·d·i = u·i`; con pérdidas de conmutación y conducción, `P_bus = u·i + P_pérdidas`, no cuantificadas hasta B22. En regeneración el signo se invierte y la energía devuelta es menor que |u·i|. Verificación numérica de una maniobra de +2000 rpm: residuo relativo del balance 8,8×10⁻⁹.

En régimen a 3000 rpm el almacenamiento es nulo: `P_in` = 19,80 × 2,10 = 41,66 W = cobre 5,31 W + fricción 4,93 W + carga 31,42 W (cierre 41,66 W). A 5 A el cobre disipa 30 W.

Frenado: con `J dω/dt = T_em − T_L·sgn(ω) − Bω`, una rampa de −1000 rpm/s exige `T_em` = +0,063 N·m (motórica, sin regeneración); −6000 rpm/s exige `T_em` = −0,198 N·m (`i` inicial −3,61 A, `u` 12,95 V) y devuelve 46,7 W al bus. Energía devuelta en la parada: 7,55 J. Con `C_bus` = 470 µF (ejemplo), elevar el bus de 24 a 27,6 V absorbe 44 mJ: ~170 veces menos. El regenerativo exige absorbedor (chopper, resistencia o fuente reversible). B22 propone `C_bus` = 2200 µF/35 V y chopper de 10 Ω/100 W; el ejemplo de 470 µF se conserva como ilustración. `C_bus` y el absorbedor quedan sujetos a aprobación de B22.

### 1.3. Límites térmicos

Modelo concentrado; no sustituye el ensayo térmico. `ΔT_ss = R·I²·R_th`. A 5 A: 75 K → 100 °C con 25 °C de ambiente, exactamente el umbral de aviso. Capacidad continua según ambiente: `I_cont = √((100 − T_amb)/3)` → 5,0 A a 25 °C, 4,5 A a 40 °C, 4,1 A a 50 °C. A 7,5 A durante 100 ms el calentamiento es 0,08 K: los tiempos de sobrecorriente no protegen al motor y deben justificarse por el puente (B22). La clase térmica del motor y el punto de medida no están seleccionados.

### 1.4. Rampas y tiempos de parada

Rampa exigible: `α = (T − T_L − Bω)/J`. Acelerando desde 3000 rpm, 6000 rpm/s exigen 0,43 N·m y el máximo es 0,308: factible hasta ~2540 rpm; 1000 rpm/s exigen 0,17 N·m en todo el rango. Frenando, 6000 rpm/s exigen `T_em` −0,198 N·m y son eléctricamente factibles con absorbedor.

Tiempo de parada `t = ω_0/α + t_conf`, con la confirmación de P-B35-08:

| Estrategia desde 3000 rpm | α | t hasta <30 rpm | Efecto |
|---|---:|---:|---|
| Caída libre (potencia deshabilitada) | 231 rad/s² (`T_L`) | 1,44 s | Sin regeneración; velocidad desconocida sin encoder |
| Rampa 1000 rpm/s | 105 rad/s² | 2,97 s | `T_em` +0,063 N·m; sin regeneración; error 30 rpm |
| Rampa 6000 rpm/s | 628 rad/s² | 0,50 s | `T_em` −0,198 N·m; 46,7 W al bus; exige absorbedor |

La parada de emergencia por cadena de hardware es caída libre salvo frenado dinámico explícito; no se declara tiempo garantizado sin B22.

### 1.5. Medición de velocidad

Método M/T único: se cuentan flancos y se mide el tiempo entre el primero y el último con base `t_r`. Error relativo `Δn/n ≈ t_r/Δt`. Con base de 1 µs y ventana de 1 ms: 0,1 % → 3 rpm a 3000 rpm; con 0,1 µs: 0,3 rpm. Para ≤1 rpm a 3000 rpm se exige base ≥10 MHz o ventana ≥3 ms. El conteo simple en 1 ms cuantiza 15 rpm (5 % a 300 rpm) y se descarta. Se distinguen cuatro estados: (a) sin flancos desde el arranque → velocidad desconocida, no cero; (b) sin flancos durante `T_z` → |n| < 60/(N·`T_z`), banda no resoluble, no velocidad cero; (c) sin flancos >20 ms tras haberlos tenido → dato obsoleto, medición inválida; (d) flancos incoherentes con corriente, modelo o sentido → falla de realimentación (SS-01). La parada solo se declara con `T_z` sin flancos y evidencia eléctrica coherente (corriente ≈ par de carga y sin aceleración); en otro caso, velocidad desconocida. A 1 rpm el flanco llega cada 60/N s: para no superar 20 ms se exige N ≥ 3000 cuentas/vuelta. Base temporal y decodificación: B22.

## 2. Integración y planificación

RK4 de paso fijo: 100 µs con modelo promediado del puente (`u = d·V_bus`, sin rizado); modelo de conmutación por evento (flanco PWM, paso ≤1 µs) solo para rizado y sensado de corriente. Estabilidad `h ≤ min(τ_e,τ_m)/10 = 0,33 ms`; convergencia 1e-6; balance energético 1e-3 en 60 s; SHA-256 cada 1 s; semilla 64 bits. Rizado a 20 kHz: `ΔI = V_bus·d(1−d)/(L·f) ≤ 75 mA` pp (1,5 % de 5 A), lo que justifica el promediado a 100 µs.

Identidad bit a bit solo dentro de la misma compilación, plataforma y semilla (virtual). En físico no se garantiza determinismo: se exige plazo de 1 ms y jitter acotado, medibles en B24; la simulación no demuestra garantías temporales del controlador real.

Tareas: integración 100 µs; control, medición y protecciones 1 ms; supervisión 10 ms; configuración y telemetría 100 ms; watchdog 10 ms.

## 3. Control

| Parámetro | Valor aprobado |
|---|---|
| Referencia | −3000 a +3000 rpm; 1 rpm |
| Rampas | 100–6000 rpm/s; defecto 1000; limitadas por la envolvente |
| `K_p` / `K_i` | 0,0150 duty/(rad/s) / 0,0785 duty/rad |
| Salida / anti-windup | duty con signo ±1 / recálculo con `T_t` = 3,3 ms |
| Saturación persistente | 200 ms |
| Filtro | Butterworth 2.º orden, 20 Hz, sobre la medida |
| Estabilidad calculada | ωc 33,3 rad/s; MF 60,6°; MG 10,88 dB; sobreimpulso 5,0 %; establecimiento 0,081 s; error 0 % |

### 3.1. Derivación de ganancias

Planta velocidad–duty: `G(s) = K_t·V_bus/((Js+B)(Ls+R) + K_tK_e)`; `G_dc = K_t·V_bus/(RB + K_tK_e)` = 427,9 rad/s por unidad de duty (17,83 rad/s/V). Polos: 5,23 y 294,9 rad/s.

Con `K_i/K_p` = 5,23 (cero que cancela el polo dominante): `L(s) = K_p·G_dc·5,23/(s(1+s/294,9))`. Con `K_p` = 0,0150: `ω_c` = 33,5 rad/s; `K_i` = 0,0785.

Excitación de verificación: escalón de referencia de +100 rpm sobre un punto de operación de 1000 rpm, con `T_L` = 0,1 N·m y banda de establecimiento del 2 %. Simulación con planta, filtro de 20 Hz, ZOH y muestreo de 1 ms: `ω_c` = 33,3 rad/s; MF 60,6°; MG 10,88 dB; sobreimpulso 4,97 %; establecimiento 0,081 s; error estacionario 0,000 %; duty máximo 0,497, sin saturación.

Con saturación y anti-windup, un escalón de +2000 rpm satura 24,3 ms, con 0 % de sobreimpulso y establecimiento 0,735 s; sin anti-windup el sobreimpulso sería 24,8 %. Se cumplen MF ≥45°, MG ≥6 dB, sobreimpulso ≤10 %, establecimiento ≤2 s y error ≤1 %. Los valores 0,0194/0,1015 daban 16,8 % de sobreimpulso y quedan superados; 0,10/0,53 era inestable.

Error en rampa `a/K_v` con `K_v` = 33,3 s⁻¹: 30 rpm a 1000 rpm/s; el error estacionario es nulo. Si B22 cambia `R`, `K_t`, `K_e` o `B`, las ganancias se recalculan; verificación independiente en B6 e identificación posterior.

Anti-windup: recálculo hacia atrás con `T_t = τ_e`; saturación mantenida 200 ms se reporta y escala a falla según P-B35-06.

### 3.2. Cuadrantes, salida bidireccional y frenado

| Cuadrante | ω | Par | Flujo |
|---|---|---|---|
| Q1 | + | + | Bus → motor (tracción directa) |
| Q2 | + | − | Motor → bus (frenado regenerativo) |
| Q3 | − | − | Bus → motor (tracción inversa) |
| Q4 | − | + | Motor → bus (frenado regenerativo inverso) |

El cuadrante se determina por `sgn(ω)` y `sgn(T_em)`; el flujo por `P_bus = u·i = T_em·ω + i²R` (negativo: hacia el bus). El signo del duty solo fija la tensión aplicada y no identifica el cuadrante: una desaceleración de 1000 rpm/s es Q1 con `T_em` > 0. Invertir la marcha exige pasar por cero con perfil. Frenado: caída libre (alta impedancia, siempre disponible); dinámico disipativo (`u` = 0; `i` = −14,4 A a 3000 rpm, excede 10 A y exige limitación); regenerativo (exige absorbedor; 7,55 J devueltos en −6000 rpm/s). `braking_available` habilita Q2/Q4; sin absorbedor solo caída libre y rechazo con `UNSUPPORTED`.

## 4. Estados y habilitación

`BOOT → SELF_TEST → DISABLED → READY → ENABLED → RUNNING → STOPPING → READY/DISABLED`; `FAULT → RECOVERY`.

Habilitación: `READY`; configuración íntegra; sensores válidos; protecciones sin falla; cadena verificada; autorización; sin discrepancia solicitada/emitida/efectiva.

`SS-01`: sin realimentación la velocidad es no observable; se deshabilita potencia y la parada no se confirma sin evidencia independiente (B22).

## 5. Protecciones

| Protección | Umbral | Tiempo | Respuesta |
|---|---|---:|---|
| OC preventiva | 5,5 A | 100 ms | Alarma/limitación |
| OC temporizada | 7,5 A | 100 ms | Parada |
| OC instantánea | 10 A | 5 ms | Deshabilitación |
| Sobretensión | 27,6 V | 10 ms | Deshabilitación |
| Subtensión | 20,4 V | 50 ms | Deshabilitación |
| Motor | 100/115 °C | 100 ms | Aviso/parada |
| Potencia | 80/95 °C | 100 ms | Aviso/parada |
| Bloqueo | desviación frente a envolvente comandada | 500 ms | Parada |
| Pérdida de carga | <20 % corriente y >110 % ref | 200 ms | Parada |
| Aceleración | >1,5× perfil + 500 rpm/s | 100 ms | Parada |
| Inversión | signo opuesto a la referencia y \|ω_ref\| >50 rpm | 100 ms | Parada |
| Pérdida de realimentación | sin muestra válida | 20 ms | Deshabilitación; parada no confirmada |
| Fin de parada | <30 rpm y potencia deshabilitada | 500/200 ms | Confirmación/falla |

Histéresis 2 %. Valores P-B35-07 a P-B35-09 aprobados.

Justificación: a rotor bloqueado la corriente es 20 A; los tiempos de OC son térmicamente irrelevantes para el motor (0,08 K a 7,5 A/100 ms) y limitan por el SOA del puente y el cableado (B22). La protección de inversión se evalúa contra la referencia para no disparar en inversión comandada, y la de bloqueo contra la envolvente para no disparar durante el arranque. Los umbrales y tiempos son parámetros aprobados del banco virtual; no son límites de seguridad industriales. El SOA y los umbrales de corriente requieren confirmación con los componentes físicos (B22).

## 6. Alimentación, configuración y registro

Pérdida: detectar la caída de bus en 10 ms por umbral inferior o derivada; la subtensión sostenida se rige por 20,4 V/50 ms (P-B35-07). Deshabilitar y latchear; recuperar con 500 ms de bus estable; sin reanudación automática.

Configuración: SHA-256; dos ranuras en almacenamiento no volátil del controlador; escritura atómica; esquema versionado; validación; aplicación en estado permitido; verificación; reversión. Criticidad: C1 seguridad, C2 proceso, C3 sintonía.

Registro: identificador, tiempo, tipo, severidad, origen, código, contexto, correlación e integridad. Retención aprobada: operativos 90 días; fallas y auditoría 1 año.

Persistencia central en PostgreSQL 18.7 (P-B35-19), propiedad de la API. El núcleo no la usa: sin base de datos opera con la configuración validada y se impide aplicar cambios; la versión vigente reside en las ranuras del controlador. B18 verificó el esquema, las transacciones, la auditoría/eventos append-only y la reconexión sobre una instancia real aislada.

## 7. Fallas

F-01 encoder; F-02 ruido; F-03 subtensión; F-04 sobretensión; F-05 sobrecorriente; F-06 cortocircuito; F-07 circuito abierto; F-08 bloqueo; F-09 pérdida de carga; F-10 timeout; F-11 corrupción; F-12 pérdida de alimentación. Cada falla declara detección, estado seguro (SS-xx), latch y condición de restablecimiento; sin valores de reemplazo.

## 8. Trazabilidad

Modelo/potencia: RF-005–RF-018. PI: RF-009/010; RNF-001. Medición: RF-011–013. Estados: RF-001–004; RF-022. Protecciones: RF-003; RF-012–021. Configuración/auditoría: RF-023–027; RNF-002–004. Comunicaciones/pruebas: RF-014; RES-005; RNF-005.

## 9. Pendientes

P-B35-01 a P-B35-23 están aprobadas. B22 v0.3 aprobó la selección de plataformas y componentes, SOA, C_bus, absorbedor, base temporal y encoder. Persisten cobertura diagnóstica, PL/SIL y validación física. B6 y B7 están implementados y probados (`motor-simulacion-B6.md`, `modelos-motores-B7.md`); no hay implementación de control ni pruebas físicas.

## 10. Historial

- 0.1 — 2026-12-06 — B4.
- 0.2 — 2026-12-06 — Corrección técnica: perfil, derivación PI, cuadrantes, medición, parada, umbrales y PostgreSQL.
- 1.0 — 2026-12-06 — Aprobación de P-B35-01 a P-B35-23 y del diseño técnico (DEC-GOB-033); pendientes físicos conservados.
- 1.1 — 2026-12-06 — B22: referencia a la propuesta de C_bus 2200 µF/35 V y chopper 10 Ω/100 W; selección física pendiente de aprobación.
- 1.2 — 2026-12-06 — B22 v0.3 aprobado por mandato; sin compras ni energización.
