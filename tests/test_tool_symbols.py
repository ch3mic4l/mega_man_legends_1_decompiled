"""Verify that game symbols looked up by tools exist in the tree's symbol files and linker script (no disc, seconds only).

Covers:
  - Every tool in tools/ that turns a hardcoded or plan-derived game symbol NAME into an address (imported from the tool itself)
  - Automated guard over tools/**/*.py so any new uncovered symbol lookup fails the test
  - Linker-script symbols (_gp, main_TEXT_START, main_DATA_START, main_BSS_END) verified against build/us/main.ld or config/splat.us.main.yaml
  - All 31 stage overlays' Stg_entry_setup table lookups in tools/pc/stage_spawns.py
  - Planted-fault checks for every lookup path, renamed glyph subhandlers, and malformed ELF .symtab tables across all five ELF .symtab readers
  - Contract matrix (a)-(f)
"""
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

import pytest
import yaml

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT / "tools" / "pc"))

import absrefs  # noqa: E402
import backdrop_census  # noqa: E402
import bootflow  # noqa: E402
import cd_check  # noqa: E402
import closure  # noqa: E402
import dualentry  # noqa: E402
import fakematch  # noqa: E402
import gen_syms  # noqa: E402
import glyph_census  # noqa: E402
import gtelib_check  # noqa: E402
import handasm  # noqa: E402
import interp_probe  # noqa: E402
import jev_run  # noqa: E402
import ramhash_mask  # noqa: E402
import redux_fncov  # noqa: E402
import redux_frame  # noqa: E402
import redux_gpucap  # noqa: E402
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
import shift  # noqa: E402
import smoke  # noqa: E402
import smooth_edges  # noqa: E402
import stage_spawns  # noqa: E402
import tablecheck  # noqa: E402
import untested_functional  # noqa: E402

SYM_LINE_RE = re.compile(r"^\s*([A-Za-z_]\w*)\s*=\s*0x([0-9A-Fa-f]+)\s*;")
LD_SYM_RE = re.compile(r"^\s*([A-Za-z_]\w*)\s*=")
DEFAULT_SYM_RE = re.compile(r"^(?:D|func|jtbl)_([0-9A-Fa-f]{8})$")
# Psy-Q library symbols that splat auto-names by address inside psyq_text.s (not in symbols.us.main.psyq.txt)
# or crt0 BSS bounds (not renamed in symbols.us.main.txt): verified to NOT be renamed at their address.
DEFAULT_AUTO_ALLOWED = frozenset({
    "D_80098158", "D_800C5688", "D_80092348", "D_80098934",
    "func_80070114", "func_80070634", "func_80070694", "func_80070974",
    "func_8010D9F8",
})
# Documented in tools/pc/redux_libsnd_fixtures.py:20 as not linked in this EXE (optional drop probe).
REDUX_LIBSND_UNLINKED = frozenset({"SsSeqStop", "SsSeqPause", "SsSeqReplay"})

THIRD_PARTY_TOOL_DIRS = frozenset({
    "splat", "decomp-permuter", "maspsx", "asm-differ", "m2c", "pyelftools", "imgui", "libchdr",
})
LOOKUP_CALL_RE = re.compile(
    r"smoke\.(?:elf_symbols|resolve|write_syms)"
    r"|elftools\.elf\.elffile"
    r"|\\x7fELF"
    r"|SHT_SYMTAB"
    r"|sh_type\s*==\s*2"
    r"|mipsel-linux-gnu-(?:nm|objdump|readelf)"
    r"|symbols\.us\."
    r"|symfile\."
    r"|parse_map|read_map_placements|parse_nm"
)

# Every tools/*.py matching LOOKUP_CALL_RE must appear in exactly one of these two sets.
# Adding a new tool that reads ELFs, maps, or symbol files without classifying it fails test_no_uncovered_symbol_lookup_in_tools.
COVERED_SYMBOL_LOOKUPS = frozenset({
    "tools/bootflow.py",
    "tools/fakematch.py",
    "tools/glyph_census.py",
    "tools/pc/backdrop_census.py",   # LOADER; the stages' tables are read from the symbol files and held against the C there
    "tools/pc/cd_check.py",
    "tools/pc/closure.py",
    "tools/pc/gen_syms.py",
    "tools/pc/gtelib_check.py",
    "tools/pc/gtemat_check.py",       # shares redux_gtemat.HOOK + plan functions
    "tools/pc/interp_probe.py",
    "tools/pc/jev_run.py",
    "tools/pc/ramhash_mask.py",
    "tools/pc/redux_fncov.py",
    "tools/pc/redux_frame.py",
    "tools/pc/redux_gpucap.py",
    "tools/pc/redux_gtemat.py",
    "tools/pc/redux_kernel.py",
    "tools/pc/redux_libcard.py",
    "tools/pc/redux_libcd.py",
    "tools/pc/redux_libgpu.py",
    "tools/pc/redux_libsnd.py",
    "tools/pc/redux_libsnd_fixtures.py",
    "tools/pc/redux_otmap.py",
    "tools/pc/redux_ramhash.py",
    "tools/pc/redux_rand.py",
    "tools/pc/scene_census.py",
    "tools/pc/smooth_edges.py",      # two fixed addresses, held against the symbol file by check_fixed_addresses()
    "tools/pc/stage_spawns.py",      # verified by check_stage_spawns_tables()
    "tools/smoke.py",
})

