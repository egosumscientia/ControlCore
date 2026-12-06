# Decisiones técnicas pendientes B2–B5 — ControlCore

**Versión:** 0.2 · **Estado:** Registro consolidado B2–B5 — ninguna propuesta aprobada · **Fecha:** 2026-12-06
**Aprobación:** Requiere acto expreso del responsable del proyecto (P-B35-22)
**Cambios 0.2:** P-B35-01/02/03/05/06/07/08/09/10/12/14/17/19 corregidas por incoherencia demostrada; el resto sin cambio. Derivaciones: `docs/04-modulos/diseno-tecnico.md` §1.1–1.5 y §3.1–3.2.

## 1. Reglas

1. Ninguna propuesta está aprobada.
2. Aprobar los valores exige B2.5-76; la escala y criterios, B2.5-77.
3. Los 26 candidatos conservan estado **Propuesto** hasta aprobación expresa.
4. Hardware físico: B22. Pruebas físicas: autorización separada (RES-003).

## 2. Conjunto único

| ID | Propuesta 0.2 | Justificación técnica | Estado | B22 |
|---|---|---|---|---|
| P-B35-01 | Perfil físico: 24 V; 5 A cont/10 A pico; 3000 rpm; R 1,2 Ω; L 4 mH; Ke=Kt 0,055; J 0,0005; B 5e-5; TL 0,1 N·m; Rth 2,5; Cth 80 | Corregida. Con Ke 0,07 el punto 5 A/3000 rpm exigiría 28,0 V y a 3000 rpm solo quedarían 1,65 A. Con 0,055: 2,10 A a 19,80 V (duty 0,825), par de equilibrio 0,116 N·m (máximo 0,308) y 5 A térmicos (ΔT 75 K). Valores virtuales, no de fabricante. Diseno §1.1–1.3 | Propuesto | Confirmar |
| P-B35-02 | Encoder ≥3000 cuentas/vuelta (p. ej., 1000 líneas ×4; a confirmar); método M/T continuo; base temporal ≥10 MHz; error ≤0,01 %·n; obsoleto 20 ms; 0 rpm si no hay flanco en 20 ms | Corregida. Con 4000 cuentas/vuelta el conteo en 1 ms cuantiza 15 rpm (5 % a 300 rpm) y no cumple 1 rpm; con 1000 cuentas/vuelta, 60 rpm y el flanco a 1 rpm tarda 60 ms. 1 rpm a 3000 exige base ≤0,33 µs o ventana ≥3 ms. Diseno §1.5 | Propuesto | Resolución, base temporal, decodificación |
| P-B35-03 | RK4 100 µs promediado; conmutación por evento (≤1 µs o flanco PWM); control 1 ms; h ≤ 0,33 ms; convergencia 1e-6; balance 1e-3; SHA-256; semilla 64 bits | Rizado 75 mA pp (1,5 % de 5 A) a 20 kHz: el promediado es válido a 100 µs; el modelo de conmutación solo para rizado y sensado. Determinismo bit-exacto solo en virtual | Propuesto | No |
| P-B35-04 | Control/protección 1 ms; supervisión 10 ms; config/telemetría 100 ms; watchdog 10 ms independiente; filtro 20 Hz; PWM 20 kHz/0,01 % | El filtro aporta −28,7° a 43 rad/s y el ZOH −1,2°; ambos entran en el margen de P-B35-06 | Propuesto | Reloj |
| P-B35-05 | ±3000 rpm; 1 rpm; rampas 100–6000 rpm/s; defecto 1000 | 6000 rpm/s a 3000 rpm exige 0,43 N·m y el máximo disponible es 0,308: solo hasta ~2540 rpm. 1000 rpm/s exige 0,17 N·m y es factible en todo el rango. Diseno §1.4 | Propuesto | No |
| P-B35-06 | Kp 0,10 duty/(rad/s); Ki 0,53 duty/rad; salida ±1 (duty con signo); anti-windup por recálculo, Tt 3,3 ms; MF 51,8°; MG 9,2 dB; sobreimpulso ≤10 %; error nulo en régimen; establecimiento ≤2 s | Derivadas de G_dc 428 rad/s por unidad de duty y polos 5,23/294,9 rad/s con ωc 43 rad/s (Diseno §3.1). El rango 0,05–0,30 equivale a ωc 21–128 rad/s. Error en rampa a/Kv = 23 rpm a 1000 rpm/s; ≤1 % solo en régimen o con prealimentación | Propuesto | Recalcular con R, Kt, Ke, B |
| P-B35-07 | OC 5,5 A/100 ms, 7,5 A/100 ms, 10 A/5 ms; OV 27,6 V/10 ms; UV 20,4 V/50 ms; motor 100/115 °C; potencia 80/95 °C; histéresis 2 % | Rotor bloqueado 20 A. Los tiempos de OC no son térmicos del motor (0,08 K a 7,5 A/100 ms) y dependen del SOA hipotético del puente, experimental hasta B22. Derating I_cont = √((100−Tamb)/3): 5,0 A a 25 °C, 4,5 A a 40 °C. OV/UV dependen de Vds, reguladores y absorción de frenado | Propuesto | SOA, Vds, clase térmica, C_bus |
| P-B35-08 | <30 rpm y potencia deshabilitada; confirmación 500 ms normal, 200 ms protección | Los 500 ms confirman, no detienen: t = ω0/α + confirmación. Caída libre 1,44 s; rampa 1000 rpm/s 2,97 s; 6000 rpm/s 0,50 s desde 3000 rpm (Diseno §1.4) | Propuesto | α de frenado |
| P-B35-09 | Bloqueo por desviación frente a la envolvente comandada >500 ms; pérdida <20 % corriente y >110 % referencia, 200 ms; aceleración >1,5× perfil +500 rpm/s, 100 ms; inversión solo con signo opuesto a la referencia y \|ω_ref\| >50 rpm | Corregida. La inversión comandada dispararía la protección por signo; 6 A a 24 V corresponden a 2917 rpm y no discriminan bloqueo al arrancar. Se compara contra la referencia, no contra valores absolutos | Propuesto | Perfil de carga |
| P-B35-10 | Timeout 50 ms; 3 intentos (150 ms); obsoleto 200 ms; heartbeat 50 ms | Corregida. 3×100 ms = 300 ms supera la obsolescencia de 200 ms y la declararía antes del último intento | Propuesto | No |
| P-B35-11 | Matriz 4×4; S1–S4 × P1–P4; S4 no aceptable; S3/P3+ requiere reducción; residual justificado y aprobado | No determina PL/SIL ni categoría de parada: eso exige ISO 13849-1/IEC 62061, IEC 60204-1 y el contexto de B23 | Propuesto | No |
| P-B35-12 | SS-01 a SS-08; SS-01 corregido: deshabilitación y verificación temporal, no parada controlada | Sin realimentación no puede controlarse la parada; la velocidad pasa a desconocida y se verifica por tiempo límite | Propuesto | Sensado independiente |
| P-B35-13 | Parada de emergencia, sobrecorriente y habilitación por hardware; software no es barrera única | La parada de emergencia debe ser eléctrica (IEC 60204-1) e independiente del software; el disparo de sobrecorriente por hardware exige comparador y lógica propios | Propuesto | Cadena de habilitación |
| P-B35-14 | SHA-256; dos ranuras en almacenamiento no volátil del controlador; escritura atómica; esquema versionado; validación y reversión | Las ranuras no residen en PostgreSQL: el núcleo debe arrancar y operar sin base de datos | Propuesto | Almacenamiento del controlador |
| P-B35-15 | Operador/Técnico/Admin; eventos 90 días; fallas y auditoría 1 año | Retención independiente del motor de base de datos; purga por rol | Propuesto | No |
| P-B35-16 | Credenciales locales + token con expiración; bloqueo por intentos | Sin cambio; no sustituye protecciones industriales | Propuesto | No |
| P-B35-17 | 115 200 8E1; esclavo 1; CRC-16; 0x03/0x04/0x06/0x10; registros con signo en complemento a dos; mapa de `interfaces-comunicaciones.md` | −3000 rpm, 2760 (0,01 V), 1000 (0,1 °C) y duty 0–10 000 caben en 16 bits con signo; timeout según P-B35-10 | Propuesto | No |
| P-B35-18 | `/api/v1` y `/ws/v1`; comando ≤100 ms; estado ≤50 ms; telemetría 10 Hz; eventos ≤200 ms | La indisponibilidad del API o de PostgreSQL no altera el control | Propuesto | No |
| P-B35-19 | PostgreSQL central; `config_version`, `config_audit`, `event_log`, `test_run`; migraciones versionadas; respaldo; modo degradado sin escritura | Sustituye a SQLite. La base no está en el camino de control: sin ella el núcleo conserva la configuración validada y el API informa degradación sin permitir aplicar cambios | Propuesto | No |
| P-B35-20 | Registro por prueba; cobertura de requisitos 100 %; ramas reportadas; repetición determinista | La repetición bit a bit solo aplica al entorno virtual; en físico se registran plazo y jitter | Propuesto | No |
| P-B35-21 | Crítica para peligros/protecciones; Alta para configuración/auditoría/comunicaciones críticas; Media para diagnóstico | Sin cambio | Propuesto | No |
| P-B35-22 | Aprobar en un acto P-B35-01–10, 17 y 19 (valores), P-B35-11 (escala) y los mecanismos 12–16, 18 y 20 | Las propuestas 0.1 de 01, 02, 06, 07, 08, 09, 10 y 19 contenían incoherencias demostradas y no deben aprobarse | — | — |
| P-B35-23 | Hardware físico diferido a B22 | Incluye base temporal del encoder, SOA del puente, C_bus, absorbedor de frenado y clase térmica | Propuesto | B22 |

