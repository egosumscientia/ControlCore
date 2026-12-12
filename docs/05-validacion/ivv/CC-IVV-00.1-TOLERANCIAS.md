# CC-IVV-00.1 — Tolerancias por experimento

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Asignación de tolerancias, normalización, convergencia e incertidumbre

**Versión:** 0.1

**Estado:** Completado documentalmente — pendiente de aprobación

**Línea base documental:** `c9e9f312d2b2ef53e5954a5ee20c8a4f7132fc1c`

**Fecha:** 2026-12-12

---

## 1. Regla de aceptación

Para una magnitud escalar:

`|e| ≤ atol + rtol·|ref|`, con `E = |e| / (atol + rtol·|ref|) ≤ 1`

Para una serie temporal se exige simultáneamente:

- `NRMS = ||e||₂ / ||ref||₂ ≤ ε_N`.
- `max|e| ≤ atol + rtol·max|ref|`.
- Error de fase o retardo declarado cuando la forma de onda sea relevante.

`atol` tiene la unidad de la magnitud; `rtol` es adimensional. No se usa solo el
error relativo cerca de cero. La aceptación usa banda de guarda:
`|e| + U ≤ atol + rtol·|ref|`, con `U = k·u_c` y `k=2` salvo que se declare otra
cobertura.

## 2. Perfiles de tolerancia

| Perfil | Uso | atol | rtol | Normalización | Convergencia | Incertidumbre |
| --- | --- | --- | --- | --- | --- | --- |
| P1 | Identidad algebraica exacta | 1e-12 (unidad) | 1e-12 | `max(abs(e))` | No aplica | No aplica |
| P2 | Alta precisión | 1e-30 (unidad) | 1e-30 | `max(abs(e))` | No aplica | No aplica |
| P3 | EDO suave | 1e-9 (unidad) | 1e-7 | NRMS + pico | 3 niveles; `p=4±0,2` | `u_num + round-off` |
| P4 | Modelo físico continuo | 1e-3 (unidad) | 1e-2 | NRMS 3 % + pico | 3 niveles; razón estable | `k=2`; parámetros y modelo |
| P5 | Conmutado o promediado | 5e-3 (unidad) | 5e-2 | NRMS 10 % + pico; energía 0,5 % | 3 niveles; eventos resueltos | `k=2`; rizado y dead time |
| P6 | Control y estabilidad | 0,5° o 0,02 | 2e-2 | `max(abs(e))` o NRMS | 3 niveles; retardo estable | `k=2`; discretización |
| P7 | Optimización | 1e-6 (unidad) | 1e-6 | `max(abs(e))` + KKT | 3 niveles; KKT estable | `k=2`; solver |
| P8 | Estadística y energía | 0 | 1e-9 | exacta o relativa | No aplica | GUM o Monte Carlo |
| P9 | Protocolo | 0 | 0 | byte a byte | No aplica | No aplica |
| P10 | Integridad | 0 | 0 | SHA-256 exacto | No aplica | No aplica |
| P11 | Geometría y UI | 1e-9 (unidad) o 1 px | 0 | exacta o 1 px | No aplica | No aplica |
| P12 | Contrato y software | 0 | 0 | pass/fail y cobertura | No aplica | No aplica |
| P13 | Documentación | 0 | 0 | 100 % de filas | No aplica | No aplica |

Los valores son límites de perfil; cada experimento puede endurecerlos, no
relajarlos. Un cambio requiere nueva versión y aprobación.

Correspondencia con las clases del protocolo:

| Perfil | Clase | Perfil | Clase |
| --- | --- | --- | --- |
| P1, P2 | TA | P8 | TS |
| P3 | TN | P9 | TW |
| P4 | TP-B | P10 | TI |
| P5 | TP-C | P11 | TG |
| P6 | TC | P12 | TX (contrato) |
| P7 | TO | P13 | TX (documentación) |

## 3. Asignación por experimento

