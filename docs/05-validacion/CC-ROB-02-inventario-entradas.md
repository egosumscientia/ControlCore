# CC-ROB-02 — Inventario de entradas y campos

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Programa:** CC-ROB-02 — Validación exhaustiva de robustez campo a campo  
**Referencia:** `ead877e` + correctivos CC-ROB-02 locales  
**Fecha:** 2026-12-28  
**Autoridad de aceptación:** makeAutomatic — el agente no declara aceptación definitiva

## 1. Universo declarado y método

Este inventario delimita el universo de validación de CC-ROB-02: puntos de entrada, campos modificables, parámetros, operaciones y restricciones de las ocho vistas React/TypeScript, API FastAPI (rutas y modelos), servicios y contratos B39–B47, núcleo C++20/pybind/configuración B17, siete familias/16 variantes y esquema PostgreSQL. Cada fila tiene un identificador único; los conteos por capa no se suman dos veces: una ruta es una operación y un campo es una declaración distinta. La cifra **100 %** significa cobertura verificada de este universo inventariado, no garantía absoluta ni validación física/AWS/HIL.

No se incluyen como entradas del producto: hardware físico, bus/energización real, HIL, AWS, sistema operativo, navegador, motor PostgreSQL interno ni librerías de terceros. Los campos de salida se registran cuando una operación los valida; las leyes físicas y fuentes aprobadas no se modifican.

## 2. Resumen cuantitativo

| Categoría | Entradas individuales | Fuente |
|---|---|---|
| UI — ocho vistas y paneles secundarios | 244 | JSX/TSX inventariado por vista y panel |
| API — rutas/operaciones | 156 | `api/main.py` AST de decoradores |
| API — modelos Pydantic | 130 | 56 modelos, campos anidados y defaults |
| Contrato común B41–B46 | 12 | envelope `_envelope` |
| B41 Proyecto | 41 | `engineering_contract.py` / contrato |
| B42 Dimensionamiento | 56 | `sizing_engine.py` / contrato |
| B43 Aplicaciones | 98 | `application_engine.py` / contrato |
| B44 Sintonización | 37 | `tuning_engine.py` / contrato |
| B45 Secuencias SFC | 29 | `sequence_engine.py` / contrato |
| B46 Puesta en marcha | 27 | `commissioning_engine.py` / contrato |
| B39 Espacio/estación | 21 | `spatial_contract.py` / contrato espacial |
| B40 Históricos/informes | 14 | `history_contract.py`, `report_contract.py` |
| B47 Portafolio | 11 | `portfolio_definitions.py`, contrato B47 |
| B17 Configuración C++ | 35 | `include/controlcore/config/parameter.hpp` |
| Familias B7/B9 | 16 | `controlcore_core.FamilyRuntime().families()` |
| PostgreSQL — columnas de tablas | 211 | 22 tablas en `*_store.py` |
| Interfaces nativas C++/pybind focalizadas | 8 | 8 entradas de runtime/seguridad inventariadas abajo |

**Total de entradas individuales inventariadas:** **1146**.

## 3. Inventario detallado

### 3.1 Interfaz React/TypeScript (ocho vistas)

#### Vista 1 — Centro de operación — controles (7)
| ID | Campo/control | Tipo | Propósito | Validación/evidencia |
|---|---|---|---|---|
| UI-001 | operations: Referencia de velocidad (rpm) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-002 | operations: Invertir sentido (botón) | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-003 | operations: Habilitar (orden) | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-004 | operations: Arrancar (orden) | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-005 | operations: Parar (orden) | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-006 | operations: Deshabilitar (orden) | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-007 | operations: Restablecer (orden) | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |

#### Vista 2 — Tendencias — controles (2)
| ID | Campo/control | Tipo | Propósito | Validación/evidencia |
|---|---|---|---|---|
| UI-008 | trends: Ventana temporal (selector) | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-009 | trends: Pausar/Reanudar | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |

#### Vista 3 — Alarmas y eventos — controles (2)
| ID | Campo/control | Tipo | Propósito | Validación/evidencia |
|---|---|---|---|---|
| UI-010 | incidents: Reconocer alarma | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-011 | incidents: Eventos (lectura complementaria) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |

#### Vista 4 — Estación gráfica (B39) — controles (57)
| ID | Campo/control | Tipo | Propósito | Validación/evidencia |
|---|---|---|---|---|
| UI-012 | station: Leyenda de estados | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-013 | station: Cámara y encuadre | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-014 | station: Editor de estación espacial | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-015 | station: Representación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-016 | station: Controles de reproducción | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-017 | station: Paso 100 ms | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-018 | station: Reiniciar | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-019 | station: Telemetría integrada | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-020 | station: Herramientas de edición | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-021 | station: Paneles laterales | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-022 | station: Plegar propiedades | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-023 | station: Reducir zoom | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-024 | station: Aumentar zoom | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-025 | station: Biblioteca de componentes | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-026 | station: Ocultar biblioteca | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-027 | station: Vista 2D | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-028 | station: Vista isométrica 2.5D | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-029 | station: Redimensionar panel de propiedades | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-030 | station: Propiedades y capas | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-031 | station: Plegar panel de propiedades | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-032 | station: Ocultar panel de propiedades | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-033 | station: Expandir panel de propiedades | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-034 | station: Velocidad | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-035 | station: Proyecto | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-036 | station: Modo | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-037 | station: mm | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-038 | station: Buscar | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-039 | station: Grupo | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-040 | station: Etiqueta | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-041 | station: X mm | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-042 | station: Y mm | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-043 | station: Rotación ° | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-044 | station: Ancho mm | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-045 | station: Alto mm | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-046 | station: Propiedad | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-047 | station: Parte | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-048 | station: Magnitud | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-049 | station: Unidad | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-050 | station: Integración | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-051 | station: Signo | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-052 | station: Escala | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-053 | station: Desplazamiento | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-054 | station: Fuente | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-055 | station: Frescura ms | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-056 | station: Tipo | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-057 | station: Con | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-058 | station: Ratio | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-059 | station: Extremo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-060 | station: Colocación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-061 | station: Puerto | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-062 | station: Desde | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-063 | station: Puerto origen | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-064 | station: Hasta | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-065 | station: Puerto destino | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-066 | station: Secuencia SFC | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-067 | station: Escenario | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-068 | station: placeholder:bomba, engranaje… | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |

#### Vista 5 — Portafolio industrial (B47) — controles (13)
| ID | Campo/control | Tipo | Propósito | Validación/evidencia |
|---|---|---|---|---|
| UI-069 | portfolio: Instalar / reparar biblioteca | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-070 | portfolio: Actualizar | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-071 | portfolio: Detener simulación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-072 | portfolio: Simular | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-073 | portfolio: Presentar | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-074 | portfolio: Abrir proyecto | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-075 | portfolio: Protocolo de aceptación | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-076 | portfolio: Protocolo de falla | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-077 | portfolio: Informes | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-078 | portfolio: Restaurar | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-079 | portfolio: Clonar | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-080 | portfolio: Portafolio industrial | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-081 | portfolio: Cadena funcional del proyecto | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |

