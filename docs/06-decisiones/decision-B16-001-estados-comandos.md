# DEC-B16-001 — Gestión de estados y comandos

**Fecha:** 2026-12-06 · **Bloque:** B16 · **Estado:** Implementada en B16; sujeta a aprobación formal del responsable.

## 1. Contexto

La arquitectura de firmware fija la máquina `BOOT → SELF_TEST → DISABLED → READY → ENABLED → RUNNING → STOPPING → READY/DISABLED` y `FAULT → RECOVERY`. RF-001 exige siete condiciones de habilitación, distinción solicitada/emitida/efectiva y confirmación ≤100 ms. RF-002 exige validación, arbitraje, secuenciación, rechazo y registro con ejecución ≤100 ms y confirmación ≤200 ms. RF-022 exige restablecimiento condicionado en `DISABLED` con falla eliminada, condiciones y autorización. B13 aporta núcleo/HAL, B14 regulación y B15 protecciones.

## 2. Decisión

- Implementar la máquina de estados aprobada en `state/state_machine.hpp`, con transiciones explícitas y registro de causa, resultado e instante.
- Implementar comandos `Enable`, `Start`, `Stop`, `Disable` y `Reset` en `state/command.hpp`, con etapas recepción, validación, aceptación, ejecución y verificación.
- Validar secuencia, formato, autorización, estado, referencia, duplicados, obsolescencia, fuera de secuencia, conflictos y cola llena.
- Arbitrar por criticidad (`Disable > Stop > Reset > Enable > Start`) y origen local sobre remoto. B15 conserva prioridad absoluta: una protección no es un comando y no puede anularse.
- Exigir las siete condiciones: `READY`, configuración, sensores, protecciones, cadena, autorización y ausencia de discrepancia.
- Distinguir habilitación solicitada, emitida y efectiva. Detectar habilitación atascada baja en 100 ms y atascada alta en 20 ms; una lectura fallida durante 100 ms también falla.
- Ejecutar B14/B15 primero; B16 nunca habilita contra un disparo, enclavamiento, supervisión inválida o discrepancia.
- Transitar `STOPPING → READY/DISABLED` solo con `stop_confirmed` B15. Sin evidencia de velocidad no se declara parada.
- Reset solo con autorización, autodiagnóstico superado, configuración válida, falla B15 eliminada, cadena verificada baja y condiciones seguras; `FAULT → RECOVERY → DISABLED`, sin reanudación automática.
- El autodiagnóstico recibe un resultado; su contenido físico no se implementa en B16.

## 3. Consecuencias

- `make test` ejecuta B6–B16: 154 casos, 1563 comprobaciones, 0 fallos; B16 aporta 12 casos y 133 comprobaciones.
- Se cierra la brecha de habilitación atascada baja reportada en B15; B15 conserva la detección de atascada alta y su propia verificación.
- La retención de 90 días, la autenticación de usuarios, la configuración y las comunicaciones quedan en B17–B19.
- Sin hardware, B21, validación física, PL/SIL, evaluación o aceptación de riesgos. No se declara aptitud industrial.

## 4. Referencias

- `docs/04-modulos/estados-comandos-B16.md`
- `docs/02-arquitectura/arquitectura-firmware.md`
- `docs/04-modulos/diseno-tecnico.md`
- `docs/04-modulos/proteccion-B15.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/03-seguridad-industrial/requisitos-seguridad.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §7, §9 y §10
