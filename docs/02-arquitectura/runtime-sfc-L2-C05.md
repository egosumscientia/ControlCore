# Arquitectura del runtime SFC L2 — C05.1

**Fecha:** 2026-12-06 · **Estado:** arquitectura definida; C05.2/C05.3 bloqueados por decisión del responsable

## 1. Frontera

El runtime SFC de producción pertenece a L2 y consume únicamente el artefacto compilado y aprobado `controlcore.sfc.compiled/1`. No lee PostgreSQL, UI, proyectos, documentos fuente ni red. El compilador permanece en L3. El runtime no compila ni interpreta expresiones fuera del bytecode validado.

## 2. Interfaces

| Interfaz | Propietario | Regla |
|---|---|---|
| `SequenceArtifact` | B45/L3 | Inmutable, SHA-256, versión de bytecode, validado |
| `SequenceInputs` | B16/B19/B39 | Tipadas, con validez; una entrada inválida no es verdadera |
| `SequenceCommandIntent` | B16 | Simbólico; nunca escribe hardware |
| `SequenceState` | L2 | Etapas activas, temporizadores, watchdog y diagnóstico |
| `B15ProtectionState` | B15 | Prioridad absoluta; el runtime no la altera |
| `B18SequenceEvent` | B18 | Evento append-only, asíncrono, fuera del ciclo crítico |

## 3. Ciclo y tiempo

- Scan nominal 1 ms, alineado con B13.
- Tiempo exclusivamente del ciclo o del simulador; prohibido `system_clock`, aleatoriedad y bloqueo.
- Orden: leer B15 → evaluar watchdog → evaluar transiciones en orden declarado → actualizar etapas → resolver acciones simbólicas → publicar intención a B16 → emitir eventos B18.
- Máximo de transiciones por scan acotado por el artefacto. Sin asignación dinámica no acotada; memoria fija calculada en carga.

## 4. Concurrencia y memoria

Una sola hebra propietaria del estado. Las interfaces con B16/B18 son colas acotadas sin espera. El artefacto se copia a memoria inmutable al iniciar; el scan no reserve memoria. Un fallo de watchdog o artefacto deja el runtime en estado seguro y no reinicia automáticamente.

## 5. Bloqueo declarado

La integración en `Runtime::step_once` exige modificar el ciclo B13/B15/B16 y añadir un parser/bytecode C++ con garantías de memoria y tiempo no verificadas en el alcance actual. C05.2 y C05.3 **no se ejecutan** sin autorización expresa y un análisis de impacto del núcleo. El runtime Python actual queda como ejecución virtual L3, no como runtime de producción.
