# DEC-B20-001 — Aplicación e interfaz gráfica

**Fecha:** 2026-12-06 · **Bloque:** B20 · **Estado:** Implementada en B20; sujeta a aprobación formal del responsable.

## 1. Contexto

La arquitectura aprobada define L4 React/TypeScript, L3 FastAPI con REST/WS, autenticación y PostgreSQL, y un núcleo C++20 portable (ADR-001, ADR-002, ADR-006, P-B35-14 a P-B35-19). B13–B19 aportan núcleo, control, protecciones, estados/comandos, configuración, diagnóstico y comunicaciones. B20 debe exponer esas capacidades sin duplicarlas, con autenticación local, roles, sesiones, interfaz industrial y persistencia PostgreSQL propiedad de la API.

## 2. Decisión

- Implementar la API en Python/FastAPI sobre un runtime pybind11 que compone B13–B19; la API no implementa control, protección, configuración, diagnóstico ni comunicaciones.
- Implementar la UI en React/TypeScript con Vite, servida por la API en `/`. Sin acceso directo a PostgreSQL ni al núcleo.
- Autenticación local con PBKDF2-HMAC-SHA256, token con expiración, revocación, bloqueo por intentos y roles Operador/Técnico/Administrador. B17 conserva la matriz de criticidad y autorización.
- Diferenciar en la UI las etapas solicitada, aceptada, ejecutada y verificada de B16, y los estados válida, obsoleta, inválida y desconocida de las mediciones. No representar valores ficticios.
- Mostrar pérdida de comunicación B19 y degradación de PostgreSQL. Sin PostgreSQL, la API informa degradación y B17 bloquea cambios; el control continúa.
- Persistir con el esquema B17/B18 en PostgreSQL 18.7, de forma incremental, conservando append-only y reutilizando el esquema aprobado y los contratos B17/B18; la API conserva la propiedad de la persistencia conforme a la arquitectura.
- Añadir un banco virtual determinista para laboratorio, con el mismo runtime B13–B19. No sustituye una planta ni una validación física.
- Verificar API, autenticación, permisos, comandos, configuración, alarmas, degradación, navegación y formato mediante pruebas focalizadas.

## 3. Consecuencias

- API: 12 pruebas funcionales; PostgreSQL 18.7 aislado: 1 prueba; UI: 6 pruebas.
- La suite B6–B19 se conserva sin regresiones.
- El laboratorio local se sirve en `http://127.0.0.1:8000/`.
- Usuarios y sesiones vivían en memoria en B20; B21 completó su persistencia PostgreSQL, tokens SHA-256 y revocación (DEC-B21-001).
- Persisten TLS/proxy inverso, despliegue de producción, respaldo operativo, validación física, hardware B22–B27 y PL/SIL; Playwright se ejecutó en B21. No se declara aptitud industrial.

## 4. Referencias

- `docs/04-modulos/aplicacion-B20.md`
- `api/README.md`
- `docs/02-arquitectura/arquitectura-software.md`
- `docs/02-arquitectura/interfaces-comunicaciones.md`
- `docs/06-decisiones/decision-B17-001-configuracion-persistencia-acceso.md`
- `docs/06-decisiones/decision-B18-001-diagnostico-eventos-alarmas.md`
- `docs/06-decisiones/decision-B19-001-comunicaciones-integracion.md`
- `docs/07-roadmap/plan-maestro.md`
- `AGENTS.md` §5, §7, §9, §10 y §13
