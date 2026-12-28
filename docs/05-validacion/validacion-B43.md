# Validación B43 — Aplicaciones industriales

**Fecha:** 2026-12-06 · **Estado:** B43.1–B43.5 completados técnicamente; pendiente de aceptación formal

## B43.1 — Catálogo, contratos y leyes de carga

**Implementación:** `api/application_engine.py`, contrato `controlcore.application/1`, servicio y rutas `/api/v1/engineering/applications`.

- Ocho tipos aprobados con esquema propio y unidades obligatorias: transportador, bomba, ventilador, compresor, elevación, posicionamiento, bobinado y multieje.
- Cada parámetro exige valor decimal, unidad, clase y fuente; un parámetro ausente impide validar.
- Ley de carga determinista por tipo, con referencia de fórmula y rango de velocidad.
- Vínculo de simulación con modelo, escenario, semilla y dominio de reloj; un escenario simulado sin semilla se rechaza.
- Envolvente declarada que no sustituye B15/B22; vínculo obligatorio a proyecto, instalación y equipo existentes.
- Tipos no aprobados y parámetros inválidos se rechazan con códigos propios.

**Pruebas:** `api/tests/test_engineering_applications.py` — 2 pruebas superadas (contrato, catálogo, tipo no admitido, parámetro ausente, semilla ausente).

**Límites:** sin PostgreSQL real; sin UI; modelos declarativos, no medidos; sin aptitud física.

## B43.2 — Transportadores, bombas y ventiladores

- Transportador: masa, fricción, inclinación, radio de polea, relación y eficiencia; par constante más componente gravitatoria.
- Bomba y ventilador: leyes de afinidad `Q∝n`, `H∝n²`, `P∝n³`; límite de similitud declarado por la envolvente.
- Evaluación determinista en el punto de operación y en velocidades intermedias.

**Pruebas:** 2 pruebas nuevas (4 acumuladas) — referencia de transportador 2,724069 N·m y 54,481389 W (potencia en eje del motor), afinidad de bomba con reducción a 1/8 de potencia a mitad de velocidad, ventilador nominal y presupuesto de simulación.
**Presupuesto:** validación de aplicación por debajo de 100 ms; 10.000 pasos por debajo de 1 s, equivalente a menos de 100 µs por paso en la prueba local.

**Límites:** no se modela termodinámica ni pérdidas no declaradas; sin PostgreSQL real; sin UI.

## B43.3 — Compresores, elevación y posicionamiento

- Compresor: modelo funcional declarado `P = Q(ω)·Δp(ω)/η`; desplazamiento positivo con `Q∝ω` y `Δp` constante, centrífugo con `Q∝ω` y `Δp∝ω²`. No se implementa termodinámica no aprobada; las suposiciones de trabajo de flujo se publican con el resultado.
- Elevación: par gravitatorio con masa, contrapeso, gravedad y radio; freno declarado y validado como parámetro.
- Posicionamiento: perfil declarado con inercia, aceleración, fricción, carrera, precisión y dwell. La aceleración lineal se convierte a angular con `drive_radius_m` o se declara directamente con `angular_acceleration_rad_s2`.
- Rechazo de presión de descarga inferior a aspiración.

**Pruebas:** 1 prueba nueva (5 acumuladas) — compresor 2.857,14 W / 28,5714 N·m, elevación 39,2266 N·m / 196,133 W, posicionamiento 0,6 N·m / 3,0 W y rechazo de presión inválida.

