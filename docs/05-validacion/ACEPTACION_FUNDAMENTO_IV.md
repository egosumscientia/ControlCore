# Aceptación del Fundamento IV

**Proyecto:** ControlCore · **Empresa:** makeAutomatic  
**Fecha:** 2026-12-07 · **Base:** `640ad76` · **Intervención:** IV-E / aceptación formal
**Autoridad:** makeAutomatic. Este documento registra su decisión formal y conserva el dictamen técnico de IV-E.

## 0. Decisión de makeAutomatic

**Aceptación formal:** 2026-12-07. makeAutomatic acepta **condicionalmente** el alcance científico del Fundamento IV compuesto por **108 filas A**. La aceptación no es plena: excluye las **32 filas F** por no contener formulación científica y mantiene **11 filas E** bloqueadas por normas inaccesibles.

**Condiciones:** (1) no declarar aptitud industrial, certificación, PL/SIL ni conformidad normativa; (2) identificar parámetros de fabricante antes de usar los modelos que dependen de ellos; (3) ejecutar validación experimental antes de cualquier uso físico; (4) mantener trazabilidad de las obligaciones E/F. El Fundamento IV queda **cerrado en su alcance científico aceptado** y **abierto** para las obligaciones no aceptadas.

## 1. Alcance efectivamente validado

Se acepta científicamente el conjunto de **108 filas A** de la matriz del Fundamento IV: 38 hallazgos F y 70 modelos, métodos o variantes. Las 3 filas F restantes (F24, F29, F39) son `E`, y F42 es `F`; las 8 filas de modelo `E` y 31 `F` quedan excluidas. Cada fila A tiene una referencia específica verificada o una derivación formal registrada en `docs/scientific/CONTRAST.md`, `CONSOLIDATION.md` y `TRACEABILITY.md`.

La aceptación cubre la formulación, la implementación y la verificación numérica virtual en macOS. **No** cubre validación experimental, conformidad normativa, aptitud industrial ni seguridad funcional certificada.

## 1.1 Criterios diferenciados

| Criterio | Estado |
| --- | --- |
| Fundamentación científica teórica | 108 filas A con referencia o derivación formal; 11 E bloqueadas. |
| Verificación de implementación | Lectura y pruebas de IV-A–IV-D.3; sin cambios de código en IV-E. |
| Verificación numérica | Suites focalizadas de IV-A–IV-D.3; 0 fallos; no repetidas en IV-E. |
| Validación experimental | No ejecutada; no se declara. |
| Conformidad normativa | No declarada; normas E sin edición/texto. |

## 2. Cobertura inicial y final

| Estado | Inicial IV-D.3 | Final IV-E |
| --- | ---: | ---: |
| A — contrastada y conforme | 68 | 108 |
| B — con discrepancias | 0 | 0 |
| C — parcialmente contrastada | 50 | 0 |
| D — sin respaldo suficiente | 3 | 0 |
| E — fuente indispensable inaccesible | 12 | 11 |
| F — no aplicable | 18 | 32 |
| **Total** | **151** | **151** |

**Cierre de las 65 pendientes:** 36 filas C y 3 D pasaron a A mediante referencia o derivación formal; X03 pasó de E a A con Modbus V1.1b3; 14 filas C se clasificaron F por ser contratos de software, no por insuficiencia científica; 11 filas E permanecen.

## 3. Referencias específicas verificadas

Se reutilizan las fuentes de IV-D.2-R/IV-D.3: Kirtley 6.685 (Notes 2, 3, 4, 6, 7, 9, 10); Perreault 6.622 (lecs. 5–8, 15–17, 20, 23); Åström–Murray §5.3, §10.3, §11.3–11.5; Driscoll–Braun *FNC* §3.2, §4.2, §5.2, §6.2, §6.4, §11.3; Lynch–Park §3.3, §5.2, §8.9.1, §9.2.2; DOE-HDBK-1012 vols. 1–3; NASA; DOE motor; SI 9.ª; JCGM 100/106; NIST SP 811; NIST/SEMATECH; PostgreSQL 18; FIPS 180-4; DLMF; ACC 2022; AUTOMATIKA 2002; Chalmers 2004; Gubner 2007; KTU 2020; DAS 2016; Modbus V1.1b3.

