# Validación B41 — Gestión de proyectos

**Fecha:** 2026-12-06 · **Estado:** B41.1 completado técnicamente; B41.2–B41.4 en ejecución

## B41.1 — Modelo de proyectos, instalaciones y equipos

**Implementación:** `api/engineering_contract.py`, `api/engineering_store.py`, `api/engineering_service.py`, rutas `/api/v1/engineering/projects` y `/api/v1/engineering/options`.

- Contrato `controlcore.project/1` con envolvente, estados, revisión, hash de contenido SHA-256 y procedencia.
- Jerarquía proyecto → instalación → equipo/eje; identificadores únicos y estables; detección de ciclos de composición.
- Referencias B22 verificadas contra el catálogo declarado de B22; referencias B39/B17/B12/B21 verificadas cuando se aporta el índice o existe la escena en la API.
- Rechazo de geometría, topología, símbolos y coordenadas dentro de la instalación; B39 conserva su fuente.
- Capacidades por rol y por proyecto; toda escritura exige `project.write`.
- Persistencia aditiva propietaria de la API (`engineering_project`, `engineering_revision`, `engineering_head`, `engineering_document`, `engineering_permission`, `engineering_audit`); el núcleo no la conoce.
- Auditoría append-only encadenada por SHA-256.

**Pruebas:** `api/tests/test_engineering_projects.py` — 3 pruebas superadas:
- autorización, creación, identidad y duplicado;
- referencia externa inexistente y ciclo jerárquico;
- listado, lectura y presupuesto de 1.000 equipos.

**Presupuesto:** creación de proyecto de 1.000 equipos por debajo de 0,5 s en la prueba local; el valor no es un p95 estadístico y no se extrapola a PostgreSQL de producción.

**Límites:** sin PostgreSQL real en esta etapa; sin UI; sin actividades físicas; sin declaración de aptitud industrial.
