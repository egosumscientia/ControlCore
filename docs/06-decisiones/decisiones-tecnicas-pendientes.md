# Decisiones técnicas pendientes B2–B5 — ControlCore

**Versión:** 1.1 · **Estado:** Aprobado — 23 decisiones, acto expreso DEC-GOB-033; resolución B22 en propuesta · **Fecha:** 2026-12-06
**Aprobación:** Responsable del proyecto — 2026-12-06 — DEC-GOB-033
**Cambios 1.1:** resolución documental B22 de P-B35-01 a P-B35-23 mediante propuesta de plataformas y componentes; no modifica la aprobación DEC-GOB-033 ni autoriza compras o pruebas.

## 1. Reglas

1. Las 23 decisiones están **Aprobadas** por DEC-GOB-033.
2. La aprobación satisface B2.5-76 (valores) y B2.5-77 (escala y criterios) en el nivel documental.
3. Los valores cuantitativos son parámetros del banco virtual configurable; no son límites de fabricante ni de aplicación industrial.
4. Hardware físico: B22. Pruebas físicas: autorización separada (RES-003). P-B35-23 no selecciona hardware.

## 2. Conjunto único

| ID | Propuesta 0.2 | Justificación técnica | Estado | B22 |
|---|---|---|---|---|
| P-B35-01 | Perfil físico: 24 V; 5 A cont/10 A pico; 3000 rpm; R 1,2 Ω; L 4 mH; Ke=Kt 0,055; J 0,0005; B 5e-5; TL 0,1 N·m; Rth 2,5; Cth 80 | Corregida. Con Ke 0,07 el punto 5 A/3000 rpm exigiría 28,0 V y a 3000 rpm solo quedarían 1,65 A. Con 0,055: 2,10 A a 19,80 V (duty 0,825), par de equilibrio 0,116 N·m (máximo 0,308) y 5 A térmicos (ΔT 75 K). Valores virtuales, no de fabricante. Diseno §1.1–1.3 | Aprobado | Confirmar |
| P-B35-02 | Encoder ≥3000 cuentas/vuelta (a confirmar); M/T; base ≥10 MHz; error ≤0,01 %·n; estados separados: sin flancos (desconocida), bajo resolución, obsoleto (>20 ms) y falla (incoherencia); cero solo con evidencia eléctrica y `T_z` | No se declara 0 rpm por ausencia de flancos: puede ser velocidad bajo la resolución. Con 4000 cuentas el conteo en 1 ms cuantiza 15 rpm; 1 rpm a 3000 exige base ≤0,33 µs o ventana ≥3 ms. Diseno §1.5 | Aprobado | Resolución, base, decodificación |
| P-B35-03 | RK4 100 µs promediado; conmutación por evento (≤1 µs o flanco PWM); control 1 ms; h ≤ 0,33 ms; convergencia 1e-6; balance 1e-3; SHA-256; semilla 64 bits | Rizado 75 mA pp (1,5 % de 5 A) a 20 kHz: el promediado es válido a 100 µs; el modelo de conmutación solo para rizado y sensado. Determinismo bit-exacto solo en virtual | Aprobado | No |
| P-B35-04 | Control/protección 1 ms; supervisión 10 ms; config/telemetría 100 ms; watchdog 10 ms independiente; filtro 20 Hz; PWM 20 kHz/0,01 % | El filtro aporta −28,7° a 43 rad/s y el ZOH −1,2°; ambos entran en el margen de P-B35-06 | Aprobado | Reloj |
| P-B35-05 | ±3000 rpm; 1 rpm; rampas 100–6000 rpm/s; defecto 1000 | En aceleración, 6000 rpm/s a 3000 rpm exigen 0,43 N·m y el máximo es 0,308: solo hasta ~2540 rpm; 1000 rpm/s exigen 0,17 N·m. En frenado, 6000 rpm/s exigen T_em −0,198 N·m y absorbedor. Diseno §1.4 | Aprobado | No |
| P-B35-06 | Kp 0,0150; Ki 0,0785; salida ±1; anti-windup Tt 3,3 ms; ωc 33,3 rad/s; MF 60,6°; MG 10,88 dB; sobreimpulso 4,97 %; establecimiento 0,081 s; error 0,000 % | G(s) con Vbus: G_dc 427,9 rad/s por duty, polos 5,23/294,9; Kp = ωc/(G_dc·5,23). Escalón +100 rpm sobre 1000 rpm, banda 2 %, con filtro y ZOH; +2000 rpm con saturación: 24,3 ms y 0 % con anti-windup. Los 0,0194/0,1015 daban 16,8 %; 0,10/0,53 era inestable | Aprobado | Recalcular con R, Kt, Ke, B |
| P-B35-07 | OC 5,5 A/100 ms, 7,5 A/100 ms, 10 A/5 ms; OV 27,6 V/10 ms; UV 20,4 V/50 ms; motor 100/115 °C; potencia 80/95 °C; histéresis 2 % | Rotor bloqueado 20 A. Los tiempos de OC no son térmicos del motor (0,08 K a 7,5 A/100 ms) y dependen del SOA hipotético del puente, experimental hasta B22. Derating I_cont = √((100−Tamb)/3): 5,0 A a 25 °C, 4,5 A a 40 °C. OV/UV dependen de Vds, reguladores y absorción de frenado | Aprobado | SOA, Vds, clase térmica, C_bus |
| P-B35-08 | <30 rpm y potencia deshabilitada; confirmación 500/200 ms solo con realimentación válida; sin ella, parada no confirmada | El temporizador no sustituye la evidencia. Caída libre 1,44 s; 1000 rpm/s 2,97 s (T_em +0,063, sin regeneración); 6000 rpm/s 0,50 s (T_em −0,198; 7,55 J al bus) | Aprobado | α de frenado y sensado |
| P-B35-09 | Bloqueo por desviación frente a la envolvente comandada >500 ms; pérdida <20 % corriente y >110 % referencia, 200 ms; aceleración >1,5× perfil +500 rpm/s, 100 ms; inversión solo con signo opuesto a la referencia y \|ω_ref\| >50 rpm | Corregida. La inversión comandada dispararía la protección por signo; 6 A a 24 V corresponden a 2917 rpm y no discriminan bloqueo al arrancar. Se compara contra la referencia, no contra valores absolutos | Aprobado | Perfil de carga |
| P-B35-10 | Timeout 50 ms; 3 intentos (150 ms); obsoleto 200 ms; heartbeat 50 ms | Corregida. 3×100 ms = 300 ms supera la obsolescencia de 200 ms y la declararía antes del último intento | Aprobado | No |
| P-B35-11 | Matriz 4×4; S1–S4 × P1–P4; S4 no aceptable; S3/P3+ requiere reducción; residual justificado y aprobado | No determina PL/SIL ni categoría de parada: eso exige ISO 13849-1/IEC 62061, IEC 60204-1 y el contexto de B23 | Aprobado | No |
| P-B35-12 | SS-01 a SS-08; SS-01: deshabilitación, velocidad desconocida y parada no confirmada | Sin realimentación no hay velocidad observable ni confirmación; se requiere evidencia independiente (B22) | Aprobado | Sensado independiente |
| P-B35-13 | Parada de emergencia, sobrecorriente y habilitación por hardware; software no es barrera única | La parada de emergencia debe ser eléctrica (IEC 60204-1) e independiente del software; el disparo de sobrecorriente por hardware exige comparador y lógica propios | Aprobado | Cadena de habilitación |
| P-B35-14 | SHA-256; dos ranuras en almacenamiento no volátil del controlador; escritura atómica; esquema versionado; validación y reversión | Las ranuras no residen en PostgreSQL: el núcleo debe arrancar y operar sin base de datos | Aprobado | Almacenamiento del controlador |
| P-B35-15 | Operador/Técnico/Admin; eventos 90 días; fallas y auditoría 1 año | Retención independiente del motor de base de datos; purga por rol | Aprobado | No |
| P-B35-16 | Credenciales locales + token con expiración; bloqueo por intentos | Sin cambio; no sustituye protecciones industriales | Aprobado | No |
| P-B35-17 | 115 200 8E1; esclavo 1; CRC-16; 0x03/0x04/0x06/0x10; registros con signo en complemento a dos; mapa de `interfaces-comunicaciones.md` | −3000 rpm, 2760 (0,01 V), 1000 (0,1 °C) y duty 0–10 000 caben en 16 bits con signo; timeout según P-B35-10 | Aprobado | No |
| P-B35-18 | `/api/v1` y `/ws/v1`; comando ≤100 ms; estado ≤50 ms; telemetría 10 Hz; eventos ≤200 ms | La indisponibilidad del API o de PostgreSQL no altera el control | Aprobado | No |
| P-B35-19 | PostgreSQL central; `config_version`, `config_audit`, `event_log`, `test_run`; migraciones versionadas; respaldo; modo degradado sin escritura | Sustituye a SQLite. La base no está en el camino de control: sin ella el núcleo conserva la configuración validada y el API informa degradación sin permitir aplicar cambios | Aprobado | No |
| P-B35-20 | Registro por prueba; cobertura de requisitos 100 %; ramas reportadas; repetición determinista | La repetición bit a bit solo aplica al entorno virtual; en físico se registran plazo y jitter | Aprobado | No |
| P-B35-21 | Crítica para peligros/protecciones; Alta para configuración/auditoría/comunicaciones críticas; Media para diagnóstico | Sin cambio | Aprobado | No |
| P-B35-22 | Aprobar en un acto P-B35-01–10, 17 y 19 (valores), P-B35-11 (escala) y los mecanismos 12–16, 18 y 20 | Las propuestas 0.1 de 01, 02, 06, 07, 08, 09, 10 y 19 contenían incoherencias demostradas y no deben aprobarse | Aprobado — acto | — |
| P-B35-23 | Hardware físico diferido a B22 | Incluye base temporal del encoder, SOA del puente, C_bus, absorbedor de frenado y clase térmica | Aprobado | B22 |

