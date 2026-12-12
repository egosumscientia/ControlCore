# Documentación de comparadores `TOOL-*`

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Estado:** Categoría autorizada por makeAutomatic para CC-IVV; no son fuentes de ecuaciones del producto

**Fecha:** 2026-12-12

---

## 1. Regla

Las entradas `TOOL-*` registran la documentación oficial de una herramienta de
validación. Sirven para fijar versión, semántica y límites del comparador. No
sustituyen `AUTHORIZED_SOURCES.md`, no autorizan ecuaciones del producto y no se
incorporan a la cadena de compilación ni a las dependencias del producto.

La autorización de una herramienta no implica que su texto haya sido consultado
ni que sus resultados sean válidos para el hardware real.

## 2. Catálogo

| ID | Documento | Versión | Licencia | Uso previsto | Verificación |
| --- | --- | --- | --- | --- | --- |
| `TOOL-MOTULATOR` | motulator documentation and source | 0.30.0 | MIT | PMSM, SyRM, inducción, FOC, V/Hz, observadores | PyPI y repositorio oficial, 2026-12-12 |
| `TOOL-SCIPY` | SciPy documentation | 1.18.1 | BSD-3-Clause | ODE, optimización, interpolación, estadística, señal | PyPI, 2026-12-12 |
| `TOOL-MPMATH` | mpmath documentation | 1.4.1 | BSD-3-Clause | Precisión arbitraria y valores de referencia | PyPI, 2026-12-12 |
| `TOOL-PYCONTROL` | Python Control Systems Library documentation | 0.10.2 | BSD-3-Clause | LTI, márgenes, discretización | PyPI, 2026-12-12 |
| `TOOL-OCTAVE-CONTROL` | Octave control package documentation | 3.5.0 | GPLv3+ | CACSD independiente | Octave Forge, 2026-12-12 |
| `TOOL-NGSPICE` | ngspice manual | 47 | GPL-3.0-or-later | Circuitos, conmutación, energía | Instalación local, 2026-12-12 |
| `TOOL-OPENMODELICA` | OpenModelica user guide | 1.27.2 (a fijar) | AGPL-3.0 / OSMC-PL | Modelos multifísicos | Releases oficiales, 2026-12-12 |
| `TOOL-MSL` | Modelica Standard Library documentation | Edición a fijar | BSD-3-Clause | Máquinas, mecánica, térmica, electrónica | Repositorio oficial, 2026-12-12 |
| `TOOL-PYMODBUS` | pymodbus documentation | 3.16.3 | BSD-3-Clause | Interoperabilidad Modbus | PyPI, 2026-12-12 |
| `TOOL-OPEN62541` | open62541 documentation | A fijar | MPL-2.0 | Interoperabilidad OPC UA | Repositorio oficial, 2026-12-12 |

## 3. Independencia y límites

- Las herramientas se usan en un entorno aislado `.venv-ivv` o en prefijos
  locales; no se incorporan al producto.
- Las licencias copyleft (Octave, ngspice, OpenModelica) se usan de forma
  standalone y no se enlazan con el producto.
- `TOOL-*` no acredita validación experimental, HIL, EMC, térmica ni seguridad
  funcional.
- La versión definitiva y el hash se registran en `entorno.json` al inicio de
  CC-IVV-01.

## 4. Fuentes consultadas

- PyPI: `https://pypi.org/pypi/<paquete>/json`.
- motulator: `https://github.com/Aalto-Electric-Drives/motulator`.
- OpenModelica: `https://github.com/OpenModelica/OpenModelica/releases`.
- Modelica Standard Library: `https://github.com/modelica/ModelicaStandardLibrary`.
- Octave control: `https://octave.sourceforge.io/control/`.
- open62541: `https://github.com/open62541/open62541`.
- Verificación local: `octave --version`, `ngspice --version`, `brew info`.
