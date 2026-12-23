"""Verify that game symbols looked up by tools exist in the tree's symbol files (no disc, seconds only).

Covers:
  - Every tool that looks up hardcoded or constructed game symbol names (imported from one constant per tool)
  - All 31 stage overlays' Stg_entry_setup table lookups in tools/pc/stage_spawns.py
  - Planted-fault checks (renaming a real symbol or renaming a default D_80... address makes verification go red)
  - Contract matrix (a)-(f) for the repaired symbol lookups (stage_spawns, interp_probe, scene_census, bootflow,
    glyph_census, redux_rand)
"""
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))

import bootflow  # noqa: E402
import cd_check  # noqa: E402
import fakematch  # noqa: E402
import gen_syms  # noqa: E402
import glyph_census  # noqa: E402
import gtelib_check  # noqa: E402
import handasm  # noqa: E402
import interp_probe  # noqa: E402
import redux_frame  # noqa: E402
import redux_gtemat  # noqa: E402
import redux_kernel  # noqa: E402
import redux_libcard  # noqa: E402
import redux_libcd  # noqa: E402
import redux_libgpu  # noqa: E402
import redux_libsnd  # noqa: E402
import redux_libsnd_fixtures  # noqa: E402
import redux_otmap  # noqa: E402
import redux_ramhash  # noqa: E402
import redux_rand  # noqa: E402
import scene_census  # noqa: E402
import smoke  # noqa: E402
import stage_spawns  # noqa: E402
import untested_functional  # noqa: E402

SYM_LINE_RE = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+)\s*;")
DEFAULT_SYM_RE = re.compile(r"^(?:D|func|jtbl)_([0-9A-Fa-f]{8})$")
LINKER_SYMBOLS = frozenset({"_gp", "main_TEXT_START"})
# Psy-Q library symbols that splat auto-names by address inside psyq_text.s (not in symbols.us.main.psyq.txt)
# or crt0 BSS bounds (not renamed in symbols.us.main.txt): verified to NOT be renamed at their address.
DEFAULT_AUTO_ALLOWED = frozenset({
    "D_80098158", "D_800C5688", "D_80092348", "D_80098934",
    "func_80070114", "func_80070634", "func_80070694", "func_80070974",
    "func_8010D9F8",
})
# Documented in tools/pc/redux_libsnd_fixtures.py:20 as not linked in this EXE (optional drop probe).
REDUX_LIBSND_UNLINKED = frozenset({"SsSeqStop", "SsSeqPause", "SsSeqReplay"})


def load_unit_symbols(config_dir: Path, unit: str) -> tuple[dict[str, int], dict[int, set[str]]]:
    """Load {name: addr} and {addr: {names}} for `unit` from config/symbols.us.*.txt."""
    if unit in ("main", "logo"):
        paths = [config_dir / f"symbols.us.{unit}.txt", config_dir / f"symbols.us.{unit}.psyq.txt"]
    else:
        paths = [config_dir / f"symbols.us.ovl.{unit}.txt"]
    by_name: dict[str, int] = {}
    by_addr: dict[int, set[str]] = {}
    found_any = False
    for path in paths:
        if not path.is_file():
            continue
        found_any = True
        for lineno, raw in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            line = raw.split("//", 1)[0].strip()
            if not line:
                continue
            m = SYM_LINE_RE.match(line)
            if not m:
                raise ValueError(f"{path}:{lineno}: unparsed symbol line: {raw!r}")
            name, addr = m.group(1), int(m.group(2), 16)
            by_name[name] = addr
            by_addr.setdefault(addr, set()).add(name)
    if not found_any:
        raise FileNotFoundError(f"no symbol files for unit {unit!r} in {config_dir}")
    return by_name, by_addr