NON_HARDCODED_SYMBOL_READERS = {
    "tools/pc/camera_stores.py": "mentions symbols.us.main as provenance only, scans C destinations",
    "tools/absrefs.py": "reads all ELF/map/symfile symbols dynamically for relocation analysis",
    "tools/claimslint.py": "mentions symbols.us.* only as a path/claim rule",
    "tools/compiler_matrix.py": "reads compiled .o bytes/relocations for compiler comparison",
    "tools/decompile.py": "reads unit symbol files dynamically for CLI-selected function",
    "tools/demotecheck.py": "diffs symbol addresses dynamically across git revisions",
    "tools/devicelint.py": "resolves C globals dynamically from config/symbols.us.*.txt",
    "tools/diff.py": "resolves CLI-supplied function name dynamically",
    "tools/dualentry.py": "scans all sized ELF functions dynamically",
    "tools/families.py": "scans all unit symbol files dynamically",
    "tools/family_apply.py": "scans unit symbol files dynamically for family matching",
    "tools/functriage.py": "reads all type:func symbols dynamically",
    "tools/gen_ovl_yaml.py": "generates splat yaml symbol_addrs_path entries",
    "tools/gprobe.py": "reads .o relocations dynamically",
    "tools/gpscan.py": "comment reference to symbols.us.main.psyq.txt only",
    "tools/mjs/codesnap.py": "checks ELF magic header of code snapshot files",
    "tools/mjs/codesnap_audit.py": "audits ELF sections dynamically",
    "tools/mjs/gate.py": "mentions symbols.us.* path classification only",
    "tools/mjs/layers.py": "checks ELF magic header and binutils names",
    "tools/mjs/portable_permuter.py": "packages objdump binary for portable permuter",
    "tools/mjs/portable_permuter_entry.py": "validates single-function ELF object dynamically",
    "tools/namepreflight.py": "diffs config/symbols.us.*.txt renames across revisions",
    "tools/naming_evidence.py": "reads ELF sections/symbols dynamically for naming evidence",
    "tools/orch/renamemerge.py": "computes rename maps dynamically from config/symbols.us.*.txt",
    "tools/orch/symmerge.py": "merges config/symbols.us.*.txt conflicts dynamically",
    "tools/ovl_symbols.py": "runs nm dynamically to emit overlay symbol scripts",
    "tools/pc/callmap.py": "runs host nm on pc_game dynamically to map function addresses",
    "tools/pc/crosshair_foes.py": "reads the address of a spawn table from the overlay ELF, by the name found in the C at run time",
    "tools/pc/datawalk.py": "loads all main/overlay symbols dynamically",
    "tools/pc/dist.py": "inspects host x86-64 ELF binaries for release packaging",
    "tools/pc/functest_select.py": "maps source paths to symbol files dynamically",
    "tools/pc/ovl_link.py": "links overlay objects and reads .o ELF symbols dynamically",
    "tools/pc/pc_check.py": "loads all symbols dynamically for PC portability lint",
    "tools/pc/ramhash_compare.py": "builds reverse address->name map dynamically",
    "tools/pc/redux_vram.py": "reads its own assembled guest stub ELF (PLAYER_SYMBOLS), not game ELF",
    "tools/pc/stage_steps.py": "names recorded addresses from all symbol files and host nm on pc_game; asks for no symbol of the game",
    "tools/pc/vk_fbcensus.py": "loads symbol files dynamically for reverse address naming",
    "tools/permute.py": "resolves CLI-supplied function name dynamically",
    "tools/progress.py": "reads all ELF symbols dynamically for progress census",
    "tools/psxexe.py": "reads ELF program headers to pack PS-X EXE",
    "tools/psyq_detect.py": "generates config/symbols.us.*.psyq.txt",
    "tools/reccensus.py": "reads all data symbols dynamically",
    "tools/reloc_resolve.py": "resolves ELF relocations dynamically",
    "tools/rename.py": "rewrites symbol names dynamically",
    "tools/retrypool.py": "reads unit symbol files dynamically",
    "tools/shift.py": "reads .o ELF sections/symbols and map entries dynamically",
    "tools/split_ovl_text.py": "reads unit symbol files dynamically",
    "tools/swarm/declcheck.py": "reads main symbol file dynamically to check declarations",
    "tools/symfile.py": "shared symbol-file parser library",
    "tools/tablecheck.py": "reads ELF sections/symbols dynamically to verify table handler types",
}

