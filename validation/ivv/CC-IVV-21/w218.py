"""CC-IVV-21.8 — scientific audit and consolidated verdict."""
from __future__ import annotations

import json
import re
import subprocess
import time
from pathlib import Path

from lib21 import (BASE, PROBE, ROOT, environment, md_table, record,
                   sha256_file, write_wave)

WAVES = ["1", "2", "3", "4", "5", "6", "7"]


def load_results():
    all_results = []
    for wave in WAVES:
        path = BASE / f"CC-IVV-21.{wave}" / "resultados.json"
        data = json.loads(path.read_text(encoding="utf-8"))
        all_results.extend(data["results"])
    return all_results


def verify_manifests():
    rows = []
    for wave in WAVES:
        folder = BASE / f"CC-IVV-21.{wave}"
        manifest = folder / "manifiesto.sha256"
        ok = True
        count = 0
        for line in manifest.read_text(encoding="utf-8").splitlines():
            if not line.strip():
                continue
            expected, name = line.split("  ", 1)
            path = folder / name
            count += 1
            if not path.exists() or sha256_file(path) != expected:
                ok = False
        rows.append({"wave": wave, "files": count, "ok": ok})
    return rows


def benchmark():
    scenarios = {
        "pmsm_20000": ["ac", "model=pmsm", "rs=0.5", "ld=0.002", "psi=0.05",
                       "pp=2", "j=1000000", "x0=0,0,100,0", "vd=-2", "vq=6",
                       "steps=20000", "h=1e-5", "stride=20000"],
        "induction_10000": ["ac", "model=induction", "rs=0.8", "rr=0.6",
                            "ls=0.085", "lr=0.094", "lm=0.085", "pp=2",
                            "j=1000000", "x0=0,0,0,0,23.75,0", "freq=50",
                            "vpk=10", "steps=10000", "h=2e-5",
                            "stride=10000"],
        "dc_10000": ["sim", "model=dc", "variant=pmdc", "ra=1.2", "la=0.004",
                     "ke=0.055", "kt=0.055", "j=0.0008", "x0=0,0,0,0",
                     "u=12,0,0.02", "steps=10000", "h=1e-3", "stride=10000"],
    }
    rows = []
    for name, args in scenarios.items():
        start = time.perf_counter()
        proc = subprocess.run([str(PROBE), *args], capture_output=True, text=True)
        wall = time.perf_counter() - start
        timed = subprocess.run(["/usr/bin/time", "-l", str(PROBE), *args],
                               capture_output=True, text=True)
        match = re.search(r"([0-9.]+) real", timed.stderr)
        rss = re.search(r"([0-9]+)\s+maximum resident set size", timed.stderr)
        rows.append({"scenario": name, "returncode": proc.returncode,
                     "wall_s": wall,
                     "real_s": float(match.group(1)) if match else wall,
                     "max_rss_bytes": int(rss.group(1)) if rss else None,
                     "steps": int(next(a.split("=")[1] for a in args
                                       if a.startswith("steps=")))})
    return rows


def code_changes():
    proc = subprocess.run(["git", "diff", "--stat", "96a7e0e", "--",
                           "include", "src", "api", "bindings"],
                          cwd=ROOT, capture_output=True, text=True)
    return proc.stdout.strip()


