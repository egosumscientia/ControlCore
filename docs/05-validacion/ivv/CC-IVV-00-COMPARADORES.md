# CC-IVV-00 — Comparadores computacionales independientes

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Verificación de herramientas y matriz de comparadores

**Versión:** 0.2

**Revisión:** CC-IVV-00.1 (2026-12-12) — Comparadores revisados: ejes N/I/M, E3-C y estado TOOL-*.

**Línea base de revisión:** `c9e9f312d2b2ef53e5954a5ee20c8a4f7132fc1c`

**Estado:** Completado documentalmente — pendiente de aprobación

**Línea base original:** `ed7a8f94ded0958bf9d51d5b02cba12321f6351f`

**Fecha de verificación:** 2026-12-12

---

## 1. Criterio

Una herramienta se admite como comparador si:

1. Es independiente de ControlCore en código, lenguaje o formulación.
2. Su licencia permite el uso previsto sin incorporación al producto.
3. Su versión puede fijarse y reproducirse.
4. Su dominio cubre la capacidad contrastada.
5. Su documentación oficial está disponible y registrada.
6. No se usa como sustituto de una norma sin edición y texto.

La verificación de versión y licencia se realizó contra registros oficiales
(PyPI, GitHub, sitios de los proyectos y paquetes locales). La autorización
científica de nuevas fuentes corresponde a makeAutomatic; este documento solo
propone.

Una ejecución del comparador produce evidencia **E3-C** (contraste computacional
externo). La ejecución del simulador propio produce **E3-S** (simulación
interna). Ninguna de las dos es E4/E5 ni validación experimental.

## 2. Herramientas verificadas

| Herramienta | Versión verificada | Licencia | Estado local | Papel | Limitaciones |
| --- | --- | --- | --- | --- | --- |
| **motulator** (Aalto University) | 0.30.0 (PyPI) | MIT | No instalada | Referencia para PMSM, SyRM, inducción, FOC, V/Hz, observadores | No cubre DC, BLDC, paso a paso ni SRM; sus modelos no son datos de fabricante. |
| **OpenModelica** | v1.27.2 identificada en releases; versión a fijar | AGPL-3.0 o OSMC-PL según componente | No instalada | Modelos multifísicos: máquinas, mecánica, térmica, electrónica | Copyleft; uso aislado y standalone; no se incorpora al producto. |
| **Modelica Standard Library** | Edición a fijar con OpenModelica | BSD-3-Clause | No instalada | Bibliotecas de máquinas, mecánica, térmica y electrónica | La versión debe coincidir con la de OpenModelica. |
| **Python Control Systems Library** | 0.10.2 (PyPI) | BSD-3-Clause | No instalada | LTI, márgenes, discretización, respuesta temporal | No cubre saturación, conmutación ni no linealidad. |
| **GNU Octave** | 11.3.0 (local) | GPL-3.0-or-later | Instalada | Cálculo numérico y control independiente | Copyleft; uso standalone. |
| **Octave control package** | 3.5.0 (Octave Forge, 2023-02-04) | GPLv3+ | No instalada (`pkg list` vacío) | CACSD, márgenes, discretización | Debe instalarse en un prefijo aislado; no se incorpora. |
| **ngspice** | 47 (local; KLU) | GPL-3.0-or-later | Instalada | Circuitos conmutados, rectificadores, puentes, chopper | Modelos de dispositivo ideales; no sustituye caracterización de semiconductor. |
| **SciPy** | 1.18.1 (PyPI) | BSD-3-Clause | No instalada | ODE, optimización, interpolación, estadística, señal | Requiere Python ≥3.12; ruedas para 3.15 a verificar. |
| **mpmath** | 1.4.1 (PyPI) | BSD-3-Clause | No instalada | Precisión arbitraria y valores de referencia | No es un modelo físico. |
| **pymodbus** | 3.16.3 (PyPI) | BSD-3-Clause | No instalada | Interoperabilidad Modbus RTU/TCP | Comparador de protocolo, no de física. |
| **open62541** | Versión a fijar | MPL-2.0 | No instalada | Interoperabilidad OPC UA | Comparador de protocolo; no cubre perfiles de seguridad completos. |
| **PostgreSQL** | 18.7 (usado en la línea base) | PostgreSQL License | Instalado en el entorno de pruebas | Persistencia, transacciones, SQL independiente | No es independiente del producto que lo usa; se emplea con clientes y fallos externos. |
| **Playwright** | Versión del repositorio | Apache-2.0 | Instalado en el proyecto | UI, accesibilidad y regresión | No es comparador científico; verifica contrato y comportamiento observable. |

