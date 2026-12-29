#!/usr/bin/env python3
"""Data symbols of the PC build: `build/pc/syms.ld`, the linker input that gives every main-EXE data symbol that is not
yet C its place in the PS1 RAM image (docs/PLAN.md section 2.7, item 2; docs/pc-port/data-symbols.md, "Data symbols").

    .venv/bin/python tools/pc/gen_syms.py --elf build/us/main.elf --out build/pc/syms.ld [--overlay-elf build/us/ovl/st01.elf ...] [--nm NM] [OBJECT.o ...]

Input: the symbol table of the matching build's main ELF (names and addresses only; no section contents are read) and
the PC objects (`OBJECT.o`: host ELF, read directly; or, with `--nm NM`, any format NM reads: the Windows build's COFF objects through
MinGW's nm). Output: one linker-script line per symbol

    PROVIDE(D_800C3560 = ps1ram + 0xC3560);          /* RAM: ps1ram + (address & 0x1FFFFF) */
    PROVIDE(D_1F800048 = g_scratch + 0x48);          /* scratchpad: g_scratch + offset */

The file is an input file of the host link, not a `-T` script (a linker script given as an input file adds to the
default script). `PROVIDE` defines a name only when something references it and nothing else defines it, so the
executable carries just the symbols the linked code uses, and an object that defines one wins instead of colliding.

Which symbols (all four must hold):
  * global, a C identifier (no `.`: `.L` labels and the `.NON_MATCHING` twins of the matching build are out);
  * data: an ELF `OBJECT` symbol (cc1/splat objects with a size), or an absolute `NOTYPE` symbol named `D_xxxxxxxx` or named in
    the symbol files without `type:func` (splat's undefined-symbol list: an address that code reads or writes and no object defines;
    a global given a name keeps its slot, docs/naming.md);
    function symbols (`FUNC`, and the labels around them) are never emitted: the PC binary holds only C, and a
    reference to a function that is not C yet stays an undefined-reference error at link (later: a stub, M7);
  * not a `jtbl_` jump table (a `switch` compiled by the host compiler has its own table);
  * its address is main RAM (KSEG0 0x80000000-0x801FFFFF) or the scratchpad window (0x1F800000, PS1_SCRATCH_SIZE
    bytes). That includes addresses in the overlay windows (0x80100000, 0x800D8800) that main's symbol lists name:
    chunk data lands at the same `ps1ram` offsets (docs/PLAN.md section 2.7).
The overlays' data (`--overlay-elf FILE`, repeatable: the 44 `build/us/ovl/<id>.elf`) is added by the same rules, for the names main's ELF
does not have: an overlay's own data symbols (`St01_pool_20_handler_rows`) and the main addresses only overlay code names. Data lives in `ps1ram` at the
same address whichever overlay is loaded, and a data name is the same name at the same address in every overlay that has it (2,947 names are
defined by more than one overlay, all at one address), so the names stay unprefixed (only functions are prefixed, tools/pc/ovl_link.py). A
name at two addresses, in two ELFs or against main's, is an error.
A symbol that a PC object defines (a global, a weak or a common symbol) is dropped: its definition in C replaces the
RAM-image slot (stage 2 of docs/PLAN.md section 2.7's data model).
Second link names (`--aliases config/link_aliases.us.txt`, the file the overlays' PS1 links read: tools/ovl_symbols.py, "Second link
names"): each `ALIAS = TARGET;` gets TARGET's slot, so both names reach the same bytes (`PROVIDE(Scene_work = ps1ram + 0xC4C48);` beside
`PROVIDE(D_800C4C48 = ps1ram + 0xC4C48);`). When a PC object defines TARGET in C, the alias names that definition
(`PROVIDE(Scene_work = D_800C4C48);`). An alias a PC object defines itself is dropped like any other name. A target that is neither a data
symbol nor defined in C, and an alias an ELF gives another address than its target's, are errors (exit 1).

Exit 0; 1 on bad input (a symbol listed at two addresses, a malformed ELF); 2 for a missing file. One summary line on
stderr: how many symbols were written, dropped as C-defined, and skipped (by reason).
"""
import argparse
import io
import re
import struct
import sys
from collections import Counter
from pathlib import Path

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile
from elftools.elf.enums import ENUM_ST_INFO_BIND, ENUM_ST_INFO_TYPE, ENUM_ST_SHNDX

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
import ovl_symbols  # noqa: E402
from mml_temp import scratch  # noqa: E402
import symfile  # noqa: E402