#### Vista 6 — Ingeniería (B41–B46, B40) — controles (134)
| ID | Campo/control | Tipo | Propósito | Validación/evidencia |
|---|---|---|---|---|
| UI-082 | engineering: Ingeniería de proyectos | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-083 | engineering: Selección de proyectos | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-084 | engineering: Nuevo proyecto | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-085 | engineering: Cerrar formulario | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-086 | engineering: Identificador | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-087 | engineering: Código | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-088 | engineering: Nombre | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-089 | engineering: Zona IANA | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-090 | engineering: Instalación (ID) | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-091 | engineering: Instalación (nombre) | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-092 | engineering: Equipo (ID) | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-093 | engineering: Equipo (nombre) | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-094 | engineering: Familia | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-095 | engineering: Variante | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-096 | engineering: Importar bundle | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-097 | engineering: Instalaciones del proyecto | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-098 | engineering: Equipos de la instalación | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-099 | engineering: Equipos del proyecto | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-100 | engineering: Escenarios del proyecto | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-101 | engineering: Documentos del proyecto | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-102 | engineering: Permisos del proyecto | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-103 | engineering: Capacidades delegadas | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-104 | engineering: Trazabilidad del proyecto | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-105 | engineering: Cliente | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-106 | engineering: Instalaciones en alcance | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-107 | engineering: Equipos en alcance | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-108 | engineering: placeholder:opcional | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-109 | engineering: placeholder:cfg-... | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-110 | engineering: placeholder:axis-x, axis-y | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-111 | engineering: Dimensionamiento | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-112 | engineering: Refrigeración | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-113 | engineering: Duración | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-114 | engineering: Velocidad | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-115 | engineering: Par | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-116 | engineering: Velocidad de ejes multi-axis | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-117 | engineering: Aplicaciones industriales | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-118 | engineering: Tipo de aplicación | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-119 | engineering: Instalación | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-120 | engineering: Equipo | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-121 | engineering: Eje | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-122 | engineering: Referencia de modelo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-123 | engineering: Escenario | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-124 | engineering: Semilla | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-125 | engineering: Modo de dato | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-126 | engineering: Dominio de reloj | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-127 | engineering: Interbloqueos (separados por coma) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-128 | engineering: Velocidad máxima | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-129 | engineering: Par máximo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-130 | engineering: Potencia máxima | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-131 | engineering: Aceleración máxima | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-132 | engineering: Temperatura mínima | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-133 | engineering: Temperatura máxima | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-134 | engineering: Ciclo de servicio | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-135 | engineering: Ejes multieje | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-136 | engineering: Inercia | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-137 | engineering: Vel. máx | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-138 | engineering: Par máx | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-139 | engineering: Relación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-140 | engineering: Desfase | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-141 | engineering: Límite seg. | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-142 | engineering: Rigidez | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-143 | engineering: Amortiguamiento | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-144 | engineering: Simulación multieje | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-145 | engineering: Velocidad maestra | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-146 | engineering: Posición maestra objetivo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-147 | engineering: Eje de perturbación | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-148 | engineering: Par de perturbación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-149 | engineering: Eje de falla | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-150 | engineering: Tipo de falla | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-151 | engineering: Sintonización automática | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-152 | engineering: Estudio | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-153 | engineering: K de planta | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-154 | engineering: τ de planta | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-155 | engineering: Aplicación | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-156 | engineering: Modo | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-157 | engineering: Controlador | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-158 | engineering: Duración del experimento | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-159 | engineering: Período de muestreo | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-160 | engineering: Restricciones de ajuste | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-161 | engineering: Kp máximo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-162 | engineering: Ki máximo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-163 | engineering: Actuador máximo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-164 | engineering: Sobreimpulso máximo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-165 | engineering: Asentamiento máximo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-166 | engineering: Muestras de identificación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-167 | engineering: Autorización | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-168 | engineering: Secuencias SFC GRAFCET | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-169 | engineering: Período de scan | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-170 | engineering: Base de tiempo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-171 | engineering: Watchdog | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-172 | engineering: Política de disparo | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-173 | engineering: Máx. transiciones por scan | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-174 | engineering: Interfaz de la secuencia | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-175 | engineering: Origen | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-176 | engineering: Destino | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-177 | engineering: Tipo de condición | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-178 | engineering: Etapa temporizada | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-179 | engineering: Tiempo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-180 | engineering: Variable | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-181 | engineering: Operador | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-182 | engineering: Tipo de valor | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-183 | engineering: Valor | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-184 | engineering: Runtime SFC L2 nativo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-185 | engineering: placeholder:— | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-186 | engineering: Puesta en marcha virtual | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-187 | engineering: Protocolo | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-188 | engineering: Objetivo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-189 | engineering: Ejes (separados por coma) | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-190 | engineering: Roles autorizados | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-191 | engineering: Revisión del escenario | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-192 | engineering: Modelo de simulación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-193 | engineering: Ganancia | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-194 | engineering: τ | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-195 | engineering: Salida inicial | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-196 | engineering: Ruido σ | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-197 | engineering: Métrica | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-198 | engineering: Valor esperado | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-199 | engineering: Unidad | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-200 | engineering: Tolerancia | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-201 | engineering: placeholder:aceptación virtual | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-202 | engineering: Informes de ingeniería | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-203 | engineering: Reportes e históricos | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-204 | engineering: Filtros del informe | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-205 | engineering: Exportaciones | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-206 | engineering: Informe generado | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-207 | engineering: Informe | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-208 | engineering: Plantilla | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-209 | engineering: Período | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-210 | engineering: Desde | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-211 | engineering: Hasta | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-212 | engineering: Escenario de referencia | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-213 | engineering: Escenario de evaluación | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-214 | engineering: Escenario (opcional) | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-215 | engineering: placeholder:Escenario declarado | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |

#### Vista 7 — Laboratorio — controles (12)
| ID | Campo/control | Tipo | Propósito | Validación/evidencia |
|---|---|---|---|---|
| UI-216 | laboratory: Selección familia/variante | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-217 | laboratory: Referencia de enlace (rpm) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-218 | laboratory: Motivo | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-219 | laboratory: Autorización | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-220 | laboratory: Habilitar laboratorio | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-221 | laboratory: Arrancar laboratorio | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-222 | laboratory: Parar laboratorio | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-223 | laboratory: Restablecer laboratorio | acción/comando | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-224 | laboratory: Avanzar 500 ms | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-225 | laboratory: Inyectar/limpiar falla phase_loss | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-226 | laboratory: Inyectar/limpiar fallas overcurrent/overvoltage/undervoltage/overtemperature/encoder_loss | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-227 | laboratory: Conmutar disponibilidad de comunicación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |

#### Vista 8 — Administración — controles (17)
| ID | Campo/control | Tipo | Propósito | Validación/evidencia |
|---|---|---|---|---|
| UI-228 | administration: Usuario (login) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-229 | administration: Contraseña (login) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-230 | administration: Entrar | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-231 | administration: Cerrar sesión | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-232 | administration: Usuario (alta) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-233 | administration: Rol | selector/enumeración | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-234 | administration: Contraseña (alta) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-235 | administration: Crear usuario | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-236 | administration: Desactivar usuario | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-237 | administration: Parámetros B17 (35 campos) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-238 | administration: Motivo de cambio | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-239 | administration: Autorización | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-240 | administration: Operación | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-241 | administration: Validar configuración | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-242 | administration: Aplicar configuración | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-243 | administration: Auditoría (consulta) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |
| UI-244 | administration: Eventos (consulta) | texto/decimal/booleano | Entrada o modificación de UI | UI + API/contrato; Vitest/E2E focalizado |

### 3.2 API FastAPI — rutas y operaciones

| ID | Método | Ruta | Entradas (query/path/body) | Handler |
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
| API-R045 | POST | /api/v1/spatial/{spatial_id}/report/export | path; query:payload | spatial_report_export |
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
| API-R150 | POST | /api/v1/reports/export | query:payload | reports_export |
| API-R151 | GET | /api/v1/history/export.csv | query:installation_id; query:asset_id; query:magnitude; query:start; query:end; query:timezone; query:limit | history_export_csv |
| API-R152 | POST | /api/v1/reports/archive | body:ReportArchiveRequest | reports_archive |
| API-R153 | GET | /api/v1/reports/archive | query:installation_id; query:limit | reports_archive_list |
| API-R154 | GET | /api/v1/reports/archive/{report_id} | path; query:revision | reports_archive_get |
| API-R155 | WEBSOCKET | /ws/v1/telemetry | query:websocket | telemetry_socket |
| API-R156 | WEBSOCKET | /ws/v1/events | query:websocket | events_socket |

### 3.3 API FastAPI — modelos Pydantic

