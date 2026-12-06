# Decisiones técnicas pendientes B2–B5 — ControlCore

**Versión:** 0.1 · **Estado:** Registro de decisiones pendientes — no constituye aprobación · **Fecha:** 2026-12-06
**Aprobación:** Requiere decisión del responsable del proyecto

## 1. Reglas

1. Ninguna propuesta está aprobada.
2. Aprobar los valores exige B2.5-76; la escala y criterios, B2.5-77.
3. Los 26 candidatos conservan estado **Propuesto** hasta aprobación expresa.
4. Hardware físico: B22. Pruebas físicas: autorización separada (RES-003).

## 2. Conjunto único

| ID | Decisión | Propuesta | Alternativas | Afecta |
|---|---|---|---|---|
| P-B35-01 | Perfil físico | 24 V; 5/10 A; 3000 rpm; R 1,2 Ω; L 4 mH; Ke=Kt 0,07; J 0,0005; B 5e-5; TL 0,1 N·m; Rth 2,5; Cth 80 | A. 24 V/5 A; B. 48 V/10 A; C. hoja de datos | RF-005–019; RNF-001 |
| P-B35-02 | Medición y sensores | Encoder 1000 CPR; conteo 1 ms ≥300 rpm; periodo <300 rpm; obsoleto 20 ms; ADC 12 bits | A. híbrida; B. ventana 10 ms; C. encoder 2500 CPR | RF-011–013 |
| P-B35-03 | Integración | RK4 100 µs; control 1 ms; h ≤ min(τe,τm)/10; convergencia 1e-6; balance 1e-3; hash SHA-256; semilla 64 bits | A. RK4 100 µs; B. Euler 50 µs; C. adaptativo | RNF-001; RNF-005 |
| P-B35-04 | Periodos y filtros | Control/protección 1 ms; supervisión 10 ms; config/telemetría 100 ms; watchdog 10 ms; filtro 20 Hz; PWM 20 kHz/0,01 % | A. propuesta; B. 500 µs/40 Hz; C. 2 ms/10 Hz | RF-009–011; RNF-001 |
| P-B35-05 | Velocidad y rampas | ±3000 rpm; 1 rpm; 100–6000 rpm/s; defecto 1000 rpm/s | A. propuesta; B. ±1500 rpm; C. rampas más agresivas | RF-005–007 |
| P-B35-06 | PI y estabilidad | Kp 0,05–0,30 duty/(rad/s); Ki 0,5–3,0 duty/rad; salida 0–1; anti-windup; saturación 200 ms; MF ≥45°; MG ≥6 dB; sobreimpulso ≤10 %; error ≤1 %; establecimiento ≤2 s | A. PI propuesto; B. más conservador; C. compensación adicional | RF-009/010; RNF-001 |
| P-B35-07 | Umbrales de protección | OC 5,5 A/100 ms, 7,5 A/100 ms, 10 A/5 ms; OV 27,6 V/10 ms; UV 20,4 V/50 ms; motor 100/115 °C; potencia 80/95 °C; histéresis 2 % | A. propuesta; B. más conservador; C. hoja de datos | RF-015/016/019 |
| P-B35-08 | Fin de parada | <30 rpm y potencia deshabilitada; 500 ms normal; 200 ms protección | A. propuesta; B. <10 rpm; C. solo estado de potencia | RF-003/004 |
| P-B35-09 | Bloqueo/carga/aceleración/inversión | Bloqueo <5 % ref o <50 rpm y >6 A/500 ms; pérdida <20 % corriente y >110 % ref/200 ms; aceleración >1,5×+500 rpm/s/100 ms; inversión >50 rpm/100 ms | A. combinada; B. solo corriente; C. solo velocidad | RF-017/018 |
| P-B35-10 | Comunicaciones | Timeout 100 ms; 3 reintentos; obsoleto 200 ms; heartbeat 50 ms | A. 100/200 ms; B. 50/100 ms; C. 500/1000 ms | RF-014 |
| P-B35-11 | Escala de riesgos | Matriz 4×4; S1–S4 × P1–P4; S4 no aceptable; S3/P3+ no aceptable sin reducción; residual justificado y aprobado | A. 4×4; B. 5×5; C. cualitativa | RES-001/002/004 |
| P-B35-12 | Estados seguros | SS-01 a SS-08 de la sección 3 | A. diferenciada; B. deshabilitación universal; C. parada controlada universal | RF-001/003/012–022 |
| P-B35-13 | Independencia de protecciones | Parada de emergencia, sobrecorriente y habilitación por hardware; software no es barrera única | A. hardware + habilitación; B. solo software; C. relé/STO certificado | RF-015/019; RNF-005; RES-001/007 |
| P-B35-14 | Configuración | SHA-256; dos ranuras; escritura atómica; esquema versionado; validación y reversión | A. SHA-256 + doble ranura; B. CRC-32; C. ranura única | RF-023/024; RNF-002 |
| P-B35-15 | Permisos y retención | Operador/Técnico/Admin; eventos 90 días; fallas y auditoría 1 año | A. propuesta; B. 1 año uniforme; C. configurable | RF-025–027; RNF-003/004 |
| P-B35-16 | Autenticación | Credenciales locales + token con expiración; bloqueo por intentos | A. local + token; B. cuentas del SO; C. certificados | RNF-004 |
| P-B35-17 | Modbus RTU | 115 200 8E1; esclavo 1; CRC-16; 0x03/0x04/0x06/0x10; mapa de `interfaces-comunicaciones.md` | A. 115 200 8E1; B. 19 200 8E1; C. Modbus TCP | RF-014 |
| P-B35-18 | API local | `/api/v1` y `/ws/v1`; comando ≤100 ms; estado ≤50 ms; telemetría 10 Hz; eventos ≤200 ms | A. propuesta; B. 20 Hz; C. solo REST | RF-002/027 |
| P-B35-19 | Persistencia | SQLite; `config_version`, `config_audit`, `event_log`, `test_run`; migración y respaldo | A. esquema propuesto; B. JSON; C. cliente-servidor | RF-023–027; RNF-002/003 |
| P-B35-20 | Evidencia y cobertura | Registro por prueba; cobertura de requisitos 100 %; ramas reportadas; repetición determinista | A. requisito + ramas; B. umbral de líneas; C. solo aceptación | RES-005; RNF-001–005 |
| P-B35-21 | Prioridad | Crítica para peligros/protecciones; Alta para configuración/auditoría/comunicaciones críticas; Media para diagnóstico | A. por riesgo; B. por facilidad; C. uniforme | Todos |
| P-B35-22 | Aprobación de valores | Aprobar en un acto P-B35-01–10, 17 y 19; escala P-B35-11; mecanismos 12–16, 18 y 20 | — | Todos |
| P-B35-23 | Hardware físico | Diferir a B22 | — | RF-015–019 |

## 3. Estados seguros propuestos

| ID | Escenario | Estado seguro |
|---|---|---|
| SS-01 | Falla de realimentación | Parada controlada y deshabilitación |
| SS-02 | Sobrecorriente | Deshabilitación inmediata y falla latcheada |
| SS-03 | Sobretensión/subtensión | Deshabilitación y espera de bus estable |
| SS-04 | Sobretemperatura | Parada controlada y bloqueo térmico |
| SS-05 | Bloqueo mecánico | Deshabilitación y falla latcheada |
| SS-06 | Pérdida de comunicación | Parada controlada según criticidad |
| SS-07 | Pérdida de alimentación | Deshabilitación; sin reanudación automática |
| SS-08 | Falla interna | Deshabilitación por watchdog y estado seguro |

## 4. Cierre

B2–B5 cierran cuando el responsable apruebe las propuestas, los valores y la escala, y se resuelvan los 26 candidatos y los pendientes de los 13 aprobados. Sin implementación ni pruebas físicas.

## 5. Historial

- 0.1 — 2026-12-06 — B2–B5: 23 decisiones pendientes.
