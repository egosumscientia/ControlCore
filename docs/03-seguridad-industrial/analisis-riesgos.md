# Análisis preliminar de riesgos — ControlCore

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Tipo de proyecto:** Desarrollo de producto industrial comercial
**Documento:** Análisis preliminar de riesgos
**Versión:** 0.5
**Estado:** Aprobado — escala y criterios de riesgo aprobados; evaluación de peligros pendiente
**Fase:** B5 — Seguridad industrial
**Fecha de revisión:** 2026-12-06
**Aprobación:** Responsable del proyecto — DEC-GOB-033; no constituye aceptación de riesgos ni autorización de pruebas

---

## 1. Propósito

Este documento prepara la estructura del análisis preliminar de riesgos del primer incremento de ControlCore y vincula los peligros identificados con funciones de protección y requisitos de seguridad aprobados.

Su finalidad es orientar la especificación de requisitos de seguridad y la verificación futura. No sustituye un análisis de riesgos completo, no declara conformidad con normas y no autoriza pruebas físicas.

## 2. Alcance y límites

El alcance provisional es el sistema completo del banco de pruebas del primer incremento:

- Motor DC con escobillas.
- Etapa de potencia.
- Alimentación eléctrica.
- Carga mecánica.
- Sensores de velocidad y otras variables.
- Controlador y lógica de control.
- Interfaces locales o de computador utilizadas.
- Operador.
- Entorno del banco.

El análisis considera operación normal, arranque, parada, inversión, mantenimiento, fallas previsibles, errores del operador y recuperación tras interrupciones.

No se asignan valores de gravedad, probabilidad, riesgo inicial o riesgo residual a los peligros. La escala de la sección 7.1 está aprobada (P-B35-11); la evaluación sigue pendiente. No se declara que un riesgo sea aceptable. No se seleccionan componentes, protecciones eléctricas concretas ni arquitectura de seguridad.

## 3. Método

El análisis se estructura en cinco etapas:

1. Identificación de peligros por escenario de operación.
2. Análisis de causas, efectos y medidas existentes o propuestas.
3. FMEA de funciones críticas.
4. Evaluación cualitativa y cuantitativa del riesgo, pendiente de escala aprobada.
5. Definición de funciones de protección, requisitos derivados y verificación.

Los identificadores `HZ-###`, `FMEA-###` y `PF-###` son locales de este documento. No son requisitos ni decisiones formales.

## 4. Sistema bajo análisis

| Elemento | Función | Límite considerado | Observación |
|---|---|---|---|
| Motor DC con escobillas | Convertir energía eléctrica en movimiento | Primer incremento | Modelo y parámetros pendientes |
| Etapa de potencia | Entregar energía al motor | Banco de pruebas | Topología y componentes no seleccionados |
| Alimentación | Suministrar energía eléctrica | Banco de pruebas | Tensiones y protecciones pendientes |
| Carga mecánica | Representar la aplicación | Banco de pruebas | Naturaleza y rango pendientes |
| Sensores | Medir velocidad y variables de supervisión | Banco de pruebas | Tipos y rangos pendientes |
| Controlador | Ejecutar control, supervisión y protecciones | Banco de pruebas | Plataforma no seleccionada |
| Operador | Comandar, configurar y detener | Entorno de laboratorio | Formación y permisos pendientes |
| Entorno | Condiciones físicas y eléctricas | Laboratorio | Condiciones ambientales y EMC pendientes |

## 5. Identificación de peligros