| ID | Campo | Tipo declarado | Default/constraint | Validación |
|---|---|---|---|---|
| API-F001 | LoginRequest.username | str | Field(max_length=128) | Pydantic + servicio/contrato |
| API-F002 | LoginRequest.password | str | Field(max_length=1024) | Pydantic + servicio/contrato |
| API-F003 | CommandRequest.type | Literal['enable', 'start', 'stop', 'disable', 'reset'] | — | Pydantic + servicio/contrato |
| API-F004 | CommandRequest.reference_rpm | float | 0.0 | Pydantic + servicio/contrato |
| API-F005 | ConfigValidateRequest.updates | dict[str, float] | Field(default_factory=dict) | Pydantic + servicio/contrato |
| API-F006 | ConfigChangeRequest.updates | dict[str, float] | Field(default_factory=dict) | Pydantic + servicio/contrato |
| API-F007 | ConfigChangeRequest.reason | str | '' | Pydantic + servicio/contrato |
| API-F008 | ConfigChangeRequest.authorization_id | str | '' | Pydantic + servicio/contrato |
| API-F009 | ConfigChangeRequest.operational | bool | False | Pydantic + servicio/contrato |
| API-F010 | UserCreateRequest.username | str | — | Pydantic + servicio/contrato |
| API-F011 | UserCreateRequest.role | Literal['operator', 'technician', 'admin'] | — | Pydantic + servicio/contrato |
| API-F012 | UserCreateRequest.password | str | — | Pydantic + servicio/contrato |
| API-F013 | LabCommunicationRequest.available | bool | — | Pydantic + servicio/contrato |
| API-F014 | FamilySelectRequest.family | str | — | Pydantic + servicio/contrato |
| API-F015 | FamilySelectRequest.variant | str | — | Pydantic + servicio/contrato |
| API-F016 | FamilySelectRequest.reason | str | '' | Pydantic + servicio/contrato |
| API-F017 | FamilySelectRequest.authorization_id | str | '' | Pydantic + servicio/contrato |
| API-F018 | FamilyCommandRequest.type | Literal['enable', 'start', 'stop', 'disable', 'reset'] | — | Pydantic + servicio/contrato |
| API-F019 | FamilyCommandRequest.reference_rpm | float | 0.0 | Pydantic + servicio/contrato |
| API-F020 | FamilyAdvanceRequest.milliseconds | int | Field(ge=0, le=60000) | Pydantic + servicio/contrato |
| API-F021 | FamilySpeedRequest.rpm | float | — | Pydantic + servicio/contrato |
| API-F022 | FamilyPositionRequest.position_rad | float | — | Pydantic + servicio/contrato |
| API-F023 | FamilyTorqueRequest.torque_nm | float | — | Pydantic + servicio/contrato |
| API-F024 | FamilyFaultRequest.fault | Literal['bus_undervoltage', 'bus_overvoltage', 'motor_overtemperature', 'phase_loss', 'encoder_loss'] | — | Pydantic + servicio/contrato |
| API-F025 | FamilyFaultRequest.active | bool | — | Pydantic + servicio/contrato |
| API-F026 | SpatialCreateRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F027 | SpatialCreateRequest.catalog | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F028 | SpatialSaveRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F029 | SpatialSaveRequest.catalog | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F030 | SpatialSaveRequest.expected_revision | int | Field(ge=1) | Pydantic + servicio/contrato |
| API-F031 | SpatialImportRequest.bundle_base64 | str | — | Pydantic + servicio/contrato |
| API-F032 | LabFaultRequest.fault | Literal['overcurrent', 'overvoltage', 'undervoltage', 'motor_overtemperature', 'power_overtemperature', 'encoder_loss'] | — | Pydantic + servicio/contrato |
| API-F033 | LabFaultRequest.active | bool | — | Pydantic + servicio/contrato |
| API-F034 | HistoryArchiveRequest.before_ns | int | — | Pydantic + servicio/contrato |
| API-F035 | HistoryArchiveRequest.reason | str | '' | Pydantic + servicio/contrato |
| API-F036 | ReportPreviewRequest.families | list[str] | Field(default_factory=list) | Pydantic + servicio/contrato |
| API-F037 | ReportPreviewRequest.scope | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F038 | ReportPreviewRequest.period | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F039 | ReportPreviewRequest.options | dict[str, Any] | Field(default_factory=dict) | Pydantic + servicio/contrato |
| API-F040 | ReportPreviewRequest.template | str \| dict[str, Any] \| None | None | Pydantic + servicio/contrato |
| API-F041 | ReportArchiveRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F042 | ReportArchiveRequest.reason | str | '' | Pydantic + servicio/contrato |
| API-F043 | PortfolioInstallItem.code | str | — | Pydantic + servicio/contrato |
| API-F044 | PortfolioInstallItem.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F045 | PortfolioInstallItem.catalog | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F046 | PortfolioInstallRequest.projects | list[PortfolioInstallItem] | — | Pydantic + servicio/contrato |
| API-F047 | PortfolioSimulateRequest.seed | int \| None | Field(default=None, ge=0) | Pydantic + servicio/contrato |
| API-F048 | PortfolioCloneRequest.code | str | — | Pydantic + servicio/contrato |
| API-F049 | PortfolioCloneRequest.name | str | — | Pydantic + servicio/contrato |
| API-F050 | SpatialReportRequest.options | dict[str, Any] | Field(default_factory=dict) | Pydantic + servicio/contrato |
| API-F051 | EngineeringProjectCreateRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F052 | EngineeringProjectCreateRequest.references | dict[str, Any] \| None | None | Pydantic + servicio/contrato |
| API-F053 | EngineeringProjectSaveRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F054 | EngineeringProjectSaveRequest.expected_revision | int | Field(ge=1) | Pydantic + servicio/contrato |
| API-F055 | EngineeringProjectSaveRequest.references | dict[str, Any] \| None | None | Pydantic + servicio/contrato |
| API-F056 | EngineeringStatusRequest.status | Literal['en_revision', 'borrador', 'aprobado', 'obsoleto', 'archivado'] | — | Pydantic + servicio/contrato |
| API-F057 | EngineeringRollbackRequest.target_revision | int | Field(ge=1) | Pydantic + servicio/contrato |
| API-F058 | EngineeringSizingRequest.study | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F059 | EngineeringSizingRequest.inputs | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F060 | EngineeringSizingSaveRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F061 | EngineeringSizingSaveRequest.expected_revision | int | Field(ge=1) | Pydantic + servicio/contrato |
| API-F062 | EngineeringSizingCompareRequest.left | str | — | Pydantic + servicio/contrato |
| API-F063 | EngineeringSizingCompareRequest.right | str | — | Pydantic + servicio/contrato |
| API-F064 | EngineeringApplicationRequest.application | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F065 | EngineeringApplicationRequest.parameters | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F066 | EngineeringApplicationRequest.operating_envelope | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F067 | EngineeringApplicationRequest.simulation_binding | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F068 | EngineeringApplicationRequest.constraints | dict[str, Any] \| None | None | Pydantic + servicio/contrato |
| API-F069 | EngineeringApplicationRequest.interface | dict[str, Any] \| None | None | Pydantic + servicio/contrato |
| API-F070 | EngineeringApplicationSaveRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F071 | EngineeringApplicationSaveRequest.expected_revision | int | Field(ge=1) | Pydantic + servicio/contrato |
| API-F072 | EngineeringApplicationEvaluateRequest.speed_rad_s | str | — | Pydantic + servicio/contrato |
| API-F073 | EngineeringApplicationSimulateRequest.steps | int | Field(default=10000, ge=0, le=1000000) | Pydantic + servicio/contrato |
| API-F074 | EngineeringApplicationSimulateRequest.dt_s | str | '0.0001' | Pydantic + servicio/contrato |
| API-F075 | EngineeringApplicationSimulateRequest.speed_rad_s | str | '0' | Pydantic + servicio/contrato |
| API-F076 | EngineeringApplicationSimulateRequest.motor_torque_nm | str \| None | None | Pydantic + servicio/contrato |
| API-F077 | EngineeringApplicationCoreSimulateRequest.steps | int | Field(default=1000, ge=1, le=1000000) | Pydantic + servicio/contrato |
| API-F078 | EngineeringApplicationCoreSimulateRequest.dt_s | str | '0.001' | Pydantic + servicio/contrato |
| API-F079 | EngineeringApplicationMultiaxisRequest.master_rpm | str | '100' | Pydantic + servicio/contrato |
| API-F080 | EngineeringApplicationMultiaxisRequest.duration_ms | int | Field(default=1000, ge=1, le=60000) | Pydantic + servicio/contrato |
| API-F081 | EngineeringApplicationMultiaxisRequest.fault_axis | int \| None | Field(default=None, ge=0, le=7) | Pydantic + servicio/contrato |
| API-F082 | EngineeringApplicationMultiaxisRequest.fault | str | '' | Pydantic + servicio/contrato |
| API-F083 | EngineeringApplicationMultiaxisRequest.master_position_rad | str \| None | None | Pydantic + servicio/contrato |
| API-F084 | EngineeringApplicationMultiaxisRequest.disturbance_axis | int \| None | Field(default=None, ge=0, le=7) | Pydantic + servicio/contrato |
| API-F085 | EngineeringApplicationMultiaxisRequest.disturbance_torque_nm | str \| None | None | Pydantic + servicio/contrato |
| API-F086 | EngineeringApplicationMultiaxisRequest.coupling | bool | True | Pydantic + servicio/contrato |
| API-F087 | EngineeringApplicationMultiaxisRequest.seed | int | Field(default=0, ge=0) | Pydantic + servicio/contrato |
| API-F088 | EngineeringIdentifyRequest.samples | list[dict[str, Any]] | — | Pydantic + servicio/contrato |
| API-F089 | EngineeringIdentifyRequest.sample_period_s | str | — | Pydantic + servicio/contrato |
| API-F090 | EngineeringIdentifyRequest.seed | int \| None | None | Pydantic + servicio/contrato |
| API-F091 | EngineeringTuningRequest.study | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F092 | EngineeringTuningRequest.plant_model | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F093 | EngineeringTuningRequest.experiment | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F094 | EngineeringTuningRequest.algorithm | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F095 | EngineeringTuningSaveRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F096 | EngineeringTuningSaveRequest.expected_revision | int | Field(ge=1) | Pydantic + servicio/contrato |
| API-F097 | EngineeringTuningCompareRequest.left | str | — | Pydantic + servicio/contrato |
| API-F098 | EngineeringTuningCompareRequest.right | str | — | Pydantic + servicio/contrato |
| API-F099 | EngineeringTuningApplyRequest.authorization_id | str | — | Pydantic + servicio/contrato |
| API-F100 | EngineeringTuningRollbackRequest.previous | dict[str, float] | — | Pydantic + servicio/contrato |
| API-F101 | EngineeringTuningRollbackRequest.authorization_id | str | — | Pydantic + servicio/contrato |
| API-F102 | EngineeringSequenceRequest.sequence | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F103 | EngineeringSequenceRequest.interface | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F104 | EngineeringSequenceRequest.steps | list[dict[str, Any]] | — | Pydantic + servicio/contrato |
| API-F105 | EngineeringSequenceRequest.transitions | list[dict[str, Any]] | — | Pydantic + servicio/contrato |
| API-F106 | EngineeringSequenceRequest.timing | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F107 | EngineeringSequenceRequest.semantics | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F108 | EngineeringSequenceRequest.branches | list[dict[str, Any]] \| None | None | Pydantic + servicio/contrato |
| API-F109 | EngineeringSequenceSaveRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F110 | EngineeringSequenceSaveRequest.expected_revision | int | Field(ge=1) | Pydantic + servicio/contrato |
| API-F111 | EngineeringSequenceScanRequest.inputs | dict[str, Any] | Field(default_factory=dict) | Pydantic + servicio/contrato |
| API-F112 | EngineeringSequenceScanRequest.now_ms | int | Field(default=0, ge=0) | Pydantic + servicio/contrato |
| API-F113 | EngineeringSequenceScanRequest.protection_trip | bool | False | Pydantic + servicio/contrato |
| API-F114 | EngineeringSequenceScanRequest.command_channel_enabled | bool | True | Pydantic + servicio/contrato |
| API-F115 | EngineeringSequenceL2AdvanceRequest.milliseconds | int | Field(default=1, ge=1, le=10000) | Pydantic + servicio/contrato |
| API-F116 | EngineeringSequenceL2AdvanceRequest.inputs | dict[str, Any] | Field(default_factory=dict) | Pydantic + servicio/contrato |
| API-F117 | EngineeringCommissioningRequest.protocol | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F118 | EngineeringCommissioningRequest.preconditions | list[dict[str, Any]] | — | Pydantic + servicio/contrato |
| API-F119 | EngineeringCommissioningRequest.cases | list[dict[str, Any]] | — | Pydantic + servicio/contrato |
| API-F120 | EngineeringCommissioningSaveRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F121 | EngineeringCommissioningSaveRequest.expected_revision | int | Field(ge=1) | Pydantic + servicio/contrato |
| API-F122 | EngineeringCommissioningRunRequest.seed | int | Field(ge=0, default=0) | Pydantic + servicio/contrato |
| API-F123 | EngineeringCloneRequest.project_id | str | — | Pydantic + servicio/contrato |
| API-F124 | EngineeringCloneRequest.code | str | — | Pydantic + servicio/contrato |
| API-F125 | EngineeringCloneRequest.name | str | — | Pydantic + servicio/contrato |
| API-F126 | EngineeringImportRequest.bundle_base64 | str | Field(max_length=120000000) | Pydantic + servicio/contrato |
| API-F127 | EngineeringReportRequest.report_type | str | 'consolidated' | Pydantic + servicio/contrato |
| API-F128 | EngineeringReportRequest.asset_id | str \| None | None | Pydantic + servicio/contrato |
| API-F129 | EngineeringDocumentRequest.document | dict[str, Any] | — | Pydantic + servicio/contrato |
| API-F130 | EngineeringPermissionRequest.permissions | list[dict[str, Any]] | — | Pydantic + servicio/contrato |

