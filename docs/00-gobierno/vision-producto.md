# ControlCore — Visión del producto

**Versión:** 1.0 · **Estado:** Aprobado — resumen canónico · **Fecha:** 2026-12-06
**Aprobación:** DEC-GOB-009; resumen sin cambio de decisiones

## 1. Producto

ControlCore es una plataforma modular de control y supervisión industrial de makeAutomatic para motores y actuadores. Se desarrolla como producto comercial, no como demostración académica.

## 2. Problema y visión

Las soluciones de control suelen ser cerradas, difíciles de integrar y de verificar. ControlCore busca control, supervisión, diagnóstico y protección con comportamiento determinista, interfaces explícitas, trazabilidad y evidencia verificable, desde el banco virtual hasta la aplicación industrial.

## 3. Objetivo

Permitir soluciones profesionales de control y supervisión mediante una arquitectura modular, verificable y mantenible, con transición controlada del entorno virtual al hardware.

## 4. Usuarios

Integradores, ingenieros y técnicos, operadores de planta, producción, mantenimiento, el equipo de makeAutomatic y aliados especializados. Los actores organizacionales no equivalen a los perfiles funcionales de acceso.

## 5. Alcance del primer incremento

Motor DC con escobillas: arranque/parada, PWM, regulación de velocidad, inversión, medición, lazo abierto/cerrado, PI con anti-windup, filtrado, rampas, transiciones supervisadas, límites, protecciones, configuración y registro. La selección de hardware físico corresponde a B22.

## 6. Evolución

1. Ingeniería y requisitos.
2. Validación de concepto en laboratorio virtual.
3. Desarrollo e integración.
4. Ingeniería para aplicación industrial.
5. Preparación comercial.

La validación virtual no sustituye la validación física ni la conformidad normativa.

## 7. Calidad

Seguridad industrial, confiabilidad, robustez eléctrica, modularidad, mantenibilidad, trazabilidad, verificabilidad e integración industrial. La calidad estructural es criterio de aceptación.

## 8. Límites

No se declara conformidad, nivel PL/SIL ni aptitud industrial sin análisis, evidencia y autorización. No se seleccionan componentes ni se energiza el banco sin decisión y procedimiento aprobados.

## 9. Éxito

Producto que cumple requisitos y criterios aprobados, conserva trazabilidad, dispone de evidencia de verificación y puede instalarse y respaldarse profesionalmente. La aprobación documental no equivale a validación física.

## 10. Referencias

`AGENTS.md`; `docs/00-gobierno/principios-ingenieria.md`; `docs/01-requisitos/README.md`; `docs/07-roadmap/plan-maestro.md`.
