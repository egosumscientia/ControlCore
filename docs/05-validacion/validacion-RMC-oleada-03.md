# Validación RMC — Oleada 03

**Proyecto:** ControlCore · **Empresa:** makeAutomatic
**Línea base:** `72a27cc`
**Fecha:** 2026-12-10
**Alcance:** RMC-R06 y RMC-R07. Sin mando físico, energización ni perfil de producción. No se declara conformidad normativa, seguridad funcional ni aptitud industrial.

## RMC-R06 — Control realimentado de corriente y par en DC y BLDC

**Hallazgo:** F-06. La demanda de par/corriente se convertía en duty o amplitud de modulación sin lazo interno de corriente.
**DC — corrección:** `update_dc` incorpora un PI de corriente en unidades de duty, feedforward de fuerza contraelectromotriz `Ke·φ·ω`, normalización de flujo para PM, excitación independiente/shunt/serie, límite de corriente y anti-windup con la actuación finalmente aplicada. La corriente medida se valida; si falta o no es finita, la salida es neutra e inválida. Se separan par solicitado (`Kt·φ·i_ref`) y par estimado (`Kt·φ·i_medido`), sin presentar el estimado como medición.
**BLDC — corrección:** se proyectan las corrientes de fase sobre las formas trapezoidales `fa,fb,fc` de B7: `i_eq=0,5·(fa·ia+fb·ib+fc·ic)`. El PI regula la magnitud `|i_ref|−|i_eq|` y su salida es la amplitud de seis pasos; el signo de la referencia invierte las compuertas. Esto evita singularidades en velocidad nula y conserva la conmutación durante las transiciones de sector. El par estimado es `2·Kt·i_eq`; el solicitado, `2·Kt·i_ref`.
**Ecuaciones:** `v=R·i+L·di/dt+Ke·φ·ω`; `Te=Kt·φ·i`; `J·dω/dt=Te−TL−B·ω`; BLDC `Te=Kt·Σfk·ik`; seis pasos con dos fases activas. Referencias: `EM-KIRTLEY` notas 6, 7 y 9; `EM-BLDC-ACC` ecs. (1)–(4); `CT-ASTROM-MURRAY` §11.3–§11.5 ecs. (11.16)–(11.18).
**Integración:** se preservan R01, R02 y R04 (límites dq/SVM, anti-windup). En modo par se desactiva la protección de aceleración de B15 en `FamilyBench` porque no existe perfil de velocidad de referencia; sobrecorriente, sobretensión, temperatura, sobrevelocidad y watchdog permanecen activos.
**Evidencia:** `tests/test_control.cpp`: DC con planta `L·di/dt`, seguimiento y reversión, carga; BLDC desde reposo, par positivo/negativo y proyección de fase; rechazo de corriente ausente. Resultado: **40 casos, 4 654 comprobaciones, 0 fallos**. `family_runtime` 6/134, `platform` 6/38 e `integration_link` 9/114, 0 fallos.
**Limitaciones:** el firmware DC de un solo puente conserva su sensor unipolar (F-17); no se validó en hardware. El par estimado es de modelo, no medido. El frenado regenerativo BLDC de alta velocidad depende del camino de potencia/absorción, no de este lazo.

## RMC-R07 — Debilitamiento de campo y envolvente par-velocidad