def collected_tool_symbols() -> list[tuple[str, str, str]]:
    """Every (tool, unit, symbol_name) pair looked up by the tools, imported from each tool's own constants."""
    entries: list[tuple[str, str, str]] = []

    def add(tool: str, unit: str, names) -> None:
        for name in names:
            entries.append((tool, unit, name))

    add("tools/smoke.py", "main", smoke.SMOKE_SYMBOLS)
    add("tools/smoke.py", "main", smoke.SMOKE_RANGES.values())
    add("tools/bootflow.py", "logo", bootflow.LOGO_REQUIRED_SYMBOLS)
    add("tools/bootflow.py", "main", bootflow.MAIN_REQUIRED_SYMBOLS)
    add("tools/glyph_census.py", "main", glyph_census.KNOWN_HANDLERS)
    add("tools/handasm.py", "main", handasm.NAMES)
    add("tools/pc/cd_check.py", "main", cd_check.SYMBOLS)
    add("tools/pc/gtelib_check.py", "main", (gtelib_check.TABLE_SYMBOL,))
    add("tools/pc/gen_syms.py", "main", (gen_syms.BSS_START_SYMBOL, gen_syms.BSS_END_SYMBOL))
    add("tools/pc/redux_frame.py", "main", redux_frame.PROBE_SYMBOLS.values())
    add("tools/pc/redux_frame.py", "main", redux_frame.TRACE_SYMBOLS)
    add("tools/pc/redux_otmap.py", "main", redux_otmap.PROBE_SYMBOLS.values())
    add("tools/pc/redux_ramhash.py", "main", redux_ramhash.PROBE_SYMBOLS.values())
    add("tools/pc/redux_kernel.py", "main", (redux_kernel.INIT_GEOM, redux_kernel.MAIN_FN, *redux_kernel.NORETURN, *redux_kernel.EXTRA))
    add("tools/pc/redux_libsnd.py", "main", (*redux_libsnd.WATCHED, redux_libsnd.TICK_FN))
    add("tools/pc/redux_libsnd_fixtures.py", "main",
        (*redux_libsnd_fixtures.REQUIRED,
         *(s for s in redux_libsnd_fixtures.OPTIONAL if s not in REDUX_LIBSND_UNLINKED)))
    add("tools/pc/redux_libcd.py", "main", (redux_libcd.EXES["main"][2],))
    add("tools/pc/redux_libcd.py", "logo", (redux_libcd.EXES["logo"][2],))
    add("tools/pc/redux_libgpu.py", "main", (redux_libgpu.EXES["main"][2],))
    add("tools/pc/redux_libgpu.py", "logo", (redux_libgpu.EXES["logo"][2],))
    add("tools/pc/redux_libcard.py", "main", (redux_libcard.HOOK, *redux_libcard.KERNEL_NAMES.values()))
    add("tools/pc/redux_gtemat.py", "main", (redux_gtemat.HOOK,))
    add("tools/pc/redux_rand.py", "main", (redux_rand.RAND_SYMBOL,))
    add("tools/pc/scene_census.py", "main", (scene_census.MAIN_TABLE_SYMBOL, scene_census.SKIP.rstrip("()")))
    for unit, (sym, _line) in scene_census.UNIT_TRANSITION_TABLES.items():
        add("tools/pc/scene_census.py", unit, (sym,))
    for stage, sym in interp_probe.SPAWN_SYMBOLS.items():
        add("tools/pc/interp_probe.py", f"st{stage:02x}", (sym,))
    for unit, sym in sorted(untested_functional.SP_HELPERS):
        add("tools/pc/untested_functional.py", unit, (sym,))
    for sym in sorted(fakematch.SYMBOL_VIEW_BESIDE):
        add("tools/fakematch.py", "main", (sym,))
    for _cls, sites in sorted(fakematch.SCOPED_SITES.items()):
        for src_path, sym in sorted(sites):
            parts = Path(src_path).parts
            unit = parts[2] if parts[1] == "ovl" else parts[1]
            add("tools/fakematch.py", unit, (sym,))
    return entries


def check_symbol_entries(config_dir: Path, entries: list[tuple[str, str, str]]) -> list[str]:
    """Return a list of failure messages for any symbol missing or renamed in `config_dir`."""
    cache: dict[str, tuple[dict[str, int], dict[int, set[str]]]] = {}
    errors: list[str] = []
    for tool, unit, name in entries:
        if name in LINKER_SYMBOLS:
            continue
        if unit not in cache:
            cache[unit] = load_unit_symbols(config_dir, unit)
        by_name, by_addr = cache[unit]
        if name in by_name:
            continue
        m = DEFAULT_SYM_RE.fullmatch(name)
        if m and name in DEFAULT_AUTO_ALLOWED:
            addr = int(m.group(1), 16)
            if addr in by_addr:
                renamed = ", ".join(sorted(by_addr[addr]))
                errors.append(f"{tool} ({unit}): default symbol {name} was renamed to {renamed}")
            continue
        errors.append(f"{tool} ({unit}): missing symbol {name}")
    return errors