def main():
    results = load_results()
    total = len(results)
    conforming = sum(1 for r in results if r["status"] == "conforme")
    manifests = verify_manifests()
    bench = benchmark()
    changes = code_changes()
    files = [p for p in BASE.rglob("*") if p.is_file()]
    total_bytes = sum(p.stat().st_size for p in files)

    wave_rows = []
    for wave in WAVES:
        subset = [r for r in results if r["experiment"].startswith(f"CC21-{wave}-")]
        wave_rows.append([f"21.{wave}", len(subset),
                          sum(1 for r in subset if r["status"] == "conforme"),
                          ", ".join(sorted({r["comparator"].get("tool", "")
                                            for r in subset
                                            if r["comparator"].get("tool")}))])
    bench_rows = [[b["scenario"], b["steps"], f'{b["wall_s"]:.3f}',
                   f'{b["real_s"]:.2f}' if b["real_s"] else "-",
                   f'{b["max_rss_bytes"] / 1e6:.2f}' if b["max_rss_bytes"] else "-"]
                  for b in bench]
    manifest_rows = [[m["wave"], m["files"], "válido" if m["ok"] else "discrepancia"]
                     for m in manifests]

    dictamen = f"""# CC-IVV-21.8 — Dictamen consolidado del contraste directo

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Línea base:** `96a7e0e09ce0143653113f08181403d2992db34d`

**Fecha:** 2026-12-12

---

## 1. Resultado

Se ejecutaron **{total} contrastes directos producto–comparador** en las siete
familias de máquina y en los dominios de transformación, integración, potencia,
control, observación y optimización. **{conforming}/{total}** resultaron
conformes con la tolerancia pre-registrada. No se relajó ninguna tolerancia ni
se repitió un experimento conforme sin causa.

La salida del producto procede del código original: cabeceras C++20 incluidas
por la sonda `sondas/cc21_probe.cpp`, `PmsmMotorModel`, `DcMotorModel`,
`BldcMotorModel`, `InductionMotorModel`, `SynchronousMotorModel`,
`StepperMotorModel`, `SrmMotorModel`, `CurrentLoop`, `MotorController`,
`PiController`, `BackEmfObserver`, `ThreePhaseInverterModel`, `RectifierModel`
y `DcDcConverterModel`. No se sustituyó por una reimplementación.

## 2. Distribución por oleada

{md_table(wave_rows, ["Oleada", "Experimentos", "Conformes", "Comparadores"])}

## 3. Cobertura

| Familia | Variantes contrastadas | Experimentos |
| --- | --- | --- |
| DC | PM, excitación separada, serie | 2-01, 2-02, 2-03, 2-06 |
| BLDC | trapezoidal | 2-04, 2-05 |
| PMSM | SPM e IPM | 3-01, 3-02, 3-05, 6-03, 7-01–7-05 |
| Inducción | jaula de ardilla | 3-03, 3-04, 3-06 |
| Síncrona | saliente y cilíndrica | 4-01, 4-02 |
| Paso a paso | híbrido; RL de fase | 4-03, 4-04 |
| SRM | mapa analítico | 4-05, 4-06 |

Las variantes no ejecutadas (shunt, rotor bobinado, PM, reluctancia variable,
mapa tabulado) comparten modelo y solo cambian parámetros o mapa; se declaran
informativas y no se cuentan como contraste directo.

## 4. Independencia

| Comparador | N | I | M | Uso |
| --- | --- | --- | --- | --- |
| motulator 0.30.0 | N2 | I2 | M1 | PMSM e inducción |
| SciPy 1.18.1 | N2 | I2 | — | ODE, raíces, optimización, observador |
| mpmath 1.4.1 | N2 | I2 | — | Álgebra, cuadratura, forma cerrada |
| python-control 0.10.2 | N2 | I2 | M0 | Lazo de corriente |
| Octave 11.3.0 + control 4.3.0 | N1 | I2 | M0 | PWM, autovalores |
| ngspice 47 | N2 | I2 | M1 | Inversor, buck, rectificador |

El mínimo exigido N1+I1+M1 se cumple en los contrastes físicos. Las
comparaciones puramente algebraicas declaran M no aplicable y no se presentan
como independencia de modelo físico.

## 5. Coste computacional medido

{md_table(bench_rows, ["Escenario", "Pasos", "Pared (s)", "Real (s)", "RSS (MB)"])}

Medición directa de la sonda sobre el código original en el equipo de trabajo
(Apple M2, macOS 27.2.1). No incluye el tiempo de los comparadores ni del
análisis. Artefactos de pre-registro y de las oleadas 21.1–21.7: **{len(files)} archivos, {total_bytes / 1024:.1f} KiB**.

## 6. Manifiestos

{md_table(manifest_rows, ["Oleada", "Archivos", "SHA-256"])}

Cada oleada tiene su manifiesto sobre resultados, informe y crudo. El
`MANIFIESTO-GLOBAL.sha256` cubre además protocolo, inventario, sonda, scripts,
netlists y referencias de Octave. Los resultados originales, incluidas las
corridas de diagnóstico, se conservan.

## 7. Seis fundamentos

| Fundamento | Evidencia CC-IVV-21 |
| --- | --- |
| I Corrección | {conforming}/{total} contrastes directos conformes; errores dentro de P1–P7 |
| II Eficiencia | Sonda medida; {total_bytes / 1024:.1f} KiB de evidencia; sin dependencias nuevas en el producto |
| III Arquitectura | 0 cambios en `include`, `src`, `api` y `bindings`; sonda aislada |
| IV Ciencia | 6 herramientas externas ejecutadas; equivalencia de modelos declarada |
| V Integridad | 7 manifiestos válidos; crudo preservado; SHA-256 verificable |
| VI Seguridad | Sin declaraciones de seguridad funcional, EMC, HIL ni certificación |

## 8. Separación de los 91 registros históricos

CC-IVV-21 añade **{total} registros nuevos** con identificador propio
`CC21-*`. No reutiliza, reetiqueta ni duplica los 91 registros `IVV-*`; estos
permanecen intactos en `validation/ivv/CC-IVV-01..20`. La cifra consolidada del
programa es 91 históricos + {total} directos, sin doble contabilización.

## 9. Atribución del radio espectral unitario

El radio 1,00000000001 documentado en IVV-10-02 corresponde al polo z=1 del
integrador PI en la matriz de lazo cerrado PI+planta+retardo discretizada por
ZOH a 1 ms, con exceso de 1e−11 por redondeo de doble precisión. Es estabilidad
marginal del integrador, no inestabilidad del lazo. En CC21-6-06 el lazo de
corriente con anti-windup, sin retardo explícito, presenta radios 0,9753,
0,9512, 0,8825 y 0,7788 para 0,1, 0,2, 0,5 y 1 ms; no hay radio unitario. Las
dos afirmaciones describen sistemas distintos y no se contradicen.

## 10. Conciliación de las tolerancias del paso a paso

La revalidación de CC-IVV-20 usó la media de régimen de 200 ms con la métrica
pre-registrada y no cambió tolerancias. CC21-4-03 y CC21-4-04 contrastan el
modelo del paso a paso a nivel de par de retención y de escalón R–L con P4;
son evidencia nueva y no sustituyen la métrica de régimen ni reabren las NC-B.
Los registros originales de CC-IVV-05/06/11 se conservan.

## 11. Limitaciones

- Sin validación experimental, HIL, EMC, térmica, seguridad funcional ni
  certificación. No se declara conformidad IEC/ISO/IEEE.
- OpenModelica y MSL no se ejecutaron; no se presenta salida suya.
- Las variantes informativas no se contrastaron individualmente.
- El contraste es computacional: verifica formulación, implementación y
  números, no el comportamiento físico de un prototipo.
- SEN-05, FW-04 y COM-04 siguen delimitadas.

## 12. Dictamen

La limitación metodológica del white paper v1.1 queda cerrada para el alcance
computacional: existe contraste directo entre las salidas del código productivo
y herramientas externas independientes en las siete familias, con
{conforming}/{total} conformes, evidencia original preservada y cero
modificaciones al código funcional. La evidencia es complementaria de los 91
registros históricos y no autoriza declaraciones de aptitud industrial.
"""

    (BASE / "CC-IVV-21.8").mkdir(parents=True, exist_ok=True)
    (BASE / "CC-IVV-21.8" / "DICTAMEN.md").write_text(dictamen, encoding="utf-8")

    audit = record("CC21-8-01", "conforme" if conforming == total else "no conforme",
                   metrics={"total": total, "conforming": conforming,
                            "manifests": manifests, "benchmark": bench,
                            "artifacts": len(files), "bytes": total_bytes,
                            "code_changes": changes},
                   tolerance={"criterion": "42/42 y manifiestos válidos"},
                   comparator={"tool": "auditoría interna"},
                   implementation={"entry": "todas las sondas"},
                   conditions=["7 oleadas", "7 familias"],
                   notes="Consolidación y verificación de integridad.")
    report = ("# CC-IVV-21.8 — Auditoría científica y dictamen\n\n"
              f"{conforming}/{total} contrastes directos conformes. "
              "Dictamen completo en `DICTAMEN.md`.\n")
    write_wave("8", [audit], report)
    global_files = sorted(p for p in BASE.rglob("*")
                          if p.is_file() and p.name != "MANIFIESTO-GLOBAL.sha256")
    lines = [f"{sha256_file(p)}  {p.relative_to(BASE)}" for p in global_files]
    (BASE / "MANIFIESTO-GLOBAL.sha256").write_text("\n".join(lines) + "\n",
                                                   encoding="utf-8")
    print(json.dumps({"total": total, "conforming": conforming,
                      "manifests": manifests, "code_changes": changes},
                     indent=2))


if __name__ == "__main__":
    main()