**Hallazgo:** F-07. La asignación MTPA solo consideraba `id²+iq²≤Imax²`; no había transición a debilitamiento de campo, MTPV ni detección de regiones sin solución por tensión.
**Corrección:** `solve_pmsm_operating_point()` resuelve la asignación PMSM con las dos restricciones, usando el límite dinámico de R02 `Vmax=min(maxV, 0,5·Vbus·min(m,2/√3))`, `Rs`, saliencia, velocidad eléctrica, `λ` y el límite de desmagnetización `minimum_d_current_a`.
1. Si el punto MTPA de R08.2 cumple tensión y desmagnetización, se conserva (región MTPA).
2. Si el par es alcanzable pero la tensión no, se recorren puntos `id` hacia valores negativos sobre la curva de par `iq(id)=T/(1,5p(λ+(Ld−Lq)id))`; se elige el de menor corriente que cumple corriente, tensión y desmagnetización (debilitamiento).
3. Si el par no es alcanzable, se maximiza el par en el sentido solicitado bajo la elipse de tensión y el círculo de corriente. Para cada `id`, la tensión es una cuadrática en `iq`; se interseca su intervalo factible con `|iq|≤√(Imax²−id²)`. El máximo incluye la frontera MTPV donde ambas restricciones están activas.
4. Par nulo a alta velocidad usa `iq=0` y el `id` negativo mínimo que reduce la FEM; si no existe, la región es infactible.
5. Sin punto factible, la salida es neutra e inválida, se marca saturación y no se generan referencias ficticias.
**Ecuaciones:** `vd=Rs·id−ωe·Lq·iq`; `vq=Rs·iq+ωe·(Ld·id+λ)`; `Te=1,5·p·[λ·iq+(Ld−Lq)·id·iq]`; `id²+iq²≤Imax²`; `vd²+vq²≤Vmax²`. Cuadrática de tensión en `iq`: `a·iq²+b·iq+c≤0`, con `a=Rs²+ωe²Lq²`, `b=2Rsωe(λ+(Ld−Lq)id)`, `c=Rs²id²+ωe²(Ld id+λ)²−Vmax²`. Referencias: `EM-KIRTLEY` ch. 7 ecs. (17)–(19); `M-FNC` §3.2/§6.2; `PE-PERREAULT` lec. 20 para el límite lineal SVM.
**Evidencia:** `tests/test_control.cpp`, casos `pmsm_field_weakening_and_voltage_envelope` y `pmsm_mtpv_maximum_torque_and_bus_variation`: SPM/IPM, saliencia positiva/negativa, por debajo y por encima de la velocidad base, par positivo/negativo/nulo, bus 20/24/28 V, límite de desmagnetización y región sin solución a 2000 rpm. En MTPV se verifica `|I|=Imax`, `V≈Vmax` y multiplicadores KKT no negativos; no se usa un barrido discreto como única prueba. Resultado: **42 casos, 4 708 comprobaciones, 0 fallos**; `family_runtime` 6/134, `platform` 6/38, `integration_link` 9/114, 0 fallos.
**Costo host:** `bench_mtpa`: MTPA con bisección ~0,977 µs/actualización; debilitamiento ~0,945 µs; MTPV ~2,478 µs; ruta saturada ~0,073 µs. Sobre 1 ms, MTPV es ~0,25 % del período. Medición de CPU host, no WCET ni jitter.
**Antes/después:** antes la velocidad máxima declarada no era alcanzable y no había frontera de tensión; después la asignación respeta corriente y tensión, transita MTPA→FW→MTPV y responde de forma segura en regiones infactibles.
**Limitaciones:** la factibilidad es estacionaria; no se resuelven transitorios dinámicos de tensión, saturación magnética ni datos de fabricante. El debilitamiento se implementó y validó para PMSM; en la síncrona de rotor excitado la reducción de flujo requiere actuar sobre la corriente de campo, aplicabilidad verificada pero no implementada en esta oleada. No se ejecutó HIL ni banco físico.

## RMC-R07.1 — Síncrona de campo devanado

**Hallazgo:** la excitación de la síncrona permanecía fija y no existía debilitamiento coordinado con la corriente estatórica.
**Modelo y ecuaciones:** `ψd=Ld·id+Lmd·if`; `ψq=Lq·iq`; `ψf=1,5·Lmd·id+Lf·if`; `vd=Rs·id−ωe·ψq`; `vq=Rs·iq+ωe·ψd`; `vf=Rf·if+dψf/dt`; `Te=1,5·p·[Lmd·if·iq+(Ld−Lq)·id·iq]`. La excitación se limita a `[if_min, if_nom]` y el convertidor de campo a `if·Rf≤Vbus`. Referencias: `EM-KIRTLEY` ch. 7 y notas 9; `CT-BONGIORNO` §3.2.4; `CT-ASTROM-MURRAY` §11.3–11.5; `M-FNC` §3.2/§6.2.
**Asignación:** primero se conserva la excitación nominal y `id=0`. Si la tensión no lo permite, se reduce `if` manteniendo `id=0` hasta el mayor valor factible: esto preserva el margen de corriente estatórica y el punto del convertidor de campo. Si la reducción de excitación es insuficiente, se habilita `id<0` y se elige el punto de menor pérdida total `1,5·Rs(id²+iq²)+Rf·if²` entre los factibles. Para demandas inalcanzables se maximiza el par bajo corriente estatórica, tensión, excitación y límite de desmagnetización. Sin punto factible se devuelve salida neutra inválida.
**Lazos:** el PI de campo sigue la referencia seleccionada, con límite de tensión de campo y anti-windup; el lazo dq recibe el flujo medido `Lmd·if` como feedforward. La pérdida de realimentación de campo invalida la salida y no se sustituye por un valor ficticio. La protección de pérdida de campo de B15 permanece activa; `if_min` debe ser compatible con su umbral.
**Evidencia:** `tests/test_control.cpp`, caso `synchronous_field_weakening_coordinates_stator_and_field`: excitación nominal bajo la base (500 rpm), reducción de `if` a 3500 rpm con par 0,1 N·m conservado, par negativo, bus 20/24/28 V y pérdida de campo. Resultado: **43 casos, 4 728 comprobaciones, 0 fallos**; `family_runtime` 6/134, `platform` 6/38, `integration_link` 9/114, 0 fallos.
**Costo host:** ~0,242 µs/actualización a 3500 rpm con debilitamiento, medido en host; no es WCET ni jitter.
**Limitaciones:** factibilidad estacionaria; la dinámica del devanado de campo no se simula dentro del asignador; no se modela saturación magnética ni límites térmicos del campo; no se ejecutó HIL ni banco físico.
