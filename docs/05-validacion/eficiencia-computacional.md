# Comparativo de eficiencia computacional en macOS

Línea base `6b6ada85312746dcfa3fdd67e718417dd08b8361`, medida en Mac mini M2, macOS 27.2.1 arm64, Python 3.15.2, PostgreSQL 18.7 y Chrome 158.0.8127.108 headless. Un proceso Uvicorn, PostgreSQL aislado por socket Unix y tráfico del navegador por loopback. Datos virtuales y clústeres desechables.

## Resultados

| Indicador | Base | Optimizado |
|---|---:|---:|
| P1 RSS pico de Python, 90.300 filas | 402,8 MiB | 48,6 MiB (−87,9 %) |
| P1 tiempo / CPU de Python, 90.300 filas | 1,434 / 1,309 s | 1,353 / 1,220 s |
| P1 archivo / WAL lógico, 90.300 filas | 44.142.372 / 5.096.120 B | 44.141.932 / 5.096.024 B |
| P2 conexiones PostgreSQL, 0/1/4 clientes | 24/36/72 | 0/12/48 |
| P2 mediana de escritura, 0/1/4 clientes | 3,70/3,32/3,95 ms | 1,00/1,08/1,15 ms |
| P3 HTTP / serializaciones WebSocket, cuatro clientes | 144 / 476 | 96 / 119 |
| P3 bytes recibidos HTTP + carga WebSocket, cuatro clientes | 972.432 | 879.612 (−9,5 %) |
| P3 CPU API / navegador, cuatro clientes | 0,30 / 0,96 CPU-s | 0,20 / 0,82 CPU-s |
| P3 RSS pico API / navegador, cuatro clientes | 45,8 / 1.358,3 MiB | 47,3 / 1.387,5 MiB |

Las ventanas de supervisión duraron 12 s por carga. Cada cliente abrió la vista autenticada en un contexto de navegador independiente. Cada ventana conservó 132 inserciones (11 muestras/s) y la adquisición a 1 Hz. La mediana base de P2 abarca la escritura de muestras con apertura de conexión. La mediana optimizada abarca el lote completo, incluido el commit. Las conexiones de salud y sincronización ajenas al escritor siguen observándose con clientes. Una segunda lectura de supervisión con el mismo código de P2/P3 registró 0/12/49 conexiones y 0/24/96 solicitudes HTTP, sin `GET /api/v1/state` durante las ventanas conectadas. El pico de RSS suma procesos y puede contar páginas compartidas varias veces. El muestreo de CPU de PostgreSQL puede perder procesos breves.

El archivado de 700, 7.000 y 90.300 filas usó 46,0, 48,6 y 48,6 MiB en Python, y escribió 335.749, 3.390.632 y 44.141.932 bytes. La primera ventana optimizada de archivo se ejecutó sin adquisición, por lo que su volumen difiere de las 1.140 filas iniciales de la base. Los bytes JSONL pueden variar con las marcas de tiempo. El volumen WAL es lógico. La E/S física y la variabilidad de los cambios pequeños de tiempo y CPU quedan pendientes.

En P4 se reaplicó el bloque Python de conversiones sobre 2.000 snapshots de dos ejes DC/PMDC a 100 rpm, con diez repeticiones por medición y cinco mediciones. La mediana de 20.000 evaluaciones fue 14,17 ms al convertir y 3,27 ms al copiar los valores numéricos equivalentes. Los 20.020 snapshots C++ completos del perfil anterior sumaron 96,63 ms. Aun sumando su costo íntegro a la diferencia del bloque Python, la oportunidad representa aproximadamente el 0,43 % de los 25,04 s de referencia. Se conservaron los bindings y la simulación.

## Integridad y reproducción

- El archivo JSONL se escribe por bloques, se sincroniza y se relee para verificar SHA-256. La publicación durable precede a la transacción confirmada de registro y borrado. Las ejecuciones de retención de una instalación se serializan. PostgreSQL rechaza el borrado si una transacción concurrente cambió alguna fila seleccionada. Tras una reversión confirmada, se elimina el archivo publicado y se sincroniza el directorio. Si se pierde la respuesta del commit, una nueva conexión toma el mismo bloqueo de retención y verifica el identificador del archivo en PostgreSQL antes de decidir. Si la verificación falla, se conserva el archivo y la excepción identifica el caso para conciliación manual. La durabilidad se comprobó en laboratorio local, sin calificar almacenamiento independiente de producción.
- El escritor histórico reutiliza la conexión en su hilo, confirma cada lote como unidad y restablece la conexión después de un fallo. Sigue registrando huecos conforme a la política de adquisición. La supervisión mantiene salud y alarmas por HTTP, recurre a HTTP para estado ante telemetría obsoleta y conserva la lectura explícita tras un comando.
- Se superaron dos pruebas focalizadas con PostgreSQL real (archivado concurrente, fallo de sincronización y cambio concurrente, reutilización, rollback y reconexión), cinco pruebas de API/históricos y cinco de supervisión React. La comprobación TypeScript y la construcción Vite finalizaron correctamente.
- Los ZIP locales `.controlcore/efficiency-baseline-6b6ada8.zip` y `.controlcore/efficiency-comparison-6b6ada8.zip` contienen datos y ejecutables de medición. Extraer el ZIP comparativo en una ruta corta bajo `/private/tmp`. Desde una copia del árbol objetivo con el módulo pybind11 y el frontend compilados, nodo y dependencias disponibles, ejecutar `/ruta/ControlCore/.venv/bin/python -B /private/tmp/<ruta-corta>/run.py`. El argumento `archive-only` repite los tres cortes sin navegador ni adquisición periódica. El argumento `supervision-only` termina después de las fases con navegador. El arnés usa la fixture B40 de 14.000 minutos y siete magnitudes para el archivo. Los datos completos incluyen CPU, RSS, latencia, escrituras, tráfico y hashes de los binarios utilizados.

La corrección posterior a `ee023ec` se verificó con cuatro casos focalizados en PostgreSQL real. Se cubrieron éxito concurrente, rollback por fallo de sincronización y cambio concurrente, pérdida simulada de la respuesta de commit con y sin registro persistido, e indisponibilidad de la verificación.
