# Validación B43 — Aplicaciones industriales

**Fecha:** 2026-12-06 · **Estado:** B43.1 completado técnicamente; B43.2–B43.4 en ejecución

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

- Compresor: modelo funcional declarado `P = Q·Δp/η`; no se implementa termodinámica no aprobada. Tipos funcionales declarados.
- Elevación: par gravitatorio con masa, contrapeso, gravedad y radio; freno declarado y validado como parámetro.
- Posicionamiento: perfil declarado con inercia, aceleración, fricción, carrera, precisión y dwell.
- Rechazo de presión de descarga inferior a aspiración.

**Pruebas:** 1 prueba nueva (5 acumuladas) — compresor 2.857,14 W / 28,5714 N·m, elevación 39,2266 N·m / 196,133 W, posicionamiento 0,22 N·m / 1,1 W y rechazo de presión inválida.

**Límites:** modelos funcionales declarados, no modelos termodinámicos ni mecánicos validados.

## B43.4 — Bobinado, multieje, integración y validación B43

- Bobinado con tensión y radio variable dentro del rango declarado; el radio se ajusta por velocidad de línea y se acota al rango.
- Multieje con al menos dos ejes, tolerancia de sincronización, rigidez de acoplamiento y límites por eje.
- Simulación determinista de la ley de carga con integración mecánica de primer orden, hash de traza y `data_class=simulado`.
- UI de aplicaciones integrada en «Ingeniería», con selección de tipo, parámetros declarados, creación, evaluación, simulación y listado.

**Pruebas:** 1 prueba nueva de API (6 acumuladas), prueba de componente/build. Bobinado 1,0 N·m a 20 rad/s y 0,5 N·m a 100 rad/s; multieje 2,0 N·m; simulación reproducible; rechazo de multieje con un solo eje.

**Límites:** el modelo de simulación es una integración mecánica de prueba, no un modelo B7/B9 validado; sin PostgreSQL real; sin actividades físicas. B43 completado técnicamente y pendiente de aceptación formal.
