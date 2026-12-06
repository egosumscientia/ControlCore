# Criterios de aceptación — ControlCore

**Versión:** 1.0 · **Estado:** Aprobado — línea base de criterios de aceptación · **Fase:** B5 · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033
**Decisiones:** ADR-007; ADR-008; P-B35-01 a P-B35-23

## 1. Reglas

Criterios aprobados por DEC-GOB-033. Los valores son parámetros del banco virtual configurable y su justificación está en `docs/06-decisiones/decisiones-tecnicas-pendientes.md` y `docs/04-modulos/diseno-tecnico.md`. La persistencia central es PostgreSQL (P-B35-19), fuera del ciclo de control; el controlador conserva autonomía y opera sin base de datos. Las protecciones críticas son independientes (P-B35-13) y ninguna parada se confirma sin realimentación válida. La aprobación documental no sustituye la verificación ni la validación física.

## 2. Consolidación técnica de los seis requisitos aprobados

| Requisito | Criterio aprobado | Verificación |
|---|---|---|
| RF-001 | Siete condiciones de habilitación; confirmación ≤100 ms; respuesta por escenario | Prueba e inspección |
| RF-002 | Ejecución ≤100 ms; confirmación ≤200 ms; arbitraje; retención 90 días | Comandos válidos/inválidos |
| RF-022 | Restablecimiento en `DISABLED` con falla eliminada, condiciones y autorización | Prueba e inspección |
| RF-023 | SHA-256; dos ranuras; escritura atómica; reversión | Corrupción inducida |
| RF-024 | Recuperación desde ranura válida; sin respaldo, habilitación impedida | Prueba con/sin respaldo |
| RF-026 | Campos completos; append-only; integridad; acceso por rol; retención 1 año | Inspección |
| RES-001 | Matriz 4×4 de P-B35-11; evaluación inicial y residual | Inspección |
| RES-002 | Jerarquía de reducción; residual justificado | Inspección |
| RES-003 | Procedimiento, interrupción y autorización | Inspección |
| RES-004 | Declaración solo con evidencia y autoridad | Inspección |
| RES-005 | Registro estructurado y trazable | Inspección |
| RES-006 | Todo valor trazable a análisis/decisión/fuente | Inspección |
| RES-007 | Banco completo cubierto por el análisis | Inspección |

## 3. Criterios de los 26 requisitos restantes