| ID | Perfil | atol | rtol | Normalización | Convergencia | Incertidumbre |
| --- | --- | --- | --- | --- | --- | --- |
| IVV-01-01 | P2 | 1e-30 | 1e-30 | `max(abs(e))` | No aplica | No aplica |
| IVV-01-02 | P2 | 1e-30 | 1e-30 | `max(abs(e))` | No aplica | No aplica |
| IVV-01-03 | P13 | 0 | 0 | 100 % filas | No aplica | No aplica |
| IVV-01-04 | P11 | 1e-9 mm / 0,001° | 0 | exacta | No aplica | No aplica |
| IVV-01-05 | P10 | 0 | 0 | SHA-256 | No aplica | No aplica |
| IVV-02-01 | P3 | 1e-9 | 1e-7 | NRMS + pico | 3 niveles; p=4±0,2 | u_num + round-off |
| IVV-02-02 | P3 | 1e-9 | 1e-7 | NRMS + pico | 3 niveles; paso estable | u_num + round-off |
| IVV-02-03 | P4 | 1e-3 | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-02-04 | P2 | 1e-30 | 1e-30 | `max(abs(e))` | No aplica | No aplica |
| IVV-02-05 | P7 | 1e-6 | 1e-6 | `max(abs(e))` + KKT | 3 niveles | k=2 |
| IVV-03-01 | P5 | 5e-3 V/A | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-03-02 | P5 | 5e-3 V | 5e-2 | NRMS 10 %; energía 0,5 % | 3 niveles | k=2 |
| IVV-03-03 | P5 | 5e-3 V/A | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-03-04 | P5 | 5e-3 V/A | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-03-05 | P5 | 5e-3 W | 5e-2 | energía 0,5 % | 3 niveles | k=2 |
| IVV-04-01 | P4 | 1e-3 N·m / rad/s | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-04-02 | P4 | 1e-3 N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-04-03 | P4 | 1e-3 N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-04-04 | P4 | 0,5 K | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-04-05 | P4 | 1e-3 rad/s | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-05-01 | P4 | 1e-3 A / N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-05-02 | P5 | 5e-3 A / N·m | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-05-03 | P4 | 1e-3 A / N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-05-04 | P4 | 1e-3 A / N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-05-05 | P4 | 1e-3 A / N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-05-06 | P5 | 5e-3 A / N·m | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-05-07 | P5 | 5e-3 Wb / N·m | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-06-01 | P5 | 5e-3 N·m | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-06-02 | P4 | 1 punto porcentual | 1e-2 | relativa | 3 niveles | k=2 |
| IVV-06-03 | P4 | 1e-3 (unidad) | 1e-2 | relativa | 3 niveles | k=2 |
| IVV-06-04 | P4 | 1e-3 (unidad) | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-07-01 | P5 | 5e-3 V/A | 5e-2 | NRMS 10 %; espectro | 3 niveles | k=2 |
| IVV-07-02 | P5 | 5e-3 V/A | 5e-2 | firma de falla | 3 niveles | k=2 |
| IVV-07-03 | P5 | 5e-3 V/J | 5e-2 | energía 0,5 % | 3 niveles | k=2 |
| IVV-07-04 | P5 | 5e-3 V | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-08-01 | P5 | 5e-3 | 5e-2 | THD/fundamental | 3 niveles | k=2 |
| IVV-08-02 | P5 | 5e-3 A / N·m | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-08-03 | P5 | 5e-3 A / N·m | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-08-04 | P5 | 5e-3 V/A | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-09-01 | P4 | 1e-3 (unidad) | 1e-2 | región factible | 3 niveles | k=2 |
| IVV-09-02 | P7 | 1e-6 | 1e-6 | KKT + `max(abs(e))` | 3 niveles | k=2 |
| IVV-09-03 | P4 | 1e-3 (unidad) | 1e-2 | relativa | 3 niveles | k=2 |
| IVV-09-04 | P4 | 1e-3 (unidad) | 1e-2 | relativa | 3 niveles | k=2 |
| IVV-10-01 | P6 | 0,5° | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-10-02 | P6 | 0,5° | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-10-03 | P8 | 0 | 1e-9 | residuo/relativa | No aplica | GUM/MC |
| IVV-10-04 | P6 | 1 punto porcentual | 2e-2 | NRMS | 3 niveles | k=2 |
| IVV-10-05 | P6 | 0,02 | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-11-01 | P4 | 1e-3 A / N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-11-02 | P4 | 1e-3 rad/s / N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-11-03 | P4 | 1e-3 A / N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-11-04 | P6 | 1e-3 A | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-11-05 | P4 | 1e-3 rad | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-11-06 | P4 | 1e-3 A / N·m | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-12-01 | P7 | 1e-6 | 1e-6 | KKT + `max(abs(e))` | 3 niveles | k=2 |
| IVV-12-02 | P7 | 1e-6 | 1e-6 | KKT + restricción | 3 niveles | k=2 |
| IVV-12-03 | P4 | 1e-3 (unidad) | 1e-2 | relativa | 3 niveles | k=2 |
| IVV-13-01 | P6 | 0,02 | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-13-02 | P6 | 0,02 | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-13-03 | P6 | 0,02 | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-13-04 | P6 | 0,02 | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-14-01 | P6 | 0,5° | 2e-2 | `max(abs(e))` | 3 niveles | k=2 |
| IVV-14-02 | P8 | 0 | 1e-9 | cuantiles/cobertura | No aplica | GUM/MC |
| IVV-14-03 | P6 | 0,5° | 2e-2 | NRMS | 3 niveles | k=2 |
| IVV-14-04 | P6 | 0,02 | 2e-2 | NRMS | 3 niveles | k=2 |
| IVV-15-01 | P4 | 1e-3 (unidad) | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-15-02 | P5 | 5e-3 (unidad) | 5e-2 | energía 0,5 % | 3 niveles | k=2 |
| IVV-15-03 | P5 | 5e-3 (unidad) | 5e-2 | NRMS 10 % | 3 niveles | k=2 |
| IVV-15-04 | P5 | 5e-3 V/J | 5e-2 | energía 0,5 % | 3 niveles | k=2 |
| IVV-16-01 | P12 | 0 | 0 | pass/fail | No aplica | No aplica |
| IVV-16-02 | P12 | 0 | 0 | pass/fail | No aplica | No aplica |
| IVV-16-03 | P12 | 0 | 0 | 50/50 | No aplica | No aplica |
| IVV-16-04 | P12 | 0 | 0 | pass/fail | No aplica | No aplica |
| IVV-16-05 | P12 | 0 | 0 | pass/fail | No aplica | No aplica |
| IVV-16-06 | P9 | 0 | 0 | byte a byte | No aplica | No aplica |
| IVV-17-01 | P4 | 1e-3 (unidad) | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-17-02 | P4 | 1e-3 (unidad) | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-17-03 | P4 | 1e-3 (unidad) | 1e-2 | NRMS 3 % | 3 niveles | k=2 |
| IVV-17-04 | P4 | 1e-3 (unidad) | 1e-2 | márgenes | 3 niveles | k=2 |
| IVV-17-05 | P8 | 0 | 1e-9 | Jacobiano/RSS | No aplica | GUM/MC |
| IVV-17-06 | P12 | 0 | 0 | cobertura/determinismo | No aplica | No aplica |
| IVV-18-01 | P10 | 0 | 0 | SHA-256 | No aplica | No aplica |
| IVV-18-02 | P8 | 0 | 1e-9 | p95/throughput | No aplica | GUM/MC |
| IVV-18-03 | P8 | 0 | 1e-9 | RSS/allocs | No aplica | GUM/MC |
| IVV-18-04 | P2 | 1e-30 | 1e-30 | `max(abs(e))` | No aplica | No aplica |
| IVV-18-05 | P10 | 0 | 0 | SHA-256 | No aplica | No aplica |
| IVV-18-06 | P12 | 0 | 0 | pass/fail | No aplica | No aplica |
| IVV-19-01 | P13 | 0 | 0 | 100 % filas | No aplica | No aplica |
| IVV-19-02 | P13 | 0 | 0 | 100 % NC | No aplica | No aplica |
| IVV-19-03 | P13 | 0 | 0 | 100 % afirmaciones | No aplica | No aplica |
| IVV-19-04 | P13 | 0 | 0 | aprobación | No aplica | No aplica |

