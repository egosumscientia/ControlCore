# Verificación de la alternativa maxon B22

**Fecha:** 2026-12-06 · **Fuente consultada:** fabricante maxon, ficha pública 397172 · **Estado:** alternativa verificada; aceptación formal pendiente; **no recomendada para nuevos diseños**

## 1. Procedencia

- Fuente: `https://www.maxongroup.com.tw/maxon/view/product/motor/ecmotor/ecflat/ecflat45/397172`
- Consulta directa: 2026-12-06.
- La página indica “© 2026 maxon” y enlaza catálogos de 2019; no se localizó un número de revisión documental específico. Se registra esa limitación.
- Los datos se declararon en `api/engineering_contract.py` (`B22_ALTERNATIVES`) y `docs/04-modulos/bom-B22/alternativas-ingenieria.csv`.

## 2. Especificaciones verificadas

| Parámetro | Valor |
|---|---|
| Modelo | maxon EC 45 flat 70 W, Hall sensors, 397172 |
| Tensión nominal | 24 V |
| Corriente nominal | 3,21 A |
| Velocidad nominal | 4.860 rpm |
| Par nominal | 128 mN·m |
| Constante de par | 36,9 mN·m/A |
| Inercia del rotor | 181 g·cm² = 1,81·10⁻⁵ kg·m² |
| Potencia nominal | 70 W (título del producto; no hay campo separado) |
| Velocidad máxima | 10.000 rpm |
| Ambiente | −40…+100 °C |
| Temperatura máxima de bobina | +125 °C |
| Ciclo de vida | **NRND** — sigue suministrándose, pero no se recomienda para nuevos proyectos |

## 3. Dominio de uso en la comparación

La alternativa se utiliza únicamente para comparación de dimensionamiento dentro del dominio declarado: 24 V, velocidad y par nominales, inercia del rotor y límites de velocidad/ambiente. No se extrapolan curvas, eficiencia, par de arranque, comportamiento térmico transitorio ni vida útil no publicados.

## 4. Criterios de incorporación

1. Revisión formal del catálogo B22 por el responsable.
2. Ciclo de vida activo: **no se cumple** (NRND).
3. Compatibilidad eléctrica/mecánica con el accionamiento y la instalación.
4. Margen térmico y de velocidad verificado en la aplicación concreta.
5. Aceptación formal y trazabilidad de la fuente.

## 5. Conclusión

La alternativa maxon queda **verificada y comparable**, pero no aprobada. Su estado NRND es una desviación relevante para un producto que makeAutomatic pretende comercializar y respaldar: no debe incorporarse como selección por defecto sin una decisión expresa del responsable y una evaluación de disponibilidad a largo plazo. La selección B22 aprobada no cambia.
