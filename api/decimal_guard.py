"""Verificación decimal común para los motores de ingeniería B42–B46.

Los contratos de ingeniería representan magnitudes como cadenas decimales y
publican resultados con seis lugares decimales. Un valor finito que exceda la
precisión del contexto Decimal predeterminado (28 dígitos) provoca actualmente
``InvalidOperation`` al cuantizar. Estas funciones convierten esa condición en
un error de contrato explícito (``EngineeringError``) en lugar de propagar una
excepción interna. No definen límites físicos ni tolerancias.
"""

from __future__ import annotations

from decimal import Decimal, DecimalException

from engineering_contract import EngineeringError

PLACES = 6


def ensure_representable(
    number: Decimal,
    *,
    code: str,
    path: str = "",
    places: int = PLACES,
) -> None:
    """Rechaza un valor finito que no puede cuantizarse a ``places`` decimales."""
    try:
        number.quantize(Decimal(1).scaleb(-places))
    except (DecimalException, ValueError, ArithmeticError) as error:
        raise EngineeringError(
            code,
            "Valor fuera de la precisión decimal representable",
            path=path,
        ) from error


def format_decimal(
    number: Decimal,
    *,
    code: str,
    places: int = PLACES,
    path: str = "",
) -> str:
    """Formatea a ``places`` decimales fijos sin colapsar un valor no nulo a cero.

    La convención de presentación conserva ``places`` decimales cuando el valor
    es representable a esa resolución. Si ``number`` es distinto de cero pero
    su cuantización a ``places`` daría cero, se conserva el valor decimal
    exacto para no degradar resultados científicos pequeños a cero.
    """
    try:
        rounded = number.quantize(Decimal(1).scaleb(-places))
    except (DecimalException, ValueError, ArithmeticError) as error:
        raise EngineeringError(
            code,
            "Magnitud fuera de la precisión decimal representable",
            path=path,
        ) from error
    if rounded == 0 and number != 0:
        text = format(number.normalize(), "f")
    else:
        text = format(rounded, "f")
    if "." in text:
        text = text.rstrip("0").rstrip(".")
    return text or "0"