| ID | Escenario u operación | Peligro | Causa posible | Efecto posible | Medidas existentes o propuestas | Función de protección | Requisito | Riesgo inicial/residual |
|---|---|---|---|---|---|---|---|---|
| HZ-001 | Habilitación y arranque | Arranque inesperado | Comando inválido, configuración incorrecta, protección no comprobada | Movimiento no deseado | Habilitación condicionada, validación de comandos, configuración verificada | PF-001 | RF-001; RF-002 | Pendiente de evaluación |
| HZ-002 | Energización del banco | Movimiento con protecciones no verificadas | Prueba sin análisis, protección ausente o no comprobada | Exposición mecánica o eléctrica | Compuerta de pruebas y autorización explícita | PF-014 | RES-003; RES-004 | Pendiente de evaluación |
| HZ-003 | Parada normal o de protección | Parada no efectiva | Comando perdido, falla de potencia, inercia, carga | Movimiento continuo | Tipos de parada, verificación de parada real | PF-002 | RF-003; RF-004 | Pendiente de evaluación |
| HZ-004 | Regulación de velocidad | Sobrevelocidad o pérdida de control | Realimentación inválida, PI inestable, referencia incorrecta | Movimiento fuera de límites | Validación de referencia, supervisión de lazo, límites PI | PF-003; PF-004 | RF-007–RF-012 | Pendiente de evaluación |
| HZ-005 | Aceleración | Aceleración inesperada | Rampa excesiva, comando erróneo, falla de control | Esfuerzo mecánico, pérdida de control | Rampa configurable, supervisión de aceleración | PF-003 | RF-006; RF-018 | Pendiente de evaluación |
| HZ-006 | Inversión de giro | Inversión inesperada | Comando erróneo, falla de control o potencia | Movimiento contrario al esperado | Validación de referencia, supervisión de dirección | PF-003 | RF-018 | Pendiente de evaluación |
| HZ-007 | Operación con carga | Bloqueo mecánico y sobrecorriente | Carga atascada, falla mecánica, sobrecarga | Sobrecalentamiento, daño mecánico o eléctrico | Detección de bloqueo y sobrecorriente | PF-007; PF-009 | RF-015; RF-017 | Pendiente de evaluación |
| HZ-008 | Operación con carga variable | Pérdida de carga y sobrevelocidad | Acoplamiento roto, carga liberada | Sobrevelocidad, daño mecánico | Detección de pérdida de carga y sobrevelocidad | PF-003; PF-009 | RF-007; RF-017 | Pendiente de evaluación |
| HZ-009 | Alimentación y potencia | Sobrecorriente por falla eléctrica | Cortocircuito, falla de aislamiento, componente defectuoso | Daño térmico, incendio, descarga | Protección de sobrecorriente y protecciones independientes si proceden | PF-007 | RF-015 | Pendiente de evaluación |
| HZ-010 | Frenado y desaceleración | Sobretensión regenerativa | Energía devuelta por el motor | Daño de etapa de potencia o alimentación | Detección de sobretensión, absorbedor, frenado disipativo o limitación de rampa (B22) | PF-007 | RF-015 | Pendiente de evaluación |
| HZ-011 | Alimentación | Subtensión o pérdida de alimentación | Corte, caída de tensión, falla de fuente | Pérdida de control, reinicio inesperado | Detección y recuperación supervisada | PF-011 | RF-021 | Pendiente de evaluación |
| HZ-012 | Operación prolongada | Sobrecalentamiento | Sobrecarga, ventilación insuficiente, falla térmica | Daño del motor o electrónica | Supervisión térmica y límites | PF-008 | RF-016 | Pendiente de evaluación |
| HZ-013 | Medición de velocidad | Realimentación inválida o pérdida de sensor | Desconexión, ruido, rango, dato obsoleto | Lazo inestable, sobrevelocidad | Validación de medición y detección de pérdida | PF-004; PF-005 | RF-011–RF-013 | Pendiente de evaluación |
| HZ-014 | Comunicaciones | Pérdida, mensaje inválido o dato obsoleto | Corte de enlace, timeout, corrupción | Comando perdido o supervisión incompleta | Supervisión de comunicaciones y respuesta diferenciada | PF-006 | RF-014 | Pendiente de evaluación |
| HZ-015 | Etapa de potencia | Falla de conmutación, cortocircuito o circuito abierto | Componente defectuoso, comando incorrecto, sobrecarga | Movimiento no controlado, daño eléctrico | Supervisión de coherencia y detección de fallas | PF-010 | RF-019 | Pendiente de evaluación |
| HZ-016 | Controlador | Falla de ejecución, memoria, temporización o recursos | Defecto, sobrecarga, condición anómala | Pérdida de control o de protecciones | Watchdog, detección de fallas internas | PF-010 | RF-020; RNF-005 | Pendiente de evaluación |
| HZ-017 | Configuración | Configuración inválida o cambio no autorizado | Error humano, corrupción, acceso indebido | Comportamiento incorrecto o inseguro | Validación, integridad, recuperación, auditoría | PF-012; PF-013 | RF-023–RF-026 | Pendiente de evaluación |
| HZ-018 | Reinicio o restablecimiento | Reinicio con falla presente | Falla no eliminada, condición insegura | Reanudación peligrosa | Restablecimiento condicionado y verificación | PF-002; PF-011 | RF-022 | Pendiente de evaluación |
| HZ-019 | Instalación eléctrica | Contacto eléctrico o falla de aislamiento | Puesta a tierra deficiente, aislamiento dañado | Descarga eléctrica | Diseño eléctrico, protecciones y verificación | PF-007 | RF-015; RES-003 | Pendiente de evaluación |
| HZ-020 | Banco de pruebas | Atrapamiento o exposición mecánica | Carga móvil, acoplamiento, falta de resguardo | Lesión mecánica | Diseño del banco, resguardos y procedimiento | PF-002 | RF-001; RF-003; RES-003 | Pendiente de evaluación |
| HZ-021 | Operación | Error del operador o comando contradictorio | Comando inválido, prisa, falta de confirmación | Movimiento no deseado | Validación de comandos, permisos y registro | PF-001 | RF-002 | Pendiente de evaluación |
| HZ-022 | Mantenimiento | Intervención con energía o movimiento presente | Falta de bloqueo, procedimiento incompleto | Descarga, movimiento inesperado | Procedimiento de bloqueo y autorización | PF-014 | RES-003; RF-022 | Pendiente de evaluación |
| HZ-023 | Configuración en operación | Cambio de parámetros durante movimiento | Permisos insuficientes, aplicación inmediata | Cambio de comportamiento no controlado | Clasificación de parámetros y condiciones de cambio | PF-012 | RF-025; RNF-004 | Pendiente de evaluación |

