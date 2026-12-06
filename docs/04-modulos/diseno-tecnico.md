# Diseño técnico — ControlCore

**Versión:** 0.2 · **Estado:** Propuesta corregida · **Fase:** B4 · **Fecha:** 2026-12-06 · **Aprobación:** Pendiente
**Decisiones:** ADR-003; ADR-004; ADR-005; ADR-006
**Cambios 0.2:** perfil coherente, derivación del PI, cuadrantes y frenado, medición M/T, tiempos de parada y justificación de umbrales.

## 1. Perfil de referencia

Valores virtuales del banco, no aprobados y no límites de fabricante ni de aplicación industrial.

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

### 1.1. Puntos de operación y curvas

| Punto | Condición | Resultado |
|---|---|---|
| Rotor bloqueado | `d` = 1, ω = 0 | 20 A / 1,1 N·m; la protección limita a 10 A (0,55 N·m) |
| Régimen 3000 rpm | `T_L` + fricción | 2,10 A; 19,80 V; duty 0,825; 0,116 N·m de equilibrio; 0,308 máximos disponibles |
| Par continuo | 5 A térmicos | 0,275 N·m |
| Par pico | 10 A | 0,55 N·m hasta 2084 rpm; después cae con la envolvente |

Envolvente por tensión: `T_max(ω) = K_t(V_bus − K_e ω)/R = 1,10 − 0,00252·ω` (N·m, ω en rad/s). Envolvente por corriente: `T ≤ K_t·10 A = 0,55 N·m`. El límite efectivo es el menor de ambos. A 3000 rpm el par de equilibrio es 0,116 N·m (2,10 A); los 0,308 N·m son el máximo disponible con 24 V (5,6 A), no el par operativo. Con `K_e` = 0,07 el punto de 5 A a 3000 rpm exigiría 28,0 V y a 3000 rpm solo quedarían 1,65 A: por eso se corrige el perfil.

### 1.2. Balances energéticos

En régimen a 3000 rpm: `P_in` = 19,80 × 2,10 = 41,66 W = cobre 5,31 W + fricción 4,93 W + carga 31,42 W (cierre 41,66 W; desviación <0,01 %). A 5 A el cobre disipa 30 W.

Frenado: `E_cin` = ½Jω² = 24,67 J a 3000 rpm. Frenar con 0,43 N·m devuelve al bus ≈62 W al inicio (7,8 A, duty 0,33). Con `C_bus` = 470 µF (ejemplo, no seleccionado), elevar el bus de 24 a 27,6 V absorbe 44 mJ: la energía cinética es ~560 veces mayor. El frenado regenerativo comandado exige absorbedor (chopper, resistencia o fuente reversible) o limitación de rampa; sin él solo es admisible la caída libre. `C_bus` y el absorbedor son B22.

### 1.3. Límites térmicos

Modelo concentrado; no sustituye el ensayo térmico. `ΔT_ss = R·I²·R_th`. A 5 A: 75 K → 100 °C con 25 °C de ambiente, exactamente el umbral de aviso. Capacidad continua según ambiente: `I_cont = √((100 − T_amb)/3)` → 5,0 A a 25 °C, 4,5 A a 40 °C, 4,1 A a 50 °C. A 7,5 A durante 100 ms el calentamiento es 0,08 K: los tiempos de sobrecorriente no protegen al motor y deben justificarse por el puente (B22). La clase térmica del motor y el punto de medida no están seleccionados.

### 1.4. Rampas y tiempos de parada

Rampa exigible: `α = (T − T_L − Bω)/J`. A 6000 rpm/s (628 rad/s²) desde 3000 rpm se necesitan 0,43 N·m y el máximo disponible es 0,308: factible hasta ~2540 rpm. A 1000 rpm/s se necesitan 0,17 N·m: factible en todo el rango.

Tiempo de parada `t = ω_0/α + t_conf`, con la confirmación de P-B35-08:

| Estrategia desde 3000 rpm | α | t hasta <30 rpm | Efecto |
|---|---:|---:|---|
| Caída libre (potencia deshabilitada) | 231 rad/s² (`T_L`) | 1,44 s | Sin regeneración; velocidad desconocida sin encoder |
| Rampa 1000 rpm/s | 105 rad/s² | 2,97 s | Requiere frenado; error de seguimiento 23 rpm |
| Rampa 6000 rpm/s | 628 rad/s² | 0,50 s | 0,43 N·m y absorbedor; no factible a 3000 rpm |

