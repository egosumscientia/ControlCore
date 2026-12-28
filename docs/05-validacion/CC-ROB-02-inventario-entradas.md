# CC-ROB-03 — Inventario de entradas y campos (reconciliado)

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Programa:** CC-ROB-03 — Validación final y cierre técnico de robustez
**Referencia inicial:** `2cc3fa4`
**Fecha:** 2026-12-28
**Autoridad de aceptación:** makeAutomatic

## 1. Universo, granularidad y reconciliación respecto de CC-ROB-02

El inventario CC-ROB-02 contenía filas compuestas en contratos (campos agrupados con `/`), 244 entradas UI extraídas por etiquetas/aria (algunas solo regionales o repetidas entre paneles) y 56 modelos Pydantic/130 campos porque no incluía los campos heredados de `ReportExportRequest` y `SpatialReportExportRequest`. CC-ROB-03 reconcilia sin duplicidad estadística:

- **Campos de contrato:** cada campo atómico tiene ID propio; las filas compuestas se expandieron y ya no se usan como prueba individual.
- **Modelos Pydantic:** conteo runtime real (`model_fields`) incluye herencia y anotaciones resueltas.
- **UI:** se cuentan campos/controles de entrada o acción declarados por vista/panel; se excluyen etiquetas de región y elementos de solo visualización; las filas dinámicas de tabla comparten un mismo campo de esquema y se cuentan una vez (no se duplican por instancia).
- **Conteos:** las categorías son capas de entrada distintas (UI, operaciones API, campos de contrato, parámetros, catálogo, columnas PostgreSQL, interfaces nativas). Un mismo dato puede aparecer en capas diferentes porque son puntos de entrada distintos; no se suma dos veces dentro de una misma capa.

## 2. Resumen cuantitativo reconciliado

| Categoría | Entradas | Fuente |
|---|---|---|
| UI — ocho vistas (campos/acciones por panel/ vista) | 390 | JSX/TSX inspeccionado; un campo de esquema por panel |
| API — rutas/operaciones | 156 | AST de decoradores de `api/main.py` |
| API — campos Pydantic | 138 | 58 modelos runtime, campos directos y heredados |
| ENV — envelope común B41–B46 | 12 | `_envelope` |
| B41 — Proyecto | 53 | campos atómicos de contrato/validador |
| B42 — Dimensionamiento | 66 | campos atómicos de contrato/validador |
| B43 — Aplicaciones | 113 | campos atómicos de contrato/validador |
| B44 — Sintonización | 58 | campos atómicos de contrato/validador |
| B45 — Secuencias SFC | 57 | campos atómicos de contrato/validador |
| B46 — Puesta en marcha | 49 | campos atómicos de contrato/validador |
| B39 — Espacio/estación | 122 | campos atómicos de contrato/validador |
| B40 — Históricos/informes | 86 | campos atómicos de contrato/validador |
| B47 — Portafolio | 15 | campos atómicos de contrato/validador |
| CFG — Configuración B17 C++ | 35 | `parameter.hpp` |
| FAM — Familias/variantes B7/B9 | 16 | `FamilyRuntime().families()` |
| NAT — Interfaces nativas/pybind | 8 | interfaces focalizadas |
| DB — Columnas PostgreSQL | 211 | 22 tablas en `*_store.py` |

**Total reconciliado de entradas individuales:** **1585** (CC-ROB-02 declaraba 1146; la diferencia se explica por expansión de filas compuestas de contrato, corrección de modelos Pydantic con herencia y sustitución de la extracción UI por controles de entrada/acción).

## 3. Inventario detallado

### 3.1 Interfaz React/TypeScript — ocho vistas

#### Centro de operación (7)

| ID | Panel | Campo/control | Tipo | Propósito/Función |
|---|---|---|---|---|
| UI-001 | Órdenes de operación | Referencia de velocidad (rpm) | decimal | referencia de velocidad |
| UI-002 | Órdenes de operación | Invertir sentido | acción | invertir referencia |
| UI-003 | Órdenes de operación | Habilitar | acción | comando B16 |
| UI-004 | Órdenes de operación | Arrancar | acción | comando B16 |
| UI-005 | Órdenes de operación | Parar | acción | comando B16 |
| UI-006 | Órdenes de operación | Deshabilitar | acción | comando B16 |
| UI-007 | Órdenes de operación | Restablecer | acción | comando B16 |

#### Tendencias (2)

| ID | Panel | Campo/control | Tipo | Propósito/Función |
|---|---|---|---|---|
| UI-008 | Ventana temporal | Ventana temporal | selector | ventana de visualización |
| UI-009 | Ventana temporal | Pausar/Reanudar | acción | pausa local de gráficos |

#### Alarmas y eventos (1)

| ID | Panel | Campo/control | Tipo | Propósito/Función |
|---|---|---|---|---|
| UI-010 | Alarmas | Reconocer alarma | acción | reconocimiento de alarma |

#### Estación gráfica (58)

| ID | Panel | Campo/control | Tipo | Propósito/Función |
|---|---|---|---|---|
| UI-011 | Herramientas y vista | Modo (edit/operate/present) | selector | modo de estación |
| UI-012 | Herramientas y vista | Proyecto | selector | cargar proyecto en estación |
| UI-013 | Herramientas y vista | Secuencia SFC | selector | referencia de secuencia |
| UI-014 | Herramientas y vista | Escenario | selector | referencia de escenario |
| UI-015 | Herramientas y vista | Rejilla (snap) | booleano | ajuste a rejilla |
| UI-016 | Herramientas y vista | mm (rejilla) | entero | paso de rejilla |
| UI-017 | Herramientas y vista | Reducir zoom | acción | zoom |
| UI-018 | Herramientas y vista | Aumentar zoom | acción | zoom |
| UI-019 | Herramientas y vista | Vista 2D/2.5D | selector | representación |
| UI-020 | Herramientas y vista | Cámara/encuadre | selector | cámara |
| UI-021 | Herramientas y vista | Velocidad de reproducción | selector | reproducción |
| UI-022 | Herramientas y vista | Reproducir/Pausar | acción | reproducción |
| UI-023 | Herramientas y vista | Reiniciar reproducción | acción | reproducción |
| UI-024 | Herramientas y vista | Presentación | acción | presentación local |
| UI-025 | Herramientas y vista | Grabación | acción | grabación local |
| UI-026 | Herramientas y vista | Biblioteca visible/oculta | acción | paneles locales |
| UI-027 | Herramientas y vista | Propiedades visibles/ocultas | acción | paneles locales |
| UI-028 | Herramientas y vista | Buscar en biblioteca | texto | filtro de catálogo |
| UI-029 | Herramientas y vista | Grupo de biblioteca | selector | filtro de catálogo |
| UI-030 | Herramientas y vista | Guardar revisión | acción | persistir documento B39 |
| UI-031 | Herramientas y vista | Importar bundle | archivo | importar B39 |
| UI-032 | Herramientas y vista | Exportar bundle | acción | exportar B39 |
| UI-033 | Herramientas y vista | Generar informe espacial | acción | informe B40 |
| UI-034 | Herramientas y vista | Exportar informe espacial | selector | CSV/PDF |
| UI-035 | Propiedades de colocación | Etiqueta | texto | metadata de colocación |
| UI-036 | Propiedades de colocación | X mm | decimal | ancla X |
| UI-037 | Propiedades de colocación | Y mm | decimal | ancla Y |
| UI-038 | Propiedades de colocación | Rotación ° | decimal | rotación |
| UI-039 | Propiedades de colocación | Ancho mm | decimal | huella ancho |
| UI-040 | Propiedades de colocación | Alto mm | decimal | huella alto |
| UI-041 | Propiedades de colocación | Capa visible | booleano | capa |
| UI-042 | Propiedades de colocación | Capa bloqueada | booleano | capa |
| UI-043 | Rutas | Extremo (from/to) | selector | reencuadre de ruta |
| UI-044 | Rutas | Colocación de extremo | selector | reencuadre de ruta |
| UI-045 | Rutas | Puerto de extremo | selector | reencuadre de ruta |
| UI-046 | Rutas | Desde (colocación) | selector | origen de ruta |
| UI-047 | Rutas | Puerto origen | selector | origen de ruta |
| UI-048 | Rutas | Hasta (colocación) | selector | destino de ruta |
| UI-049 | Rutas | Puerto destino | selector | destino de ruta |
| UI-050 | Rutas | Punto X de ruta | decimal | waypoint X |
| UI-051 | Rutas | Punto Y de ruta | decimal | waypoint Y |
| UI-052 | Vínculos y relaciones | Propiedad visual | selector | vínculo visual |
| UI-053 | Vínculos y relaciones | Parte móvil | selector | vínculo visual |
| UI-054 | Vínculos y relaciones | Magnitud visual | selector | vínculo visual |
| UI-055 | Vínculos y relaciones | Unidad visual | selector | vínculo visual |
| UI-056 | Vínculos y relaciones | Integración | selector | vínculo visual |
| UI-057 | Vínculos y relaciones | Signo visual | selector | vínculo visual |
| UI-058 | Vínculos y relaciones | Escala | decimal | vínculo visual |
| UI-059 | Vínculos y relaciones | Desplazamiento | decimal | vínculo visual |
| UI-060 | Vínculos y relaciones | Magnitud de telemetría | selector | vínculo telemetría |
| UI-061 | Vínculos y relaciones | Unidad de telemetría | selector | vínculo telemetría |
| UI-062 | Vínculos y relaciones | Fuente de telemetría | texto | vínculo telemetría |
| UI-063 | Vínculos y relaciones | Frescura ms | entero | vínculo telemetría |
| UI-064 | Vínculos y relaciones | Tipo de relación | selector | relación cinemática |
| UI-065 | Vínculos y relaciones | Colocación relacionada | selector | relación cinemática |
| UI-066 | Vínculos y relaciones | Ratio | decimal | relación cinemática |
| UI-067 | Vínculos y relaciones | Unidad de relación | texto | relación cinemática |
| UI-068 | Vínculos y relaciones | Signo de relación | selector | relación cinemática |

#### Portafolio industrial (9)

| ID | Panel | Campo/control | Tipo | Propósito/Función |
|---|---|---|---|---|
| UI-069 | Acciones de proyecto | Instalar / reparar biblioteca | acción | instalar 8 proyectos |
| UI-070 | Acciones de proyecto | Actualizar | acción | recarga de catálogo |
| UI-071 | Acciones de proyecto | Detener simulación | acción | detener simulación activa |
| UI-072 | Acciones de proyecto | Abrir y editar | acción | abrir proyecto en B39 |
| UI-073 | Acciones de proyecto | Ejecutar simulación | acción | simular proyecto |
| UI-074 | Acciones de proyecto | Perturbación / falla | acción | ejecutar protocolo de falla |
| UI-075 | Acciones de proyecto | Informes | acción | abrir informes |
| UI-076 | Acciones de proyecto | Restaurar | acción | restaurar instalación |
| UI-077 | Acciones de proyecto | Clonar | acción | clonar proyecto |

#### Ingeniería (285)