### 3.4 Contrato común B41–B46
| ID | Campo | Tipo | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| ENV-01 | schema_version | string | obligatorio | controlcore.project\|sizing\|application\|tuning\|sequence\|commissioning/1 |
| ENV-02 | record_id | id | obligatorio | coincide con id interno |
| ENV-03 | revision | entero ≥1 | obligatorio | monótona |
| ENV-04 | content_hash | sha256 | obligatorio | verificado |
| ENV-05 | previous_revision | entero o null | opcional | < revision |
| ENV-06 | status | enum | obligatorio | borrador\|en_revision\|aprobado\|obsoleto\|archivado |
| ENV-07 | created_at | RFC3339 | obligatorio | texto |
| ENV-08 | created_by | texto | obligatorio | autor |
| ENV-09 | approved_by | texto\|null | condicional | requerido si aprobado |
| ENV-10 | approved_at | RFC3339\|null | condicional | requerido si aprobado |
| ENV-11 | provenance | objeto | obligatorio | origen/herramientas/fuentes |
| ENV-12 | integrity | objeto | obligatorio | SHA-256 |

### 3.5 B41 — Proyecto y referencias
| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B41-01 | project.project_id | id | obligatorio | =record_id |
| B41-02 | project.code | texto | obligatorio | no vacío |
| B41-03 | project.name | texto | obligatorio | no vacío |
| B41-04 | project.timezone | IANA | obligatorio | ZoneInfo válida |
| B41-05 | project.customer_ref | texto\|null | opcional | — |
| B41-06 | project.description | texto\|null | opcional | — |
| B41-07 | scope.installation_ids | lista id | opcional | subconjunto de installations |
| B41-08 | scope.asset_ids | lista id | opcional | subconjunto de assets |
| B41-09 | scope.axis_ids | lista id | opcional | lista de textos |
| B41-10 | installations[].installation_id | id | obligatorio | único |
| B41-11 | installations[].name | texto | obligatorio | — |
| B41-12 | installations[].site | texto | opcional | — |
| B41-13 | installations[].spatial_id | id\|null | opcional | referencia B39 |
| B41-14 | installations[].timezone | IANA | obligatorio | ZoneInfo válida |
| B41-15 | installations[].asset_ids | lista id | obligatorio | no vacía, existentes |
| B41-16 | installations[].status | enum | obligatorio | activa\|inactiva\|archivada |
| B41-17 | installations[].forbidden geometry/placements/routes/symbols/ports/coordinates/topology | prohibido | — | no duplicar geometría B39 |
| B41-18 | assets[].asset_id | id | obligatorio | único |
| B41-19 | assets[].name | texto | obligatorio | — |
| B41-20 | assets[].asset_kind | enum | obligatorio | motor\|drive\|sensor\|actuator\|load\|controller\|other |
| B41-21 | assets[].family | texto\|null | opcional | — |
| B41-22 | assets[].variant | texto\|null | opcional | — |
| B41-23 | assets[].catalog_ref | referencia\|null | opcional | B22 existente |
| B41-24 | assets[].configuration_ref | referencia\|null | opcional | B17 existente |
| B41-25 | assets[].axis_ids | lista id | opcional | lista |
| B41-26 | assets[].parent_asset_id | id\|null | opcional | sin ciclos |
| B41-27 | assets[].status | enum | obligatorio | activo\|inactivo\|retirado |
| B41-28 | configurations[].id/kind/revision/content_hash | referencia | opcional | lista de objetos |
| B41-29 | scenarios[].id/kind/revision/content_hash | referencia | opcional | content_hash requerido |
| B41-30 | scenarios[].seed | entero ≥0 | condicional | requerido si data_mode=simulado |
| B41-31 | scenarios[].clock_domain | enum\|null | opcional | simulated\|real\|accelerated\|paused |
| B41-32 | documents[].document_id | id | obligatorio | único en lista |
| B41-33 | documents[].sha256 | hash | obligatorio | SHA-256 |
| B41-34 | documents[].bytes | entero ≥0 | obligatorio | — |
| B41-35 | documents[].revision | entero | opcional | — |
| B41-36 | documents[].media_type | texto | opcional | — |
| B41-37 | permissions[].subject | texto | obligatorio | — |
| B41-38 | permissions[].capabilities | lista enum | obligatorio | capacidades B41 |
| B41-39 | traceability[].requirement_id | id | obligatorio | — |
| B41-40 | traceability[].artifact_ref | objeto | obligatorio | kind/id/revision |
| B41-41 | traceability[].status | texto | opcional | — |

