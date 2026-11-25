"""tools/ovl_symbols.py: exporting main.elf's symbols and filtering splat's undefined-symbol scripts."""
import shutil
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import ovl_symbols  # noqa: E402

NM_OUTPUT = """\
80017c30 T Fade_start_task
80017c30 T Fade_start_task.NON_MATCHING
800b51b0 B D_800B51B0
80097864 A _gp
80010000 r jtbl_80010000
"""


def fake_nm(monkeypatch):
    monkeypatch.setattr(subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(a, 0, NM_OUTPUT, ""))


def test_defined_symbols_keeps_plain_identifiers_only(monkeypatch):
    fake_nm(monkeypatch)
    syms = ovl_symbols.defined_symbols("main.elf")
    assert syms == {"Fade_start_task": 0x80017C30, "D_800B51B0": 0x800B51B0, "_gp": 0x80097864,
                    "jtbl_80010000": 0x80010000}


def test_export_script_is_sorted_by_address():
    text = ovl_symbols.export_script({"b": 0x80000010, "a": 0x80000010, "c": 0x80000004})
    assert text == "c = 0x80000004;\na = 0x80000010;\nb = 0x80000010;\n"


def test_filter_drops_names_main_defines_and_keeps_the_rest():
    defined = {"Fade_start_task": 0x80017C30}
    lines = ["Fade_start_task = 0x80017C30;", "D_80139F00 = 0x80139F00;", "// comment"]
    kept, dropped = ovl_symbols.filter_lines(lines, defined)
    assert kept == ["D_80139F00 = 0x80139F00;", "// comment"]
    assert dropped == ["Fade_start_task"]


def test_filter_lets_a_resident_symbol_move():
    # main's rebuilt ELF has the function 4 bytes later than the original layout: still dropped by name
    lines = ["Fade_start_task = 0x80017C30;"]
    assert ovl_symbols.filter_lines(lines, {"Fade_start_task": 0x80017C34}) == ([], ["Fade_start_task"])
    baseline = {"Player_work": 0x800B51B0}
    assert ovl_symbols.filter_lines(["Player_work = 0x800B51B0;"], {"Player_work": 0x800B51F0}, baseline)[1] \
        == ["Player_work"]


def test_filter_refuses_a_name_that_contradicts_the_original_layout():
    with pytest.raises(ValueError, match="Fade_start_task"):  # the name itself spells 0x80017C30
        ovl_symbols.filter_lines(["Fade_start_task = 0x80017C34;"], {"Fade_start_task": 0x80017C30})
    with pytest.raises(ValueError, match="Player_work"):
        ovl_symbols.filter_lines(["Player_work = 0x800B51B4;"], {"Player_work": 0x800B51B0},
                                 {"Player_work": 0x800B51B0})
    # a name with no original address to compare against is dropped without a check
    assert ovl_symbols.filter_lines(["Sce_flag = 0x800BE378;"], {"Sce_flag": 1})[1] == ["Sce_flag"]


def test_parse_assignments_reads_splat_symbol_files():
    lines = ["Player_work = 0x800B51B0; // size:0x5F4", "// comment", "Fade_start_task = 0x80017C30; // type:func"]
    assert ovl_symbols.parse_assignments(lines) == {"Player_work": 0x800B51B0, "Fade_start_task": 0x80017C30}


def test_cli_export_and_filter(tmp_path, monkeypatch):
    fake_nm(monkeypatch)
    out = tmp_path / "main.symbols.ld"
    assert ovl_symbols.main(["export", "--elf", "main.elf", "-o", str(out)]) == 0
    assert "Fade_start_task = 0x80017C30;" in out.read_text()
    assert "NON_MATCHING" not in out.read_text()
    src = tmp_path / "in.txt"
    src.write_text("Fade_start_task = 0x80017C30;\nD_80139F00 = 0x80139F00;\n")
    dst = tmp_path / "out.ld"
    assert ovl_symbols.main(["filter", "--elf", "main.elf", "-o", str(dst), str(src)]) == 0
    assert dst.read_text() == "D_80139F00 = 0x80139F00;\n"
    src.write_text("Fade_start_task = 0x80017C34;\n")
    assert ovl_symbols.main(["filter", "--elf", "main.elf", "-o", str(dst), str(src)]) == 1
    base = tmp_path / "base.txt"
    base.write_text("Named = 0x80017C30; // type:func\n")
    src.write_text("Named = 0x80017C38;\n")
    monkeypatch.setattr(subprocess, "run", lambda *a, **k: subprocess.CompletedProcess(
        a, 0, "80017c30 T Named\n", ""))
    assert ovl_symbols.main(["filter", "--elf", "main.elf", "--baseline", str(base), "-o", str(dst), str(src)]) == 1


AS, LD, OBJCOPY = ("mipsel-linux-gnu-" + t for t in ("as", "ld", "objcopy"))