| ID | Panel | Campo/control | Tipo | Propósito/Función |
|---|---|---|---|---|
| UI-078 | Proyecto y editores | Nuevo proyecto / Identificador | texto | id de proyecto |
| UI-079 | Proyecto y editores | Código | texto | código de proyecto |
| UI-080 | Proyecto y editores | Nombre | texto | nombre de proyecto |
| UI-081 | Proyecto y editores | Zona IANA | texto | timezone |
| UI-082 | Proyecto y editores | Cliente | texto | referencia cliente |
| UI-083 | Proyecto y editores | Instalación (ID) | texto | id instalación |
| UI-084 | Proyecto y editores | Instalación (nombre) | texto | nombre instalación |
| UI-085 | Proyecto y editores | Instalación sitio | texto | sitio |
| UI-086 | Proyecto y editores | Instalación timezone | texto | timezone |
| UI-087 | Proyecto y editores | Instalación spatial_id | texto | referencia B39 |
| UI-088 | Proyecto y editores | Instalación asset_ids | lista | miembros |
| UI-089 | Proyecto y editores | Instalación status | selector | estado |
| UI-090 | Proyecto y editores | Equipo (ID) | texto | id equipo |
| UI-091 | Proyecto y editores | Equipo (nombre) | texto | nombre equipo |
| UI-092 | Proyecto y editores | Equipo (kind) | selector | tipo de activo |
| UI-093 | Proyecto y editores | Equipo familia | texto | familia |
| UI-094 | Proyecto y editores | Equipo variante | texto | variante |
| UI-095 | Proyecto y editores | Equipo catalog_ref | referencia | catálogo B22 |
| UI-096 | Proyecto y editores | Equipo configuration_ref | referencia | configuración B17 |
| UI-097 | Proyecto y editores | Equipo axis_ids | lista | ejes |
| UI-098 | Proyecto y editores | Equipo parent_asset_id | referencia | jerarquía |
| UI-099 | Proyecto y editores | Equipo status | selector | estado |
| UI-100 | Proyecto y editores | Instalaciones en alcance | lista | scope |
| UI-101 | Proyecto y editores | Equipos en alcance | lista | scope |
| UI-102 | Proyecto y editores | Escenario ID | texto | id escenario |
| UI-103 | Proyecto y editores | Escenario revisión | texto | revisión |
| UI-104 | Proyecto y editores | Escenario hash | texto | content_hash |
| UI-105 | Proyecto y editores | Escenario seed | entero | semilla |
| UI-106 | Proyecto y editores | Escenario data_mode | selector | modo de dato |
| UI-107 | Proyecto y editores | Escenario clock_domain | selector | dominio de reloj |
| UI-108 | Proyecto y editores | Documento ID | texto | id documento |
| UI-109 | Proyecto y editores | Documento nombre | texto | nombre |
| UI-110 | Proyecto y editores | Documento sha256 | texto | hash |
| UI-111 | Proyecto y editores | Documento bytes | entero | tamaño |
| UI-112 | Proyecto y editores | Documento media_type | texto | tipo MIME |
| UI-113 | Proyecto y editores | Documento archivo | archivo | carga |
| UI-114 | Proyecto y editores | Permiso subject | texto | sujeto |
| UI-115 | Proyecto y editores | Permiso capabilities | lista | capacidades |
| UI-116 | Proyecto y editores | Trazabilidad requirement_id | texto | requisito |
| UI-117 | Proyecto y editores | Trazabilidad artifact_ref | referencia | artefacto |
| UI-118 | Proyecto y editores | Trazabilidad status | texto | estado |
| UI-119 | Proyecto y editores | Crear proyecto | acción | crear B41 |
| UI-120 | Proyecto y editores | Guardar proyecto | acción | guardar revisión |
| UI-121 | Proyecto y editores | Enviar a revisión / Aprobar | acción | estado B41 |
| UI-122 | Proyecto y editores | Archivar / Rama / Duplicar | acción | operaciones de proyecto |
| UI-123 | Proyecto y editores | Exportar / Importar bundle | acción | bundle B41 |
| UI-124 | Proyecto y editores | Buscar proyecto | texto | selección de proyecto |
| UI-125 | Dimensionamiento B42 | Estudio (ID) | texto | study_id |
| UI-126 | Dimensionamiento B42 | Par estático | decimal | load.static_torque_nm |
| UI-127 | Dimensionamiento B42 | Fricción | decimal | load.friction_torque_nm |
| UI-128 | Dimensionamiento B42 | Inercia carga | decimal | load.inertia_kg_m2 |
| UI-129 | Dimensionamiento B42 | Inercia motor | decimal | load.motor_inertia_kg_m2 |
| UI-130 | Dimensionamiento B42 | Relación transmisión | decimal | transmission.ratio |
| UI-131 | Dimensionamiento B42 | Eficiencia transmisión | decimal | transmission.efficiency |
| UI-132 | Dimensionamiento B42 | Velocidad final | decimal | motion.final_speed_rad_s |
| UI-133 | Dimensionamiento B42 | Velocidad inicial | decimal | motion.initial_speed_rad_s |
| UI-134 | Dimensionamiento B42 | Tiempo aceleración | decimal | motion.acceleration_time_s |
| UI-135 | Dimensionamiento B42 | Segmento duración | decimal | cycle.segment.duration_s |
| UI-136 | Dimensionamiento B42 | Segmento velocidad | decimal | cycle.segment.speed_rad_s |
| UI-137 | Dimensionamiento B42 | Segmento par | decimal | cycle.segment.torque_nm |
| UI-138 | Dimensionamiento B42 | Par de frenado | decimal | braking.torque_nm |
| UI-139 | Dimensionamiento B42 | Resistencia térmica | decimal | thermal.resistance_k_per_w |
| UI-140 | Dimensionamiento B42 | Constante térmica | decimal | thermal.time_constant_s |
| UI-141 | Dimensionamiento B42 | Eficiencia motor | decimal | thermal.motor_efficiency |
| UI-142 | Dimensionamiento B42 | Temperatura ambiente | decimal | environment.ambient_temperature_c |
| UI-143 | Dimensionamiento B42 | Altitud | decimal | environment.altitude_m |
| UI-144 | Dimensionamiento B42 | Refrigeración | selector | environment.cooling |
| UI-145 | Dimensionamiento B42 | Tensión suministro | decimal | supply.voltage_v |
| UI-146 | Dimensionamiento B42 | Límite velocidad | decimal | limits.max_speed_rad_s |
| UI-147 | Dimensionamiento B42 | Límite par | decimal | limits.max_torque_nm |
| UI-148 | Dimensionamiento B42 | Límite potencia | decimal | limits.max_power_w |
| UI-149 | Dimensionamiento B42 | Límite temp. ambiente | decimal | limits.max_ambient_temperature_c |
| UI-150 | Dimensionamiento B42 | Añadir segmento | acción | ciclo |
| UI-151 | Dimensionamiento B42 | Calcular / Guardar estudio | acción | B42 |
| UI-152 | Dimensionamiento B42 | Sensibilidad | acción | B42 |
| UI-153 | Aplicaciones B43 | Tipo de aplicación | selector | application.kind |
| UI-154 | Aplicaciones B43 | Identificador | texto | application_id |
| UI-155 | Aplicaciones B43 | Instalación | selector | installation_id |
| UI-156 | Aplicaciones B43 | Equipo | selector | asset_id |
| UI-157 | Aplicaciones B43 | Eje | selector | axis_id |
| UI-158 | Aplicaciones B43 | Familia | selector | simulation_binding.family |
| UI-159 | Aplicaciones B43 | Variante | selector | simulation_binding.variant |
| UI-160 | Aplicaciones B43 | Referencia de modelo | texto | model_ref |
| UI-161 | Aplicaciones B43 | Escenario | selector | scenario_ref |
| UI-162 | Aplicaciones B43 | Semilla | entero | seed |
| UI-163 | Aplicaciones B43 | Modo de dato | selector | data_mode |
| UI-164 | Aplicaciones B43 | Dominio de reloj | selector | clock_domain |
| UI-165 | Aplicaciones B43 | Interbloqueos | texto | constraints.interlocks |
| UI-166 | Aplicaciones B43 | Velocidad máxima envolvente | decimal | operating_envelope.max_speed_rad_s |
| UI-167 | Aplicaciones B43 | Par máximo envolvente | decimal | operating_envelope.max_torque_nm |
| UI-168 | Aplicaciones B43 | Potencia máxima | decimal | operating_envelope.max_power_w |
| UI-169 | Aplicaciones B43 | Aceleración máxima | decimal | operating_envelope.max_acceleration_rad_s2 |
| UI-170 | Aplicaciones B43 | Temperatura mínima | decimal | operating_envelope.temperature_range_c.min |
| UI-171 | Aplicaciones B43 | Temperatura máxima | decimal | operating_envelope.temperature_range_c.max |
| UI-172 | Aplicaciones B43 | Ciclo de servicio | texto | operating_envelope.duty_cycle |
| UI-173 | Aplicaciones B43 | Eje multieje: inercia | decimal | application.axes[].inertia_kg_m2 |
| UI-174 | Aplicaciones B43 | Eje multieje: vel. máx | decimal | application.axes[].max_speed_rad_s |
| UI-175 | Aplicaciones B43 | Eje multieje: par máx | decimal | application.axes[].max_torque_nm |
| UI-176 | Aplicaciones B43 | Eje multieje: relación | decimal | application.axes[].ratio |
| UI-177 | Aplicaciones B43 | Eje multieje: desfase | decimal | application.axes[].offset_rad |
| UI-178 | Aplicaciones B43 | Eje multieje: límite seguimiento | decimal | application.axes[].following_error_limit_rad |
| UI-179 | Aplicaciones B43 | Relación: tipo | selector | application.kinematic_relations[].kind |
| UI-180 | Aplicaciones B43 | Relación: maestro | selector | master_axis |
| UI-181 | Aplicaciones B43 | Relación: seguidor | selector | follower_axis |
| UI-182 | Aplicaciones B43 | Relación: ratio | decimal | ratio |
| UI-183 | Aplicaciones B43 | Relación: desfase | decimal | offset_rad |
| UI-184 | Aplicaciones B43 | Relación: rigidez | decimal | stiffness_nm_rad |
| UI-185 | Aplicaciones B43 | Relación: amortiguamiento | decimal | damping_nms_rad |
| UI-186 | Aplicaciones B43 | Velocidad maestra | decimal | simulate-multiaxis.master_rpm |
| UI-187 | Aplicaciones B43 | Duración simulación | entero | duration_ms |
| UI-188 | Aplicaciones B43 | Posición maestra objetivo | decimal | master_position_rad |
| UI-189 | Aplicaciones B43 | Eje perturbación | selector | disturbance_axis |
| UI-190 | Aplicaciones B43 | Par perturbación | decimal | disturbance_torque_nm |
| UI-191 | Aplicaciones B43 | Eje falla | selector | fault_axis |
| UI-192 | Aplicaciones B43 | Tipo falla | selector | fault |
| UI-193 | Aplicaciones B43 | Parámetro conveyor.mass_kg (kg) | decimal | parameters.mass_kg [conveyor] |
| UI-194 | Aplicaciones B43 | Parámetro conveyor.belt_speed_m_s (m/s) | decimal | parameters.belt_speed_m_s [conveyor] |
| UI-195 | Aplicaciones B43 | Parámetro conveyor.friction_coefficient (1) | decimal | parameters.friction_coefficient [conveyor] |
| UI-196 | Aplicaciones B43 | Parámetro conveyor.incline_deg (deg) | decimal | parameters.incline_deg [conveyor] |
| UI-197 | Aplicaciones B43 | Parámetro conveyor.pulley_radius_m (m) | decimal | parameters.pulley_radius_m [conveyor] |
| UI-198 | Aplicaciones B43 | Parámetro conveyor.gear_ratio (1) | decimal | parameters.gear_ratio [conveyor] |
| UI-199 | Aplicaciones B43 | Parámetro conveyor.gear_efficiency (1) | decimal | parameters.gear_efficiency [conveyor] |
| UI-200 | Aplicaciones B43 | Parámetro pump.flow_m3_s (m3/s) | decimal | parameters.flow_m3_s [pump] |
| UI-201 | Aplicaciones B43 | Parámetro pump.head_m (m) | decimal | parameters.head_m [pump] |
| UI-202 | Aplicaciones B43 | Parámetro pump.density_kg_m3 (kg/m3) | decimal | parameters.density_kg_m3 [pump] |
| UI-203 | Aplicaciones B43 | Parámetro pump.efficiency (1) | decimal | parameters.efficiency [pump] |
| UI-204 | Aplicaciones B43 | Parámetro pump.static_head_m (m) | decimal | parameters.static_head_m [pump] |
| UI-205 | Aplicaciones B43 | Parámetro pump.rated_speed_rad_s (rad/s) | decimal | parameters.rated_speed_rad_s [pump] |
| UI-206 | Aplicaciones B43 | Parámetro fan.flow_m3_s (m3/s) | decimal | parameters.flow_m3_s [fan] |
| UI-207 | Aplicaciones B43 | Parámetro fan.pressure_pa (Pa) | decimal | parameters.pressure_pa [fan] |
| UI-208 | Aplicaciones B43 | Parámetro fan.density_kg_m3 (kg/m3) | decimal | parameters.density_kg_m3 [fan] |
| UI-209 | Aplicaciones B43 | Parámetro fan.efficiency (1) | decimal | parameters.efficiency [fan] |
| UI-210 | Aplicaciones B43 | Parámetro fan.rated_speed_rad_s (rad/s) | decimal | parameters.rated_speed_rad_s [fan] |
| UI-211 | Aplicaciones B43 | Parámetro compressor.flow_m3_s (m3/s) | decimal | parameters.flow_m3_s [compressor] |
| UI-212 | Aplicaciones B43 | Parámetro compressor.suction_pressure_pa (Pa) | decimal | parameters.suction_pressure_pa [compressor] |
| UI-213 | Aplicaciones B43 | Parámetro compressor.discharge_pressure_pa (Pa) | decimal | parameters.discharge_pressure_pa [compressor] |
| UI-214 | Aplicaciones B43 | Parámetro compressor.efficiency (1) | decimal | parameters.efficiency [compressor] |
| UI-215 | Aplicaciones B43 | Parámetro compressor.rated_speed_rad_s (rad/s) | decimal | parameters.rated_speed_rad_s [compressor] |
| UI-216 | Aplicaciones B43 | Parámetro hoist.mass_kg (kg) | decimal | parameters.mass_kg [hoist] |
| UI-217 | Aplicaciones B43 | Parámetro hoist.gravity_m_s2 (m/s2) | decimal | parameters.gravity_m_s2 [hoist] |
| UI-218 | Aplicaciones B43 | Parámetro hoist.radius_m (m) | decimal | parameters.radius_m [hoist] |
| UI-219 | Aplicaciones B43 | Parámetro hoist.counterweight_kg (kg) | decimal | parameters.counterweight_kg [hoist] |
| UI-220 | Aplicaciones B43 | Parámetro hoist.brake_torque_nm (N*m) | decimal | parameters.brake_torque_nm [hoist] |
| UI-221 | Aplicaciones B43 | Parámetro hoist.speed_m_s (m/s) | decimal | parameters.speed_m_s [hoist] |
| UI-222 | Aplicaciones B43 | Parámetro positioning.mass_kg (kg) | decimal | parameters.mass_kg [positioning] |
| UI-223 | Aplicaciones B43 | Parámetro positioning.inertia_kg_m2 (kg*m2) | decimal | parameters.inertia_kg_m2 [positioning] |
| UI-224 | Aplicaciones B43 | Parámetro positioning.stroke_m (m) | decimal | parameters.stroke_m [positioning] |
| UI-225 | Aplicaciones B43 | Parámetro positioning.acceleration_m_s2 (m/s2) | decimal | parameters.acceleration_m_s2 [positioning] |
| UI-226 | Aplicaciones B43 | Parámetro positioning.deceleration_m_s2 (m/s2) | decimal | parameters.deceleration_m_s2 [positioning] |
| UI-227 | Aplicaciones B43 | Parámetro positioning.dwell_s (s) | decimal | parameters.dwell_s [positioning] |
| UI-228 | Aplicaciones B43 | Parámetro positioning.precision_m (m) | decimal | parameters.precision_m [positioning] |
| UI-229 | Aplicaciones B43 | Parámetro positioning.friction_nm (N*m) | decimal | parameters.friction_nm [positioning] |
| UI-230 | Aplicaciones B43 | Parámetro winding.tension_n (N) | decimal | parameters.tension_n [winding] |
| UI-231 | Aplicaciones B43 | Parámetro winding.radius_min_m (m) | decimal | parameters.radius_min_m [winding] |
| UI-232 | Aplicaciones B43 | Parámetro winding.radius_max_m (m) | decimal | parameters.radius_max_m [winding] |
| UI-233 | Aplicaciones B43 | Parámetro winding.width_m (m) | decimal | parameters.width_m [winding] |
| UI-234 | Aplicaciones B43 | Parámetro winding.line_speed_m_s (m/s) | decimal | parameters.line_speed_m_s [winding] |
| UI-235 | Aplicaciones B43 | Parámetro winding.inertia_kg_m2 (kg*m2) | decimal | parameters.inertia_kg_m2 [winding] |
| UI-236 | Aplicaciones B43 | Parámetro winding.taper (1) | decimal | parameters.taper [winding] |
| UI-237 | Aplicaciones B43 | Parámetro multi_axis.sync_tolerance_rad (rad) | decimal | parameters.sync_tolerance_rad [multi_axis] |
| UI-238 | Aplicaciones B43 | Parámetro multi_axis.coupling_stiffness_nm_rad (N*m/rad) | decimal | parameters.coupling_stiffness_nm_rad [multi_axis] |
| UI-239 | Aplicaciones B43 | Parámetro multi_axis.max_speed_rad_s (rad/s) | decimal | parameters.max_speed_rad_s [multi_axis] |
| UI-240 | Aplicaciones B43 | Crear aplicación | acción | B43 |
| UI-241 | Aplicaciones B43 | Guardar cambios | acción | B43 |
| UI-242 | Aplicaciones B43 | Duplicar aplicación | acción | B43 |
| UI-243 | Aplicaciones B43 | Evaluar carga | acción | B43 |
| UI-244 | Aplicaciones B43 | Simular carga | acción | B43 |
| UI-245 | Aplicaciones B43 | Simular máquina | acción | B43 |
| UI-246 | Aplicaciones B43 | Simular multieje acoplado | acción | B43 |
| UI-247 | Aplicaciones B43 | Guardar configuración y resultados | acción | B43 |
| UI-248 | Aplicaciones B43 | Añadir/quitar eje o relación | acción | B43 |
| UI-249 | Sintonización B44 | Estudio | texto | study.tuning_id |
| UI-250 | Sintonización B44 | K de planta | decimal | plant_model.parameters.gain |
| UI-251 | Sintonización B44 | τ de planta | decimal | plant_model.parameters.tau_s |
| UI-252 | Sintonización B44 | Aplicación | selector | study.application_id |
| UI-253 | Sintonización B44 | Modo | selector | study.mode |
| UI-254 | Sintonización B44 | Controlador | selector | study.controller |
| UI-255 | Sintonización B44 | Duración del experimento | decimal | experiment.duration_s |
| UI-256 | Sintonización B44 | Período de muestreo | decimal | experiment.sample_period_s |
| UI-257 | Sintonización B44 | Semilla | entero | experiment.seed |
| UI-258 | Sintonización B44 | Kp máximo | decimal | algorithm.constraints.kp_max |
| UI-259 | Sintonización B44 | Ki máximo | decimal | algorithm.constraints.ki_max |
| UI-260 | Sintonización B44 | Actuador máximo | decimal | algorithm.constraints.actuator_max |
| UI-261 | Sintonización B44 | Sobreimpulso máximo | decimal | algorithm.constraints.overshoot_max_pct |
| UI-262 | Sintonización B44 | Asentamiento máximo | decimal | algorithm.constraints.settling_max_s |
| UI-263 | Sintonización B44 | Muestras de identificación (CSV/input-output) | archivo/decimal | identification.samples |
| UI-264 | Sintonización B44 | Autorización | texto | apply/rollback |
| UI-265 | Sintonización B44 | Identificar | acción | B44 |
| UI-266 | Sintonización B44 | Crear y ajustar / Guardar estudio | acción | B44 |
| UI-267 | Sintonización B44 | Aplicar / Revertir | acción | B44 |
| UI-268 | Secuencias B45 | Identificador | texto | sequence.sequence_id |
| UI-269 | Secuencias B45 | Período de scan | entero | timing.scan_period_ms |
| UI-270 | Secuencias B45 | Base de tiempo | entero | timing.time_base_ms |
| UI-271 | Secuencias B45 | Watchdog | entero | timing.watchdog_ms |
| UI-272 | Secuencias B45 | Política de disparo | selector | semantics.firing_policy |
| UI-273 | Secuencias B45 | Máx. transiciones por scan | entero | semantics.max_transitions_per_scan |
| UI-274 | Secuencias B45 | Interfaz input nombre | texto | interface.inputs[].name |
| UI-275 | Secuencias B45 | Interfaz input tipo | selector | interface.inputs[].type |
| UI-276 | Secuencias B45 | Interfaz input unidad | texto | interface.inputs[].unit |
| UI-277 | Secuencias B45 | Interfaz input fuente | texto | interface.inputs[].source_ref |
| UI-278 | Secuencias B45 | Interfaz output nombre | texto | interface.outputs[].name |
| UI-279 | Secuencias B45 | Interfaz output tipo | selector | interface.outputs[].type |
| UI-280 | Secuencias B45 | Interfaz output command_ref | texto | interface.outputs[].command_ref |
| UI-281 | Secuencias B45 | Interfaz variable interna nombre | texto | interface.internal_vars[].name |
| UI-282 | Secuencias B45 | Interfaz variable interna tipo | selector | interface.internal_vars[].type |
| UI-283 | Secuencias B45 | Etapa identificador | texto | steps[].step_id |
| UI-284 | Secuencias B45 | Etapa nombre | texto | steps[].name |
| UI-285 | Secuencias B45 | Etapa inicial | booleano | steps[].initial |
| UI-286 | Secuencias B45 | Acción cualificador | selector | steps[].actions[].qualifier |
| UI-287 | Secuencias B45 | Acción action_ref | selector | steps[].actions[].action_ref |
| UI-288 | Secuencias B45 | Acción duración ms | entero | steps[].actions[].duration_ms |
| UI-289 | Secuencias B45 | Transición origen | selector | transitions[].source_step_ids |
| UI-290 | Secuencias B45 | Transición destino | selector | transitions[].target_step_ids |
| UI-291 | Secuencias B45 | Condición tipo | selector | transitions[].condition.kind |
| UI-292 | Secuencias B45 | Condición etapa temporizada | selector | timer.step_id |
| UI-293 | Secuencias B45 | Condición tiempo ms | entero | timer.duration_ms |
| UI-294 | Secuencias B45 | Condición variable | selector | comparison.var |
| UI-295 | Secuencias B45 | Condición operador | selector | comparison.op |
| UI-296 | Secuencias B45 | Condición tipo de valor | selector | comparison.const_type |
| UI-297 | Secuencias B45 | Condición valor | texto | comparison.const |
| UI-298 | Secuencias B45 | Entrada start runtime | booleano | runtime inputs |
| UI-299 | Secuencias B45 | Compilar | acción | compilar L2/L3 |
| UI-300 | Secuencias B45 | Iniciar/Scan/Detener/Abortar L2 | acción | runtime L2 |
| UI-301 | Secuencias B45 | Nueva etapa / Añadir transición / acción | acción | edición SFC |
| UI-302 | Secuencias B45 | Enviar a revisión / Aprobar | acción | estado B45 |
| UI-303 | Puesta en marcha B46 | Protocolo | texto | protocol.protocol_id |
| UI-304 | Puesta en marcha B46 | Objetivo | texto | protocol.objective |
| UI-305 | Puesta en marcha B46 | Semilla | entero | execution.seed |
| UI-306 | Puesta en marcha B46 | Ejes (lista) | texto | protocol.scope.axis_ids |
| UI-307 | Puesta en marcha B46 | Equipos en alcance | selector | protocol.scope.asset_ids |
| UI-308 | Puesta en marcha B46 | Roles autorizados | selector | protocol.roles |
| UI-309 | Puesta en marcha B46 | Precondición kind | selector | preconditions[].kind |
| UI-310 | Puesta en marcha B46 | Precondición record_type | texto | preconditions[].record_type |
| UI-311 | Puesta en marcha B46 | Precondición record_id | texto | preconditions[].record_id |
| UI-312 | Puesta en marcha B46 | Caso case_id | texto | cases[].case_id |
| UI-313 | Puesta en marcha B46 | Caso escenario | selector | cases[].scenario_ref.id |
| UI-314 | Puesta en marcha B46 | Caso revisión escenario | texto | cases[].scenario_ref.revision |
| UI-315 | Puesta en marcha B46 | Modelo de simulación | selector | simulation.model |
| UI-316 | Puesta en marcha B46 | Duración | entero | simulation.duration_ms |
| UI-317 | Puesta en marcha B46 | Período de muestreo | entero | simulation.sample_period_ms |
| UI-318 | Puesta en marcha B46 | Familia | texto | simulation.family |
| UI-319 | Puesta en marcha B46 | Variante | texto | simulation.variant |
| UI-320 | Puesta en marcha B46 | Ganancia | decimal | simulation.gain |
| UI-321 | Puesta en marcha B46 | τ | decimal | simulation.tau_s |
| UI-322 | Puesta en marcha B46 | Salida inicial | decimal | simulation.initial_output |
| UI-323 | Puesta en marcha B46 | Ruido σ | decimal | simulation.noise_sigma |
| UI-324 | Puesta en marcha B46 | Métrica esperada | selector | expected.metric |
| UI-325 | Puesta en marcha B46 | Valor esperado | decimal | expected.value |
| UI-326 | Puesta en marcha B46 | Unidad esperada | texto | expected.unit |
| UI-327 | Puesta en marcha B46 | Tolerancia | decimal | expected.tolerance |
| UI-328 | Puesta en marcha B46 | Condición aborto cantidad | selector | abort_conditions[].quantity |
| UI-329 | Puesta en marcha B46 | Condición aborto op | selector | abort_conditions[].op |
| UI-330 | Puesta en marcha B46 | Condición aborto valor | decimal | abort_conditions[].value |
| UI-331 | Puesta en marcha B46 | Evidencia traza | booleano | evidence_required trace |
| UI-332 | Puesta en marcha B46 | Evidencia eventos | booleano | evidence_required events |
| UI-333 | Puesta en marcha B46 | Evidencia alarmas | booleano | evidence_required alarms |
| UI-334 | Puesta en marcha B46 | Simulación input at_ms | entero | simulation.inputs[].at_ms |
| UI-335 | Puesta en marcha B46 | Simulación input value | decimal | simulation.inputs[].value |
| UI-336 | Puesta en marcha B46 | Simulación command at_ms | entero | simulation.commands[].at_ms |
| UI-337 | Puesta en marcha B46 | Simulación command type | selector | simulation.commands[].type |
| UI-338 | Puesta en marcha B46 | Simulación command reference_rpm | decimal | simulation.commands[].reference_rpm |
| UI-339 | Puesta en marcha B46 | Simulación fault at_ms | entero | simulation.faults[].at_ms |
| UI-340 | Puesta en marcha B46 | Simulación fault tipo | selector | simulation.faults[].fault |
| UI-341 | Puesta en marcha B46 | Simulación fault active | booleano | simulation.faults[].active |
| UI-342 | Puesta en marcha B46 | Simulación fault bias | decimal | simulation.faults[].bias |
| UI-343 | Puesta en marcha B46 | Crear/Guardar/Duplicar/Revisión/Aprobar | acción | B46 |
| UI-344 | Puesta en marcha B46 | Ejecutar protocolo | acción | B46 |
| UI-345 | Puesta en marcha B46 | Informe de cierre | acción | B46 |
| UI-346 | Puesta en marcha B46 | Añadir caso/precondición | acción | B46 |
| UI-347 | Informes e históricos B40 | Informe (familia) | selector | families |
| UI-348 | Informes e históricos B40 | Plantilla | selector | template |
| UI-349 | Informes e históricos B40 | Instalación | selector | scope.installation_id |
| UI-350 | Informes e históricos B40 | Período | selector | period preset |
| UI-351 | Informes e históricos B40 | Desde | fecha-hora | period.start |
| UI-352 | Informes e históricos B40 | Hasta | fecha-hora | period.end |
| UI-353 | Informes e históricos B40 | Escenario de referencia | texto | options.reference_scenario_ref |
| UI-354 | Informes e históricos B40 | Escenario de evaluación | texto | options.evaluation_scenario_ref |
| UI-355 | Informes e históricos B40 | Escenario | texto | scenario |
| UI-356 | Informes e históricos B40 | Incluir simulados | booleano | options.include_simulated |
| UI-357 | Informes e históricos B40 | Generar informe / Vista previa | acción | B40 |
| UI-358 | Informes e históricos B40 | Exportar CSV / PDF | acción | B40 |
| UI-359 | Informes e históricos B40 | Almacenar / Recuperar informe | acción | B40 |
| UI-360 | Informes e históricos B40 | Informe de ingeniería: tipo | selector | report_type |
| UI-361 | Informes e históricos B40 | Informe de ingeniería: equipo | selector | asset_id |
| UI-362 | Informes e históricos B40 | Generar y almacenar ingeniería | acción | B40 |

