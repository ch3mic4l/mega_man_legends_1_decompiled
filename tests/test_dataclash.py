"""Synthetic ELF symbol tables only; no game material or PC build."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import dataclash


def elf(tmp_path, unit, entries):
    if shutil.which("gcc") is None:
        pytest.skip("needs host assembler")
    source = tmp_path / f"{unit}.s"
    source.write_text("".join(f".globl {name}\n.type {name}, @{kind}\n{name} = 0x{addr:X}\n"
                              for name, addr, kind in entries))
    path = tmp_path / f"{unit}.elf"
    subprocess.run(["gcc", "-c", str(source), "-o", str(path)], check=True)
    return path


@pytest.mark.parametrize("kind,same_address,expected", [
    ("object", False, 1), ("object", True, 0), ("function", False, 0),
])
def test_overlay_data_and_function_names(tmp_path, monkeypatch, capsys, kind, same_address, expected):
    paths = [elf(tmp_path, "main", [("Shared", 0x800C0000, "object")])]
    for unit, addr in [("st01", 0x80100000), ("st02", 0x80100000 if same_address else 0x80100004)]:
        paths.append(elf(tmp_path, unit, [("Shared", 0x800C0000, "object"), ("Copy", addr, kind)]))
    monkeypatch.setattr(dataclash, "ROOT", tmp_path)
    monkeypatch.setattr(dataclash.configure_pc, "data_elfs", lambda *_: paths)
    assert dataclash.main([]) == expected
    output = capsys.readouterr().err
    if expected:
        assert "Copy: 0x80100000 (st01), 0x80100004 (st02)" in output
    else:
        assert output == "dataclash: 0 clashes in 3 ELFs\n"


def test_lists_every_clash_including_main(tmp_path, monkeypatch, capsys):
    paths = [elf(tmp_path, unit, [("First", addr, "object"), ("Second", addr + 4, "object")])
             for unit, addr in [("main", 0x800C0000), ("st01", 0x80100000), ("st02", 0x80100008)]]
    monkeypatch.setattr(dataclash, "ROOT", tmp_path)
    monkeypatch.setattr(dataclash.configure_pc, "data_elfs", lambda *_: paths)
    assert dataclash.main([]) == 1
    output = capsys.readouterr().err
    assert "First: 0x800C0000 (main), 0x80100000 (st01), 0x80100008 (st02)" in output
    assert "Second: 0x800C0004 (main), 0x80100004 (st01), 0x8010000C (st02)" in output
    assert "2 clashes in 3 ELFs" in output


@pytest.mark.parametrize("missing,code", [(True, 2), (False, 1)])
def test_input_errors(tmp_path, monkeypatch, capsys, missing, code):
    path = tmp_path / "bad.elf"
    if not missing:
        path.write_text("synthetic invalid ELF")
    monkeypatch.setattr(dataclash, "ROOT", tmp_path)
    monkeypatch.setattr(dataclash.configure_pc, "data_elfs", lambda *_: [path])
    assert dataclash.main([]) == code
    assert "dataclash:" in capsys.readouterr().err


@pytest.mark.parametrize("assembler,flags", [("gcc", ["-c"]), ("gcc", ["-m32", "-c"]),
                                           ("mipsel-linux-gnu-as", ["-EB"]), ("mipsel-linux-gnu-as", ["-EL"])])
def test_symbol_reader_matches_pyelftools(tmp_path, assembler, flags):
    if shutil.which(assembler) is None:
        pytest.skip(f"needs {assembler}")
    path = elf(tmp_path, "symbols", [("Object", 0x800C0000, "object"), ("Function", 0x80100000, "function")])
    subprocess.run([assembler, *flags, str(tmp_path / "symbols.s"), "-o", str(path)], check=True)
    image = dataclash.gen_syms.open_elf(path)
    expected = [(s.name, s["st_value"], s["st_info"]["bind"], s["st_info"]["type"], s["st_shndx"])
                for s in image.get_section_by_name(".symtab").iter_symbols()]
    assert dataclash.gen_syms.symbols(image) == expected
