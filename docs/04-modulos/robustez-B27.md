# Robustez y rendimiento software — B27 (alcance software)

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Bloque:** B27 — Robustez, rendimiento y confiabilidad · **Fase:** software previa a B26
**Versión:** 0.1 · **Fecha:** 2026-12-06
**Estado:** alcance software medido y verificado en host/simulación. **Sin WCET, jitter, estabilidad térmica ni validación física.**

## 1. Método

Se ejecutó el firmware portable B24 sobre HAL host determinista y se midieron
recursos, asignación dinámica, estabilidad prolongada, recuperación y degradación
controlada. Las métricas se clasifican así:

| Métrica | Clase | Uso permitido |
|---|---|---|
| Asignaciones en el camino de control | Medición host | Demuestra ausencia de asignación en el ciclo ejecutado |
| ns/ciclo host | Medición host | Referencia de implementación; **no es WCET ni jitter** |
| 600 000 ciclos = 10 min virtuales | Simulación | Estabilidad y determinismo virtuales |
| `sizeof` del runtime y del frame | Estimación host ABI | No es consumo de RAM objetivo |

## 2. Resultados

| Prueba | Resultado |
|---|---|
| Asignaciones dinámicas en 100 000 ciclos | **0** |
| Operación prolongada | 600 000 ciclos (10 min virtuales), 0 ciclos inválidos, 0 errores de actuación |
| Watchdog | 600 000 alimentaciones, una por ciclo válido |
| Determinismo | Dos instancias idénticas: mismas cuentas, banderas y salida PWM |
| Tiempo host | ≈30,2 ns/ciclo (medición del entorno; no WCET) |
| `sizeof(FirmwareRuntime)` | 1000 bytes (host ABI) |
| `sizeof(ScanFrame)` | 104 bytes (host ABI) |
| Aislamiento | Dos runtimes intercalados no comparten estado |

## 3. Degradación controlada

| Falla | Respuesta verificada |
|---|---|
| Pérdida de encoder | Estado seguro, PWM 0, habilitación baja, watchdog no alimentado; recuperación solo con reconocimiento explícito |
| Pérdida de enlace híbrido | Banda `kFaultLink`, parada y bloqueo hasta reconocimiento |
| Fallo de persistencia | Configuración inválida, bloqueo de comandos, sin reanudación |
| Watchdog expirado | Enclavamiento permanente; no se libera con reconocimiento |
| Salto de reloj | El ejecutor rechaza el ciclo; estado seguro y reinicio requerido |
| Protección del banco | Banda de protección, parada y bloqueo de comandos |

## 4. Deficiencia corregida

La prueba B25 demostró que `FamilyBench` permanecía indefinidamente en
`STOPPING`: la orden externa de parada se borraba al entrar en `STOPPING`, antes
de que el supervisor iniciara y confirmara la parada. Se eliminó ese borrado
prematuro. La corrección es mínima, conserva los contratos y la regresión
B19/B21 se ejecutó sin fallos. No se corrigió ninguna otra deficiencia no
demostrada.

## 5. Límites

- No se midieron WCET, jitter, pila, RAM objetivo, consumo ni temperatura.
- Las cifras de tiempo y tamaño son de host; no se extrapolan al ESP32-S3 ni al
  PLC.
- No se probó operación prolongada sobre hardware, con reloj real, interrupciones
  ni contingencias eléctricas.
- La concurrencia verificada es de instancias deterministas en un solo hilo; la
  concurrencia de tareas FreeRTOS y de doble núcleo queda para B24/B26 con
  hardware.
- Sin validación física no se declara confiabilidad industrial.

## 6. Calidad y reutilización

- Reutilizados: `FirmwareRuntime`, HAL host, configuración de doble ranura.
- Nuevos: `tests/test_robustness.cpp` (instrumentación de asignaciones y métricas).
- Sin duplicación de lógica: las pruebas ejercitan el mismo runtime que B24.
- La corrección de parada se aplicó en la regla única de `FamilyBench`, no en el
  test.