#### Laboratorio (13)

| ID | Panel | Campo/control | Tipo | Propósito/Función |
|---|---|---|---|---|
| UI-363 | Banco multifamilia | Variante (familia:variante) | selector | family_select |
| UI-364 | Banco multifamilia | Referencia (rpm) | decimal | family_set_speed |
| UI-365 | Banco multifamilia | Torque (N*m) | decimal | family_set_torque |
| UI-366 | Banco multifamilia | Posición (rad) | decimal | family_set_position |
| UI-367 | Banco multifamilia | Motivo | texto | family_select |
| UI-368 | Banco multifamilia | Autorización | texto | family_select |
| UI-369 | Banco multifamilia | Habilitar/Arrancar/Parar/Restablecer | acción | familia B16 |
| UI-370 | Banco multifamilia | Avanzar 500 ms | acción | family_advance |
| UI-371 | Banco multifamilia | Alternar pérdida de fase | acción | family_fault |
| UI-372 | Banco multifamilia | Inyectar/limpiar overtemperature | acción | family_fault |
| UI-373 | Banco multifamilia | Disponibilidad de comunicación | booleano | lab/communication |
| UI-374 | Banco multifamilia | Simular pérdida de enlace / Reactivar enlace | acción | lab/communication |
| UI-375 | Banco multifamilia | Inyectar/limpiar fallas laboratorio | acción | lab/fault |

#### Administración (15)

| ID | Panel | Campo/control | Tipo | Propósito/Función |
|---|---|---|---|---|
| UI-376 | Configuración, usuarios y auditoría | Usuario (login) | texto | auth |
| UI-377 | Configuración, usuarios y auditoría | Contraseña (login) | texto | auth |
| UI-378 | Configuración, usuarios y auditoría | Entrar / Cerrar sesión | acción | auth |
| UI-379 | Configuración, usuarios y auditoría | Parámetros B17 (35 campos) | decimal | updates[*] |
| UI-380 | Configuración, usuarios y auditoría | Motivo de cambio | texto | config.reason |
| UI-381 | Configuración, usuarios y auditoría | Autorización de cambio | texto | config.authorization_id |
| UI-382 | Configuración, usuarios y auditoría | Operación | booleano | config.operational |
| UI-383 | Configuración, usuarios y auditoría | Validar y aplicar | acción | config |
| UI-384 | Configuración, usuarios y auditoría | Versiones de configuración | consulta | config/versions |
| UI-385 | Configuración, usuarios y auditoría | Usuario (alta) | texto | users.username |
| UI-386 | Configuración, usuarios y auditoría | Rol | selector | users.role |
| UI-387 | Configuración, usuarios y auditoría | Contraseña (alta) | texto | users.password |
| UI-388 | Configuración, usuarios y auditoría | Crear usuario / Desactivar usuario | acción | users |
| UI-389 | Configuración, usuarios y auditoría | Auditoría de configuración | consulta | audit |
| UI-390 | Configuración, usuarios y auditoría | Eventos y fallas | consulta | events |

### 3.2 API — rutas y operaciones

| ID | Método | Ruta | Entradas | Handler |
|---|---|---|---|---|
| API-R001 | POST | /api/v1/auth/login | body:LoginRequest | login |
| API-R002 | POST | /api/v1/auth/logout | sin parámetros | logout |
| API-R003 | GET | /api/v1/auth/me | sin parámetros | me |
| API-R004 | GET | /api/v1/health | sin parámetros | health |
| API-R005 | GET | /api/v1/health/details | sin parámetros | health_details |
| API-R006 | GET | /api/v1/ready | sin parámetros | ready |
| API-R007 | GET | /api/v1/metrics | sin parámetros | metrics |
| API-R008 | GET | /api/v1/state | query:include_observation_time | state |
| API-R009 | POST | /api/v1/commands | body:CommandRequest | command |
| API-R010 | GET | /api/v1/config | sin parámetros | configuration |
| API-R011 | POST | /api/v1/config/validate | body:ConfigValidateRequest | validate_configuration |
| API-R012 | PUT | /api/v1/config | body:ConfigChangeRequest | change_configuration |
| API-R013 | GET | /api/v1/config/versions | sin parámetros | configuration_versions |
| API-R014 | GET | /api/v1/events | query:limit | events |
| API-R015 | GET | /api/v1/alarms | sin parámetros | alarms |
| API-R016 | POST | /api/v1/alarms/{alarm_id}/ack | path | acknowledge_alarm |
| API-R017 | GET | /api/v1/audit | query:limit | audit |
| API-R018 | GET | /api/v1/users | sin parámetros | users |
| API-R019 | POST | /api/v1/users | body:UserCreateRequest | create_user |
| API-R020 | DELETE | /api/v1/users/{username} | path | deactivate_user |
| API-R021 | GET | /api/v1/access | sin parámetros | access |
| API-R022 | POST | /api/v1/lab/communication | body:LabCommunicationRequest | lab_communication |
| API-R023 | POST | /api/v1/lab/fault | body:LabFaultRequest | lab_fault |
| API-R024 | POST | /api/v1/lab/clear-faults | sin parámetros | lab_clear_faults |
| API-R025 | GET | /api/v1/lab/families | sin parámetros | family_catalog |
| API-R026 | GET | /api/v1/lab/family | sin parámetros | family_state |
| API-R027 | POST | /api/v1/lab/family/select | body:FamilySelectRequest | family_select |
| API-R028 | POST | /api/v1/lab/family/command | body:FamilyCommandRequest | family_command |
| API-R029 | POST | /api/v1/lab/family/advance | body:FamilyAdvanceRequest | family_advance |
| API-R030 | POST | /api/v1/lab/family/speed | body:FamilySpeedRequest | family_speed |
| API-R031 | POST | /api/v1/lab/family/position | body:FamilyPositionRequest | family_position |
| API-R032 | POST | /api/v1/lab/family/torque | body:FamilyTorqueRequest | family_torque |
| API-R033 | POST | /api/v1/lab/family/fault | body:FamilyFaultRequest | family_fault |
| API-R034 | POST | /api/v1/lab/family/clear-faults | sin parámetros | family_clear_faults |
| API-R035 | GET | /api/v1/spatial | sin parámetros | spatial_list |
| API-R036 | GET | /api/v1/spatial/{spatial_id} | path | spatial_get |
| API-R037 | POST | /api/v1/spatial | body:SpatialCreateRequest | spatial_create |
| API-R038 | PUT | /api/v1/spatial/{spatial_id} | path; body:SpatialSaveRequest | spatial_save |
| API-R039 | GET | /api/v1/spatial/{spatial_id}/revisions | path; query:limit | spatial_revisions |
| API-R040 | GET | /api/v1/spatial/{spatial_id}/revisions/{revision} | path; path | spatial_revision |
| API-R041 | POST | /api/v1/spatial/import | body:SpatialImportRequest | spatial_import |
| API-R042 | GET | /api/v1/spatial/{spatial_id}/export | path | spatial_export |
| API-R043 | GET | /api/v1/spatial/{spatial_id}/audit | path; query:limit | spatial_audit |
| API-R044 | POST | /api/v1/spatial/{spatial_id}/report | path; body:SpatialReportRequest | spatial_report |
| API-R045 | POST | /api/v1/spatial/{spatial_id}/report/export | path; body:SpatialReportExportRequest | spatial_report_export |
| API-R046 | GET | /api/v1/portfolio | sin parámetros | portfolio_list |
| API-R047 | GET | /api/v1/portfolio/{code} | path | portfolio_get |
| API-R048 | POST | /api/v1/portfolio/install | body:PortfolioInstallRequest | portfolio_install |
| API-R049 | POST | /api/v1/portfolio/{code}/simulate | path; body:PortfolioSimulateRequest | portfolio_simulate |
| API-R050 | GET | /api/v1/portfolio/{code}/simulation/latest | path | portfolio_latest |
| API-R051 | POST | /api/v1/portfolio/{code}/restore | path | portfolio_restore |
| API-R052 | POST | /api/v1/portfolio/{code}/clone | path; body:PortfolioCloneRequest | portfolio_clone |
| API-R053 | POST | /api/v1/engineering/sizing/preview | body:EngineeringSizingRequest | engineering_sizing_preview |
| API-R054 | GET | /api/v1/engineering/sizing | query:project_id | engineering_sizing_list |
| API-R055 | POST | /api/v1/engineering/sizing | body:EngineeringSizingRequest | engineering_sizing_create |
| API-R056 | POST | /api/v1/engineering/sizing/compare | body:EngineeringSizingCompareRequest | engineering_sizing_compare |
| API-R057 | GET | /api/v1/engineering/sizing/{sizing_id} | path | engineering_sizing_get |
| API-R058 | PUT | /api/v1/engineering/sizing/{sizing_id} | path; body:EngineeringSizingSaveRequest | engineering_sizing_save |
| API-R059 | POST | /api/v1/engineering/sizing/{sizing_id}/status | path; body:EngineeringStatusRequest | engineering_sizing_status |
| API-R060 | POST | /api/v1/engineering/sizing/{sizing_id}/sensitivity | path | engineering_sizing_sensitivity |
| API-R061 | POST | /api/v1/engineering/applications/preview | body:EngineeringApplicationRequest | engineering_application_preview |
| API-R062 | GET | /api/v1/engineering/applications | query:project_id | engineering_application_list |
| API-R063 | POST | /api/v1/engineering/applications | body:EngineeringApplicationRequest | engineering_application_create |
| API-R064 | GET | /api/v1/engineering/applications/{application_id} | path | engineering_application_get |
| API-R065 | PUT | /api/v1/engineering/applications/{application_id} | path; body:EngineeringApplicationSaveRequest | engineering_application_save |
| API-R066 | POST | /api/v1/engineering/applications/{application_id}/status | path; body:EngineeringStatusRequest | engineering_application_status |
| API-R067 | POST | /api/v1/engineering/applications/{application_id}/evaluate | path; body:EngineeringApplicationEvaluateRequest | engineering_application_evaluate |
| API-R068 | POST | /api/v1/engineering/applications/{application_id}/simulate-multiaxis | path; body:EngineeringApplicationMultiaxisRequest | engineering_application_simulate_multiaxis |
| API-R069 | POST | /api/v1/engineering/applications/{application_id}/simulate-core | path; body:EngineeringApplicationCoreSimulateRequest | engineering_application_simulate_core |
| API-R070 | POST | /api/v1/engineering/applications/{application_id}/simulate | path; body:EngineeringApplicationSimulateRequest | engineering_application_simulate |
| API-R071 | POST | /api/v1/engineering/tuning/identify | body:EngineeringIdentifyRequest | engineering_tuning_identify |
| API-R072 | POST | /api/v1/engineering/tuning/preview | body:EngineeringTuningRequest | engineering_tuning_preview |
| API-R073 | GET | /api/v1/engineering/tuning | query:project_id | engineering_tuning_list |
| API-R074 | POST | /api/v1/engineering/tuning | body:EngineeringTuningRequest | engineering_tuning_create |
| API-R075 | GET | /api/v1/engineering/tuning/{tuning_id} | path | engineering_tuning_get |
| API-R076 | PUT | /api/v1/engineering/tuning/{tuning_id} | path; body:EngineeringTuningSaveRequest | engineering_tuning_save |
| API-R077 | POST | /api/v1/engineering/tuning/{tuning_id}/status | path; body:EngineeringStatusRequest | engineering_tuning_status |
| API-R078 | POST | /api/v1/engineering/tuning/compare | body:EngineeringTuningCompareRequest | engineering_tuning_compare |
| API-R079 | POST | /api/v1/engineering/tuning/{tuning_id}/apply | path; body:EngineeringTuningApplyRequest | engineering_tuning_apply |
| API-R080 | POST | /api/v1/engineering/tuning/{tuning_id}/rollback | path; body:EngineeringTuningRollbackRequest | engineering_tuning_rollback |
| API-R081 | POST | /api/v1/engineering/sequences/preview | body:EngineeringSequenceRequest | engineering_sequence_preview |
| API-R082 | GET | /api/v1/engineering/sequences | query:project_id | engineering_sequence_list |
| API-R083 | POST | /api/v1/engineering/sequences | body:EngineeringSequenceRequest | engineering_sequence_create |
| API-R084 | POST | /api/v1/engineering/sequences/runtime/{run_id}/scan | path; body:EngineeringSequenceScanRequest | engineering_sequence_scan |
| API-R085 | POST | /api/v1/engineering/sequences/runtime/{run_id}/stop | path | engineering_sequence_stop |
| API-R086 | POST | /api/v1/engineering/sequences/{sequence_id}/runtime/l2/start | path | engineering_sequence_l2_start |
| API-R087 | POST | /api/v1/engineering/sequences/runtime/l2/{run_id}/advance | path; body:EngineeringSequenceL2AdvanceRequest | engineering_sequence_l2_advance |
| API-R088 | POST | /api/v1/engineering/sequences/runtime/l2/{run_id}/stop | path | engineering_sequence_l2_stop |
| API-R089 | POST | /api/v1/engineering/sequences/runtime/l2/{run_id}/abort | path | engineering_sequence_l2_abort |
| API-R090 | GET | /api/v1/engineering/sequences/runtime/l2/status | query:run_id | engineering_sequence_l2_status |
| API-R091 | GET | /api/v1/engineering/sequences/runtime/l2/{run_id}/history | path; query:limit | engineering_sequence_l2_history |
| API-R092 | GET | /api/v1/engineering/sequences/executions | query:sequence_id; query:limit | engineering_sequence_executions |
| API-R093 | GET | /api/v1/engineering/sequences/{sequence_id} | path | engineering_sequence_get |
| API-R094 | PUT | /api/v1/engineering/sequences/{sequence_id} | path; body:EngineeringSequenceSaveRequest | engineering_sequence_save |
| API-R095 | POST | /api/v1/engineering/sequences/{sequence_id}/status | path; body:EngineeringStatusRequest | engineering_sequence_status |
| API-R096 | POST | /api/v1/engineering/sequences/{sequence_id}/compile | path | engineering_sequence_compile |
| API-R097 | POST | /api/v1/engineering/sequences/{sequence_id}/runtime/start | path | engineering_sequence_start |
| API-R098 | POST | /api/v1/engineering/commissioning/preview | body:EngineeringCommissioningRequest | engineering_commissioning_preview |
| API-R099 | GET | /api/v1/engineering/commissioning | query:project_id | engineering_commissioning_list |
| API-R100 | POST | /api/v1/engineering/commissioning | body:EngineeringCommissioningRequest | engineering_commissioning_create |
| API-R101 | GET | /api/v1/engineering/commissioning/runs | query:protocol_id; query:limit | engineering_commissioning_runs |
| API-R102 | GET | /api/v1/engineering/commissioning/runs/{run_id} | path | engineering_commissioning_run_get |
| API-R103 | POST | /api/v1/engineering/commissioning/runs/{run_id}/report | path | engineering_commissioning_report |
| API-R104 | GET | /api/v1/engineering/commissioning/{protocol_id} | path | engineering_commissioning_get |
| API-R105 | PUT | /api/v1/engineering/commissioning/{protocol_id} | path; body:EngineeringCommissioningSaveRequest | engineering_commissioning_save |
| API-R106 | POST | /api/v1/engineering/commissioning/{protocol_id}/status | path; body:EngineeringStatusRequest | engineering_commissioning_status |
| API-R107 | POST | /api/v1/engineering/commissioning/{protocol_id}/run | path; body:EngineeringCommissioningRunRequest | engineering_commissioning_execute |
| API-R108 | GET | /api/v1/engineering/commissioning/{protocol_id}/traceability | path | engineering_commissioning_traceability |
| API-R109 | GET | /api/v1/engineering/audit | query:limit | engineering_audit_all |
| API-R110 | GET | /api/v1/engineering/audit/verify | sin parámetros | engineering_audit_verify |
| API-R111 | GET | /api/v1/engineering/options | sin parámetros | engineering_options |
| API-R112 | GET | /api/v1/engineering/projects | query:status_filter | engineering_projects |
| API-R113 | POST | /api/v1/engineering/projects | body:EngineeringProjectCreateRequest | engineering_project_create |
| API-R114 | GET | /api/v1/engineering/projects/{project_id} | path | engineering_project_get |
| API-R115 | PUT | /api/v1/engineering/projects/{project_id} | path; body:EngineeringProjectSaveRequest | engineering_project_save |
| API-R116 | GET | /api/v1/engineering/projects/{project_id}/revisions | path; query:limit | engineering_project_revisions |
| API-R117 | GET | /api/v1/engineering/projects/{project_id}/revisions/{revision} | path; path | engineering_project_revision |
| API-R118 | GET | /api/v1/engineering/projects/{project_id}/compare | path; query:from_revision; query:to_revision | engineering_project_compare |
| API-R119 | POST | /api/v1/engineering/projects/{project_id}/status | path; body:EngineeringStatusRequest | engineering_project_status |
| API-R120 | POST | /api/v1/engineering/projects/{project_id}/branch | path | engineering_project_branch |
| API-R121 | POST | /api/v1/engineering/projects/{project_id}/rollback | path; body:EngineeringRollbackRequest | engineering_project_rollback |
| API-R122 | POST | /api/v1/engineering/projects/{project_id}/clone | path; body:EngineeringCloneRequest | engineering_project_clone |
| API-R123 | POST | /api/v1/engineering/projects/{project_id}/archive | path | engineering_project_archive |
| API-R124 | GET | /api/v1/engineering/projects/{project_id}/audit | path; query:limit | engineering_project_audit |
| API-R125 | GET | /api/v1/engineering/projects/{project_id}/traceability | path | engineering_project_traceability |
| API-R126 | GET | /api/v1/engineering/report-types | sin parámetros | engineering_report_types |
| API-R127 | POST | /api/v1/engineering/projects/{project_id}/reports/preview | path; body:EngineeringReportRequest | engineering_reports_preview |
| API-R128 | POST | /api/v1/engineering/projects/{project_id}/reports | path; body:EngineeringReportRequest | engineering_reports_generate |
| API-R129 | GET | /api/v1/engineering/projects/{project_id}/reports | path; query:report_type; query:limit | engineering_reports_list |
| API-R130 | GET | /api/v1/engineering/projects/{project_id}/reports/{report_id} | path; path; query:revision | engineering_reports_get |
| API-R131 | GET | /api/v1/engineering/projects/{project_id}/reports/{report_id}/export | path; path; query:format; query:revision | engineering_reports_export |
| API-R132 | POST | /api/v1/engineering/projects/{project_id}/report | path; query:payload | engineering_project_report |
| API-R133 | GET | /api/v1/engineering/projects/{project_id}/report/export | path; query:format; query:report_type; query:asset_id | engineering_project_report_export |
| API-R134 | POST | /api/v1/engineering/projects/{project_id}/documents | path; body:EngineeringDocumentRequest | engineering_project_document |
| API-R135 | GET | /api/v1/engineering/projects/{project_id}/documents/{document_id} | path; path | engineering_project_document_get |
| API-R136 | PUT | /api/v1/engineering/projects/{project_id}/permissions | path; body:EngineeringPermissionRequest | engineering_project_permissions |
| API-R137 | GET | /api/v1/engineering/projects/{project_id}/export | path | engineering_project_export |
| API-R138 | POST | /api/v1/engineering/projects/import | body:EngineeringImportRequest | engineering_project_import |
| API-R139 | GET | /api/v1/history/status | sin parámetros | history_status |
| API-R140 | GET | /api/v1/history/sessions | query:limit | history_sessions |
| API-R141 | GET | /api/v1/history/samples | query:installation_id; query:asset_id; query:axis_id; query:magnitude; query:session_id; query:start; query:end; query:start_ns; query:end_ns; query:status_filter; query:limit; query:cursor | history_samples |
| API-R142 | GET | /api/v1/history/states | query:installation_id; query:asset_id; query:axis_id; query:session_id; query:start; query:end; query:start_ns; query:end_ns; query:limit | history_states |
| API-R143 | GET | /api/v1/history/events | query:installation_id; query:asset_id; query:session_id; query:start; query:end; query:start_ns; query:end_ns; query:event_type; query:severity; query:limit | history_events |
| API-R144 | GET | /api/v1/history/coverage | query:start_ns; query:end_ns; query:installation_id; query:asset_id | history_coverage |
| API-R145 | GET | /api/v1/history/retention | sin parámetros | history_retention |
| API-R146 | POST | /api/v1/history/archive | body:HistoryArchiveRequest | history_archive |
| API-R147 | GET | /api/v1/reports/catalog | sin parámetros | reports_catalog |
| API-R148 | GET | /api/v1/reports/templates | sin parámetros | reports_templates |
| API-R149 | POST | /api/v1/reports/preview | body:ReportPreviewRequest | reports_preview |
| API-R150 | POST | /api/v1/reports/export | body:ReportExportRequest | reports_export |
| API-R151 | GET | /api/v1/history/export.csv | query:installation_id; query:asset_id; query:magnitude; query:start; query:end; query:timezone; query:limit | history_export_csv |
| API-R152 | POST | /api/v1/reports/archive | body:ReportArchiveRequest | reports_archive |
| API-R153 | GET | /api/v1/reports/archive | query:installation_id; query:limit | reports_archive_list |
| API-R154 | GET | /api/v1/reports/archive/{report_id} | path; query:revision | reports_archive_get |
| API-R155 | WEBSOCKET | /ws/v1/telemetry | query:websocket | telemetry_socket |
| API-R156 | WEBSOCKET | /ws/v1/events | query:websocket | events_socket |

