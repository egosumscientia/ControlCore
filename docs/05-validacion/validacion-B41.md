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

## B41.2 — Configuraciones, revisiones y escenarios

**Implementación:** revisión inmutable, congelación en `en_revision`, aprobación con actor y fecha, concurrencia optimista, rama desde aprobado, reversión a revisión anterior, comparación estructural y vínculo de escenarios con semilla obligatoria cuando `data_mode=simulado`.

**Pruebas:** 3 pruebas nuevas (6 acumuladas) — conflicto 409, inmutabilidad en revisión/aprobado, aprobación solo admin, rama, comparación, reversión y rechazo de escenario simulado sin semilla.

**Presupuesto:** guardado de revisión por debajo de 1 s en la prueba local; no se declara un p95 estadístico.

**Límites:** sin PostgreSQL real en esta etapa; sin UI; sin actividades físicas.

## B41.3 — Documentación, permisos y trazabilidad

**Implementación:** capacidades por rol y por proyecto, concesión solo por administrador; documentos con SHA-256 y tamaño que generan revisión; auditoría global y por proyecto con verificación de cadena; matriz de trazabilidad con cobertura y brechas; referencias externas se verifican al declararse y no se reinterpretan como nuevas.

**Pruebas:** 1 prueba nueva (7 acumuladas) — denegación de permiso, concesión, escritura delegada, documento, auditoría verificada y cobertura de trazabilidad.

**Límites:** sin PostgreSQL real en esta etapa; sin UI; sin actividades físicas.

## B41.4 — Ciclo de vida, bundles e interfaz; validación B41

**Implementación:** clonación con identidad nueva, archivo inmutable, bundle canónico `controlcore.project.bundle/1` con SHA-256, importación atómica y rechazo de contenido alterado; espacio de ingeniería React/TypeScript integrado en la pestaña «Ingeniería» con lista, creación, guardado, revisiones, aprobación, rama, archivo, exportación, importación y trazabilidad.

**Pruebas:** 1 prueba de API nueva (8 acumuladas) y 1 prueba de componente — deterministicidad del bundle, clonación, archivo, importación, alteración rechazada y creación desde UI.

**Presupuesto:** bundle de 50.041.807 bytes generado en 0,16 s (límite ≤ 10 s, medición local de una ejecución). Build de producción y tipado superados.

**Límites:** sin PostgreSQL real en esta etapa; la interfaz no calcula ni ejecuta control; sin actividades físicas. B41 queda completado técnicamente y pendiente de aceptación formal.
