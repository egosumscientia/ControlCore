# CC-IVV-21 — Contraste directo producto–comparador

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Línea base:** `96a7e0e09ce0143653113f08181403d2992db34d`

**Estado:** campaña ejecutada; 42/42 contrastes conformes.

---

## Contenido

| Documento | Descripción |
| --- | --- |
| `CC-IVV-21.0-PROTOCOLO.md` | Pre-registro, equivalencia de modelos y tolerancias |
| `CC-IVV-21.0-INVENTARIO.md` | Cobertura de familias, variantes y capacidades |
| `sondas/cc21_probe.cpp` | Sonda aislada que incluye y llama el código original |
| `lib21.py` | Arnés de evidencia y manifiestos |
| `w211.py`–`w217.py` | Guiones reproducibles de cada oleada |
| `CC-IVV-21.1`–`CC-IVV-21.7` | Resultados, informes y crudo por oleada |
| `CC-IVV-21.8/DICTAMEN.md` | Auditoría científica y dictamen consolidado |
| `ngspice/`, `octave/` | Netlists y referencias independientes |
| `MANIFIESTO-GLOBAL.sha256` | SHA-256 de todo el expediente |

## Ejecución

```sh
clang++ -std=c++20 -O2 -I include \
  validation/ivv/CC-IVV-21/sondas/cc21_probe.cpp \
  -o .controlcore/ivv21/cc21_probe
cd validation/ivv/CC-IVV-21
for wave in 1 2 3 4 5 6 7 8; do
  ../../../.controlcore/ivv-venv/bin/python w21${wave}.py
done
```

Las herramientas externas viven en `.controlcore/ivv-venv` y en los binarios
del sistema; no se incorporan al producto.

## Alcance

Contraste computacional de formulación, implementación y números. No es
validación experimental, HIL, EMC, térmica ni certificación. SEN-05, FW-04 y
COM-04 permanecen delimitadas.
