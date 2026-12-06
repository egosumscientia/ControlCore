# Validación B40.3 — Interfaz operativa

**Proyecto:** ControlCore
**Empresa:** makeAutomatic
**Documento:** Evidencia de B40.3
**Versión:** 1.0
**Estado:** Completado técnicamente — pendiente de aceptación formal
**Fecha:** 2026-12-06
**Autoridad:** Responsable del proyecto ControlCore — makeAutomatic

---

## 1. Alcance

B40.3 incorpora la sección «Reportes e históricos» en la navegación principal, con filtros, indicadores, gráficas, tablas, estados vacíos, permisos por rol y acceso contextual desde la estación espacial. No incorpora exportaciones; pertenecen a B40.4.

## 2. Implementación

| Componente | Archivo | Responsabilidad |
|---|---|---|
| Sección de reportes | `ui/src/reports.tsx` | Filtros, generación, resumen, secciones, gráficas, tablas y estados |
| Estilos | `ui/src/reports.css` | Diseño consistente, responsive, foco y contraste |
| Cliente API | `ui/src/api.ts` | Catálogo, plantillas y previsualización |
| Tipos | `ui/src/types.ts` | Contratos de informe en TypeScript |
| Navegación | `ui/src/App.tsx` | Pestaña «Reportes» y contexto desde la estación 2D |

## 3. Funcionalidad

- Pestaña «Reportes», accesible para Operador, Técnico y Administrador.
- Filtros de informe, plantilla, instalación, período (turno, 24 h, 7 días, 30 días y personalizado), escenario y datos simulados.
- Resumen con estado, cobertura, modos de datos y hasta ocho indicadores.
- Secciones con métricas, series SVG interactivas por teclado y lector de pantalla, tablas paginadas visualmente y hallazgos.
- Mensajes «Sin dato», «Sin datos», «Parcial» y «No disponible»; no se muestran ceros sustitutos.
- Aviso visible cuando el informe contiene datos simulados.
- Contexto desde la estación espacial: al seleccionar un equipo se habilita «Ver históricos del equipo»; el alcance espacial viaja en la solicitud.
- No se muestran JSON, hashes, trazas, nombres de clases ni identificadores internos. `core-01` se presenta como «Accionamiento principal» y `axis-1` como «Eje 1».

## 4. Accesibilidad y lenguaje

- Controles con etiqueta, botón de generación con estado de carga, tablas con `caption` y encabezados `scope`.
- Gráficas con `role="img"` y descripción textual de serie, unidad, puntos, mínimo y máximo.
- Estado por texto y color; no solo por color.
- Lenguaje industrial en español: «marcha», «detenido», «fuera de servicio», «sin dato», «simulación».
- No se usan términos de desarrollo ni se promete diagnóstico o seguridad.

## 5. Pruebas ejecutadas

| Prueba | Resultado |
|---|---|
| `ui/src/__tests__/Reports.test.tsx` — catálogo, generación, etiquetas operativas, contexto, estado vacío y error | 3 superadas |
| Regresión UI existente | 58 superadas |
| `npm run build` — TypeScript y Vite | Superado |
| Total UI | 61 pruebas superadas |

La prueba verifica que el identificador `core-01` no aparece en la interfaz y que se muestra «Accionamiento principal». También verifica que un resultado vacío muestra «Sin dato» y que un error se presenta como mensaje operativo.

## 6. Presupuestos

- Construcción de producción completada sin errores de TypeScript.
- La sección se renderiza bajo demanda; no bloquea la supervisión ni la telemetría.
- La medición de primera pintura e interacción integrada se consolida en B40.6.

## 7. Desviaciones y límites

- Las exportaciones CSV/PDF se habilitan en B40.4.
- La gráfica es SVG propia y no incorpora una biblioteca externa.
- La selección de turnos depende del calendario declarado; si no existe, el período se presenta como personalizado.
- No se declara accesibilidad certificada ni seguridad funcional.

## 8. Conclusión

B40.3 queda **completado técnicamente, pendiente de aceptación formal**. La interfaz permite a un operario consultar su turno y a un supervisor consolidar equipos, sin exponer detalles internos y sin inventar valores.

## 9. Historial

- **1.0 — 2026-12-06 — B40.3:** sección de reportes, filtros, gráficas, tablas, accesibilidad y contexto espacial.