### 3.3 API — modelos Pydantic (58 modelos, 138 campos)

| ID | Campo | Tipo | Default | Validación |
|---|---|---|---|---|
| API-F001 | LoginRequest.username | <class 'str'> | Field(max_length=128) | Pydantic runtime model_fields |
| API-F002 | LoginRequest.password | <class 'str'> | Field(max_length=1024) | Pydantic runtime model_fields |
| API-F003 | CommandRequest.type | Literal['enable', 'start', 'stop', 'disable', 'reset'] | — | Pydantic runtime model_fields |
| API-F004 | CommandRequest.reference_rpm | <class 'float'> | 0.0 | Pydantic runtime model_fields |
| API-F005 | ConfigValidateRequest.updates | dict[str, float] | Field(default_factory=dict) | Pydantic runtime model_fields |
| API-F006 | ConfigChangeRequest.updates | dict[str, float] | Field(default_factory=dict) | Pydantic runtime model_fields |
| API-F007 | ConfigChangeRequest.reason | <class 'str'> | '' | Pydantic runtime model_fields |
| API-F008 | ConfigChangeRequest.authorization_id | <class 'str'> | '' | Pydantic runtime model_fields |
| API-F009 | ConfigChangeRequest.operational | <class 'bool'> | False | Pydantic runtime model_fields |
| API-F010 | UserCreateRequest.username | <class 'str'> | — | Pydantic runtime model_fields |
| API-F011 | UserCreateRequest.role | Literal['operator', 'technician', 'admin'] | — | Pydantic runtime model_fields |
| API-F012 | UserCreateRequest.password | <class 'str'> | — | Pydantic runtime model_fields |
| API-F013 | LabCommunicationRequest.available | <class 'bool'> | — | Pydantic runtime model_fields |
| API-F014 | FamilySelectRequest.family | <class 'str'> | — | Pydantic runtime model_fields |
| API-F015 | FamilySelectRequest.variant | <class 'str'> | — | Pydantic runtime model_fields |
| API-F016 | FamilySelectRequest.reason | <class 'str'> | '' | Pydantic runtime model_fields |
| API-F017 | FamilySelectRequest.authorization_id | <class 'str'> | '' | Pydantic runtime model_fields |
| API-F018 | FamilyCommandRequest.type | Literal['enable', 'start', 'stop', 'disable', 'reset'] | — | Pydantic runtime model_fields |
| API-F019 | FamilyCommandRequest.reference_rpm | <class 'float'> | 0.0 | Pydantic runtime model_fields |
| API-F020 | FamilyAdvanceRequest.milliseconds | <class 'int'> | Field(ge=0, le=60000) | Pydantic runtime model_fields |
| API-F021 | FamilySpeedRequest.rpm | <class 'float'> | — | Pydantic runtime model_fields |
| API-F022 | FamilyPositionRequest.position_rad | <class 'float'> | — | Pydantic runtime model_fields |
| API-F023 | FamilyTorqueRequest.torque_nm | <class 'float'> | — | Pydantic runtime model_fields |
| API-F024 | FamilyFaultRequest.fault | Literal['bus_undervoltage', 'bus_overvoltage', 'motor_overtemperature', 'phase_loss', 'encoder_loss'] | — | Pydantic runtime model_fields |
| API-F025 | FamilyFaultRequest.active | <class 'bool'> | — | Pydantic runtime model_fields |
| API-F026 | SpatialCreateRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F027 | SpatialCreateRequest.catalog | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F028 | SpatialSaveRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F029 | SpatialSaveRequest.catalog | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F030 | SpatialSaveRequest.expected_revision | <class 'int'> | Field(ge=1) | Pydantic runtime model_fields |
| API-F031 | SpatialImportRequest.bundle_base64 | <class 'str'> | — | Pydantic runtime model_fields |
| API-F032 | LabFaultRequest.fault | Literal['overcurrent', 'overvoltage', 'undervoltage', 'motor_overtemperature', 'power_overtemperature', 'encoder_loss'] | — | Pydantic runtime model_fields |
| API-F033 | LabFaultRequest.active | <class 'bool'> | — | Pydantic runtime model_fields |
| API-F034 | HistoryArchiveRequest.before_ns | <class 'int'> | — | Pydantic runtime model_fields |
| API-F035 | HistoryArchiveRequest.reason | <class 'str'> | '' | Pydantic runtime model_fields |
| API-F036 | ReportPreviewRequest.families | list[str] | Field(default_factory=list) | Pydantic runtime model_fields |
| API-F037 | ReportPreviewRequest.scope | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F038 | ReportPreviewRequest.period | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F039 | ReportPreviewRequest.options | dict[str, Any] | Field(default_factory=dict) | Pydantic runtime model_fields |
| API-F040 | ReportPreviewRequest.template | str \| dict[str, Any] \| None | None | Pydantic runtime model_fields |
| API-F041 | ReportArchiveRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F042 | ReportArchiveRequest.reason | <class 'str'> | '' | Pydantic runtime model_fields |
| API-F043 | ReportExportRequest.families | list[str] | — | Pydantic runtime model_fields |
| API-F044 | ReportExportRequest.scope | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F045 | ReportExportRequest.period | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F046 | ReportExportRequest.options | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F047 | ReportExportRequest.template | str \| dict[str, Any] \| None | — | Pydantic runtime model_fields |
| API-F048 | ReportExportRequest.format | Literal['csv', 'pdf'] | 'csv' | Pydantic runtime model_fields |
| API-F049 | PortfolioInstallItem.code | <class 'str'> | — | Pydantic runtime model_fields |
| API-F050 | PortfolioInstallItem.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F051 | PortfolioInstallItem.catalog | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F052 | PortfolioInstallRequest.projects | list[main.PortfolioInstallItem] | — | Pydantic runtime model_fields |
| API-F053 | PortfolioSimulateRequest.seed | int \| None | Field(default=None, ge=0) | Pydantic runtime model_fields |
| API-F054 | PortfolioCloneRequest.code | <class 'str'> | — | Pydantic runtime model_fields |
| API-F055 | PortfolioCloneRequest.name | <class 'str'> | — | Pydantic runtime model_fields |
| API-F056 | SpatialReportRequest.options | dict[str, Any] | Field(default_factory=dict) | Pydantic runtime model_fields |
| API-F057 | SpatialReportExportRequest.options | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F058 | SpatialReportExportRequest.format | Literal['csv', 'pdf'] | 'csv' | Pydantic runtime model_fields |
| API-F059 | EngineeringProjectCreateRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F060 | EngineeringProjectCreateRequest.references | dict[str, Any] \| None | None | Pydantic runtime model_fields |
| API-F061 | EngineeringProjectSaveRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F062 | EngineeringProjectSaveRequest.expected_revision | <class 'int'> | Field(ge=1) | Pydantic runtime model_fields |
| API-F063 | EngineeringProjectSaveRequest.references | dict[str, Any] \| None | None | Pydantic runtime model_fields |
| API-F064 | EngineeringStatusRequest.status | Literal['en_revision', 'borrador', 'aprobado', 'obsoleto', 'archivado'] | — | Pydantic runtime model_fields |
| API-F065 | EngineeringRollbackRequest.target_revision | <class 'int'> | Field(ge=1) | Pydantic runtime model_fields |
| API-F066 | EngineeringSizingRequest.study | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F067 | EngineeringSizingRequest.inputs | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F068 | EngineeringSizingSaveRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F069 | EngineeringSizingSaveRequest.expected_revision | <class 'int'> | Field(ge=1) | Pydantic runtime model_fields |
| API-F070 | EngineeringSizingCompareRequest.left | <class 'str'> | — | Pydantic runtime model_fields |
| API-F071 | EngineeringSizingCompareRequest.right | <class 'str'> | — | Pydantic runtime model_fields |
| API-F072 | EngineeringApplicationRequest.application | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F073 | EngineeringApplicationRequest.parameters | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F074 | EngineeringApplicationRequest.operating_envelope | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F075 | EngineeringApplicationRequest.simulation_binding | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F076 | EngineeringApplicationRequest.constraints | dict[str, Any] \| None | None | Pydantic runtime model_fields |
| API-F077 | EngineeringApplicationRequest.interface | dict[str, Any] \| None | None | Pydantic runtime model_fields |
| API-F078 | EngineeringApplicationSaveRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F079 | EngineeringApplicationSaveRequest.expected_revision | <class 'int'> | Field(ge=1) | Pydantic runtime model_fields |
| API-F080 | EngineeringApplicationEvaluateRequest.speed_rad_s | <class 'str'> | — | Pydantic runtime model_fields |
| API-F081 | EngineeringApplicationSimulateRequest.steps | <class 'int'> | Field(default=10000, ge=0, le=1000000) | Pydantic runtime model_fields |
| API-F082 | EngineeringApplicationSimulateRequest.dt_s | <class 'str'> | '0.0001' | Pydantic runtime model_fields |
| API-F083 | EngineeringApplicationSimulateRequest.speed_rad_s | <class 'str'> | '0' | Pydantic runtime model_fields |
| API-F084 | EngineeringApplicationSimulateRequest.motor_torque_nm | str \| None | None | Pydantic runtime model_fields |
| API-F085 | EngineeringApplicationCoreSimulateRequest.steps | <class 'int'> | Field(default=1000, ge=1, le=1000000) | Pydantic runtime model_fields |
| API-F086 | EngineeringApplicationCoreSimulateRequest.dt_s | <class 'str'> | '0.001' | Pydantic runtime model_fields |
| API-F087 | EngineeringApplicationMultiaxisRequest.master_rpm | <class 'str'> | '100' | Pydantic runtime model_fields |
| API-F088 | EngineeringApplicationMultiaxisRequest.duration_ms | <class 'int'> | Field(default=1000, ge=1, le=60000) | Pydantic runtime model_fields |
| API-F089 | EngineeringApplicationMultiaxisRequest.fault_axis | int \| None | Field(default=None, ge=0, le=7) | Pydantic runtime model_fields |
| API-F090 | EngineeringApplicationMultiaxisRequest.fault | <class 'str'> | '' | Pydantic runtime model_fields |
| API-F091 | EngineeringApplicationMultiaxisRequest.master_position_rad | str \| None | None | Pydantic runtime model_fields |
| API-F092 | EngineeringApplicationMultiaxisRequest.disturbance_axis | int \| None | Field(default=None, ge=0, le=7) | Pydantic runtime model_fields |
| API-F093 | EngineeringApplicationMultiaxisRequest.disturbance_torque_nm | str \| None | None | Pydantic runtime model_fields |
| API-F094 | EngineeringApplicationMultiaxisRequest.coupling | <class 'bool'> | True | Pydantic runtime model_fields |
| API-F095 | EngineeringApplicationMultiaxisRequest.seed | <class 'int'> | Field(default=0, ge=0) | Pydantic runtime model_fields |
| API-F096 | EngineeringIdentifyRequest.samples | list[dict[str, Any]] | — | Pydantic runtime model_fields |
| API-F097 | EngineeringIdentifyRequest.sample_period_s | <class 'str'> | — | Pydantic runtime model_fields |
| API-F098 | EngineeringIdentifyRequest.seed | int \| None | None | Pydantic runtime model_fields |
| API-F099 | EngineeringTuningRequest.study | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F100 | EngineeringTuningRequest.plant_model | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F101 | EngineeringTuningRequest.experiment | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F102 | EngineeringTuningRequest.algorithm | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F103 | EngineeringTuningSaveRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F104 | EngineeringTuningSaveRequest.expected_revision | <class 'int'> | Field(ge=1) | Pydantic runtime model_fields |
| API-F105 | EngineeringTuningCompareRequest.left | <class 'str'> | — | Pydantic runtime model_fields |
| API-F106 | EngineeringTuningCompareRequest.right | <class 'str'> | — | Pydantic runtime model_fields |
| API-F107 | EngineeringTuningApplyRequest.authorization_id | <class 'str'> | — | Pydantic runtime model_fields |
| API-F108 | EngineeringTuningRollbackRequest.previous | dict[str, float] | — | Pydantic runtime model_fields |
| API-F109 | EngineeringTuningRollbackRequest.authorization_id | <class 'str'> | — | Pydantic runtime model_fields |
| API-F110 | EngineeringSequenceRequest.sequence | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F111 | EngineeringSequenceRequest.interface | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F112 | EngineeringSequenceRequest.steps | list[dict[str, Any]] | — | Pydantic runtime model_fields |
| API-F113 | EngineeringSequenceRequest.transitions | list[dict[str, Any]] | — | Pydantic runtime model_fields |
| API-F114 | EngineeringSequenceRequest.timing | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F115 | EngineeringSequenceRequest.semantics | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F116 | EngineeringSequenceRequest.branches | list[dict[str, Any]] \| None | None | Pydantic runtime model_fields |
| API-F117 | EngineeringSequenceSaveRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F118 | EngineeringSequenceSaveRequest.expected_revision | <class 'int'> | Field(ge=1) | Pydantic runtime model_fields |
| API-F119 | EngineeringSequenceScanRequest.inputs | dict[str, Any] | Field(default_factory=dict) | Pydantic runtime model_fields |
| API-F120 | EngineeringSequenceScanRequest.now_ms | <class 'int'> | Field(default=0, ge=0) | Pydantic runtime model_fields |
| API-F121 | EngineeringSequenceScanRequest.protection_trip | <class 'bool'> | False | Pydantic runtime model_fields |
| API-F122 | EngineeringSequenceScanRequest.command_channel_enabled | <class 'bool'> | True | Pydantic runtime model_fields |
| API-F123 | EngineeringSequenceL2AdvanceRequest.milliseconds | <class 'int'> | Field(default=1, ge=1, le=10000) | Pydantic runtime model_fields |
| API-F124 | EngineeringSequenceL2AdvanceRequest.inputs | dict[str, Any] | Field(default_factory=dict) | Pydantic runtime model_fields |
| API-F125 | EngineeringCommissioningRequest.protocol | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F126 | EngineeringCommissioningRequest.preconditions | list[dict[str, Any]] | — | Pydantic runtime model_fields |
| API-F127 | EngineeringCommissioningRequest.cases | list[dict[str, Any]] | — | Pydantic runtime model_fields |
| API-F128 | EngineeringCommissioningSaveRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F129 | EngineeringCommissioningSaveRequest.expected_revision | <class 'int'> | Field(ge=1) | Pydantic runtime model_fields |
| API-F130 | EngineeringCommissioningRunRequest.seed | <class 'int'> | Field(ge=0, default=0) | Pydantic runtime model_fields |
| API-F131 | EngineeringCloneRequest.project_id | <class 'str'> | — | Pydantic runtime model_fields |
| API-F132 | EngineeringCloneRequest.code | <class 'str'> | — | Pydantic runtime model_fields |
| API-F133 | EngineeringCloneRequest.name | <class 'str'> | — | Pydantic runtime model_fields |
| API-F134 | EngineeringImportRequest.bundle_base64 | <class 'str'> | Field(max_length=120000000) | Pydantic runtime model_fields |
| API-F135 | EngineeringReportRequest.report_type | <class 'str'> | 'consolidated' | Pydantic runtime model_fields |
| API-F136 | EngineeringReportRequest.asset_id | str \| None | None | Pydantic runtime model_fields |
| API-F137 | EngineeringDocumentRequest.document | dict[str, Any] | — | Pydantic runtime model_fields |
| API-F138 | EngineeringPermissionRequest.permissions | list[dict[str, Any]] | — | Pydantic runtime model_fields |

