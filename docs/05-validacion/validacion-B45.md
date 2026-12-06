# Validación B45 — Secuencias industriales

**Fecha:** 2026-12-06 · **Estado:** B45.1 completado técnicamente; B45.2–B45.4 en ejecución

## B45.1 — Lenguaje, modelo y validación estructural SFC/GRAFCET

**Implementación:** `api/sequence_engine.py`, contrato `controlcore.sequence/1`, servicio y rutas `/api/v1/engineering/sequences`.

- Documento SFC con perfil `controlcore.sfc/1`, referencia declarativa a IEC 61131-3/IEC 60848 sin afirmar conformidad.
- Interfaz tipada: entradas con unidad y fuente B16/B19/B39, salidas simbólicas con `command_ref` B16, variables internas, acoplamientos y ejes.
- Etapas, acciones con cualificadores `N,S,R,L,D,P,SD,DS,SL`, transiciones con expresión declarativa y subconjunto de operadores permitido.
- Exactamente una etapa inicial, etapas únicas, referencias de transición existentes, conflicto S/R rechazado.
- Rechazo de claves de acceso directo a hardware, elusión de protecciones, SQL, `eval`/`exec` y contenido ejecutable.
- Rama paralela/simultánea con sincronización obligatoria.

**Pruebas:** `api/tests/test_engineering_sequences.py` — 2 pruebas superadas (estructura, etapa inicial, alcanzabilidad, elusión y expresión no admitida; compilación determinista preliminar).

**Límites:** sin UI todavía; sin PostgreSQL real; sin actividades físicas.