### 3.6 B42 — Dimensionamiento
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
| B42-19 | inputs.thermal.standstill_excitation | enum | opcional | auto\|energizado\|desenergizado |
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
| B42-49 | inputs.correlations[].path_a/path_b/coefficient | texto/texto/1 | opcional | coeficiente en [-1,1], único por par |
| B42-50 | inputs.*.uncertainty.status | enum | opcional | cuantificada\|no_cuantificada\|no_aplica |
| B42-51 | inputs.*.uncertainty.value | unidad de entrada | condicional | ≥0, finito |
| B42-52 | inputs.*.uncertainty.unit | unidad | condicional | igual a la entrada |
| B42-53 | inputs.*.uncertainty.coverage/confidence/method_ref/source_ref | texto | opcional | metadatos |
| B42-54 | selection.components[].catalog_ref | referencia | opcional | componente B22 existente |
| B42-55 | study.study_id/project_id/installation_id/asset_id | id | obligatorio | referencias proyecto |
| B42-56 | study.mode/method_version/status | enum/texto | obligatorio | contrato B42 |

### 3.7 B43 — Aplicaciones industriales
| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B43-01 | application.application_id | id | obligatorio | =record_id |
| B43-02 | application.kind | enum | obligatorio | conveyor,pump,fan,compressor,hoist,positioning,winding,multi_axis |
| B43-03 | application.project_id/installation_id/asset_id/axis_id | id | obligatorio | referencias B41 |
| B43-04 | application.model_version | texto | obligatorio | controlcore.application.<kind>/1 |
| B43-05 | application.compressor_type | enum | condicional | reciprocating\|screw\|scroll\|centrifugal |
| B43-06 | application.axes[].axis_id | id | condicional multi_axis | ≥2 ejes, únicos |
| B43-07 | application.axes[].inertia_kg_m2 | kg*m2 | condicional | >0 |
| B43-08 | application.axes[].max_speed_rad_s | rad/s | condicional | >0 |
| B43-09 | application.axes[].max_torque_nm | N*m | condicional | >0 |
| B43-10 | application.axes[].ratio | 1 | opcional | >0 |
| B43-11 | application.axes[].offset_rad | rad | opcional | finito |
| B43-12 | application.axes[].following_error_limit_rad | rad | opcional | >0 |
| B43-13 | application.kinematic_relations[].relation_id | id | opcional | único |
| B43-14 | application.kinematic_relations[].kind | enum | opcional | rigid_gearing\|flexible_coupling |
| B43-15 | application.kinematic_relations[].master_axis/follower_axis | id | opcional | ejes existentes |
| B43-16 | application.kinematic_relations[].ratio | 1 | opcional | >0 |
| B43-17 | application.kinematic_relations[].offset_rad | rad | opcional | finito |
| B43-18 | application.kinematic_relations[].stiffness_nm_rad | N*m/rad | opcional | ≥0 |
| B43-19 | application.kinematic_relations[].damping_nms_rad | N*m*s/rad | opcional | ≥0 |
| B43-20 | parameters.mass_kg [conveyor] | kg | obligatorio | dominio de conveyor; ver validación |
| B43-21 | parameters.belt_speed_m_s [conveyor] | m/s | obligatorio | dominio de conveyor; ver validación |
| B43-22 | parameters.friction_coefficient [conveyor] | 1 | obligatorio | dominio de conveyor; ver validación |
| B43-23 | parameters.incline_deg [conveyor] | deg | obligatorio | dominio de conveyor; ver validación |
| B43-24 | parameters.pulley_radius_m [conveyor] | m | obligatorio | dominio de conveyor; ver validación |
| B43-25 | parameters.gear_ratio [conveyor] | 1 | obligatorio | dominio de conveyor; ver validación |
| B43-26 | parameters.gear_efficiency [conveyor] | 1 | obligatorio | dominio de conveyor; ver validación |
| B43-27 | parameters.flow_m3_s [pump] | m3/s | obligatorio | dominio de pump; ver validación |
| B43-28 | parameters.head_m [pump] | m | obligatorio | dominio de pump; ver validación |
| B43-29 | parameters.density_kg_m3 [pump] | kg/m3 | obligatorio | dominio de pump; ver validación |
| B43-30 | parameters.efficiency [pump] | 1 | obligatorio | dominio de pump; ver validación |
| B43-31 | parameters.static_head_m [pump] | m | obligatorio | dominio de pump; ver validación |
| B43-32 | parameters.rated_speed_rad_s [pump] | rad/s | obligatorio | dominio de pump; ver validación |
| B43-33 | parameters.flow_m3_s [fan] | m3/s | obligatorio | dominio de fan; ver validación |
| B43-34 | parameters.pressure_pa [fan] | Pa | obligatorio | dominio de fan; ver validación |
| B43-35 | parameters.density_kg_m3 [fan] | kg/m3 | obligatorio | dominio de fan; ver validación |
| B43-36 | parameters.efficiency [fan] | 1 | obligatorio | dominio de fan; ver validación |
| B43-37 | parameters.rated_speed_rad_s [fan] | rad/s | obligatorio | dominio de fan; ver validación |
| B43-38 | parameters.flow_m3_s [compressor] | m3/s | obligatorio | dominio de compressor; ver validación |
| B43-39 | parameters.suction_pressure_pa [compressor] | Pa | obligatorio | dominio de compressor; ver validación |
| B43-40 | parameters.discharge_pressure_pa [compressor] | Pa | obligatorio | dominio de compressor; ver validación |
| B43-41 | parameters.efficiency [compressor] | 1 | obligatorio | dominio de compressor; ver validación |
| B43-42 | parameters.rated_speed_rad_s [compressor] | rad/s | obligatorio | dominio de compressor; ver validación |
| B43-43 | parameters.mass_kg [hoist] | kg | obligatorio | dominio de hoist; ver validación |
| B43-44 | parameters.gravity_m_s2 [hoist] | m/s2 | obligatorio | dominio de hoist; ver validación |
| B43-45 | parameters.radius_m [hoist] | m | obligatorio | dominio de hoist; ver validación |
| B43-46 | parameters.counterweight_kg [hoist] | kg | obligatorio | dominio de hoist; ver validación |
| B43-47 | parameters.brake_torque_nm [hoist] | N*m | obligatorio | dominio de hoist; ver validación |
| B43-48 | parameters.speed_m_s [hoist] | m/s | obligatorio | dominio de hoist; ver validación |
| B43-49 | parameters.mass_kg [positioning] | kg | obligatorio | dominio de positioning; ver validación |
| B43-50 | parameters.inertia_kg_m2 [positioning] | kg*m2 | obligatorio | dominio de positioning; ver validación |
| B43-51 | parameters.stroke_m [positioning] | m | obligatorio | dominio de positioning; ver validación |
| B43-52 | parameters.acceleration_m_s2 [positioning] | m/s2 | obligatorio | dominio de positioning; ver validación |
| B43-53 | parameters.deceleration_m_s2 [positioning] | m/s2 | obligatorio | dominio de positioning; ver validación |
| B43-54 | parameters.dwell_s [positioning] | s | obligatorio | dominio de positioning; ver validación |
| B43-55 | parameters.precision_m [positioning] | m | obligatorio | dominio de positioning; ver validación |
| B43-56 | parameters.friction_nm [positioning] | N*m | obligatorio | dominio de positioning; ver validación |
| B43-57 | parameters.tension_n [winding] | N | obligatorio | dominio de winding; ver validación |
| B43-58 | parameters.radius_min_m [winding] | m | obligatorio | dominio de winding; ver validación |
| B43-59 | parameters.radius_max_m [winding] | m | obligatorio | dominio de winding; ver validación |
| B43-60 | parameters.width_m [winding] | m | obligatorio | dominio de winding; ver validación |
| B43-61 | parameters.line_speed_m_s [winding] | m/s | obligatorio | dominio de winding; ver validación |
| B43-62 | parameters.inertia_kg_m2 [winding] | kg*m2 | obligatorio | dominio de winding; ver validación |
| B43-63 | parameters.taper [winding] | 1 | obligatorio | dominio de winding; ver validación |
| B43-64 | parameters.sync_tolerance_rad [multi_axis] | rad | obligatorio | dominio de multi_axis; ver validación |
| B43-65 | parameters.coupling_stiffness_nm_rad [multi_axis] | N*m/rad | obligatorio | dominio de multi_axis; ver validación |
| B43-66 | parameters.max_speed_rad_s [multi_axis] | rad/s | obligatorio | dominio de multi_axis; ver validación |
| B43-67 | parameters.thermodynamic_model [compressor] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-68 | parameters.suction_temperature_k [compressor] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-69 | parameters.specific_heat_ratio [compressor] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-70 | parameters.gas_constant_j_kg_k [compressor] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-71 | parameters.drive_radius_m [positioning] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-72 | parameters.angular_acceleration_rad_s2 [positioning] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-73 | parameters.coupling_damping_nms_rad [multi_axis] | unidad contractual | opcional | tipo/unidad/dominio validados |
| B43-74 | parameters.inertia_kg_m2 [inercia genérica] | kg*m2 | opcional | >0; usada en simulación |
| B43-75 | operating_envelope.max_speed_rad_s/max_torque_nm/max_power_w/max_acceleration_rad_s2 | rad/s\|N*m\|W\|rad/s2 | obligatorio | ≥0 |
| B43-76 | operating_envelope.temperature_range_c.min/max | C | opcional | min≤max |
| B43-77 | operating_envelope.duty_cycle | texto | opcional | metadato |
| B43-78 | operating_envelope.interlocks | lista texto | opcional | referencias |
| B43-79 | interface.inputs/outputs/axis_refs | listas | opcional | estructura tipada |
| B43-80 | interface | objeto | opcional | metadato |
| B43-81 | simulation_binding.model_ref/scenario_ref | referencia | obligatorio | objetos con id |
| B43-82 | simulation_binding.seed | entero ≥0 | condicional simulado | requerido data_mode=simulado |
| B43-83 | simulation_binding.data_mode | enum | obligatorio | fisico\|simulado\|desconocido |
| B43-84 | simulation_binding.clock_domain | enum | obligatorio | simulated\|real\|accelerated\|paused |
| B43-85 | simulation_binding.time_scale | cadena decimal | opcional | >0 |
| B43-86 | simulation_binding.family/variant | texto | opcional en carga | catálogo B7/B9 al simular |
| B43-87 | constraints.interlocks | lista texto | opcional | referencias |
| B43-88 | constraints.coupling_damping_nms_rad | N*m*s/rad | opcional | ≥0 |
| B43-89 | evaluate.speed_rad_s | rad/s | obligatorio | ≥0 |
| B43-90 | simulate.steps | entero | opcional | 0..1,000,000 |
| B43-91 | simulate.dt_s | s | opcional | >0 |
| B43-92 | simulate.motor_torque_nm | N*m | opcional | finito |
| B43-93 | simulate-core.steps | entero | opcional | 1..1,000,000 |
| B43-94 | simulate-multiaxis.master_rpm | rpm | opcional | finito |
| B43-95 | simulate-multiaxis.duration_ms | ms | opcional | 1..60,000 |
| B43-96 | simulate-multiaxis.fault_axis/fault | entero/texto | opcional | eje existente/falla admitida |
| B43-97 | simulate-multiaxis.disturbance_axis/disturbance_torque_nm | entero/decimal | opcional | eje existente/par |
| B43-98 | simulate-multiaxis.coupling/seed | booleano/entero | opcional | seed≥0 |

