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
    """Formatea a ``places`` decimales fijos y retira ceros finales."""
    try:
        rounded = number.quantize(Decimal(1).scaleb(-places))
    except (DecimalException, ValueError, ArithmeticError) as error:
        raise EngineeringError(
            code,
            "Magnitud fuera de la precisión decimal representable",
            path=path,
        ) from error
    text = format(rounded, "f")
    if "." in text:
        text = text.rstrip("0").rstrip(".")
    return text or "0"