| Requisito | Criterio aprobado | Verificación |
|---|---|---|
| RF-003 | Tres paradas distinguibles; tiempo = ω0/α + confirmación; sin confirmación temporal sin realimentación; protección > controlada > normal | Prueba/inspección |
| RF-004 | <30 rpm y potencia deshabilitada; 500/200 ms solo con realimentación válida; sin ella parada no confirmada (1,44–2,97 s) | Prueba |
| RF-005 | Desaceleración 100–6000 rpm/s; 1000 rpm/s motórica (T_em +0,063); 6000 devuelve 7,55 J y exige absorbedor; desviación ≤10 % | Registro |
| RF-006 | Aceleración 100–6000 rpm/s (6000 solo hasta ~2540 rpm); desviación ≤10 %; corriente ≤7,5 A | Registro |
| RF-007 | ±3000 rpm; 1 rpm; fuera de rango rechazada; rampa | Prueba |
| RF-008 | Transición solo con realimentación válida; salto ≤0,05 duty/ciclo | Prueba |
| RF-009 | Kp 0,0150; Ki 0,0785; ωc 33,3 rad/s; recálculo si cambian R, Kt, Ke o B | Análisis/prueba |
| RF-010 | Salida ±1 con signo; anti-windup; saturación reportada a 200 ms | Prueba |
| RF-011 | Error ≤0,01 %·n; estados sin flancos/bajo resolución/obsoleto/falla; 0 rpm solo con evidencia eléctrica; filtro 20 Hz; ±3300 rpm | Prueba |
| RF-012 | Pérdida detectada en 20 ms; deshabilitación; velocidad desconocida y parada no confirmada (SS-01) | Simulación/prueba |
| RF-013 | Desconexión, rango, incoherencia y obsolescencia detectados | Prueba |
| RF-014 | Timeout 50 ms; 3 intentos (150 ms); obsoleto 200 ms; respuesta por criticidad | Prueba |
| RF-015 | OC 7,5 A/100 ms e instantánea 10 A/5 ms; OV 27,6 V/10 ms; UV 20,4 V/50 ms; histéresis 2 %; tiempos justificados por SOA del puente (B22) | Análisis/prueba |
| RF-016 | Aviso/disparo 100/115 °C motor y 80/95 °C potencia | Análisis/prueba |
| RF-017 | Bloqueo y pérdida de carga discriminados (P-B35-09) | Simulación/prueba |
| RF-018 | Aceleración e inversión detectadas en 100 ms | Simulación/prueba |
| RF-019 | Fallas de potencia observables detectadas; cobertura documentada | Análisis/fallas |
| RF-020 | Watchdog 10 ms; sobrecarga detectada; estado seguro | Análisis/simulación |
| RF-021 | Pérdida detectada en 10 ms; recuperación con 500 ms estable; sin reanudación | Simulación/prueba |
| RF-025 | Matriz C1/C2/C3; C1/C2 sin cambio en operación; C3 autorizado | Inspección/prueba |
| RF-027 | Campos completos y reconstruibles; retención definida | Inspección |
| RNF-001 | MF ≥45° (60,6°); MG ≥6 dB (10,88 dB); sobreimpulso ≤10 % (4,97 %); establecimiento ≤2 s (0,081 s); error estacionario ≤1 % (0,000 %) | Análisis/prueba |
| RNF-002 | Corrupción detectada; recuperación ≤5 s; sin habilitación sin condiciones | Prueba |
| RNF-003 | Registros completos, ordenados, atribuibles e íntegros | Inspección |
| RNF-004 | Solo roles autorizados cambian parámetros críticos; rechazos registrados | Prueba |
| RNF-005 | Fallas internas detectadas; watchdog 10 ms; protección disponible o estado seguro | Análisis/simulación |

Condiciones de verificación: escalón de +100 rpm sobre 1000 rpm, TL = 0,1 N·m y banda de establecimiento del 2 %. El error en régimen permanente es nulo; en rampa es a/ω_c (30 rpm a 1000 rpm/s). Los valores entre paréntesis son resultados nominales del entorno virtual; la validación industrial queda pendiente (B22/B24).

## 4. Estado

Los 39 criterios (27 RF, 5 RNF, 7 RES) están aprobados. Los 14 requisitos SR se rigen por los criterios de SR-001 a SR-014 y las condiciones de `requisitos-seguridad.md`. No se ha ejecutado ninguna prueba; no existe evidencia de verificación ni validación física.

Se conservan como pendientes: selección de hardware y hojas de datos (B22), cobertura diagnóstica, atribución PL/SIL, evaluación inicial y residual de riesgos y validación física (B22–B27). La aprobación no autoriza energización ni pruebas físicas.

## 5. Historial

- 0.1 — 2026-12-06 — B5.
- 0.2 — 2026-12-06 — Criterios coherentes con P-B35-01/02/06/08/09/19 y PostgreSQL.
- 0.3 — 2026-12-06 — Sincronización con el diseño vigente: Kp/Ki 0,0150/0,0785, ωc 33,3 rad/s; resultados 60,6°/10,88 dB/4,97 %/0,081 s/0,000 %. Se retiran de la redacción vigente 0,0194/0,1015, 16,8 % y 23 rpm; permanecen en el historial.
- 1.0 — 2026-12-06 — Aprobación de los criterios y consolidación técnica de RF-001, RF-002, RF-022, RF-023, RF-024 y RF-026 (DEC-GOB-033); pendientes de hardware, cobertura diagnóstica, PL/SIL y validación física conservados.