## 3. Estados seguros aprobados

| ID | Escenario | Estado seguro |
|---|---|---|
| SS-01 | Falla de realimentación | Deshabilitación; velocidad desconocida y parada no confirmada |
| SS-02 | Sobrecorriente | Deshabilitación inmediata y falla latcheada |
| SS-03 | Sobretensión/subtensión | Deshabilitación y espera de bus estable |
| SS-04 | Sobretemperatura | Parada controlada y bloqueo térmico |
| SS-05 | Bloqueo mecánico | Deshabilitación y falla latcheada |
| SS-06 | Pérdida de comunicación | Parada controlada según criticidad |
| SS-07 | Pérdida de alimentación | Deshabilitación; sin reanudación automática |
| SS-08 | Falla interna | Deshabilitación por watchdog y estado seguro |

## 4. Dependencias de B6

Según el plan maestro, B6 es el motor de simulación determinista y depende solo de B2; puede ejecutarse en paralelo con B3–B5. El núcleo genérico no depende de la sintonización PI (P-B35-06), de la selección de encoder (P-B35-02) ni de la topología de potencia (B8/B22): esos valores pertenecen a B7–B10 y B13.

B6 requiere: alcance congelado del kernel (reloj virtual, integración de paso fijo, orden, semilla/hash, modos), contratos `IF-EMU` y autorización de inicio. Los modelos de motor, sensores y potencia (B7–B10) sí dependen de P-B35-01/02 y de la topología; no bloquean B6.