def check_stage_spawns_tables(root: Path, config_dir: Path) -> list[str]:
    """Verify every stage 0..30's Stg_entry_setup table names exist in its overlay symbol file."""
    errors: list[str] = []
    for n in range(stage_spawns.NSTAGES):
        unit = f"st{n:02x}"
        src = stage_spawns.first_source(root, unit)
        text = src.read_text(encoding="utf-8")
        by_name, by_addr = load_unit_symbols(config_dir, unit)
        for label, patterns in (("entry", stage_spawns.ENT_RE), ("spawn", stage_spawns.SPAWN_RE)):
            pats = patterns if isinstance(patterns, tuple) else (patterns,)
            found = {m for pat in pats for m in pat.findall(text)}
            if len(found) != 1:
                errors.append(f"stage_spawns ({unit} {label}): found {len(found)} candidates ({sorted(found)})")
                continue
            sym = found.pop()
            if sym not in by_name:
                m = DEFAULT_SYM_RE.fullmatch(sym)
                if m and int(m.group(1), 16) in by_addr:
                    errors.append(f"stage_spawns ({unit} {label}): {sym} renamed to {sorted(by_addr[int(m.group(1), 16)])}")
                else:
                    errors.append(f"stage_spawns ({unit} {label}): missing symbol {sym}")
    return errors


def _make_elf32(sym_entries: list[tuple[str, int]], *, magic=b"\x7fELF\x01\x01",
                strtab_type=3, bad_str_offset=None, unterminated=False, sh_link=2) -> bytes:
    """Build a minimal 32-bit LE ELF with .symtab (sec 1) and .strtab (sec 2)."""
    str_buf = bytearray(b"\0")
    raw_syms = bytearray()
    for name, val in sym_entries:
        if bad_str_offset is not None and name:
            off = bad_str_offset
        elif name:
            off = len(str_buf)
            str_buf.extend(name.encode("ascii") + (b"" if unterminated else b"\0"))
        else:
            off = 0
        raw_syms.extend(struct.pack("<IIIBBH", off, val, 0, 0, 0, 1))
    sym_off = 0x34
    str_off = sym_off + len(raw_syms)
    shoff = str_off + len(str_buf)
    head = bytearray(0x34)
    head[:len(magic)] = magic
    struct.pack_into("<I", head, 0x20, shoff)
    struct.pack_into("<HH", head, 0x2E, 40, 3)
    sec0 = bytes(40)
    sec1 = struct.pack("<10I", 0, 2, 0, 0, sym_off, len(raw_syms), sh_link, 0, 4, 16)
    sec2 = struct.pack("<10I", 0, strtab_type, 0, 0, str_off, len(str_buf), 0, 0, 1, 0)
    return bytes(head) + bytes(raw_syms) + bytes(str_buf) + sec0 + sec1 + sec2


# --- Main tree verification (no disc, seconds only) -------------------------------------------------

def test_all_tool_symbols_exist_in_tree():
    errors = check_symbol_entries(ROOT / "config", collected_tool_symbols())
    assert errors == [], "\n".join(errors)
    # Documented unlinked optional symbols remain in OPTIONAL and absent from main's symbol files.
    assert REDUX_LIBSND_UNLINKED <= set(redux_libsnd_fixtures.OPTIONAL)
    main_by_name, _ = load_unit_symbols(ROOT / "config", "main")
    assert REDUX_LIBSND_UNLINKED.isdisjoint(main_by_name)


def test_all_stage_spawns_table_symbols_exist_in_tree():
    errors = check_stage_spawns_tables(ROOT, ROOT / "config")
    assert errors == [], "\n".join(errors)


# --- Planted fault / Oracle tests (row d) -----------------------------------------------------------

def test_planted_fault_renamed_real_symbol_goes_red(tmp_path):
    cfg = tmp_path / "config"
    shutil.copytree(ROOT / "config", cfg)
    main_syms = cfg / "symbols.us.main.txt"
    text = main_syms.read_text(encoding="utf-8")
    assert "Scene_mode_handlers =" in text
    main_syms.write_text(text.replace("Scene_mode_handlers =", "Scene_mode_handlers_renamed ="), encoding="utf-8")
    errors = check_symbol_entries(cfg, [("tools/pc/scene_census.py", "main", scene_census.MAIN_TABLE_SYMBOL)])
    assert len(errors) == 1 and "Scene_mode_handlers" in errors[0]


