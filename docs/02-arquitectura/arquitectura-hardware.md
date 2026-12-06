# Arquitectura de hardware y banco — ControlCore

**Versión:** 1.2 · **Estado:** Línea base B3 aprobada; B22 v0.3 aprobado; alcance físico suspendido · **Fase:** B3/B22 · **Fecha:** 2026-12-06
**Aprobación B3:** DEC-GOB-033 · **Decisión B22:** DEC-B22-001 (aprobada v0.3)
**Decisiones:** ADR-004; ADR-008; P-B35-23

## 1. Alcance

Banco virtual y referencia física. B22 v0.3 aprobó plataformas, componentes, arquitecturas y BOM. La aprobación no autoriza compras, energización ni pruebas físicas. Hardware físico: B23–B26; pruebas: RES-003.

## 2. Banco virtual

Fuente; puente H de cuatro cuadrantes; motor DC eléctrico-mecánico-térmico; carga; encoder; sensores; protección independiente. Implementación B6–B12. Los parámetros virtuales no son límites industriales. Q2/Q4 requieren camino de absorción (chopper, resistencia o fuente reversible); sin él el modelo solo admite caída libre durante el frenado.

## 3. Referencia física

`Red → protección de rama → fuente aislada SELV → protección independiente → cadena de habilitación → puente H → motor`; sensores, encoder y temperatura al controlador.

La parada de emergencia y la protección independiente no pasan por el software. La protección de software no es función de seguridad certificada. La etapa debe declarar cuadrantes y capacidad de absorción: 24,7 J cinéticos a 3000 rpm frente a 0,20 J absorbidos por 2200 µF entre 24 y 27,6 V; por ello el chopper es obligatorio. Tierra, coordinación, EMC y tendido: B23/B27.

## 4. Interfaz

PWM, ENABLE, FAULT, corriente, tensión de bus, encoder A/B/Z, RS-485 y UART/SPI/I²C. Niveles, aislamiento y terminación: B23.

## 5. Selección B22 (aprobada v0.3)

| Elemento | Selección propuesta |
|---|---|
| Control rápido | ESP32-S3-WROOM-1-N16R8; núcleo C++ a 1 ms; MCPWM/PCNT; ADS8688; ADM2483 |
| Control industrial | Siemens S7-1200 G2 CPU 1214C DC/DC/DC `6ES7214-1AH50-0XB0`; CM 1241; TIA Basic V20; OPC UA Basic |
| Arquitecturas | A — ESP32 autónomo; B — PLC autónomo; C — PLC + ESP32 (recomendada) |
| Motor | Dunkermotoren GR63x55 24 V, 4,9 A, 0,27 N·m, 3350 rpm; disco de 90 × 8 mm para `J ≈ 5×10⁻⁴` |
| Encoder | Autonics E40S8-1000-3-T-24, 1000 ppr ×4 = 4000 cuentas; captura M/T 80 MHz |
| Etapa de potencia | VNH5019A-E, 30 A, 41 V absolutos; INA240A1 + shunt 5 mΩ; PWM 20 kHz |
| Alimentación y bus | Mean Well SDR-480-24, 24 V/20 A; `C_bus` 2200 µF/35 V; chopper 10 Ω/100 W a 27,0 V |
| Sensores | PT1000 + MAX31865; NTC en disipador; sensor inductivo independiente de 60 dientes |
| Almacenamiento | NVS + FRAM en ESP32; DB retentiva + memory card en PLC; PostgreSQL en PC/gateway |
| Seguridad | Pilz PNOZ s4 + e-stop Schneider XALK178G + contactor LC1D12BD; OC por hardware; watchdog TPS3823 |

**Límites:** el PLC autónomo no alcanza 4000 cuentas a 3000 rpm con HSC integrado (80/100 kHz); el ESP32 no tiene PROFINET/OPC UA certificados; el VNH5019 opera a 24 V con OVP de 27,6 V; el motor real difiere en `K_t`, `R`, `L` y `J`; la seguridad funcional del conjunto no está evaluada. Detalle y cálculos en `docs/04-modulos/seleccion-componentes-B22.md`.

## 6. Banco físico

Antes de energizar: documentación, diagrama, protecciones, tierra y aislamiento, procedimiento, análisis de riesgos, riesgos residuales y autorización. Nada de esto se considera cumplido.

## 7. Pendientes

Tensión/corriente/potencia, fuente, protecciones, puente, sensores, encoder, plataforma, C_bus y absorción de frenado: resueltos documentalmente en B22 v0.3 **aprobado**; la aprobación no autoriza compras ni energización. Gabinete, EMC, layout, creepage y ensayos: B23/B27. Verificación de SOA, térmica, encoder, jitter y frenado: B24/B26. P-B35-23 queda atendido documentalmente por B22 v0.3; la verificación física sigue pendiente.

## 8. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — Cuadrantes y absorción de frenado como requisito de la etapa.
- 1.1 — 2026-12-06 — B22: selección propuesta de plataformas, arquitecturas, motor, puente, fuente, encoder, sensores, almacenamiento y seguridad; límites documentados. Sin aprobación, compras ni pruebas.
- 1.2 — 2026-12-06 — B22 v0.3 aprobado por mandato; sin compras, energización ni pruebas físicas.
