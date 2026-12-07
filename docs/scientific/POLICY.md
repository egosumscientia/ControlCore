# Política científica permanente de makeAutomatic

**Versión:** 1.0 · **Fecha:** 2026-12-07 · **Ámbito:** todo el repositorio ControlCore.

## 1. Principio

Toda ecuación, constante, hipótesis, algoritmo, modelo, método numérico, criterio de estabilidad, conversión de unidades, tratamiento estadístico y decisión de ingeniería debe poder rastrearse a una fuente de `AUTHORIZED_SOURCES.md`. El conocimiento interno del agente no es una fuente.

## 2. Reglas obligatorias

1. **Consulta exclusiva:** sólo literatura autorizada. Una obra no listada está prohibida hasta autorización de makeAutomatic.
2. **Cita específica:** cada uso debe indicar fuente, edición, capítulo/sección, página y ecuación o cláusula cuando exista. Una referencia genérica al libro no basta para cerrar un hallazgo.
3. **Sin invención:** prohibido inventar referencias, DOIs, ISBN, páginas, cláusulas, datos de fabricante o resultados experimentales.
4. **Hipótesis explícitas:** dominio, unidades, signos, convenciones, linealidad, gas ideal, muestreo, saturación y límites deben declararse junto a la fórmula.
5. **Insuficiencia:** si la biblioteca no cubre una formulación, el agente debe detenerse y solicitar autorización; no puede completar el vacío con otra fuente o con memoria.
6. **Revalidación:** todo cambio que afecte un cálculo científico exige revalidar las filas, pruebas y referencias afectadas antes de declarar cierre.
7. **Normas:** las familias IEC/ISO/IEEE/OPC UA/MQTT/PROFINET están autorizadas como familia, pero no pueden citarse normativamente hasta registrar edición, acceso al texto y cláusula aplicable.
8. **Disponibilidad:** autorización bibliográfica ≠ disponibilidad efectiva ≠ texto consultado. Cada estado se registra por separado.
9. **Licencia:** sólo se incorporan documentos cuya licencia permita distribución en el repositorio. Las obras protegidas conservan metadatos y enlaces legítimos.
10. **Trazabilidad:** toda fila de la matriz debe enlazar fuente(s), formulación, símbolo de código, prueba y resultado. Si falta un eslabón, se marca `cita pendiente` o `sin respaldo específico`.

## 3. Procedimiento de autorización de fuentes

1. El agente propone una ficha con título, autores, edición, editorial, año, DOI/ISBN, URL oficial, licencia y motivo.
2. makeAutomatic decide. La aprobación se registra en `AUTHORIZED_SOURCES.md`.
3. Se crea/actualiza una ficha en `source_cards/` y, si procede, una entrada BibTeX.
4. Sólo entonces puede citarse en la matriz o en código/documentación científica.

## 4. Registro de ediciones normativas

Antes de usar una norma se debe añadir a su ficha: edición/año, organismo, identificador, fecha de acceso, cláusulas aplicables y estado de licencia. Sin ese registro, la norma es sólo una familia autorizada y no un fundamento de conformidad.

## 5. Incumplimiento

Una formulación sin fuente autorizada, una cita no verificable o una referencia inventada bloquea la aceptación de la tarea. El revisor debe retirar la afirmación o marcarla como pendiente; no puede declararla validada.

## 6. Relación con AGENTS.md

Esta política complementa `AGENTS.md`. En caso de conflicto, la restricción más estricta prevalece. La autorización de nuevas fuentes corresponde exclusivamente a makeAutomatic.