## 6. FMEA de funciones críticas

La FMEA es preliminar. No se asignan índices de severidad, ocurrencia o detectabilidad. Esos valores requieren una escala aprobada y evidencia de diseño.

| ID | Función | Modo de falla | Causa posible | Efecto local | Efecto en el sistema | Detección propuesta | Medida o requisito |
|---|---|---|---|---|---|---|---|
| FMEA-001 | Habilitación | Habilita sin condiciones | Comando, configuración o protección ausente | Movimiento no autorizado | Arranque inesperado | Verificación de condiciones | RF-001 |
| FMEA-002 | Validación de comandos | Acepta comando inválido | Validación incompleta u origen no autorizado | Comando incorrecto | Movimiento no deseado | Validación y registro | RF-002 |
| FMEA-003 | Parada | Comando no ejecutado o no verificado | Falla de potencia, pérdida de comando, inercia | Movimiento continuo | Exposición mecánica | Verificación de parada real | RF-003; RF-004 |
| FMEA-004 | Rampa | Perfil no aplicado o excesivo | Configuración inválida, falla de control | Aceleración o desaceleración excesiva | Esfuerzo mecánico o eléctrico | Supervisión de perfil | RF-005; RF-006 |
| FMEA-005 | Lazo cerrado | Inestabilidad o pérdida de realimentación | Ganancias, sensor, saturación | Sobrevelocidad u oscilación | Pérdida de control | Supervisión de lazo y realimentación | RF-008–RF-012 |
| FMEA-006 | Medición de velocidad | Dato obsoleto o incoherente | Sensor, filtro, comunicación | Referencia incorrecta | Lazo inestable | Validación de frescura y coherencia | RF-011–RF-014 |
| FMEA-007 | Protección de sobrecorriente | No detecta o no actúa | Umbral, sensor, lógica o potencia | Sobrecalentamiento | Daño eléctrico o incendio | Detección y prueba | RF-015 |
| FMEA-008 | Protección térmica | No detecta sobretemperatura | Sensor, modelo, tiempo | Daño del motor o electrónica | Falla térmica | Supervisión térmica | RF-016 |
| FMEA-009 | Etapa de potencia | Cortocircuito, circuito abierto o conmutación incorrecta | Componente, comando, aislamiento | Movimiento anómalo | Daño eléctrico o pérdida de control | Coherencia y diagnóstico | RF-019 |
| FMEA-010 | Controlador | Falla de ejecución, memoria o temporización | Defecto, sobrecarga, recurso | Pérdida de lógica | Pérdida de protecciones | Watchdog y autodiagnóstico | RF-020; RNF-005 |
| FMEA-011 | Configuración | Corrupción o cambio no autorizado | Almacenamiento, acceso, error humano | Parámetros incorrectos | Comportamiento inseguro | Integridad, validación y auditoría | RF-023–RF-026 |
| FMEA-012 | Alimentación | Pérdida o recuperación no supervisada | Corte, fuente, protección | Reinicio inesperado | Movimiento no deseado | Detección y recuperación | RF-021; RF-022 |