### 3.8 B44 — Sintonización
| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B44-01 | study.tuning_id | id | obligatorio | =record_id |
| B44-02 | study.project_id/installation_id/asset_id/axis_id | id | obligatorio | referencias B41 |
| B44-03 | study.mode | enum | obligatorio | offline\|virtual_bench\|commissioning\|production(no) |
| B44-04 | study.controller | enum | obligatorio | pi_speed\|pid_speed\|pi_current\|pid_position |
| B44-05 | study.objective | texto | obligatorio | — |
| B44-06 | study.method_version | texto | obligatorio | controlcore.tuning.method/1 |
| B44-07 | study.status | enum | obligatorio | — |
| B44-08 | plant_model.model_ref | referencia | opcional | B7/B9/modelo |
| B44-09 | plant_model.structure | texto | obligatorio | first_order\|... |
| B44-10 | plant_model.order | entero | obligatorio | ≥1 |
| B44-11 | plant_model.parameters.gain.value/unit | 1 | obligatorio | >0 |
| B44-12 | plant_model.parameters.tau_s.value/unit | s | obligatorio | >0 |
| B44-13 | plant_model.parameters.*.data_class/source_ref/validity/uncertainty | metadatos | opcional | — |
| B44-14 | plant_model.validity | objeto | opcional | dominio declarado |
| B44-15 | plant_model.source | texto | opcional | identificado\|declarado\|simulado |
| B44-16 | experiment.excitation | enum | obligatorio | step |
| B44-17 | experiment.amplitude.value/unit | 1 | obligatorio | >0 |
| B44-18 | experiment.duration_s | s | obligatorio | >0; duration/dt≤1,000,000 |
| B44-19 | experiment.sample_period_s | s | obligatorio | >0 |
| B44-20 | experiment.seed | entero ≥0 | condicional | no booleano; obligatorio con ruido/simulación |
| B44-21 | experiment.safety_limits.max_speed_rad_s | rad/s | obligatorio | objeto valor/unidad o decimal |
| B44-22 | experiment.safety_limits.max_current_a | A | obligatorio | objeto valor/unidad o decimal |
| B44-23 | experiment.safety_limits.max_temperature_c | C | obligatorio | objeto valor/unidad o decimal |
| B44-24 | algorithm.name | enum | obligatorio | least_squares\|imc\|optimization\|ziegler_nichols\|frequency_response |
| B44-25 | algorithm.version | texto | obligatorio | no vacío |
| B44-26 | algorithm.objective | texto | obligatorio | no vacío |
| B44-27 | algorithm.constraints.kp_max/ki_max/actuator_max/overshoot_max_pct/settling_max_s/tracking_time_s | decimales | opcional con defaults | finitos; restricciones de sintonía |
| B44-28 | algorithm.constraints.feedback_delay_samples | entero | opcional | 0..50 |
| B44-29 | algorithm.constraints.settling_hold_samples | entero | opcional | ≥1 |
| B44-30 | algorithm.convergence.tolerance | 1 | obligatorio | >0 |
| B44-31 | algorithm.convergence.max_iterations | entero | obligatorio | ≥1 |
| B44-32 | results.gains.kp/ki/kd | objeto valor/unidad | resultado | unidad 1, 1/s, s |
| B44-33 | results.margins.phase_margin_deg/stable | deg/bool | resultado | margen requerido; stable=false rechazado |
| B44-34 | results.convergence.converged | bool | resultado | debe ser true |
| B44-35 | application.requires_approval/configuration_ref/applied/verification | objeto | resultado/control | aprobación B17 |
| B44-36 | identification.samples[].input/output | decimal | entrada identificación | ≥10 muestras, finitas |
| B44-37 | identification.sample_period_s | s | entrada identificación | >0 |