### 2.1. Verificación local

| Comprobación | Resultado |
| --- | --- |
| `octave --version` | GNU Octave 11.3.0, aarch64-apple-darwin27.0.0 |
| `octave --eval "pkg list"` | Sin paquetes instalados |
| `ngspice --version` | ngspice-47, compilado con KLU |
| Python local | 3.15.3, arm64 |
| SciPy / mpmath / control | No instalados |
| motulator / OpenModelica | No instalados |
| Hardware | Mac14,3, Apple M2, 8 GiB RAM, macOS 27.2.1 |

La instalación se realizará en un entorno aislado `.venv-ivv` y en prefijos
locales, sin modificar las dependencias del producto. Las versiones se fijarán
con un lockfile y se registrará su hash.

### 2.2. Compatibilidad

| Herramienta | Requisito declarado | Entorno local | Estado |
| --- | --- | --- | --- |
| SciPy 1.18.1 | Python ≥3.12 | Python 3.15.3 arm64 | Compatible; rueda para 3.15 a verificar |
| mpmath 1.4.1 | Python ≥3.9 | Python 3.15.3 | Compatible |
| python-control 0.10.2 | Python ≥3.10 | Python 3.15.3 | Compatible |
| motulator 0.30.0 | Python ≥3.12 | Python 3.15.3 | Compatible |
| pymodbus 3.16.3 | Python ≥3.10 | Python 3.15.3 | Compatible |
| Octave control 3.5.0 | Octave ≥4.0 | Octave 11.3.0 | Compatible; paquete no instalado |
| ngspice 47 | Standalone | macOS arm64 | Instalado |
| OpenModelica 1.27.2 | Standalone macOS | macOS 27.2.1 arm64 | Instalación a verificar |
| open62541 | C/CMake standalone | macOS arm64 | Versión a fijar |

La compatibilidad declarada no se presenta como instalación verificada. La
prueba de instalación y el hash se registran en `entorno.json` al inicio de
CC-IVV-01.

## 3. Herramientas adicionales y estado

Las siguientes herramientas no estaban en la lista inicial del programa. Se
registran como comparadores de protocolo o de contrato, no como fuentes
científicas. pymodbus y open62541 están autorizados como `TOOL-*`; el resto
sigue propuesto y requiere autorización.

| Herramienta | Versión | Licencia | Motivo | Estado |
| --- | --- | --- | --- | --- |
| pymodbus | 3.16.3 | BSD-3-Clause | Interoperabilidad Modbus independiente | Autorizada `TOOL-*` |
| open62541 | A fijar | MPL-2.0 | Interoperabilidad OPC UA independiente | Autorizada `TOOL-*` |
| Eclipse Mosquitto | A fijar | A verificar | MQTT no está implementado; no se propone su uso | No aplica |
| Wireshark/tshark | A fijar | GPL-2.0 | Captura y disección de tramas | Propuesta condicional |
| Shapely | A fijar | BSD-3-Clause | Geometría computacional independiente | Propuesta condicional |
| SymPy | A fijar | BSD-3-Clause | Derivación simbólica independiente | Propuesta condicional |

No se incorporan herramientas redundantes: SciPy y Octave se usan con papeles
distintos; python-control y Octave control se solapan solo en un subconjunto de
contraste. La documentación `TOOL-*` está en
`docs/scientific/TOOL_SOURCES.md`.

## 4. Matriz capacidad → comparador