SPLAT_SECTION_MAP = {
    "rodata": "RODATA", ".rodata": "RODATA",
    "c": "TEXT", "asm": "TEXT", "text": "TEXT", ".text": "TEXT",
    "data": "DATA", ".data": "DATA",
    "sdata": "SDATA", ".sdata": "SDATA",
    "sbss": "SBSS", ".sbss": "SBSS",
    "bss": "BSS", ".bss": "BSS",
}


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


def load_linker_symbols(root: Path, unit: str) -> set[str]:
    """Independent linker-script symbol set for `unit`: from build/us/<unit>.ld if built, else config/splat.us.<unit>.yaml."""
    ld_path = root / "build" / "us" / f"{unit}.ld"
    if ld_path.is_file():
        defined = set()
        for raw in ld_path.read_text(encoding="utf-8").splitlines():
            m = LD_SYM_RE.match(raw)
            if m:
                defined.add(m.group(1))
        return defined
    splat_path = root / "config" / (f"splat.us.{unit}.yaml" if unit in ("main", "logo") else f"splat.us.ovl.{unit}.yaml")
    if not splat_path.is_file():
        return set()
    doc = yaml.safe_load(splat_path.read_text(encoding="utf-8"))
    if not isinstance(doc, dict):
        raise ValueError(f"{splat_path}: expected YAML mapping")
    defined = set()
    opts = doc.get("options") or {}
    if opts.get("gp_value") is not None:
        defined.add("_gp")
    for seg in doc.get("segments") or ():
        if not isinstance(seg, dict) or not seg.get("name"):
            continue
        seg_name = seg["name"]
        present = set()
        for sub in seg.get("subsegments") or ():
            if isinstance(sub, list) and len(sub) >= 2:
                sec = SPLAT_SECTION_MAP.get(str(sub[1]))
                if sec:
                    present.add(sec)
            elif isinstance(sub, dict):
                lsec = sub.get("linker_section")
                if lsec:
                    sec = SPLAT_SECTION_MAP.get(str(lsec))
                    if sec:
                        present.add(sec)
                sec = SPLAT_SECTION_MAP.get(str(sub.get("type", "")))
                if sec:
                    present.add(sec)
        for sec in present:
            defined.add(f"{seg_name}_{sec}_START")
            defined.add(f"{seg_name}_{sec}_END")
    return defined


def scan_symbol_lookup_files(tools_dir: Path) -> set[str]:
    """Return relative POSIX paths (under repo root, e.g. 'tools/smoke.py') of every tool matching LOOKUP_CALL_RE."""
    found = set()
    for path in sorted(tools_dir.rglob("*.py")):
        rel = path.relative_to(tools_dir)
        if any(part in THIRD_PARTY_TOOL_DIRS for part in rel.parts):
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        if LOOKUP_CALL_RE.search(text):
            found.add(f"tools/{rel.as_posix()}")
    return found


def find_uncovered_lookup_files(tools_dir: Path) -> tuple[list[str], list[str]]:
    """Return (uncovered_files, stale_registry_entries) for tools_dir."""
    scanned = scan_symbol_lookup_files(tools_dir)
    classified = COVERED_SYMBOL_LOOKUPS | set(NON_HARDCODED_SYMBOL_READERS)
    uncovered = sorted(scanned - classified)
    stale = sorted(classified - scanned)
    return uncovered, stale


def _redux_libcd_plan_entries() -> list[tuple[str, str]]:
    """Return (unit, symbol_name) pairs resolved from redux_libcd.make_steps(), excluding STUB_SYMBOLS."""
    stub = set(redux_libcd.STUB_SYMBOLS)
    pairs: set[tuple[str, str]] = set()
    for st in redux_libcd.make_steps():
        exes = st.get("exes") or tuple(redux_libcd.EXES.keys())
        names = []
        if isinstance(st["fn"], str):
            names.append(st["fn"])
        for a in st.get("args", ()):
            if isinstance(a, str):
                names.append(a)
        if st.get("cbctl") and isinstance(st["cbctl"].get("fn"), str):
            names.append(st["cbctl"]["fn"])
        for unit in exes:
            for name in names:
                if name not in stub:
                    pairs.add((unit, name))
    return sorted(pairs)