### 3.9 B45 — Secuencias SFC/GRAFCET
| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B45-01 | sequence.sequence_id/project_id/installation_id/language/profile/standard_ref/status | texto/id | obligatorio | identificadores/enums |
| B45-02 | interface.inputs[].name/type/unit/source_ref | texto | obligatorio | nombre único; fuente y unidad |
| B45-03 | interface.outputs[].name/type/command_ref | texto | obligatorio | command_ref B16 |
| B45-04 | interface.internal_vars[].name/type | texto | opcional | nombre único |
| B45-05 | interface.io_mapping | lista | opcional | tipo lista |
| B45-06 | interface.axis_refs | lista | opcional | texto o {axis_id,source_ref} |
| B45-07 | steps[].step_id | id | obligatorio | único |
| B45-08 | steps[].name | texto | opcional | — |
| B45-09 | steps[].initial | bool | obligatorio exactamente uno | — |
| B45-10 | steps[].position | objeto | opcional | tipo objeto |
| B45-11 | steps[].actions[].qualifier | enum | condicional | S\|R\|... |
| B45-12 | steps[].actions[].action_ref | texto | condicional | salida declarada |
| B45-13 | steps[].actions[].duration_ms | entero ≥0\|null | opcional | tiempo de acción |
| B45-14 | transitions[].transition_id | id | obligatorio | único |
| B45-15 | transitions[].source_step_ids/target_step_ids | listas id | obligatorio | etapas existentes |
| B45-16 | transitions[].condition.expression_ref/expression | texto/objeto | obligatorio | expresión válida |
| B45-17 | expressions.op | enum | obligatorio | and\|or\|not\|eq\|ne\|lt\|le\|gt\|ge\|add\|sub\|mul\|div... |
| B45-18 | expressions.var/const/arg/left/right/args | operandos | condicional | variables declaradas; const finita |
| B45-19 | branches[].branch_id/type/branch_ids/synchronization | id/enum/lista/enum | opcional | ≥2 ramas; all\|any\|declared |
| B45-20 | timing.scan_period_ms | entero ms | obligatorio | >0 |
| B45-21 | timing.time_base_ms | entero ms | obligatorio | >0 |
| B45-22 | timing.watchdog_ms | entero ms | obligatorio | ≥scan_period |
| B45-23 | semantics.firing_policy | enum | obligatorio | deterministic_single_scan |
| B45-24 | semantics.max_transitions_per_scan | entero | obligatorio | ≥1; L2≤64 al cargar |
| B45-25 | compiled.artifact_version/compiler_version/source_hash/steps/transitions/variables | artefacto | resultado | SHA-256 y versión |
| B45-26 | compile request | id | operación | compila documento aprobado |
| B45-27 | runtime.scan.inputs[].value/valid | bool/valor | runtime | valores por variable; error→seguro |
| B45-28 | runtime.scan.now_ms | entero | runtime | ≥0 |
| B45-29 | runtime L2 plan limits | capacidad fija | runtime | 1024 etapas, 4096 transiciones/acciones, 256 variables/salidas, 8192 nodos, 64 trans/scan |

### 3.10 B46 — Puesta en marcha virtual
| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B46-01 | protocol.protocol_id | id | obligatorio | =record_id |
| B46-02 | protocol.project_id/installation_id/objective | texto | obligatorio | no vacío |
| B46-03 | protocol.scope.asset_ids/axis_ids | listas texto | obligatorio | tipo lista |
| B46-04 | protocol.mode | enum | obligatorio | virtual |
| B46-05 | protocol.safety | enum | obligatorio | sin_energizacion |
| B46-06 | protocol.roles | listas enum | obligatorio | tecnico\|administrador\|... |
| B46-07 | protocol.status | enum | obligatorio | — |
| B46-08 | preconditions[].kind/record_id/reference | texto/id | obligatorio | condición verificable |
| B46-09 | cases[].case_id | id | obligatorio | único en protocolo |
| B46-10 | cases[].scenario_ref | referencia | obligatorio | id/versión B12/B21 |
| B46-11 | cases[].setup | objeto | obligatorio | estado inicial declarado |
| B46-12 | cases[].steps | lista objetos | obligatorio | acciones observables |
| B46-13 | cases[].expected.metric/value/unit/tolerance | texto/decimal/texto/decimal | obligatorio | unidad y tolerancia; valor decimal |
| B46-14 | cases[].abort_conditions[].quantity/op/value | texto/enum/decimal | condicional | operador y umbral |
| B46-15 | cases[].evidence_required | lista texto | obligatorio | evidencia mínima |
| B46-16 | cases[].simulation.model | enum | obligatorio | first_order\|core_family |
| B46-17 | simulation.gain/tau_s/initial_output | decimal | first_order | gain/tau>0; salida finita |
| B46-18 | simulation.sample_period_ms/duration_ms | entero ms | obligatorio | >0; muestras≤1,000,000 |
| B46-19 | simulation.inputs[].at_ms/value | entero/decimal | opcional | tiempo/valor finito |
| B46-20 | simulation.faults[].at_ms/fault/active | entero/enum/bool | opcional | active booleano; falla admitida |
| B46-21 | simulation.noise_sigma | decimal | opcional | ≥0 |
| B46-22 | simulation.family/variant | texto | core_family | catálogo B7/B9 de 16 variantes |
| B46-23 | simulation.commands[].at_ms/type/reference_rpm | entero/enum/decimal | core_family | enable\|start\|stop\|disable\|reset; referencia finita |
| B46-24 | simulation.seed | entero ≥0 | opcional | reproducibilidad |
| B46-25 | execution.seed/run_id | entero/id | operación | semilla de ejecución |
| B46-26 | verdict/evidence/traceability | resultado | resultado | informe B40 y evidencia |
| B46-27 | report request | id | operación | genera informe B40 |

