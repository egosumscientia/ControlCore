# DEC-B8-001 — Acoplamiento de electrónica de potencia mediante modelo compuesto

**Fecha:** 2026-12-06 · **Bloque:** B8 · **Estado:** Implementada en B8; sujeta a aprobación formal del responsable.

## 1. Problema

B6 ejecuta un único `PhysicalModel` por `SimulationEngine`. Un accionamiento B8 requiere fuente, rectificador o convertidor, enlace DC, puente o inversor, frenado y motor B7 acoplados en el mismo paso de integración. Se necesita conservar energía, determinismo y compatibilidad sin reescribir B6 ni B7.

## 2. Alternativas

- **A. Modelo compuesto B8.** Un `PhysicalModel` de B8 contiene las etapas y cablea estados, entradas y salidas; B6 y B7 permanecen sin cambios. Un motor de simulación por accionamiento.
- **B. Extender B6 con un grafo multisistema.** Añade resolución de acoplamientos y orden de evaluación al núcleo B6; modifica un contrato aprobado y obliga a reverificar B6.
- **C. Varios motores B6 orquestados por tareas.** Cada etapa es un modelo independiente; el acoplamiento ocurre entre pasos. Introduce retardos de un paso y no conserva el balance instantáneo.

## 3. Decisión

Se adopta **A**. `DcMotorDriveModel`, `ThreePhaseDriveModel` y `MultiPhaseDriveModel` implementan `controlcore::sim::PhysicalModel`. `MotorAdapter` resuelve los puertos B7 por nombre. Cada accionamiento valida el paso de integración: conmutación explícita `h ≤ 1/(f_sw·N)` y `h ≤ t_muerto`; lazo fuente-enlace `h ≤ τ/5`.

## 4. Consecuencias

- No se modifica B6 ni B7; no se rompen contratos aprobados.
- El acoplamiento es explícito, determinista y verificable por balance energético.
- No se implementa un solver nodal general; las topologías soportadas son las de los tres accionamientos compuestos.
- La pérdida de fase queda limitada por la interfaz B7: no existe entrada de desconexión de fase en el motor.
- El residual energético durante fallas no resueltas o discontinuidades no alineadas con el paso se documenta; no se declara conservación exacta.

## 5. Referencias

- `docs/04-modulos/electronica-potencia-B8.md`
- `docs/04-modulos/motor-simulacion-B6.md`
- `docs/04-modulos/modelos-motores-B7.md`
- `AGENTS.md` §5, §9 y §10