def _redux_libgpu_plan_entries() -> list[tuple[str, str]]:
    """Return (unit, symbol_name) pairs resolved from redux_libgpu.make_steps()."""
    pairs: set[tuple[str, str]] = set()
    for st in redux_libgpu.make_steps():
        exes = st.get("exes") or tuple(redux_libgpu.EXES.keys())
        if isinstance(st["fn"], str):
            for unit in exes:
                pairs.add((unit, st["fn"]))
    return sorted(pairs)


def _redux_libcard_plan_entries() -> list[str]:
    """Return symbol names resolved from all redux_libcard.CASES, excluding STUB_SYMBOLS."""
    stub = set(redux_libcard.STUB_SYMBOLS)
    names: set[str] = set()
    for fn in redux_libcard.CASES.values():
        for st in fn():
            if isinstance(st["fn"], str) and st["fn"] not in stub:
                names.add(st["fn"])
            for a in st.get("args", ()):
                if isinstance(a, str) and a not in stub:
                    names.add(a)
    return sorted(names)


def fixed_tool_addresses() -> list[tuple[str, str, str, int]]:
    """(tool, unit, symbol_name, address the tool has written down) of the tools that hold a game address instead of looking its name up."""
    return [
        ("tools/pc/smooth_edges.py", "main", "Moji_window_colours", smooth_edges.WINDOW_COLOURS),
        ("tools/pc/smooth_edges.py", "main", "Moji_window_gradients", smooth_edges.WINDOW_SHADES),
    ]


def collected_tool_symbols() -> list[tuple[str, str, str]]:
    """Every (tool, unit, symbol_name) pair looked up by the tools, imported from each tool's own constants/functions."""
    entries: list[tuple[str, str, str]] = []

    def add(tool: str, unit: str, names) -> None:
        for name in names:
            entries.append((tool, unit, name))

    add("tools/smoke.py", "main", smoke.SMOKE_SYMBOLS)
    add("tools/smoke.py", "main", smoke.SMOKE_RANGES.values())
    add("tools/bootflow.py", "logo", bootflow.LOGO_REQUIRED_SYMBOLS)
    add("tools/bootflow.py", "main", bootflow.MAIN_REQUIRED_SYMBOLS)
    add("tools/glyph_census.py", "main", glyph_census.KNOWN_HANDLERS)
    add("tools/glyph_census.py", "main", (sym for sym, _ in glyph_census.KNOWN_SUBHANDLERS.values()))
    add("tools/handasm.py", "main", handasm.NAMES)
    add("tools/pc/backdrop_census.py", "main", (backdrop_census.LOADER,))
    add("tools/pc/cd_check.py", "main", cd_check.SYMBOLS)
    add("tools/pc/closure.py", "main", (closure.DEFAULT_ENTRY,))
    add("tools/pc/gtelib_check.py", "main", (gtelib_check.TABLE_SYMBOL,))
    add("tools/pc/gen_syms.py", "main", (gen_syms.BSS_START_SYMBOL, gen_syms.BSS_END_SYMBOL))
    add("tools/pc/jev_run.py", "main", (jev_run.RAND_SYMBOL,))
    add("tools/pc/ramhash_mask.py", "main", ramhash_mask.DATA_RANGE_SYMBOLS)
    add("tools/pc/redux_fncov.py", "main", redux_fncov.PROBE_SYMBOLS)
    add("tools/pc/redux_frame.py", "main", (*redux_frame.PROBE_SYMBOLS.values(), redux_frame.GP_SYMBOL))
    add("tools/pc/redux_frame.py", "main", redux_frame.TRACE_SYMBOLS)
    add("tools/pc/redux_gpucap.py", "main", (redux_gpucap.DRAW_OTAG_SYMBOL,))
    add("tools/pc/redux_otmap.py", "main", redux_otmap.PROBE_SYMBOLS.values())
    add("tools/pc/redux_ramhash.py", "main", (*redux_ramhash.PROBE_SYMBOLS.values(), redux_ramhash.GP_SYMBOL))
    add("tools/pc/redux_kernel.py", "main", (redux_kernel.INIT_GEOM, redux_kernel.MAIN_FN, *redux_kernel.NORETURN, *redux_kernel.EXTRA))
    add("tools/pc/redux_libsnd.py", "main", (*redux_libsnd.WATCHED, redux_libsnd.TICK_FN))
    add("tools/pc/redux_libsnd_fixtures.py", "main",
        (*redux_libsnd_fixtures.REQUIRED,
         *(s for s in redux_libsnd_fixtures.OPTIONAL if s not in REDUX_LIBSND_UNLINKED)))
    for unit, (_, _, hook_name) in redux_libcd.EXES.items():
        add("tools/pc/redux_libcd.py", unit, (hook_name, *redux_libcd.REQUIRED_SYMBOLS))
    for unit, sym in _redux_libcd_plan_entries():
        add("tools/pc/redux_libcd.py", unit, (sym,))
    for unit, (_, _, hook_name) in redux_libgpu.EXES.items():
        add("tools/pc/redux_libgpu.py", unit, (hook_name,))
    for unit, sym in _redux_libgpu_plan_entries():
        add("tools/pc/redux_libgpu.py", unit, (sym,))
    add("tools/pc/redux_libcard.py", "main", (redux_libcard.HOOK, *redux_libcard.KERNEL_NAMES.values(), *_redux_libcard_plan_entries()))
    add("tools/pc/redux_gtemat.py", "main", (redux_gtemat.HOOK, *redux_gtemat.FUNCTIONS.keys()))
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
    for tool, unit, sym, _addr in fixed_tool_addresses():
        add(tool, unit, (sym,))
    return entries


