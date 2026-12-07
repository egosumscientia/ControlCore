# Consolidación científica IV-E

**Fecha:** 2026-12-07 · **Base:** `5e92585` · **Alcance:** cierre de las 65 filas pendientes mediante referencias ya verificadas, derivaciones formales y clasificación explícita de contratos de software.

## 1. Definiciones formales

**F14 — cobertura.** Sea una ventana `W`, una población `P` de activos y, para cada activo `i`, un conjunto medible `O_i ⊆ W` de tiempos observados. Se definen:

- cobertura de exposición: `E = Σ_i |O_i| / (|W|·|P|)`;
- cobertura cronológica: `C = |∪_i O_i| / |W|`.

`E` y `C` coinciden si los activos no se solapan y `P` es la población observada; difieren cuando hay solapamiento o población declarada. Ambas son cotas en `[0,1]`; el denominador es la exposición máxima, no la suma de duraciones. La prueba `test_coverage_exposure_and_chronological_union_are_distinct` verifica un caso con dos activos solapados al 50 %. No se atribuye el estimador a una fuente estadística: es una definición de teoría de la medida.

**D02 — RMS.** `X_rms = sqrt((1/T)∫_0^T x²(t)dt)`; para segmentos constantes, `sqrt(Σ x_i² Δt_i / Σ Δt_i)`. Es la norma `L²` normalizada por la duración, no la desviación estándar.

**T01 — ARX.** El modelo `y_k = a·y_{k−1} + b·u_{k−1} + c` se escribe `y = Φθ + e`, con `Φ_k = [y_{k−1}, u_{k−1}, 1]` y `θ=[a,b,c]ᵀ`; el estimador OLS es `θ=(ΦᵀΦ)⁻¹Φᵀy` (FNC §3.2, ec. (3.2.3)). La estructura ARX es una elección de modelo, no una ley física.

**H05 — disponibilidad y MTBF.** Con tiempo observado `T`, tiempo en marcha `U` y `n` fallos, `A=U/T`; `MTBF=(T−tiempo de reparación)/n` si hay censura, o `T/n` sin censura. Son estimadores descriptivos de la muestra; no se declara inferencia poblacional.

**A08 — agregación multieje.** Para ejes con pares máximos `T_i` y velocidad común `ω`, la envolvente conservadora es `T_env=Σ T_i` y `P_env=T_env·ω`. Es una cota superior, no una suma de potencias instantáneas.

**F10 — dominio del integrador.** Euler explícito es estable para `|1+hλ|≤1` (FNC §11.3); el paso y la inercia deben declararse. El modelo exige inercia justificada y marca la salida fuera de la envolvente; no se infiere un dominio físico no declarado.

**U01 — geometría afín.** Una transformación afín `x' = A x + b` es invertible si `det(A)≠0`; el área se transforma por `|det(A)|`; la intersección y la distancia a segmento se calculan en coordenadas transformadas. Es geometría euclídea, no una ley física.

## 2. Parámetros identificables

**F05, M13, D04, A01, A05.** La formulación está cerrada: `P_cu=I²R`, `P_pérdida=P_out(1/η−1)`, `ΔT=RP(1−e^{−t/τ})`, `F=mg(μcosθ+sinθ)`, `T=Fr/(rη)`, `T=Jα+T_f`. Los valores `η`, `R_th`, `C_th`, `μ`, masas y contrapesos son **parámetros a identificar** con datos de fabricante o ensayo. Se aceptan como formulaciones con limitación de datos, no como modelos calibrados. No se inventan valores.

## 3. Máquinas DC y paso a paso

**M03/M04 — campo y serie.** La ley de tensión del campo es `L_f di_f/dt = v_f − R_f i_f`; la del inducido `L_a di_a/dt = v_a − R_a i_a − K_e φ(i_f) ω`. La saturación se representa por `φ(i)=tanh(i/i_sat)` o una tabla monótona; es una aproximación declarada, no una curva de fabricante. La serie suma `R_a+R_s` y `L_a+L_s`, con `i_a=i_f`. Kirtley Notes 6 §1 da el modelo lineal y la conexión; la extensión dinámica es la ecuación de Kirchhoff.

**M09 — paso a paso.** Con `L_k(θ)=L_0+ΔL cos(n_r θ−δ_k)`, `λ_k=L_k i_k+λ_m cos(n_r θ−δ_k)` y coenergía `W'=½L_k i_k²+i_k λ_m cos(...)`, el par es `T=Σ ∂W'/∂θ`. La conmutación de fases y el detent son la realización de ese principio; el modelo no afirma un mapa de fabricante.

**M12 — fricción.** `J dω/dt=T_e−T_l−bω−T_d tanh(ω/ε)`; `tanh` regulariza Coulomb en `ω=0`. Es una elección numérica declarada; `ε` es un parámetro de suavizado, no una constante física.

## 4. Control de inducción, síncrona y SRM

**C09 — V/f.** Para flujo aproximadamente constante, `V/f ≈ cte`; la implementación usa `m = vf_boost+(1−vf_boost)·min(1,|f|/f_nom)`, con `f = p·ω_ref + slip + trim`. El deslizamiento `slip=k_slip·i_q` y el trim de velocidad corrigen el error estacionario. Se deriva del modelo de inducción de Kirtley Notes 10 §3 y de la relación de flujo; no es un control óptimo.

