# Validación B40.5 — Integración espacial y escenarios

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B40.5
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B40.5 integra el alcance de la estación espacial B39 con los informes por instalación, equipo y eje, y formaliza los informes de escenario y comparación de escenarios. No duplica geometría, catálogo, topología, simulación ni control.

## 2. Implementación

- `api/service.py`: `resolve_spatial_scope()` lee la escena B39 y resuelve equipos funcionales; los roles motor/accionamiento se asocian al activo histórico del banco; el resto conserva su referencia funcional.
- `api/report_engine.py`: `R-ACT-01`, `R-ACT-02`, `R-ACT-03`, `R-SIM-01` y `R-SIM-02` usan el alcance y las sesiones registradas.
- `ui/src/App.tsx`: selección de equipo en la estación y botón «Ver históricos del equipo» que abre Reportes con el contexto espacial.
- `ui/src/reports.tsx`: campos de escenario de referencia y evaluación para R-SIM-02; el escenario simple se usa en R-SIM-01.

## 3. Alcance espacial

- La solicitud incluye `spatial_id` y, cuando corresponde, `asset_ids` funcionales.
- El resolvedor añade el activo histórico del banco para motores/accionamientos de la escena.
- La escena no se modifica; el informe referencia la instalación y el equipo, no la geometría.
- Si la escena o el equipo no existen, el informe se construye con alcance declarado y datos vacíos, sin inventar valores.
- La estación no accede a PostgreSQL ni al motor de reportes; la ruta es UI → API → históricos.

## 4. Escenarios

- R-SIM-01 identifica sesión, dominio de reloj, escala, semilla, origen, familia, variante y escenario.
- R-SIM-02 compara referencia y evaluación con métricas y condiciones declaradas.
- Los datos simulados mantienen `data_mode=simulado` y aviso visible en UI y PDF.
- Una comparación sin ambas sesiones publica `no_disponible`; no se completa con valores estimados.
- No se atribuye causalidad, ahorro ni mejora.

## 5. Pruebas ejecutadas

| Prueba | Resultado |
|---|---|
| `test_spatial_scope_and_scenario_comparison` — escena B39, informe R-ACT-01 y comparación R-SIM-02 | Superada |
| Verificación de `reference_samples=60` y `evaluation_samples=1` | Superada |
| Regresión de informes, exportaciones, API y UI | 4 informes, 3 exportaciones, 62 UI |
| `npm run build` | Superado |

La prueba crea una escena B39 en el almacén espacial, genera un informe con `spatial_id`, crea una segunda sesión de escenario y compara ambos escenarios con sus condiciones declaradas.

## 6. Presupuestos

- El alcance espacial añade una lectura de la escena y una unión de identificadores; no recorre la geometría.
- La comparación de escenarios usa las sesiones registradas y no duplica la lógica de simulación.
- La medición integrada de tiempos se consolida en B40.6.

## 7. Desviaciones y límites

- La asociación motor/accionamiento → activo histórico usa el activo único del banco virtual; una instalación multiactivo requerirá un mapa explícito.
- R-SIM-02 compara sesiones, no vuelve a ejecutar escenarios.
- La estación no crea ni modifica sesiones desde reportes.
- No se declara validación física ni seguridad funcional.

## 8. Conclusión

B40.5 queda **completado técnicamente, pendiente de aceptación formal**. Los informes respetan el alcance espacial y de escenario, identifican los datos simulados y no duplican la topología ni el control.

## 9. Historial

- **1.0 — 2026-12-06 — B40.5:** alcance espacial, contexto desde la estación, escenarios y comparación.