def check_symbol_entries(config_dir: Path, entries: list[tuple[str, str, str]],
                         *, root: Path | None = None, linker_syms: dict[str, set[str]] | None = None) -> list[str]:
    """Return a list of failure messages for any symbol missing or renamed in `config_dir` or linker script."""
    cache: dict[str, tuple[dict[str, int], dict[int, set[str]]]] = {}
    ld_cache: dict[str, set[str]] = dict(linker_syms) if linker_syms is not None else {}
    ld_root = root if root is not None else config_dir.parent
    errors: list[str] = []
    for tool, unit, name in entries:
        if unit not in cache:
            cache[unit] = load_unit_symbols(config_dir, unit)
        by_name, by_addr = cache[unit]
        if name in by_name:
            continue
        if unit not in ld_cache:
            ld_cache[unit] = load_linker_symbols(ld_root, unit)
        if name in ld_cache[unit]:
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


def check_fixed_addresses(config_dir: Path, entries: list[tuple[str, str, str, int]]) -> list[str]:
    """Return a failure message for each address a tool has written down that is not its symbol's in `config_dir`."""
    errors: list[str] = []
    for tool, unit, name, addr in entries:
        by_name, _ = load_unit_symbols(config_dir, unit)
        if name not in by_name:
            errors.append(f"{tool} ({unit}): missing symbol {name}")
        elif by_name[name] != addr:
            errors.append(f"{tool} ({unit}): {name} is at 0x{by_name[name]:08X}, the tool has 0x{addr:08X}")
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
                strtab_type=3, bad_str_offset=None, unterminated=False, sh_link=2,
                sym_entsize=16, sym_extra_bytes=b"", sym_size_override=None, include_shstrtab=False) -> bytes:
    """Build a minimal 32-bit LE ELF with .symtab (sec 1) and .strtab (sec 2), plus optional .shstrtab (sec 3)."""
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
    raw_syms.extend(sym_extra_bytes)
    sym_size = len(raw_syms) if sym_size_override is None else sym_size_override
    shstr_buf = b"\0.symtab\0.strtab\0.shstrtab\0" if include_shstrtab else b""
    sym_off = 0x34
    str_off = sym_off + len(raw_syms)
    shstr_off = str_off + len(str_buf)
    shoff = shstr_off + len(shstr_buf)
    shnum = 4 if include_shstrtab else 3
    shstrndx = 3 if include_shstrtab else 0
    head = bytearray(0x34)
    head[:len(magic)] = magic
    struct.pack_into("<I", head, 0x20, shoff)
    struct.pack_into("<HHH", head, 0x2E, 40, shnum, shstrndx)
    sec0 = bytes(40)
    sec1 = struct.pack("<10I", 1 if include_shstrtab else 0, 2, 0, 0, sym_off, sym_size, sh_link, 0, 4, sym_entsize)
    sec2 = struct.pack("<10I", 9 if include_shstrtab else 0, strtab_type, 0, 0, str_off, len(str_buf), 0, 0, 1, 0)
    secs = sec0 + sec1 + sec2
    if include_shstrtab:
        sec3 = struct.pack("<10I", 17, 3, 0, 0, shstr_off, len(shstr_buf), 0, 0, 1, 0)
        secs += sec3
    return bytes(head) + bytes(raw_syms) + bytes(str_buf) + shstr_buf + secs


def _make_moji_exe(subtable_entries: list[int]) -> bytes:
    """Build a minimal synthetic ROCK_NEO.EXE byte buffer with zeroed main tables and given 0x8008AB08 subtable."""
    exe = bytearray(0x80000)
    sub_off = 0x8008AB08 - 0x8000F800
    for i, val in enumerate(subtable_entries):
        struct.pack_into("<I", exe, sub_off + 4 * i, val)
    return bytes(exe)


# --- Main tree verification (no disc, seconds only) -------------------------------------------------

