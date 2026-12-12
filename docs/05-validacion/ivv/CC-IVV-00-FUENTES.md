# CC-IVV-00 — Fuentes adicionales incorporadas

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Registro de fuentes y documentación de comparadores

**Versión:** 0.2

**Revisión:** CC-IVV-00.1 (2026-12-12) — Fuentes revisadas: cuatro incorporaciones autorizadas y categoría TOOL-*.

**Línea base de revisión:** `c9e9f312d2b2ef53e5954a5ee20c8a4f7132fc1c`

**Estado:** Incorporadas por makeAutomatic el 2026-12-12; no consultadas

**Línea base original:** `ed7a8f94ded0958bf9d51d5b02cba12321f6351f`

**Fecha:** 2026-12-12

---

## 1. Regla

Este documento registra las fuentes y documentaciones que makeAutomatic autorizó
para la campaña el 2026-12-12. La autorización no implica que el texto haya sido
consultado ni que sustente una ecuación de ControlCore. Ninguna se ha usado para
formular, corregir o validar una ecuación. Las fichas están en
`docs/scientific/source_cards/` y la categoría `TOOL-*` en
`docs/scientific/TOOL_SOURCES.md`.

La distinción es obligatoria:

1. **Autorización nueva:** obra o documento que no está en el catálogo.
2. **Consulta de fuente ya autorizada:** obra que ya está en el catálogo pero
   cuyo texto no se ha consultado o cuya edición no se ha fijado.
3. **Documentación de comparador:** manual o documentación de una herramienta;
   no es fuente de ecuaciones del producto.

## 2. Fuentes nuevas incorporadas

| ID | Referencia | Tipo | Edición / año | Identificador | Licencia / acceso | Motivo | Estado de verificación |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `M-NOCEDAL` | Jorge Nocedal y Stephen J. Wright, *Numerical Optimization* | libro | 2.ª ed. 2006 | DOI 10.1007/978-0-387-40065-5 | obra comercial; sin texto; copyright Springer | MTPA, límites de corriente/tensión, KKT, optimización restringida | DOI y metadatos verificados en Crossref 2026-12-12; texto no consultado |
| `M-CANUDAS-FRICTION` | C. Canudas de Wit, H. Olsson, K. J. Åström y P. Lischinsky, «A new model for control of systems with friction» | artículo | IEEE TAC 40(3):419–425, 1995 | DOI 10.1109/9.376053 | obra comercial; sin texto; copyright IEEE | Fricción, stiction y transición a velocidad cero; la implementación actual usa `tanh` | DOI y metadatos verificados en Crossref 2026-12-12; texto no consultado |
| `M-GOLUB` | Gene H. Golub y Charles F. Van Loan, *Matrix Computations* | libro | 4.ª ed. 2013 | ISBN pendiente de cotejo | obra comercial; sin texto; copyright Johns Hopkins | Condicionamiento, mínimos cuadrados, estabilidad numérica | Metadatos editoriales declarados; ISBN y edición pendientes de cotejo |
| `MODELICA-SPEC` | Modelica Association, *Modelica Language Specification* | especificación | 3.7, 2026 | URL oficial `specification.modelica.org` | acceso abierto; copyright Modelica Association | Semántica del comparador OpenModelica y de la MSL | Versión 3.7 identificada en el sitio oficial 2026-12-12; texto a consultar |

## 3. Normas ya autorizadas que requieren edición y texto

Estas familias ya figuran en `AUTHORIZED_SOURCES.md`; no se solicita una
autorización nueva. Se propone registrar la edición, la parte aplicable y el
acceso al texto antes de usar cualquier cláusula.

| Fuente | Parte / edición propuesta | Uso previsto | Estado |
| --- | --- | --- | --- |
| `ST-IEC60034` | IEC 60034-2-1, métodos de pérdidas y eficiencia | Pérdidas y eficiencia; no se declara conformidad | Edición y texto pendientes |
| `ST-IEC61800` | IEC 61800-9-2, eficiencia energética de accionamientos | Eficiencia; solo si se declara | Edición y texto pendientes |
| `ST-PROFINET` | Especificación PROFINET | F39 y X10; no se declara conformidad | Edición y texto pendientes |
| `ST-IEC61508` | IEC 61508 | Solo si se pretende una afirmación de seguridad funcional | Edición y texto pendientes |
| `ST-ISO13849` | ISO 13849 | Solo si se pretende una afirmación de seguridad de máquina | Edición y texto pendientes |

## 4. Documentación de comparadores incorporada

Estos documentos no son fuentes de ecuaciones del producto. Se registran para
fijar la versión, la semántica y las limitaciones del comparador. Su uso requiere
aprobación como documentación de validación.

