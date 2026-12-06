# Arquitectura de hardware y banco — ControlCore

**Versión:** 1.0 · **Estado:** Aprobado — línea base de arquitectura · **Fase:** B3 · **Fecha:** 2026-12-06 · **Aprobación:** DEC-GOB-033
**Decisiones:** ADR-004; ADR-008; P-B35-23

## 1. Alcance

Banco virtual y referencia física. Sin selección de componentes ni autorización de energización. Hardware físico: B22–B25; pruebas: RES-003.

## 2. Banco virtual

Fuente; puente H de cuatro cuadrantes; motor DC eléctrico-mecánico-térmico; carga; encoder; sensores; protección independiente. Implementación B6–B12. Los parámetros virtuales no son límites industriales. Q2/Q4 requieren camino de absorción (chopper, resistencia o fuente reversible); sin él el modelo solo admite caída libre durante el frenado.

## 3. Referencia física

`Red → protección de rama → fuente aislada SELV → protección independiente → cadena de habilitación → puente H → motor`; sensores, encoder y temperatura al controlador.

La parada de emergencia y la protección independiente no pasan por el software. La protección de software no es función de seguridad certificada. La etapa debe declarar cuadrantes y capacidad de absorción: 24,7 J cinéticos a 3000 rpm frente a 44 mJ absorbidos por 470 µF entre 24 y 27,6 V. Tierra, coordinación, EMC y tendido: B23/B27.

## 4. Interfaz

PWM, ENABLE, FAULT, corriente, tensión de bus, encoder A/B/Z, RS-485 y UART/SPI/I²C. Niveles, aislamiento y terminación pendientes.

## 5. Banco físico

Antes de energizar: documentación, diagrama, protecciones, tierra y aislamiento, procedimiento, análisis de riesgos, riesgos residuales y autorización. Nada de esto se considera cumplido.

## 6. Pendientes

Tensión/corriente/potencia, fuente, protecciones, puente, sensores, encoder, plataforma, C_bus y absorción de frenado: B22; gabinete y EMC: B23. P-B35-01 y P-B35-23.

## 7. Historial

- 0.1 — 2026-12-06 — B3.
- 0.2 — 2026-12-06 — Cuadrantes y absorción de frenado como requisito de la etapa.