## 7. Evaluación de riesgos

La escala y los criterios están aprobados (P-B35-11 y DEC-GOB-033). La evaluación de cada peligro requiere además:

- Definiciones de gravedad, probabilidad y posibilidad de evitar o limitar el daño.
- Criterios de aceptación y tolerabilidad.
- Método de estimación del riesgo inicial y residual.
- Evidencia requerida para demostrar la eficacia de las medidas.

Los criterios están aprobados; la asignación de niveles a cada peligro permanece pendiente. Cada peligro se registra como **Pendiente de evaluación**. No se declara riesgo aceptable.

### 7.1. Escala aprobada

Matriz de 4 × 4 aprobada (P-B35-11):

| Severidad | Definición |
|---|---|
| S1 | Molestia o daño leve reversible |
| S2 | Daño reversible que requiere atención |
| S3 | Daño grave irreversible o incapacidad |
| S4 | Muerte o daño catastrófico |

| Probabilidad | Definición |
|---|---|
| P1 | Improbable en la vida útil |
| P2 | Posible en condiciones anómalas |
| P3 | Probable en operación o mantenimiento |
| P4 | Frecuente o casi seguro |

Criterio de aceptación aprobado:

- `S4` con cualquier `P` y `S3` con `P3` o superior no son aceptables sin reducción.
- `S3/P2`, `S2/P3` y combinaciones inferiores requieren justificación y riesgo residual documentado.
- La aceptación final corresponde al responsable del proyecto.
- La evaluación se realiza antes y después de las medidas, aplicando la jerarquía de ISO 12100.

La escala, el método y los criterios están aprobados (P-B35-11); se satisface B2.5-77 en el nivel documental. No se asigna todavía ningún nivel a los peligros `HZ-001`–`HZ-023`: la evaluación inicial y residual permanece pendiente.

La matriz no determina PL ni SIL ni la categoría de parada: la primera exige ISO 12100, ISO 13849-1 o IEC 62061 y el contexto de B23; la parada de emergencia debe ser eléctrica conforme a IEC 60204-1 e independiente del software. La energía devuelta al bus en una parada de −6000 rpm/s es 7,55 J, ~170 veces la absorbida por 470 µF entre 24 y 27,6 V (44 mJ): peligro de sobretensión dependiente del absorbedor (B22).

## 8. Jerarquía de reducción del riesgo

| Nivel | Aplicación | Estado |
|---|---|---|
| Diseño inherentemente seguro | Eliminar o reducir el peligro mediante el diseño del banco y del sistema | Pendiente de análisis y decisiones de diseño |
| Medidas técnicas de protección | Funciones de protección, enclavamientos, limitación de energía o movimiento | Pendiente de especificación y verificación |
| Información sobre riesgos residuales | Señalización, procedimientos, formación y advertencias | Pendiente de documentación |

La jerarquía se aplicará antes de considerar la información o la formación como medida suficiente. No se seleccionan aún medidas técnicas concretas.

## 9. Funciones de protección derivadas

