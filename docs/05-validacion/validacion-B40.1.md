# Validación B40.1 — Adquisición y persistencia histórica

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B40.1
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B40.1 implementa la adquisición desacoplada, la cola acotada, la escritura por lotes, el descarte explícito, el esquema PostgreSQL aditivo, las muestras, los intervalos de estado, las sesiones, los eventos proyectados, la cobertura, la retención y el archivo verificado. No modifica el núcleo C++20 ni crea comandos.

## 2. Implementación

| Componente | Archivo | Responsabilidad |
|---|---|---|
| Contrato | `api/history_contract.py` | Validación, canonicalización, tiempo, decimales y cobertura |
| Persistencia | `api/history_store.py` | PostgreSQL e interfaz en memoria; esquema, consultas, retención y archivo |
| Adquisición | `api/history_acquisition.py` | Muestreo, cola acotada, lotes, estados y eventos |
| Servicio | `api/service.py` | Integración con el runtime y fachada de consulta |
| API | `api/main.py` | `/api/v1/history/*` y ciclo de vida de la adquisición |

## 3. Esquema

Tablas aditivas: `history_session`, `history_sample`, `history_state_interval`, `history_event_projection`, `history_gap`, `history_retention_policy`, `history_archive`, `report_document` y `report_export`. Índices por instalación/equipo/magnitud/tiempo, sesión/tiempo, BRIN por tiempo y por período de informe.

La cobertura se calcula desde la unión de intervalos y los huecos; no se persiste una tabla duplicada. Los eventos se proyectan con `source_event_id` y no sustituyen `event_log` ni `alarm_state`. Las alarmas conservan su fuente B18.

## 4. No bloqueo y descarte

- El muestreo corre en un hilo separado y solo lee el runtime.
- La cola es acotada (10.000 por defecto) y la escritura es por lotes (500 por defecto).
- Si la cola o PostgreSQL fallan, el registro se descarta, se incrementa el contador y se registra un hueco con causa.
- El estado `running`, `queued`, `dropped`, `written`, `last_error` y la sesión son visibles en `/api/v1/history/status`.
- La adquisición puede desactivarse con `CONTROLCORE_HISTORY_AUTOSTART=0`; las pruebas lo hacen para ser deterministas.

## 5. Pruebas ejecutadas

| Prueba | Resultado |
|---|---|
| `api/tests/test_history.py` — captura, muestras, estados, cobertura y contrato | 4 superadas |
| `api/tests/test_api.py` — regresión API | 13 superadas |
| `api/tests/test_reporting_postgres.py` — persistencia real y reinicio | 1 superada |
| `api/run_reporting_postgres_test.sh` — PostgreSQL 18.7 aislado | Ejecutado |
| Regresión API + espacial + históricos | 21 superadas |

La prueba PostgreSQL verifica que las muestras y los intervalos sobreviven a la recreación del servicio y que la sesión conserva instalación y rango temporal.

## 6. Retención y archivo

- Políticas por categoría: muestras 90 días, agregados 730, eventos 365, informes 1.825.
- `archive_and_purge` escribe un JSONL, calcula SHA-256, registra `history_archive` y solo entonces elimina las muestras seleccionadas.
- Sin archivo verificado no se borra.
- La prueba de retención archiva tres muestras, verifica el archivo y comprueba que la tabla queda vacía.

## 7. Desviaciones y límites

- Sin PostgreSQL, la API usa un almacén en memoria y declara `persistent=false`. No se presenta como persistencia duradera.
- El intervalo de estado se actualiza con cada captura mientras el estado no cambia; la consulta ve el intervalo vigente sin crear uno nuevo por muestra.
- La cobertura de muestras se calcula sobre los datos disponibles; la cobertura de estado se calcula sobre los intervalos. Ambas se distinguen.
- No se implementa todavía el motor de informes ni la UI; pertenecen a B40.2/B40.3.
- No se declara seguridad, PL/SIL ni aptitud industrial.

## 8. Conclusión

B40.1 queda **completado técnicamente, pendiente de aceptación formal**. La adquisición no bloquea el control, el descarte es visible, la persistencia real sobrevive al reinicio y la retención archiva antes de borrar.

## 9. Historial

- **1.0 — 2026-12-06 — B40.1:** adquisición, esquema, consultas, retención, archivo y pruebas.