def toolchain_present():
    return all(shutil.which(t) for t in (AS, LD, OBJCOPY))


def build_main_elf(work, addr):
    """A synthetic resident 'EXE': one function, func_80031A00 (named for the original layout), at `addr`."""
    src = work / f"main_{addr:08x}.s"
    src.write_text(".set noreorder\n.globl func_80031A00\n.text\nfunc_80031A00:\njr $ra\nnop\n")
    obj, elf = work / f"main_{addr:08x}.o", work / f"main_{addr:08x}.elf"
    subprocess.run([AS, "-march=r3000", "-o", str(obj), str(src)], check=True)
    subprocess.run([LD, "-nostdlib", f"-Ttext=0x{addr:08x}", "-o", str(elf), str(obj)], check=True)
    return elf


def link_overlay(work, tag, main_elf):
    """filter + export against `main_elf`, then link a one-`jal` overlay at 0x80100000; returns its jal target."""
    splat_undefined = work / "st99.undefined_funcs_auto.txt"
    splat_undefined.write_text("func_80031A00 = 0x80031A00;\nD_80139F00 = 0x80139F00;\n")  # original layout
    undef, syms = work / f"{tag}.undefined.ld", work / f"{tag}.symbols.ld"
    assert ovl_symbols.main(["filter", "--elf", str(main_elf), "-o", str(undef), str(splat_undefined)]) == 0
    assert ovl_symbols.main(["export", "--elf", str(main_elf), "-o", str(syms)]) == 0
    assert "func_80031A00" not in undef.read_text()
    src, obj, elf, raw = (work / f"{tag}.{e}" for e in ("s", "o", "elf", "bin"))
    src.write_text(".set noreorder\n.text\n.globl _start\n_start:\njal func_80031A00\nnop\n")
    subprocess.run([AS, "-march=r3000", "-o", str(obj), str(src)], check=True)
    layout = work / "st99.ld"  # like splat's script: sections at explicit addresses; the others only assign
    layout.write_text("SECTIONS { . = 0x80100000; .text : { *(.text) } }\n")
    subprocess.run([LD, "-nostdlib", "-T", str(layout), "-T", str(undef), "-T", str(syms), "-e", "0x80100000",
                    "-o", str(elf), str(obj)], check=True)
    subprocess.run([OBJCOPY, "-O", "binary", str(elf), str(raw)], check=True)
    word = int.from_bytes(raw.read_bytes()[:4], "little")
    assert word >> 26 == 3  # jal
    return (word & 0x03FFFFFF) << 2


@pytest.mark.skipif(not toolchain_present(), reason="needs the mipsel binutils")
def test_an_overlay_reference_follows_a_resident_symbol_that_moves(tmp_path):
    # the resident function moves 0x40 bytes: filter must not reject it, and the jal must follow
    before = link_overlay(tmp_path, "a", build_main_elf(tmp_path, 0x80031A00))
    after = link_overlay(tmp_path, "b", build_main_elf(tmp_path, 0x80031A40))
    assert before == 0x00031A00
    assert after == 0x00031A40


# second link names (m7-sceneal1): config/link_aliases.<ver>.txt


def test_read_aliases_parses_lines_and_comments():
    lines = ["# header", "", "Scene_work = D_800C4C48;   # the scene record", "  Other=D_800B51B0 ;"]
    assert ovl_symbols.read_aliases(lines) == [("Scene_work", "D_800C4C48"), ("Other", "D_800B51B0")]


@pytest.mark.parametrize("bad, why", [
    ("Scene_work = 0x800C4C48;", "not `ALIAS = TARGET;`"),     # an address, not a name: the target spells its own
    ("Scene_work = D_800C4C48", "not `ALIAS = TARGET;`"),      # no semicolon
    ("Scene_work = D_800C4C48; Other = D_1;", "not `ALIAS = TARGET;`"),
    ("Scene_work = Scene_work;", "its own target"),
])
def test_read_aliases_refuses_a_bad_line(bad, why):
    with pytest.raises(ValueError, match=why):
        ovl_symbols.read_aliases([bad])


def test_read_aliases_refuses_an_alias_listed_twice():
    with pytest.raises(ValueError, match="line 2: Scene_work is listed twice"):
        ovl_symbols.read_aliases(["Scene_work = D_800C4C48;", "Scene_work = D_800C4C4C;"])


def test_resolve_aliases_takes_the_targets_address_and_refuses_the_rest():
    defined = {"D_800C4C48": 0x800C4C48, "Scene_work_old": 0x800C4C4C}
    assert ovl_symbols.resolve_aliases([("Scene_work", "D_800C4C48")], defined) == {"Scene_work": 0x800C4C48}
    with pytest.raises(ValueError, match="does not define D_800C4C4C"):
        ovl_symbols.resolve_aliases([("Scene_work", "D_800C4C4C")], defined)
    with pytest.raises(ValueError, match="defines this name itself at 0x800C4C4C"):
        ovl_symbols.resolve_aliases([("Scene_work_old", "D_800C4C48")], defined)


