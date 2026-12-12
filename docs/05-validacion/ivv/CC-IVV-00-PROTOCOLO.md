# CC-IVV-00 — Protocolo científico y tecnológico

**Proyecto:** ControlCore · **Empresa:** makeAutomatic

**Programa:** CC-IVV — Validación Científica y Tecnológica Internacional

**Documento:** Protocolo maestro de verificación y validación

**Versión:** 0.1

**Estado:** Completado documentalmente — pendiente de aprobación de makeAutomatic

**Línea base:** `ed7a8f94ded0958bf9d51d5b02cba12321f6351f`

**Fecha:** 2026-12-12

**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Propósito

Este protocolo fija las reglas obligatorias de la campaña CC-IVV. Su objetivo es
producir evidencia verificable, reproducible y trazable sobre la corrección
matemática, física, algorítmica, computacional, técnica y tecnológica de
ControlCore, mediante comparadores computacionales independientes y, cuando
corresponda, referencias experimentales futuras.

El protocolo no declara conformidad, certificación, seguridad funcional ni
aptitud industrial. Tampoco autoriza modificaciones de código, compras,
energización, flasheo, operaciones AWS ni pruebas físicas.

## 2. Alcance y límites

### 2.1. Alcance

1. Inventariar las capacidades implementadas y documentadas en la línea base.
2. Asignar a cada capacidad un comparador independiente o una justificación de
   no aplicabilidad.
3. Diseñar experimentos con condiciones, métricas, tolerancias y criterios de
   aceptación previamente registrados.
4. Ejecutar la campaña por oleadas, preservando resultados originales,
   discrepancias y evidencia reproducible.
5. Clasificar cada caso como conforme, no conforme, informativo, bloqueado o no
   aplicable.
6. Producir el dictamen científico y el expediente preparatorio del white paper.

### 2.2. Exclusiones

- Modificación de código funcional, firmware, esquemas, contratos o arquitectura.
- Corrección de defectos dentro de esta campaña; toda corrección requiere
  autorización independiente.
- Validación experimental, HIL real, EMC, térmica, de seguridad funcional o de
  aptitud industrial.
- Certificación IEC/ISO/IEEE, PL/SIL o aval universitario.
- Uso de fuentes científicas no autorizadas.
- Operaciones AWS, compras, energización o flasheo.

## 3. Terminología y estados

| Término | Significado |
| --- | --- |
| Verificación | Comprobación de que una implementación satisface su especificación. |
| Validación computacional | Contraste con un comparador independiente en el dominio declarado. |
| Validación experimental | Contraste con medición física trazable. |
| Conformidad normativa | Declaración formal contra una edición y cláusula aplicables. |
| Caso | Una combinación concreta de capacidad, condiciones, comparador y métrica. |
| Experimento | Conjunto pre-registrado de casos con un protocolo y un criterio de cierre. |
| Evidencia | Registro reproducible de condiciones, entradas, código, resultados y anomalías. |

Estados que no deben confundirse:

1. Implementado no implica verificado.
2. Verificado no implica validado experimentalmente.
3. Validado computacionalmente no implica conforme a norma.
4. Conforme a norma no implica apto para una instalación concreta.
5. Una simulación no es una medición física.

## 4. Niveles de evidencia e independencia

### 4.1. Evidencia

| Nivel | Significado | Disponibilidad en la línea base |
| --- | --- | --- |
| E0 | Sin evidencia | — |
| E1 | Inspección estática de código y documentos | Disponible |
| E2 | Prueba unitaria o de integración ejecutada | Disponible |
| E3 | Simulación determinista ejecutada | Disponible |
| E4 | HIL o hardware de laboratorio | No disponible |
| E5 | Ensayo físico, térmico, EMC o de seguridad | No disponible |
| E6 | Operación industrial validada | No disponible |

Toda fila del inventario declara su nivel máximo alcanzado. Ninguna fila de esta
campaña puede acreditar E4–E6 sin evidencia física autorizada.

### 4.2. Independencia del comparador

| Nivel | Significado | Uso admitido |
| --- | --- | --- |
| I0 | Mismo código o código derivado | Prohibido como comparador |
| I1 | Mismas ecuaciones, implementación independiente | Contraste mínimo admitido |
| I2 | Modelo, formulación o herramienta independiente | Preferido |
| I3 | Medición física trazable | Validación experimental |

El comparador debe ser independiente en implementación, lenguaje, biblioteca o
formulación. La coincidencia de literatura no se considera independencia
suficiente; se declara como riesgo residual.

## 5. Método obligatorio por experimento