### 3.4 Envelope común B41–B46 (12 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| ENV-01 | schema_version | string | obligatorio | controlcore.project\ |
| ENV-02 | record_id | id | obligatorio | coincide con id interno |
| ENV-03 | revision | entero ≥1 | obligatorio | monótona |
| ENV-04 | content_hash | sha256 | obligatorio | verificado |
| ENV-05 | previous_revision | entero o null | opcional | < revision |
| ENV-06 | status | enum | obligatorio | borrador\ |
| ENV-07 | created_at | RFC3339 | obligatorio | texto |
| ENV-08 | created_by | texto | obligatorio | autor |
| ENV-09 | approved_by | texto\ | null | condicional |
| ENV-10 | approved_at | RFC3339\ | null | condicional |
| ENV-11 | provenance | objeto | obligatorio | origen/herramientas/fuentes |
| ENV-12 | integrity | objeto | obligatorio | SHA-256 |

### 3.5 B41 — Proyecto (53 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B41-01 | project.project_id | id | obligatorio | =record_id |
| B41-02 | project.code | texto | obligatorio | no vacío |
| B41-03 | project.name | texto | obligatorio | no vacío |
| B41-04 | project.timezone | IANA | obligatorio | ZoneInfo válida |
| B41-05 | project.customer_ref | texto\ | null | opcional |
| B41-06 | project.description | texto\ | null | opcional |
| B41-07 | scope.installation_ids | lista id | opcional | subconjunto de installations |
| B41-08 | scope.asset_ids | lista id | opcional | subconjunto de assets |
| B41-09 | scope.axis_ids | lista id | opcional | lista de textos |
| B41-10 | installations[].installation_id | id | obligatorio | único |
| B41-11 | installations[].name | texto | obligatorio | — |
| B41-12 | installations[].site | texto | opcional | — |
| B41-13 | installations[].spatial_id | id\ | null | opcional |
| B41-14 | installations[].timezone | IANA | obligatorio | ZoneInfo válida |
| B41-15 | installations[].asset_ids | lista id | obligatorio | no vacía, existentes |
| B41-16 | installations[].status | enum | obligatorio | activa\ |
| B41-17 | installations[].geometry (prohibido) | prohibido | — | no duplicar geometría B39 |
| B41-18 | installations[].placements (prohibido) | prohibido | — | no duplicar geometría B39 |
| B41-19 | installations[].routes (prohibido) | prohibido | — | no duplicar geometría B39 |
| B41-20 | installations[].symbols (prohibido) | prohibido | — | no duplicar geometría B39 |
| B41-21 | installations[].ports (prohibido) | prohibido | — | no duplicar geometría B39 |
| B41-22 | installations[].coordinates (prohibido) | prohibido | — | no duplicar geometría B39 |
| B41-23 | installations[].topology (prohibido) | prohibido | — | no duplicar geometría B39 |
| B41-24 | assets[].asset_id | id | obligatorio | único |
| B41-25 | assets[].name | texto | obligatorio | — |
| B41-26 | assets[].asset_kind | enum | obligatorio | motor\ |
| B41-27 | assets[].family | texto\ | null | opcional |
| B41-28 | assets[].variant | texto\ | null | opcional |
| B41-29 | assets[].catalog_ref | referencia\ | null | opcional |
| B41-30 | assets[].configuration_ref | referencia\ | null | opcional |
| B41-31 | assets[].axis_ids | lista id | opcional | lista |
| B41-32 | assets[].parent_asset_id | id\ | null | opcional |
| B41-33 | assets[].status | enum | obligatorio | activo\ |
| B41-34 | configurations[].id | referencia | opcional | lista de objetos |
| B41-35 | configurations[].kind | referencia | opcional | lista de objetos |
| B41-36 | configurations[].revision | referencia | opcional | lista de objetos |
| B41-37 | configurations[].content_hash | referencia | opcional | lista de objetos |
| B41-38 | scenarios[].id | referencia | opcional | content_hash requerido |
| B41-39 | scenarios[].kind | referencia | opcional | content_hash requerido |
| B41-40 | scenarios[].revision | referencia | opcional | content_hash requerido |
| B41-41 | scenarios[].content_hash | referencia | opcional | content_hash requerido |
| B41-42 | scenarios[].seed | entero ≥0 | condicional | requerido si data_mode=simulado |
| B41-43 | scenarios[].clock_domain | enum\ | null | opcional |
| B41-44 | documents[].document_id | id | obligatorio | único en lista |
| B41-45 | documents[].sha256 | hash | obligatorio | SHA-256 |
| B41-46 | documents[].bytes | entero ≥0 | obligatorio | — |
| B41-47 | documents[].revision | entero | opcional | — |
| B41-48 | documents[].media_type | texto | opcional | — |
| B41-49 | permissions[].subject | texto | obligatorio | — |
| B41-50 | permissions[].capabilities | lista enum | obligatorio | capacidades B41 |
| B41-51 | traceability[].requirement_id | id | obligatorio | — |
| B41-52 | traceability[].artifact_ref | objeto | obligatorio | kind/id/revision |
| B41-53 | traceability[].status | texto | opcional | — |

### 3.6 B42 — Dimensionamiento (66 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B42-01 | inputs.load.static_torque_nm | N*m | obligatorio | finito con signo físico |
| B42-02 | inputs.load.friction_torque_nm | N*m | obligatorio | finito con signo físico |
| B42-03 | inputs.load.inertia_kg_m2 | kg*m2 | obligatorio | ≥0 |
| B42-04 | inputs.load.motor_inertia_kg_m2 | kg*m2 | obligatorio | ≥0 |
| B42-05 | inputs.transmission.ratio | 1 | obligatorio | >0 |
| B42-06 | inputs.transmission.efficiency | 1 | obligatorio | (0,1] |
| B42-07 | inputs.motion.initial_speed_rad_s | rad/s | obligatorio | finito con signo físico |
| B42-08 | inputs.motion.final_speed_rad_s | rad/s | obligatorio | finito con signo físico |
| B42-09 | inputs.motion.acceleration_time_s | s | obligatorio | >0 |
| B42-10 | inputs.cycle.segments[].duration_s | s | obligatorio en segmento | >0 |
| B42-11 | inputs.cycle.segments[].speed_rad_s | rad/s | obligatorio en segmento | finito |
| B42-12 | inputs.cycle.segments[].torque_nm | N*m | obligatorio en segmento | finito |
| B42-13 | inputs.braking.torque_nm | N*m | opcional | >0 |
| B42-14 | inputs.braking.initial_speed_rad_s | rad/s | opcional | finito |
| B42-15 | inputs.braking.final_speed_rad_s | rad/s | opcional | finito |
| B42-16 | inputs.thermal.resistance_k_per_w | K/W | obligatorio | >0 |
| B42-17 | inputs.thermal.time_constant_s | s | obligatorio | >0 |
| B42-18 | inputs.thermal.motor_efficiency | 1 | obligatorio | (0,1] |
| B42-19 | inputs.thermal.standstill_excitation | enum | opcional | auto\ |
| B42-20 | inputs.thermal.motor_family | enum | opcional si hay grupo eléctrico | 7 familias |
| B42-21 | inputs.thermal.winding_resistance_ohm | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-22 | inputs.thermal.torque_constant_nm_per_a | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-23 | inputs.thermal.stator_resistance_ohm | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-24 | inputs.thermal.rotor_resistance_ohm | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-25 | inputs.thermal.magnetizing_inductance_h | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-26 | inputs.thermal.rotor_inductance_h | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-27 | inputs.thermal.rotor_flux_wb | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-28 | inputs.thermal.field_resistance_ohm | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-29 | inputs.thermal.field_current_a | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-30 | inputs.thermal.phase_resistance_ohm | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-31 | inputs.thermal.holding_current_a | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-32 | inputs.thermal.holding_torque_nm | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-33 | inputs.thermal.energized_phases | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-34 | inputs.thermal.minimum_inductance_h | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-35 | inputs.thermal.maximum_inductance_h | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-36 | inputs.thermal.saturation_current_a | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-37 | inputs.thermal.rotor_teeth | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-38 | inputs.thermal.maximum_current_a | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-39 | inputs.thermal.pole_pairs | unidad declarada/1 | opcional condicionado | grupo completo por familia; positivos/órdenes |
| B42-40 | inputs.limits.max_speed_rad_s | rad/s | opcional | ≥0 |
| B42-41 | inputs.limits.max_torque_nm | N*m | opcional | ≥0 |
| B42-42 | inputs.limits.max_power_w | W | opcional | ≥0 |
| B42-43 | inputs.limits.max_ambient_temperature_c | C | opcional | finito |
| B42-44 | inputs.environment.ambient_temperature_c | C | opcional | finito |
| B42-45 | inputs.environment.altitude_m | m | opcional | finito |
| B42-46 | inputs.environment.cooling | texto | opcional | metadato no usado por ley |
| B42-47 | inputs.supply.voltage_v | V | opcional | >0 |
| B42-48 | inputs.catalog_candidates | lista texto | opcional | sólo referencias declaradas |
| B42-49 | inputs.correlations[].path_a | texto/texto/1 | opcional | coeficiente en [-1,1], único por par |
| B42-50 | inputs.correlations[].path_b | texto/texto/1 | opcional | coeficiente en [-1,1], único por par |
| B42-51 | inputs.correlations[].coefficient | texto/texto/1 | opcional | coeficiente en [-1,1], único por par |
| B42-52 | inputs.*.uncertainty.status | enum | opcional | cuantificada\ |
| B42-53 | inputs.*.uncertainty.value | unidad de entrada | condicional | ≥0, finito |
| B42-54 | inputs.*.uncertainty.unit | unidad | condicional | igual a la entrada |
| B42-55 | inputs.*.uncertainty.coverage | texto | opcional | metadatos |
| B42-56 | inputs.*.uncertainty.confidence | texto | opcional | metadatos |
| B42-57 | inputs.*.uncertainty.method_ref | texto | opcional | metadatos |
| B42-58 | inputs.*.uncertainty.source_ref | texto | opcional | metadatos |
| B42-59 | selection.components[].catalog_ref | referencia | opcional | componente B22 existente |
| B42-60 | study.study_id | id | obligatorio | referencias proyecto |
| B42-61 | study.project_id | id | obligatorio | referencias proyecto |
| B42-62 | study.installation_id | id | obligatorio | referencias proyecto |
| B42-63 | study.asset_id | id | obligatorio | referencias proyecto |
| B42-64 | study.mode | enum/texto | obligatorio | contrato B42 |
| B42-65 | study.method_version | enum/texto | obligatorio | contrato B42 |
| B42-66 | study.status | enum/texto | obligatorio | contrato B42 |