def test_no_uncovered_symbol_lookup_in_tools():
    """Every tools/*.py that reads ELFs, maps, or symbol files is classified; adding a new lookup fails here."""
    assert COVERED_SYMBOL_LOOKUPS.isdisjoint(NON_HARDCODED_SYMBOL_READERS)
    uncovered, stale = find_uncovered_lookup_files(ROOT / "tools")
    assert uncovered == [], f"Uncovered symbol-lookup tool(s): {uncovered}"
    assert stale == [], f"Stale registry entries (no longer match lookup patterns): {stale}"
    collected_tools = {tool for tool, _, _ in collected_tool_symbols()}
    # stage_spawns.py is checked by check_stage_spawns_tables; gtemat_check.py uses redux_gtemat.HOOK + plan.
    expected_in_collected = COVERED_SYMBOL_LOOKUPS - {"tools/pc/stage_spawns.py", "tools/pc/gtemat_check.py"}
    assert expected_in_collected <= collected_tools, f"Covered tool(s) missing from collected_tool_symbols: {sorted(expected_in_collected - collected_tools)}"


def test_all_tool_symbols_exist_in_tree():
    errors = check_symbol_entries(ROOT / "config", collected_tool_symbols(), root=ROOT)
    assert errors == [], "\n".join(errors)
    # Documented unlinked optional symbols remain in OPTIONAL and absent from main's symbol files.
    assert REDUX_LIBSND_UNLINKED <= set(redux_libsnd_fixtures.OPTIONAL)
    main_by_name, _ = load_unit_symbols(ROOT / "config", "main")
    assert REDUX_LIBSND_UNLINKED.isdisjoint(main_by_name)


def test_all_stage_spawns_table_symbols_exist_in_tree():
    errors = check_stage_spawns_tables(ROOT, ROOT / "config")
    assert errors == [], "\n".join(errors)


def test_fixed_tool_addresses_are_their_symbols():
    """Each address a tool has written down is its symbol's in the symbol file, and no game address in such a tool is left out here."""
    entries = fixed_tool_addresses()
    errors = check_fixed_addresses(ROOT / "config", entries)
    assert errors == [], "\n".join(errors)
    for tool in {e[0] for e in entries}:
        written = {int(a, 16) for a in re.findall(r"\b0x80[0-9A-Fa-f]{6}\b", (ROOT / tool).read_text(encoding="utf-8"))}
        assert written == {e[3] for e in entries if e[0] == tool}, f"{tool}: its game addresses are not the ones listed in fixed_tool_addresses"


# --- Planted fault / Oracle tests (row d) -----------------------------------------------------------

def test_planted_fault_uncovered_lookup_tool_goes_red(tmp_path):
    """Adding a new tool calling smoke.elf_symbols() without registering it fails find_uncovered_lookup_files."""
    fake_tools = tmp_path / "tools"
    (fake_tools / "pc").mkdir(parents=True)
    (fake_tools / "pc" / "new_probe.py").write_text("import smoke\nsyms = smoke.elf_symbols('main.elf')\n", encoding="utf-8")
    uncovered, _ = find_uncovered_lookup_files(fake_tools)
    assert uncovered == ["tools/pc/new_probe.py"]


@pytest.mark.parametrize("tool, sym_file, target_sym", [
    ("tools/pc/scene_census.py", "symbols.us.main.txt", scene_census.MAIN_TABLE_SYMBOL),
    ("tools/pc/backdrop_census.py", "symbols.us.main.txt", backdrop_census.LOADER),
    ("tools/pc/redux_gtemat.py", "symbols.us.main.psyq.txt", "RotMatrix"),
    ("tools/pc/redux_fncov.py", "symbols.us.main.txt", redux_fncov.PROBE_SYMBOLS[0]),
    ("tools/pc/redux_gpucap.py", "symbols.us.main.psyq.txt", redux_gpucap.DRAW_OTAG_SYMBOL),
    ("tools/pc/jev_run.py", "symbols.us.main.psyq.txt", jev_run.RAND_SYMBOL),
    ("tools/pc/redux_libcd.py", "symbols.us.main.psyq.txt", "CdControl"),
    ("tools/pc/redux_libgpu.py", "symbols.us.main.psyq.txt", "ResetGraph"),
    ("tools/pc/redux_libcard.py", "symbols.us.main.psyq.txt", "InitCARD"),
])
def test_planted_fault_renamed_symbol_per_lookup_path_goes_red(tmp_path, tool, sym_file, target_sym):
    cfg = tmp_path / "config"
    shutil.copytree(ROOT / "config", cfg)
    path = cfg / sym_file
    text = path.read_text(encoding="utf-8")
    assert f"{target_sym} =" in text
    path.write_text(text.replace(f"{target_sym} =", f"{target_sym}_renamed ="), encoding="utf-8")
    entries = [e for e in collected_tool_symbols() if e[0] == tool]
    errors = check_symbol_entries(cfg, entries, root=tmp_path)
    assert any(target_sym in e for e in errors), f"expected {target_sym} failure for {tool}, got {errors}"