**C10 — campo síncrono.** El lazo de campo es `v_f=R_f i_f*+k_p e_f+k_i∫e_f dt`, con saturación `[0,V_bus]`. Se deriva de `L_f di_f/dt=v_f−R_f i_f` y del modelo síncrono de Kirtley Notes 9; los límites de excitación son declarados.

**C11 — SRM.** La ventana `[turn_on,turn_off]` y la histéresis de corriente `±Δi` realizan el par `T=∂W'/∂θ` de AUTOMATIKA 2002. La ley de conmutación es una decisión de control; no se declara óptima.

## 5. Sensores, fallas y puentes

**E05 — sensor.** `y = sat(g·x+offset)` y `dy_f/dt=(x−y_f)/(2πf_c)`; el ruido es una entrada declarada. Gubner §7 y FBS §11.5 cubren el filtro y el muestreo; la densidad de ruido es un dato de simulación.

**E06 — encoder.** La decodificación A/B usa la tabla de transiciones Gray: `00→01→11→10` (o inversa) incrementa/decrementa; una transición inválida se rechaza. La ventana de índice valida el cruce. Es lógica digital formal, no una ecuación física.

**P06 — fallas.** Un interruptor abierto impone `i=0` en la rama; un corto impone `v=0`; el diodo abierto elimina el camino de rueda libre. Son modelos topológicos de falla, derivados de KCL/KVL y de la estructura de la rama.

**P09 — puente multifase.** Cada fase se gobierna por una media rama; la corriente de fase y el par agregado son la suma de ramas. Perreault lec. 17/23 da la media rama; AUTOMATIKA 2002 da el par SRM. El puente específico es una realización topológica.

## 6. Actuador lineal y bobinado

**E04 — actuador lineal.** `m dv/dt=F−c v`, `dx/dt=v`, con `v∈[−v_max,v_max]` y `x∈[0,carrera]`. Es la segunda ley de Newton con saturación y frontera; la perturbación fuerza-velocidad es una entrada declarada.

**A07 — bobinado.** `r=v/ω` para `ω≠0`, `T=F·r`, y `r_min` cuando `ω→0`. La relación es cinemática; el radio mínimo es una convención para evitar singularidad. No se declara un modelo de web industrial.

## 7. Fuentes, cargas, contratos y convenciones

**P01/P11.** Thévenin `v=v_th−R_th i`, fuente senoidal y KCL/KVL promediado; las perturbaciones programadas son entradas de simulación. **E01/E02.** Cargas `T_l=cte`, `T_l=bω`, `T_l=cω²`; carga eléctrica `P=V²/R` o `P=cte` con `R=V²/P`. **C12.** `ω_i=r_iω_m`, `θ_i=r_iθ_m+o_i`; la parada de grupo es una transición de estado, no una ecuación de MR. **A09.** Euler `x_{k+1}=x_k+h f` y proyección `ω←max(0,ω)`; la proyección es una decisión numérica. **V01/V02.** Aceptación por tolerancia absoluta y simulación de primer orden con ruido declarado; la estadística es descriptiva. **X04.** `|i_dq|=sqrt(i_d²+i_q²)` y escalado ADC; no se declara conformidad IEC.

**F19.** Una sola conversión de escala; `i=A_per_V·v` y `T=°C_per_V·v+offset`; SI §2.3.3. **F22.** Intervalo cerrado `[min,max]`; saturación sólo si `x<min` o `x>max`. **F27.** El error de seguimiento se define sólo con referencia de posición; en velocidad no hay referencia válida. **F33.** `raw=clamp(v/5,0,1)·65535`. **F34.** `θ=mod(round(θ,3),360)`; `360≡0` por periodicidad.

## 8. Contratos de software excluidos (F)

Las siguientes filas no contienen una formulación científica contrastable; se excluyen del alcance científico y se verifican por contrato/prueba interna:

`P12` validación de esquema; `E07` temporización virtual ADC/PWM; `E08` suite de emulación integrada; `E10` adaptadores de medición; `N02` banco cinemático sintético; `C20` runtime/scan; `D05` regla de selección por catálogo; `H01` reloj y calidad de adquisición; `H04` definiciones de operación; `H08` comparación estructural; `H11` exportación/serialización; `U03` bindings de presentación; `X07` contratos espaciales; `X09` validación de configuración.

## 9. Protocolo Modbus

**X03.** La especificación Modbus V1.1b3 (2012), funciones 03/16 y excepciones, fija el formato de PDU, dirección, cantidad y límites de registro. La cuantización `x10` y la saturación son una convención de perfil declarada; no se declara conformidad de interoperabilidad.

## 10. Filas que permanecen E

`F24`, `F29`, `F39`, `C13`, `C14`, `C15`, `C17`, `C18`, `E09`, `X08`, `X10`. Dependen de IEC 61800/61131-3/60848/61508, ISO 13849, PROFINET/DCP o de la parte PROFINET del mapa de proceso; no hay edición y texto accesibles. Se excluyen del alcance aceptado y no se declara conformidad. `C14` (firmware/tareas) y `X10` (escalado Modbus/OPC UA) tienen componentes formales, pero la referencia normativa completa sigue inaccesible; se mantienen E por rigor.
