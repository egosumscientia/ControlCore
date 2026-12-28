"""Identidad de compilación de la extensión pybind11.

El digest cubre el binding y todas las cabeceras C++ del núcleo. setup.py lo
incrusta en el módulo compilado y las pruebas, el servicio y el arranque local
verifican que el binario cargado corresponde a las fuentes vigentes.
"""

from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


class StaleExtensionError(RuntimeError):
    """La extensión cargada no corresponde al código fuente actual."""


def source_files(root: Path = ROOT) -> list[Path]:
    binding = root / "bindings" / "controlcore_py.cpp"
    headers = sorted((root / "include").rglob("*.hpp"))
    return [binding, *headers]


def source_digest(root: Path = ROOT) -> str:
    import hashlib

    digest = hashlib.sha256()
    for path in source_files(root):
        relative = path.relative_to(root).as_posix()
        digest.update(relative.encode("utf-8"))
        digest.update(b"\0")
        digest.update(path.read_bytes())
        digest.update(b"\0")
    return digest.hexdigest()


def verify_module(module: object, *, root: Path = ROOT) -> str:
    expected = source_digest(root)
    accessor = getattr(module, "source_digest", None)
    actual = accessor() if callable(accessor) else None
    if actual != expected:
        raise StaleExtensionError(
            "extensión controlcore_core desactualizada respecto a las fuentes "
            f"(compilada={actual!r}, vigente={expected}); ejecute `make b20-extension`"
        )
    return expected


def verify_extension(module: object | None = None) -> str:
    if module is None:
        import controlcore_core as module
    return verify_module(module)