# the PS1 address windows (include/memmap.h is the source of truth; the generator runs without a compiler)
RAM_BASE = 0x80000000
RAM_SIZE = 0x200000
SCRATCH_BASE = 0x1F800000
SCRATCH_SIZE = 0x2000

IDENT = re.compile(r"[A-Za-z_][A-Za-z0-9_]*$")
SPLAT_ADDR_NAME = re.compile(r"D_[0-9A-F]{8}$")


class GenError(Exception):
    """A usage or input error (exit status 1, or 2 for a missing file)."""

    def __init__(self, msg, code=1):
        super().__init__(msg)
        self.code = code


def open_elf(path):
    try:
        data = Path(path).read_bytes()
    except OSError as e:
        raise GenError(f"{path}: {e.strerror}", 2) from None
    try:
        return ELFFile(io.BytesIO(data))
    except ELFError as e:
        raise GenError(f"{path}: not an ELF file: {e}") from None


def symbols(elf):
    """Every symbol of the ELF's `.symtab` as (name, value, bind, type, shndx); [] without one."""
    tab = elf.get_section_by_name(".symtab")
    if tab is None:
        return []
    # Parsing a Construct Container per symbol takes ~14 s for all PS1 ELFs.
    # Decode the fixed ELF records directly; keep pyelftools' enum vocabulary
    # and support both ELF classes and byte orders (PC objects use ELF64).
    record = struct.Struct(("<" if elf.little_endian else ">") +
                           ("IIIBBH" if elf.elfclass == 32 else "IBBHQQ"))
    raw = tab.data()
    strings = elf.get_section(tab["sh_link"]).data()
    stride = tab["sh_entsize"]
    if stride < record.size or len(raw) % stride:
        raise GenError("malformed ELF symbol table size")
    binds = {v: k for k, v in ENUM_ST_INFO_BIND.items() if isinstance(v, int)}
    types = {v: k for k, v in ENUM_ST_INFO_TYPE.items() if isinstance(v, int)}
    indices = {v: k for k, v in ENUM_ST_SHNDX.items() if isinstance(v, int)}
    out = []
    for offset in range(0, len(raw), stride):
        fields = record.unpack_from(raw, offset)
        if elf.elfclass == 32:
            name, value, _size, info, _other, shndx = fields
        else:
            name, info, _other, shndx, value, _size = fields
        end = strings.find(b"\0", name)
        if name >= len(strings) or end < 0:
            raise GenError("malformed ELF symbol name")
        out.append((strings[name:end].decode("utf-8", errors="replace"), value,
                    binds.get(info >> 4, info >> 4), types.get(info & 15, info & 15), indices.get(shndx, shndx)))
    return out


def place(addr):
    """The linker expression for PS1 `addr`, or None when it is neither RAM nor the scratchpad."""
    if RAM_BASE <= addr < RAM_BASE + RAM_SIZE:
        return f"ps1ram + 0x{addr - RAM_BASE:X}"
    if SCRATCH_BASE <= addr < SCRATCH_BASE + SCRATCH_SIZE:
        return f"g_scratch + 0x{addr - SCRATCH_BASE:X}"
    return None


def named_data(root=ROOT):
    """`symfile.data_names`: an absolute `NOTYPE` symbol of such a name is data like a `D_xxxxxxxx` one (a global that was named,
    docs/naming.md, keeps the address splat gave it)."""
    return symfile.data_names(root)