def test_planted_fault_renamed_default_symbol_goes_red(tmp_path):
    cfg = tmp_path / "config"
    shutil.copytree(ROOT / "config", cfg)
    main_syms = cfg / "symbols.us.main.txt"
    main_syms.write_text(main_syms.read_text(encoding="utf-8") + "\nDisplay_buf_ptr = 0x80098934;\n", encoding="utf-8")
    errors = check_symbol_entries(cfg, [("tools/pc/redux_frame.py", "main", "D_80098934")])
    assert len(errors) == 1 and "D_80098934" in errors[0] and "Display_buf_ptr" in errors[0]


def test_planted_fault_stage_spawns_renamed_table_goes_red(tmp_path):
    cfg = tmp_path / "config"
    shutil.copytree(ROOT / "config", cfg)
    st00 = cfg / "symbols.us.ovl.st00.txt"
    text = st00.read_text(encoding="utf-8")
    assert "St00_entry_spawn_lists =" in text
    st00.write_text(text.replace("St00_entry_spawn_lists =", "St00_entry_spawn_lists_renamed ="), encoding="utf-8")
    errors = check_stage_spawns_tables(ROOT, cfg)
    assert any("St00_entry_spawn_lists" in e for e in errors)


# --- Contract matrix (a) Identity -------------------------------------------------------------------

def test_identity_unit_isolation(tmp_path):
    """Changing only the unit changes which symbol file is checked (no cross-unit reuse)."""
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "symbols.us.ovl.st00.txt").write_text("St00_entry_spawn_lists = 0x8011AC60;\n", encoding="utf-8")
    (cfg / "symbols.us.ovl.st01.txt").write_text("St01_entry_spawn_lists = 0x80105000;\n", encoding="utf-8")
    assert check_symbol_entries(cfg, [("t", "st00", "St00_entry_spawn_lists")]) == []
    errs = check_symbol_entries(cfg, [("t", "st01", "St00_entry_spawn_lists")])
    assert len(errs) == 1 and "St00_entry_spawn_lists" in errs[0]


# --- Contract matrix (b) Fail closed & (f) Input states --------------------------------------------

def test_stage_spawns_elf_symbol_table_and_missing_symbol(tmp_path):
    elf = tmp_path / "st00.elf"
    elf.write_bytes(_make_elf32([("St00_entry_scratchpad50_words", 0x8011AC40), ("St00_entry_spawn_lists", 0x8011AC60)]))
    addrs, sym_map = stage_spawns.elf_symbol_table(elf)
    assert addrs == [0x8011AC40, 0x8011AC60]
    assert sym_map["St00_entry_scratchpad50_words"] == 0x8011AC40
    # Missing symbol fails closed with the symbol name
    with pytest.raises(stage_spawns.SetupError, match="St00_missing_table"):
        stage_spawns.table_symbol("extra = &St00_missing_table[0];", stage_spawns.ENT_RE, "st00", sym_map)
    # Conflicting addresses for same symbol name fails closed
    dup_elf = tmp_path / "dup.elf"
    dup_elf.write_bytes(_make_elf32([("Dup_table", 0x80110000), ("Dup_table", 0x80110010)]))
    _, dup_map = stage_spawns.elf_symbol_table(dup_elf)
    with pytest.raises(stage_spawns.SetupError, match="multiple addresses"):
        stage_spawns.table_symbol("extra = &Dup_table[0];", stage_spawns.ENT_RE, "st00", dup_map)


def test_bootflow_fail_closed_on_missing_symbols():
    with pytest.raises(RuntimeError, match="LoadExec"):
        bootflow.require_symbol({}, "LoadExec", "symbols.us.logo.psyq.txt")
    with pytest.raises(RuntimeError, match="FlushCache"):
        bootflow.require_symbol({}, "FlushCache", "symbols.us.main.psyq.txt")
    with pytest.raises(RuntimeError, match="OpenTh"):
        bootflow.require_symbol({}, "OpenTh", "symbols.us.main.psyq.txt")
    with pytest.raises(RuntimeError, match="CdIntToPos"):
        bootflow.require_symbol({}, "CdIntToPos", "symbols.us.main.psyq.txt")