## 4. Justificación de los perfiles

- **P1/P2:** la identidad algebraica no tiene error de modelo; el límite refleja
  el redondeo de doble precisión y, en P2, la precisión arbitraria de mpmath.
- **P3:** el error de RK4 es `O(h⁴)`; se exige orden observado 4 ± 0,2 y error
  en el paso más fino. La incertidumbre incluye error de truncación y redondeo.
- **P4:** la diferencia entre formulaciones físicas independientes se acota al
  1 % en régimen y 3 % NRMS en transitorio; la banda se justifica por
  formulación, saturación y parámetros, no por tolerancia arbitraria.
- **P5:** el modelo promediado no reproduce rizado, dead time ni eventos; la
  banda del 5 % y el residual energético del 0,5 % se fijan por el estudio de
  convergencia y se registran por caso.
- **P6:** los márgenes y métricas de control son sensibles a discretización y
  retardo; 2 % o 0,5° es el límite de la comparación lineal.
- **P7:** KKT y violación de restricciones son criterios de optimalidad; 1e-6
  refleja la precisión del solver y de la aritmética.
- **P8:** los estadísticos y la energía se comparan con definiciones canónicas;
  la incertidumbre se propaga con GUM o Monte Carlo. Se apoyan en `MT-JCGM100` y
  `MT-JCGM101` (autorizadas); el texto de JCGM 101 no se ha consultado todavía.
- **P9/P10:** protocolos e integridad son contractuales; no admiten banda.
- **P11:** la geometría se cuantiza en mm y 0,001°; la UI admite 1 px.
- **P12/P13:** contratos y documentación se verifican por cobertura y
  pass/fail, no por error numérico.

## 5. Regla de no modificación

El valor concreto se fija antes de ejecutar. Si se descubre que es incorrecto, se
crea una nueva versión del protocolo y se conserva el resultado original. No se
relaja una tolerancia para obtener conformidad.