Las citas concretas, ecuaciones y páginas están en `CONTRAST.md`; las derivaciones formales de IV-E, en `CONSOLIDATION.md`. No se inventaron referencias, parámetros ni resultados.

## 4. Consolidación F01–F42

Las 42 correcciones se conservan. No se detectaron defectos nuevos demostrados durante IV-E. Los puntos más sensibles quedaron verificados así:

- **F03/F04:** Park de amplitud invariante, potencia `3/2` y marco `pθm`.
- **F05/F09:** pérdida por segmento y compresor isentrópico por defecto cuando hay propiedades de gas; `flow_work` declarado como aproximación.
- **F06/F18:** estabilidad discreta, PID backward y retardo simulado.
- **F08/F11:** GUM ecs. (10)/(13), muestreo con paso final y aceptación simple declarada.
- **F12–F14:** identidad eléctrica completa, `percentile_cont` y cobertura de exposición/unión formal.
- **F17–F42:** correcciones verificadas en IV-D/IV-D.3; F23/P08 con SVM `2/√3`; F35 con SHA-256 y formato propio; F39 sigue E por PROFINET.

## 5. Evidencias teóricas y numéricas

- **Teóricas:** referencias y derivaciones citadas; demostraciones de exposición/unión, RMS, ARX/OLS, disponibilidad, envolvente y geometría afín.
- **Numéricas:** pruebas focalizadas de IV-A–IV-D.3: `test_motors` 146; `test_control` 27/124; `test_power` 182; `test_family_runtime` 6/134; `test_motion` 61; `test_firmware` 11/151; `test_integration_link` 9/114; `test_protection` 20/334; `test_emulation` 118; 0 fallos; 22 pruebas Python de aplicaciones; PostgreSQL real en IV-C.
- **No se ejecutaron pruebas nuevas en IV-E:** no hubo cambios de código; se reutilizan evidencias previas. Esto no sustituye una regresión independiente.

## 6. Limitaciones y riesgos residuales

1. **Normas inaccesibles:** 11 filas E (F24, F29, F39, C13, C14, C15, C17, C18, E09, X08, X10) dependen de IEC/ISO/PROFINET sin edición y texto. No se declara conformidad.
2. **Datos de fabricante:** `η`, `Rth`, `Cth`, `μ`, masas, contrapesos y mapas SRM requieren identificación; las conclusiones son condicionales a esos datos.
3. **Experimental:** no hay ensayos físicos, de seguridad funcional, EMC, térmicos ni de hardware.
4. **Hardware/contrato:** escala de perfil frente a umbrales, instante de conversión ADC, `move_master_to` y fixtures requieren decisiones de placa o contrato.
5. **Presentación:** las 32 filas F son contratos de software, UI, exportación o datos sintéticos; no son fórmulas científicas.

## 7. Funcionalidades excluidas

- **11 filas E:** protección normativa, SFC/estado conforme a IEC, DCP/PROFINET y perfiles de hardware/transporte. Se excluyen del alcance aceptado.
- **32 filas F:** validación de esquema, temporización virtual, suite de emulación, adaptadores, banco sintético, runtime, selección por catálogo, reloj/calidad, operación, comparación, exportación, bindings, contratos espaciales, configuración, UI y datos sintéticos. Su verificación es contractual, no científica.
- **Fuera de alcance:** validación experimental, certificación de seguridad, conformidad IEC/ISO/IEEE, rendimiento físico y garantía de fabricante.

## 8. Dictamen técnico

**Aceptación formal condicionada del alcance A (108 filas), decidida por makeAutomatic el 2026-12-07.** Las formulaciones aceptadas están justificadas por referencia específica o derivación formal, sin discrepancias abiertas ni defectos demostrados sin resolver dentro de ese alcance.

**No se acepta el cierre pleno del Fundamento IV.** Las 11 filas E son impedimentos materiales: sin edición y texto normativo no puede declararse conformidad ni aceptarse la funcionalidad asociada. Las 32 filas F quedan fuera del alcance científico. El Fundamento V se abre en paralelo y no reabre esta aceptación.

**Recomendación:** mantener abierto el Fundamento IV; adquirir o autorizar las normas pendientes; identificar parámetros de fabricante; ejecutar validación experimental antes de cualquier declaración de aptitud industrial. La aceptación formal definitiva corresponde a makeAutomatic.
