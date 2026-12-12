# Discrepancias y vacíos bibliográficos

**Fecha:** 2026-12-07 · **Actualización:** 2026-12-12 (CC-IVV-00.1) · **Intervención:** IV-E · **Base:** `5e92585` · **Estado:** 108 A, 0 B, 0 C, 0 D, 11 E, 32 F (151 filas).

## 1. Cierre de las 65 filas pendientes

| Grupo | Filas | Resolución |
| --- | --- | --- |
| Definiciones formales | F14, D02, T01, H05, A08, U01 | Exposición/unión, RMS, ARX/OLS, disponibilidad/MTBF, envolvente multieje y geometría afín; demostraciones en CONSOLIDATION §1. |
| Parámetros identificables | F05, M13, D04, A01, A05 | Formulación cerrada; `η`, `Rth`, `Cth`, `μ`, masas y contrapesos son datos a identificar, no valores inventados. |
| Máquinas DC y paso a paso | M03, M04, M09, M12 | Ley de campo/inducido, serie, coenergía del paso a paso y fricción regularizada; CONSOLIDATION §3. |
| Control | C09, C10, C11, C12 | V/f con slip/trim, lazo de campo, ventana SRM e gearing; CONSOLIDATION §4 y §7. |
| Sensores, fallas y puentes | E05, E06, P06, P09 | Filtro/ruido, decodificación Gray, fallas topológicas y media rama multifase; CONSOLIDATION §5. |
| Actuador y bobinado | E04, A07 | Newton con saturación y cinemática `r=v/ω`; CONSOLIDATION §6. |
| Fuentes, cargas y convenciones | P01, P11, E01, E02, F19, F22, F27, F33, F34, A09, V01, V02, X04 | Definiciones de fuente/carga, unidad, intervalo, modo, saturación, ángulo, Euler, aceptación y norma de corriente; CONSOLIDATION §7. |
| Protocolo | X03 | Modbus V1.1b3, funciones 03/16 y excepciones; CONSOLIDATION §9. |
| Contratos de software | P12, E07, E08, E10, N02, C20, D05, H01, H04, H08, H11, U03, X07, X09 | Reclasificadas `F`: no contienen formulación científica contrastable; justificación en CONSOLIDATION §8. |

## 2. Filas que permanecen E

`F24`, `F29`, `F39`, `C13`, `C14`, `C15`, `C17`, `C18`, `E09`, `X08`, `X10`.

Dependen de IEC 61800/61131-3/60848/61508, ISO 13849, PROFINET/DCP o de la parte PROFINET del mapa de proceso. No hay edición y texto accesibles; se excluyen del alcance aceptado y no se declara conformidad. `C14` y `X10` tienen componentes formales, pero la referencia normativa completa sigue inaccesible; se mantienen E por rigor.

## 3. Exclusiones científicas F

Las 32 filas `F` son contratos de software, presentación, datos sintéticos o reglas de selección. Se justifican individualmente en `CONSOLIDATION.md` §8 y en la matriz; no se presentan como fórmulas físicas. No son “aprobadas por limitación”: quedan fuera del alcance científico aceptado.

## 4. Discrepancias D-01 a D-13

Todas quedaron resueltas o documentadas en IV-D.3: compresor isentrópico por defecto, SVM `2/√3`, trapezoidal BLDC continuo, SRM, Butterworth, M/T, cobertura formal, aceptación simple, anti-windup vectorial, convenciones, térmica, chopper y formato propio de integridad. El detalle está en `CONTRAST.md` §4 y `CONSOLIDATION.md`.

## 5. Impedimentos residuales

- **Normativo:** las 11 filas `E`; sin edición/texto no hay aceptación de conformidad.
- **Datos:** mapas SRM, coeficientes térmicos/pérdidas, masas y `μ` requieren fabricante o ensayo.
- **Experimental:** no se ejecutaron ensayos físicos; las pruebas son virtuales en macOS.
- **Hardware/contrato:** escala de perfil, instante ADC, `move_master_to` y fixtures requieren decisiones de placa o contrato.
- **Presentación:** las filas `F` de UI/exportación no tienen formulación científica.

## 6. Dictamen

makeAutomatic aceptó condicionalmente las 108 filas `A` el 2026-12-07. Las 11 `E` impiden el cierre pleno; las 32 `F` quedan fuera del alcance científico. Dictamen en `docs/05-validacion/ACEPTACION_FUNDAMENTO_IV.md`; la auditoría del Fundamento V está en `docs/05-validacion/auditoria-fundamento-v.md` y permanece abierta. No se declara conformidad normativa ni validación experimental.

## 7. Actualización CC-IVV-00.1 (2026-12-12)

- `M-NOCEDAL` y `M-CANUDAS-FRICTION`: DOI y metadatos verificados; texto no consultado. No sustentan aún una cita de sección/ecuación.
- `M-GOLUB`: ISBN, editorial y año verificados; Crossref solo indexa a Golub, no a Van Loan. La autoría de Van Loan queda pendiente de cotejo y el texto no se consultó.
- `MODELICA-SPEC`: versión 3.7 y URL verificadas; texto no consultado.
- `TOOL-*`: documentación de comparadores; no son fuentes científicas ni ecuaciones del producto. No se incorporan al producto.
- No se adquirieron documentos ni licencias. La autorización no equivale a consulta ni a conformidad.