| ID | Función de protección | Peligros mitigados | Comportamiento requerido | Requisito | Verificación |
|---|---|---|---|---|---|
| PF-001 | Habilitación supervisada | HZ-001; HZ-002; HZ-020; HZ-021 | Habilitar solo con condiciones válidas y protecciones comprobadas | RF-001; RF-002 | Inspección y prueba |
| PF-002 | Parada de protección y verificación | HZ-003; HZ-018; HZ-020 | Ejecutar la parada y verificar su efecto real | RF-003; RF-004; RF-022 | Análisis y prueba |
| PF-003 | Limitación de referencia, rampas y velocidad | HZ-004; HZ-005; HZ-006; HZ-008 | Limitar referencias, aceleración, desaceleración y velocidad | RF-005–RF-007; RF-018 | Análisis y prueba |
| PF-004 | Supervisión del lazo y realimentación | HZ-004; HZ-013 | Detectar pérdida o invalidez de realimentación y responder | RF-008–RF-012 | Análisis y prueba |
| PF-005 | Supervisión de sensores | HZ-013 | Detectar desconexión, rango, incoherencia y datos obsoletos | RF-011; RF-013 | Análisis y prueba |
| PF-006 | Supervisión de comunicaciones | HZ-014 | Detectar pérdida, timeout, mensaje inválido o dato obsoleto | RF-014 | Análisis y prueba |
| PF-007 | Protección eléctrica | HZ-007; HZ-009; HZ-010; HZ-019 | Detectar sobrecorriente, sobretensión o subtensión y actuar | RF-015 | Análisis y prueba |
| PF-008 | Protección térmica | HZ-012 | Detectar sobretemperatura y responder según riesgo | RF-016 | Análisis y prueba |
| PF-009 | Protección mecánica | HZ-007; HZ-008 | Detectar bloqueo o pérdida de carga y responder | RF-017 | Análisis y prueba |
| PF-010 | Supervisión de potencia y control | HZ-015; HZ-016 | Detectar pérdida de control o falla de potencia | RF-019; RF-020 | Análisis y prueba |
| PF-011 | Recuperación de alimentación | HZ-011; HZ-018 | Impedir movimiento hasta verificar condiciones tras recuperación | RF-021; RF-022 | Análisis y prueba |
| PF-012 | Configuración segura | HZ-017; HZ-023 | Validar, recuperar y condicionar cambios de configuración | RF-023–RF-025 | Inspección y prueba |
| PF-013 | Registro y auditoría | HZ-017 | Registrar eventos y cambios con trazabilidad | RF-026; RF-027 | Inspección y prueba |
| PF-014 | Compuerta de pruebas | HZ-002; HZ-019; HZ-022 | Impedir energización sin documentación y autorización | RES-003; RES-004 | Inspección documental |

Las funciones de protección son candidatas en cuanto a su implementación. No son funciones de seguridad certificadas ni sustituyen las protecciones de la máquina o del banco.

### 9.1. Requisitos de seguridad aprobados

Los requisitos `SR-001` a `SR-014` registrados en `docs/03-seguridad-industrial/requisitos-seguridad.md` derivan de las funciones `PF-001` a `PF-014`. Están aprobados en versión 1.0 (DEC-GOB-033), conservan su trazabilidad a peligros y requisitos `RF`/`RES`, y no atribuyen PL/SIL.

Los estados seguros `SS-01` a `SS-08` se proponen en ese documento y en P-B35-12. No se asume que detener el motor sea siempre la respuesta adecuada. `SS-01` se corrige: sin realimentación no existe parada controlada ni confirmación posible; la velocidad queda desconocida.

## 10. Verificación de protecciones y autorización de pruebas

Antes de energizar el banco o ejecutar pruebas físicas deberá existir:

1. Análisis de peligros actualizado y revisado.
2. FMEA de las funciones críticas.
3. Identificación de riesgos iniciales y residuales.
4. Funciones de protección y requisitos derivados identificados.
5. Verificación por análisis y simulación de las protecciones que lo permitan.
6. Documentación del banco, alimentación, carga, sensores y límites.
7. Procedimiento de prueba con condiciones iniciales, pasos, criterios de interrupción y medidas de emergencia.
8. Riesgos residuales documentados.
9. Autorización explícita del responsable del proyecto.

Ninguna de estas condiciones autoriza por sí sola una prueba física. La autorización es un acto separado y explícito.

La aprobación B2.6 de RES-001 a RES-007 (DEC-GOB-031) no satisface estas condiciones, no acepta riesgos y no autoriza energización ni pruebas físicas.

## 11. Criterios de aceptación y verificación pendientes

Cada protección requerirá:

