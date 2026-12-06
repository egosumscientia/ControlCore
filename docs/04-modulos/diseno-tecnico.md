# Diseño técnico — ControlCore

**Versión:** 0.1 · **Estado:** Propuesta · **Fase:** B4 · **Fecha:** 2026-12-06 · **Aprobación:** Pendiente
**Decisiones:** ADR-003; ADR-004; ADR-005; ADR-006

## 1. Perfil de referencia

Valores propuestos, no aprobados, no límites industriales.

| Parámetro | Valor |
|---|---:|
| `V_nom` / `I_n` / `I_pk` | 24 V / 5 A / 10 A |
| `R` / `L` | 1,2 Ω / 4 mH (`τ_e` 3,3 ms) |
| `K_e` / `K_t` | 0,07 / 0,07 |
| `J` / `B` | 0,0005 kg·m² / 5×10⁻⁵ (`τ_m` 10 s) |
| `T_L` | 0,1 N·m |
| `R_th` / `C_th` | 2,5 K/W / 80 J/K (`τ_th` 200 s) |
| Encoder | 1000 CPR |
| PWM / ADC | 20 kHz / 12 bits |

```text
L di/dt = u - R i - K_e ω
J dω/dt = K_t i - B ω - T_L
C_th dT/dt = R i² + P_sw - (T - T_amb)/R_th
```

## 2. Integración y planificación

RK4 de paso fijo: 100 µs eléctrico, 1 ms control; estabilidad `h ≤ min(τ_e,τ_m)/10`; convergencia 1e-6; balance energético 1e-3 en 60 s; SHA-256 de estado cada 1 s; semilla 64 bits. Identidad bit a bit en misma compilación/plataforma; equivalencia entre plataformas con tolerancia.

Tareas: integración 100 µs; control, medición y protecciones 1 ms; supervisión 10 ms; configuración y telemetría 100 ms; watchdog 10 ms.

## 3. Control

| Parámetro | Propuesta |
|---|---|
| Referencia | −3000 a +3000 rpm; 1 rpm |
| Rampas | 100–6000 rpm/s; defecto 1000 |
| `K_p` / `K_i` | 0,05–0,30 duty/(rad/s) / 0,5–3,0 duty/rad |
| Salida / anti-windup | 0–1 / recálculo hacia atrás |
| Saturación persistente | 200 ms |
| Filtro | Butterworth 2.º orden, 20 Hz |
| Estabilidad | MF ≥45°; MG ≥6 dB; sobreimpulso ≤10 %; error ≤1 %; establecimiento ≤2 s tras rampa |

Velocidad: conteo en 1 ms ≥300 rpm; periodo entre flancos <300 rpm; obsoleto 20 ms.

## 4. Estados y habilitación

`BOOT → SELF_TEST → DISABLED → READY → ENABLED → RUNNING → STOPPING → READY/DISABLED`; `FAULT → RECOVERY`.

Habilitación: `READY`; configuración íntegra; sensores válidos; protecciones sin falla; cadena verificada; autorización; sin discrepancia solicitada/emitida/efectiva.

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
| Bloqueo | <5 % ref o <50 rpm y >6 A | 500 ms | Parada |
| Pérdida de carga | <20 % corriente y >110 % ref | 200 ms | Parada |
| Aceleración | >1,5× comando + 500 rpm/s | 100 ms | Parada |
| Inversión | signo opuesto, >50 rpm | 100 ms | Parada |
| Pérdida de realimentación | sin muestra válida | 20 ms | Parada controlada |
| Fin de parada | <30 rpm y potencia deshabilitada | 500/200 ms | Confirmación/falla |

Histéresis 2 %. Valores P-B35-07 a P-B35-09, no aprobados.

## 6. Alimentación, configuración y registro

Pérdida: detectar <20,4 V en 10 ms; deshabilitar y latchear; recuperar con 500 ms de bus estable; sin reanudación automática.

Configuración: SHA-256; dos ranuras; escritura atómica; esquema versionado; validación; aplicación en estado permitido; verificación; reversión. Criticidad: C1 seguridad, C2 proceso, C3 sintonía.

Registro: identificador, tiempo, tipo, severidad, origen, código, contexto, correlación e integridad. Retención propuesta: operativos 90 días; fallas y auditoría 1 año.

## 7. Fallas

F-01 encoder; F-02 ruido; F-03 subtensión; F-04 sobretensión; F-05 sobrecorriente; F-06 cortocircuito; F-07 circuito abierto; F-08 bloqueo; F-09 pérdida de carga; F-10 timeout; F-11 corrupción; F-12 pérdida de alimentación.

## 8. Trazabilidad

Modelo/potencia: RF-005–RF-018. PI: RF-009/010; RNF-001. Medición: RF-011–013. Estados: RF-001–004; RF-022. Protecciones: RF-003; RF-012–021. Configuración/auditoría: RF-023–027; RNF-002–004. Comunicaciones/pruebas: RF-014; RES-005; RNF-005.

## 9. Pendientes

P-B35-01 a P-B35-10 y P-B35-13 a P-B35-20. Sin implementación ni pruebas.

## 10. Historial

- 0.1 — 2026-12-06 — B4.
