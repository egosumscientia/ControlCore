# Contratos de reportes e históricos — B40.0

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Especificación normativa de los contratos de históricos y reportes
**Versión:** 1.1
**Estado:** Implementado y validado — B40.1–B40.6; pendiente de aceptación formal (DEC-B40-001)
**Fase:** Fase VIII — Reportes e históricos operativos
**Bloque:** B40.0 — exclusivamente documental y arquitectónico
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance y convenciones

Este documento define los cuatro contratos de datos del módulo B40:

1. `controlcore.history/1` — registro histórico, sesión, cobertura y envolvente de consulta.
2. `controlcore.report/1` — documento canónico de informe.
3. `controlcore.report.template/1` — catálogo y plantilla de informe.
4. `controlcore.report.export/1` — manifiesto de exportación CSV/ZIP/PDF.

Son contratos **de datos**, no de comportamiento físico ni de control. Ninguno contiene código ejecutable, SQL, expresiones, rutas de sistema, credenciales, comandos ni parámetros físicos aprobados. Ningún literal de contrato, esquema, identificador o formato de almacenamiento de otro producto forma parte de `controlcore.*`.

### 1.1. Convenciones comunes

| Convención | Regla |
|---|---|
| Codificación | UTF-8, normalización NFC |
| Fechas y horas | RFC 3339 con offset explícito; UTC en campos canónicos |
| Zona horaria | Identificador IANA obligatorio (`America/Bogota`) |
| Períodos | Semiabiertos `[start, end)`; `end > start` |
| Decimales | Cadena decimal exacta; se rechazan flotantes, `NaN` e `Infinity` |
| Unidades | Unidad SI o unidad aprobada del registro; sin unidad no hay valor numérico |
| Identificadores | `^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$`; estables e inmutables |
| Nulos | `null` explícito cuando el contrato lo admite; no se omite un campo obligatorio |
| Campos desconocidos | Se conservan si son aditivos; no se interpretan |
| Versión mayor | El literal `/N` es obligatorio; una versión mayor desconocida se rechaza |
| Digest | SHA-256 sobre la forma canónica, excluyendo el propio bloque `integrity` |
| Límites | Profundidad JSON ≤ 64; cadena ≤ 64 KiB; array ≤ 100.000; documento ≤ 64 MiB |

### 1.2. Tipos comunes