- Disparador o condición de activación.
- Comportamiento esperado.
- Tiempo de respuesta, cuando corresponda.
- Condición de restablecimiento.
- Criterio de aceptación.
- Método de verificación.
- Evidencia requerida.
- Riesgo residual después de la medida.

Los valores y tiempos están aprobados como parámetros del banco virtual (P-B35-01 a P-B35-10, P-B35-17 y P-B35-19). Su validez para hardware físico depende de B22; no se declaran verificables protecciones que dependan de componentes no seleccionados.

B2.5-76 (valores) y B2.5-77 (escala y criterios) se satisfacen documentalmente por DEC-GOB-033. La evaluación inicial y residual de los peligros `HZ-001`–`HZ-023` permanece pendiente y no se deduce de esta aprobación.

## 12. Riesgos residuales

No se ha determinado ningún riesgo residual. Los criterios de aceptación están aprobados (P-B35-11); su evaluación requiere:

- Medidas de reducción definidas.
- Eficacia verificada.
- Riesgos restantes identificados.
- Evaluación inicial y residual asignada.

La ausencia de un riesgo residual declarado no significa que el riesgo sea aceptable.

## 13. Requisitos derivados y trazabilidad

| Peligro | Función de protección | Requisito aprobado | Verificación |
|---|---|---|---|
| HZ-001 | PF-001 | RF-001; RF-002 | Prueba de habilitación y comandos |
| HZ-002 | PF-014 | RES-003; RES-004 | Inspección documental |
| HZ-003 | PF-002 | RF-003; RF-004 | Prueba de parada y verificación |
| HZ-004 | PF-003; PF-004 | RF-007–RF-012 | Análisis y prueba del lazo |
| HZ-005; HZ-006 | PF-003 | RF-018 | Prueba de aceleración e inversión |
| HZ-007; HZ-009 | PF-007; PF-009 | RF-015; RF-017 | Análisis y prueba de protección |
| HZ-008 | PF-003; PF-009 | RF-007; RF-017 | Análisis y prueba |
| HZ-010; HZ-011 | PF-007; PF-011 | RF-015; RF-021 | Análisis y prueba |
| HZ-012 | PF-008 | RF-016 | Análisis y prueba térmica |
| HZ-013 | PF-004; PF-005 | RF-011–RF-013 | Prueba de sensores y realimentación |
| HZ-014 | PF-006 | RF-014 | Prueba de comunicaciones |
| HZ-015; HZ-016 | PF-010 | RF-019; RF-020; RNF-005 | Análisis y prueba |
| HZ-017; HZ-023 | PF-012; PF-013 | RF-023–RF-026 | Inspección y prueba |
| HZ-018 | PF-002; PF-011 | RF-022 | Prueba de restablecimiento |
| HZ-019; HZ-020; HZ-022 | PF-007; PF-014 | RF-015; RES-003 | Inspección y análisis |
| HZ-021 | PF-001 | RF-002 | Prueba de comandos inválidos |

## 14. Asuntos pendientes

Resueltos documentalmente (DEC-GOB-033):

1. Escala y criterios de aceptación de riesgos (P-B35-11).
2. Estados seguros por escenario (P-B35-12).
3. Límites eléctricos, térmicos y mecánicos virtuales (P-B35-01 y P-B35-07).
4. Umbrales y tiempos de protección (P-B35-07 a P-B35-10).
5. Independencia y arquitectura de las protecciones (P-B35-13).

Pendientes:

6. Definir el banco físico, la carga, los sensores y la alimentación (B22). **Atendido documentalmente por B22 v0.3 aprobado; la ejecución física y la evaluación de riesgos siguen pendientes.**
7. Definir el procedimiento de pruebas y los criterios de interrupción.
8. Autorizar formalmente las pruebas físicas (RES-003).
9. Asignar la evaluación inicial y residual de `HZ-001`–`HZ-023` y verificar la eficacia de las medidas.

La evaluación de riesgos permanece pendiente; la aprobación documental no acepta riesgos.

### 14.1. Riesgos de selección B22

La selección de plataformas y componentes introduce riesgos que no sustituyen la evaluación de los peligros `HZ-001`–`HZ-023`. Se registran con identificadores `R-B22-01` a `R-B22-12` en `docs/04-modulos/seleccion-componentes-B22.md` §11: ciclo de vida del ESP32, límite de HSC del PLC, margen del VNH5019, diferencias del motor real, importación, brecha de seguridad funcional, licencias, protocolos no certificados, carga, EMC, madurez del G2 y componentes falsificados.

