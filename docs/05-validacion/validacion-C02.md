# Validación C02 — Disponibilidad operativa

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06

## 1. Biblioteca desde la interfaz

Se añadió la pestaña **Portafolio** con las ocho tarjetas CC-P01–CC-P08. Cada
tarjeta permite abrir/editar, ejecutar simulación, detenerla, ejecutar
perturbación/falla, abrir informes, restaurar la revisión de referencia y
clonar. La instalación se ejecuta desde el botón «Instalar / reparar
biblioteca» y es idempotente: los proyectos existentes se conservan.

## 2. Instalación operativa

- Base de datos: `controlcore_operational` en PostgreSQL local.
- URI operativa configurada en `.controlcore/run/pg_uri` (fuera de Git).
- ControlCore iniciado en `http://127.0.0.1:8010/` con PostgreSQL online.
- Instalación realizada desde Playwright con el rol técnico y la interfaz real.
- Registros operativos: 8 proyectos, 8 dimensionamientos, 8 aplicaciones,
  8 secuencias, 16 protocolos, 16 ejecuciones de puesta en marcha y 9
  ejecuciones de simulación.
- Reinicio posterior de la API verificado: los proyectos permanecen y la
  instalación vuelve a responder `existing`.

## 3. Separación de bases

La base operativa no se utiliza en pruebas automáticas. Las pruebas usan
`InMemory*` o PostgreSQL temporal aislado. La limpieza de pruebas no elimina
proyectos operativos.

## 4. Prueba de navegador

`ui/e2e/portfolio-flow.spec.ts` contra la instancia operativa:

- instalación de las ocho tarjetas;
- apertura del plano de CC-P01;
- ejecución de simulación y visualización de la estación;
- detención;
- ejecución de perturbación/falla con mensaje y veredicto.

Resultado: **1/1 superada** (4,6 s).

## 5. Limitaciones

- Los proyectos son virtuales; no hay validación física.
- La uri operativa es configuración local, no un secreto versionado.