| Dominio | Comparador primario | Comparador secundario | Qué contrasta | Qué no contrasta |
| --- | --- | --- | --- | --- |
| SIM/NUM | SciPy `solve_ivp` | Octave `ode45`/`lsode`; mpmath | Orden, convergencia, error, interpolación, precisión | Tiempo real, WCET, hardware |
| MOD DC | OpenModelica MSL | SciPy (implementación alternativa) | Régimen, transitorio, campo, saturación | Datos de fabricante, térmica real |
| MOD BLDC | SciPy (formulación alterna) | OpenModelica | FEM trapezoidal, par, conmutación | FEM real, saturación |
| MOD PMSM | motulator | OpenModelica | dq, par, FOC, saturación opcional | Datos de fabricante, temperaturas |
| MOD inducción | motulator | OpenModelica | Flujos, par, deslizamiento, V/f | Efecto piel, saturación de fuga |
| MOD síncrona | OpenModelica MSL | SciPy | Campo, dq, par | Amortiguadores, saturación |
| MOD paso a paso | SciPy | OpenModelica | Inductancia, detent, microstepping | Mapa real, fricción exacta |
| MOD SRM | SciPy | OpenModelica | Coenergía, par, saturación, mapa tabulado | Mapa de fabricante, validación experimental |
| POW | ngspice | OpenModelica | Conmutación, rizado, dead time, energía | Semiconductores reales, EMC |
| MEC | OpenModelica | SciPy | Inercia, cargas, fricción, multieje | Stiction exacta, datos de máquina |
| THM | OpenModelica | SciPy | Red RC, pérdidas, elevación térmica | Termometría, refrigeración real |
| CTL | python-control | Octave control | Márgenes, estabilidad, respuesta | Saturación, no linealidad, hardware |
| CTL AC | motulator | OpenModelica | FOC, V/Hz, desacoplo, observadores | Control propio de ControlCore; no se importa |
| MTPA/OPT | SciPy `optimize` | mpmath | KKT, límites, óptimo | Restricciones no modeladas |
| PRT | Invariantes y fallas | — | Umbrales, prioridad, reset, watchdog | Norma, seguridad funcional, hardware |
| SEN | SciPy | mpmath | Cuantización, filtro, ruido, incertidumbre | Calibración experimental |
| FW | Pruebas host | — | Scan, HAL, persistencia, watchdog | WCET, jitter, HIL real |
| COM | pymodbus | open62541 / captura | Tramas, CRC, interoperabilidad | PROFINET completo, EMC |
| INF | PostgreSQL + fallos | — | Transacciones, integridad, recuperación | Fallo físico, AWS, seguridad formal |
| ENG | SciPy / Octave | python-control / motulator | Dimensionamiento, aplicaciones, sintonización | Datos de fabricante, normas |
| REP | SciPy | PostgreSQL | Estadísticos, energía, cobertura | Semántica de negocio no declarada |
| SPA | Geometría analítica | Octave / Python | Canonicalización, transformaciones, rutas | Seguridad de máquina, distancias normativas |
| UI | Playwright | — | Contrato, accesibilidad, regresión | Fidelidad visual absoluta |
| QLT | Benchmarks | — | Determinismo, tiempo, memoria, integridad | Producción industrial |

## 5. Independencia efectiva

La independencia se declara en tres ejes: **N** numérica, **I** de
implementación y **M** de modelo físico. La definición completa está en
[`CC-IVV-00-PROTOCOLO.md`](CC-IVV-00-PROTOCOLO.md) §4.2.

| Comparador | N | I | M | Justificación | Riesgo residual |
| --- | --- | --- | --- | --- | --- |
| motulator | N2 | I2 | M1 | Implementación Python independiente de Aalto; formulación y solver propios | Comparte literatura de máquinas eléctricas; no es un oráculo experimental. |
| OpenModelica/MSL | N2 | I2 | M1 | Compilador y bibliotecas independientes; formulación acausal | Las ecuaciones estándar pueden coincidir con la literatura de ControlCore. |
| ngspice | N2 | I2 | M1 | Simulador SPICE independiente; formulación nodal | Modelos ideales; no representa dispositivos reales. |
| SciPy | N2 | I2 | — | Algoritmos numéricos independientes | No conoce la física del producto; el modelo lo aporta el experimento. |
| mpmath | N2 | I2 | — | Aritmética arbitraria independiente | Solo calcula; no modela. |
| python-control | N2 | I2 | M0/M1 | Biblioteca LTI independiente | Comparte teoría clásica de control. |
| Octave control | N1 | I2 | M0 | Implementación CACSD independiente | Paquete no instalado; versión 3.5.0 de 2023. |
| pymodbus | — | I2 | M0 | Pila Modbus independiente | No cubre todas las particularidades del dispositivo. |
| open62541 | — | I2 | M0 | Pila OPC UA independiente | Perfiles de seguridad y certificados a configurar. |
| PostgreSQL | N0 | I0 | M0 | Es la plataforma del producto | No se usa como comparador de sí misma; se usan clientes, SQL y fallos externos. |

