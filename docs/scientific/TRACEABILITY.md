# Trazabilidad científica — matriz IV y biblioteca autorizada

**Fecha:** 2026-12-07 · **Intervención:** IV-E · **Base:** `5e92585`

**Cobertura:** 151/151 filas clasificadas. Contrastadas y conformes: 108; con discrepancias: 0; parcialmente contrastadas: 0; sin respaldo suficiente: 0; fuente indispensable inaccesible: 11; no aplicables: 32. Cada fila enlaza una referencia específica consultada (sección/ecuación/página) y una derivación; las filas `E` declaran el eslabón normativo que falta. No se declara validación experimental.

**Claves de evidencia:** EV01–EV31 se detallan en [`CONTRAST.md`](CONTRAST.md); EV32 remite a [`CONSOLIDATION.md`](CONSOLIDATION.md). EV24 identifica ausencia de texto autorizado específico. Las filas `F` son contratos de software o presentación, justificados en CONSOLIDATION §8; las `E` son requisitos normativos sin edición/texto.

| Fila | Estado | Evidencia | Derivación y conclusión |
| --- | --- | --- | --- |
| [F01](../05-validacion/matriz-cientifica-fundamento-iv.md#F01) | A — Contrastada y conforme | EV15, EV17 | a_lineal/r_accionamiento produce α [rad/s²]; J·α [N·m] es compatible con el término de fricción. La conversión cinemática y el análisis dimensional cierran. |
| [F02](../05-validacion/matriz-cientifica-fundamento-iv.md#F02) | A — Contrastada y conforme | EV15 | Trabajo virtual τᵀθ̇=FᵀV. Con e=θf−rθm−o, las cargas (+T en seguidor, −rT en maestro) dan potencia T(ωf−rωm)=Tė; el balance se cumple para todo r. |
| [F03](../05-validacion/matriz-cientifica-fundamento-iv.md#F03) | A — Contrastada y conforme | EV01 | Park de amplitud invariante: Σiabc²=3/2(id²+iq²) y P=3/2(vd id+vq iq). El nodo de cobre debe inyectar 3/2·R(id²+iq²), no R(id²+iq²). |
| [F04](../05-validacion/matriz-cientifica-fundamento-iv.md#F04) | A — Contrastada y conforme | EV01 | La transformada usa θr=pθm; la regla de la cadena obliga a ωe=pωm en los términos cruzados. Kirtley define el marco ligado al rotor con pθm. |
| [F05](../05-validacion/matriz-cientifica-fundamento-iv.md#F05) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §2: formulación cerrada; η y Rth son parámetros a identificar, no valores inventados. |
| [F06](../05-validacion/matriz-cientifica-fundamento-iv.md#F06) | A — Contrastada y conforme | EV13, EV14 | Euler: u_{i+1}=u_i+h·f(t_i,u_i); estabilidad absoluta exige |1+hλ|≤1. Polos y márgenes del lazo discreto se evalúan con FBS §10.3. |
| [F07](../05-validacion/matriz-cientifica-fundamento-iv.md#F07) | A — Contrastada y conforme | EV15 | η=Pout/Pin ⇒ Ppérdida=Pout(1/η−1). MR §8.9.1 da τgear=ηGτmotor; la pérdida es no negativa y el signo depende del flujo de potencia. |
| [F08](../05-validacion/matriz-cientifica-fundamento-iv.md#F08) | A — Contrastada y conforme | EV17 | uc²(y)=Σ(∂f/∂xi)²u²(xi) y, con correlación, +2ρij u(xi)u(xj)∂f/∂xi∂f/∂xj (GUM ec. 10 y 13). El Jacobiano completo y los estados de cobertura implementan esa ley. |
| [F09](../05-validacion/matriz-cientifica-fundamento-iv.md#F09) | A — Contrastada y conforme | EV16 | NASA: CW=cp·Tt2[(CPR)^((γ−1)/γ)−1]/ηc. Con propiedades de gas el modo isentrópico es el predeterminado; sin ellas se conserva flow_work, declarado como aproximación de baja razón de presiones. Caso 100→300 kPa: 2857,14 → 1843,69 W. |
| [F10](../05-validacion/matriz-cientifica-fundamento-iv.md#F10) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §1: Euler estable |1+hλ|≤1; inercia y dominio declarados; fuera de envolvente se marca. |
| [F11](../05-validacion/matriz-cientifica-fundamento-iv.md#F11) | A — Contrastada y conforme | EV14, EV17 | Muestreo 0..T con paso final parcial y aborto tras la muestra. La regla de aceptación es aceptación simple (JCGM 106 §8.2); no usa banda de guarda (§8.3), lo que se declara. |
| [F12](../05-validacion/matriz-cientifica-fundamento-iv.md#F12) | A — Contrastada y conforme | EV07 | P=V·I y E=ΣP·Δt por identidad eléctrica; la identidad completa (sesión, instalación, equipo, eje, instante) evita mezclar series. |
| [F13](../05-validacion/matriz-cientifica-fundamento-iv.md#F13) | A — Contrastada y conforme | EV18, EV19 | Cuantil continuo con h=(n−1)p e interpolación lineal; PostgreSQL §9.21 define percentile_cont con interpolación entre elementos adyacentes. |
| [F14](../05-validacion/matriz-cientifica-fundamento-iv.md#F14) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §1: E=Σ|O_i|/(|W||P|), C=|∪O_i|/|W|; definición de medida, con prueba de solapamiento. |
| [F15](../05-validacion/matriz-cientifica-fundamento-iv.md#F15) | A — Contrastada y conforme | EV20, EV26 | log cosh x=|x|+log(1+e^(−2|x|))−log 2 evita el desbordamiento (DLMF §4.2/§4.28). AUTOMATIKA 2002 define Wco=∫Ψdi y T=∂Wco/∂θ; el mapa tanh cumple ambas relaciones con Ψ=L i_sat tanh(i/i_sat). |
| [F16](../05-validacion/matriz-cientifica-fundamento-iv.md#F16) | A — Contrastada y conforme | EV15 | La muestra se captura antes de avanzar y se etiqueta t_ms=k; el estado y los pares pertenecen al mismo instante. El muestreo discreto sigue FBS §11.5. |
| [F17](../05-validacion/matriz-cientifica-fundamento-iv.md#F17) | A — Contrastada y conforme | EV14 | Acumular el resto garantiza Σ advance_ms(ni)=advance_ms(Σni); el scan es un paso discreto de Euler sobre el horizonte. |
| [F18](../05-validacion/matriz-cientifica-fundamento-iv.md#F18) | A — Contrastada y conforme | EV13, EV14 | C(z)=kp+ki·h·z/(z−1)+kd(z−1)/(h·z) es el PID ideal (FBS ec. 11.4) con integral y derivada backward (ecs. 11.17–11.18). El retardo de planta se simula en la historia de mando. |
| [F19](../05-validacion/matriz-cientifica-fundamento-iv.md#F19) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: una sola conversión de escala; SI §2.3.3; la validación de placa es limitación experimental. |
| [F20](../05-validacion/matriz-cientifica-fundamento-iv.md#F20) | A — Contrastada y conforme | EV14 | La iteración de punto fijo converge si |g'(p)|<1; con g'=−1 no es contracción. La media amortiguada restaura la contracción (FNC §4.2, obs. 4.2.1 y teorema 4.2.1). |
| [F21](../05-validacion/matriz-cientifica-fundamento-iv.md#F21) | A — Contrastada y conforme | EV07 | P=V²/R ⇒ R=V²/P; la resistencia equivalente mínima ocurre en Vmin, no en Vmax. La relación P=V²/R está en Perreault lec. 21. |
| [F22](../05-validacion/matriz-cientifica-fundamento-iv.md#F22) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: intervalo cerrado [min,max]; saturación sólo estrictamente fuera. |
| [F23](../05-validacion/matriz-cientifica-fundamento-iv.md#F23) | A — Contrastada y conforme | EV29, EV10 | La media de media rama es v=d·Vdc y m=Vpk/(Vdc/2). El límite lineal es Vdc/√3, es decir m=2/√3; voltage_to_svm lo admite y el banco usa SpaceVector. A 24 V la fase máxima pasa de 12 a 13,856 V (+15,47 %). |
| [F24](../05-validacion/matriz-cientifica-fundamento-iv.md#F24) | E — Fuente indispensable inaccesible | EV21 | El desequilibrio relativo a la media es alcanzable, pero el umbral y la confirmación pertenecen a IEC 61800/61508; no hay edición registrada ni texto accesible. |
| [F25](../05-validacion/matriz-cientifica-fundamento-iv.md#F25) | A — Contrastada y conforme | EV10 | En un puente diferencial las corrientes de rama son opuestas; evaluar la rama B con −Iload es la aplicación directa de KCL/KVL. El dead time selecciona el diodo correcto. |
| [F26](../05-validacion/matriz-cientifica-fundamento-iv.md#F26) | A — Contrastada y conforme | EV08, EV09 | En el buck, durante la rueda libre el nodo de conmutación queda a 0 V y el diodo bloquea Vin, no Vout; en modo síncrono conduce el MOSFET. La pérdida de conmutación sigue Perreault lec. 15 y la recuperación inversa lec. 38. |
| [F27](../05-validacion/matriz-cientifica-fundamento-iv.md#F27) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: el error de seguimiento exige referencia de posición; en velocidad no se evalúa. |
| [F28](../05-validacion/matriz-cientifica-fundamento-iv.md#F28) | A — Contrastada y conforme | EV13, EV14 | El primer intervalo debe ser el periodo de scan declarado; el muestreo periódico con paso h está en FBS §11.5 y FNC §6.2. |
| [F29](../05-validacion/matriz-cientifica-fundamento-iv.md#F29) | E — Fuente indispensable inaccesible | EV21 | La auto-transición no debe reiniciar el temporizador si el destino ya está activo; la semántica SFC pertenece a IEC 61131-3/60848, sin edición ni texto registrados. |
| [F30](../05-validacion/matriz-cientifica-fundamento-iv.md#F30) | A — Contrastada y conforme | EV28, EV15 | Una ventana M/T fuera de plausibilidad devuelve Invalid y no el valor retenido. KTU 2020 define M/T; la ventana de plausibilidad es una regla de validez del contrato, no una ecuación de la fuente. |
| [F31](../05-validacion/matriz-cientifica-fundamento-iv.md#F31) | A — Contrastada y conforme | EV13, EV14 | La planta debe avanzar por el tiempo transcurrido entre scans, no por el scan nominal; el muestreo y la retención de entradas siguen FBS §11.5. |
| [F32](../05-validacion/matriz-cientifica-fundamento-iv.md#F32) | A — Contrastada y conforme | EV15 | P=τ·ω; P<0 indica potencia mecánica entrante y por tanto frenado. MR §8.9.1 discute los cuadrantes τω<0. |
| [F33](../05-validacion/matriz-cientifica-fundamento-iv.md#F33) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: raw=clamp(v/5,0,1)·65535; saturación de rango. |
| [F34](../05-validacion/matriz-cientifica-fundamento-iv.md#F34) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: θ=mod(round(θ,3),360); 360≡0 por periodicidad. |
| [F35](../05-validacion/matriz-cientifica-fundamento-iv.md#F35) | A — Contrastada y conforme | EV19 | FIPS 180-4 §6.2.2 respalda SHA-256 y 17 dígitos evitan la colisión. JCS no es requisito: el payload es un formato propio con `;`, no JSON; se documenta el formato y no se atribuye a RFC 8785. |
| [F36](../05-validacion/matriz-cientifica-fundamento-iv.md#F36) | A — Contrastada y conforme | EV10 | Con el puente deshabilitado, los diodos antiparalelos devuelven la corriente al raíl; la salida queda en −(Vbus+2Vd). El inversor promedio resta el neutro flotante (media de fases). |
| [F37](../05-validacion/matriz-cientifica-fundamento-iv.md#F37) | A — Contrastada y conforme | EV15 | Equilibrio estático: τ=JᵀF (MR ec. 5.26). A ω=0 el freno debe aplicar −Text, saturado en ±Tn; un T·sign(ω) nulo no sostiene carga. |
| [F38](../05-validacion/matriz-cientifica-fundamento-iv.md#F38) | A — Contrastada y conforme | EV28, EV15 | Velocidad=Δcuentas/(resolución·Δt desde la última muestra aceptada). KTU 2020 define M/T; Δt entre marcas es equivalente a M2/fc; MR documenta el encoder. |
| [F39](../05-validacion/matriz-cientifica-fundamento-iv.md#F39) | E — Fuente indispensable inaccesible | EV21 | DCP usa Option(1)+Suboption(1)+BlockLength(2 big-endian)+BlockInfo(2)+valor. La especificación PROFINET autorizada no tiene edición ni texto registrado; el golden interno no sustituye la cláusula. |
| [F40](../05-validacion/matriz-cientifica-fundamento-iv.md#F40) | A — Contrastada y conforme | EV02, EV13 | I=(V−Ke·ω)/R (MR ec. 8.102). La demanda normalizada de corriente se convierte a duty con esa relación; el anti-windup escalar sigue FBS ec. 11.17. El anti-windup vectorial dq sigue pendiente. |
| [F41](../05-validacion/matriz-cientifica-fundamento-iv.md#F41) | A — Contrastada y conforme | EV15 | ωi=ri·ωm; si |ri·ωm| supera ωmax se rechaza antes de comandar, sin recorte silencioso. MR §8.9.1 define la relación de engranaje y la inercia reflejada. |
| [F42](../05-validacion/matriz-cientifica-fundamento-iv.md#F42) | F — No aplicable, con justificación | EV23 | seek debe integrar solo hasta el instante y stale no debe integrarse; es comportamiento de presentación y contrato de UI, sin formulación científica que contrastar. |
| [M01](../05-validacion/matriz-cientifica-fundamento-iv.md#M01) | A — Contrastada y conforme | EV01 | T(θ) y T⁻¹ mapean abc a dq; para sistema equilibrado Σx²=3/2(xd²+xq²) y P=3/2(vd id+vq iq). |
| [M02](../05-validacion/matriz-cientifica-fundamento-iv.md#M02) | A — Contrastada y conforme | EV02 | L·di/dt=V−R·i−Ke·ω; T=Kt·i; en SI Ke=Kt (MR ec. 8.102). |
| [M03](../05-validacion/matriz-cientifica-fundamento-iv.md#M03) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §3: Lf dif/dt=vf−Rf if; φ(i)=tanh(i/i_sat) declarado; Kirtley Notes 6. |
| [M04](../05-validacion/matriz-cientifica-fundamento-iv.md#M04) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §3: serie Ra+Rs, La+Ls, ia=if; saturación declarada. |
| [M05](../05-validacion/matriz-cientifica-fundamento-iv.md#M05) | A — Contrastada y conforme | EV25 | FCEM trapezoidal 120°/−120° con transiciones de 60°, par τe=(ea ia+eb ib+ec ic)/ω y conmutación de seis pasos (ACC 2022 ecs. (1)–(4)); el perfil discontinuo se corrigió. |
| [M06](../05-validacion/matriz-cientifica-fundamento-iv.md#M06) | A — Contrastada y conforme | EV01, EV03 | T=3/2·p[λf+(Ld−Lq)id]iq; cobre 3/2·R(id²+iq²). Kirtley ch. 7 ecs. (17)–(19). |
| [M07](../05-validacion/matriz-cientifica-fundamento-iv.md#M07) | A — Contrastada y conforme | EV04 | Flujos dq estator/rotor; Te=3/2·p(λdS·iqS−λqS·idS); ωslip=ω−pΩm. Kirtley ch. 10 §3.1. |
| [M08](../05-validacion/matriz-cientifica-fundamento-iv.md#M08) | A — Contrastada y conforme | EV05 | T=3/2·p(λd·iq−λq·id); transformada orientada por pθm; coenergía W' y T=∂W'/∂φ. Kirtley ch. 4 y 9. |
| [M09](../05-validacion/matriz-cientifica-fundamento-iv.md#M09) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §3: W'=½Lk ik²+ik λm cos(...); T=Σ∂W'/∂θ; conmutación y detent derivados. |
| [M10](../05-validacion/matriz-cientifica-fundamento-iv.md#M10) | A — Contrastada y conforme | EV26 | v−R·i=dλ/dt, Wco=∫Ψdi y T=∂Wco/∂θ (AUTOMATIKA 2002 ecs. (3)–(5)); el mapa tanh es una aproximación declarada. |
| [M11](../05-validacion/matriz-cientifica-fundamento-iv.md#M11) | A — Contrastada y conforme | EV26, EV14, EV20 | La tabla Ψ(θ,i), Wco=∫Ψdi y T=∂Wco/∂θ están en AUTOMATIKA 2002; la interpolación bilineal sigue FNC §5.2 y DLMF §3.3. |
| [M12](../05-validacion/matriz-cientifica-fundamento-iv.md#M12) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §3: J dω/dt=Te−Tl−bω−Td tanh(ω/ε); ε es suavizado declarado. |
| [M13](../05-validacion/matriz-cientifica-fundamento-iv.md#M13) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §2: Pcu=I²R y RC contrastados; coeficientes de hierro/mecánicos a identificar. CC-EMU 2026-12-11: T_hierro+T_ventilación se restan del eje y el calor inyectado es T·ω (`loss_torques_are_drawn_from_the_shaft_and_balance_heat`); fricción inyectada en frame (`mechanical_friction_heat_is_injected_once`). Residual: pérdida de hierro con rotor detenido no representable sin rama de pérdidas; conservada y fuera del dominio validado (`h=e=0`). |
| [P01](../05-validacion/matriz-cientifica-fundamento-iv.md#P01) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: Thévenin, fuente senoidal y KCL/KVL; perturbaciones programadas son entradas. CC-EMU 2026-12-11: pérdida de foldback = R_fb·excess·|I| en los tres sitios (`source_foldback_loss_matches_terminal_power_balance`, `dc_front_end_foldback_loss_matches_source_power`); antes se usaba excess². |
| [P02](../05-validacion/matriz-cientifica-fundamento-iv.md#P02) | A — Contrastada y conforme | EV07 | L·di/dt=Δv−R·i; E=½L·i²; P=I²R. Perreault lec. 5–6. |
| [P03](../05-validacion/matriz-cientifica-fundamento-iv.md#P03) | A — Contrastada y conforme | EV07, EV11 | KCL, C·dVc/dt=Ic, Vterminal=Vc+ESR·Ic, E=½C·Vc²; el rizado de bus sigue lec. 20. |
| [P04](../05-validacion/matriz-cientifica-fundamento-iv.md#P04) | A — Contrastada y conforme | EV11 | Modelo medio y selección instantánea de fases; Vdc de circuito equivalente y rizado I/(C·f). Perreault lec. 20. |
| [P05](../05-validacion/matriz-cientifica-fundamento-iv.md#P05) | A — Contrastada y conforme | EV07, EV08 | Promediado: buck V2=D·V1; boost V2=V1/(1−D); buck-boost V2=−D·V1/(1−D). L y corrientes portuarias. |
| [P06](../05-validacion/matriz-cientifica-fundamento-iv.md#P06) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §5: abierto i=0, corto v=0, diodo abierto elimina rueda libre; topología. |
| [P07](../05-validacion/matriz-cientifica-fundamento-iv.md#P07) | A — Contrastada y conforme | EV10 | Cuatro cuadrantes, PWM medio/explícito, caída por rama y retorno al bus. Perreault lec. 17 y 23. |
| [P08](../05-validacion/matriz-cientifica-fundamento-iv.md#P08) | A — Contrastada y conforme | EV29, EV10 | v=d·Vdc por media rama; m=Vpk/(Vdc/2). El límite lineal Vdc/√3 (m=2/√3) está implementado y el banco usa SpaceVector; la fase máxima a 24 V es 13,856 V. |
| [P09](../05-validacion/matriz-cientifica-fundamento-iv.md#P09) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §5: media rama por fase y par SRM agregado; Perreault/AUTOMATIKA. |
| [P10](../05-validacion/matriz-cientifica-fundamento-iv.md#P10) | A — Contrastada y conforme | EV30, EV11 | Chopper: PRb=D·Ppeak, RB=VDC²/Ppeak (Rata DAS 2016 ecs. (1)–(6)); la corriente media y la absorción por resistor se derivan de la topología. La inhibición a red es decisión de topología. |
| [P11](../05-validacion/matriz-cientifica-fundamento-iv.md#P11) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: KCL/KVL promediado y balance algebraico del frente; sin ecuación única adicional. |
| [P12](../05-validacion/matriz-cientifica-fundamento-iv.md#P12) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: validación de esquema y rangos es contrato de software, sin formulación científica. |
| [E01](../05-validacion/matriz-cientifica-fundamento-iv.md#E01) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: Tl=cte, bω o cω²; ley de carga declarada. |
| [E02](../05-validacion/matriz-cientifica-fundamento-iv.md#E02) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: P=V²/R o P=cte con R=V²/P; límites declarados. |
| [E03](../05-validacion/matriz-cientifica-fundamento-iv.md#E03) | A — Contrastada y conforme | EV15 | Par resistente y bobina V/R se derivan de MR §8.9; el freno de retención se modela como par externo en equilibrio estático. |
| [E04](../05-validacion/matriz-cientifica-fundamento-iv.md#E04) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §6: m dv/dt=F−cv, dx/dt=v, v y x saturados; segunda ley de Newton. |
| [E05](../05-validacion/matriz-cientifica-fundamento-iv.md#E05) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §5: y=sat(gx+offset), filtro 1/(2πfc); ruido como entrada declarada. |
| [E06](../05-validacion/matriz-cientifica-fundamento-iv.md#E06) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §5: transiciones Gray 00→01→11→10; lógica digital formal. |
| [E07](../05-validacion/matriz-cientifica-fundamento-iv.md#E07) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: temporización ADC/PWM virtual es contrato de implementación. |
| [E08](../05-validacion/matriz-cientifica-fundamento-iv.md#E08) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: suite de emulación integrada es composición de pruebas, no una ley. |
| [E09](../05-validacion/matriz-cientifica-fundamento-iv.md#E09) | E — Fuente indispensable inaccesible | EV21 | I2C/SPI/UART, registros, divisores y watchdog pertenecen a IEC 61131-3 y a las especificaciones de bus; sin edición ni texto registrados. |
| [E10](../05-validacion/matriz-cientifica-fundamento-iv.md#E10) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: adaptadores y escalado de interfaces; contrato, no formulación. |
| [N01](../05-validacion/matriz-cientifica-fundamento-iv.md#N01) | A — Contrastada y conforme | EV14 | RK4: k1..k4 y u_{i+1}=u_i+(k1+2k2+2k3+k4)/6 (FNC def. 6.4.2, ec. 6.4.14); orden 4 para EDO suave no rígida. |
| [N02](../05-validacion/matriz-cientifica-fundamento-iv.md#N02) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: banco cinemático sintético; datos de banco, no ley física. |
| [N03](../05-validacion/matriz-cientifica-fundamento-iv.md#N03) | F — No aplicable, con justificación | EV23 | La cola de eventos, el orden determinista y el reloj son arquitectura de software; no hay formulación científica que contrastar. |
| [C01](../05-validacion/matriz-cientifica-fundamento-iv.md#C01) | A — Contrastada y conforme | EV28, EV15 | Δcuentas/Δt y conversión a rpm; KTU 2020 define M/T y n=60fcM1/(ZM2). La implementación usa marcas temporales equivalentes a M2/fc. |
| [C02](../05-validacion/matriz-cientifica-fundamento-iv.md#C02) | A — Contrastada y conforme | EV27 | Bilineal s=2(z−1)/(T(z+1)) y Butterworth (Gubner §7.1 ec. (7.2), §7.3 ecs. (7.7)–(7.11)); los coeficientes biquad se derivan y coinciden con Butterworth2. |
| [C03](../05-validacion/matriz-cientifica-fundamento-iv.md#C03) | A — Contrastada y conforme | EV13 | PI discreto con saturación y anti-windup: I(tk+1)=I(tk)+ki·h·e(tk)+h/Taw·(sat(ua)−ua) (FBS ec. 11.17). |
| [C04](../05-validacion/matriz-cientifica-fundamento-iv.md#C04) | A — Contrastada y conforme | EV02, EV13 | Rampa, corriente disponible (V−Keω)/R y par neto/J se derivan de MR ec. 8.102; el plan de frenado usa la envolvente de tensión/corriente. |
| [C05](../05-validacion/matriz-cientifica-fundamento-iv.md#C05) | A — Contrastada y conforme | EV15 | Perfil trapezoidal: fases de aceleración, velocidad constante y deceleración con |(θend−θstart)v|≤θ̇lim y |(θend−θstart)a|≤θ̈lim (MR ecs. 9.14–9.24). |
| [C06](../05-validacion/matriz-cientifica-fundamento-iv.md#C06) | A — Contrastada y conforme | EV29, EV13 | PI dq y modulación; el límite vectorial se corrige con back-calculation en ambos integradores (Bongiorno ecs. (3.38)–(3.41)). El límite es circular, no el hexágono MAE completo, y se declara. |
| [C07](../05-validacion/matriz-cientifica-fundamento-iv.md#C07) | A — Contrastada y conforme | EV02, EV13 | Cascada velocidad/corriente DC: I=(V−Keω)/R y PI de velocidad con anti-windup (MR ec. 8.102; FBS ec. 11.17). |
| [C08](../05-validacion/matriz-cientifica-fundamento-iv.md#C08) | A — Contrastada y conforme | EV03, EV13 | FOC y MTPA: T=3/2·p[λf+(Ld−Lq)id]iq y locus de corriente óptima (Kirtley ecs. 22–24); PI de corriente FBS. |
| [C09](../05-validacion/matriz-cientifica-fundamento-iv.md#C09) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §4: V/f con boost, slip y trim; derivado de Kirtley Notes 10. |
| [C10](../05-validacion/matriz-cientifica-fundamento-iv.md#C10) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §4: lazo de campo RL con PI y límites declarados; Kirtley Notes 9. |
| [C11](../05-validacion/matriz-cientifica-fundamento-iv.md#C11) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §4: ventana turn-on/off e histéresis sobre T=∂W'/∂θ; AUTOMATIKA. |
| [C12](../05-validacion/matriz-cientifica-fundamento-iv.md#C12) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: ωi=riωm, θi=riθm+oi (MR §8.9.1); parada de grupo como transición. |
| [C13](../05-validacion/matriz-cientifica-fundamento-iv.md#C13) | E — Fuente indispensable inaccesible | EV21 | Umbrales eléctricos/térmicos/mecánicos, plausibilidad, persistencia y rearme pertenecen a IEC 61800/61508; sin edición ni texto. |
| [C14](../05-validacion/matriz-cientifica-fundamento-iv.md#C14) | E — Fuente indispensable inaccesible | EV21 | El orden de scan, los perfiles y la propagación de fallas son firmware; la referencia normativa (IEC 61800) no está registrada. |
| [C15](../05-validacion/matriz-cientifica-fundamento-iv.md#C15) | E — Fuente indispensable inaccesible | EV21 | Alcanzabilidad, compilación tipada, temporizadores y watchdog SFC pertenecen a IEC 61131-3/60848; sin texto autorizado. |
| [C16](../05-validacion/matriz-cientifica-fundamento-iv.md#C16) | A — Contrastada y conforme | EV02, EV15 | Envolvente DC: I=(V−Keω)/R, límites de duty [(Keω−R·Imax)/Vbus,(Keω+R·Imax)/Vbus] y aceleración/deceleración (MR ec. 8.102). |
| [C17](../05-validacion/matriz-cientifica-fundamento-iv.md#C17) | E — Fuente indispensable inaccesible | EV21 | Los umbrales y guardas por familia pertenecen a IEC 61800/60034; no hay edición registrada ni cláusulas accesibles. |
| [C18](../05-validacion/matriz-cientifica-fundamento-iv.md#C18) | E — Fuente indispensable inaccesible | EV21 | La máquina de estados y el mando supervisado se apoyan en IEC 61800/61508/61131-3; sin texto no se declara conformidad. |
| [C20](../05-validacion/matriz-cientifica-fundamento-iv.md#C20) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: runtime, scan y avance temporal; contrato de software. |
| [D01](../05-validacion/matriz-cientifica-fundamento-iv.md#D01) | A — Contrastada y conforme | EV15 | Inercia reflejada, aceleración constante, par/potencia y eficiencia a eje se derivan de MR §8.9.1. |
| [D02](../05-validacion/matriz-cientifica-fundamento-iv.md#D02) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §1: Xrms=sqrt(Σx²Δt/ΣΔt), norma L²; no desviación estándar. |
| [D03](../05-validacion/matriz-cientifica-fundamento-iv.md#D03) | A — Contrastada y conforme | EV15 | ΔE=½J(ωi²−ωf²) y t=J·Δω/T se derivan de la dinámica rotacional de MR; par constante. |
| [D04](../05-validacion/matriz-cientifica-fundamento-iv.md#D04) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §2: ΔT=RP(1−e^(−t/τ)); Rth/Cth y η a identificar. |
| [D05](../05-validacion/matriz-cientifica-fundamento-iv.md#D05) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: regla de selección por catálogo; no es ecuación científica. |
| [D06](../05-validacion/matriz-cientifica-fundamento-iv.md#D06) | A — Contrastada y conforme | EV17 | Jacobiano central y RSS de sensibilidades con entradas independientes; con correlación se añade 2ρuiuj∂f/∂xi∂f/∂xj (GUM ecs. 10 y 13). |
| [A01](../05-validacion/matriz-cientifica-fundamento-iv.md#A01) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §2: F=mg(μcosθ+sinθ), T=Fr/(rη); μ es parámetro. |
| [A02](../05-validacion/matriz-cientifica-fundamento-iv.md#A02) | A — Contrastada y conforme | EV16 | Semejanza Q∝n, H∝n², P∝n³ y P=ρgQH/η; la guía DOE de motores resume las leyes de afinidad (ec. 8-6). |
| [A03](../05-validacion/matriz-cientifica-fundamento-iv.md#A03) | A — Contrastada y conforme | EV16 | Q∝n, Δp∝n² y P∝n³ a densidad de referencia; leyes de afinidad DOE ec. 8-6. |
| [A04](../05-validacion/matriz-cientifica-fundamento-iv.md#A04) | A — Contrastada y conforme | EV16 | NASA: CW=cp·Tt2[(CPR)^((γ−1)/γ)−1]/ηc. Con propiedades de gas el modo isentrópico es el predeterminado; sin ellas flow_work QΔp/η queda como aproximación declarada de baja razón de presiones. |
| [A05](../05-validacion/matriz-cientifica-fundamento-iv.md#A05) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §2: T=gravedad neta·r/η; masa y contrapeso declarados. |
| [A06](../05-validacion/matriz-cientifica-fundamento-iv.md#A06) | A — Contrastada y conforme | EV15, EV17 | T=J·a+Tf con a=a_lineal/r_accionamiento; la relación cinemática y el análisis dimensional cierran (MR/SI). |
| [A07](../05-validacion/matriz-cientifica-fundamento-iv.md#A07) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §6: r=v/ω, T=Fr, r_min en ω→0; cinemática y convención. |
| [A08](../05-validacion/matriz-cientifica-fundamento-iv.md#A08) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §1: Tenv=ΣTi, Penv=Tenv·ω; cota superior conservadora. |
| [A09](../05-validacion/matriz-cientifica-fundamento-iv.md#A09) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: Euler y proyección ω←max(0,ω); decisión numérica declarada. |
| [A10](../05-validacion/matriz-cientifica-fundamento-iv.md#A10) | A — Contrastada y conforme | EV15 | e=θf−rθm−o; T=ke+cė; el trabajo virtual exige +T en el seguidor y −rT en el maestro (MR §5.2); F02 corregido. |
| [A11](../05-validacion/matriz-cientifica-fundamento-iv.md#A11) | F — No aplicable, con justificación | EV23 | Telemetría y proyectos sintéticos declarados; sin calibración física, no es una formulación científica. |
| [T01](../05-validacion/matriz-cientifica-fundamento-iv.md#T01) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §1: ARX y=Φθ+e, OLS θ=(ΦᵀΦ)⁻¹Φᵀy; FNC §3.2. |
| [T02](../05-validacion/matriz-cientifica-fundamento-iv.md#T02) | A — Contrastada y conforme | EV13 | PID ideal C(s)=kp+ki/s+kd·s (FBS ec. 11.4), con saturación y anti-windup (ecs. 11.16–11.18). |
| [T03](../05-validacion/matriz-cientifica-fundamento-iv.md#T03) | A — Contrastada y conforme | EV13 | Márgenes de ganancia y fase definidos sobre L(jω) (FBS §10.3); el barrido y el primer cruce son implementación. |
| [V01](../05-validacion/matriz-cientifica-fundamento-iv.md#V01) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: aceptación por tolerancia absoluta sobre simulación; regla declarada. |
| [V02](../05-validacion/matriz-cientifica-fundamento-iv.md#V02) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: primer orden con Euler, ruido con semilla y RMS; estadística descriptiva. |
| [V03](../05-validacion/matriz-cientifica-fundamento-iv.md#V03) | F — No aplicable, con justificación | EV23 | Precondiciones booleanas, agregación de veredictos y hash de evidencia son lógica de protocolo; no hay formulación científica. |
| [H01](../05-validacion/matriz-cientifica-fundamento-iv.md#H01) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: reloj, calidad y caducidad; contrato de adquisición. |
| [H02](../05-validacion/matriz-cientifica-fundamento-iv.md#H02) | A — Contrastada y conforme | EV18 | Media, extremos y cuantiles por orden de muestra; mediana y escala en NIST §1.3.5; percentile_cont en PostgreSQL §9.21. |
| [H03](../05-validacion/matriz-cientifica-fundamento-iv.md#H03) | A — Contrastada y conforme | EV07 | P=V·I concurrentes y E=ΣP·Δt; la potencia eléctrica y la integración se derivan de Perreault lec. 21. |
| [H04](../05-validacion/matriz-cientifica-fundamento-iv.md#H04) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: definiciones descriptivas de operación y eventos. |
| [H05](../05-validacion/matriz-cientifica-fundamento-iv.md#H05) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §1: A=U/T; MTBF=T/n con censura; estimador descriptivo. |
| [H06](../05-validacion/matriz-cientifica-fundamento-iv.md#H06) | F — No aplicable, con justificación | EV23 | Conteos y resúmenes por entidad son software de reporte; no hay ecuación científica. |
| [H07](../05-validacion/matriz-cientifica-fundamento-iv.md#H07) | F — No aplicable, con justificación | EV23 | Filtros, conteos e indicadores de mantenimiento son software; los datos son simulados. |
| [H08](../05-validacion/matriz-cientifica-fundamento-iv.md#H08) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: comparación estructural; no inferencia estadística. |
| [H09](../05-validacion/matriz-cientifica-fundamento-iv.md#H09) | F — No aplicable, con justificación | EV23 | La composición de los nueve informes es software documental; no hay formulación científica que contrastar. |
| [H10](../05-validacion/matriz-cientifica-fundamento-iv.md#H10) | F — No aplicable, con justificación | EV23 | Encuadre, rotación, escalas y curvas discretizadas son presentación gráfica; no hay ecuación física. |
| [H11](../05-validacion/matriz-cientifica-fundamento-iv.md#H11) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: exportación/serialización; formato de implementación. |
| [U01](../05-validacion/matriz-cientifica-fundamento-iv.md#U01) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §1: x'=Ax+b, det(A)≠0, área |det(A)|; geometría euclídea. |
| [U02](../05-validacion/matriz-cientifica-fundamento-iv.md#U02) | F — No aplicable, con justificación | EV23 | Snap, rotación, dimensiones, distribución y verificación de grafo son software de editor. |
| [U03](../05-validacion/matriz-cientifica-fundamento-iv.md#U03) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: bindings y escala/offset de presentación. |
| [U04](../05-validacion/matriz-cientifica-fundamento-iv.md#U04) | F — No aplicable, con justificación | EV23 | Reloj de simulación, integración visual y frescura por secuencia/edad son comportamiento de UI. |
| [U05](../05-validacion/matriz-cientifica-fundamento-iv.md#U05) | F — No aplicable, con justificación | EV23 | Conversión a Number, porcentajes, escalas lineales y gráficas deterministas son presentación. |
| [U06](../05-validacion/matriz-cientifica-fundamento-iv.md#U06) | F — No aplicable, con justificación | EV23 | Campos, unidades y etiquetas de métricas son presentación fiel del contrato API. |
| [U07](../05-validacion/matriz-cientifica-fundamento-iv.md#U07) | F — No aplicable, con justificación | EV23 | Porcentajes, decimales y escalas de presentación; no hay recálculo físico propio. |
| [B01](../05-validacion/matriz-cientifica-fundamento-iv.md#B01) | F — No aplicable, con justificación | EV23 | Exposición de referencias, tiempos y estados C++→Python; es una capa de binding, sin formulación científica. |
| [X01](../05-validacion/matriz-cientifica-fundamento-iv.md#X01) | F — No aplicable, con justificación | EV23 | Fixtures de ocho aplicaciones y telemetría transformada; datos sintéticos de demostración, sin calibración. |
| [X02](../05-validacion/matriz-cientifica-fundamento-iv.md#X02) | F — No aplicable, con justificación | EV23 | Comparación estructural de resultados e igualdad de insumos/modelo/experimento; no hay estimación inferencial. |
| [X03](../05-validacion/matriz-cientifica-fundamento-iv.md#X03) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §9: Modbus V1.1b3 funciones 03/16 y excepciones; x10 es convención de perfil. |
| [X04](../05-validacion/matriz-cientifica-fundamento-iv.md#X04) | A — Contrastada y conforme | EV32 | Cierre IV-E, CONSOLIDATION §7: |idq|=sqrt(id²+iq²) y escalado ADC; no se declara conformidad IEC. |
| [X05](../05-validacion/matriz-cientifica-fundamento-iv.md#X05) | F — No aplicable, con justificación | EV23 | Periodos, offsets al tick, prioridad y reloj monotónico son software de kernel. |
| [X06](../05-validacion/matriz-cientifica-fundamento-iv.md#X06) | F — No aplicable, con justificación | EV23 | Fixtures de plantas, perfiles y cronogramas son datos de simulación. |
| [X07](../05-validacion/matriz-cientifica-fundamento-iv.md#X07) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: contratos espaciales, rejilla y hit-test; UI. |
| [X08](../05-validacion/matriz-cientifica-fundamento-iv.md#X08) | E — Fuente indispensable inaccesible | EV21 | Perfil de hardware, scan, watchdog y límites de transporte; IEC 61800/61131-3 sin edición ni texto. |
| [X09](../05-validacion/matriz-cientifica-fundamento-iv.md#X09) | F — No aplicable, con justificación | EV23 | Cierre IV-E, CONSOLIDATION §8: validación de configuración y compatibilidad; contrato. |
| [X10](../05-validacion/matriz-cientifica-fundamento-iv.md#X10) | E — Fuente indispensable inaccesible | EV21 | Escalado x10, palabras de comando, mapa de registros y orden de bytes; PROFINET/Modbus sin texto autorizado. |

## Recuento por bloque

- Hallazgos F01–F42: 42 filas — A 38, B 0, C 0, D 0, E 3, F 1.
- Modelos de máquina M01–M13: 13 filas — A 13, B 0, C 0, D 0, E 0, F 0.
- Potencia P01–P12: 12 filas — A 11, B 0, C 0, D 0, E 0, F 1.
- Emulación E01–E10: 10 filas — A 6, B 0, C 0, D 0, E 1, F 3.
- Núcleo numérico N01–N03: 3 filas — A 1, B 0, C 0, D 0, E 0, F 2.
- Control C01–C18/C20: 19 filas — A 13, B 0, C 0, D 0, E 5, F 1.
- Dimensionamiento D01–D06: 6 filas — A 5, B 0, C 0, D 0, E 0, F 1.
- Aplicaciones A01–A11: 11 filas — A 10, B 0, C 0, D 0, E 0, F 1.
- Sintonización T01–T03: 3 filas — A 3, B 0, C 0, D 0, E 0, F 0.
- Puesta en marcha V01–V03: 3 filas — A 2, B 0, C 0, D 0, E 0, F 1.
- Histórico H01–H11: 11 filas — A 3, B 0, C 0, D 0, E 0, F 8.
- UI U01–U07: 7 filas — A 1, B 0, C 0, D 0, E 0, F 6.
- Bindings B01: 1 filas — A 0, B 0, C 0, D 0, E 0, F 1.
- Integración X01–X10: 10 filas — A 2, B 0, C 0, D 0, E 2, F 6.

## Regla de lectura

Una fila `A` tiene referencia específica y derivación concordante. Una fila `B` tiene referencia y una divergencia demostrada. Una fila `C` tiene al menos un componente contrastado y otro pendiente. `D` no tiene texto autorizado específico; `E` depende de una fuente indispensable inaccesible; `F` no contiene una formulación científica contrastable. Ninguna fila acredita validación experimental ni conformidad normativa.

## R24 — Observadores y control sensorless (2026-12-10)

| Formulación | Fuente y ecuación | Símbolo de implementación | Prueba | Resultado |
| --- | --- | --- | --- | --- |
| MRAS de inducción: modelos de tensión/corriente y adaptación PI | `EM-IM-SENSORLESS` §4.2.2, ecs. (53), (71)–(74); `CT-OBS-IM` ec. (42) | `InductionMrsObserver` | `induction_mras_observer_tracks_speed_and_detects_unobservability` | 95,52 vs 95 rad/s (0,55 %); frecuencia de estator nula inválida |
| SMO de síncrona de campo devanado | `EM-WRSM-SMO` ecs. (7)–(26); `CT-OBS-WRSM` observabilidad | `WoundFieldSmoObserver` | `wound_field_smo_observer_tracks_position_and_speed`; `bench_wfsm_sensorless_holds_speed_after_encoder_loss` | ±100 rad/s, error de ángulo <0,1 rad; 500 rpm sensorless |
| Flujo/EKF de SRM y posición módulo paso | `EM-SRM-EKF` ecs. (1)–(25); `EM-SRM-SENSORLESS` §3.1.1 | `SrmFluxObserver` | `srm_flux_observer_tracks_position_modulo_pitch_and_speed`; `bench_srm_sensorless_holds_speed_after_encoder_loss` | 10 rad/s, error módulo paso <0,05 rad; 90 rpm sensorless |
| FEM/ZCD de BLDC y contrato HAL | `EM-BLDC-SENSORLESS` §3.1, §4, ecs. (3)–(11) | `BldcSensorlessObserver`, `hal::PhaseVoltageInput` | `bldc_sensorless_estimates_speed_and_zero_crossings` | ±100 rad/s, error de velocidad <5 %, ángulo <0,1 rad |

## R24.5 — Resolución residual (2026-12-10)

| Formulación | Fuente y ecuación | Símbolo de implementación | Prueba | Resultado |
| --- | --- | --- | --- | --- |
| Tensión de fase promediada del inversor y MRAS en banco | `EM-IM-SENSORLESS` ecs. (53), (71)–(74); `CT-OBS-IM` ec. (42) | `ThreePhaseDriveModel` salidas `phase_*_voltage`; `FamilyBench` | `bench_induction_sensorless_holds_speed_after_encoder_loss` | 600 rpm: estimación 62,8 rad/s mecánicos, autorización y retención 600 ±45 rpm; revocada a frecuencia cero |
| Fase flotante BLDC: neutro y tensión terminal | `EM-KIRTLEY` modelo de máquina; `EM-BLDC-SENSORLESS` §3.1 | `BldcMotorModel` (`floating_phase`, terminales); `MultiPhaseDriveModel` | `bldc_floating_phase_sets_neutral_and_terminal_voltage` | i_fase flotante = 0; v_n y v_terminal coinciden con la solución analítica |
| ZCD de Schmitt y conmutación sensorless BLDC | `EM-BLDC-SENSORLESS` §3.1, §5 | `BldcSensorlessObserver`; `MotorController::update_bldc` | `bldc_sensorless_estimates_speed_and_zero_crossings`; `bldc_floating_phase_sensorless_commutation_spins` | ±100 rad/s, ángulo <0,1 rad; planta independiente: válido, >10 cruces, >20 rad/s |
| Inyección de campo WFSM en reposo y baja velocidad | `CT-OBS-WRSM` ec. (8) (matriz de inductancias), ec. (42) (inyección) | `WoundFieldInjectionObserver`; `FamilyBench` | `wound_field_injection_estimates_angle_at_standstill_and_low_speed`; `bench_wfsm_field_injection_estimates_at_standstill` | Reposo: ángulo exacto; 2 rad/s: error de ángulo <0,1 rad y de velocidad <0,3 rad/s; banco en reposo: válido y autorizado |
| Inyección de pulsos SRM y ambigüedad angular | `EM-SRM-SENSORLESS` §3.2, ecs. (1)–(12) | `SrmInjectionObserver` | `srm_pulse_injection_resolves_position_with_two_phases` | Dos fases: error <0,03 rad módulo paso; una fase: observable pero no válido por ambigüedad |

**Límites registrados:** el índice absoluto del diente SRM no es observable; la inyección SRM se validó como estimador con mapa de flujo, no con un secuenciador de pulsos sobre el convertidor; la inyección WFSM no se validó en movimiento por encima de 2 rad/s; el lazo de velocidad de seis pasos BLDC presenta una oscilación preexistente que impide declarar regulación sensorless sostenida en `FamilyBench` (la conmutación sensorless sí se validó en planta independiente); no se midió el coste en host de los nuevos estimadores (WFSM O(1) por actualización; SRM O(rejilla × fases) por pulso).

## R24.6 — Resolución definitiva de pendientes (2026-12-10)

| Formulación | Fuente y ecuación | Símbolo de implementación | Prueba | Resultado |
| --- | --- | --- | --- | --- |
| Error de corriente de seis pasos proyectado sobre la polaridad mandada | `EM-BLDC-SENSORLESS` §3.1, §5 (conmutación de seis pasos) | `MotorController::update_bldc` (`current_sign`) | `bldc_bench_spins_with_six_step_commutation`; `bldc_speed_loop_rejects_load_and_reverses`; `bench_bldc_sensorless_takes_over_after_encoder_loss` | 600 ±20 rpm, rizo <60 rpm; −300 ±30 rpm con carga 0,05 N·m; sensorless 600 ±40 rpm |
| Secuenciador de pulsos SRM y ley incremental `L=(v−Ri)Δt/Δi` | `EM-SRM-SENSORLESS` §3.2, ecs. (1)–(12) | `SrmPulseSequencer`; `SrmInjectionObserver` | `srm_pulse_sequencer_times_phases_without_overlap`; `bench_srm_pulse_injection_measures_position_through_converter` | 4,97–4,98 mH para 5 mH; una fase por instante y orden 0-1-2; 3 fases, error <0,03 rad módulo paso; retirada al mandar par |
| Inhibición del observador de flujo SRM durante los pulsos | `EM-SRM-EKF` ecs. (1)–(25) | `FamilyBench::srm_pulse_active_` | `bench_srm_sensorless_holds_speed_after_encoder_loss` | 90 ±20 rpm sostenidos sin encoder |
| Compensación de retardo y límite de dominio de la inyección WFSM | `CT-OBS-WRSM` ec. (8), ec. (42) | `WoundFieldInjectionObserver` (avance `ω·(τ_filtro+τ_demod)`); `field_injection_maximum_speed_rad_s` | `wound_field_injection_estimates_angle_at_standstill_and_low_speed`; `bench_wfsm_injection_holds_low_speed_and_hands_over`; `bench_wfsm_refuses_sensorless_without_field_signature` | 0/2/10/30 rad/s: ángulo <0,2 rad y velocidad <3 rad/s; 500 rpm con traspaso al SMO; sin firma no autoriza |
| Coste de los estimadores frente al periodo de control | Medición en host (no fuente científica) | `BldcSensorlessObserver`, `WoundFieldInjectionObserver`, `SrmInjectionObserver`, `SrmFluxObserver`, `InductionMrsObserver`, `SrmPulseSequencer` | `observers_meet_the_control_period_budget` | 0,01/0,05/2,32/1,66/0,07/0,01 µs por actualización; 144–296 bytes por instancia |

**Límites registrados:** el arranque sensorless SRM desde reposo no se valida: el traspaso inyección→flujo requiere un estimador de gradiente de corriente de baja velocidad que excede el alcance autorizado; la inyección SRM se retira al mandar par y el control normal usa la realimentación disponible. El SMO WFSM subestima la velocidad (≈8 % a 500 rpm, ≈23 % a 300 rpm) y el lazo sensorless sostiene 500 ±60 rpm, sin que se declare exactitud a 300 rpm. El rizo de par de seis pasos BLDC limita la velocidad instantánea a ±20 rpm. El coste se midió en host, no en el procesador objetivo. Sin hardware ni HIL.

## R24.7 — Resolución residual SRM y WFSM (2026-12-10)

| Formulación | Fuente y ecuación | Símbolo de implementación | Prueba | Resultado |
| --- | --- | --- | --- | --- |
| Velocidad del SMO WFSM: media del PLL y riego armónico del control equivalente | `EM-WRSM-SMO` ecs. (7)–(26); filtrado de medida como medida de implementación | `WoundFieldSmoObserver` (`reported_speed_`, `speed_filter_time_s`) | `bench_wfsm_injection_holds_low_speed_and_hands_over`; `wound_field_smo_observer_tracks_position_and_speed` | Media 62,83 vs 62,81 rad/s eléctricos (0,03 %); rizo ±4,5 % a 300 rpm; sostenimiento 300 ±20 rpm sin encoder |
| Arranque sensorless SRM desde reposo | `EM-SRM-SENSORLESS` §3.2 | Bloqueo: no se retiene implementación; se conserva `SrmPulseSequencer`/`SrmInjectionObserver` | Diagnóstico focalizado sobre `FamilyBench` y planta independiente | La conmutación forzada en lazo abierto pierde sincronismo (el rotor adelanta o retrasa el campo) y la supervisión detiene el accionamiento; se requiere un estimador de gradiente de corriente con sondeo continuo de fases inactivas |

**Límites registrados:** la velocidad instantánea del SMO oscila ±10–29 %; el valor reportado se filtra 50 ms y su media es exacta. El arranque SRM desde reposo queda bloqueado por falta de un estimador de baja velocidad con excitación intercalada, que excede la corrección mínima autorizada. Sin hardware/HIL.

## R24.8 — Arranque sensorless SRM (2026-12-10)

| Formulación | Fuente y ecuación | Símbolo de implementación | Prueba | Resultado |
| --- | --- | --- | --- | --- |
| Sondeo continuo de inductancia incremental y arranque secuenciado | `EM-SRM-SENSORLESS` §3.2, ecs. (1)–(12) | `SrmLowSpeedStartup`; `SrmPulseSequencer`; `SrmInjectionObserver` | `bench_srm_sensorless_starts_from_standstill`; `bench_srm_sensorless_starts_in_reverse_from_offset_position`; `bench_srm_sensorless_start_rejects_load`; `srm_startup_sequencer_alternates_bursts_and_measurement` | Avance 9,9 rad/s y reversa −9,5 rad/s desde reposo, con ángulos iniciales 0/0,3/0,9 rad y escalón de carga 2 mN·m; sin disparos |
| Ventana complementaria para el par inverso | `EM-SRM-SENSORLESS` §3.2 | `SrmLowSpeedStartup` (`turn_on/turn_off` intercambiados) | `bench_srm_sensorless_starts_in_reverse_from_offset_position` | Par negativo en todas las posiciones; la permutación de fases sola no lo garantizaba |
| Velocidad por diferencia de posición con desenvuelto por sentido | `EM-SRM-EKF` ecs. (1)–(25) | `SrmLowSpeedStartup::speed_rad_s` | `bench_srm_sensorless_starts_from_standstill` | Error de velocidad <0,1 rad/s a 9,5 rad/s; límite 12 rad/s |
| Retención del flujo SRM en huecos de corriente | `EM-SRM-EKF` ecs. (1)–(25) | `SrmFluxObserver` (`zero_current_timeout_s`) | `bench_srm_sensorless_holds_speed_after_encoder_loss` | Estimación válida a través del troceado; 90 ±20 rpm |
| Supervisión específica del arranque (retirada la inhibición general) | Análisis de riesgos B15; `EM-SRM-SENSORLESS` §3.2 | `StartupSupervision`; `ProtectionId::StartupFault`; `SupervisionInputs::startup` | `startup_envelope_latches_and_rearm_requires_evidence`; `bench_srm_sensorless_start_stops_on_mechanical_jam` | Límites de tiempo, recorrido, velocidad, aceleración, bloqueo y reversión; sobrecarga, térmicas, bus y realimentación activas; rearme solo con evidencia |

**Límites registrados:** el modo de baja velocidad es híbrido: el estimador de sondeo aporta posición y velocidad y el lazo de corriente normal aporta el par; el traspaso al observador de flujo se condiciona a coherencia de velocidad y no se usa por debajo de ~6 rad/s. El error angular medido incluye la latencia del ciclo de sondeo (<0,7 rad a 90 rpm). El sondeo limita la velocidad máxima del modo a ~12 rad/s. Coste O(fases) por actualización, sin rejilla. Sin hardware/HIL.

## R24.9 — Robustez y seguridad del arranque SRM (2026-12-10)

| Formulación | Fuente y ecuación | Símbolo de implementación | Prueba | Resultado |
| --- | --- | --- | --- | --- |
| Supervisión específica del arranque en lugar de inhibición general | Análisis de riesgos B15; `EM-SRM-SENSORLESS` §3.2 | `StartupSupervision`; `SupervisionInputs::startup`; `ProtectionId::StartupFault` | `startup_envelope_latches_and_rearm_requires_evidence`; `bench_srm_sensorless_start_stops_on_mechanical_jam` | Tiempo, recorrido, velocidad y aceleración con límites; bloqueo por `Stall`; reversión por `Reversal`; disparo seguro y enclavado |
| Rearme solo con evidencia; la actividad de arranque no despeja fallos | B15; política de enclavamientos | `reset_conditions_cleared`; `ProtectionSupervisor::reset` con las últimas entradas medidas | `startup_envelope_latches_and_rearm_requires_evidence` | Sin rearme automático; reset rechazado con evidencia incoherente |
| Parada segura ante vencimiento de la medición sin estimación fresca | `EM-SRM-SENSORLESS` §3.2 | `SrmLowSpeedStartup::update` (`measure_timeout_s`) | `srm_startup_stops_without_a_fresh_valid_estimate` | Cero ráfagas, deberes a cero, `EstimateLost` |
| Invalidación de estimaciones rechazadas, caducadas o incoherentes | `EM-SRM-EKF` ecs. (1)–(25); `EM-SRM-SENSORLESS` §3.2 | `SrmLowSpeedStartup` (predicción de orden cero, `maximum_position_age_s`) | `srm_startup_rejects_rejected_and_expired_estimates` | Salto de 0,5 rad rechazado; posición caducada invalida velocidad y par |
| Compensación de latencia del ciclo de sondeo | `EM-SRM-SENSORLESS` §3.2 | `SrmLowSpeedStartup::commutation_position` | `bench_srm_sensorless_starts_from_standstill`; `bench_srm_sensorless_starts_in_reverse_from_offset_position` | Error angular medio 12–15 mrad, máximo 46 mrad (antes 215–218 mrad de media y 524 mrad de máximo) |
| Traspaso al observador de flujo y reversión al sondeo | `EM-SRM-EKF` ecs. (1)–(25) | `FamilyBench` (`srm_startup_handover_speed_rad_s`, `srm_startup_reversion_time_s`) | `bench_srm_sensorless_start_hands_over_to_flux` | Traspaso a 6 rad/s, estado `Running`, sin disparos; revierte al perder validez el flujo |

**Límites registrados:** los valores del sobre (12 rad/s, 100 rad/s², 125 rad, 0,5 rad/s, 0,6 s) son cotas del banco virtual, no límites industriales. La predicción de orden cero usa tolerancia de un cuarto de paso polar; el error angular máximo de 46 mrad queda por debajo del semiancho de la ventana de conducción (≈249 mrad). El traspaso al flujo sigue siendo intermitente en la vecindad de 6 rad/s y revierte al sondeo, sin pérdida de sincronismo. Coste del arranque 0,01 µs/actualización y 296 bytes en host. Sin hardware/HIL.

## R24.10 — Traspaso entre observadores SRM (2026-12-10)

| Formulación | Fuente y ecuación | Símbolo de implementación | Prueba | Resultado |
| --- | --- | --- | --- | --- |
| Criterio de confianza y coherencia del traspaso | `EM-SRM-EKF` ecs. (1)–(25); `EM-SRM-SENSORLESS` §3.2 | `FamilyBench::update_srm_handover` (ángulo ≤0,1 rad; velocidad 25 % + 0,5 rad/s; permanencia 0,3 s; tolerancia de huecos 40 ms) | `bench_srm_sensorless_start_keeps_probing_when_flux_is_incoherent` | Sin traspaso a estimaciones incoherentes; 0 transiciones y 0 disparos |
| Histéresis y permanencia temporal | Política de enclavamientos; `EM-SRM-EKF` | `srm_startup_minimum_handover_time_s` (0,5 s); `srm_startup_reversion_time_s` (0,4 s); retención acotada | `bench_srm_sensorless_start_keeps_probing_when_flux_is_incoherent` | Sin oscilación entre observadores |
| Continuidad del estado al conmutar | `EM-SRM-EKF` ecs. (1)–(25) | `SrmFluxObserver::synchronize`; `SrmLowSpeedStartup` (re-siembra sin velocidad) | `srm_flux_observer_synchronize_reseats_state_and_revalidates` | Estado re-asentado; validez re-adquirida con medidas frescas; ángulo/velocidad continuos |
| Causa demostrada de la intermitencia | Medición focalizada a 6 rad/s | — | Diagnóstico R24.10 (9 s) | 8 traspasos y 8 reversiones; flujo inválido 35 % (rachas de 260 ms); error angular 0,16–0,20 rad; inversiones de signo de velocidad |

**Límites registrados:** en 6 rad/s, con excitación intercalada, el observador de flujo no alcanza coherencia angular y de velocidad durante la permanencia exigida; por ello el sistema permanece en el modo de sondeo validado (error angular medio 12–15 mrad, máximo 46 mrad; tolerancia 0,1 rad). El traspaso bidireccional a 6 rad/s requiere rediseñar el observador de flujo bajo excitación intercalada (ampliación de alcance); se detuvo conforme a la restricción. La comprobación de coherencia es O(1) por ciclo; sin asignaciones. Sin hardware/HIL.

## R24.11 — Rediseño del observador de flujo SRM: causas y bloqueo (2026-12-11)

| Hallazgo | Causa demostrada | Corrección prototipada | Evidencia | Estado |
| --- | --- | --- | --- | --- |
| Flujo congelado en el troceado | El observador solo integraba la ligadura de fase con `duty>0.5`; en el freewheel la corriente decae y el flujo queda congelado | Integración de `v−Ri` siempre que la fase conduce, con `v = duty·Vbus`; el flujo se anula al desmagnetizar | Error de flujo por fase 0,0027 → 0,0006 Wb | Prototipo validado; no publicado |
| Offset por umbral de desmagnetización | El flujo se anulaba en el umbral de medida (`minimum_current_a`), no a corriente nula, inyectando `L(θ)·i` como offset | Umbral separado `demagnetized_current_a` | Error de medida 0,32 → 0,073 rad | Prototipo validado; no publicado |
| Flujo no integrado durante el sondeo | Con `measurement_valid=false` se retornaba sin integrar; la excitación de sonda quedaba fuera del estado | Integrar siempre, omitir solo la medida angular | Error de medida 0,073 rad; velocidad 0,026 rad/s tras traspaso | Prototipo validado; no publicado |
| Ambigüedad de fase única | Un solo flujo de fase es simétrico respecto de su posición alineada; la rejilla elegía la rama espejo | Selección por predicción entre candidatos casi empatados | Mejora parcial; regresión en el sostenimiento sensorless | Rechazado |

**Bloqueo demostrado:** el rediseño completo redujo el error de medida de 0,32 a 0,073 rad y el de flujo a 0,0006 Wb, pero degradó el sostenimiento sensorless validado (90 rpm → 1,5 rpm tras pérdida de encoder). No se publica una regresión; el árbol queda en R24.10 (7562c05) con 87/61 486 comprobaciones y 0 fallos. Superar el bloqueo exige revalidar la integración de flujo, el tratamiento del troceado y la ambigüedad de fase única de forma conjunta, con un presupuesto de diagnóstico y validación mayor que el de esta intervención.