### 3.7 B43 — Aplicaciones (113 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B43-01 | application.application_id | id | obligatorio | =record_id |
| B43-02 | application.kind | enum | obligatorio | conveyor,pump,fan,compressor,hoist,positioning,winding,multi_axis |
| B43-03 | application.project_id | id | obligatorio | referencias B41 |
| B43-04 | application.installation_id | id | obligatorio | referencias B41 |
| B43-05 | application.asset_id | id | obligatorio | referencias B41 |
| B43-06 | application.axis_id | id | obligatorio | referencias B41 |
| B43-07 | application.model_version | texto | obligatorio | controlcore.application.<kind>/1 |
| B43-08 | application.compressor_type | enum | condicional | reciprocating\ |
| B43-09 | application.axes[].axis_id | id | condicional multi_axis | ≥2 ejes, únicos |
| B43-10 | application.axes[].inertia_kg_m2 | kg*m2 | condicional | >0 |
| B43-11 | application.axes[].max_speed_rad_s | rad/s | condicional | >0 |
| B43-12 | application.axes[].max_torque_nm | N*m | condicional | >0 |
| B43-13 | application.axes[].ratio | 1 | opcional | >0 |
| B43-14 | application.axes[].offset_rad | rad | opcional | finito |
| B43-15 | application.axes[].following_error_limit_rad | rad | opcional | >0 |
| B43-16 | application.kinematic_relations[].relation_id | id | opcional | único |
| B43-17 | application.kinematic_relations[].kind | enum | opcional | rigid_gearing\ |
| B43-18 | application.kinematic_relations[].master_axis | id | opcional | ejes existentes |
| B43-19 | application.kinematic_relations[].follower_axis | id | opcional | ejes existentes |
| B43-20 | application.kinematic_relations[].ratio | 1 | opcional | >0 |
| B43-21 | application.kinematic_relations[].offset_rad | rad | opcional | finito |
| B43-22 | application.kinematic_relations[].stiffness_nm_rad | N*m/rad | opcional | ≥0 |
| B43-23 | application.kinematic_relations[].damping_nms_rad | N*m*s/rad | opcional | ≥0 |
| B43-24 | parameters.mass_kg [conveyor] | kg | obligatorio | dominio de conveyor; ver validación |
| B43-25 | parameters.belt_speed_m_s [conveyor] | m/s | obligatorio | dominio de conveyor; ver validación |
| B43-26 | parameters.friction_coefficient [conveyor] | 1 | obligatorio | dominio de conveyor; ver validación |
| B43-27 | parameters.incline_deg [conveyor] | deg | obligatorio | dominio de conveyor; ver validación |
| B43-28 | parameters.pulley_radius_m [conveyor] | m | obligatorio | dominio de conveyor; ver validación |
| B43-29 | parameters.gear_ratio [conveyor] | 1 | obligatorio | dominio de conveyor; ver validación |
| B43-30 | parameters.gear_efficiency [conveyor] | 1 | obligatorio | dominio de conveyor; ver validación |
| B43-31 | parameters.flow_m3_s [pump] | m3/s | obligatorio | dominio de pump; ver validación |
| B43-32 | parameters.head_m [pump] | m | obligatorio | dominio de pump; ver validación |
| B43-33 | parameters.density_kg_m3 [pump] | kg/m3 | obligatorio | dominio de pump; ver validación |
| B43-34 | parameters.efficiency [pump] | 1 | obligatorio | dominio de pump; ver validación |
| B43-35 | parameters.static_head_m [pump] | m | obligatorio | finito con signo (altura estática firmada; DEC-ROB-04-001) |
| B43-36 | parameters.rated_speed_rad_s [pump] | rad/s | obligatorio | dominio de pump; ver validación |
| B43-37 | parameters.flow_m3_s [fan] | m3/s | obligatorio | dominio de fan; ver validación |
| B43-38 | parameters.pressure_pa [fan] | Pa | obligatorio | dominio de fan; ver validación |
| B43-39 | parameters.density_kg_m3 [fan] | kg/m3 | obligatorio | dominio de fan; ver validación |
| B43-40 | parameters.efficiency [fan] | 1 | obligatorio | dominio de fan; ver validación |
| B43-41 | parameters.rated_speed_rad_s [fan] | rad/s | obligatorio | dominio de fan; ver validación |
| B43-42 | parameters.flow_m3_s [compressor] | m3/s | obligatorio | dominio de compressor; ver validación |
| B43-43 | parameters.suction_pressure_pa [compressor] | Pa | obligatorio | dominio de compressor; ver validación |
| B43-44 | parameters.discharge_pressure_pa [compressor] | Pa | obligatorio | dominio de compressor; ver validación |
| B43-45 | parameters.efficiency [compressor] | 1 | obligatorio | dominio de compressor; ver validación |
| B43-46 | parameters.rated_speed_rad_s [compressor] | rad/s | obligatorio | dominio de compressor; ver validación |
| B43-47 | parameters.mass_kg [hoist] | kg | obligatorio | dominio de hoist; ver validación |
| B43-48 | parameters.gravity_m_s2 [hoist] | m/s2 | obligatorio | dominio de hoist; ver validación |
| B43-49 | parameters.radius_m [hoist] | m | obligatorio | dominio de hoist; ver validación |
| B43-50 | parameters.counterweight_kg [hoist] | kg | obligatorio | dominio de hoist; ver validación |
| B43-51 | parameters.brake_torque_nm [hoist] | N*m | obligatorio | dominio de hoist; ver validación |
| B43-52 | parameters.speed_m_s [hoist] | m/s | obligatorio | dominio de hoist; ver validación |
| B43-53 | parameters.mass_kg [positioning] | kg | obligatorio | dominio de positioning; ver validación |
| B43-54 | parameters.inertia_kg_m2 [positioning] | kg*m2 | obligatorio | dominio de positioning; ver validación |
| B43-55 | parameters.stroke_m [positioning] | m | obligatorio | dominio de positioning; ver validación |
| B43-56 | parameters.acceleration_m_s2 [positioning] | m/s2 | obligatorio | dominio de positioning; ver validación |
| B43-57 | parameters.deceleration_m_s2 [positioning] | m/s2 | obligatorio | dominio de positioning; ver validación |
| B43-58 | parameters.dwell_s [positioning] | s | obligatorio | dominio de positioning; ver validación |
| B43-59 | parameters.precision_m [positioning] | m | obligatorio | dominio de positioning; ver validación |
| B43-60 | parameters.friction_nm [positioning] | N*m | obligatorio | dominio de positioning; ver validación |
| B43-61 | parameters.tension_n [winding] | N | obligatorio | dominio de winding; ver validación |
| B43-62 | parameters.radius_min_m [winding] | m | obligatorio | dominio de winding; ver validación |
| B43-63 | parameters.radius_max_m [winding] | m | obligatorio | dominio de winding; ver validación |
| B43-64 | parameters.width_m [winding] | m | obligatorio | dominio de winding; ver validación |
| B43-65 | parameters.line_speed_m_s [winding] | m/s | obligatorio | dominio de winding; ver validación |
| B43-66 | parameters.inertia_kg_m2 [winding] | kg*m2 | obligatorio | dominio de winding; ver validación |
| B43-67 | parameters.taper [winding] | 1 | obligatorio | dominio de winding; ver validación |
| B43-68 | parameters.sync_tolerance_rad [multi_axis] | rad | obligatorio | dominio de multi_axis; ver validación |
| B43-69 | parameters.coupling_stiffness_nm_rad [multi_axis] | N*m/rad | obligatorio | dominio de multi_axis; ver validación |
| B43-70 | parameters.max_speed_rad_s [multi_axis] | rad/s | obligatorio | dominio de multi_axis; ver validación |
| B43-71 | parameters.thermodynamic_model [compressor] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-72 | parameters.suction_temperature_k [compressor] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-73 | parameters.specific_heat_ratio [compressor] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-74 | parameters.gas_constant_j_kg_k [compressor] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-75 | parameters.drive_radius_m [positioning] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-76 | parameters.angular_acceleration_rad_s2 [positioning] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-77 | parameters.coupling_damping_nms_rad [multi_axis] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-78 | parameters.inertia_kg_m2 [inercia genérica] | kg*m2 | opcional | >0; usada en simulación |
| B43-79 | operating_envelope.max_speed_rad_s | rad/s\ | N*m\ | W\ |
| B43-80 | operating_envelope.max_torque_nm | rad/s\ | N*m\ | W\ |
| B43-81 | operating_envelope.max_power_w | rad/s\ | N*m\ | W\ |
| B43-82 | operating_envelope.max_acceleration_rad_s2 | rad/s\ | N*m\ | W\ |
| B43-83 | operating_envelope.temperature_range_c.min | C | opcional | min≤max |
| B43-84 | operating_envelope.temperature_range_c.max | C | opcional | min≤max |
| B43-85 | operating_envelope.duty_cycle | texto | opcional | metadato |
| B43-86 | operating_envelope.interlocks | lista texto | opcional | referencias |
| B43-87 | interface.inputs | listas | opcional | estructura tipada |
| B43-88 | interface.outputs | listas | opcional | estructura tipada |
| B43-89 | interface.axis_refs | listas | opcional | estructura tipada |
| B43-90 | interface | objeto | opcional | metadato |
| B43-91 | simulation_binding.model_ref | referencia | obligatorio | objetos con id |
| B43-92 | simulation_binding.scenario_ref | referencia | obligatorio | objetos con id |
| B43-93 | simulation_binding.seed | entero ≥0 | condicional simulado | requerido data_mode=simulado |
| B43-94 | simulation_binding.data_mode | enum | obligatorio | fisico\ |
| B43-95 | simulation_binding.clock_domain | enum | obligatorio | simulated\ |
| B43-96 | simulation_binding.time_scale | cadena decimal | opcional | >0 |
| B43-97 | simulation_binding.family | texto | opcional en carga | catálogo B7/B9 al simular |
| B43-98 | simulation_binding.variant | texto | opcional en carga | catálogo B7/B9 al simular |
| B43-99 | constraints.interlocks | lista texto | opcional | referencias |
| B43-100 | constraints.coupling_damping_nms_rad | N*m*s/rad | opcional | ≥0 |
| B43-101 | evaluate.speed_rad_s | rad/s | obligatorio | ≥0 |
| B43-102 | simulate.steps | entero | opcional | 0..1,000,000 |
| B43-103 | simulate.dt_s | s | opcional | >0 |
| B43-104 | simulate.motor_torque_nm | N*m | opcional | finito |
| B43-105 | simulate-core.steps | entero | opcional | 1..1,000,000 |
| B43-106 | simulate-multiaxis.master_rpm | rpm | opcional | finito |
| B43-107 | simulate-multiaxis.duration_ms | ms | opcional | 1..60,000 |
| B43-108 | simulate-multiaxis.fault_axis | entero/texto | opcional | eje existente/falla admitida |
| B43-109 | simulate-multiaxis.fault | entero/texto | opcional | eje existente/falla admitida |
| B43-110 | simulate-multiaxis.disturbance_axis | entero/decimal | opcional | eje existente/par |
| B43-111 | simulate-multiaxis.disturbance_torque_nm | entero/decimal | opcional | eje existente/par |
| B43-112 | simulate-multiaxis.coupling | booleano/entero | opcional | seed≥0 |
| B43-113 | simulate-multiaxis.seed | booleano/entero | opcional | seed≥0 |

### 3.8 B44 — Sintonización (58 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B44-01 | study.tuning_id | id | obligatorio | =record_id |
| B44-02 | study.project_id | id | obligatorio | referencias B41 |
| B44-03 | study.installation_id | id | obligatorio | referencias B41 |
| B44-04 | study.asset_id | id | obligatorio | referencias B41 |
| B44-05 | study.axis_id | id | obligatorio | referencias B41 |
| B44-06 | study.mode | enum | obligatorio | offline\ |
| B44-07 | study.controller | enum | obligatorio | pi_speed\ |
| B44-08 | study.objective | texto | obligatorio | — |
| B44-09 | study.method_version | texto | obligatorio | controlcore.tuning.method/1 |
| B44-10 | study.status | enum | obligatorio | — |
| B44-11 | plant_model.model_ref | referencia | opcional | B7/B9/modelo |
| B44-12 | plant_model.structure | texto | obligatorio | first_order\ |
| B44-13 | plant_model.order | entero | obligatorio | ≥1 |
| B44-14 | plant_model.parameters.gain.value | 1 | obligatorio | >0 |
| B44-15 | plant_model.parameters.gain.unit | 1 | obligatorio | >0 |
| B44-16 | plant_model.parameters.tau_s.value | s | obligatorio | >0 |
| B44-17 | plant_model.parameters.tau_s.unit | s | obligatorio | >0 |
| B44-18 | plant_model.parameters.*.data_class | metadatos | opcional | — |
| B44-19 | plant_model.parameters.*.source_ref | metadatos | opcional | — |
| B44-20 | plant_model.parameters.*.validity | metadatos | opcional | — |
| B44-21 | plant_model.parameters.*.uncertainty | metadatos | opcional | — |
| B44-22 | plant_model.validity | objeto | opcional | dominio declarado |
| B44-23 | plant_model.source | texto | opcional | identificado\ |
| B44-24 | experiment.excitation | enum | obligatorio | step |
| B44-25 | experiment.amplitude.value | 1 | obligatorio | >0 |
| B44-26 | experiment.amplitude.unit | 1 | obligatorio | >0 |
| B44-27 | experiment.duration_s | s | obligatorio | >0; duration/dt≤1,000,000 |
| B44-28 | experiment.sample_period_s | s | obligatorio | >0 |
| B44-29 | experiment.seed | entero ≥0 | condicional | no booleano; obligatorio con ruido/simulación |
| B44-30 | experiment.safety_limits.max_speed_rad_s | rad/s | obligatorio | objeto valor/unidad o decimal |
| B44-31 | experiment.safety_limits.max_current_a | A | obligatorio | objeto valor/unidad o decimal |
| B44-32 | experiment.safety_limits.max_temperature_c | C | obligatorio | objeto valor/unidad o decimal |
| B44-33 | algorithm.name | enum | obligatorio | least_squares\ |
| B44-34 | algorithm.version | texto | obligatorio | no vacío |
| B44-35 | algorithm.objective | texto | obligatorio | no vacío |
| B44-36 | algorithm.constraints.kp_max | decimales | opcional con defaults | finitos; restricciones de sintonía |
| B44-37 | algorithm.constraints.ki_max | decimales | opcional con defaults | finitos; restricciones de sintonía |
| B44-38 | algorithm.constraints.actuator_max | decimales | opcional con defaults | finitos; restricciones de sintonía |
| B44-39 | algorithm.constraints.overshoot_max_pct | decimales | opcional con defaults | finitos; restricciones de sintonía |
| B44-40 | algorithm.constraints.settling_max_s | decimales | opcional con defaults | finitos; restricciones de sintonía |
| B44-41 | algorithm.constraints.tracking_time_s | decimales | opcional con defaults | finitos; restricciones de sintonía |
| B44-42 | algorithm.constraints.feedback_delay_samples | entero | opcional | 0..50 |
| B44-43 | algorithm.constraints.settling_hold_samples | entero | opcional | ≥1 |
| B44-44 | algorithm.convergence.tolerance | 1 | obligatorio | >0 |
| B44-45 | algorithm.convergence.max_iterations | entero | obligatorio | ≥1 |
| B44-46 | results.gains.kp | objeto valor/unidad | resultado | unidad 1, 1/s, s |
| B44-47 | results.gains.ki | objeto valor/unidad | resultado | unidad 1, 1/s, s |
| B44-48 | results.gains.kd | objeto valor/unidad | resultado | unidad 1, 1/s, s |
| B44-49 | results.margins.phase_margin_deg | deg/bool | resultado | margen requerido; stable=false rechazado |
| B44-50 | results.margins.stable | deg/bool | resultado | margen requerido; stable=false rechazado |
| B44-51 | results.convergence.converged | bool | resultado | debe ser true |
| B44-52 | application.requires_approval | objeto | resultado/control | aprobación B17 |
| B44-53 | application.configuration_ref | objeto | resultado/control | aprobación B17 |
| B44-54 | application.applied | objeto | resultado/control | aprobación B17 |
| B44-55 | application.verification | objeto | resultado/control | aprobación B17 |
| B44-56 | identification.samples[].input | decimal | entrada identificación | ≥10 muestras, finitas |
| B44-57 | identification.samples[].output | decimal | entrada identificación | ≥10 muestras, finitas |
| B44-58 | identification.sample_period_s | s | entrada identificación | >0 |