def classify(name, value, bind, typ, shndx, named=()):
    """('data', expr) for a symbol that gets a slot, else ('skip', reason). `named`: see `named_data`."""
    if bind != "STB_GLOBAL":
        return "skip", "not global"
    if not IDENT.match(name):
        return "skip", "not a C identifier (label, .NON_MATCHING twin)"
    if name.startswith("jtbl_"):
        return "skip", "jump table"
    if typ == "STT_FUNC":
        return "skip", "function"
    if typ == "STT_OBJECT":
        pass
    elif typ == "STT_NOTYPE" and shndx == "SHN_ABS" and (SPLAT_ADDR_NAME.match(name) or name in named):
        pass
    else:
        return "skip", "not a data symbol"
    expr = place(value)
    if expr is None:
        return "skip", "address outside RAM and scratchpad"
    return "data", expr


def data_symbols(elf_path, named=()):
    """({name: (address, expr)} of the data symbols of an ELF (main's, or an overlay's), Counter of the skip reasons)."""
    out, skipped = {}, Counter()
    for name, value, bind, typ, shndx in symbols(open_elf(elf_path)):
        if not name:
            continue
        kind, what = classify(name, value, bind, typ, shndx, named)
        if kind == "skip":
            skipped[what] += 1
            continue
        if name in out and out[name][0] != value:
            raise GenError(f"{elf_path}: {name} is defined at 0x{out[name][0]:08X} and at 0x{value:08X}")
        out[name] = (value, what)
    return out, skipped


def add_overlay_symbols(syms, overlay_elfs, named=()):
    """Adds to `syms` ({name: (address, expr)}) the data symbols of the overlay ELFs that it does not have; returns how many. A name at two
    addresses (in `syms` or between two overlay ELFs) is a GenError."""
    added = {}
    for path in overlay_elfs:
        data, _skipped = data_symbols(path, named)
        for name, (addr, expr) in data.items():
            known = syms.get(name) or added.get(name)
            if known is not None:
                if known[0] != addr:
                    raise GenError(f"{path}: {name} is at 0x{addr:08X}, elsewhere at 0x{known[0]:08X}")
                continue
            added[name] = (addr, expr)
    syms.update(added)
    return len(added)


# The range crt0 clears (asm/us/main/psyq_crt0.s: the first instructions load these two addresses as the bounds of a word-store loop of
# zero): splat names them D_80098158 and D_800C5688. splat's `main_BSS_END` (0x800D8800) is not the clear range: it ends the whole bss
# section as the linker script lays it out, 0x13178 bytes further than crt0 clears.
BSS_START_SYMBOL, BSS_END_SYMBOL = "D_80098158", "D_800C5688"
BSS_PROVIDED = ("pc_main_bss_start", "pc_main_bss_end")


def bss_bounds(elf_path):
    """(start, end) of the range crt0 clears, the addresses of the symbols `D_80098158` and `D_800C5688` (see above), or None when the
    ELF has not both. A range that is not inside RAM, or empty, is an error."""
    found = {}
    for name, value, bind, _, _ in symbols(open_elf(elf_path)):
        if name in (BSS_START_SYMBOL, BSS_END_SYMBOL) and bind == "STB_GLOBAL" and name not in found:
            found[name] = value
    if len(found) != 2:
        return None
    start, end = found[BSS_START_SYMBOL], found[BSS_END_SYMBOL]
    if place(start) is None or not RAM_BASE <= end <= RAM_BASE + RAM_SIZE or end <= start:
        raise GenError(f"{elf_path}: {BSS_START_SYMBOL} 0x{start:08X} .. {BSS_END_SYMBOL} 0x{end:08X} is not a range inside RAM")
    return start, end


# --- the PC objects through binutils (m7-wincfg1) -------------------------------------------------------------------------------------
# The PC objects of the Windows build are COFF, which the ELF reader above cannot read. With `--nm TOOL` the objects' symbols are read
# from TOOL's System V listing (`nm -f sysv`: name|value|class|type|size|line|section) instead: MinGW's `x86_64-w64-mingw32-nm` for COFF,
# the host `nm` for ELF (the same result as the ELF reader; tests/test_gen_syms.py and docs/pc-windows.md, dependency 21). The PS1 ELFs
# (`--elf`, `--overlay-elf`) are always read directly. closure.py uses the same listing, and objdump's section and relocation listings.

