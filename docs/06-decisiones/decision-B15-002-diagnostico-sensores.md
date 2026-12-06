# DEC-B15-002 — Cobertura diagnóstica de sensores

**Fecha:** 2026-12-06 · **Bloque:** B15 · **Estado:** Implementada en B15; sujeta a aprobación formal del responsable.

## 1. Contexto

B15 distinguía una muestra inválida de una muestra válida, pero no diferenciaba la obsolescencia de adquisición de un sensor congelado ni de un valor constante físicamente legítimo. El contrato HAL no entrega marca temporal de la muestra y no debe depender del simulador. Se requiere frescura, coherencia y plausibilidad con parámetros aprobados, sin leer indicadores de inyección del simulador.

## 2. Decisión

- Añadir `protection/sensor_health.hpp`, monitor HAL-independiente que recibe de la integración un `SampleView` (raw, valor, validez, fuera de rango) y si hubo una conversión nueva.
- **Frescura:** una conversión nueva mantiene la muestra `Fresh`; la ausencia de conversión durante 20 ms (tiempo aprobado de realimentación/sensor) la declara `Stale`. Un valor constante con conversiones nuevas sigue `Fresh`: no se declara congelado.
- **Validez:** `valid=false`, `out_of_range` o error de lectura se clasifican `Invalid`. No se sustituyen por valores nominales.
- **Coherencia de corriente:** se compara la corriente con la envolvente física aprobada `(V_bus + Ke·|ω|)/R` y con el límite de cambio `(V_nom + R·|I| + Ke·|ω|)/L`; una violación es `Implausible`. Se usa la histéresis aprobada del 2 % como banda.
- **Congelamiento de corriente:** si el modelo eléctrico aprobado predice un cambio superior al 2 % de 10 A (0,2 A) y el `raw` permanece idéntico, la muestra es `Implausible`. Se inhibe con comando saturado, corrientes ≥9,8 A o coherencia deshabilitada. Requiere parámetros identificados; B22 debe confirmarlos.
- **Temperatura:** solo se clasifica por frescura y validez. Un valor constante es físicamente legítimo; un sensor congelado no es distinguible sin redundancia o referencia térmica independiente. Se documenta como limitación y no se inventa un umbral.
- El monitor no lanza ni enclava: la respuesta corresponde al supervisor B15 (SensorInvalid, observabilidad térmica, inhabilitación de habilitación).
- La integración entrega `read_ok` de la conversión, `raw` y valor; no modifica las interfaces HAL ni usa banderas `stuck`/`fault` del simulador.

## 3. Consecuencias

- B15 pasa a 19 casos y 330 comprobaciones; la suite B6–B16 registra 154 casos y 1563 comprobaciones, 0 fallos.
- Se verifican frescura, obsolescencia de conversión, invalidez, coherencia de corriente, congelamiento de corriente con excitación, valores constantes legítimos y ausencia de falsos positivos.
- El congelamiento de temperatura y de tensión de bus, y la coherencia con parámetros no identificados, quedan como limitaciones para B22/B24; requieren redundancia o evidencia independiente.
- Sin hardware, validación física, PL/SIL, evaluación o aceptación de riesgos.

## 4. Referencias

- `include/controlcore/protection/sensor_health.hpp`
- `include/controlcore/integration/supervised_motion_task.hpp`
- `tests/test_protection.cpp`
- `docs/04-modulos/proteccion-B15.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/06-decisiones/decision-B15-001-supervision-protecciones.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §7 y §10