### 3.9 B45 — Secuencias (57 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B45-01 | sequence.sequence_id | texto/id | obligatorio | identificadores/enums |
| B45-02 | sequence.project_id | texto/id | obligatorio | identificadores/enums |
| B45-03 | sequence.installation_id | texto/id | obligatorio | identificadores/enums |
| B45-04 | sequence.language | texto/id | obligatorio | identificadores/enums |
| B45-05 | sequence.profile | texto/id | obligatorio | identificadores/enums |
| B45-06 | sequence.standard_ref | texto/id | obligatorio | identificadores/enums |
| B45-07 | sequence.status | texto/id | obligatorio | identificadores/enums |
| B45-08 | interface.inputs[].name | texto | obligatorio | nombre único; fuente y unidad |
| B45-09 | interface.inputs[].type | texto | obligatorio | nombre único; fuente y unidad |
| B45-10 | interface.inputs[].unit | texto | obligatorio | nombre único; fuente y unidad |
| B45-11 | interface.inputs[].source_ref | texto | obligatorio | nombre único; fuente y unidad |
| B45-12 | interface.outputs[].name | texto | obligatorio | command_ref B16 |
| B45-13 | interface.outputs[].type | texto | obligatorio | command_ref B16 |
| B45-14 | interface.outputs[].command_ref | texto | obligatorio | command_ref B16 |
| B45-15 | interface.internal_vars[].name | texto | opcional | nombre único |
| B45-16 | interface.internal_vars[].type | texto | opcional | nombre único |
| B45-17 | interface.io_mapping | lista | opcional | tipo lista |
| B45-18 | interface.axis_refs | lista | opcional | texto o {axis_id,source_ref} |
| B45-19 | steps[].step_id | id | obligatorio | único |
| B45-20 | steps[].name | texto | opcional | — |
| B45-21 | steps[].initial | bool | obligatorio exactamente uno | — |
| B45-22 | steps[].position | objeto | opcional | tipo objeto |
| B45-23 | steps[].actions[].qualifier | enum | condicional | S\ |
| B45-24 | steps[].actions[].action_ref | texto | condicional | salida declarada |
| B45-25 | steps[].actions[].duration_ms | entero ≥0\ | null | opcional |
| B45-26 | transitions[].transition_id | id | obligatorio | único |
| B45-27 | transitions[].source_step_ids | listas id | obligatorio | etapas existentes |
| B45-28 | transitions[].target_step_ids | listas id | obligatorio | etapas existentes |
| B45-29 | transitions[].condition.expression_ref | texto/objeto | obligatorio | expresión válida |
| B45-30 | transitions[].condition.expression | texto/objeto | obligatorio | expresión válida |
| B45-31 | expressions.op | enum | obligatorio | and\ |
| B45-32 | expressions.var | operandos | condicional | variables declaradas; const finita |
| B45-33 | expressions.const | operandos | condicional | variables declaradas; const finita |
| B45-34 | expressions.arg | operandos | condicional | variables declaradas; const finita |
| B45-35 | expressions.left | operandos | condicional | variables declaradas; const finita |
| B45-36 | expressions.right | operandos | condicional | variables declaradas; const finita |
| B45-37 | expressions.args | operandos | condicional | variables declaradas; const finita |
| B45-38 | branches[].branch_id | id/enum/lista/enum | opcional | ≥2 ramas; all\ |
| B45-39 | branches[].type | id/enum/lista/enum | opcional | ≥2 ramas; all\ |
| B45-40 | branches[].branch_ids | id/enum/lista/enum | opcional | ≥2 ramas; all\ |
| B45-41 | branches[].synchronization | id/enum/lista/enum | opcional | ≥2 ramas; all\ |
| B45-42 | timing.scan_period_ms | entero ms | obligatorio | >0 |
| B45-43 | timing.time_base_ms | entero ms | obligatorio | >0 |
| B45-44 | timing.watchdog_ms | entero ms | obligatorio | ≥scan_period |
| B45-45 | semantics.firing_policy | enum | obligatorio | deterministic_single_scan |
| B45-46 | semantics.max_transitions_per_scan | entero | obligatorio | ≥1; L2≤64 al cargar |
| B45-47 | compiled.artifact_version | artefacto | resultado | SHA-256 y versión |
| B45-48 | compiled.compiler_version | artefacto | resultado | SHA-256 y versión |
| B45-49 | compiled.source_hash | artefacto | resultado | SHA-256 y versión |
| B45-50 | compiled.steps | artefacto | resultado | SHA-256 y versión |
| B45-51 | compiled.transitions | artefacto | resultado | SHA-256 y versión |
| B45-52 | compiled.variables | artefacto | resultado | SHA-256 y versión |
| B45-53 | compile request | id | operación | compila documento aprobado |
| B45-54 | runtime.scan.inputs[].value | bool/valor | runtime | valores por variable; error→seguro |
| B45-55 | runtime.scan.inputs[].valid | bool/valor | runtime | valores por variable; error→seguro |
| B45-56 | runtime.scan.now_ms | entero | runtime | ≥0 |
| B45-57 | runtime L2 plan limits | capacidad fija | runtime | 1024 etapas, 4096 transiciones/acciones, 256 variables/salidas, 8192 nodos, 64 trans/scan |

### 3.10 B46 — Puesta en marcha (49 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B46-01 | protocol.protocol_id | id | obligatorio | =record_id |
| B46-02 | protocol.project_id | texto | obligatorio | no vacío |
| B46-03 | protocol.installation_id | texto | obligatorio | no vacío |
| B46-04 | protocol.objective | texto | obligatorio | no vacío |
| B46-05 | protocol.scope.asset_ids | listas texto | obligatorio | tipo lista |
| B46-06 | protocol.scope.axis_ids | listas texto | obligatorio | tipo lista |
| B46-07 | protocol.mode | enum | obligatorio | virtual |
| B46-08 | protocol.safety | enum | obligatorio | sin_energizacion |
| B46-09 | protocol.roles | listas enum | obligatorio | tecnico\ |
| B46-10 | protocol.status | enum | obligatorio | — |
| B46-11 | preconditions[].kind | texto/id | obligatorio | condición verificable |
| B46-12 | preconditions[].record_id | texto/id | obligatorio | condición verificable |
| B46-13 | preconditions[].reference | texto/id | obligatorio | condición verificable |
| B46-14 | cases[].case_id | id | obligatorio | único en protocolo |
| B46-15 | cases[].scenario_ref | referencia | obligatorio | id/versión B12/B21 |
| B46-16 | cases[].setup | objeto | obligatorio | estado inicial declarado |
| B46-17 | cases[].steps | lista objetos | obligatorio | acciones observables |
| B46-18 | cases[].expected.metric | texto/decimal/texto/decimal | obligatorio | unidad y tolerancia; valor decimal |
| B46-19 | cases[].expected.value | texto/decimal/texto/decimal | obligatorio | unidad y tolerancia; valor decimal |
| B46-20 | cases[].expected.unit | texto/decimal/texto/decimal | obligatorio | unidad y tolerancia; valor decimal |
| B46-21 | cases[].expected.tolerance | texto/decimal/texto/decimal | obligatorio | unidad y tolerancia; valor decimal |
| B46-22 | cases[].abort_conditions[].quantity | texto/enum/decimal | condicional | operador y umbral |
| B46-23 | cases[].abort_conditions[].op | texto/enum/decimal | condicional | operador y umbral |
| B46-24 | cases[].abort_conditions[].value | texto/enum/decimal | condicional | operador y umbral |
| B46-25 | cases[].evidence_required | lista texto | obligatorio | evidencia mínima |
| B46-26 | cases[].simulation.model | enum | obligatorio | first_order\ |
| B46-27 | simulation.gain | decimal | first_order | gain/tau>0; salida finita |
| B46-28 | simulation.tau_s | decimal | first_order | gain/tau>0; salida finita |
| B46-29 | simulation.initial_output | decimal | first_order | gain/tau>0; salida finita |
| B46-30 | simulation.sample_period_ms | entero ms | obligatorio | >0; muestras≤1,000,000 |
| B46-31 | simulation.duration_ms | entero ms | obligatorio | >0; muestras≤1,000,000 |
| B46-32 | simulation.inputs[].at_ms | entero/decimal | opcional | tiempo/valor finito |
| B46-33 | simulation.inputs[].value | entero/decimal | opcional | tiempo/valor finito |
| B46-34 | simulation.faults[].at_ms | entero/enum/bool | opcional | active booleano; falla admitida |
| B46-35 | simulation.faults[].fault | entero/enum/bool | opcional | active booleano; falla admitida |
| B46-36 | simulation.faults[].active | entero/enum/bool | opcional | active booleano; falla admitida |
| B46-37 | simulation.noise_sigma | decimal | opcional | ≥0 |
| B46-38 | simulation.family | texto | core_family | catálogo B7/B9 de 16 variantes |
| B46-39 | simulation.variant | texto | core_family | catálogo B7/B9 de 16 variantes |
| B46-40 | simulation.commands[].at_ms | entero/enum/decimal | core_family | enable\ |
| B46-41 | simulation.commands[].type | entero/enum/decimal | core_family | enable\ |
| B46-42 | simulation.commands[].reference_rpm | entero/enum/decimal | core_family | enable\ |
| B46-43 | simulation.seed | entero ≥0 | opcional | reproducibilidad |
| B46-44 | execution.seed | entero/id | operación | semilla de ejecución |
| B46-45 | execution.run_id | entero/id | operación | semilla de ejecución |
| B46-46 | verdict | resultado | resultado | informe B40 y evidencia |
| B46-47 | evidence | resultado | resultado | informe B40 y evidencia |
| B46-48 | traceability | resultado | resultado | informe B40 y evidencia |
| B46-49 | report request | id | operación | genera informe B40 |

### 3.11 B39 — Espacio y catálogo (122 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B39-01 | contract | texto/entero | obligatorio | controlcore.spatial/1 |
| B39-02 | schema_version | texto/entero | obligatorio | controlcore.spatial/1 |
| B39-03 | spatial_id | texto/entero | obligatorio | controlcore.spatial/1 |
| B39-04 | revision | texto/entero | obligatorio | controlcore.spatial/1 |
| B39-05 | title | texto/entero | obligatorio | controlcore.spatial/1 |
| B39-06 | units.length | enum | obligatorio | mm\ |
| B39-07 | units.angle | enum | obligatorio | mm\ |
| B39-08 | coordinate_system.x | enum | obligatorio | right\ |
| B39-09 | coordinate_system.y | enum | obligatorio | right\ |
| B39-10 | coordinate_system.rotation | enum | obligatorio | right\ |
| B39-11 | metadata | objeto | opcional | metadatos |
| B39-12 | integrity.algorithm | SHA-256/hash | obligatorio | hash verificado |
| B39-13 | integrity.digest | SHA-256/hash | obligatorio | hash verificado |
| B39-14 | frames[].frame_id | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-15 | frames[].kind | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-16 | frames[].parent_id | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-17 | frames[].name | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-18 | frames[].origin_mm | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-19 | frames[].rotation_deg | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-20 | frames[].extent_mm | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-21 | frames[].elevation_mm | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-22 | placements[].placement_id | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-23 | placements[].frame_id | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-24 | placements[].equipment_ref | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-25 | placements[].symbol_id | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-26 | placements[].catalog_ref | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-27 | placements[].family | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-28 | placements[].variant | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-29 | placements[].equipment_kind | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-30 | placements[].anchor_mm | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-31 | placements[].rotation_deg | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-32 | placements[].footprint_mm | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-33 | placements[].layer_id | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-34 | placements[].z_index | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-35 | placements[].alias_of | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-36 | placements[].provenance | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-37 | placements[].metadata | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-38 | layers[].layer_id | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-39 | layers[].id | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-40 | layers[].name | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-41 | layers[].kind | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-42 | layers[].order | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-43 | layers[].visible | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-44 | layers[].locked | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-45 | layers[].opacity | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-46 | routes[].route_id | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-47 | routes[].domain | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-48 | routes[].connection_type | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-49 | routes[].layer_id | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-50 | routes[].from | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-51 | routes[].to | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-52 | routes[].waypoints_mm | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-53 | routes[].functional_connection_ref | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-54 | routes[].bus_ref | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-55 | routes[].provenance | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-56 | annotations[].annotation_id | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-57 | annotations[].layer_id | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-58 | annotations[].frame_id | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-59 | annotations[].anchor_mm | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-60 | annotations[].kind | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-61 | annotations[].text | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-62 | annotations[].rotation_deg | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-63 | annotations[].style_ref | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-64 | groups[].group_id | id/texto/lista id/id | obligatorio | colocaciones existentes |
| B39-65 | groups[].name | id/texto/lista id/id | obligatorio | colocaciones existentes |
| B39-66 | groups[].placement_ids | id/texto/lista id/id | obligatorio | colocaciones existentes |
| B39-67 | groups[].layer_id | id/texto/lista id/id | obligatorio | colocaciones existentes |
| B39-68 | bindings.equipment[].spatial_id | id/ref/enum | opcional | colocación y rol válidos |
| B39-69 | bindings.equipment[].functional_id | id/ref/enum | opcional | colocación y rol válidos |
| B39-70 | bindings.equipment[].role | id/ref/enum | opcional | colocación y rol válidos |
| B39-71 | bindings.equipment[].catalog_ref | id/ref/enum | opcional | colocación y rol válidos |
| B39-72 | bindings.telemetry[].binding_id | id/texto/enum/entero | opcional | unidad/magnitud admitidas; frescura>0 |
| B39-73 | bindings.telemetry[].spatial_id | id/texto/enum/entero | opcional | unidad/magnitud admitidas; frescura>0 |
| B39-74 | bindings.telemetry[].quantity | id/texto/enum/entero | opcional | unidad/magnitud admitidas; frescura>0 |
| B39-75 | bindings.telemetry[].unit | id/texto/enum/entero | opcional | unidad/magnitud admitidas; frescura>0 |
| B39-76 | bindings.telemetry[].source | id/texto/enum/entero | opcional | unidad/magnitud admitidas; frescura>0 |
| B39-77 | bindings.telemetry[].aggregation | id/texto/enum/entero | opcional | unidad/magnitud admitidas; frescura>0 |
| B39-78 | bindings.telemetry[].stale_after_ms | id/texto/enum/entero | opcional | unidad/magnitud admitidas; frescura>0 |
| B39-79 | bindings.alarms[].binding_id | id/texto | opcional | colocación existente |
| B39-80 | bindings.alarms[].spatial_id | id/texto | opcional | colocación existente |
| B39-81 | bindings.alarms[].source | id/texto | opcional | colocación existente |
| B39-82 | bindings.controls[].spatial_id | id/texto/lista | opcional | colocación existente |
| B39-83 | bindings.controls[].surface | id/texto/lista | opcional | colocación existente |
| B39-84 | bindings.controls[].commands | id/texto/lista | opcional | colocación existente |
| B39-85 | bindings.visual[].binding_id | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-86 | bindings.visual[].spatial_id | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-87 | bindings.visual[].property | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-88 | bindings.visual[].part_id | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-89 | bindings.visual[].quantity | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-90 | bindings.visual[].unit | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-91 | bindings.visual[].integration | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-92 | bindings.visual[].sign | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-93 | bindings.visual[].scale | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-94 | bindings.visual[].offset | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-95 | bindings.visual[].clamp | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-96 | bindings.visual[].stale_after_ms | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-97 | relations[].relation_id | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-98 | relations[].kind | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-99 | relations[].from | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-100 | relations[].to | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-101 | relations[].ratio | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-102 | relations[].unit | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-103 | relations[].sign | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-104 | relations[].source | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-105 | relations[].model_ref | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-106 | relations[].metadata | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\ |
| B39-107 | catalog.contract | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-108 | catalog.id | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-109 | catalog.version | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-110 | catalog.box | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-111 | catalog.fallback_id | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-112 | catalog.symbols | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-113 | catalog.entries | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-114 | catalog.bindings | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-115 | symbols.*.ports[] | puerto | opcional | port_id/domain/connection_types/position_mm/direction/max_connections |
| B39-116 | symbols.*.primitives | geometría | opcional | primitivas finitas; cotas |
| B39-117 | symbols.*.bbox_mm | geometría | opcional | primitivas finitas; cotas |
| B39-118 | symbols.*.rotation_policy | geometría | opcional | primitivas finitas; cotas |
| B39-119 | symbols.*.dimensions_mm | geometría | opcional | primitivas finitas; cotas |
| B39-120 | symbols.*.moving_parts | geometría | opcional | primitivas finitas; cotas |
| B39-121 | spatial import bundle | ZIP/JSON | operación | manifiesto, checksums, límites de tamaño |
| B39-122 | spatial export bundle | ZIP/JSON | operación | manifiesto, checksums, límites de tamaño |

### 3.12 B40 — Históricos e informes (86 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B40-01 | history.sample.sample_id | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-02 | history.sample.installation_id | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-03 | history.sample.asset_id | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-04 | history.sample.axis_id | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-05 | history.sample.magnitude | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-06 | history.sample.unit | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-07 | history.sample.time_ns | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-08 | history.sample.wall_time | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-09 | history.sample.sequence | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-10 | history.sample.value | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-11 | history.sample.sample_status | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-12 | history.sample.quality | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-13 | history.sample.data_mode | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-14 | history.sample.source_kind | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-15 | history.sample.source_ref | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-16 | history.period.start | RFC3339/IANA/enum/texto | obligatorio | rango ordenado; granularidad; timezone válida |
| B40-17 | history.period.end | RFC3339/IANA/enum/texto | obligatorio | rango ordenado; granularidad; timezone válida |
| B40-18 | history.period.timezone | RFC3339/IANA/enum/texto | obligatorio | rango ordenado; granularidad; timezone válida |
| B40-19 | history.period.granularity | RFC3339/IANA/enum/texto | obligatorio | rango ordenado; granularidad; timezone válida |
| B40-20 | history.period.shift_id | RFC3339/IANA/enum/texto | obligatorio | rango ordenado; granularidad; timezone válida |
| B40-21 | history.query.installation_id | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-22 | history.query.asset_id | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-23 | history.query.axis_id | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-24 | history.query.magnitude | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-25 | history.query.session_id | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-26 | history.query.start | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-27 | history.query.end | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-28 | history.query.start_ns | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-29 | history.query.end_ns | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-30 | history.query.status | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-31 | history.query.limit | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-32 | history.query.cursor | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-33 | history.archive.before_ns | entero/texto | obligatorio | antes de tiempo; motivo |
| B40-34 | history.archive.reason | entero/texto | obligatorio | antes de tiempo; motivo |
| B40-35 | report.schema_version | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-36 | report.report_id | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-37 | report.template_ref | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-38 | report.families | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-39 | report.scope | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-40 | report.period | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-41 | report.options | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-42 | report.validation_level | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-43 | report.sections | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-44 | report.metrics | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-45 | report.tables | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-46 | report.series | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-47 | report.findings | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-48 | report.sources | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-49 | report.hashes | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-50 | report.scope.installation_id | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-51 | report.scope.installation_ids | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-52 | report.scope.authorization_ref | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-53 | report.scope.asset_ids | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-54 | report.scope.axis_ids | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-55 | report.scope.boundary_ids | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-56 | report.scope.circuit_ids | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-57 | report.scope.spatial_id | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-58 | report.scope.scenario_ref | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-59 | report.options.include_simulated | opciones | opcional | correction_state vigente\ |
| B40-60 | report.options.correction_state | opciones | opcional | correction_state vigente\ |
| B40-61 | report.options.detail | opciones | opcional | correction_state vigente\ |
| B40-62 | report.options.reference_scenario_ref | opciones | opcional | correction_state vigente\ |
| B40-63 | report.options.evaluation_scenario_ref | opciones | opcional | correction_state vigente\ |
| B40-64 | report.template.template_id | texto | opcional | plantilla conocida |
| B40-65 | report.template.version | texto | opcional | plantilla conocida |
| B40-66 | report.preview.families | request | obligatorio | modelo ReportPreviewRequest |
| B40-67 | report.preview.scope | request | obligatorio | modelo ReportPreviewRequest |
| B40-68 | report.preview.period | request | obligatorio | modelo ReportPreviewRequest |
| B40-69 | report.preview.options | request | obligatorio | modelo ReportPreviewRequest |
| B40-70 | report.preview.template | request | obligatorio | modelo ReportPreviewRequest |
| B40-71 | report.export.format | enum | obligatorio | csv\ |
| B40-72 | report.archive.document | objeto/texto | obligatorio | documento report/1 válido |
| B40-73 | report.archive.reason | objeto/texto | obligatorio | documento report/1 válido |
| B40-74 | report.metrics[].metric_id | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-75 | report.metrics[].label | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-76 | report.metrics[].magnitude | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-77 | report.metrics[].aggregation | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-78 | report.metrics[].coverage | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-79 | report.metrics[].quality | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-80 | report.metrics[].data_mode | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-81 | report.metrics[].sources | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-82 | report.metrics[].value | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-83 | report.metrics[].unit | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-84 | postgres.history_sample.value_numeric | NUMERIC/CHECK | migración | v4; value no nulo ⇒ numeric no nulo |
| B40-85 | postgres.history_sample.constraints | NUMERIC/CHECK | migración | v4; value no nulo ⇒ numeric no nulo |
| B40-86 | postgres.spatial_audit append-only | triggers/constraints | migración | v6/v7; hash chain/append-only |