def test_interp_probe_fail_closed_on_missing_or_duplicate_symbol(tmp_path, monkeypatch):
    (tmp_path / "config").mkdir()
    (tmp_path / "config/symbols.us.ovl.st05.txt").write_text("", encoding="utf-8")
    monkeypatch.chdir(tmp_path)
    with pytest.raises(ValueError, match="St05_entry_spawn_lists"):
        interp_probe.spawn_args(5)
    (tmp_path / "config/symbols.us.ovl.st05.txt").write_text(
        "St05_entry_spawn_lists = 0x80100000;\nSt05_entry_spawn_lists = 0x80100010;\n", encoding="utf-8")
    with pytest.raises(ValueError, match="St05_entry_spawn_lists"):
        interp_probe.spawn_args(5)


def test_scene_census_fail_closed_on_missing_symbol_or_table(tmp_path, monkeypatch):
    (tmp_path / "config").mkdir()
    (tmp_path / "src/ovl/st00").mkdir(parents=True)
    (tmp_path / "asm/us/ovl/st00/data").mkdir(parents=True)
    (tmp_path / "config/symbols.us.ovl.st00.txt").write_text("", encoding="utf-8")
    monkeypatch.setattr(scene_census, "ROOT", tmp_path)
    with pytest.raises(ValueError, match="St00_event_transitions"):
        scene_census.Unit("st00")
    (tmp_path / "config/symbols.us.ovl.st00.txt").write_text("St00_event_transitions = 0x8011ADF8;\n", encoding="utf-8")
    with pytest.raises(ValueError, match="St00_event_transitions"):
        scene_census.Unit("st00")


def test_glyph_census_fail_closed_on_missing_known_symbol(tmp_path):
    syms = tmp_path / "symbols.us.main.txt"
    syms.write_text("Moji_draw_price_number = 0x80057BFC;\n", encoding="utf-8")
    with pytest.raises(ValueError, match="Moji_draw_skip_element"):
        glyph_census.dispatch(bytes(0x80000), symbols_path=syms)


# --- Contract matrix (c) Exit status ----------------------------------------------------------------

def test_exit_status_stage_spawns_and_redux_rand(tmp_path, monkeypatch, capsys):
    # stage_spawns.main exits 2 on missing symbol SetupError
    monkeypatch.setattr(stage_spawns, "candidates",
                        lambda root, n: (_ for _ in ()).throw(stage_spawns.SetupError("symbol 'X' is not in the overlay ELF")))
    assert stage_spawns.main(["list", "0"]) == 2
    assert "symbol 'X'" in capsys.readouterr().err
    # redux_rand.return_sites propagates non-zero objdump exit status and fails closed on 0 sites
    monkeypatch.setattr(subprocess, "run",
                        lambda *a, **kw: (_ for _ in ()).throw(subprocess.CalledProcessError(1, a[0])))
    with pytest.raises(subprocess.CalledProcessError):
        redux_rand.return_sites([tmp_path / "main.elf"])
    monkeypatch.setattr(subprocess, "run",
                        lambda *a, **kw: subprocess.CompletedProcess(a[0], 0, stdout="80010000: 00000000 nop\n", stderr=""))
    with pytest.raises(redux_rand.SetupError, match="rand"):
        redux_rand.return_sites([tmp_path / "main.elf"])


# --- Contract matrix (e) Foreign syntax -------------------------------------------------------------

@pytest.mark.parametrize("kw, match", [
    ({"magic": b"\x7fELF\x02\x01"}, "32-bit"),
    ({"strtab_type": 1}, "invalid .strtab"),
    ({"sh_link": 99}, "invalid .symtab sh_link"),
    ({"bad_str_offset": 9999}, "past .strtab"),
    ({"unterminated": True}, "unterminated"),
])
def test_stage_spawns_elf_foreign_syntax_rejected(tmp_path, kw, match):
    elf = tmp_path / "bad.elf"
    elf.write_bytes(_make_elf32([("St00_entry_spawn_lists", 0x8011AC60)], **kw))
    with pytest.raises(stage_spawns.SetupError, match=match):
        stage_spawns.elf_symbol_table(elf)


def test_symbol_file_foreign_syntax_rejected(tmp_path):
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "symbols.us.ovl.st00.txt").write_text("not a valid symbol line\n", encoding="utf-8")
    with pytest.raises(ValueError, match="unparsed symbol line"):
        load_unit_symbols(cfg, "st00")