| ID | Documento | Versión | Licencia | Uso |
| --- | --- | --- | --- | --- |
| `TOOL-MOTULATOR` | motulator documentation and source | 0.30.0 | MIT | PMSM, SyRM, inducción, FOC, V/Hz, observadores |
| `TOOL-SCIPY` | SciPy documentation | 1.18.1 | BSD-3-Clause | ODE, optimización, interpolación, estadística, señal |
| `TOOL-MPMATH` | mpmath documentation | 1.4.1 | BSD-3-Clause | Precisión arbitraria y valores de referencia |
| `TOOL-PYCONTROL` | Python Control Systems Library documentation | 0.10.2 | BSD-3-Clause | LTI, márgenes, discretización |
| `TOOL-OCTAVE-CONTROL` | Octave control package documentation | 3.5.0 | GPLv3+ | CACSD independiente |
| `TOOL-NGSPICE` | ngspice manual | 47 | GPL-3.0-or-later | Circuitos, conmutación, energía |
| `TOOL-OPENMODELICA` | OpenModelica user guide | 1.27.2 (a fijar) | AGPL-3.0 / OSMC-PL | Modelos multifísicos |
| `TOOL-MSL` | Modelica Standard Library documentation | edición a fijar | BSD-3-Clause | Máquinas, mecánica, térmica, electrónica |
| `TOOL-PYMODBUS` | pymodbus documentation | 3.16.3 | BSD-3-Clause | Interoperabilidad Modbus |
| `TOOL-OPEN62541` | open62541 documentation | a fijar | MPL-2.0 | Interoperabilidad OPC UA |

## 5. Fuentes ya autorizadas que requieren consulta

No se propone autorizarlas de nuevo; ya están en el catálogo. Se propone
consultar su texto o fijar su edición para cerrar las filas que lo necesiten.

| Fuente | Uso previsto | Estado actual |
| --- | --- | --- |
| `M-HAIRER1`, `M-HAIRER2` | Métodos para EDO rígidas y análisis de estabilidad | Metadatos; texto no consultado |
| `M-FNC` | RK4, interpolación, OLS, convergencia | Consultada en secciones; se reutiliza |
| `M-DLMF` | Funciones especiales, `log cosh`, estabilidad numérica | Consultada en secciones; se reutiliza |
| `EM-KRAUSE` | Modelos de máquinas eléctricas | Metadatos; texto no consultado |
| `EM-CHAPMAN` | Modelos de máquinas eléctricas | Metadatos; texto no consultado |
| `EM-KRISHNAN-PMSM`, `EM-KRISHNAN-SRM` | PMSM, BLDC y SRM | Metadatos; texto no consultado |
| `PE-ERICKSON`, `PE-MOHAN`, `PE-BOSE` | Electrónica de potencia y accionamientos | Metadatos; texto no consultado |
| `CT-OGATA`, `CT-FRANKLIN`, `CT-LJUNG`, `CT-ASTROM-HAGGLUND`, `CT-KHALIL` | Control, identificación, estabilidad | Metadatos; texto no consultado |
| `ME-BUDYNAS` | Diseño mecánico, fricción, cargas | Metadatos; texto no consultado |
| `TH-BERGMAN`, `TH-CENGEL` | Térmica y transferencia de calor | Metadatos; texto no consultado |
| `SP-OPPENHEIM`, `SP-PROAKIS`, `SP-LYONS` | Muestreo, filtros, espectros | Metadatos; texto no consultado |
| `MT-JCGM101` | Monte Carlo e incertidumbre | Metadatos; contenido no consultado |
| `MT-JCGM200` | Vocabulario metrológico | Metadatos; contenido no consultado |
| `TC-IEEE754` | Aritmética de punto flotante | Metadatos; texto no accesible |

## 6. Normas que no se solicitan

No se solicita autorización para declarar conformidad IEC/ISO/IEEE. Las partes
IEC 60034-2-1 e IEC 61800-9-2 y las familias `ST-PROFINET`, `ST-IEC61508` y
`ST-ISO13849` solo se proponen como condiciones para futuras afirmaciones
específicas; su ausencia no se suple con conocimiento interno ni con literatura
genérica.

## 7. Lo que no se propone

- No se proponen fuentes para sustituir una norma sin edición y texto.
- No se proponen artículos de resultados experimentales como si fueran datos de
  fabricante.
- No se proponen herramientas propietarias de pago.
- No se propone incorporar código copyleft al producto.
- No se propone usar MQTT como capacidad implementada: no lo está.

## 8. Decisión registrada

makeAutomatic autorizó el 2026-12-12:

1. La incorporación de `M-NOCEDAL`, `M-CANUDAS-FRICTION`, `M-GOLUB` y
   `MODELICA-SPEC`, previa verificación bibliográfica.
2. La categoría `TOOL-*` para documentación de comparadores.
3. La consulta legítima de las fuentes ya catalogadas que se indican.

No se autorizó adquirir documentos ni licencias. Las normas sin edición y texto
siguen bloqueadas. La autorización no equivale a consulta ni a conformidad.