Cada experimento se registra antes de ejecutarse con los siguientes campos:

1. **Pregunta:** qué afirmación se somete a prueba.
2. **Capacidad:** identificador del inventario y símbolo de implementación.
3. **Hipótesis y dominio:** ecuaciones, unidades, signos, hipótesis, límites.
4. **Comparador:** herramienta, versión, licencia, nivel de independencia.
5. **Condiciones:** nominales, extremas, transitorias, perturbaciones y límites.
6. **Entradas e inicialización:** parámetros, semilla, paso, tolerancias del solver.
7. **Métricas:** error absoluto, relativo, norma RMS normalizada, residuo,
   convergencia, márgenes, energía, violación de restricciones, tiempo y memoria.
8. **Tolerancia:** clase y valor concreto, justificados antes de ejecutar.
9. **Criterio de aceptación:** conforme / no conforme / informativo / bloqueado /
   no aplicable.
10. **Falsabilidad:** qué resultado refutaría la hipótesis.
11. **Invariantes:** propiedades que deben cumplirse en todo el dominio.
12. **Artefactos:** scripts, entradas, salidas crudas, figuras, manifiesto SHA-256.
13. **Limitaciones:** lo que el experimento no demuestra.

### 5.1. Condiciones mínimas

Cada experimento aplicable debe cubrir, cuando tenga sentido físico:

| Clave | Condición |
| --- | --- |
| C1 | Nominal aprobada. |
| C2 | Extremo inferior y superior del dominio. |
| C3 | Transitorio: escalón, arranque, parada, inversión o falla. |
| C4 | Perturbación: ruido, variación de parámetros, retardo, sensor o carga. |
| C5 | Límite: saturación, cero, vacío, máxima corriente, par o velocidad. |

La ausencia de una condición se justifica en el protocolo del experimento.

### 5.2. Invariantes y falsabilidad

Se aplican, según corresponda:

- Homogeneidad dimensional y coherencia de unidades SI.
- Conservación o balance de energía y potencia.
- Invariancia ante cambio de marco de referencia.
- Simetría, monotonicidad y acotación física.
- Continuidad y estabilidad numérica al refinar el paso.
- Determinismo bit a bit con la misma semilla y configuración.
- Idempotencia, atomicidad e integridad en persistencia.
- Igualdad byte a byte en protocolos y serialización canónica.

Una prueba que solo confirma el resultado esperado no es suficiente: debe poder
refutar una hipótesis alternativa y declarar qué observación la refutaría.

## 6. Pre-registro y política de tolerancias

1. La tolerancia se fija antes de ejecutar el experimento.
2. Se deriva de una de estas fuentes: precisión numérica, estudio de
   convergencia, incertidumbre declarada, criterio de aceptación aprobado o
   límite físico documentado.
3. No se modifica después de observar el resultado.
4. Si la tolerancia es incorrecta, se registra una nueva versión del protocolo,
   se conserva el resultado original y se repite el experimento.
5. Toda relajación requiere aprobación expresa de makeAutomatic y queda
   registrada como desviación.

### 6.1. Clases de tolerancia

| Clase | Uso | Banda inicial | Justificación |
| --- | --- | --- | --- |
| TA | Identidades algebraicas, transformadas, geometría canónica | Error relativo ≤ 1e-12 (doble) o ≤ 1e-30 (mpmath) | Round-off de doble precisión ~1e-16; margen de 4 órdenes. |
| TN | Integración, interpolación, derivadas numéricas | Orden observado 4 ± 0,2; error relativo ≤ 1e-8 en paso fino; ratio de convergencia ≥ 2^(p−1) | Truncación RK4 y refinamiento de paso; el valor concreto se fija con estudio de convergencia. |
| TP-A | Modelo físico con comparador I1 de la misma formulación | Régimen permanente ≤ 0,1 %; transitorio NRMS ≤ 1 %; par ≤ 0,2 % | Implementación independiente de las mismas ecuaciones; solo difieren solver y aritmética. |
| TP-B | Modelo físico con comparador I2 de formulación distinta | Régimen permanente ≤ 1 %; transitorio NRMS ≤ 3 %; par ≤ 1 %; eficiencia ≤ 1 punto porcentual | Diferencias de formulación, saturación, pérdidas y discretización. |
| TP-C | Modelo conmutado o promediado frente a circuito explícito | Régimen permanente ≤ 5 %; transitorio NRMS ≤ 10 %; balance energético ≤ 0,5 % | Promediado, dead time, rizado y eventos; la banda se justifica por el estudio de convergencia. |
| TC | Control, estabilidad y respuesta | Márgenes ≤ 2 % o 0,5°; cruce ≤ 2 %; sobreimpulso ≤ 1 punto; asentamiento ≤ 5 %; error estacionario ≤ 0,1 % | Sensibilidad a discretización, retardo y saturación. |
| TO | Optimización restringida y MTPA | Residuo KKT ≤ 1e-6; violación de restricción ≤ 1e-6 relativa; brecha de objetivo ≤ 1e-6 | Convergencia de solver y precisión de doble. |
| TS | Estadística, energía y cobertura | Cuantiles y cobertura exactos; energía ≤ 1e-9 relativa; informe ≤ 1e-6 | Definiciones canónicas y aritmética decimal. |
| TW | Protocolos, tramas y serialización | Igualdad byte a byte; CRC exacto; temporización dentro de la ventana declarada | Contratos deterministas; no se admite tolerancia arbitraria. |
| TI | Integridad, persistencia y transacciones | SHA-256 exacto; RPO/RTO declarados; invariantes transaccionales | Integridad criptográfica y semántica de base de datos. |
| TG | Geometría, animación y UI | Canonicalización exacta; render ≤ 1 px; animación determinista bit a bit | Cuantización declarada en mm/0,001° y contrato de render. |
| TX | Documentación y trazabilidad | 100 % de filas con enlace o justificación | Requisito del programa. |