def run_listing(cmd, paths, cwd=None):
    """stdout of `cmd` + the paths (passed in an @file, so a thousand objects fit one command line); GenError when the tool fails."""
    import subprocess
    if not paths:
        return ""
    # the @file lives in managed scratch (tools/mml_temp.py: ~/.cache/mml-tmp or MML_TMPDIR), removed on success and failure
    with scratch("pc") as tmp:
        rsp = tmp / "listing.rsp"
        rsp.write_text("\n".join(f'"{p}"' for p in paths) + "\n")
        try:
            p = subprocess.run([*cmd, f"@{rsp}"], capture_output=True, text=True, cwd=cwd)
        except OSError as e:
            raise GenError(f"{cmd[0]}: {e.strerror}", 2) from None
    # nm exits 1 for an object without symbols ("no symbols" on stderr) but lists the others
    errs = [ln for ln in p.stderr.splitlines() if ln.strip() and not ln.rstrip().endswith("no symbols")]
    if p.returncode not in (0, 1) or errs:
        raise GenError(f"{' '.join(cmd)}: exit {p.returncode}: {' '.join(errs)[:400]}")
    return p.stdout


def nm_listing(nm, paths, cwd=None):
    """{path: [(name, class letter, section)]} of every symbol (local ones too) of each object, from `nm -f sysv`. An object without
    symbols has an empty list. The class letters are nm's: `U` undefined, `w`/`v` weak undefined, `C` common, `A` absolute, upper case a
    global (or a defined weak `W`/`V`), lower case a local."""
    out = {p: [] for p in paths}
    current = None
    for line in run_listing([nm, "-f", "sysv"], paths, cwd).splitlines():
        if line.startswith("Symbols from ") and line.endswith(":"):
            current = line[len("Symbols from "):-1]
            if current not in out:
                raise GenError(f"{nm}: a listing of {current}, which was not asked for")
            continue
        f = line.split("|")
        if current is None or len(f) != 7:
            continue
        name, letter, section = f[0].strip(), f[2].strip(), f[6].strip()
        if name and len(letter) == 1:
            out[current].append((name, letter, section))
    return out


def nm_defines(letter):
    """True for an nm class letter of a defined global or weak symbol (what the ELF reader's `defined_by` takes): upper case but `U`
    (undefined) and `N` (debugging), or `u` (a unique global)."""
    return (letter.isupper() and letter not in "UN") or letter == "u"


def defined_by_nm(object_paths, nm):
    """`defined_by` through nm (`--nm`): the names the objects define, read from nm's listing (COFF or ELF)."""
    names = set()
    for rows in nm_listing(nm, [str(p) for p in object_paths]).values():
        names.update(name for name, letter, _ in rows if nm_defines(letter))
    return names


def defined_by(object_paths):
    """The names the PC objects define: a global, weak or common symbol that is not undefined."""
    names = set()
    for path in object_paths:
        for name, _, bind, typ, shndx in symbols(open_elf(path)):
            if name and shndx != "SHN_UNDEF" and bind in ("STB_GLOBAL", "STB_WEAK") \
                    and typ in ("STT_OBJECT", "STT_FUNC", "STT_NOTYPE", "STT_COMMON", "STT_TLS"):
                names.add(name)
    return names


def apply_aliases(syms, aliases, c_defined, elf_addrs=None):
    """Adds each (alias, target) of `aliases` to `syms` ({name: (address, expr)}, after the C-defined names were dropped) with its target's
    slot; for a target `c_defined` holds, the expression is the target's name. Returns [(alias, target)] added. `elf_addrs` ({name: address},
    every global the ELFs define) checks that an alias an ELF already holds (an overlay ELF links main.symbols.ld) sits at its target's
    address. GenError for a target with no slot and no C definition, or an alias at another address."""
    added = []
    elf_addrs = elf_addrs or {}
    for alias, target in aliases:
        if alias in c_defined:
            continue
        if target in syms:
            addr, expr = syms[target]
        elif target in c_defined:
            addr, expr = elf_addrs.get(target), target
        else:
            raise GenError(f"alias {alias} = {target}: {target} is not a data symbol of the ELFs and no PC object defines it")
        if alias in elf_addrs and addr is not None and elf_addrs[alias] != addr:
            raise GenError(f"alias {alias} is at 0x{elf_addrs[alias]:08X} in an ELF, its target {target} at 0x{addr:08X}")
        syms[alias] = (addr if addr is not None else 0, expr)
        added.append((alias, target))
    return added


