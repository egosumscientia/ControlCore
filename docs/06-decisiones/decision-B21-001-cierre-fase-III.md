# DEC-B21-001 — Cierre de Fase III en validación virtual

**Fecha:** 2026-12-06 · **Bloque:** B21 · **Estado:** Implementada en B21; sujeta a aprobación formal del responsable.

## 1. Contexto

B6–B20 implementaron la simulación, modelos, potencia, emulación, periféricos, drivers, escenarios, núcleo, control, protecciones, estados/comandos, configuración, diagnóstico, comunicaciones y aplicación/interfaz. B21 debe validar el sistema completo, consolidar el cumplimiento, corregir anomalías virtuales y cerrar la Fase III solo si se satisfacen los criterios virtuales.

## 2. Decisión

- Ejecutar una validación integral virtual de extremo a extremo: UI, API, núcleo, planta virtual, comunicaciones y PostgreSQL 18.7.
- Completar la persistencia de usuarios y sesiones en PostgreSQL mediante migración 3, tokens almacenados como SHA-256 y revocación al desactivar usuarios.
- Añadir inyección de fallas al banco virtual B21 para verificar prioridad de protecciones, pérdida de encoder, reset condicionado y ausencia de reanudación automática.
- Implementar pruebas Playwright focalizadas sobre operador, técnico, administrador, permisos, comandos, configuración, auditoría, alarmas y comunicación.
- Reutilizar B12, B15, B16, B17, B18, B19 y las pruebas PostgreSQL existentes; no duplicar lógica.
- Corregir las anomalías demostradas: velocidad obsoleta tras pérdida de encoder, usuarios/sesiones no persistentes, tendencias con valores no válidos y selección de alarmas duplicadas.
- Ejecutar una única regresión integral final y verificar la matriz de 27 RF, 5 RNF, 14 SR y 7 RES.
- Cerrar la Fase III **en simulación**; no iniciar B22 ni declarar validación física, industrial, PL/SIL o aceptación de riesgos.

## 3. Consecuencias

- Regresión final: 190 casos C++ y 1953 comprobaciones; 42 comprobaciones PostgreSQL B18; 15 pruebas API B20/B21; 1 prueba PostgreSQL de API/auth; 6 pruebas UI; 4 pruebas Playwright; 6 comprobaciones de autonomía.
- Matriz de cumplimiento consolidada; requisitos parciales identificados (RF-019, RF-020, RNF-005, SR-011).
- Persisten TLS/proxy inverso, despliegue productivo, respaldo, validación física, hardware B22–B27, evaluación de riesgos y PL/SIL. No se declara aptitud industrial.
- B22–B38 requieren autorización expresa.

## 4. Referencias

- `docs/05-validacion/validacion-integral-B21.md`
- `docs/05-validacion/matriz-cumplimiento-B21.md`
- `validation/run_b21.sh`
- `validation/check_compliance.py`
- `docs/06-decisiones/decision-B20-001-aplicacion-interfaz.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §7, §9, §10, §11 y §13
