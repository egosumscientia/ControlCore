import sys
from pathlib import Path

from pybind11.setup_helpers import Pybind11Extension, build_ext
from setuptools import setup

ROOT = Path(__file__).resolve().parent
if str(ROOT / "api") not in sys.path:
    sys.path.insert(0, str(ROOT / "api"))
from extension_build import source_digest, source_files  # noqa: E402

# setuptools solo rastrea la fuente .cpp por defecto; declarar todas las
# cabeceras y el binding evita validar con una extensión obsoleta tras cambios
# en C++. El digest incrustado permite además detectar desfases de artefacto.
extension = Pybind11Extension(
    "controlcore_core",
    [str(ROOT / "bindings" / "controlcore_py.cpp")],
    include_dirs=[str(ROOT / "include")],
    depends=[str(path) for path in source_files(ROOT)],
    cxx_std=20,
    extra_compile_args=["-O2", "-Wall", "-Wextra", "-Wpedantic"],
    define_macros=[
        ("PYBIND11_DETAILED_ERROR_MESSAGES", "1"),
        ("CONTROLCORE_SOURCE_DIGEST", f'"{source_digest(ROOT)}"'),
    ],
)

setup(
    name="controlcore-core",
    version="0.1.0",
    description="ControlCore B20 Python bindings for the B13-B19 core",
    ext_modules=[extension],
    cmdclass={"build_ext": build_ext},
)
