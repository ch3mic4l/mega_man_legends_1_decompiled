#!/usr/bin/env python3
"""Data symbols of the PC build: `build/pc/syms.ld`, the linker input that gives every main-EXE data symbol that is not
yet C its place in the PS1 RAM image (docs/PLAN.md section 2.7, item 2; docs/pc-port.md, "Data symbols").

    .venv/bin/python tools/pc/gen_syms.py --elf build/us/main.elf --out build/pc/syms.ld [--overlay-elf build/us/ovl/st01.elf ...] [OBJECT.o ...]

Input: the symbol table of the matching build's main ELF (names and addresses only; no section contents are read) and
the PC objects (`OBJECT.o`, host ELF). Output: one linker-script line per symbol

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
does not have: an overlay's own data symbols (`D_80100C88`) and the main addresses only overlay code names. Data lives in `ps1ram` at the
same address whichever overlay is loaded, and a data name is the same name at the same address in every overlay that has it (2,947 names are
defined by more than one overlay, all at one address), so the names stay unprefixed (only functions are prefixed, tools/pc/ovl_link.py). A
name at two addresses, in two ELFs or against main's, is an error.
A symbol that a PC object defines (a global, a weak or a common symbol) is dropped: its definition in C replaces the
RAM-image slot (stage 2 of docs/PLAN.md section 2.7's data model).

Exit 0; 1 on bad input (a symbol listed at two addresses, a malformed ELF); 2 for a missing file. One summary line on
stderr: how many symbols were written, dropped as C-defined, and skipped (by reason).
"""
import argparse
import io
import re
import sys
from collections import Counter
from pathlib import Path

from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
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
    return [(s.name, s["st_value"], s["st_info"]["bind"], s["st_info"]["type"], s["st_shndx"])
            for s in tab.iter_symbols()]


def place(addr):
    """The linker expression for PS1 `addr`, or None when it is neither RAM nor the scratchpad."""
    if RAM_BASE <= addr < RAM_BASE + RAM_SIZE:
        return f"ps1ram + 0x{addr - RAM_BASE:X}"
    if SCRATCH_BASE <= addr < SCRATCH_BASE + SCRATCH_SIZE:
        return f"g_scratch + 0x{addr - SCRATCH_BASE:X}"
    return None


def named_data(root=ROOT):
    """The data names of the symbol files (`config/symbols.us.main.txt` and the overlays': an entry without `type:func`). An absolute `NOTYPE`
    symbol of such a name is data like a `D_xxxxxxxx` one: a global that was named (docs/naming.md) keeps the address splat gave it."""
    out = set()
    for p in sorted(Path(root).glob("config/symbols.us.*.txt")):
        if "psyq" not in p.name:
            out |= {n for n, (_, is_func) in symfile.parse(p.read_text()).items() if not is_func}
    return out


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


def defined_by(object_paths):
    """The names the PC objects define: a global, weak or common symbol that is not undefined."""
    names = set()
    for path in object_paths:
        for name, _, bind, typ, shndx in symbols(open_elf(path)):
            if name and shndx != "SHN_UNDEF" and bind in ("STB_GLOBAL", "STB_WEAK") \
                    and typ in ("STT_OBJECT", "STT_FUNC", "STT_NOTYPE", "STT_COMMON", "STT_TLS"):
                names.add(name)
    return names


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
    ap.add_argument("objects", nargs="*", help="the PC objects: a symbol one of them defines is not emitted")
    args = ap.parse_args(argv)
    try:
        named = named_data()
        syms, skipped = data_symbols(args.elf, named)
        from_overlays = add_overlay_symbols(syms, args.overlay_elf, named)
        c_defined = defined_by(args.objects)
        dropped = sorted(n for n in syms if n in c_defined)
        for n in dropped:
            del syms[n]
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
          f"{len(dropped)} defined in C, {sum(skipped.values())} skipped ({why})", file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