La parada de emergencia por cadena de hardware es caída libre salvo frenado dinámico explícito; no se declara tiempo garantizado sin B22.

### 1.5. Medición de velocidad

Método M/T único: se cuentan flancos y se mide el tiempo entre el primero y el último con base `t_r`. Error relativo `Δn/n ≈ t_r/Δt`. Con base de 1 µs y ventana de 1 ms: 0,1 % → 3 rpm a 3000 rpm; con 0,1 µs: 0,3 rpm. Para ≤1 rpm a 3000 rpm se exige base ≥10 MHz o ventana ≥3 ms. El conteo simple en 1 ms cuantiza 15 rpm (5 % a 300 rpm) y se descarta. Sin flanco durante 20 ms se declara 0 rpm (n < 0,75 rpm) y medición obsoleta. A 1 rpm el flanco llega cada 60/N s: para no superar 20 ms se exige N ≥ 3000 cuentas/vuelta (con 1000 líneas ×4, 15 ms; con 1000 cuentas/vuelta, 60 ms, que no cumple). La validez exige además coherencia con la corriente y el modelo. Base temporal y decodificación: B22.

## 2. Integración y planificación

RK4 de paso fijo: 100 µs con modelo promediado del puente (`u = d·V_bus`, sin rizado); modelo de conmutación por evento (flanco PWM, paso ≤1 µs) solo para rizado y sensado de corriente. Estabilidad `h ≤ min(τ_e,τ_m)/10 = 0,33 ms`; convergencia 1e-6; balance energético 1e-3 en 60 s; SHA-256 cada 1 s; semilla 64 bits. Rizado a 20 kHz: `ΔI = V_bus·d(1−d)/(L·f) ≤ 75 mA` pp (1,5 % de 5 A), lo que justifica el promediado a 100 µs.

Identidad bit a bit solo dentro de la misma compilación, plataforma y semilla (virtual). En físico no se garantiza determinismo: se exige plazo de 1 ms y jitter acotado, medibles en B24; la simulación no demuestra garantías temporales del controlador real.

Tareas: integración 100 µs; control, medición y protecciones 1 ms; supervisión 10 ms; configuración y telemetría 100 ms; watchdog 10 ms.

## 3. Control

| Parámetro | Propuesta |
|---|---|
| Referencia | −3000 a +3000 rpm; 1 rpm |
| Rampas | 100–6000 rpm/s; defecto 1000; limitadas por la envolvente |
| `K_p` / `K_i` | 0,10 duty/(rad/s) / 0,53 duty/rad |
| Salida / anti-windup | duty con signo ±1 / recálculo con `T_t` = 3,3 ms |
| Saturación persistente | 200 ms |
| Filtro | Butterworth 2.º orden, 20 Hz, sobre la medida |
| Estabilidad | MF 51,8°; MG 9,2 dB; sobreimpulso ≤10 %; error nulo en régimen; establecimiento ≤2 s |

### 3.1. Derivación de ganancias

Planta velocidad–duty: `G(s) = K_t/((Js+B)(Ls+R) + K_tK_e)`; ganancia `G_dc = K_t/(RB + K_tK_e)` = 17,83 rad/s/V = 428 rad/s por unidad de duty. Polos: `s² + 300,1s + 1542,5` → 5,23 y 294,9 rad/s.

PI con cero que cancela el polo dominante: `K_i/K_p = 5,23`. Crossover `ω_c` = 43 rad/s; `K_p = ω_c/G_dc` = 0,10; `K_i` = 0,53. Margen: 90° − 8,3° (polo rápido) − 28,7° (filtro 20 Hz) − 1,2° (ZOH 1 ms) = 51,8°. Ganancia en el cruce de fase (≈99 rad/s): MG 9,2 dB.

El rango 0,05–0,30 equivale a `ω_c` de 21 a 128 rad/s. Error en rampa `a/K_v` con `K_v = ω_c`: 23 rpm a 1000 rpm/s; el criterio ≤1 % solo es válido en régimen permanente o con prealimentación de la referencia, que se propone como opción. Si B22 cambia `R`, `K_t`, `K_e` o `B`, las ganancias se recalculan con estas fórmulas; su verificación es B6 y la identificación experimental posterior.

Anti-windup: recálculo hacia atrás con `T_t = τ_e`; saturación mantenida 200 ms se reporta y escala a falla según P-B35-06.

### 3.2. Cuadrantes, salida bidireccional y frenado