Regla: el contraste computacional mínimo es **N1 + I1 + M1**. Se prefiere
**N2 + I2 + M2**. I0 está prohibido. Una diferencia solo numérica no se presenta
como independencia de implementación ni de modelo. La validación experimental
exige M2 y E4/E5/E6.

## 6. Brechas de comparación

| Brecha | Consecuencia | Clasificación |
| --- | --- | --- |
| PROTECCIONES y seguridad funcional | No hay comparador científico externo; se usan invariantes y fallas | Informativo / bloqueado para norma |
| PROFINET completo | Sin pila independiente autorizada y sin edición de la especificación | Bloqueado |
| HIL, WCET y jitter | No hay hardware ni instrumentación | Bloqueado E4 |
| Térmica y EMC | No hay banco físico | Bloqueado E5 |
| Datos de fabricante | No hay hojas de datos ni mapas reales | Bloqueado/condicional |
| SFC/GRAFCET normativo | IEC 60848/61131-3 sin edición y texto | Bloqueado E |
| Seguridad de máquina | Sin evaluación de riesgos ni mediciones | No aplicable a cómputo |
| UI visual | Playwright no mide percepción ni accesibilidad completa | Informativo |

## 7. Plan de instalación y fijación

1. Crear `.venv-ivv` con Python 3.15.3.
2. Instalar SciPy 1.18.1, mpmath 1.4.1, python-control 0.10.2 y motulator
   0.30.0 con versiones exactas; registrar `pip freeze` y hash.
3. Instalar el paquete Octave control 3.5.0 en un prefijo local; verificar
   `pkg list`.
4. Instalar OpenModelica v1.27.2 y fijar la versión de MSL; verificar que la
   licencia AGPL/OSMC-PL se usa solo de forma standalone.
5. Verificar ngspice 47 y Octave 11.3.0 locales; registrar compilación y
   bibliotecas.
6. Instalar pymodbus 3.16.3 y open62541 en el entorno de validación; no
   incorporarlos al producto.
7. Registrar en `entorno.json` versión, licencia, URL, hash y comando de
   verificación de cada herramienta.
8. Repetir la verificación al inicio de cada oleada; cualquier cambio invalida
   la reproducibilidad.

## 8. Conclusión

Las herramientas candidatas cubren los dominios científicos principales, pero no
sustituyen la validación experimental ni la conformidad normativa. La combinación
propuesta evita dependencias redundantes y mantiene la independencia respecto del
producto. Las brechas de protección, PROFINET, HIL, térmica, EMC y datos de
fabricante quedan declaradas y condicionan el dictamen.

## 9. Registro de verificación

| Herramienta | Fuente consultada | Fecha |
| --- | --- | --- |
| SciPy, mpmath, python-control, motulator, pymodbus | `https://pypi.org/pypi/<paquete>/json` | 2026-12-12 |
| motulator | `https://github.com/Aalto-Electric-Drives/motulator` | 2026-12-12 |
| OpenModelica | `https://github.com/OpenModelica/OpenModelica/releases` | 2026-12-12 |
| Modelica Standard Library | `https://github.com/modelica/ModelicaStandardLibrary` | 2026-12-12 |
| Octave control | `https://octave.sourceforge.io/control/` | 2026-12-12 |
| open62541 | `https://github.com/open62541/open62541` | 2026-12-12 |
| Octave, ngspice | `octave --version`, `ngspice --version`, `brew info` | 2026-12-12 |

Las versiones y licencias pueden cambiar. La fijación definitiva se realiza en
`entorno.json` al inicio de CC-IVV-01.