def read_alias_file(path):
    """[(alias, target)] of a second-link-name file (tools/ovl_symbols.py `read_aliases`); GenError for a bad or missing file."""
    try:
        return ovl_symbols.read_aliases(Path(path).read_text().splitlines())
    except OSError as e:
        raise GenError(f"{path}: {e.strerror}", 2) from None
    except ValueError as e:
        raise GenError(f"{path}: {e}") from None


def global_addresses(elf_paths):
    """{name: address} of the global symbols of the ELFs (the first ELF's address wins; data_symbols checks the data ones agree)."""
    out = {}
    for path in elf_paths:
        for name, value, bind, _typ, shndx in symbols(open_elf(path)):
            if name and bind == "STB_GLOBAL" and shndx != "SHN_UNDEF":
                out.setdefault(name, value)
    return out


def render(syms, elf_label, bss=None):
    """The text of syms.ld for {name: (address, expr)}, sorted by address then name, then (with `bss` = (start, end)) the two symbols
    `pc_main_bss_start` / `pc_main_bss_end` that tell pc_game which range of ps1ram to clear after loading the EXE (the EXE header
    carries no bss range)."""
    lines = [
        f"/* generated by tools/pc/gen_syms.py from {elf_label} (symbol names and addresses only): do not edit,",
        " * do not commit. One line per main-EXE data symbol that no PC object defines; PROVIDE: only what is referenced. */",
    ]
    for name, (addr, expr) in sorted(syms.items(), key=lambda kv: (kv[1][0], kv[0])):
        lines.append(f"PROVIDE({name} = {expr});")
    if bss is not None:
        for name, addr in zip(BSS_PROVIDED, bss):
            lines.append(f"PROVIDE({name} = ps1ram + 0x{addr - RAM_BASE:X});")
    return "\n".join(lines) + "\n"


def main(argv=None):
    ap = argparse.ArgumentParser(description="Generate the linker input that places main's data symbols in ps1ram.")
    ap.add_argument("--elf", required=True, help="the matching build's main ELF (build/us/main.elf)")
    ap.add_argument("--out", required=True, help="the linker input file to write (build/pc/syms.ld)")
    ap.add_argument("--overlay-elf", action="append", default=[], help="an overlay's ELF (build/us/ovl/<id>.elf), repeatable: its data symbols")
    ap.add_argument("--aliases", help="second link names, `ALIAS = TARGET;` lines (config/link_aliases.us.txt): ALIAS gets TARGET's slot")
    ap.add_argument("--nm", help="read the PC objects' symbols through this nm (`x86_64-w64-mingw32-nm` for the Windows build's COFF "
                    "objects, `nm` for ELF) instead of the ELF reader")
    ap.add_argument("objects", nargs="*", help="the PC objects: a symbol one of them defines is not emitted")
    args = ap.parse_args(argv)
    try:
        named = named_data()
        syms, skipped = data_symbols(args.elf, named)
        from_overlays = add_overlay_symbols(syms, args.overlay_elf, named)
        c_defined = defined_by_nm(args.objects, args.nm) if args.nm else defined_by(args.objects)
        dropped = sorted(n for n in syms if n in c_defined)
        for n in dropped:
            del syms[n]
        aliased = []
        if args.aliases:
            aliased = apply_aliases(syms, read_alias_file(args.aliases), c_defined, global_addresses([args.elf, *args.overlay_elf]))
        bss = bss_bounds(args.elf)
        text = render(syms, args.elf, bss)
    except GenError as e:
        print(f"gen_syms: {e}", file=sys.stderr)
        return e.code
    out = Path(args.out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(text)
    why = ", ".join(f"{n} {r}" for r, n in sorted(skipped.items()))
    print(f"gen_syms: {len(syms)} data symbols written to {args.out} ({from_overlays} from {len(args.overlay_elf)} overlay ELFs), "
          f"{len(dropped)} defined in C, {len(aliased)} alias(es), {sum(skipped.values())} skipped ({why})", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
