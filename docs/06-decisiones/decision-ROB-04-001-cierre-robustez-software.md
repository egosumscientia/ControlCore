# Decisión ROB-04-001 — Cierre de robustez del software y restricciones formalizadas

**Proyecto:** ControlCore  
**Empresa:** makeAutomatic  
**Fecha:** 2026-12-28  
**Referencia:** `3500789` + cambios CC-ROB-04  
**Estado:** Formalizada por instrucción del propietario en CC-ROB-04; aceptación final del programa corresponde a makeAutomatic

## 1. Objeto

Consolidar las condiciones técnicas de CC-ROB-01R/02/03 resolubles mediante software y formalizar las restricciones computacionales, de precisión y de dominio autorizadas por el propietario en CC-ROB-04.

## 2. Decisiones

1. **Límite computacional B44/B46:** se admite como máximo **1 000 000 de pasos/muestras** por simulación (`duration/dt` en B44; `ceil(duration_ms/sample_period_ms)+1` en B46). Excederlo se rechaza explícitamente (`TUNING_VALUE_INVALID` / `COMMISSIONING_CASE_INVALID`) sin truncamiento silencioso. Es una restricción computacional, no física, y no autoriza operación industrial en tiempo real. Evidencia de admisión en bordes 999 999/1 000 000/1 000 001: `test_robustness_final.py`.
2. **Precisión numérica:** se conserva la convención de 6 lugares decimales y contexto 28 dígitos en presentación donde es científicamente adecuada. El cálculo interno, la persistencia de entradas (cadena exacta), las decisiones y las protecciones no se cuantizan a 6 lugares. Un resultado no nulo menor de 5e-7 ya no se colapsa a `0`: `format_decimal` conserva el decimal exacto; el digest de traza B44 usa precisión decimal completa. Evidencia: `test_decimal_six_places_and_nonzero_subresolution_preservation`, `test_decimal_layers_inputs_internal_and_presentation`, `test_nonzero_small_results_and_trace_hash_preserve_precision`.
3. **Dominios físicos B42/B43:** `static_head_m` admite valor finito con signo (altura estática firmada; diferencia de niveles en Bernoulli, fuente autorizada `TH-DOE-HDBK` DOE-HDBK-1012-92 vol. 3 pp. 21–30); `brake_torque_nm`, `stroke_m`, `dwell_s`, `friction_nm` ≥0; `precision_m` >0; `taper` finito con signo. Evidencia: `test_sign_domains_b42_b43_fields`.
4. **D-01/D-14:** se consolidan en severidad **media-alta** y **media con implicancia operacional**, respectivamente; causas y consecuencias están controladas por correctivos fail-closed y evidencia C++/UI/API. Se cierran técnicamente. El registro histórico de la desviación procedimental por corrección sin detención obligatoria se conserva sin reescribirse en `CC-ROB-01R-dictamen-robustez.md`.

## 3. Límites

No modifica modelos científicos, ecuaciones, umbrales B15, arquitectura ni fuentes científicas. Las pruebas físicas, energización, HIL real y AWS quedan fuera del alcance. La aceptación definitiva corresponde exclusivamente al propietario de makeAutomatic.
