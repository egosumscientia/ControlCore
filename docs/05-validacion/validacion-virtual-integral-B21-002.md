# Validación virtual integral — B21-002

**Versión:** 1.0 · **Fecha:** 2026-12-06 · **Fase:** B21 reabierto / Fase III-B (DEC-B21-002)  
**Estado:** Evidencia ejecutada. **La fase virtual integral no se declara completa**: existen brechas virtuales documentadas en §6.  
**Límites:** Sin validación física, industrial, PL/SIL, conformidad normativa ni aceptación de riesgos.

## 1. Alcance ejecutado

Se validaron en simulación: siete familias B7 y dieciséis variantes; control de velocidad, posición, par y corriente según familia; conmutación BLDC, FOC PMSM, V/f de inducción y síncrona, microstepping de paso a paso, conmutación SRM; protecciones B15 y guarda de familia; estados y comandos B16; banco multieje; Modbus TCP, Ethernet, PROFINET RT y OPC UA (subconjunto); ESP32-S3 y S7-1200 G2 en arquitecturas A, B y C; API y UI multifamilia.

## 2. Evidencia ejecutada

| Evidencia | Alcance | Resultado |
|---|---|---|
| `make test` (C++) | B6–B21 existentes + control, protocolos, plataformas, catálogo multifamilia | 226 casos / 2217 comprobaciones, 0 fallos |
| `tests/test_postgres.cpp` | PostgreSQL 18.7 real aislado | 42 comprobaciones, 0 fallos |
| `api/tests/test_api.py` | API, incluidas rutas multifamilia y pérdida de fase | 14 pruebas |
| `api/tests/test_b21.py` | Prioridad de protección, encoder y determinismo | 3 pruebas |
| `api/tests/test_postgres_api.py` | Persistencia PostgreSQL de la API | 1 prueba |
| `ui/src/__tests__` | UI, incluida pestaña Multifamilia | 7 pruebas |
| `ui/e2e` (Playwright) | Flujos de operador, técnico, administrador y banco multifamilia | 5 pruebas |

## 3. Resultados por familia

Las velocidades observadas y bandas aceptadas están en `criterios-aceptacion-familias.md` §2. Todas las variantes alcanzaron RUNNING sin enclavamiento B15 ni falla de familia. DC/PMSM cumplen ±5 % o mejor; BLDC ±6 %; inducción −14 %; síncrona +18–20 %; paso a paso +8 %; SRM +2–25 % según mapa. Las bandas más amplias se declaran como limitación de ajuste virtual, no como criterio industrial.

## 4. Protecciones y multieje

- Pérdida de fase en inducción: FAULT y `PhaseLoss` enclavado; la prueba API y Playwright lo confirman.
- Guarda de familia: pérdida/desequilibrio de fase por RMS, sobreevelocidad y pérdida de campo; las máquinas de conmutación (BLDC, paso a paso, SRM) no usan el criterio de equilibrio trifásico.
- Multieje: tres posiciones alcanzadas con error ≤0,05 rad; falla de un eje detiene el grupo.
- Determinismo: diferencia ≤1e-9 entre ejecuciones idénticas.

## 5. Correcciones demostradas

1. Acoplamiento del ángulo eléctrico en el modelo SRM B7 (doble multiplicación por dientes). Corregido y cubierto.
2. Interpolación del mapa SRM tabulado con ángulo no envuelto. Corregido y cubierto.
3. Mapeo de duty neutro DC (0,5) y habilitación de regeneración en el banco. Corregido; evita tensión negativa y bloqueo por corriente numérica.
4. Verificación de comando Start (referencia aplicada). Corregida.

## 6. Brechas virtuales que mantienen abierta la fase

| Brecha | Impacto | Tratamiento |
|---|---|---|
| Catálogo B17 sin parámetros específicos por familia | Configuración multifamilia no persistida ni auditada por B17 | Mantener abierta; implementar catálogo y migración antes del cierre |
| Eventos/alarmas de familia no persistidos en PostgreSQL | Diagnóstico multifamilia solo en memoria del banco | Mantener abierta; integrar B18 con contexto de familia |
| Modbus TCP sin transporte socket en producto | Protocolo ejecutado en proceso, no sobre red real | Mantener abierta; transporte TCP y pruebas de red |
| PROFINET RT emulado a nivel de trama | Sin raw socket, RT_CLASS, IRT ni GSDML | Mantener abierta; verificación física/protocolo |
| OPC UA como subconjunto | Sin políticas cifradas, suscripciones, métodos ni interop | Mantener abierta; pila/conformance |
| Paso a paso de 2 fases sin microstepping | Modelo B7 usa 2π/N; se usa paso completo | Documentado; requiere revisión de modelo o variante |
| Bandas síncrona/SRM amplias | Regulación virtual menos precisa | Ajuste y validación física pendientes |
| BLDC sin lazo de corriente de fase; inducción/síncrona V/f | Menor calidad de control que FOC completo | Mejora virtual pendiente |

## 7. Límites físicos separados

Requieren hardware, instrumentación, herramientas propietarias o evaluación normativa: sensores y encoder reales, SOA y térmica de semiconductores, compatibilidad electromagnética, aislamiento, fuentes y protecciones físicas, PROFINET/OPC UA reales, firmware ESP32/PLC, PL/SIL, análisis de riesgos residual y validación industrial. No se les atribuye cumplimiento por simulación.

## 8. Estado de la fase

**Fase III-B: abierta.** La implementación y la evidencia cubren las capacidades enumeradas, pero las brechas de §6 impiden declarar la fase virtual integral completa. No se inicia B22, no se compran componentes, no se energiza equipo y no se ejecuta integración física.