@pytest.mark.parametrize("tool, sym, missing_from_ld", [
    ("tools/pc/ramhash_mask.py", "main_DATA_START", "main_DATA_START"),
    ("tools/pc/ramhash_mask.py", "main_BSS_END", "main_BSS_END"),
    ("tools/pc/redux_fncov.py", "_gp", "_gp"),
    ("tools/pc/closure.py", "main_TEXT_START", "main_TEXT_START"),
])
def test_planted_fault_missing_linker_symbol_goes_red(tmp_path, tool, sym, missing_from_ld):
    cfg = tmp_path / "config"
    shutil.copytree(ROOT / "config", cfg)
    ld_dir = tmp_path / "build" / "us"
    ld_dir.mkdir(parents=True)
    all_ld = ["_gp", "main_TEXT_START", "main_DATA_START", "main_BSS_END"]
    ld_lines = [f"{s} = 0x80010000;\n" for s in all_ld if s != missing_from_ld]
    (ld_dir / "main.ld").write_text("".join(ld_lines), encoding="utf-8")
    entries = [e for e in collected_tool_symbols() if e[0] == tool and e[2] == sym]
    assert entries, f"{tool} must collect {sym}"
    errors = check_symbol_entries(cfg, entries, root=tmp_path)
    assert len(errors) == 1 and sym in errors[0]


def test_planted_fault_splat_yaml_missing_gp_value_goes_red(tmp_path):
    cfg = tmp_path / "config"
    shutil.copytree(ROOT / "config", cfg)
    splat = cfg / "splat.us.main.yaml"
    text = splat.read_text(encoding="utf-8")
    assert "gp_value:" in text
    splat.write_text(re.sub(r"^\s*gp_value:.*\n", "", text, flags=re.M), encoding="utf-8")
    assert "_gp" not in load_linker_symbols(tmp_path, "main")
    errors = check_symbol_entries(cfg, [("tools/pc/redux_fncov.py", "main", "_gp")], root=tmp_path)
    assert len(errors) == 1 and "_gp" in errors[0]


@pytest.mark.parametrize("constant, sym", [("WINDOW_COLOURS", "Moji_window_colours"), ("WINDOW_SHADES", "Moji_window_gradients")])
def test_planted_fault_fixed_address_changed_moved_or_renamed_goes_red(tmp_path, monkeypatch, constant, sym):
    """The address changed in the tool, the symbol moved, the symbol renamed: each alone is one failure that names the symbol."""
    addr = getattr(smooth_edges, constant)
    with monkeypatch.context() as m:
        m.setattr(smooth_edges, constant, addr + 1)
        assert check_fixed_addresses(ROOT / "config", fixed_tool_addresses()) == [
            f"tools/pc/smooth_edges.py (main): {sym} is at 0x{addr:08X}, the tool has 0x{addr + 1:08X}"]
    cfg = tmp_path / "config"
    shutil.copytree(ROOT / "config", cfg)
    path = cfg / "symbols.us.main.txt"
    text, line = path.read_text(encoding="utf-8"), f"\n{sym} = 0x{addr:08X};"
    assert text.count(line) == 1
    path.write_text(text.replace(line, f"\n{sym} = 0x{addr + 4:08X};"), encoding="utf-8")
    assert check_fixed_addresses(cfg, fixed_tool_addresses()) == [
        f"tools/pc/smooth_edges.py (main): {sym} is at 0x{addr + 4:08X}, the tool has 0x{addr:08X}"]
    path.write_text(text.replace(line, f"\n{sym}_renamed = 0x{addr:08X};"), encoding="utf-8")
    assert check_fixed_addresses(cfg, fixed_tool_addresses()) == [f"tools/pc/smooth_edges.py (main): missing symbol {sym}"]


def test_planted_fault_renamed_default_symbol_goes_red(tmp_path):
    cfg = tmp_path / "config"
    shutil.copytree(ROOT / "config", cfg)
    main_syms = cfg / "symbols.us.main.txt"
    main_syms.write_text(main_syms.read_text(encoding="utf-8") + "\nDisplay_buf_ptr = 0x80098934;\n", encoding="utf-8")
    errors = check_symbol_entries(cfg, [("tools/pc/redux_frame.py", "main", "D_80098934")], root=tmp_path)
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