**Actualización IV-A (2026-12-07):** F01 se corrigió con `T = J_m·a/r + T_f`; el valor previo 0,22 N·m usaba `J·a` con unidades incompatibles. F02 y F16 corregidos en multieje. Detalle y evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-a`.

**Límites:** modelos funcionales declarados, no modelos termodinámicos ni mecánicos validados.

## B43.4 — Bobinado, multieje, integración y validación B43

- Bobinado con tensión y radio variable dentro del rango declarado; el radio se ajusta por velocidad de línea y se acota al rango.
- Multieje con al menos dos ejes, tolerancia de sincronización, rigidez de acoplamiento y límites por eje.
- Simulación determinista de la ley de carga con integración mecánica de primer orden, hash de traza y `data_class=simulado`.
- UI de aplicaciones integrada en «Ingeniería», con selección de tipo, parámetros declarados, creación, evaluación, simulación y listado.

**Pruebas:** 1 prueba nueva de API (6 acumuladas), prueba de componente/build. Bobinado 1,0 N·m a 20 rad/s y 0,5 N·m a 100 rad/s; multieje 2,0 N·m; simulación reproducible; rechazo de multieje con un solo eje.

**Límites:** el modelo de simulación es una integración mecánica de prueba, no un modelo B7/B9 validado; sin PostgreSQL real; sin actividades físicas. B43 completado técnicamente y pendiente de aceptación formal.

## B43.5 — Consolidación multieje (C02 / REQ-B43-008)

**Implementación:** `api/application_engine.py` — `simulate_multiaxis_core`; `include/controlcore/api/multi_axis_runtime.hpp`; UI `ui/src/engineering/ApplicationPanel.tsx`; publicación B39 en `ui/src/App.tsx`.

- Parametrización gráfica por eje: inercia, velocidad y par máximos, relación y desfase.
- Relaciones cinemáticas explícitas `rigid_gearing`/`flexible_coupling` con ratio, desfase, rigidez y amortiguamiento.
- Acoplamiento dinámico aplicado como par externo por eje antes de cada slice de 1 ms; no sustituye B15/B16 de cada eje.
- Perturbaciones de par, fallas inyectadas, límite de seguimiento, tolerancia de sincronización y watchdog de relación.
- Configuración, relaciones, escenario y resultados persistidos en el artefacto de aplicación y recuperados tras reinicio PostgreSQL.
- Visualización de velocidades por eje y publicación de tramas en la Estación 2D (B39).
- Referencias analíticas: velocidad esperada `n_eje = i·n_maestro`, relación de posición `θ_seguidor = θ_desfase + i·θ_maestro`.

**Pruebas ejecutadas:**
- `api/tests/test_engineering_multiaxis.py` — 6 pruebas: sincronización y determinismo, propagación de perturbación con/sin acoplamiento, desfase y límite, falla de eje, persistencia.
- `tests/test_integration_link.cpp` — ratios, desfases y par externo en `MultiAxisRuntime`.
- `api/tests/test_engineering_postgres.py` — persistencia y recuperación tras reinicio.
- `ui/e2e/engineering-flow.spec.ts` — creación, simulación acoplada y publicación en B39.
- p95 multieje 500 ms acoplado: 626,676 ms, presupuesto 60.000 ms.

**Límites:** el acoplamiento flexible es un modelo declarado aplicado como par externo, no una validación mecánica; el modo velocidad del banco no integra referencia de posición, por lo que la sincronización se evalúa contra la tolerancia declarada. Sin validación física ni aptitud industrial.


**Actualización IV-B.1 (2026-12-07):** modelo de compresión isentrópico/politrópico de gas ideal, conservando QΔp delimitado; salida con relación de presiones, flujo másico, trabajo específico y temperatura de descarga. Simulación: convención de velocidad carga/motor coherente, estabilidad muestreada, detección de divergencia y balance energético. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-b1`.

**Actualización CC-ROB-01R-B01-C (2026-12-28):** la evidencia multieje previa se
ejecutó con una extensión pybind del 2026-12-06 anterior al mapeo físico de duty
de `c8be57d`; queda reconciliada con extensión reconstruida y verificada por
digest. B43.5 conserva dos escenarios: A) perturbación 0,1 N·m sin disparo
(relación 0,419 rad; acoplado 188,41 < desacoplado 203,64 rpm, diferencia >1;
F02/A10 `ME-LYNCH-PARK` §5.2/§8.9.1); B) perturbación original 0,3 N·m que
activa B15 `Reversal` (|ref|>50 rpm, |ω|>1 rpm, 100 ms; RF-018/HZ-006), enclava
`axis_fault:0`, invierte el eje 0 e interrumpe la propagación sin recuperación
automática. `test_engineering_multiaxis.py` 7/7; `test_integration_link` 10/126.
Evidencia en `docs/05-validacion/CC-ROB-01R-B01-correctivo.md`.
