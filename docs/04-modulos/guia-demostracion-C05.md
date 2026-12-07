# Guía breve de demostración — CC-P01 a CC-P08

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Versión:** 1.0
**Fecha:** 2026-12-06

Abrir **Portafolio**, seleccionar la tarjeta y usar los botones. «Ejecutar
simulación» abre la estación 2D y reproduce las señales persistidas de B43;
«Detener simulación» finaliza la reproducción. «Perturbación / falla» ejecuta el
protocolo B46 de falla y muestra su veredicto. «Informes» abre R-ESP-01 y
permite PDF/CSV.

| Proyecto | Condición inicial | Operaciones | Resultado esperado |
|---|---|---|---|
| CC-P01 Bombeo | Motor y bomba detenidos; depósito disponible | Abrir, simular, exportar PDF | Motor e impulsor giran; caudal 12 L/min; plano y series en el informe |
| CC-P02 Transportadora | Banda y producto en reposo | Simular, observar producto | Producto y banda avanzan con la velocidad simulada; rodillo gira |
| CC-P03 Ventilación | Ventilador detenido; compuerta cerrada | Simular | Ventilador gira; conducto muestra flujo de 3.000 L/min; compuerta en estado operativo |
| CC-P04 Elevación | Carga en posición alta | Simular | Tambor y polea giran; carga desciende con la velocidad del tambor |
| CC-P05 Aire comprimido | Compresor detenido; depósito a presión de modelo | Simular | Rotor gira; nivel del depósito refleja 2 bar; válvula en estado operativo |
| CC-P06 Bobinadora | Bobinas en reposo | Simular | Tambores giran; material continuo avanza a 1.000 mm/s |
| CC-P07 Mesa de posicionamiento | Carro en cero | Simular | Husillo gira; mesa avanza según paso 5 mm/rev |
| CC-P08 Máquina multieje | Ejes en cero | Simular | Ejes X/Y se desplazan coordinadamente; motores giran |

Para cada proyecto: «Puesta en marcha» ejecuta el protocolo nominal y
«Perturbación / falla» el protocolo con pérdida de sensor. «Restaurar» recupera
la revisión de referencia sin borrar el historial.