## 3. Estados seguros propuestos

| ID | Escenario | Estado seguro |
|---|---|---|
| SS-01 | Falla de realimentación | Deshabilitación y verificación temporal; velocidad no observable |
| SS-02 | Sobrecorriente | Deshabilitación inmediata y falla latcheada |
| SS-03 | Sobretensión/subtensión | Deshabilitación y espera de bus estable |
| SS-04 | Sobretemperatura | Parada controlada y bloqueo térmico |
| SS-05 | Bloqueo mecánico | Deshabilitación y falla latcheada |
| SS-06 | Pérdida de comunicación | Parada controlada según criticidad |
| SS-07 | Pérdida de alimentación | Deshabilitación; sin reanudación automática |
| SS-08 | Falla interna | Deshabilitación por watchdog y estado seguro |

## 4. Bloqueos reales para B6

B6 inicia el modelado de planta y periféricos (CMP-011–014). Solo lo bloquean:

1. Aprobación de P-B35-01 en su forma 0.2: el perfil 0.1 no reproduce un punto de operación coherente.
2. Aprobación de P-B35-03: modelo promediado y de conmutación, paso y alcance del determinismo.
3. Aprobación de P-B35-02: método M/T, base temporal y regla de cero/obsolescencia.
4. Aprobación de la declaración de cuadrantes y de `braking_available` (`diseno-tecnico.md` §3.2). La selección física no es necesaria para el modelo; sí lo es declarar si existe camino de absorción.
5. Perfil de carga y `T_L` como modelo.

No bloquean B6: PostgreSQL y su esquema (B13/B17), API, UI, Modbus, autenticación, retención, selección de hardware (B22), determinación de PL/SIL y categoría de parada (B23) y validación industrial.

## 5. Cierre

B2–B5 cierran cuando el responsable apruebe las propuestas 0.2, los valores y la escala, y se resuelvan los 26 candidatos y los pendientes de los 13 aprobados. Sin implementación ni pruebas físicas.

## 6. Historial

- 0.1 — 2026-12-06 — B2–B5: 23 decisiones pendientes.
- 0.2 — 2026-12-06 — Corrección técnica: perfil coherente, medición M/T, PI derivado, cuadrantes, umbrales justificados, tiempos de parada, comunicaciones y PostgreSQL; bloqueos de B6 delimitados.
