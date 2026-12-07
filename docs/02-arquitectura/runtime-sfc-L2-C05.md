# Arquitectura del runtime SFC L2 — C05.1

**Fecha:** 2026-12-06 · **Estado:** arquitectura definida; C05.2/C05.3 implementados y validados en laboratorio tras autorización expresa; Fase IX pendiente de aceptación formal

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

## 5. Bloqueo histórico y autorización

La integración en `Runtime::step_once` exigía modificar el ciclo B13/B15/B16 y añadir un intérprete C++ con garantías de memoria y tiempo. Por ello C05.2/C05.3 permanecieron bloqueados hasta la autorización expresa del responsable (R01). Tras el análisis de impacto y la autorización, se implementaron conforme a la alternativa híbrida C; el runtime L3 se conserva como referencia de validación, no como runtime de producción.

## 6. Implementación autorizada (R02–R04)

La intervención se autorizó conforme a DEC-B45-002 y este documento. Se adoptó la alternativa híbrida C:

- **L2 nativo:** `include/controlcore/sequence/sfc_runtime.hpp`, intérprete C++20 de memoria fija, integrado en `Runtime::step_once` después de B15/B16 y antes de B19.
- **L3 de referencia:** `api/sequence_engine.py` conserva compilador, artefacto y runtime Python para validación diferencial.
- **Plan nativo:** `build_native_plan` traduce el artefacto verificado a índices, nodos, temporizadores y mapa de salidas; el núcleo revalida capacidades, expresiones y referencias antes de armar.
- **Comandos:** solo salidas reconocidas (`cmd-enable/start/stop/disable/reset`) se encolan en B16; nunca hay acceso directo a actuadores.
- **B18:** transiciones, estados seguros y saturación se registran en el mismo `step_once` con correlación `b45-l2:<run_id>`.
- **Exclusión:** API rechaza L2/L3 simultáneos sobre la misma secuencia.

### 6.1 Orden efectivo

`advance_plant → control_.update (B14/B15/B16) → sfc_.scan → enqueue B16 → B18 → B19`.

### 6.2 Estado y memoria

Estado único en `SfcRuntime`: etapas activas, temporizadores, latches, salidas, watchdog e historial acotado (512). Capacidades: 1.024 etapas, 4.096 transiciones, 4.096 acciones, 256 variables/salidas, 8.192 nodos, profundidad 32. Sin asignación dinámica en scan; `sizeof(SfcRuntime) = 563.240 bytes` en la compilación medida.

### 6.3 Condiciones seguras

B15 activo, watchdog, regresión temporal, saturación B16, error de expresión o aborto llevan a estado seguro, salidas a falso y comando de parada simbólico por B16. Sin reinicio automático. La recuperación exige inicio explícito.

### 6.4 Validación

`docs/05-validacion/validacion-C05.3-runtime-L2.md`: equivalencia L2/L3 15/15 scans, 1.000.000 scans, 0 asignaciones, p99 del scan 1,2 µs, p99 del ciclo completo 41,5 µs, watchdog y B18 en el mismo scan. PostgreSQL aislado y Playwright verifican ejecución, supervisión, detención e historial. Sin garantía de tiempo real industrial ni aceptación formal.

### 6.5 Límites

El escenario de carga usa 512 etapas/512 transiciones; planes mayores se rechazan. Las mediciones son de laboratorio macOS, no WCET. El perfil de comandos se limita a las cinco órdenes B16 reconocidas. No se declara PL/SIL, conformidad normativa ni aptitud industrial.