B2–B5 están cerrados documentalmente (DEC-GOB-033). B6 queda **preparado**, con sus dependencias identificadas, y **no autorizado**: su inicio requiere autorización expresa del responsable del proyecto. No se realizan pruebas físicas.

## 5. Cierre

Las condiciones formales se cumplieron el 2026-12-06: valores y escala aprobados, 23 decisiones resueltas, requisitos y criterios aprobados y coherencia documental verificada. El cierre es documental y no autoriza implementación, energización ni pruebas físicas. Se conservan pendientes de hardware (B22), cobertura diagnóstica, PL/SIL, evaluación inicial y residual de riesgos y validación física.

## 6. Resolución documental B22 (propuesta)

B22 contrastó las 23 decisiones con plataformas y componentes comerciales. La resolución detallada, con evidencia y límites, está en `docs/04-modulos/seleccion-componentes-B22.md` §9. El estado es **propuesta para aprobación del propietario**; no modifica la aprobación DEC-GOB-033.

| Grupo | Decisiones | Resultado B22 |
|---|---|---|
| Perfil, motor y control | P-B35-01, 05, 06, 08, 09 | Motor Dunkermotoren GR63x55 24 V; disco de inercia; PI y rampas a recalcular/verificar en B24 |
| Medición y tiempo | P-B35-02, 03, 04 | Encoder 4000 cuentas; captura M/T 80 MHz; ESP32 1 ms; PLC limitado por HSC |
| Protecciones y seguridad | P-B35-07, 11, 12, 13 | VNH5019 + INA240 + ADS8688; comparador de 10 A; relé PNOZ s4; sin PL/SIL |
| Comunicaciones y persistencia | P-B35-10, 14, 15, 16, 17, 18, 19 | Modbus RTU/TCP; NVS/FRAM; DB/memory card; PostgreSQL en PC/gateway |
| Pruebas y prioridades | P-B35-20, 21, 22 | Sin cambio; verificación física en B24/B25/B26 |
| Hardware | P-B35-23 | Atendido por la propuesta B22; **no aprobado**; B23 no iniciado |

## 7. Historial

- 0.1 — 2026-12-06 — B2–B5: 23 decisiones pendientes.
- 0.2 — 2026-12-06 — Corrección técnica: perfil coherente, medición M/T, PI derivado, cuadrantes, umbrales justificados, tiempos de parada, comunicaciones y PostgreSQL; bloqueos de B6 delimitados.
- 1.0 — 2026-12-06 — Aprobación expresa de P-B35-01 a P-B35-23 (DEC-GOB-033); cierre documental B2–B5; B6 preparado y no autorizado.
- 1.1 — 2026-12-06 — B22: resolución documental propuesta de P-B35-01 a P-B35-23 con plataformas y componentes comerciales; sin aprobación, compras ni pruebas.