| Cuadrante | ω | Par | Flujo |
|---|---|---|---|
| Q1 | + | + | Bus → motor (tracción directa) |
| Q2 | + | − | Motor → bus (frenado regenerativo) |
| Q3 | − | − | Bus → motor (tracción inversa) |
| Q4 | − | + | Motor → bus (frenado regenerativo inverso) |

La salida del PI es duty con signo en [−1, +1]; el signo define el puente y el cuadrante. Invertir la marcha exige pasar por cero con perfil, no cambiar de signo a velocidad alta. Capacidad `braking_available`: si no existe absorbedor (B22), el núcleo solo admite caída libre en Q2/Q4 y rechaza consignas de par opuesto con `UNSUPPORTED`; nunca ordena energía que la etapa no pueda absorber. Deshabilitar potencia deja el puente en alta impedancia (caída libre), no en cortocircuito.

## 4. Estados y habilitación

`BOOT → SELF_TEST → DISABLED → READY → ENABLED → RUNNING → STOPPING → READY/DISABLED`; `FAULT → RECOVERY`.

Habilitación: `READY`; configuración íntegra; sensores válidos; protecciones sin falla; cadena verificada; autorización; sin discrepancia solicitada/emitida/efectiva.

`SS-01` no puede ser parada controlada: sin realimentación la velocidad es no observable; se deshabilita potencia y se verifica la parada por tiempo límite.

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
| Pérdida de realimentación | sin muestra válida | 20 ms | Deshabilitación y verificación temporal |
| Fin de parada | <30 rpm y potencia deshabilitada | 500/200 ms | Confirmación/falla |

Histéresis 2 %. Valores P-B35-07 a P-B35-09, no aprobados.

Justificación: a rotor bloqueado la corriente es 20 A; los tiempos de OC son térmicamente irrelevantes para el motor (0,08 K a 7,5 A/100 ms) y limitan por el SOA del puente y el cableado (B22). La protección de inversión se evalúa contra la referencia para no disparar en inversión comandada, y la de bloqueo contra la envolvente para no disparar durante el arranque. Umbrales y tiempos no constituyen límites de seguridad aprobados. El SOA y los umbrales de corriente son hipótesis experimentales hasta seleccionar y verificar los componentes físicos (B22).

## 6. Alimentación, configuración y registro

Pérdida: detectar la caída de bus en 10 ms por umbral inferior o derivada; la subtensión sostenida se rige por 20,4 V/50 ms (P-B35-07). Deshabilitar y latchear; recuperar con 500 ms de bus estable; sin reanudación automática.

Configuración: SHA-256; dos ranuras en almacenamiento no volátil del controlador; escritura atómica; esquema versionado; validación; aplicación en estado permitido; verificación; reversión. Criticidad: C1 seguridad, C2 proceso, C3 sintonía.

Registro: identificador, tiempo, tipo, severidad, origen, código, contexto, correlación e integridad. Retención propuesta: operativos 90 días; fallas y auditoría 1 año.

Persistencia central en PostgreSQL (P-B35-19), propiedad de la API. El núcleo no la usa: sin base de datos opera con la configuración validada y se impide aplicar cambios; la versión vigente reside en las ranuras del controlador.

## 7. Fallas

F-01 encoder; F-02 ruido; F-03 subtensión; F-04 sobretensión; F-05 sobrecorriente; F-06 cortocircuito; F-07 circuito abierto; F-08 bloqueo; F-09 pérdida de carga; F-10 timeout; F-11 corrupción; F-12 pérdida de alimentación. Cada falla declara detección, estado seguro (SS-xx), latch y condición de restablecimiento; sin valores de reemplazo.

## 8. Trazabilidad

Modelo/potencia: RF-005–RF-018. PI: RF-009/010; RNF-001. Medición: RF-011–013. Estados: RF-001–004; RF-022. Protecciones: RF-003; RF-012–021. Configuración/auditoría: RF-023–027; RNF-002–004. Comunicaciones/pruebas: RF-014; RES-005; RNF-005.

## 9. Pendientes

P-B35-01 a P-B35-10 y P-B35-13 a P-B35-20, en su forma 0.2. Bloqueos de B6 en `decisiones-tecnicas-pendientes.md` §4. Sin implementación ni pruebas.

## 10. Historial

- 0.1 — 2026-12-06 — B4.
- 0.2 — 2026-12-06 — Corrección técnica: perfil, derivación PI, cuadrantes, medición, parada, umbrales y PostgreSQL.
