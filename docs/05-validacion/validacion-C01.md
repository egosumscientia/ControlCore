# Validación C01 — Proyectos industriales permanentes

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Estado:** Aceptada formalmente — alcance técnico de software y laboratorio virtual (DEC-B47-002)
**Fecha:** 2026-12-06
**Línea base:** `f04263c2e52b54bc291810a8d098b36ca2753c84`

---

## 1. Decisión de implementación

Los ocho proyectos se definen en `api/portfolio_definitions.py` y se instalan
mediante `api/portfolio_service.py` sobre los servicios reales de ControlCore.
No se utilizan resultados precalculados: el dimensionamiento, la selección, la
aplicación, la compilación SFC, la simulación B43/B7/B9 y la puesta en marcha
B46 se ejecutan con sus motores existentes. La geometría 2D es autoría del
proyecto y se reutiliza desde `ui/src/spatial/demo/industrial-projects.ts`.

## 2. Proyectos

| Código | Proyecto | Aplicación B43 | Modelo de carga | Secuencia | Protocolos | Escenarios |
|---|---|---|---|---|---|---|
| CC-P01 | Sistema de bombeo | pump | bomba centrífuga | seq-CC-P01 | acceptance, fault | nominal, fault |
| CC-P02 | Transportadora industrial | conveyor | banda + gravedad | seq-CC-P02 | acceptance, fault | nominal, fault |
| CC-P03 | Sistema de ventilación | fan | ventilador | seq-CC-P03 | acceptance, fault | nominal, fault |
| CC-P04 | Sistema de elevación | hoist | tambor + contrapeso | seq-CC-P04 | acceptance, fault | nominal, fault |
| CC-P05 | Sistema de aire comprimido | compressor | compresor | seq-CC-P05 | acceptance, fault | nominal, fault |
| CC-P06 | Bobinadora industrial | winding | bobinado | seq-CC-P06 | acceptance, fault | nominal, fault |
| CC-P07 | Mesa de posicionamiento | positioning | husillo | seq-CC-P07 | acceptance, fault | nominal, fault |
| CC-P08 | Máquina multieje coordinada | multi_axis | dos ejes acoplados | seq-CC-P08 | acceptance, fault | nominal, fault |

Cada instalación crea:

- proyecto `prj-CC-Pxx` con requisitos, activos, controlador, escenarios y
  trazabilidad;
- estudio de dimensionamiento `siz-CC-Pxx` con selección B22 y alternativa
  verificada;
- aplicación `app-CC-Pxx` con modelo de carga, envolvente y vínculo B7/B9;
- secuencia SFC `seq-CC-Pxx` compilada y aprobada;
- protocolos `prt-CC-Pxx-acceptance` y `prt-CC-Pxx-fault` aprobados y ejecutados;
- ejecución de simulación persistida `run-CC-Pxx-nnn` con traza y SHA-256;
- evidencia de puesta en marcha persistida por B46;
- informe de ingeniería almacenado en el motor B40.

## 3. Ejecución real

- **Dimensionamiento:** `sizing_engine` calcula par, potencia, inercia reflejada,
  frenado, RMS térmico y selección con márgenes.
- **Aplicación:** `application_engine` calcula el modelo de carga y la
  simulación se ejecuta sobre el modelo real B7/B9 (`simulate_application_core`)
  o sobre `MultiAxisRuntime` para CC-P08.
- **Secuencia:** `sequence_engine` valida y compila un plan determinista.
- **Puesta en marcha:** B46 ejecuta casos con semilla y genera evidencia.
- **Informes:** B40 genera y almacena el expediente del proyecto.

## 4. Pruebas ejecutadas

| Prueba | Resultado |
|---|---|
| `test_portfolio_install.py` (artefactos reales, idempotencia, restauración, clon, simulación) | 4/4 |
| `test_portfolio_api.py` (roles, instalación, simulación, última ejecución, restauración, clon) | 1/1 |
| Instalación de los ocho proyectos con motores reales | 8/8 |
| Pruebas espaciales B47 tras adaptar señales de simulación | 88/88 |

## 5. Limitaciones

- Los proyectos son virtuales y no constituyen validación física.
- La instalación operativa con PostgreSQL se verifica en C05.
- No se declaran PL/SIL, conformidad normativa ni aptitud industrial.

---

**ControlCore — makeAutomatic**
**Validación C01 — v1.0 — 2026-12-06**
