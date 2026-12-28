"""CC-ROB-01R-B01-C: vigencia de la extensión pybind respecto al código C++."""

from __future__ import annotations

from types import SimpleNamespace

import pytest

import controlcore_core
from extension_build import (
    StaleExtensionError,
    source_digest,
    source_files,
    verify_extension,
    verify_module,
)


def test_loaded_extension_matches_current_sources():
    assert isinstance(controlcore_core.source_digest(), str)
    assert controlcore_core.source_digest() == source_digest()
    assert verify_extension(controlcore_core) == source_digest()
    files = source_files()
    assert any(path.name == "controlcore_py.cpp" for path in files)
    assert any(path.suffix == ".hpp" for path in files)


def test_stale_or_unversioned_extension_is_rejected():
    with pytest.raises(StaleExtensionError, match="desactualizada"):
        verify_module(SimpleNamespace(source_digest=lambda: "0" * 64))
    with pytest.raises(StaleExtensionError, match="desactualizada"):
        verify_module(SimpleNamespace())


def test_digest_changes_when_binding_or_header_changes(tmp_path):
    (tmp_path / "include" / "controlcore").mkdir(parents=True)
    (tmp_path / "bindings").mkdir()
    binding = tmp_path / "bindings" / "controlcore_py.cpp"
    header = tmp_path / "include" / "controlcore" / "sample.hpp"
    binding.write_text("// binding\n")
    header.write_text("// header v1\n")
    first = source_digest(tmp_path)
    header.write_text("// header v2\n")
    second = source_digest(tmp_path)
    assert first != second
    binding.write_text("// binding v2\n")
    third = source_digest(tmp_path)
    assert third not in {first, second}
