# Contratos de la Fase IX — B41.0

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Especificación normativa de los contratos de proyectos, dimensionamiento, aplicaciones, sintonización, secuencias y puesta en marcha
**Versión:** 1.1
**Estado:** B41.0 aceptado; B41.1–B46.4 implementados; Fase IX cerrada técnicamente y pendiente de aceptación formal
**Fase:** Fase IX
**Bloque:** B41.0 — exclusivamente documental y arquitectónico
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance y convenciones

Este documento define seis contratos de datos de la Fase IX:

1. `controlcore.project/1` — proyecto, instalación, equipos, configuraciones, revisiones, documentos, permisos y trazabilidad.
2. `controlcore.sizing/1` — estudio de dimensionamiento electromecánico, térmico y de selección.
3. `controlcore.application/1` — modelo funcional parametrizable de aplicación industrial.
4. `controlcore.tuning/1` — identificación, ajuste, estabilidad y comparación de controladores.
5. `controlcore.sequence/1` — documento SFC/GRAFCET y artefacto compilado.
6. `controlcore.commissioning/1` — protocolo, casos, ejecución, fallas, resultados y evidencia de puesta en marcha virtual.

Son contratos **de datos**, no de comportamiento físico, control ni protección. Ninguno contiene código ejecutable, SQL, expresiones arbitrarias, rutas de sistema, credenciales, comandos directos ni parámetros de seguridad aprobados. Ningún literal, esquema, identificador o formato de almacenamiento de otro producto forma parte de `controlcore.*`.

### 1.1. Convenciones comunes

| Convención | Regla |
|---|---|
| Codificación | UTF-8, normalización NFC |
| Fechas y horas | RFC 3339 con offset explícito; UTC en campos canónicos |
| Zona horaria | Identificador IANA obligatorio (`America/Bogota`) |
| Períodos | Semiabiertos `[start, end)`; `end > start` |
| Decimales | Cadena decimal exacta; se rechazan flotantes, `NaN` e `Infinity` |
| Unidades | Unidad SI o unidad aprobada; sin unidad no hay valor numérico |
| Identificadores | `^[A-Za-z0-9][A-Za-z0-9_.:-]{0,127}$`; estables e inmutables |
| Nulos | `null` explícito cuando el contrato lo admite; no se omite un campo obligatorio |
| Campos desconocidos | Se conservan si son aditivos; no se interpretan |
| Versión mayor | El literal `/N` es obligatorio; una versión mayor desconocida se rechaza |
| Digest | SHA-256 sobre la forma canónica, excluyendo el propio bloque `integrity` |
| Límites | Profundidad JSON ≤ 64; cadena ≤ 64 KiB; array ≤ 100.000; documento ≤ 64 MiB |

### 1.2. Envolvente común

Todo artefacto de ingeniería usa la misma envolvente:

```json
{
  "schema_version": "controlcore.<contrato>/1",
  "record_id": "prj-001",
  "revision": 1,
  "content_hash": "sha256:...",
  "previous_revision": null,
  "status": "borrador",
  "created_at": "2026-12-06T08:00:00-05:00",
  "created_by": "user-001",
  "approved_by": null,
  "approved_at": null,
  "provenance": {
    "origin": "humano",
    "tool": null,
    "source_refs": []
  },
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

Estados admitidos:

| Estado | Significado |
|---|---|
| `borrador` | Editable por el autor; no ejecutable |
| `en_revision` | Congelado para revisión; no editable |
| `aprobado` | Inmutable; puede publicarse o aplicarse por la vía autorizada |
| `obsoleto` | Sustituido por una revisión posterior; se conserva |
| `archivado` | Retirado de la selección; se conserva con su evidencia |

Reglas:

- `record_id` es estable y no cambia entre revisiones.
- `revision` es un entero ≥ 1, inmutable dentro del archivo.
- `content_hash` se calcula sobre el contenido semántico canónico; excluye `content_hash`, `created_at`, `approved_at` y `integrity`.
- Una revisión `aprobado` no se modifica. Un cambio crea una revisión nueva con `previous_revision`.
- `approved_by` y `approved_at` son obligatorios cuando `status=aprobado`.
- Un artefacto `borrador` no puede ejecutarse, aplicarse ni presentarse como resultado validado.

### 1.3. Tipos comunes

```json
{
  "decimal": "1234.56",
  "instant": "2026-12-06T08:00:00-05:00",
  "period": {
    "start": "2026-12-01T00:00:00-05:00",
    "end": "2026-12-02T00:00:00-05:00",
    "timezone": "America/Bogota",
    "semi_open": true
  },
  "ref": {
    "kind": "catalog_component",
    "id": "b22-motor-bldc-48v",
    "revision": "3",
    "content_hash": "sha256:..."
  },
  "scope": {
    "project_id": "prj-001",
    "installation_id": "inst-01",
    "asset_ids": ["mtr-01"],
    "axis_ids": ["axis-x"],
    "spatial_id": "spatial-01"
  },
  "uncertainty": {
    "status": "no_cuantificada",
    "value": null,
    "unit": null,
    "method_ref": null
  }
}
```

**Actualización IV-C (2026-12-07):** la sensibilidad de dimensionamiento publica el Jacobiano completo de `required_torque_nm`, `required_power_w`, `transmission_loss_w` y `motor_speed_rad_s` respecto de las nueve entradas físicas. La incertidumbre se clasifica como `cuantificada`, `nula`, `desconocida` o `inválida`; solo lo cuantificado entra en la suma y el resultado declara `completa`, `parcial` o `indeterminada`. Las correlaciones opcionales se declaran en `inputs.correlations` como `{first, second, coefficient}` con `|ρ|≤1`, y se aplica el término `2ρu_i u_j ∂f/∂x_i ∂f/∂x_j` de JCGM 100:2008. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-c`.

Clases de dato:

| Clase | Significado |
|---|---|
| `calculado` | Resultado determinista de una fórmula o algoritmo |
| `simulado` | Resultado de un modelo de simulación |
| `estimado` | Valor inferido con incertidumbre |
| `medido` | Valor de instrumentación o banco |
| `declarado` | Entrada del usuario o del catálogo |
| `seleccionado` | Componente elegido del catálogo B22 |

Dominios de validez:

| Valor | Significado |
|---|---|
| `nominal` | Dentro del dominio declarado |
| `condicional` | Válido solo bajo condiciones explícitas |
| `fuera_de_dominio` | Fuera del dominio; no apto para selección o aplicación |
| `desconocido` | No se pudo establecer |

## 2. `controlcore.project/1` — proyecto e instalaciones

### 2.1. Raíz

```json
{
  "schema_version": "controlcore.project/1",
  "record_id": "prj-001",
  "revision": 4,
  "content_hash": "sha256:...",
  "previous_revision": 3,
  "status": "aprobado",
  "created_at": "2026-12-06T08:00:00-05:00",
  "created_by": "user-001",
  "approved_by": "user-002",
  "approved_at": "2026-12-06T09:00:00-05:00",
  "project": {
    "project_id": "prj-001",
    "code": "LINEA-01",
    "name": "Línea de transporte y bobinado",
    "customer_ref": null,
    "timezone": "America/Bogota",
    "description": "Proyecto de ingeniería de la línea 1"
  },
  "scope": {
    "installation_ids": ["inst-01"],
    "asset_ids": ["mtr-01", "mtr-02"],
    "axis_ids": ["axis-x", "axis-y"]
  },
  "installations": [],
  "assets": [],
  "configurations": [],
  "scenarios": [],
  "documents": [],
  "permissions": [],
  "traceability": [],
  "provenance": {},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

### 2.2. Instalación

| Campo | Obligatorio | Regla |
|---|:-:|---|
| `installation_id` | sí | Único en el proyecto |
| `name` | sí | Texto localizado |
| `site` | no | Referencia descriptiva; no duplica geometría |
| `spatial_id` | no | Referencia a la escena B39 |
| `timezone` | sí | Zona IANA de la instalación |
| `asset_ids` | sí | Lista no vacía de equipos |
| `status` | sí | `activa`, `inactiva`, `archivada` |

La instalación **no contiene** coordenadas, símbolos, puertos ni topología: esos datos pertenecen a B39 y se referencian por `spatial_id`. Si la escena no existe, la referencia se rechaza; no se crea una escena implícita.

### 2.3. Equipo

| Campo | Obligatorio | Regla |
|---|:-:|---|
| `asset_id` | sí | Único en el proyecto |
| `name` | sí | Nombre operativo |
| `asset_kind` | sí | `motor`, `drive`, `sensor`, `actuator`, `load`, `controller`, `other` |
| `family` | no | Familia B7 cuando aplique |
| `variant` | no | Variante B7/B22 cuando aplique |
| `catalog_ref` | no | Referencia B22; obligatoria para componentes seleccionados |
| `configuration_ref` | no | Referencia a configuración B17 |
| `axis_ids` | no | Ejes asociados B37/B39 |
| `parent_asset_id` | no | Composición jerárquica; sin ciclos |
| `status` | sí | `activo`, `inactivo`, `retirado` |

Un equipo no puede declarar simultáneamente `catalog_ref` y datos de fabricante inventados. Si el catálogo no contiene el componente, se declara `sin_catalogo` y no se usa para selección.

### 2.4. Configuración y escenario

| Campo | Regla |
|---|---|
| `configuration_ref` | Referencia a `configuration_id` de B17; no copia parámetros |
| `scenario_ref` | Referencia a escenario B12/B21 con versión y hash |
| `simulation_ref` | Referencia a sesión simulada; no sustituye la sesión real |
| `binding_status` | `no_vinculado`, `vinculado`, `obsoleto` |

La Fase IX no duplica la configuración vigente ni el escenario. Si la referencia cambia, el artefacto queda `obsoleto` y requiere nueva revisión.

### 2.5. Documento

```json
{
  "document_id": "doc-001",
  "kind": "manual",
  "title": "Manual de instalación",
  "ref": "artifact:sha256:...",
  "sha256": "sha256:...",
  "bytes": 12345,
  "revision": "1",
  "access": "proyecto"
}
```

Los documentos son referencias con hash; no se incrustan binarios en el contrato. No se admiten rutas absolutas, credenciales ni enlaces externos no aprobados.

### 2.6. Permisos

```json
{
  "principal_id": "user-003",
  "capability": "project.write",
  "scope": {"project_id": "prj-001", "installation_ids": ["inst-01"]},
  "granted_by": "user-002",
  "granted_at": "2026-12-06T09:00:00-05:00",
  "expires_at": null
}
```

Reglas:

- Las capacidades pertenecen a la lista aprobada (§10 de la arquitectura).
- `scope` no puede exceder el ámbito del otorgante.
- Un permiso no concede mando, habilitación ni anulación de protecciones.
- La API aplica el permiso; la UI no es autoridad.

### 2.7. Trazabilidad

| Campo | Regla |
|---|---|
| `requirement_ref` | Identificador RF/RNF/SR/REQ aplicable |
| `artifact_ref` | Referencia a estudio, aplicación, sintonización, secuencia o protocolo |
| `evidence_ref` | Referencia a evidencia o informe B40 |
| `relation` | `satisface`, `verifica`, `depende_de`, `sustituye` |

La trazabilidad no se inventa: cada vínculo apunta a un identificador existente. Un requisito sin artefacto o evidencia se muestra como brecha.

### 2.8. Invariantes

| ID | Invariante |
|---|---|
| P-01 | `schema_version` exactamente `controlcore.project/1`. |
| P-02 | `record_id` = `project.project_id`; no cambia entre revisiones. |
| P-03 | `installation_id` y `asset_id` únicos; sin ciclos de composición. |
| P-04 | `catalog_ref` y `configuration_ref` existen o el artefacto se marca incompleto. |
| P-05 | `spatial_id` es referencia; no se duplica geometría ni topología. |
| P-06 | Una revisión `aprobado` es inmutable y conserva `content_hash`. |
| P-07 | Los permisos no conceden control ni protección. |
| P-08 | Los documentos tienen SHA-256 y tamaño. |
| P-09 | No se admiten comandos, mediciones ni parámetros de seguridad aprobados. |
| P-10 | Las listas de alcance se ordenan canónicamente antes del hash. |

## 3. `controlcore.sizing/1` — dimensionamiento

### 3.1. Raíz

```json
{
  "schema_version": "controlcore.sizing/1",
  "record_id": "siz-001",
  "revision": 2,
  "content_hash": "sha256:...",
  "previous_revision": 1,
  "status": "aprobado",
  "created_at": "2026-12-06T08:00:00-05:00",
  "created_by": "user-001",
  "approved_by": "user-002",
  "approved_at": "2026-12-06T09:00:00-05:00",
  "study": {
    "study_id": "siz-001",
    "project_id": "prj-001",
    "installation_id": "inst-01",
    "asset_id": "mtr-01",
    "axis_id": "axis-x",
    "purpose": "seleccion_motor",
    "method_version": "controlcore.sizing.method/1",
    "status": "aprobado"
  },
  "inputs": {},
  "assumptions": [],
  "calculations": [],
  "results": {},
  "selection": {},
  "validity": {},
  "evidence": [],
  "provenance": {},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

### 3.2. Entradas

| Grupo | Campos mínimos | Regla |
|---|---|---|
| Carga | `static_torque_nm`, `load_law`, `inertia_kg_m2`, `friction_nm`, `speed_profile` | Cada valor con clase, fuente y unidad |
| Transmisión | `ratio`, `efficiency`, `stages`, `backlash_declared` | Eficiencia en `(0,1]`; sin valores inventados |
| Ciclo de trabajo | `segments[]` con `duration_s`, `speed_rad_s`, `torque_nm` | Segmentos contiguos y positivos |
| Ambiente | `ambient_temperature_c`, `altitude_m`, `cooling` | Condiciones declaradas; no supuestas |
| Alimentación | `voltage_v`, `frequency_hz`, `phases` | Solo cuando aplique; sin valores por defecto no aprobados |
| Térmica | `resistance_k_per_w`, `time_constant_s`, `motor_efficiency`; opcional `motor_family` y su grupo eléctrico | `motor_family` en `dc`, `bldc`, `pmsm`, `induction`, `synchronous`, `stepper`, `srm`; cada familia exige su grupo completo (resistencia, constante de par o inductancias/corriente/flujo). Sin grupo, la pérdida en retención se declara insuficiente. `standstill_excitation` distingue reposo desenergizado y retención energizada |

Cada entrada declara:

```json
{
  "value": "12.5",
  "unit": "N*m",
  "data_class": "declarado",
  "source_ref": "catalog:b22-motor-bldc-48v",
  "validity": "nominal",
  "uncertainty": {"status": "no_cuantificada", "value": null, "unit": null, "method_ref": null}
}
```

### 3.3. Cálculos

| `calc_id` | Magnitud | Fórmula de referencia | Unidad |
|---|---|---|---|
| `power_required` | Potencia requerida | `P = T·ω` | W |
| `torque_acceleration` | Par de aceleración | `T = J·dω/dt` | N·m |
| `torque_total` | Par total | `T = T_aceleración + T_carga + T_fricción` | N·m |
| `inertia_reflected` | Inercia reflejada | `J_ref = J_motor + J_carga/i²` | kg·m² |
| `transmission_loss` | Pérdida de transmisión | Motorización: `P_salida·(1/η−1)`; generación: `|P|·(1−η)` | W |
| `braking_energy` | Energía de frenado | Misma dirección: `½J(ω₁²−ω₂²)`; cruce por cero: `½Jω₁²` | J |
| `braking_time` | Tiempo de frenado | `t = J(|ω₁|−|ω₂|)/T_freno`; cruce por cero hasta detención | s |
| `rms_torque` | Par eficaz | `T_rms = √(ΣT_k²·t_k/Σt_k)` | N·m |
| `thermal_rise` | Elevación térmica | RC de un nodo por tramos; primera pasada y régimen periódico | K |

La fórmula se identifica por `formula_ref`; **no se transporta código ejecutable**. El motor de cálculo implementa la fórmula versionada y registra su versión.

### 3.4. Resultados y validez

```json
{
  "results": {
    "required_power_w": {"value": "1250.00", "unit": "W", "data_class": "calculado", "validity": "nominal"},
    "required_torque_nm": {"value": "8.20", "unit": "N*m", "data_class": "calculado", "validity": "nominal"},
    "rms_torque_nm": {"value": "6.75", "unit": "N*m", "data_class": "calculado", "validity": "nominal"},
    "braking_energy_j": {"value": "450.00", "unit": "J", "data_class": "calculado", "validity": "nominal"}
  },
  "validity": {
    "domain": "nominal",
    "limits": ["speed <= 3000 rpm", "ambient <= 40 C"],
    "warnings": []
  }
}
```

Un resultado `fuera_de_dominio` se conserva con su advertencia y **no se usa para selección**. No se redondea para ocultar una violación de límite.

### 3.5. Selección

```json
{
  "selection": {
    "status": "propuesta",
    "components": [
      {
        "role": "motor",
        "catalog_ref": {"kind": "catalog_component", "id": "b22-motor-bldc-48v", "revision": "3"},
        "checks": [
          {"check_id": "torque_margin", "required": "8.20", "offered": "12.00", "unit": "N*m", "margin": "1.46", "verdict": "cumple"}
        ],
        "selection_class": "seleccionado",
        "limitations": []
      }
    ],
    "alternatives": [],
    "approved_by": null
  }
}
```

Reglas:

- Toda selección referencia B22 o una fuente declarada y versionada.
- Un margen se calcula, no se estima visualmente.
- Una comprobación `no_cumple` impide declarar la selección como válida.
- La selección es una **propuesta calculada**; no es una compra, una certificación ni una validación física.

### 3.6. Invariantes

| ID | Invariante |
|---|---|
| S-01 | `schema_version` exactamente `controlcore.sizing/1`. |
| S-02 | Todo valor numérico tiene unidad y clase de dato. |
| S-03 | Toda entrada tiene fuente; no hay valores por defecto no aprobados. |
| S-04 | Toda salida declara `formula_ref` y versión de método. |
| S-05 | Un resultado fuera de dominio no se usa para selección. |
| S-06 | Toda selección referencia un componente existente del catálogo. |
| S-07 | Mismo conjunto de entradas y versión produce el mismo resultado. |
| S-08 | No se inventan datos de fabricante, eficiencias ni curvas. |
| S-09 | La selección no declara aptitud física ni conformidad. |
| S-10 | Los cálculos conservan la trazabilidad a entradas y supuestos. |

## 4. `controlcore.application/1` — aplicaciones industriales

### 4.1. Raíz

```json
{
  "schema_version": "controlcore.application/1",
  "record_id": "app-001",
  "revision": 1,
  "content_hash": "sha256:...",
  "previous_revision": null,
  "status": "aprobado",
  "created_at": "2026-12-06T08:00:00-05:00",
  "created_by": "user-001",
  "approved_by": "user-002",
  "approved_at": "2026-12-06T09:00:00-05:00",
  "application": {
    "application_id": "app-001",
    "kind": "conveyor",
    "project_id": "prj-001",
    "installation_id": "inst-01",
    "asset_id": "mtr-01",
    "axis_id": null,
    "model_version": "controlcore.application.conveyor/1",
    "status": "aprobado"
  },
  "parameters": {},
  "load_model": {},
  "operating_envelope": {},
  "constraints": {},
  "simulation_binding": {},
  "interface": {},
  "validity": {},
  "provenance": {},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

### 4.2. Tipos admitidos

| `kind` | Parámetros mínimos | Ley de carga |
|---|---|---|
| `conveyor` | masa transportada, velocidad de banda, fricción, inclinación, radio de polea, relación y eficiencia de reductor | Par constante + fricción + componente gravitatoria |
| `pump` | caudal, altura, densidad, eficiencia, altura estática, rango de afinidad | `Q ∝ n`, `H ∝ n²`, `P ∝ n³` dentro del dominio |
| `fan` | caudal, presión, densidad, eficiencia, rango de afinidad | `Q ∝ n`, `H ∝ n²`, `P ∝ n³` dentro del dominio |
| `compressor` | tipo funcional, caudal, presiones absolutas, eficiencia, régimen; opcional `thermodynamic_model` (`flow_work`, `isentropic`, `polytropic`), `suction_temperature_k`, `specific_heat_ratio`, `gas_constant_j_kg_k` | `flow_work`: QΔp delimitado; isentrópico/politrópico: gas ideal con `c_p` constante, trabajo específico, potencia, par y temperatura de descarga |
| `hoist` | masa, gravedad, radio, contrapeso, freno, velocidad | Par gravitatorio `T = m·g·r` + inercia |
| `positioning` | masa, inercia, carrera, aceleración, desaceleración, dwell, precisión, `drive_radius_m` o `angular_acceleration_rad_s2` | Perfil de movimiento y par de aceleración `T = J_m·α + T_f` |
| `winding` | tensión, rango de radio, ancho, velocidad de línea, inercia, conicidad | `T = F·r(t)` con radio variable |
| `multi_axis` | ejes, relación cinemática, tolerancia de sincronización, acoplamientos | Coordinación y error de seguimiento |

Los parámetros concretos se validan contra un esquema versionado por `kind`. **No se inventan valores por defecto**; un parámetro ausente impide la validación.

### 4.3. Ley de carga

```json
{
  "load_model": {
    "law": "constant_plus_quadratic",
    "coefficients": [
      {"name": "constant_torque_nm", "value": "5.00", "unit": "N*m", "data_class": "declarado"},
      {"name": "quadratic_torque_nm_s2", "value": "0.002", "unit": "N*m*s2", "data_class": "declarado"}
    ],
    "speed_range_rad_s": {"min": "0", "max": "157.08"},
    "direction": "bidireccional",
    "validity": "nominal"
  }
}
```

La ley se evalúa de forma determinista dentro del rango declarado. Fuera de él, el resultado es `fuera_de_dominio`.

### 4.4. Envolvente y restricciones

| Campo | Regla |
|---|---|
| `max_speed_rad_s` | Límite declarado; no se infiere del motor |
| `max_torque_nm` | Límite declarado; no sustituye B15 |
| `max_power_w` | Límite declarado |
| `max_acceleration_rad_s2` | Límite declarado |
| `temperature_range_c` | Rango ambiental declarado |
| `duty_cycle` | Ciclo de trabajo referenciado o declarado |
| `interlocks` | Referencias a B15/B16; no se duplican |

La envolvente de la aplicación **no anula** los límites de B15 ni los de B22. Es una restricción de diseño, no una protección.

### 4.5. Vínculo de simulación

```json
{
  "simulation_binding": {
    "model_ref": {"kind": "b7_model", "id": "bldc-48v", "revision": "1"},
    "scenario_ref": {"kind": "scenario", "id": "scn-001", "revision": "2"},
    "seed": 12345,
    "clock_domain": "simulated",
    "time_scale": "1",
    "data_mode": "simulado"
  }
}
```

El vínculo no duplica el modelo B7/B9 ni el escenario B12/B21. Si falta la semilla en un escenario simulado, se rechaza; no se inventa.

### 4.6. Invariantes

| ID | Invariante |
|---|---|
| A-01 | `schema_version` exactamente `controlcore.application/1`. |
| A-02 | `kind` pertenece al catálogo aprobado; el esquema de parámetros corresponde al `kind`. |
| A-03 | Todo parámetro tiene unidad, clase y fuente. |
| A-04 | La ley de carga declara rango y validez. |
| A-05 | La envolvente no sustituye B15 ni B22. |
| A-06 | El vínculo de simulación referencia modelo y escenario existentes. |
| A-07 | Un escenario simulado declara semilla y dominio de reloj. |
| A-08 | No se duplican modelos físicos, geometría ni topología. |
| A-09 | La aplicación no contiene comandos ni accesos directos a hardware. |
| A-10 | Los parámetros multieje declaran coordinación y tolerancia. |

## 5. `controlcore.tuning/1` — sintonización

### 5.1. Raíz

```json
{
  "schema_version": "controlcore.tuning/1",
  "record_id": "tun-001",
  "revision": 1,
  "content_hash": "sha256:...",
  "previous_revision": null,
  "status": "aprobado",
  "created_at": "2026-12-06T08:00:00-05:00",
  "created_by": "user-001",
  "approved_by": "user-002",
  "approved_at": "2026-12-06T09:00:00-05:00",
  "study": {
    "tuning_id": "tun-001",
    "project_id": "prj-001",
    "installation_id": "inst-01",
    "asset_id": "mtr-01",
    "axis_id": "axis-x",
    "mode": "virtual_bench",
    "controller": "pi_speed",
    "objective": "tracking_and_disturbance",
    "method_version": "controlcore.tuning.method/1",
    "status": "aprobado"
  },
  "plant_model": {},
  "experiment": {},
  "algorithm": {},
  "results": {},
  "validation": {},
  "comparison": [],
  "application": {},
  "validity": {},
  "provenance": {},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

### 5.2. Modos

| Modo | Uso | Requisito |
|---|---|---|
| `offline` | Datos existentes o simulación | Sin acceso a planta |
| `virtual_bench` | Banco virtual B12/B21 | Semilla, modelo y límites declarados |
| `commissioning` | Puesta en marcha autorizada | Modo seguro, supervisión y autorización |
| `production` | **No autorizado en B41.0** | Requiere análisis de riesgos y aprobación expresa |

### 5.3. Modelo de planta

| Campo | Regla |
|---|---|
| `model_ref` | Referencia B7/B9 o modelo identificado |
| `structure` | `first_order`, `second_order`, `arx`, `transfer_function` u otro aprobado |
| `order` | Entero positivo |
| `parameters` | Valores con unidad, clase e incertidumbre |
| `validity` | Rango de frecuencia, amplitud y velocidad |
| `source` | `identificado`, `declarado`, `simulado` |

El modelo identificado no se presenta como modelo físico validado. Su validez se limita a la región excitada.

### 5.4. Experimento

```json
{
  "experiment": {
    "excitation": "step",
    "amplitude": {"value": "0.10", "unit": "1", "data_class": "declarado"},
    "duration_s": "20",
    "sample_period_s": "0.001",
    "seed": 12345,
    "safety_limits": {
      "max_speed_rad_s": "157.08",
      "max_current_a": "10.00",
      "max_temperature_c": "80"
    }
  }
}
```

Reglas:

- La excitación respeta los límites de B15 y de la aplicación.
- Un experimento sin límites de seguridad se rechaza.
- La duración y el período de muestreo se declaran; no se infieren.
- La semilla es obligatoria cuando hay ruido o simulación.
- **Restricción computacional (DEC-ROB-04-001 / CC-ROB-04):** `duration_s / sample_period_s` no puede exceder 1 000 000 de pasos; el exceso se rechaza con `TUNING_VALUE_INVALID`, sin truncamiento silencioso. Es un límite operativo, no físico, y no autoriza uso industrial en tiempo real.

### 5.5. Algoritmo y resultados

| Campo | Regla |
|---|---|
| `name` | Algoritmo aprobado (`least_squares`, `frequency_response`, `imc`, `ziegler_nichols`, `optimization`) |
| `version` | Versión determinista |
| `objective` | `tracking`, `disturbance`, `stability`, `mixed` u otro aprobado |
| `constraints` | Límites de ganancia, saturación, banda, sobreimpulso |
| `convergence` | Tolerancia, máximo de iteraciones y criterio |
| `gains` | `kp`, `ki`, `kd` con unidad y límites |
| `margins` | Margen de ganancia y fase en dB/grados |
| `transient` | Sobreimpulso, asentamiento, tiempo de subida |
| `disturbance` | Rechazo y recuperación |

Una propuesta de sintonización no se considera válida si:

- no declara márgenes de estabilidad;
- viola un límite de actuador o de protección;
- no converge dentro del criterio declarado;
- no fue validada en los casos declarados;
- no declara su dominio de validez.

### 5.6. Aplicación

```json
{
  "application": {
    "configuration_ref": {"kind": "b17_configuration", "id": "cfg-001", "revision": "12"},
    "requires_approval": true,
    "applied": false,
    "verification": {
      "status": "pendiente",
      "method": "step_response",
      "evidence_ref": null
    }
  }
}
```

La aplicación de ganancias sigue el camino B17: criticidad, autorización, estado seguro, verificación y reversión. B44 **no escribe** directamente en B14 ni en el controlador.

### 5.7. Invariantes

| ID | Invariante |
|---|---|
| T-01 | `schema_version` exactamente `controlcore.tuning/1`. |
| T-02 | Todo estudio declara modo, modelo, experimento, algoritmo y validación. |
| T-03 | No se proponen ganancias sin márgenes de estabilidad. |
| T-04 | No se aplica una sintonización sin B17 y autorización. |
| T-05 | `mode=production` no está autorizado por B41.0. |
| T-06 | La excitación respeta los límites de B15 y de la aplicación. |
| T-07 | El modelo declara su dominio de validez. |
| T-08 | Misma entrada, semilla y versión producen el mismo resultado. |
| T-09 | La comparación usa las mismas condiciones o declara la diferencia. |
| T-10 | No se declara estabilidad absoluta ni aptitud física. |

## 6. `controlcore.sequence/1` — secuencias SFC/GRAFCET

### 6.1. Raíz

```json
{
  "schema_version": "controlcore.sequence/1",
  "record_id": "seq-001",
  "revision": 3,
  "content_hash": "sha256:...",
  "previous_revision": 2,
  "status": "aprobado",
  "created_at": "2026-12-06T08:00:00-05:00",
  "created_by": "user-001",
  "approved_by": "user-002",
  "approved_at": "2026-12-06T09:00:00-05:00",
  "sequence": {
    "sequence_id": "seq-001",
    "project_id": "prj-001",
    "installation_id": "inst-01",
    "language": "sfc",
    "profile": "controlcore.sfc/1",
    "standard_ref": "IEC 61131-3 SFC; IEC 60848 GRAFCET",
    "status": "aprobado"
  },
  "interface": {},
  "steps": [],
  "transitions": [],
  "branches": [],
  "timing": {},
  "semantics": {},
  "compiled": {},
  "supervision": {},
  "provenance": {},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

### 6.2. Interfaz

| Campo | Regla |
|---|---|
| `inputs[]` | Variables de entrada con tipo, unidad y `source_ref` (B16/B19/B39) |
| `outputs[]` | Acciones simbólicas con `command_ref` a B16; no direcciones de hardware |
| `internal_vars[]` | Variables internas tipadas; sin punteros |
| `io_mapping` | Referencias declaradas; no duplica el mapa de B16/B19 |
| `axis_refs[]` | Ejes B37/B39 cuando aplique |

Las entradas inválidas, obsoletas o ausentes no se interpretan como verdaderas. La secuencia no lee registros de potencia ni sensores crudos por fuera de las interfaces declaradas.

### 6.3. Etapas y acciones

```json
{
  "steps": [
    {
      "step_id": "s0",
      "name": "Inicio",
      "initial": true,
      "actions": [
        {"qualifier": "N", "action_ref": "cmd-enable", "duration_ms": null},
        {"qualifier": "L", "action_ref": "cmd-lamp", "duration_ms": null}
      ]
    }
  ]
}
```

Cualificadores admitidos por el perfil `controlcore.sfc/1`: `N`, `S`, `R`, `L`, `D`, `P`, `SD`, `DS`, `SL`. El perfil no implementa cualificadores no declarados.

### 6.4. Transiciones

```json
{
  "transitions": [
    {
      "transition_id": "t0",
      "source_step_ids": ["s0"],
      "target_step_ids": ["s1"],
      "condition": {
        "expression_ref": "expr-001",
        "expression": {
          "op": "and",
          "args": [
            {"op": "eq", "left": {"var": "start_pressed"}, "right": {"const": true}},
            {"op": "ge", "left": {"var": "speed_rad_s"}, "right": {"const": "0.1"}}
          ]
        }
      }
    }
  ]
}
```

El subconjunto de expresiones admite: `and`, `or`, `not`, `eq`, `ne`, `lt`, `le`, `gt`, `ge`, aritmética básica, comparación de variables tipadas, constantes y temporizadores declarados. **No admite** llamadas arbitrarias, acceso a memoria, escritura de salidas, SQL, eval, bucles no acotados ni código ejecutable.

### 6.5. Paralelismo y temporización

| Campo | Regla |
|---|---|
| `branches[].type` | `parallel`, `alternative`, `simultaneous` |
| `branches[].branch_ids` | Referencias a ramas; sin ciclos |
| `branches[].synchronization` | `all`, `any` o `declared`; explícito |
| `timing.scan_period_ms` | Período de ejecución; compatible con B13 |
| `timing.time_base_ms` | Base de temporizadores |
| `timing.watchdog_ms` | Vigilancia; expiración produce estado seguro |
| `semantics.firing_policy` | `deterministic_single_scan` |
| `semantics.max_transitions_per_scan` | Entero positivo; acota el trabajo |

La semántica de disparo es determinista: se evalúan transiciones en orden declarado, se dispara como máximo el número permitido por scan y se registra el orden. Un conflicto no se resuelve por azar.

### 6.6. Artefacto compilado

```json
{
  "compiled": {
    "artifact_ref": "artifact:sha256:...",
    "sha256": "sha256:...",
    "compiler_version": "controlcore.sfc.compiler/1",
    "source_hash": "sha256:...",
    "bytecode_version": "1",
    "validated": true
  }
}
```

El artefacto compilado es inmutable y se verifica antes de ejecutar. Si el hash no coincide, se rechaza. El runtime no compila en producción.

### 6.7. Invariantes

| ID | Invariante |
|---|---|
| Q-01 | `schema_version` exactamente `controlcore.sequence/1`. |
| Q-02 | Exactamente una etapa inicial; todas las etapas alcanzables. |
| Q-03 | Toda transición tiene origen, destino y condición. |
| Q-04 | No hay conflicto de acciones incompatible en la misma etapa. |
| Q-05 | Las ramas paralelas declaran sincronización y no tienen ciclos. |
| Q-06 | Las expresiones pertenecen al subconjunto aprobado; no hay código arbitrario. |
| Q-07 | Las salidas son simbólicas y se resuelven por B16. |
| Q-08 | B15 conserva prioridad absoluta; la secuencia no puede anularla. |
| Q-09 | El artefacto compilado tiene hash verificable. |
| Q-10 | Un watchdog expirado produce estado seguro, no reinicio automático. |
| Q-11 | Las entradas inválidas no se interpretan como verdaderas. |
| Q-12 | No se declara conformidad con IEC 61131-3 ni IEC 60848. |

## 7. `controlcore.commissioning/1` — puesta en marcha virtual

### 7.1. Raíz

```json
{
  "schema_version": "controlcore.commissioning/1",
  "record_id": "prt-001",
  "revision": 1,
  "content_hash": "sha256:...",
  "previous_revision": null,
  "status": "aprobado",
  "created_at": "2026-12-06T08:00:00-05:00",
  "created_by": "user-001",
  "approved_by": "user-002",
  "approved_at": "2026-12-06T09:00:00-05:00",
  "protocol": {
    "protocol_id": "prt-001",
    "project_id": "prj-001",
    "installation_id": "inst-01",
    "objective": "aceptacion_virtual_linea_1",
    "scope": {"asset_ids": ["mtr-01"], "axis_ids": ["axis-x"]},
    "mode": "virtual",
    "safety": "sin_energizacion",
    "roles": ["tecnico", "administrador"],
    "status": "aprobado"
  },
  "preconditions": [],
  "cases": [],
  "execution": {},
  "results": [],
  "verdict": {},
  "evidence": [],
  "provenance": {},
  "integrity": {"algorithm": "SHA-256", "digest": "hex"}
}
```

### 7.2. Precondiciones y casos

| Campo | Regla |
|---|---|
| `preconditions[]` | Condiciones verificables: configuración, escena, escenario, versión de modelo, permisos |
| `cases[].case_id` | Único en el protocolo |
| `cases[].scenario_ref` | Referencia B12/B21 con versión y hash |
| `cases[].setup` | Estado inicial declarado |
| `cases[].steps` | Acciones observables; sin acceso directo a hardware |
| `cases[].expected` | Resultado esperado con unidad y tolerancia |
| `cases[].abort_conditions` | Condiciones de aborto seguro |
| `cases[].evidence_required` | Evidencia mínima para emitir veredicto |

Una expectativa sin tolerancia no permite un veredicto cuantitativo. Una tolerancia no puede ser tan amplia que haga pasar cualquier resultado; se justifica.

**Restricción computacional (DEC-ROB-04-001 / CC-ROB-04):** las muestras del horizonte `ceil(duration_ms/sample_period_ms)+1` no pueden exceder 1 000 000; el exceso se rechaza con `COMMISSIONING_CASE_INVALID`, sin truncamiento silencioso. Es un límite operativo, no físico, y no autoriza uso industrial en tiempo real.

**Actualización IV-C (2026-12-07):** en `core_family` la unidad esperada debe coincidir con `speed_rpm→rpm`, `current_a→A`, `position_rad→rad`, `bus_voltage_v→V` o `motor_temperature_c→degC`; una métrica sintética no puede declararse sobre el núcleo. El horizonte se muestrea en `0..duration_ms`, incluido un paso final parcial, sin avanzar después de la última muestra. Un aborto se evalúa tras la muestra y detiene la ejecución antes del siguiente avance; la traza truncada publica causa, instante y estado final. La regla de decisión es `|observado−esperado|≤tolerancia`, sin guarda ni incertidumbre metrológica, y así se declara. Evidencia en `docs/05-validacion/matriz-cientifica-fundamento-iv.md#intervencion-iv-c`.

### 7.3. Ejecución

```json
{
  "execution": {
    "run_id": "run-001",
    "protocol_ref": {"kind": "commissioning_protocol", "id": "prt-001", "revision": "1"},
    "session_id": "ses-20261206-001",
    "seed": 12345,
    "clock_domain": "simulated",
    "time_scale": "1",
    "data_mode": "simulado",
    "started_at": "2026-12-06T10:00:00-05:00",
    "ended_at": "2026-12-06T10:05:00-05:00",
    "operator_ref": "user-001"
  }
}
```

Reglas:

- Una ejecución virtual declara `mode=virtual` y `data_mode=simulado`.
- Una ejecución física requiere `mode=fisico`, autorización separada y análisis de riesgos; **no está autorizada por B41.0**.
- La semilla y el dominio de reloj se conservan para reproducibilidad.
- Una ejecución no modifica el protocolo aprobado.

### 7.4. Resultados y veredicto

| Campo | Regla |
|---|---|
| `case_id` | Referencia al caso |
| `status` | `pass`, `fail`, `inconclusive`, `not_run` |
| `observed` | Valor observado con unidad |
| `expected` | Valor esperado con unidad |
| `deviation` | Diferencia calculada; no estimada |
| `evidence_refs` | Evidencias que sustentan el resultado |
| `verdict` | `pass` solo con evidencia y dentro de tolerancia |

Un caso sin evidencia no puede ser `pass`. Un caso no ejecutado es `not_run`, no `pass` por omisión. Un resultado `inconclusive` conserva la causa.

### 7.5. Evidencia

```json
{
  "evidence_id": "ev-001",
  "kind": "trace",
  "ref": "artifact:sha256:...",
  "sha256": "sha256:...",
  "bytes": 123456,
  "captured_at": "2026-12-06T10:05:00-05:00",
  "source": "B21/B39/B40",
  "immutable": true
}
```

La evidencia es inmutable y verificable. No se aceptan rutas absolutas, credenciales ni contenido no relacionado con el caso.

### 7.6. Invariantes

| ID | Invariante |
|---|---|
| C-01 | `schema_version` exactamente `controlcore.commissioning/1`. |
| C-02 | Todo caso declara expectativa, tolerancia y evidencia mínima. |
| C-03 | `pass` exige evidencia y cumplimiento de tolerancia. |
| C-04 | `not_run` no se presenta como `pass`. |
| C-05 | La ejecución virtual declara semilla, dominio de reloj y modo de dato. |
| C-06 | La inyección de fallas solo se permite en simulación o banco virtual autorizado. |
| C-07 | La ejecución física requiere autorización separada. |
| C-08 | El protocolo aprobado no se modifica durante la ejecución. |
| C-09 | La evidencia tiene SHA-256 y tamaño. |
| C-10 | No se declara aceptación industrial, PL/SIL ni conformidad. |

## 8. Canonicalización e identidad

- Serialización UTF-8, claves ordenadas y listas de alcance ordenadas canónicamente.
- Decimales como cadenas; enteros sin ceros a la izquierda.
- `content_hash` se calcula sobre el contenido semántico, excluyendo `content_hash`, `created_at`, `approved_at` e `integrity`.
- `record_id` no cambia entre revisiones; la identidad lógica no incluye la fecha de generación.
- Una regeneración idéntica conserva `record_id` y `content_hash`; puede crear una revisión archivada con `previous_revision`.
- Los documentos archivados conservan su versión y su hash; no se reescriben.

## 9. Validación

### 9.1. Niveles

| Nivel | Alcance |
|---|---|
| Estructural | Tipos, campos obligatorios, límites, patrones y versión |
| Semántico | Unidades, referencias, dominios, revisiones, coherencia y reconciliación |
| Integridad | `content_hash`, `previous_revision`, artefactos y evidencias |
| Autorización | Proyecto, instalación, rol, capacidad y operación |
| Presentación | Sin identificadores internos, datos personales ni detalles de implementación |

### 9.2. Códigos mínimos

| Código | Causa |
|---|---|
| `PROJECT_SCHEMA_UNSUPPORTED` | Versión mayor desconocida |
| `PROJECT_REFERENCE_MISSING` | Referencia a instalación, equipo, catálogo o configuración inexistente |
| `PROJECT_REVISION_CONFLICT` | Guardado sobre una revisión que no es la cabeza |
| `PROJECT_IMMUTABLE` | Intento de modificar una revisión aprobada |
| `PROJECT_PERMISSION_DENIED` | Capacidad insuficiente |
| `SIZING_UNIT_MISSING` | Valor numérico sin unidad |
| `SIZING_INPUT_UNSOURCED` | Entrada sin fuente declarada |
| `SIZING_OUT_OF_DOMAIN` | Resultado fuera del dominio |
| `SIZING_CATALOG_MISSING` | Selección sin referencia de catálogo |
| `SIZING_UNCERTAINTY_INVALID` | Incertidumbre o correlación mal declarada |
| `APPLICATION_KIND_UNSUPPORTED` | Tipo de aplicación no aprobado |
| `APPLICATION_PARAMETER_INVALID` | Parámetro ausente, fuera de rango o sin unidad |
| `TUNING_UNSAFE_MODE` | Modo no autorizado o sin límites de seguridad |
| `TUNING_UNSTABLE` | Sin márgenes o con violación de restricciones |
| `TUNING_APPLY_DENIED` | Aplicación sin B17 o autorización |
| `SEQUENCE_INVALID` | Estructura, alcanzabilidad, conflicto o sincronización inválida |
| `SEQUENCE_EXPRESSION_UNSUPPORTED` | Expresión fuera del subconjunto aprobado |
| `SEQUENCE_ARTIFACT_MISMATCH` | Hash del artefacto no coincide |
| `SEQUENCE_PROTECTION_BYPASS` | Intento de eludir B15/B16 |
| `COMMISSIONING_CASE_INVALID` | Caso sin expectativa, tolerancia o evidencia |
| `COMMISSIONING_UNIT_INVALID` | Unidad esperada incompatible con la magnitud |
| `COMMISSIONING_METRIC_INVALID` | Métrica incompatible con la ruta de simulación |
| `COMMISSIONING_EVIDENCE_MISSING` | Veredicto sin evidencia |
| `COMMISSIONING_PHYSICAL_UNAUTHORIZED` | Ejecución física sin autorización |

Un error de validación no devuelve SQL, rutas, credenciales, trazas ni contenido interno.

## 10. Versionado y migración

- La versión mayor forma parte del literal del contrato; una versión desconocida se rechaza.
- Un cambio incompatible crea `controlcore.project/2`, `controlcore.sizing/2`, `controlcore.application/2`, `controlcore.tuning/2`, `controlcore.sequence/2` o `controlcore.commissioning/2`.
- Un cambio aditivo compatible conserva la versión y documenta el campo nuevo.
- Las migraciones PostgreSQL son aditivas; no se alteran columnas existentes de B17/B18/B39/B40.
- Los documentos archivados conservan su versión y su hash; no se reescriben.
- La importación de un documento de versión mayor desconocida se rechaza de forma atómica.
- Los perfiles de aplicación (`controlcore.application.<kind>/1`) y de secuencia (`controlcore.sfc/1`) se versionan de forma independiente.

## 11. Relación con la API y la persistencia

- La API valida y autoriza antes de guardar, publicar o aplicar.
- La persistencia guarda la revisión y su hash; las respuestas derivadas se recalculan desde la fuente.
- `engineering_revision` conserva la revisión y el payload; `sequence_compiled` y `commissioning_evidence` conservan artefactos con SHA-256.
- Los contratos no dependen de nombres de tablas, columnas ni rutas de la API.
- La UI consume la misma estructura canónica que la exportación; no hay una segunda definición de indicadores.
- El runtime de secuencia consume solo el artefacto compilado y aprobado; no lee el documento fuente ni PostgreSQL.

## 12. Historial

- **1.0 — 2026-12-06 — B41.0:** definición de los contratos `controlcore.project/1`, `controlcore.sizing/1`, `controlcore.application/1`, `controlcore.tuning/1`, `controlcore.sequence/1` y `controlcore.commissioning/1`; convenciones, envolvente, invariantes, canonicalización, validación, versionado y relación con API/persistencia. Sin código funcional.
