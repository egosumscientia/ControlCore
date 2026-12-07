# Validación C03 — Fidelidad gráfica y dinámica

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06

## 1. Verificación por proyecto

`portfolio-fidelity.test.ts` verifica los ocho proyectos:

- identificador espacial `spatial:CC-Pxx` y referencia `prj-CC-Pxx`;
- validación sin errores de los planos;
- escena resuelta con al menos tres equipos y dos conexiones;
- símbolos existentes y partes móviles declaradas;
- vinculaciones visuales apuntando a partes existentes;
- relaciones explícitas con extremos válidos y `source: explicit_model`;
- ausencia de `NaN`/`Infinity` en la animación;
- ausencia de movimiento cuando no hay lecturas.

## 2. Animación gobernada por física real

Las vinculaciones espaciales consumen las señales producidas por la simulación
B43 real: `shaft_speed_rpm` para rotación integrada, `velocity_mm_s` para
traslación integrada, `position_mm`/`position_y_mm` para multieje y magnitudes
directas para presión, caudal y estado. La animación no calcula física: integra
visualmente la velocidad simulada con el tiempo de simulación.

## 3. Referencias analíticas

`test_portfolio_fidelity.py` comprueba:

- transportadora: `v = ω/ratio · r`;
- mesa: `v = rpm · paso / 60`;
- elevación: `v = −ω · r`;
- bombeo: caudal declarado constante;
- multieje: posiciones X/Y presentes y finitas.

## 4. Perturbaciones y fallas

Los protocolos de falla de B46 se ejecutan y persisten con veredicto y
resultados. La interfaz muestra el veredicto y activa un indicador de alarma
cuando el veredicto no es `pass`.

## 5. Limitaciones

- La inspección visual individual de los ocho planos se completa en C05.
- No se declara validación física ni industrial.