La banda inicial es un límite superior de clase. El protocolo de cada
experimento fija el valor concreto y lo justifica; no puede exceder la banda sin
aprobación. TN se aplica a EDO suaves; los sistemas conmutados, con eventos o con
discontinuidades usan TP-C.

## 7. Independencia y prevención de circularidad

1. El comparador no importa, enlaza ni ejecuta código de ControlCore.
2. La comunicación es por archivos de entrada y salida, no por llamadas internas.
3. El comparador no reutiliza las mismas funciones auxiliares, serializadores ni
   validadores de ControlCore.
4. Cuando se usan las mismas ecuaciones, se emplea una formulación alternativa
   (por ejemplo, flujo frente a corriente, coenergía frente a par, espacio de
   estados distinto) y un integrador distinto.
5. Los valores de referencia analíticos se calculan con mpmath o con derivación
   simbólica independiente cuando sea posible.
6. La coincidencia con la literatura compartida se declara como correlación
   residual; no se presenta como independencia total.
7. Los resultados del comparador no se corrigen con resultados de ControlCore.

## 8. Evidencia y preservación

### 8.1. Estructura

```
validation/ivv/CC-IVV-XX/
  protocolo.md
  entorno.json
  entradas/
  scripts/
  crudo/
  resultados/
  figuras/
  informe.md
  manifiesto.sha256
```

### 8.2. Reglas

- Cada ejecución conserva fecha, commit, versión de herramienta, sistema
  operativo, hardware, semilla, comando y configuración.
- Los resultados crudos no se editan; las correcciones se registran en un archivo
  nuevo y se documentan.
- Todo artefacto relevante se incluye en `manifiesto.sha256`.
- No se incorporan credenciales, datos personales, secretos ni material
  propietario.
- Los resultados negativos y las discrepancias se conservan.
- La evidencia es reproducible desde el repositorio y las herramientas fijadas.

## 9. Clasificación de resultados y no conformidades

| Clase | Significado | Tratamiento |
| --- | --- | --- |
| C | Conforme | Cierra el caso con evidencia. |
| NC | No conforme | Se registra con causa, impacto y propuesta; no se corrige en CC-IVV sin autorización. |
| I | Informativo | Aporta contexto; no cierra ni invalida por sí solo. |
| B | Bloqueado | Falta fuente, norma, herramienta, dato o autorización; se declara la condición de desbloqueo. |
| NA | No aplicable | Se justifica por dominio, ausencia de formulación científica o contrato de software. |

Severidad de una NC:

- **NC-A:** afecta corrección funcional, seguridad, protección o podría producir
  movimiento no deseado.
- **NC-B:** afecta exactitud, estabilidad, energía o una afirmación científica.
- **NC-C:** afecta formato, documentación, trazabilidad o presentación.

Una NC-A o NC-B abierta impide declarar conforme la capacidad afectada y el
dictamen global. Una NC-C se resuelve o se acepta con justificación.

## 10. Reutilización de evidencia existente

Se reutiliza evidencia válida, sin duplicar campañas:

| Fuente | Uso en CC-IVV | Condición |
| --- | --- | --- |
| Fundamento IV (`TRACEABILITY`, `CONTRAST`, `CONSOLIDATION`) | Fundamento bibliográfico y filas A/E/F | No sustituye el contraste computacional independiente. |
| CC-RMC-00 (inventario y diagnóstico) | Inventario de movimiento y hallazgos F-01–F-25 | Se reutiliza como E1; los defectos abiertos condicionan las olas 16 y 19. |
| Pruebas C++/Python/UI existentes | Evidencia E2/E3 de línea base | Se re-ejecutan solo casos afectados por versión, entorno o cambio. |
| Fundamento V | Evidencia de integridad y persistencia | Aceptación condicionada; no cubre AWS ni fallos físicos. |
| Fundamento VI | Evidencia de seguridad y resiliencia | 14/15 hallazgos; F-08 abierto. |
| CC-PROD | Evidencia de producción local, PostgreSQL, carga y respaldo | No cubre AWS desplegado ni hardware. |
| Fase IX, B39, B40, B47 | Evidencia contractual y de rendimiento | No sustituye validación científica ni física. |

Reglas:

1. Una evidencia se reutiliza si es reproducible y su commit está registrado.
2. Una evidencia estática (E1) no se presenta como prueba ejecutada.
3. Un resultado de simulación no se presenta como medición.
4. Una aceptación documental no se presenta como conformidad normativa.
5. La campaña no repite regresiones generales; ejecuta experimentos focalizados.

## 11. Gobierno de herramientas

1. Cada herramienta se instala en un entorno aislado de validación, nunca en las
   dependencias del producto.
2. Se fija versión, licencia, URL oficial y hash del artefacto o del lockfile.
3. Se verifica que la licencia permita el uso previsto y que no se incorpore
   código copyleft al producto.
4. La documentación de la herramienta se registra como fuente de comparador; no
   se usa como fuente de ecuaciones del producto sin autorización científica.
5. Una herramienta no forma parte del producto ni de su cadena de compilación.
6. La actualización de una herramienta invalida la reproducibilidad y exige
   repetir los experimentos afectados.

## 12. Presupuesto computacional

El presupuesto es una estimación de planificación; se ajusta con los resultados
de CC-IVV-01 y se registra cualquier desviación.

| Concepto | Límite de planificación |
| --- | --- |
| Hardware | Mac mini Mac14,3, Apple M2, 8 GiB RAM, macOS 27.2.1, 8 núcleos |
| Tiempo total | 40–70 horas de CPU, distribuidas por oleada |
| Almacenamiento | ≤ 10 GB de artefactos, con compresión y limpieza de intermedios |
| Ejecuciones | Sin servicios de pago, sin AWS, sin licencias comerciales |
| Red | Solo descarga de herramientas y documentación oficial; sin telemetría |
| Paralelismo | Hasta 4 procesos locales; no saturar la máquina de desarrollo |

## 13. Criterios de cierre

CC-IVV-00 se considera completo cuando:

1. La línea base está fijada y verificada.
2. El inventario cubre todas las capacidades implementadas y documentadas.
3. Cada fila tiene comparador, experimento o justificación de NA/B.
4. El plan de oleadas, métricas, tolerancias y criterios está registrado.
5. Las fuentes adicionales están propuestas, no utilizadas.
6. El presupuesto y las dependencias están documentados.
7. No se modificó código funcional.
8. makeAutomatic aprueba expresamente el cierre de CC-IVV-00.

La campaña completa se considera cerrada cuando:

1. Se ejecutaron todos los experimentos aplicables.
2. No quedan NC-A ni NC-B abiertas en el alcance aceptado.
3. Las NC-C están resueltas o aceptadas con justificación.
4. Los casos bloqueados tienen condición de desbloqueo y no se presentan como
   conformes.
5. La trazabilidad capacidad → experimento → resultado → conclusión es completa.
6. El dictamen no excede la evidencia.
7. makeAutomatic aprueba el dictamen y el white paper.

## 14. Control de cambios

- El protocolo se versiona. Un cambio de método, tolerancia o criterio exige una
  nueva versión y aprobación.
- El resultado original se conserva; no se sobrescribe.
- Las correcciones de código, si se autorizan, se registran en un cambio
  separado y revalidan las filas afectadas.
- No se permite modificar retrospectivamente una tolerancia para obtener
  conformidad.

## 15. Lo que este protocolo no declara

- No declara que ControlCore sea seguro, conforme, certificable o apto para uso
  industrial.
- No declara que las pruebas existentes cubran todos los riesgos.
- No declara que los comparadores sean equivalentes al hardware real.
- No declara validez fuera del dominio y las condiciones registradas.
- No sustituye la evaluación de riesgos, la validación experimental ni la
  certificación externa.