### 3.13 B47 — Portafolio (15 campos)

| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B47-01 | portfolio.code | CC-P01..CC-P08 | obligatorio | 8 códigos permanentes |
| B47-02 | portfolio.install.projects[].code | lista objetos | obligatorio | 8 documentos B39/B41/B43-B46 validados |
| B47-03 | portfolio.install.projects[].document | lista objetos | obligatorio | 8 documentos B39/B41/B43-B46 validados |
| B47-04 | portfolio.install.projects[].catalog | lista objetos | obligatorio | 8 documentos B39/B41/B43-B46 validados |
| B47-05 | portfolio.simulate.seed | entero ≥0\ | null | opcional |
| B47-06 | portfolio.clone.code | texto | obligatorio | código/instalación |
| B47-07 | portfolio.clone.name | texto | obligatorio | código/instalación |
| B47-08 | portfolio.restore | operación | obligatorio | restaura instalación desde definiciones |
| B47-09 | portfolio.project.document | proyecto B41 | obligatorio | referencias y hashes |
| B47-10 | portfolio.project.parameters | B42/B43 | obligatorio | definiciones declaradas |
| B47-11 | portfolio.project.sequence | B45 | obligatorio | 3 etapas/3 transiciones |
| B47-12 | portfolio.project.commissioning | B46 | obligatorio | protocolos nominal/falla |
| B47-13 | portfolio.project.spatial | B39 | obligatorio | documento y catálogo |
| B47-14 | portfolio.project.signals | B43/B47 | obligatorio | mapeo cinemático declarado |
| B47-15 | portfolio.project.outputs | B43/B47 | obligatorio | mapeo cinemático declarado |

### 3.14 B17 — Configuración C++ (35 parámetros)

| ID | Parámetro | Clave | Unidad | Criticidad | Mín. | Máx. | Defecto |
|---|---|---|---|---|---|---|---|
| CFG-01 | OcPreventiveA | oc_preventive_a | A | Safety | 0.5 | 20.0 | 5.5 |
| CFG-02 | OcTimedA | oc_timed_a | A | Safety | 0.6 | 30.0 | 7.5 |
| CFG-03 | OcInstantaneousA | oc_instantaneous_a | A | Safety | 0.7 | 100.0 | 10.0 |
| CFG-04 | OvervoltageV | overvoltage_v | V | Safety | 1.0 | 60.0 | 27.6 |
| CFG-05 | UndervoltageV | undervoltage_v | V | Safety | 0.0 | 59.0 | 20.4 |
| CFG-06 | MotorWarningC | motor_warning_c | C | Safety | -40.0 | 200.0 | 100.0 |
| CFG-07 | MotorStopC | motor_stop_c | C | Safety | -40.0 | 250.0 | 115.0 |
| CFG-08 | PowerWarningC | power_warning_c | C | Safety | -40.0 | 150.0 | 80.0 |
| CFG-09 | PowerStopC | power_stop_c | C | Safety | -40.0 | 200.0 | 95.0 |
| CFG-10 | MaxReferenceRpm | max_reference_rpm | rpm | Process | 1.0 | 3000.0 | 3000.0 |
| CFG-11 | DefaultRampRpmS | default_ramp_rpm_s | rpm/s | Process | 100.0 | 6000.0 | 1000.0 |
| CFG-12 | SpeedKp | speed_kp | duty/(rad/s) | Tuning | 1e-5 | 1.0 | 0.0150 |
| CFG-13 | SpeedKi | speed_ki | duty/rad | Tuning | 1e-5 | 10.0 | 0.0785 |
| CFG-14 | AntiwindupS | antiwindup_s | s | Tuning | 1e-5 | 1.0 | 0.0033 |
| CFG-15 | FilterCutoffHz | filter_cutoff_hz | Hz | Tuning | 1.0 | 400.0 | 20.0 |
| CFG-16 | FamilyMotor | family_motor | code | Process | 0.0 | 6.0 | 0.0 |
| CFG-17 | FamilyVariant | family_variant | code | Process | 0.0 | 15.0 | 0.0 |
| CFG-18 | FamilyMode | family_mode | code | Process | 0.0 | 3.0 | 1.0 |
| CFG-19 | FamilyMaxCurrentA | family_max_current_a | A | Safety | 0.1 | 50.0 | 10.0 |
| CFG-20 | FamilyMaxSpeedRpm | family_max_speed_rpm | rpm | Process | 1.0 | 6000.0 | 600.0 |
| CFG-21 | FamilySpeedKp | family_speed_kp | 1/(rad/s) | Tuning | 1e-5 | 10.0 | 0.02 |
| CFG-22 | FamilySpeedKi | family_speed_ki | 1/rad | Tuning | 1e-5 | 100.0 | 0.2 |
| CFG-23 | FamilyPositionGain | family_position_gain | rad/s/rad | Tuning | 0.01 | 100.0 | 5.0 |
| CFG-24 | FamilyPositionMaxSpeed | family_position_max_speed | rad/s | Process | 0.01 | 500.0 | 10.0 |
| CFG-25 | FamilyPositionAccel | family_position_accel | rad/s^2 | Process | 0.01 | 2000.0 | 50.0 |
| CFG-26 | FamilyCurrentKp | family_current_kp | V/A | Tuning | 1e-3 | 100.0 | 0.4 |
| CFG-27 | FamilyCurrentKi | family_current_ki | V/(A s) | Tuning | 1e-3 | 10000.0 | 200.0 |
| CFG-28 | FamilyFieldCurrentA | family_field_current_a | A | Process | 0.0 | 20.0 | 1.0 |
| CFG-29 | FamilyVfBoost | family_vf_boost | 1 | Tuning | 0.0 | 0.5 | 0.08 |
| CFG-30 | FamilyVfNominalHz | family_vf_nominal_hz | Hz | Process | 1.0 | 400.0 | 50.0 |
| CFG-31 | FamilySlipGain | family_slip_gain | rad/s/A | Tuning | 0.0 | 100.0 | 2.0 |
| CFG-32 | FamilyStepperAmplitude | family_stepper_amplitude | 1 | Tuning | 0.0 | 1.0 | 0.8 |
| CFG-33 | FamilySrmTurnOnDeg | family_srm_turn_on_deg | deg | Process | 0.0 | 360.0 | 180.0 |
| CFG-34 | FamilySrmTurnOffDeg | family_srm_turn_off_deg | deg | Process | 0.0 | 360.0 | 351.0 |
| CFG-35 | FamilySrmHysteresisA | family_srm_hysteresis_a | A | Process | 0.001 | 5.0 | 0.03 |

### 3.15 Familias y variantes B7/B9

| ID | Familia | Variante | Etiqueta |
|---|---|---|---|
| FAM-01 | dc | pmdc | DC permanent magnet |
| FAM-02 | dc | separately_excited | DC separately excited |
| FAM-03 | dc | shunt | DC shunt |
| FAM-04 | dc | series | DC series |
| FAM-05 | bldc | trapezoidal | BLDC trapezoidal |
| FAM-06 | pmsm | spm | PMSM surface mounted |
| FAM-07 | pmsm | ipm | PMSM interior |
| FAM-08 | induction | squirrel_cage | Induction squirrel cage |
| FAM-09 | induction | wound_rotor | Induction wound rotor |
| FAM-10 | synchronous | salient | Synchronous salient |
| FAM-11 | synchronous | cylindrical | Synchronous cylindrical |
| FAM-12 | stepper | hybrid | Stepper hybrid |
| FAM-13 | stepper | permanent_magnet | Stepper permanent magnet |
| FAM-14 | stepper | variable_reluctance | Stepper variable reluctance |
| FAM-15 | srm | analytic_map | SRM analytic flux map |
| FAM-16 | srm | tabulated_map | SRM tabulated flux map |

### 3.16 Interfaces nativas C++/pybind

| ID | Interfaz | Entrada/restricción | Evidencia |
|---|---|---|---|
| NAT-01 | MotorController::set_position_reference_rad / set_speed_reference | referencia finita/dominio | guardia isfinite; pruebas C++ |
| NAT-02 | PositionProfile::update(dt, scenario) | dt finito >0 | guardia isfinite; test_input_robustness |
| NAT-03 | FamilyBench::set_speed_reference(rpm) | rpm finito | guardia antes de cambio de modo |
| NAT-04 | FamilyBench::select(family,variant) | catálogo 7/16 | catálogo validado |
| NAT-05 | Runtime::families / family command/advance/fault | referencias y fallas | API + tests |
| NAT-06 | SFC native load/scan/abort | capacidad fija y estado seguro | test_sfc_runtime; L2/L3 |
| NAT-07 | MultiAxisRuntime coupling/relations | ejes/relaciones finitos | test_integration_link; multieje |
| NAT-08 | pybind source_digest/build identity | SHA-256 de fuentes | test_build_identity |

### 3.17 PostgreSQL — tablas, columnas y restricciones

| ID | Tabla | Columna / punto | Tipo | Validación |
|---|---|---|---|---|
| DB-0001 | api_session | token_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0002 | api_session | username | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0003 | api_session | role | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0004 | api_session | expires_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0005 | api_session | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0006 | api_user | username | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0007 | api_user | role | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0008 | api_user | salt | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0009 | api_user | password_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0010 | api_user | active | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0011 | api_user | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0012 | engineering_audit | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0013 | engineering_audit | record_type | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0014 | engineering_audit | record_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0015 | engineering_audit | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0016 | engineering_audit | actor | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0017 | engineering_audit | operation | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0018 | engineering_audit | result | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0019 | engineering_audit | digest | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0020 | engineering_audit | previous_entry_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0021 | engineering_audit | entry_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0022 | engineering_audit | occurred_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0023 | engineering_audit | detail | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0024 | engineering_document | project_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0025 | engineering_document | document_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0026 | engineering_document | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0027 | engineering_document | sha256 | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0028 | engineering_document | bytes | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0029 | engineering_document | media_type | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0030 | engineering_document | name | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0031 | engineering_document | content | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0032 | engineering_head | record_type | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0033 | engineering_head | record_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0034 | engineering_head | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0035 | engineering_head | digest | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0036 | engineering_head | status | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0037 | engineering_head | updated_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0038 | engineering_permission | project_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0039 | engineering_permission | subject | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0040 | engineering_permission | capabilities | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0041 | engineering_permission | granted_by | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0042 | engineering_permission | granted_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0043 | engineering_project | project_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0044 | engineering_project | code | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0045 | engineering_project | name | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0046 | engineering_project | timezone | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0047 | engineering_project | status | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0048 | engineering_project | created_by | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0049 | engineering_project | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0050 | engineering_project | updated_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0051 | engineering_revision | record_type | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0052 | engineering_revision | record_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0053 | engineering_revision | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0054 | engineering_revision | previous_revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0055 | engineering_revision | status | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0056 | engineering_revision | digest | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0057 | engineering_revision | content_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0058 | engineering_revision | payload | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0059 | engineering_revision | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0060 | engineering_revision | actor | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0061 | engineering_revision | operation | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0062 | history_archive | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0063 | history_archive | archive_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0064 | history_archive | installation_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0065 | history_archive | category | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0066 | history_archive | cutoff_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0067 | history_archive | path | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0068 | history_archive | sha256 | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0069 | history_archive | bytes | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0070 | history_archive | rows | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0071 | history_archive | actor | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0072 | history_archive | reason | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0073 | history_archive | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0074 | history_archive | table_name | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0075 | history_event_projection | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0076 | history_event_projection | source_event_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0077 | history_event_projection | session_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0078 | history_event_projection | installation_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0079 | history_event_projection | asset_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0080 | history_event_projection | axis_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0081 | history_event_projection | event_type | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0082 | history_event_projection | severity | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0083 | history_event_projection | state | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0084 | history_event_projection | code | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0085 | history_event_projection | cause | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0086 | history_event_projection | context | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0087 | history_event_projection | correlation | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0088 | history_event_projection | time_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0089 | history_event_projection | wall_time | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0090 | history_event_projection | source_kind | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0091 | history_event_projection | source_ref | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0092 | history_event_projection | recorded_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0093 | history_gap | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0094 | history_gap | gap_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0095 | history_gap | session_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0096 | history_gap | installation_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0097 | history_gap | asset_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0098 | history_gap | start_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0099 | history_gap | end_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0100 | history_gap | cause | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0101 | history_gap | quality | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0102 | history_gap | dropped | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0103 | history_gap | recorded_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0104 | history_retention_policy | category | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0105 | history_retention_policy | enabled | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0106 | history_retention_policy | days | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0107 | history_retention_policy | updated_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0108 | history_sample | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0109 | history_sample | sample_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0110 | history_sample | session_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0111 | history_sample | installation_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0112 | history_sample | asset_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0113 | history_sample | axis_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0114 | history_sample | magnitude | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0115 | history_sample | unit | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0116 | history_sample | time_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0117 | history_sample | wall_time | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0118 | history_sample | sequence | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0119 | history_sample | value | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0120 | history_sample | value_numeric | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0121 | history_sample | sample_status | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0122 | history_sample | quality | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0123 | history_sample | data_mode | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0124 | history_sample | source_kind | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0125 | history_sample | source_ref | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0126 | history_sample | recorded_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0127 | history_session | session_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0128 | history_session | installation_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0129 | history_session | clock_domain | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0130 | history_session | time_scale | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0131 | history_session | seed | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0132 | history_session | origin | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0133 | history_session | family | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0134 | history_session | variant | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0135 | history_session | configuration_version | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0136 | history_session | configuration_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0137 | history_session | scenario_ref | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0138 | history_session | started_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0139 | history_session | started_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0140 | history_session | ended_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0141 | history_session | ended_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0142 | history_session | recorded_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0143 | history_state_interval | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0144 | history_state_interval | interval_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0145 | history_state_interval | session_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0146 | history_state_interval | installation_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0147 | history_state_interval | asset_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0148 | history_state_interval | axis_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0149 | history_state_interval | state | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0150 | history_state_interval | state_code | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0151 | history_state_interval | start_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0152 | history_state_interval | end_ns | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0153 | history_state_interval | start_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0154 | history_state_interval | end_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0155 | history_state_interval | quality | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0156 | history_state_interval | data_mode | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0157 | history_state_interval | source_kind | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0158 | history_state_interval | source_ref | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0159 | history_state_interval | recorded_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0160 | report_document | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0161 | report_document | report_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0162 | report_document | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0163 | report_document | content_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0164 | report_document | installation_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0165 | report_document | period_start | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0166 | report_document | period_end | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0167 | report_document | template_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0168 | report_document | actor | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0169 | report_document | reason | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0170 | report_document | payload | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0171 | report_document | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0172 | report_export | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0173 | report_export | export_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0174 | report_export | report_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0175 | report_export | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0176 | report_export | format | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0177 | report_export | sha256 | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0178 | report_export | bytes | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0179 | report_export | actor | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0180 | report_export | manifest | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0181 | report_export | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0182 | schema_migration | version | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0183 | schema_migration | applied_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0184 | spatial_audit | id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0185 | spatial_audit | spatial_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0186 | spatial_audit | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0187 | spatial_audit | actor | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0188 | spatial_audit | operation | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0189 | spatial_audit | result | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0190 | spatial_audit | digest | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0191 | spatial_audit | occurred_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0192 | spatial_audit | detail | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0193 | spatial_audit | previous_entry_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0194 | spatial_audit | entry_hash | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0195 | spatial_audit | chain_version | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0196 | spatial_document | spatial_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0197 | spatial_document | title | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0198 | spatial_document | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0199 | spatial_document | updated_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0200 | spatial_head | spatial_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0201 | spatial_head | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0202 | spatial_head | digest | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0203 | spatial_head | updated_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0204 | spatial_revision | spatial_id | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0205 | spatial_revision | revision | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0206 | spatial_revision | digest | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0207 | spatial_revision | payload | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0208 | spatial_revision | catalog | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0209 | spatial_revision | created_at | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0210 | spatial_revision | actor | columna/tabla | validador Python + SQL/constraints/migraciones |
| DB-0211 | spatial_revision | operation | columna/tabla | validador Python + SQL/constraints/migraciones |

## 4. Nota de trazabilidad y evidencia

La matriz CC-ROB-03 (`CC-ROB-02-matriz-validacion.md` actualizada) incluye un **anexo de trazabilidad individual** con una fila por cada ID de este inventario, su restricción/dominio, el mecanismo de validación, la evidencia concreta y el tipo de cobertura (D=documental, I=inspección de código, E=experimental). Cuando una evidencia es compartida, el anexo identifica el mecanismo común que protege todas las entradas asociadas (p. ej. Pydantic para todos los campos de modelo, `validate_*` para todos los campos de contrato, `verify_extension`/digest para build nativo).