def test_resolve_aliases_accepts_an_alias_main_links_at_its_target():
    """m7-funcretry1: main links the same names (`aliases`), so main.elf defines the alias at its target's address."""
    defined = {"D_800C4C48": 0x800C4C48, "Scene_work": 0x800C4C48}
    assert ovl_symbols.resolve_aliases([("Scene_work", "D_800C4C48")], defined) == {"Scene_work": 0x800C4C48}


def test_cli_aliases_writes_mains_symbolic_script(tmp_path, capsys):
    out, aliases = tmp_path / "main.aliases.ld", tmp_path / "aliases.txt"
    aliases.write_text("# header\nScene_work = D_800C4C48;  # the scene record\nOther = D_800B51B0;\n")
    assert ovl_symbols.main(["aliases", "--aliases", str(aliases), "-o", str(out)]) == 0
    assert out.read_text() == "Scene_work = D_800C4C48;\nOther = D_800B51B0;\n"   # file order, symbolic (follows a shift)
    aliases.write_text("Scene_work = 0x800C4C48;\n")
    assert ovl_symbols.main(["aliases", "--aliases", str(aliases), "-o", str(out)]) == 1
    assert "not `ALIAS = TARGET;`" in capsys.readouterr().err


def test_cli_export_with_aliases(tmp_path, monkeypatch, capsys):
    fake_nm(monkeypatch)
    out, aliases = tmp_path / "main.symbols.ld", tmp_path / "aliases.txt"
    aliases.write_text("Player_rec = D_800B51B0;  # a typed second name\n")
    assert ovl_symbols.main(["export", "--elf", "main.elf", "--aliases", str(aliases), "-o", str(out)]) == 0
    text = out.read_text()
    assert "D_800B51B0 = 0x800B51B0;\nPlayer_rec = 0x800B51B0;\n" in text   # sorted by address, then name
    assert ovl_symbols.parse_assignments(text.splitlines())["Player_rec"] == 0x800B51B0
    aliases.write_text("Player_rec = D_800B51B4;\n")
    assert ovl_symbols.main(["export", "--elf", "main.elf", "--aliases", str(aliases), "-o", str(out)]) == 1
    assert "main.elf does not define D_800B51B4" in capsys.readouterr().err


def test_the_repository_alias_file_is_valid_and_names_scene_work():
    pairs = ovl_symbols.read_aliases((ROOT / "config" / "link_aliases.us.txt").read_text().splitlines())
    assert ("Scene_work", "D_800C4C48") in pairs


def build_data_elf(work, addr):
    """A synthetic resident EXE whose datum D_800C4C48 (named for the original layout) sits at `addr`."""
    src = work / f"data_{addr:08x}.s"
    src.write_text(f".globl D_800C4C48\nD_800C4C48 = 0x{addr:08x}\n.text\n.globl __start\n__start:\nnop\n")
    obj, elf = work / f"data_{addr:08x}.o", work / f"data_{addr:08x}.elf"
    subprocess.run([AS, "-march=r3000", "-o", str(obj), str(src)], check=True)
    subprocess.run([LD, "-nostdlib", "-o", str(elf), str(obj)], check=True)
    return elf


@pytest.mark.skipif(not toolchain_present(), reason="needs the mipsel binutils")
def test_an_overlay_reference_through_an_alias_follows_its_target(tmp_path):
    """`.word Scene_work+0x10` in an overlay links to the target's current address + 0x10, in the original layout and moved."""
    aliases = tmp_path / "aliases.txt"
    aliases.write_text("Scene_work = D_800C4C48;\n")
    src, obj = tmp_path / "ovl.s", tmp_path / "ovl.o"
    src.write_text(".text\n.globl _start\n_start:\n.word Scene_work+0x10\n")
    subprocess.run([AS, "-march=r3000", "-o", str(obj), str(src)], check=True)
    layout = tmp_path / "st99.ld"
    layout.write_text("SECTIONS { . = 0x80100000; .text : { *(.text) } }\n")
    for addr in (0x800C4C48, 0x800C4C58):
        main_elf = build_data_elf(tmp_path, addr)
        syms, elf, raw = (tmp_path / f"{addr:08x}.{e}" for e in ("symbols.ld", "elf", "bin"))
        assert ovl_symbols.main(["export", "--elf", str(main_elf), "--aliases", str(aliases), "-o", str(syms)]) == 0
        subprocess.run([LD, "-nostdlib", "-T", str(layout), "-T", str(syms), "-e", "0x80100000",
                        "-o", str(elf), str(obj)], check=True)
        subprocess.run([OBJCOPY, "-O", "binary", str(elf), str(raw)], check=True)
        assert int.from_bytes(raw.read_bytes()[:4], "little") == addr + 0x10