def test_planted_fault_glyph_census_renamed_subhandler_at_same_address(tmp_path):
    """A subhandler at 0x8008AB08 renamed away from Moji_draw_skipN while keeping its address stops dispatch()."""
    syms = tmp_path / "symbols.us.main.txt"
    syms.write_text(
        "Moji_draw_price_number = 0x80057BFC;\n"
        "Moji_draw_skip_element = 0x8005753C;\n"
        "Moji_draw_skip3 = 0x80054324;\n",
        encoding="utf-8",
    )
    exe = _make_moji_exe([0x80054324] + [0] * 8)
    assert glyph_census.dispatch(exe, symbols_path=syms) == {0x9300: 3}
    # Planted fault: rename Moji_draw_skip3 at the same address 0x80054324
    syms.write_text(
        "Moji_draw_price_number = 0x80057BFC;\n"
        "Moji_draw_skip_element = 0x8005753C;\n"
        "Moji_draw_renamed_sub = 0x80054324;\n",
        encoding="utf-8",
    )
    with pytest.raises(ValueError, match=r"unrecognized subhandler.*0x9300.*Moji_draw_renamed_sub.*0x80054324"):
        glyph_census.dispatch(exe, symbols_path=syms)


def test_glyph_census_explicit_subhandler_exception_and_texts_fail_closed(tmp_path, monkeypatch):
    syms = tmp_path / "symbols.us.main.txt"
    syms.write_text(
        "Moji_draw_price_number = 0x80057BFC;\n"
        "Moji_draw_skip_element = 0x8005753C;\n"
        "Moji_draw_custom_sub = 0x80054324;\n",
        encoding="utf-8",
    )
    exe = _make_moji_exe([0x80054324] + [0] * 8)
    monkeypatch.setattr(glyph_census, "KNOWN_SUBHANDLERS", {0: ("Moji_draw_custom_sub", 4)})
    assert glyph_census.dispatch(exe, symbols_path=syms) == {0x9300: 4}
    # texts() fails closed on unparsed text unless explicitly listed in allowed_unparsed
    with pytest.raises(ValueError, match=r"1 unparsed text\(s\).*entry #0"):
        glyph_census.texts([bytes([0xFE])], {})
    counts = glyph_census.texts([bytes([0xFE])], {}, allowed_unparsed=(0,))
    assert counts["allowed_unparsed"] == 1


# --- Contract matrix (a) Identity -------------------------------------------------------------------

def test_identity_unit_isolation(tmp_path):
    """Changing only the unit changes which symbol file is checked (no cross-unit reuse)."""
    cfg = tmp_path / "config"
    cfg.mkdir()
    (cfg / "symbols.us.ovl.st00.txt").write_text("St00_entry_spawn_lists = 0x8011AC60;\n", encoding="utf-8")
    (cfg / "symbols.us.ovl.st01.txt").write_text("St01_entry_spawn_lists = 0x80105000;\n", encoding="utf-8")
    assert check_symbol_entries(cfg, [("t", "st00", "St00_entry_spawn_lists")], root=tmp_path) == []
    errs = check_symbol_entries(cfg, [("t", "st01", "St00_entry_spawn_lists")], root=tmp_path)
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


@pytest.mark.parametrize("kw, match", [
    ({"sym_extra_bytes": b"\x00" * 4}, "partial .symtab"),
    ({"sym_entsize": 0}, "entsize 0"),
    ({"sym_entsize": 24}, "entsize 24"),
    ({"sym_size_override": 0x10000}, "truncated .symtab"),
])
def test_all_five_elf_symtab_readers_reject_broken_symtab(tmp_path, kw, match):
    """Planted faults: cut .symtab (partial record), zero entsize, wrong entsize, truncated .symtab across all 5 readers."""
    elf_bytes = _make_elf32([("", 0), ("St00_entry_spawn_lists", 0x8011AC60)], include_shstrtab=True, **kw)
    elf = tmp_path / "broken.elf"
    elf.write_bytes(elf_bytes)
    with pytest.raises(stage_spawns.SetupError, match=match):
        stage_spawns.elf_symbol_table(elf)
    with pytest.raises(dualentry.InputError, match=match):
        dualentry.elf_tables(elf_bytes)
    with pytest.raises(shift.ShiftError, match=match):
        shift.read_object_info(elf, symbols=True)
    with pytest.raises(tablecheck.SetupError, match=match):
        tablecheck.Elf(elf)
    with pytest.raises(absrefs.AbsrefsError, match=r"partial|multiple|entsize|entry size|truncated"):
        absrefs.read_object(elf)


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
    ({"sym_entsize": 0}, "entsize 0"),
    ({"sym_entsize": 20}, "entsize 20"),
    ({"sym_extra_bytes": b"\x01\x02\x03"}, "partial .symtab"),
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
