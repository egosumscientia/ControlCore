# Validación RMC — Oleada 04

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `8a41422`
**Fecha:** 2026-12-10
**Alcance:** RMC-R09 a RMC-R14. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R09 — Frenado efectivo

**Causa:** `motion/braking.hpp` decidía el modo pero `MotionTask` solo lo publicaba; el banco multifamilia no habilitaba el actuador de frenado ni autorizaba la regeneración según el absorbedor. La energía regenerativa podía elevar el bus sin camino de disipación.
**Corrección:** se añadió `BrakingCoordinator` con decisión topológica: sin frenado ni exceso de bus no actúa; con frenado usa absorbedor/regenerativo si existe, chopper si hay sumidero dinámico y, si no hay sumidero, freewheel con regeneración no autorizada. `FamilyBench` configura el modelo B8 (`has_braking`, modo, resistencia, umbrales, corriente máxima), escribe `BrakeEnable`/`RegenAllowed` y expone `brake_power_w`. La decisión se basa en potencia mecánica `Te·ω<0`, no solo en el signo del par. `BrakingPolicy` DC se conserva.
**Referencias:** `PE-RATA` ecs. (1)–(6); `PE-PERREAULT` lecciones 17, 20 y 23; `ME-LYNCH-PARK` §8.9.1 para el signo de potencia.
**Evidencia:** `tests/test_motion.cpp`, caso `braking_coordinator_requires_sink_and_bus_management`; `tests/test_control.cpp`, caso `bench_regenerative_braking_enables_chopper`: DC a 1500 rpm, par −0,5 N·m durante 100 ms, chopper a 23/25 V; `brake_power=43,1 W`, bus 23,76 V, sin disparo y estado Running. Resultado: motion 81 comprobaciones, control 46 casos/5 823 comprobaciones, 0 fallos.
**Limitaciones:** el absorbedor regenerativo no es un modelo físico separado; el banco usa chopper. Umbrales y resistencia son virtuales; no hay validación térmica, EMC ni hardware.

## RMC-R10 — Sintonización de controladores

Pendiente de cierre en esta oleada.

## RMC-R11 — Dimensionamiento bidireccional

Pendiente de cierre en esta oleada.

## RMC-R12 — Control SRM

Pendiente de cierre en esta oleada.

## RMC-R13 — Pérdida de alimentación

Pendiente de cierre en esta oleada.

## RMC-R14 — Integridad de realimentación

Pendiente de cierre en esta oleada.