```json
{
  "decimal": "1234.56",
  "coverage": "0.98",
  "instant": "2026-12-06T08:00:00-05:00",
  "timezone": "America/Bogota",
  "period": {
    "start": "2026-12-01T00:00:00-05:00",
    "end": "2026-12-02T00:00:00-05:00",
    "timezone": "America/Bogota",
    "semi_open": true,
    "granularity": "day",
    "dst_fold": null
  },
  "scope": {
    "installation_id": "inst-01",
    "asset_ids": ["mtr-01"],
    "axis_ids": ["axis-x"],
    "spatial_id": "spatial-01"
  },
  "source": {
    "kind": "sample",
    "ref": "sample-000123",
    "revision": "1",
    "content_hash": "sha256:0000000000000000000000000000000000000000000000000000000000000000"
  },
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

Estados comunes:

| Campo | Valores | Significado |
|---|---|---|
| `status` | `completo`, `parcial`, `vacio`, `no_disponible`, `invalido` | Estado de la sección o del informe |
| `quality` | `valida`, `parcial`, `no_valida`, `no_calculable` | Calidad declarada del dato |
| `sample_status` | `valid`, `stale`, `invalid`, `absent` | Frescura de la muestra |
| `data_mode` | `fisico`, `simulado`, `desconocido` | Procedencia; no se infiere |
| `clock_domain` | `real`, `simulated`, `accelerated`, `paused` | Dominio del reloj |
| `uncertainty_status` | `cuantificada`, `no_cuantificada`, `no_disponible` | Incertidumbre declarada |

## 2. `controlcore.history/1` — registro histórico y consulta

### 2.1. Raíz de sesión

```json
{
  "schema_version": "controlcore.history/1",
  "session": {
    "session_id": "ses-20261206-001",
    "installation_id": "inst-01",
    "clock_domain": "real",
    "time_scale": "1",
    "seed": null,
    "origin": "real",
    "family": "bldc",
    "variant": "bldc-48v",
    "configuration_version": 12,
    "configuration_hash": "sha256:...",
    "scenario_ref": null,
    "started_ns": 0,
    "started_at": "2026-12-06T08:00:00-05:00",
    "ended_ns": null,
    "ended_at": null
  }
}
```

`origin` admite `real`, `simulado`, `banco`, `importado`. Una sesión no mezcla orígenes. `seed` es obligatorio cuando `clock_domain` es `simulated` o `accelerated`; se prohíbe inventar una semilla.

### 2.2. Muestra

```json
{
  "record_type": "sample",
  "sample_id": "sample-000123",
  "session_id": "ses-20261206-001",
  "installation_id": "inst-01",
  "asset_id": "mtr-01",
  "axis_id": "axis-x",
  "magnitude": "speed_rpm",
  "unit": "rpm",
  "time_ns": 120000000000,
  "wall_time": "2026-12-06T08:02:00.000-05:00",
  "sequence": 120,
  "value": "1498.7",
  "sample_status": "valid",
  "quality": "valida",
  "data_mode": "fisico",
  "source_kind": "core",
  "source_ref": "state.speed_rpm",
  "previous_hash": "sha256:...",
  "entry_hash": "sha256:..."
}
```

Reglas:

- `value` es cadena decimal o `null`; `null` exige `sample_status` distinto de `valid`.
- `sample_status=stale` conserva el último valor conocido y su instante de origen; no se presenta como actual.
- `sample_status=absent` no admite `value` numérico.
- `magnitude` usa el vocabulario del catálogo B7/B22/B39; no se crean magnitudes nuevas sin decisión.
- `unit` debe ser compatible con la magnitud; sin unidad aprobada, `value` es `null`.
- `time_ns` es monótono dentro de la sesión; `wall_time` no se usa para ordenar dentro de la misma sesión.
- La integridad encadena `previous_hash`/`entry_hash` dentro de la sesión y permite detectar pérdidas o alteraciones.

### 2.3. Intervalo de estado

```json
{
  "record_type": "state_interval",
  "interval_id": "state-000045",
  "session_id": "ses-20261206-001",
  "installation_id": "inst-01",
  "asset_id": "mtr-01",
  "axis_id": "axis-x",
  "state": "RUNNING",
  "state_code": 6,
  "start_ns": 90000000000,
  "end_ns": 150000000000,
  "start_at": "2026-12-06T08:01:30-05:00",
  "end_at": "2026-12-06T08:02:30-05:00",
  "quality": "valida",
  "data_mode": "fisico",
  "source_kind": "core",
  "source_ref": "state_transition"
}
```

- `start_ns < end_ns`; los intervalos de una misma sesión y equipo no se solapan.
- Un estado desconocido no se convierte en `DISABLED` ni en `RUNNING`.
- Las transiciones dentro de un hueco no se infieren; el intervalo se marca `parcial`.
- Los estados se toman de la máquina de estados B16; no se inventan estados nuevos.

### 2.4. Evento proyectado

```json
{
  "record_type": "event_projection",
  "event_id": "event-000987",
  "source_event_id": "evt-000987",
  "session_id": "ses-20261206-001",
  "installation_id": "inst-01",
  "asset_id": "mtr-01",
  "axis_id": null,
  "event_type": "protection",
  "severity": "trip",
  "state": "active",
  "code": "OVERCURRENT",
  "cause": "",
  "context": "",
  "correlation": "cmd-000321",
  "time_ns": 200000000000,
  "wall_time": "2026-12-06T08:03:20-05:00",
  "source_kind": "event_log",
  "source_ref": "evt-000987"
}
```

- El evento proyectado **referencia** `event_log`/`alarm_state`; no sustituye la fuente ni duplica su lógica.
- `cause` y `context` solo se copian si la fuente los declara; no se generan.
- Una alarma reconocida conserva `state=acknowledged`; no se convierte en resuelta.

### 2.5. Consulta

```json
{
  "schema_version": "controlcore.history/1",
  "query": {
    "installation_id": "inst-01",
    "asset_ids": ["mtr-01"],
    "axis_ids": [],
    "magnitudes": ["speed_rpm", "current_a"],
    "period": {
      "start": "2026-12-01T00:00:00-05:00",
      "end": "2026-12-02T00:00:00-05:00",
      "timezone": "America/Bogota",
      "semi_open": true,
      "granularity": "hour",
      "dst_fold": null
    },
    "shift_id": null,
    "scenario_ref": null,
    "clock_domain": "real",
    "data_modes": ["fisico"],
    "sample_statuses": ["valid", "stale"],
    "cursor": null,
    "limit": 500
  }
}
```

Reglas:

- `installation_id` es obligatorio salvo comparación multiinstalación autorizada.
- `period.timezone` es obligatorio; `dst_fold` debe declararse si el instante local es ambiguo.
- `limit` se acota al máximo del servidor; un valor superior se rechaza o se recorta de forma declarada, nunca en silencio.
- Los filtros se aplican donde exista la dimensión; un filtro no aplicable se rechaza con `HISTORY_FILTER_UNSUPPORTED`.
- No existe un comodín de instalación ni un período «todo el histórico».

### 2.6. Respuesta y cobertura

```json
{
  "schema_version": "controlcore.history/1",
  "query_ref": "qry-000045",
  "records": [],
  "coverage": {
    "expected_seconds": "86400",
    "covered_seconds": "84600",
    "ratio": "0.9792",
    "status": "parcial",
    "gaps": [
      {
        "start": "2026-12-01T12:00:00-05:00",
        "end": "2026-12-01T12:30:00-05:00",
        "cause": "database_unavailable",
        "quality": "no_valida"
      }
    ],
    "dropped_samples": 120,
    "unknown_boundaries": 2
  },
  "pagination": {
    "cursor": "eyJ0Ijo...",
    "truncated": true,
    "total_known": 14400
  },
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

- `ratio` está en `[0,1]` o es `null`; nunca se normaliza a 1.
- `gaps` declara causa conocida o `desconocida`; un hueco no equivale a estado detenido.
- `dropped_samples` y `unknown_boundaries` son obligatorios cuando se produjeron.
- `truncated=true` exige `cursor`; no se devuelve un parcial como completo.

### 2.7. Invariantes

| ID | Invariante |
|---|---|
| H-01 | `schema_version` exactamente `controlcore.history/1`. |
| H-02 | `session_id`, `installation_id`, `time_ns` y `sequence` presentes en toda muestra. |
| H-03 | `value` numérico solo con `unit` compatible y `sample_status=valid` o `stale` declarado. |
| H-04 | `absent` no lleva valor; `invalid` no se usa en cálculos. |
| H-05 | `data_mode` explícito; no se infiere de la sesión ni del nombre del equipo. |
| H-06 | Los intervalos no se solapan y tienen duración positiva. |
| H-07 | `coverage.ratio` en `[0,1]` o `null`; `null` no significa 1. |
| H-08 | `entry_hash` recalculable; un hash distinto invalida el registro. |
| H-09 | Ningún evento proyectado carece de `source_event_id`. |
| H-10 | No se aceptan claves duplicadas, IDs repetidos ni números no finitos. |

### 2.8. Canonicalización

- UTF-8, claves ordenadas, listas de alcance ordenadas canónicamente.
- Decimales como cadenas; enteros sin ceros a la izquierda.
- El digest de una respuesta excluye `pagination.cursor` y cualquier instante de generación; incluye registros, cobertura y consulta normalizada.
- El digest de sesión encadena los registros en orden `(time_ns, sequence)`.

## 3. `controlcore.report/1` — documento canónico de informe

### 3.1. Envolvente

```json
{
  "schema_version": "controlcore.report/1",
  "report_id": "sha256:...",
  "revision": 1,
  "content_hash": "sha256:...",
  "previous_revision": null,
  "generated_at": "2026-12-06T12:00:00-05:00",
  "generator": {"name": "ControlCore", "version": "0.40.0"},
  "template": {
    "template_id": "operativo-turno",
    "version": "1",
    "locale": "es-CO",
    "branding": {"name": "ControlCore", "logo_ref": "local:controlcore.svg"}
  },
  "families": ["R-OPE-01"],
  "scope": {
    "installation_id": "inst-01",
    "asset_ids": ["mtr-01"],
    "axis_ids": [],
    "spatial_id": "spatial-01"
  },
  "period": {
    "start": "2026-12-06T06:00:00-05:00",
    "end": "2026-12-06T14:00:00-05:00",
    "timezone": "America/Bogota",
    "semi_open": true,
    "granularity": "hour",
    "dst_fold": null
  },
  "options": {
    "include_simulated": false,
    "correction_state": "vigente",
    "detail": true
  },
  "summary": {
    "status": "completo",
    "metrics": [],
    "findings_count": 0,
    "coverage": "1",
    "data_modes": {"fisico": 1, "simulado": 0, "desconocido": 0}
  },
  "sections": [],
  "data_quality": {},
  "provenance": {},
  "limitations": [],
  "artifacts": []
}
```

Reglas:

- `report_id` = SHA-256 de `{schema_version, families, scope, period, options, template_ref}` normalizados; no incluye `generated_at`.
- `content_hash` = SHA-256 del contenido semántico canónico; excluye `content_hash`, `generated_at`, `revision`, `previous_revision` y `artifacts`.
- `revision` ≥ 1 e inmutable dentro del archivo. Una regeneración idéntica reutiliza revisión y registra el evento; un cambio de contenido crea una revisión nueva.
- `families` es única, ordenada y del catálogo aprobado.
- `options.correction_state` admite `vigente`, `historica`, `todas`; un cambio crea otra identidad lógica.
- `options.include_simulated=false` excluye `data_mode=simulado`; si se incluye, el documento lo muestra de forma visible.
- `status` global es el peor estado de las secciones según el orden `completo < parcial < vacio < no_disponible < invalido`.

### 3.2. Alcance

| Campo | Obligatorio | Regla |
|---|:-:|---|
| `installation_id` | sí salvo comparación autorizada | Aislamiento estricto; no cruza instalaciones |
| `installation_ids` | solo comparación | Lista explícita 2..N y `authorization_ref`; sin comodines |
| `asset_ids` | no | Equipos del catálogo B7/B22/B39 |
| `axis_ids` | no | Ejes de B37/B39 |
| `spatial_id` | no | Referencia a la escena B39; no duplica geometría |
| `boundary_ids` / `circuit_ids` | no | Referencia a conectividad B39 cuando exista |
| `scenario_ref` | no | Escenario B12/B21 con versión |
| `authorization_ref` | solo multiinstalación | Autorización explícita |

Las listas se ordenan canónicamente antes del hash. Un identificador desconocido se rechaza; no se crea silenciosamente.

### 3.3. Período, turno y granularidad

```json
{
  "period": {
    "start": "2026-12-01T00:00:00-05:00",
    "end": "2026-12-08T00:00:00-05:00",
    "timezone": "America/Bogota",
    "semi_open": true,
    "granularity": "day",
    "dst_fold": null,
    "shift_id": null
  }
}
```

- `shift_id` referencia un calendario de turnos versionado; no se presume un horario.
- Un turno que cruza medianoche conserva inicio y fin reales; el recorte se declara.
- Un cubo incompleto se marca `parcial` con su soporte efectivo.
- La granularidad `custom:<segundos>` exige un entero positivo.

### 3.4. Sección

| Campo | Tipo | Obligatorio | Regla |
|---|---|:-:|---|
| `section_id` | string | sí | Único en el documento |
| `family` | string | sí | Familia del catálogo (`R-OPE-01`, …) |
| `title` | string | sí | Texto localizado |
| `status` | string | sí | Estado de la sección |
| `period` | object | sí | Puede subdividir el período global |
| `scope` | object | sí | Puede acotar el alcance global |
| `metrics` | array | sí | Indicadores y totales |
| `series` | array | no | Series temporales |
| `tables` | array | no | Tablas de equipos, eventos o comparaciones |
| `findings` | array | no | Eventos, episodios y hallazgos de calidad |
| `quality` | object | sí | Cobertura, huecos, exclusiones y conflictos |
| `limitations` | array | sí | Limitaciones de la sección |
| `provenance` | object | sí | Referencias a sesiones, muestras y eventos |

### 3.5. Métrica

```json
{
  "metric_id": "operating_time",
  "label": "Tiempo en marcha",
  "magnitude": "time",
  "unit": "s",
  "aggregation": "sum",
  "value": "25200.00",
  "coverage": "1",
  "quality": "valida",
  "data_mode": "fisico",
  "denominator": null,
  "uncertainty": {
    "status": "no_cuantificada",
    "value": null,
    "unit": null,
    "method_ref": null
  },
  "support": {
    "start": "2026-12-06T06:00:00-05:00",
    "end": "2026-12-06T14:00:00-05:00"
  },
  "sources": [
    {"kind": "history", "ref": "ses-20261206-001", "revision": "1"}
  ],
  "limitations": []
}
```

Reglas:

- `value` es cadena decimal exacta o `null`; nunca `NaN`, `Infinity` ni cero sustituto.
- `aggregation` declara `sum`, `mean`, `max`, `min`, `count`, `weighted_mean`, `last` o `difference`.
- `coverage` y `quality` acompañan siempre al valor; no se omiten.
- `denominator` se declara cuando el indicador es un cociente; un denominador nulo produce `no_disponible`.
- `uncertainty` es obligatoria; una incertidumbre cuantificada exige unidad y método.
- `sources` no está vacío para todo valor no nulo.
- La unidad debe pertenecer al registro aprobado; sin unidad, `value=null` y `unit=null`.

### 3.6. Serie

```json
{
  "series_id": "speed_hourly",
  "metric_id": "speed_rpm",
  "unit": "rpm",
  "granularity": "hour",
  "method": "mean",
  "points": [
    {
      "start": "2026-12-06T06:00:00-05:00",
      "end": "2026-12-06T07:00:00-05:00",
      "value": "1498.70",
      "count": 3600,
      "coverage": "1",
      "quality": "valida"
    }
  ],
  "truncated": false,
  "cursor": null
}
```

- `points` ordenados por `start`; sin solapes.
- `count` es el número de muestras válidas usadas; no el número de filas devueltas.
- `truncated=true` exige `cursor` y se refleja en la limitación de la sección.
- Los puntos de un cubo parcial conservan su soporte efectivo y `quality=parcial`.

### 3.7. Tabla

```json
{
  "table_id": "assets_summary",
  "title": "Resumen por equipo",
  "columns": [
    {"key": "asset_name", "label": "Equipo", "type": "string", "unit": null},
    {"key": "running_time", "label": "Marcha", "type": "decimal", "unit": "s"}
  ],
  "rows": [
    {"asset_name": "Motor 1", "running_time": "25200.00"}
  ],
  "truncated": false,
  "row_count": 1
}
```

- Los tipos admitidos son `string`, `decimal`, `integer`, `timestamp` y `boolean`.
- Cada fila reconcilia con `row_count` o declara truncamiento.
- No se incluyen columnas de identificadores internos, hashes ni JSON en la presentación de usuario.
- El contenido de la tabla es el mismo que consume la UI y la exportación.

### 3.8. Hallazgo

| Campo | Tipo | Regla |
|---|---|---|
| `finding_id` | string | Estable y único |
| `kind` | string | `evento`, `episodio`, `proteccion`, `recuperacion`, `calidad`, `comparacion` |
| `severity` | string \| null | Solo si la fuente la declara |
| `state` | string | Estado observado; sin inventar cierre |
| `start`, `end` | string \| null | Soporte explícito |
| `title`, `description` | string | Descriptivos; sin causalidad no demostrada |
| `evidence_refs` | array | Muestras, eventos o sesiones que lo sustentan |
| `limitations` | array | Límites conocidos |
| `human_review` | string \| null | `pendiente`, `revisado`, `descartado` si aplica |

Un hallazgo sin evidencia no se publica. No se presenta como diagnóstico físico, fallo confirmado, ahorro ni certificación.

### 3.9. Calidad, procedencia y limitaciones

```json
{
  "data_quality": {
    "population": 86400,
    "included": 84600,
    "excluded": 1800,
    "coverage": "0.9792",
    "gaps": [],
    "stale": 120,
    "invalid": 30,
    "absent": 0,
    "duplicates": 0,
    "conflicts": 0,
    "data_modes": {"fisico": 84600, "simulado": 0, "desconocido": 0}
  },
  "provenance": {
    "input_revision_set": "sha256:...",
    "sessions": ["ses-20261206-001"],
    "configuration_versions": [12],
    "scenarios": [],
    "spatial_revisions": [],
    "validation_level": "sin_validacion"
  }
}
```

- `coverage` es `0..1` o `null`; no se normaliza a 1.
- `included + excluded` reconcilia con la población o se declara truncamiento.
- `validation_level` admiten `sin_validacion`, `virtual`, `laboratorio`, `industrial_declarada`; no se declara industria sin evidencia.
- `limitations` enumera cobertura parcial, datos simulados, sensores inválidos, calibración no verificada y cualquier otra causa conocida.
- `provenance.input_revision_set` es el hash canónico de las revisiones de entrada y permite reproducir el informe.

### 3.10. Artefactos

`artifacts` solo aparece en documentos archivados o con exportaciones registradas. Cada artefacto declara `{format, path, sha256, bytes, created_at}` y referencia el manifiesto `controlcore.report.export/1`. El hash del artefacto es adicional y no sustituye `content_hash`.

### 3.11. Invariantes

| ID | Invariante |
|---|---|
| R-01 | `schema_version` exactamente `controlcore.report/1`. |
| R-02 | `end > start`; zona IANA válida; `dst_fold` resuelto si es ambiguo. |
| R-03 | `coverage` en `[0,1]` o `null`. |
| R-04 | `value` numérico solo con `unit` aprobada y `sources` no vacío. |
| R-05 | Sin `NaN`, `Infinity`, claves duplicadas ni IDs repetidos. |
| R-06 | `content_hash` recalculable; un hash distinto invalida el documento. |
| R-07 | `content_hash` excluye `generated_at`, `revision`, `previous_revision` y `artifacts`. |
| R-08 | Toda sección tiene `status` y `quality`; no se omiten estados. |
| R-09 | Los conteos de hallazgos y filas reconcilian con sus listas o declaran truncamiento. |
| R-10 | `data_mode` explícito; un dato simulado no se presenta como físico. |
| R-11 | `denominator` nulo o cero produce `no_disponible`, no un valor inventado. |
| R-12 | Las listas de alcance están ordenadas canónicamente. |
| R-13 | `report_id` no incluye `generated_at`. |
| R-14 | Una versión mayor desconocida de contrato o plantilla se rechaza. |

### 3.12. Canonicalización e identidad

- Serialización UTF-8, claves ordenadas, decimales como cadenas, listas de alcance ordenadas.
- `content_hash` se calcula sobre el subconjunto semántico: envolvente sin `content_hash`, `generated_at`, `revision`, `previous_revision` y `artifacts`.
- `report_id` se calcula sobre `{schema_version, families, scope, period, options, template_ref}` normalizados.
- `template_ref` = `template_id@version`; `families` y listas se ordenan antes del hash.
- Una regeneración idéntica conserva `report_id` y `content_hash`; puede crear una nueva revisión archivada con `previous_revision`.
- Los valores energéticos, de potencia y de tiempo se conservan como decimales exactos; el redondeo es solo de presentación y se declara en la métrica.

### 3.13. Reglas de validación mínimas

| ID | Regla |
|---|---|
| V-R-01 | Campos obligatorios presentes; versión conocida. |
| V-R-02 | `report_id` y `content_hash` recalculables. |
| V-R-03 | Período semiabierto válido y zona IANA. |
| V-R-04 | Unidades y moneda compatibles con el registro; sin unidad no hay valor. |
| V-R-05 | Cobertura y calidad presentes en toda métrica y sección. |
| V-R-06 | Fuentes presentes para todo valor no nulo. |
| V-R-07 | Hallazgos con evidencia y conteo reconciliado. |
| V-R-08 | Tablas con columnas tipadas y filas reconciliadas. |
| V-R-09 | Sin identificadores internos ni datos personales en campos de presentación. |
| V-R-10 | `data_mode` explícito; datos simulados marcados. |
| V-R-11 | Comparaciones con mismas condiciones o `no_disponible`. |
| V-R-12 | Multiinstalación solo con lista explícita y autorización. |

## 4. `controlcore.report.template/1` — catálogo y plantilla

### 4.1. Catálogo

```json
{
  "schema_version": "controlcore.report.template/1",
  "catalog_version": "1",
  "locale": "es-CO",
  "families": [
    {
      "family": "R-OPE-01",
      "title": "Resumen de turno",
      "status": "disponible",
      "audiences": ["operator", "supervisor"],
      "sections": ["summary", "availability", "stops", "alarms"],
      "required_capabilities": ["states", "events"],
      "limitations": []
    }
  ]
}
```

`status` admite `disponible`, `parcial`, `no_disponible`. Se deriva de las capacidades y datos existentes; no se promete un informe que no puede alimentarse.

### 4.2. Plantilla

```json
{
  "schema_version": "controlcore.report.template/1",
  "template_id": "operativo-turno",
  "version": "1",
  "locale": "es-CO",
  "branding": {
    "name": "ControlCore",
    "logo_ref": "local:controlcore.svg",
    "footer": "ControlCore — makeAutomatic"
  },
  "defaults": {
    "granularity": "hour",
    "include_simulated": false,
    "detail": true
  },
  "sections": [
    {"family": "R-OPE-01", "order": 1, "options": {"series": true}},
    {"family": "R-ALR-01", "order": 2, "options": {"findings": true}}
  ]
}
```

Reglas:

- Solo se permiten familias y opciones del catálogo aprobado; no hay SQL, expresiones ni plantillas arbitrarias.
- `template_id` + `version` identifican la plantilla; una versión desconocida se rechaza.
- `logo_ref` es local; se prohíben URL externas, CDN, JavaScript y recursos no aprobados.
- La plantilla se valida antes de componer; un cambio incompatible exige una nueva versión mayor.
- El constructor de plantillas es local; guardar una plantilla en servidor exige operación autorizada y auditada (B40.3/B40.6).

### 4.3. Invariantes

| ID | Invariante |
|---|---|
| T-01 | `schema_version` exactamente `controlcore.report.template/1`. |
| T-02 | Familias únicas y del catálogo; orden explícito. |
| T-03 | Opciones dentro del rango aprobado; sin claves desconocidas ejecutables. |
| T-04 | `locale` válido; `es-CO` por defecto. |
| T-05 | Branding local y sin enlaces externos. |
| T-06 | Una plantilla no puede omitir las limitaciones ni la identificación del informe. |

## 5. `controlcore.report.export/1` — manifiesto de exportación

### 5.1. Estructura

```json
{
  "schema_version": "controlcore.report.export/1",
  "export_id": "exp-000123",
  "report_id": "sha256:...",
  "revision": 1,
  "content_hash": "sha256:...",
  "format": "csv",
  "created_at": "2026-12-06T12:05:00-05:00",
  "generator": {"name": "ControlCore", "version": "0.40.0"},
  "period": {},
  "scope": {},
  "filters": {},
  "files": [
    {"path": "report.csv", "sha256": "sha256:...", "bytes": 12345, "rows": 500}
  ],
  "limits": {
    "max_rows": 100000,
    "max_bytes": 50000000,
    "truncated": false
  },
  "limitations": []
}
```

Reglas:

- `format` admite `csv`, `zip`, `pdf`.
- `report_id`, `revision` y `content_hash` identifican el documento de origen; la exportación no crea un informe nuevo.
- `files` declara cada artefacto con SHA-256 y tamaño; el ZIP incluye `manifest.json` como primer archivo.
- `truncated=true` exige una limitación y no se presenta como exportación completa.
- El manifiesto no incluye rutas absolutas, credenciales ni datos personales.
- El nombre de archivo es descriptivo y saneado; no contiene UUID ni rutas internas.

### 5.2. Invariantes

| ID | Invariante |
|---|---|
| E-01 | `schema_version` exactamente `controlcore.report.export/1`. |
| E-02 | Todo archivo tiene SHA-256 y tamaño. |
| E-03 | El manifiesto referencia un informe y revisión existentes. |
| E-04 | `truncated` reconciliado con límites y limitaciones. |
| E-05 | CSV con escape de fórmulas; PDF sin recursos externos. |
| E-06 | ZIP determinista: orden estable, fechas fijas y sin metadatos volátiles. |

## 6. Versionado y migración

- La versión mayor forma parte del literal del contrato; una versión desconocida se rechaza.
- Un cambio incompatible crea `controlcore.history/2`, `controlcore.report/2`, `controlcore.report.template/2` o `controlcore.report.export/2`.
- Un cambio aditivo compatible conserva la versión y documenta el campo nuevo.
- Las migraciones PostgreSQL son aditivas; no se alteran columnas existentes de B17/B18/B39.
- Los documentos archivados conservan su versión y su hash; no se reescriben.
- La importación de un documento de versión mayor desconocida se rechaza de forma atómica.

## 7. Validación

### 7.1. Niveles

| Nivel | Alcance |
|---|---|
| Estructural | Tipos, campos obligatorios, límites, patrones y versión |
| Semántico | Período, zona, unidades, cobertura, calidad, identidad y reconciliación |
| Integridad | `report_id`, `content_hash`, `entry_hash` y SHA-256 de artefactos |
| Autorización | Instalación, alcance, rol y operación solicitada |
| Presentación | Sin identificadores internos, sin datos personales y con limitaciones |

### 7.2. Códigos mínimos

| Código | Causa |
|---|---|
| `HISTORY_SCHEMA_UNSUPPORTED` | Versión mayor desconocida |
| `HISTORY_PERIOD_INVALID` | `end <= start` o zona inválida |
| `HISTORY_TIMEZONE_AMBIGUOUS` | `dst_fold` requerido y ausente |
| `HISTORY_FILTER_UNSUPPORTED` | Filtro no aplicable |
| `HISTORY_COVERAGE_UNKNOWN` | Cobertura no calculable |
| `REPORT_SCHEMA_UNSUPPORTED` | Versión mayor desconocida |
| `REPORT_HASH_MISMATCH` | `content_hash` o `report_id` no recalculable |
| `REPORT_UNIT_MISSING` | Valor numérico sin unidad aprobada |
| `REPORT_SOURCE_MISSING` | Valor no nulo sin fuente |
| `REPORT_EMPTY` | Sin datos suficientes; estado `vacio` |
| `REPORT_LIMIT_EXCEEDED` | Período, filas, bytes o páginas |
| `REPORT_TEMPLATE_INVALID` | Familia u opción no permitida |
| `EXPORT_FORMULA_ESCAPED` | Celda escapada por seguridad (informativo) |
| `EXPORT_TRUNCATED` | Exportación parcial declarada |
| `EXPORT_PDF_UNAVAILABLE` | Motor PDF no disponible |

Un error de validación no devuelve SQL, rutas, credenciales, trazas ni contenido interno.

### 7.3. Perfiles

- **Histórico crudo:** muestras y estados con integridad y cobertura.
- **Informe operativo:** documento canónico completo, con secciones y calidad.
- **Exportación:** manifiesto y artefactos verificables.
- Un perfil no relaja las invariantes de otro.

## 8. Relación con la API y la persistencia

- La API valida y autoriza antes de componer o exportar.
- La persistencia guarda el documento canónico y sus artefactos; las respuestas derivadas se recalculan desde la fuente.
- `history_sample`, `history_state_interval` y `history_event_projection` son la base de consulta.
- `report_document` conserva `report_id`, `revision`, `content_hash`, período, alcance y payload.
- `report_export` conserva el manifiesto y los artefactos.
- Los contratos no dependen de nombres de tablas, columnas ni rutas de la API.
- La UI consume la misma estructura canónica que la exportación; no hay una segunda definición de indicadores.

## 9. Historial

- **1.0 — 2026-12-06 — B40.0:** definición de los contratos `controlcore.history/1`, `controlcore.report/1`, `controlcore.report.template/1` y `controlcore.report.export/1`; convenciones, invariantes, canonicalización, validación, versionado y relación con API/persistencia. Sin código funcional.
- **1.1 — 2026-12-06 — B40.6:** contratos implementados y validados en `history_contract.py`, `report_contract.py` y `report_export.py`; pruebas de identidad, hash, manifiesto y rechazo de documentos manipulados.