### 3.11 B39 — Espacio 2D, catálogo y vínculos
| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B39-01 | contract/schema_version/spatial_id/revision/title | texto/entero | obligatorio | controlcore.spatial/1 |
| B39-02 | units.length/angle | enum | obligatorio | mm\|deg |
| B39-03 | coordinate_system.x/y/rotation | enum | obligatorio | right\|up\|counterclockwise |
| B39-04 | metadata | objeto | opcional | metadatos |
| B39-05 | integrity.algorithm/digest | SHA-256/hash | obligatorio | hash verificado |
| B39-06 | frames[].frame_id/kind/parent_id/name/origin_mm/rotation_deg/extent_mm/elevation_mm | id/enum/ref/punto/deg/rect/mm | obligatorio salvo opcionales | transformaciones finitas; un root site sin ciclos |
| B39-07 | placements[].placement_id/frame_id/equipment_ref/symbol_id/catalog_ref/family/variant/equipment_kind/anchor_mm/rotation_deg/footprint_mm/layer_id/z_index/alias_of/provenance/metadata | id/ref/punto/rect/enum | obligatorio salvo opcionales | IDs únicos; referencias marco/capa/símbolo; geometría finita |
| B39-08 | layers[].layer_id/id/name/kind/order/visible/locked/opacity | id/texto/enum/entero/bool/decimal | obligatorio salvo opcionales | IDs únicos; kind válido |
| B39-09 | routes[].route_id/domain/connection_type/layer_id/from/to/waypoints_mm/functional_connection_ref/bus_ref/provenance | id/enum/endpoint/lista puntos | obligatorio salvo opcionales | extremos port/anchor/unconnected; waypoints finitos; capas |
| B39-10 | annotations[].annotation_id/layer_id/frame_id/anchor_mm/kind/text/rotation_deg/style_ref | id/enum/punto/texto/deg | obligatorio salvo opcionales | referencias válidas; texto |
| B39-11 | groups[].group_id/name/placement_ids/layer_id | id/texto/lista id/id | obligatorio | colocaciones existentes |
| B39-12 | bindings.equipment[].spatial_id/functional_id/role/catalog_ref | id/ref/enum | opcional | colocación y rol válidos |
| B39-13 | bindings.telemetry[].binding_id/spatial_id/quantity/unit/source/aggregation/stale_after_ms | id/texto/enum/entero | opcional | unidad/magnitud admitidas; frescura>0 |
| B39-14 | bindings.alarms[].binding_id/spatial_id/source | id/texto | opcional | colocación existente |
| B39-15 | bindings.controls[].spatial_id/surface/commands | id/texto/lista | opcional | colocación existente |
| B39-16 | bindings.visual[].binding_id/spatial_id/property/part_id/quantity/unit/integration/sign/scale/offset/clamp/stale_after_ms | id/enum/texto/decimal/objeto/entero | opcional | escala/offset finitos; signo±1; frescura>0; sin conflictos |
| B39-17 | relations[].relation_id/kind/from/to/ratio/unit/sign/source/model_ref/metadata | id/enum/ref/origen→destino/decimal/texto/signo/enum/ref/objeto | opcional | ratio finito y ≠0; unidad ratio\|mm/rev; colocaciones |
| B39-18 | catalog.contract/id/version/box/fallback_id/symbols/entries/bindings | objeto | obligatorio catálogo | controlcore.symbols/1; símbolos/medidas finitas |
| B39-19 | symbols.*.ports[] | puerto | opcional | port_id/domain/connection_types/position_mm/direction/max_connections |
| B39-20 | symbols.*.primitives/bbox_mm/rotation_policy/dimensions_mm/moving_parts | geometría | opcional | primitivas finitas; cotas |
| B39-21 | spatial import/export bundle | ZIP/JSON | operación | manifiesto, checksums, límites de tamaño |

### 3.12 B40 — Históricos e informes
| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B40-01 | history.sample.sample_id/installation_id/asset_id/axis_id/magnitude/unit/time_ns/wall_time/sequence/value/sample_status/quality/data_mode/source_kind/source_ref | id/texto/hash/entero/decimal/enum | obligatorio salvo axis | value decimal canonical; estados/calidades/modos admitidos |
| B40-02 | history.period.start/end/timezone/granularity/shift_id | RFC3339/IANA/enum/texto | obligatorio | rango ordenado; granularidad; timezone válida |
| B40-03 | history.query.installation_id/asset_id/axis_id/magnitude/session_id/start/end/start_ns/end_ns/status/limit/cursor | query | opcional | limit 1..5000; fechas/orden; cursor |
| B40-04 | history.archive.before_ns/reason | entero/texto | obligatorio | antes de tiempo; motivo |
| B40-05 | report.schema_version/report_id/template_ref/families/scope/period/options/validation_level/sections/metrics/tables/series/findings/sources/hashes | contrato | obligatorio | controlcore.report/1; secciones/métricas/hash válidos |
| B40-06 | report.scope.installation_id/installation_ids/authorization_ref/asset_ids/axis_ids/boundary_ids/circuit_ids/spatial_id/scenario_ref | scope | obligatorio | multiinstalación≥2 + autorización; listas texto |
| B40-07 | report.options.include_simulated/correction_state/detail/reference_scenario_ref/evaluation_scenario_ref | opciones | opcional | correction_state vigente\|historica\|todas |
| B40-08 | report.template.template_id/version | texto | opcional | plantilla conocida |
| B40-09 | report.preview.families/scope/period/options/template | request | obligatorio | modelo ReportPreviewRequest |
| B40-10 | report.export.format | enum | obligatorio | csv\|pdf |
| B40-11 | report.archive.document/reason | objeto/texto | obligatorio | documento report/1 válido |
| B40-12 | report.metrics[].metric_id/label/magnitude/aggregation/coverage/quality/data_mode/sources/value/unit/coverage... | métrica | obligatorio | agregación enum; valor decimal; calidad/modo |
| B40-13 | postgres.history_sample.value_numeric/constraints | NUMERIC/CHECK | migración | v4; value no nulo ⇒ numeric no nulo |
| B40-14 | postgres.spatial_audit append-only | triggers/constraints | migración | v6/v7; hash chain/append-only |

### 3.13 B47 — Portafolio
| ID | Campo | Tipo/unidad | Obligatoriedad | Dominio/restricción |
|---|---|---|---|---|
| B47-01 | portfolio.code | CC-P01..CC-P08 | obligatorio | 8 códigos permanentes |
| B47-02 | portfolio.install.projects[].code/document/catalog | lista objetos | obligatorio | 8 documentos B39/B41/B43-B46 validados |
| B47-03 | portfolio.simulate.seed | entero ≥0\|null | opcional | reproducible |
| B47-04 | portfolio.clone.code/name | texto | obligatorio | código/instalación |
| B47-05 | portfolio.restore | operación | obligatorio | restaura instalación desde definiciones |
| B47-06 | portfolio.project.document | proyecto B41 | obligatorio | referencias y hashes |
| B47-07 | portfolio.project.parameters | B42/B43 | obligatorio | definiciones declaradas |
| B47-08 | portfolio.project.sequence | B45 | obligatorio | 3 etapas/3 transiciones |
| B47-09 | portfolio.project.commissioning | B46 | obligatorio | protocolos nominal/falla |
| B47-10 | portfolio.project.spatial | B39 | obligatorio | documento y catálogo |
| B47-11 | portfolio.project.signals/outputs | B43/B47 | obligatorio | mapeo cinemático declarado |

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

### 3.15 Familias y variantes B7/B9 (7 familias, 16 variantes)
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

### 3.16 Interfaces nativas C++/pybind focalizadas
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

Tablas inventariadas: **22**; columnas: **211**. Migraciones versionadas 4–10 con checksum/rollback, FKs, CHECKs, triggers append-only y auditoría en `api/migrations.py`; entrada adicional por migración/constraint en matriz B40/B41/B39/B47.

## 4. Trazabilidad de fuentes

- Contratos: `docs/02-arquitectura/contratos-fase-IX.md`, `contratos-espaciales-B39.md`, `contratos-biblioteca-B47.md`, `docs/scientific/*` y normativa aprobada referenciada en documentos de validación.
- Código: `api/main.py`, `api/*_engine.py`, `api/engineering_contract.py`, `api/history_contract.py`, `api/report_contract.py`, `api/spatial_contract.py`, `api/*_store.py`, `api/migrations.py`, `include/controlcore/**`, `bindings/controlcore_py.cpp`, `ui/src/**`.
- Pruebas: `api/tests/**`, `tests/**`, `ui/src/__tests__/**`, `ui/e2e/**`; ejecución vigente y resultados en `CC-ROB-02-matriz-validacion.md`.
