from pathlib import Path

from pybind11.setup_helpers import Pybind11Extension, build_ext
from setuptools import setup

ROOT = Path(__file__).parent

extension = Pybind11Extension(
    "controlcore_core",
    [str(ROOT / "bindings" / "controlcore_py.cpp")],
    include_dirs=[str(ROOT / "include")],
    cxx_std=20,
    extra_compile_args=["-O2", "-Wall", "-Wextra", "-Wpedantic"],
    define_macros=[("PYBIND11_DETAILED_ERROR_MESSAGES", "1")],
)

setup(
    name="controlcore-core",
    version="0.1.0",
    description="ControlCore B20 Python bindings for the B13-B19 core",
    ext_modules=[extension],
    cmdclass={"build_ext": build_ext},
)