Ninguno recibe probabilidad ni severidad en B22; la evaluación inicial y residual sigue pendiente. Las medidas de mitigación propuestas no se consideran eficaces hasta verificarse en B23/B24/B26.

### 14.2. Decisiones B2.5 aplicables

| Decisiones B2.5 | Aplicación en este análisis | Estado |
|---|---|---|
| B2.5-01; B2.5-04; B2.5-22; B2.5-47; B2.5-56 | Condiciones de habilitación, respuesta segura e independencia de protecciones derivadas del análisis de riesgos. | Pendiente de análisis |
| B2.5-23; B2.5-24; B2.5-40; B2.5-42; B2.5-44; B2.5-48; B2.5-53 | Criterios y tiempos de detección y respuesta de las funciones de protección. | Pendiente de valores |
| B2.5-76 | Determinación y aprobación de valores cuantitativos mediante análisis de riesgos, hardware y verificación. | Aprobado documentalmente (P-B35-01 a P-B35-10, 17 y 19); hardware B22 |
| B2.5-77 | Aprobación de escalas, criterios de aceptación y evaluación inicial/residual antes de cerrar requisitos dependientes. | Escala y criterios aprobados (P-B35-11); evaluación pendiente |

La aplicabilidad de estas decisiones no asigna riesgo, no declara aceptación y no autoriza pruebas físicas.

## 15. Referencias

- `README.md`
- `AGENTS.md`
- `docs/07-roadmap/plan-maestro.md`
- `docs/00-gobierno/principios-ingenieria.md`
- `docs/00-gobierno/metodologia-diseno.md`
- `docs/00-gobierno/definicion-de-terminado.md`
- `docs/01-requisitos/README.md`
- `docs/01-requisitos/requisitos-funcionales.md`
- `docs/01-requisitos/requisitos-no-funcionales.md`
- `docs/01-requisitos/restricciones-sistema.md`
- `docs/06-decisiones/consolidacion-decisiones-B2.4.md`
- `docs/06-decisiones/consolidacion-decisiones-B2.5.md`
- `docs/06-decisiones/registro-decisiones.md`

## 16. Historial de cambios

- **0.1 — 2026-10-20 — B2.4:** estructura preliminar de análisis de riesgos, peligros, FMEA, funciones de protección, compuerta de pruebas y trazabilidad. Sin valores de riesgo asignados; sin autorización de pruebas.
- **0.2 — 2026-12-06 — B2.5:** incorporación de las decisiones B2.5 aplicables y de la condición de cierre de requisitos dependientes (B2.5-76 y B2.5-77). Sin valores de riesgo asignados; sin autorización de pruebas.
- **0.3 — 2026-12-06 — B2.6:** constancia de que la aprobación de RES-001 a RES-007 (DEC-GOB-031) no acepta riesgos ni autoriza pruebas. Sin valores de riesgo asignados.
- **0.4 — 2026-12-06 — B5:** incorporación de la escala 4 × 4 propuesta, referencia a los requisitos de seguridad candidatos SR-001–SR-014 y estados seguros SS-01–SS-08. Sin evaluación asignada ni aceptación de riesgos.
- **0.5 — 2026-12-06 — Cierre B2–B5:** escala y criterios aprobados (P-B35-11); SR-001–SR-014 y estados seguros aprobados (DEC-GOB-033). Evaluación inicial/residual, PL/SIL y pruebas físicas permanecen pendientes; no se aceptan riesgos.
- **0.5 — 2026-12-06 — Corrección:** relación con ISO 12100/ISO 13849-1/IEC 62061/IEC 60204-1, frenado regenerativo como peligro dependiente de B22 y corrección de SS-01. Sin evaluación asignada.
- **0.6 — 2026-12-06 — B22:** incorporación de los riesgos de selección `R-B22-01`–`R-B22-12` como referencia; el banco físico queda definido documentalmente en propuesta. Sin evaluación inicial/residual, PL/SIL ni aceptación de riesgos.
