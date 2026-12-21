#!/usr/bin/env python3
"""decomp-permuter for one function of the M4 loop (docs/PLAN.md section 2.6).

    .venv/bin/python tools/permute.py func_X [--unit NAME] [--time 30m] [--prepare] [permuter options, e.g. -j 4 --stop-on-zero]

Run this low-level preparation/search inside an MJS job. The public
tools/permute.sh client uses --cores and submits MJS work; see docs/mjs.md.

For a near-match (`tools/diff.py` shows a few differing lines): the permuter randomly rewrites the function's C and
keeps the variants that compile to fewer differences from the original code. This wrapper sets it up for our
pipeline and runs it.

The function must already be C (still `INCLUDE_ASM`'d: nothing to permute; a FUNCTIONAL function, `#ifdef NON_MATCHING`
C with its `INCLUDE_ASM` in the other branch, is imported as C, since the permuter defines NON_MATCHING). The unit comes
from tools/diff.py's lookup (`--unit` if several units have the name), so `make` and `make expected` must have run;
an `expected/` missing or older than its inputs (splat yaml, EXE, symbol files) is an error naming `make expected`.
In a fresh checkout (an MJS job's clone) the missing parts are built first (build_missing: configure.py, the unit's
expected object and its linked ELF, each on a `permute: building ...` line); a stale build stays an error.

What it builds, in `build/us/permute/<func>/` (gitignored, like all of build/; never committed):
  permuter_settings.toml  what import.py reads: compiler_type gcc, the compile and assemble commands, the prelude
  prelude.inc             the assembler prelude of the target (include/macro.inc, jump tables and data labels made local)
  target-src.s            the function's original code, cut out of `make expected`'s full disassembly of its C file
                          (expected/split/<unit>/asm/<file>.s, `glabel`..`endlabel`), plus the jump tables it uses
                          (from the same `.s` in LOGO and main, from the unit's data `.s` in an overlay). Always this
                          source, never asm/us/.../nonmatchings/<func>.s: splat rewrites that file only while the
                          function is `INCLUDE_ASM`, so for a function that is C it is a leftover with the symbol
                          names of the day it was last asm (stale after a symbol change), while the full disassembly
                          is regenerated for every function, so the target is the same asm or C
  nonmatchings/<func>[-N]/  import.py's directory, one per run (a fresh one each time so the current C is imported):
      base.c        the function's C and the unit's context, preprocessed by import.py (`-DPERMUTER -DNON_MATCHING`)
      target.o      target-src.s assembled with the unit's `as` flags: the original code of this one function
      compile.sh    the unit's pipeline (cpp | cc1 | maspsx | as) with the file's -G and opt (`files:` of compilers.yaml), from configure.cc_stages: the
                    same list ninja's rule is built from, so they cannot drift apart
      settings.toml func_name, compiler_type = "gcc"
      output-<score>-<n>/{source.c,score.txt,diff.txt}   written by the permuter for each improvement

The jump-table and data labels of the target are local, so a reference to one is `.rodata + offset`, as in what the
compiler emits for a one-function translation unit (a `switch`'s table comes out at the start of `.rodata`). The
permuter can therefore reach score 0 for a function with a table in LOGO or main. Data the function uses from
elsewhere (`D_...`, functions) stays a symbol on both sides, so declare it `extern` in the C (as the build needs).
A string literal in the C is `.rodata + offset` in our object; in the original it is one shared symbol: leave that
string as an `INCLUDE_RODATA` blob and refer to it by an `extern` (docs/rodata.md). target.o is checked against the
expected object of `make expected` (same size, same relocations by offset, type, symbol and addend, same instruction
bits except those a relocation fills in; the function's own jump-table labels are compared by their place in
`.rodata`, so two tables stay two tables): a disagreement is an error, never a silent wrong target.

Machine load: `-j16` (the cap of tools/pc/jobs.py) and `nice -n 10` by default; pass `-j N` for another number (the cap was 3 while
this machine had 31 GiB of RAM, when big parallel builds froze it from OOM; 12 from 62 GiB, 2026-10-09; it is 16 since the 16-core CPU, 2026-10-22). Never `-J`: that sends the source to permuter@home, a third party
(docs/legal.md), and is refused in every spelling (`-JJ`, `-Jj3`, `--pah`, `--prio=2`): the options are read by the
permuter's own argument parser, so cluster and abbreviation rules are its. `--time` stops the run after that long (`90s`, `30m`, `2h`); `--prepare` builds the
directory, runs the linked preflight and prints how to start an eligible search. Ctrl-C ends a run; the best result so far stays on disk.
The permuter runs in a process group of its own, led by tools/permute_guard.py, a small supervisor that stays
responsible for the whole group until its last member is gone (the permuter's workers can outlive its parent). It
SIGINTs the group, so the workers stop too, and SIGKILLs what is left after 15 s, on `--time`, on Ctrl-C / SIGTERM /
SIGHUP to this wrapper, and when the wrapper itself dies (SIGKILL, the OOM killer): the guard notices its parent
changed within a fraction of a second and a wrapper that was already gone at start-up means nothing is started. The
guard's own deadline is `--time` plus 5 s, for a wrapper that hangs. Linux only (/proc). Each run imports into a new
`nonmatchings/<func>[-N]/`; the earlier ones stay (delete `build/us/permute/<func>` to clean up), so a `-2`, `-3`
means "run again", not an error.

Reading a result: the run ends by printing the lowest-scoring `output-*` directory. `source.c` is the whole file the
permuter wrote (`--no-context-output` drops the context above the function); copy the function back into
src/, `ninja && tools/diff.py func_X`, then `make check`. `diff.txt` is the permuter's own diff; its score is not the
same number as tools/diff.py's. Searches count stack and branch differences. Preflight compares the imported start,
the full NON_MATCHING unit and the normal unit with only the target's C enabled. A zero start ends preflight with
a distinct message for a linked match in the normal unit or a linked mismatch.
Always confirm any candidate with tools/diff.py.

Exit status: 0 (also when no match was found), 2 for a refusal or an error.
"""
import argparse
import functools
import json
import os
import re
import shlex
import signal
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import toml
from elftools.elf.enums import ENUM_RELOC_TYPE_MIPS

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))            # configure.py
sys.path.insert(0, str(ROOT / "tools"))
sys.path.append(str(ROOT / "tools" / "pc"))   # jobs.py only: appended, so nothing in tools/ is shadowed
import configure  # noqa: E402
import decompile  # noqa: E402  (INCLUDE_ASM lines, the jump tables an overlay keeps in its data .s)
import diff  # noqa: E402  (unit lookup, function symbols)
import gprobe  # noqa: E402  (compile a scratch source with the original unit settings)
import jobs  # noqa: E402  (the one job cap, tools/pc/jobs.py)
import m2ctx  # noqa: E402  (unit -> effective compiler settings)
import symfile  # noqa: E402  (the address of a named function)

PERMUTER_DIR = Path("tools/decomp-permuter")
DEFAULT_JOBS = jobs.PC_JOBS
NICE = 10
OBJDUMP = "mipsel-linux-gnu-objdump -drz -m mips:3000"
SCORE_OPTIONS = ("--stack-diffs", "--no-ignore-branch-targets")

PRELUDE = """\
.set noat
.set noreorder
.include "macro.inc"
.purgem dlabel
.macro dlabel label, visibility=local
    .\\visibility \\label
    .type \\label, @object
    \\label:
.endm
.purgem jlabel
.macro jlabel label, visibility=local
    .\\visibility \\label
    \\label:
.endm
"""


class PermuteError(Exception):
    """A refusal or an environment problem: exit status 2."""


# --- the function ------------------------------------------------------------------------------------

def refuse_if_asm(text, func, source):
    """Nothing to permute: `func` has no C. A real `INCLUDE_ASM(..., func)` outside any NON_MATCHING group means
    the function is still asm; a definition is what import.py needs."""
    live = [f for f in decompile.find_include_asm(text, func) if not f[2]]
    if live:
        raise PermuteError(f"{func} is still INCLUDE_ASM in {source} (line {live[0][0] + 1}): nothing to permute; "
                           f"tools/decompile.py {func} --write first")
    code = decompile.scan_source(text)[0]
    # A prototyped definition, or a K&R one (parameter declarations between the `)` and the `{`).
    if not re.search(r"\b" + re.escape(func) + r"\s*\([^;{}]*\)\s*(?:[^;{}()]+;\s*)*\{", code):
        raise PermuteError(f"{source} has no definition of {func}")


def expected_paths(root, unit_name):
    """(the unit's full-disassembly `.s` of this C file, its `.splat-stamp`, the folder of its data `.s`), all under
    `expected/split/<link unit>` (tools/expected.py): LOGO and main `main.s`, `game.s`, an overlay `text.s` and so on."""
    link, _, stem = unit_name.partition("/")
    out = Path(root) / "expected" / "split" / link
    return out / "asm" / f"{stem}.s", out / ".splat-stamp", out / "asm" / "data"


def splat_input_paths(link, version="us"):
    """The files `make expected` reads for the link unit (configure.build_expected's inputs): the splat yaml, the EXE
    and the symbol files, and tools/expected.py."""
    units = configure.load_units(version)
    if link not in units:
        raise PermuteError(f"config/units.{version}.yaml has no link unit {link}")
    return [*configure.splat_inputs(units[link]["splat"])[0], ROOT / "tools" / "expected.py"]


def expected_asm(root, unit_name, version="us"):
    """The unit's full-disassembly `.s` of `make expected`, checked to be there and no older than its inputs."""
    asm, stamp, _ = expected_paths(root, unit_name)
    if not (asm.is_file() and stamp.is_file()):
        raise PermuteError(f"{asm.relative_to(root)} is missing: run `make expected` (splat --make-full-disasm-for-code "
                           "writes it)")
    old = [p for p in splat_input_paths(unit_name.partition("/")[0], version)
           if p.exists() and p.stat().st_mtime > stamp.stat().st_mtime]
    if old:
        raise PermuteError(f"{asm.relative_to(root)} is older than {old[0].name}: run `make expected`")
    return asm


def function_block(text, func, source):
    """The lines of `func` in a full-disassembly `.s`: from its `nonmatching func, size` line (or its `glabel`) to
    `endlabel func`."""
    lines = text.split("\n")
    start = next((i for i, l in enumerate(lines) if re.fullmatch(r"\s*glabel\s+" + re.escape(func) + r"\s*", l)), None)
    end = next((i for i, l in enumerate(lines) if re.fullmatch(r"\s*endlabel\s+" + re.escape(func) + r"\s*", l)), None)
    if start is None or end is None or end < start:
        raise PermuteError(f"{func} is not a function of {source}")
    if start and re.match(r"\s*nonmatching\s+" + re.escape(func) + r"\b", lines[start - 1]):
        start -= 1
    elif start > 1 and not lines[start - 1].strip() and re.match(r"\s*nonmatching\s+" + re.escape(func) + r"\b",
                                                                  lines[start - 2]):
        start -= 2
    return "\n".join(lines[start:end + 1])


def jtbl_block(text, name):
    """The lines of `dlabel <name>` up to the next label or directive, from a data `.s`; None if not defined."""
    lines = text.split("\n")
    for i, l in enumerate(lines):
        if re.match(r"\s*dlabel\s+" + re.escape(name) + r"\s*$", l):
            out = [l]
            for m in lines[i + 1:]:
                if re.match(r"\s*(nonmatching|dlabel|glabel|jlabel|enddlabel|endlabel|\.section)\b", m):
                    break
                out.append(m)
            while out and not out[-1].strip():
                out.pop()
            return "\n".join(out)
    return None


def target_source(asm, data_dir, func):
    """The assembly of target.o: `func` cut out of the full-disassembly `asm` (a path), with the jump tables it uses
    that the block does not define as local `.rodata` ahead of it. main and LOGO keep the tables in the same `.s`,
    an overlay's are in its data `.s` (`data_dir`)."""
    text = Path(asm).read_text()
    body = function_block(text, func, Path(asm).name)
    used = {n for n in decompile.RODATA_SYM.findall(body) if n.startswith("jtbl_")}
    wanted = sorted(used - decompile.defined_labels(body))
    blocks = []
    if wanted:
        texts = [text] + [f.read_text() for f in sorted(Path(data_dir).glob("*.s"))]
        for name in wanted:
            block = next((b for b in (jtbl_block(t, name) for t in texts) if b), None)
            if block is None:
                raise PermuteError(f"{name}, used by {func}, is defined in no `.s` of {Path(asm).name} or its data/")
            blocks.append(block)
    head = ".section .rodata\n.align 3\n" + "\n.align 3\n".join(blocks) + "\n" if blocks else ""
    return head + ".section .text\n" + body + "\n"


# --- the commands ------------------------------------------------------------------------------------

def unit_stages(unit_name, source, version="us"):
    """(compiler settings, cc_stages) of a unit's C file `source`: the build's own pipeline (its -G included)."""
    comp = m2ctx.unit_compiler(unit_name, version, source)
    return comp, configure.cc_stages(comp, comp["g"])


def compiler_command(stages):
    """`cpp ... | cc1 ... | maspsx ... | as ...` as one string; import.py puts the input after the cpp stage and
    `-o "$OUTPUT"` after the last (compile.sh)."""
    return " | ".join(shlex.join(s) for s in stages)


def assembler_command(stages):
    """The unit's `as` (flags of config/compilers.yaml and -Iinclude) for target-src.s; import.py adds file and -o."""
    return shlex.join(stages[3])


# Off by default (m7-permtune1): the passes that rewrite a callee's or an extern's declared type. They produced every
# refused hit so far (the incompatible-call form [P5]: IMPL-Q1 2026-11-30, W4 2026-12-05; permhits1/2, promo1hits1), so
# their search time goes to forms that can land. `type_passes=True` (`--type-passes`) keeps the permuter's own weights.
TYPE_PASSES = ("perm_randomize_function_type", "perm_randomize_external_type")


def weight_overrides(type_passes=False):
    """The [weight_overrides] table of the function folder's settings.toml (the one the permuter reads)."""
    return {} if type_passes else {name: 0 for name in TYPE_PASSES}


def write_weight_overrides(path, type_passes=False):
    """Set the overrides in import.py's settings.toml at `path` (keeps its other keys)."""
    path = Path(path)
    data = toml.loads(path.read_text())
    data["weight_overrides"] = {**data.get("weight_overrides", {}), **weight_overrides(type_passes)}
    path.write_text(toml.dumps(data))


def settings_toml(prelude, stages):
    return toml.dumps({
        "compiler_type": "gcc",
        "compiler_command": compiler_command(stages),
        "assembler_command": assembler_command(stages),
        "asm_prelude_file": str(prelude),
        "objdump_command": OBJDUMP,
    })


# --- target.o against the expected object ------------------------------------------------------------

# bits of the instruction word that are not filled in by the relocation (the rest is the REL addend, decoded by
# `addend` and compared through the relocation's target); a relocation type not listed here is an error
RELOC_KEEP = {
    "R_MIPS_HI16": 0xFFFF0000,
    "R_MIPS_LO16": 0xFFFF0000,
    "R_MIPS_GPREL16": 0xFFFF0000,
    "R_MIPS_26": 0xFC000000,
    "R_MIPS_PC16": 0xFFFF0000,
    "R_MIPS_32": 0x00000000,
}
RELOC_NAMES = {v: k for k, v in ENUM_RELOC_TYPE_MIPS.items()}


def signext16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def word_at(data, off):
    return int.from_bytes(data[off:off + 4], "little")


def branch_word(word, dest, pc, what):
    """`word` (a branch) with its 16-bit displacement filled in for a branch whose delay slot is at `pc` and whose
    destination is `dest` (both in the same address space). An unaligned or out-of-range (signed 16-bit words)
    displacement is an error, never wrapped into the immediate."""
    disp = dest - pc
    if disp % 4 or not -0x8000 <= disp // 4 < 0x8000:
        raise PermuteError(f"target.o disagrees with the expected object: the branch to {what} is unaligned or out of "
                           f"range (displacement {disp} bytes)")
    return ((word & 0xFFFF0000) | ((disp // 4) & 0xFFFF)).to_bytes(4, "little")


def addends(data, rels):
    """The addend of each relocation of `rels` ([(offset, kind, symbol index)], sorted by offset), decoded from the
    instruction bits (these are REL objects): `%lo` and GPREL16 the sign-extended immediate, a branch (PC16) that times 4, `j`/`jal` the
    26 bits times 4, a data word all 32 bits, and `%hi` (MIPS ABI) `(hi << 16) + the immediate of the next %lo` of the same
    symbol, the way the linker pairs them. A `%lo` after a `%hi` of its symbol has that `%hi`'s upper half, so
    `lui %hi(s+8); lw %lo(s+8); lw %lo(s+12)` reads +8 and +12. Returns a list in the same order."""
    out = []
    for i, (off, kind, sym) in enumerate(rels):
        w = word_at(data, off)
        if kind == "R_MIPS_HI16":
            lo = next((word_at(data, o) for o, k, s in rels[i + 1:] if k == "R_MIPS_LO16" and s == sym), None)
            if lo is None:
                raise PermuteError(f"relocation R_MIPS_HI16 at +0x{off:x} has no matching R_MIPS_LO16")
            out.append(((w & 0xFFFF) << 16) + signext16(lo))
        elif kind == "R_MIPS_LO16":
            hi = next((word_at(data, o) & 0xFFFF for o, k, s in reversed(rels[:i]) if k == "R_MIPS_HI16" and s == sym), 0)
            out.append((hi << 16) + signext16(w))
        elif kind == "R_MIPS_GPREL16":
            out.append(signext16(w))
        elif kind == "R_MIPS_26":
            out.append((w & 0x03FFFFFF) << 2)
        elif kind == "R_MIPS_PC16":                    # a branch to a symbol that is not resolved in the object
            out.append(signext16(w) << 2)
        elif kind == "R_MIPS_32":
            out.append(w - (1 << 32) if w & 0x80000000 else w)
        else:
            raise PermuteError(f"relocation {kind} at +0x{off:x}: not supported by permute.py")
    return out


def function_image(path, func):
    """(bytes of `func` in .text, relocations, `.rodata` symbols, `.text` symbols) of an object. A relocation is
    (offset in func, type, symbol name, section it is defined in or None, symbol value, is a section symbol, addend);
    the `.rodata` symbols are {name: value}: the labels of the function's own jump tables and strings; the `.text`
    symbols are {value: [names]} (the labels of other functions that a `j` or branch may name as `.text` + offset).

    A relocation to a place inside the function itself (a label the whole-file assembly kept as a symbol or as
    `.text` + file offset) is made relative to the function's start; a branch (PC16) to such a place is resolved into
    the instruction, as the assembler does when it sees the label in the same section (target.o has no relocation
    there), so both objects are then the same bytes with no relocation."""
    from elftools.elf.elffile import ELFFile
    start, size = diff.function_table(path)[func]
    with open(path, "rb") as f:
        elf = ELFFile(f)
        text = elf.get_section_by_name(".text")
        data = bytearray(text.data()[start:start + size])
        symtab = elf.get_section_by_name(".symtab")

        def home(sym):
            shndx = sym["st_shndx"]
            return elf.get_section(shndx).name if isinstance(shndx, int) else None

        rodata = {s.name: s["st_value"] for s in symtab.iter_symbols()
                  if s.name and (home(s) or "").startswith(".rodata") and s["st_info"]["type"] != "STT_SECTION"}
        text_syms = {}
        for s in symtab.iter_symbols():
            if s.name and home(s) == ".text" and s["st_info"]["type"] != "STT_SECTION":
                text_syms.setdefault(s["st_value"], []).append(s.name)
        rel = elf.get_section_by_name(".rel.text")
        found = []
        if rel is not None:
            for r in rel.iter_relocations():
                if start <= r["r_offset"] < start + size:
                    found.append((r["r_offset"] - start, RELOC_NAMES.get(r["r_info_type"], f"type {r['r_info_type']}"),
                                  r["r_info_sym"]))
        found.sort(key=lambda t: t[0])
        adds = addends(bytes(data), found)
        relocs = []
        for (off, kind, idx), add in zip(found, adds):
            sym = symtab.get_symbol(idx)
            is_sec = sym["st_info"]["type"] == "STT_SECTION"
            sec = home(sym)
            name, value = (sec if is_sec else sym.name), sym["st_value"]
            place = value + add + (4 if kind == "R_MIPS_PC16" else 0)       # PC16: the addend has the -4 of the pc
            if sec == ".text" and start <= place < start + size:
                if kind == "R_MIPS_PC16":
                    data[off:off + 4] = branch_word(word_at(data, off), place - start, off + 4, f"{name}+{add + 4}")
                    continue
                name, value, is_sec, add = ".text (this function)", 0, True, place - start
            relocs.append((off, kind, name, sec, value, is_sec, add))
    return bytes(data), relocs, rodata, text_syms


def identities(relocs, rodata, own, text_at=None):
    """[(offset, type, what it points at)] with an addend on every target, so that `sym + 8` differs from `sym`:
        ("sym", name, addend)       a symbol (external or not) by name, or ("sec", section, addend) for a section symbol
        ("data", offset)            a `.rodata` place the function owns, as an offset in target.o's `.rodata`
    A `.rodata` reference is named through the labels: by symbol, or (a section symbol) the object's label at or before
    the address. Any other label is a symbol like every external one (`Debug_exception_name_table` is defined in `.rodata` of the
    expected object of main, and undefined in target.o: the same symbol, by name). In target.o the function's own labels are local, so a reference is `.rodata + offset`; in the expected
    object it is the label's name (defined there in main, undefined in an overlay). Both become the offset of that
    label in target.o (`own`: name -> offset) plus the addend, which keeps distinct labels distinct.

    A `j` or branch to a label of another function is `.text` + offset in the expected object, and an undefined
    symbol in target.o: `text_at(place)` names the place (see `text_namer`); the addend is then the -4 of a branch
    or 0, since only a label exactly at the place is accepted."""
    out = []
    for off, kind, name, sec, value, is_sec, add in relocs:
        in_rodata = (sec or "").startswith(".rodata")
        if in_rodata and is_sec:
            addr = value + add
            below = [(v, n) for n, v in rodata.items() if v <= addr]
            if below:
                v, name = max(below)
                add, is_sec = addr - v, False
            else:
                name, add = ".rodata", addr
        at = value + add + (4 if kind == "R_MIPS_PC16" else 0)
        label = text_at(at) if is_sec and name == ".text" and text_at else None
        if label:
            what = ("sym", label, -4 if kind == "R_MIPS_PC16" else 0)
        elif name in own and (in_rodata or sec is None):
            what = ("data", own[name] + add)
        elif is_sec:
            what = ("sec", name, add)
        else:
            what = ("sym", name, add)
        out.append((off, kind, what))
    return sorted(out)


def text_base(func, start, syms=None):
    """The address the expected object's `.text` begins at, from the function's own address and its offset there: a
    `func_8010D984` name carries it, a named function (`Cd_set_mode`) has it in `syms`, {name: address} of the unit's
    symbol files (`symfile.functions`); None if neither knows it."""
    m = re.fullmatch(r"func_([0-9A-Fa-f]{8})", func)
    if m:
        return int(m.group(1), 16) - start
    return syms[func] - start if syms and func in syms else None


def named_address(name, syms=None):
    """The address a `.L8010DA20` or `func_8010D9F8` name carries, or that `syms` gives a named function; None if
    neither."""
    m = re.fullmatch(r"(?:\.L|func_)([0-9A-Fa-f]{8})", name)
    if m:
        return int(m.group(1), 16)
    return syms.get(name) if syms else None


def text_namer(func, start, text_syms, wanted, syms=None):
    """place in the expected object's `.text` -> the name target.o uses for it, or None: a symbol the expected
    object defines there (the one in `wanted`, the symbols target.o's relocations use, if several share the place), or,
    when the object keeps no symbol for a local label, a `wanted` name that carries its own address (`.L8010DA20`,
    `func_8010D9F8`, or a named function of `syms`) and lands exactly there: the function's own address (from its
    name, or `syms`) minus `start` is where the object's `.text` begins."""
    base = text_base(func, start, syms)

    def text_at(at):
        names = sorted(text_syms.get(at, ()))
        if names:
            return next((n for n in names if n in wanted), names[0])
        if base is not None:
            for n in sorted(wanted):
                if named_address(n, syms) is not None and named_address(n, syms) - base == at:
                    return n
        return None
    return text_at


def resolve_far_branches(data, relocs, expected_sites, base, start, syms=None):
    """The other way round of a branch to a label in a neighbouring function: the expected object resolved it (no
    relocation at that site: the whole file has the label), target.o names it as an undefined `.L8010D9FC`. With
    the label's own address plus the branch's addend (and `base`, `start`: where the expected object's `.text` and
    this function begin) the branch is resolved into the instruction, so the bytes are compared with the expected
    object's; an unaligned or out-of-range destination is an error (`branch_word`); `syms` names functions' addresses
    like `named_address`. Returns
    (data, relocations without those)."""
    if base is None:
        return data, relocs
    data, kept = bytearray(data), []
    for r in relocs:
        off, kind, name, sec, value, is_sec, add = r
        addr = named_address(name, syms)
        if kind == "R_MIPS_PC16" and sec is None and addr is not None and off not in expected_sites:
            dest = addr + add + 4                       # the addend has the -4 of the pc: the symbol plus add + 4
            data[off:off + 4] = branch_word(word_at(data, off), dest - base, start + off + 4, f"{name}{add + 4:+d}")
        else:
            kept.append(r)
    return bytes(data), kept


def check_target(target_o, expected_o, func, syms=None):
    """target.o must be the expected object's function: same size; same relocations (offset, type, the symbol and the
    addend it points at; the function's own `.rodata` labels compared by place: `identities`); same instruction bits
    everywhere, except the bits a relocation fills in (an addend that differs between a whole file and one function).
    `syms`: {name: address} of the unit's named functions (`symfile.functions`), for a function or a neighbour that
    has a real name instead of `func_<address>`."""
    try:
        diff.function_table(target_o)[func]
    except KeyError:
        raise PermuteError(f"{target_o} defines no function {func}") from None
    got, got_relocs, own, _ = function_image(target_o, func)
    want, want_relocs, want_rodata, want_text = function_image(expected_o, func)
    if len(got) != len(want):
        raise PermuteError(f"target.o disagrees with the expected object: {func} is {len(got)} bytes, expected "
                           f"{len(want)}")
    start = diff.function_table(expected_o)[func][0]
    text_at = text_namer(func, start, want_text, {r[2] for r in got_relocs}, syms)
    want_rel = identities(want_relocs, want_rodata, own, text_at)
    sites = {o for o, _, _ in want_rel}
    got, got_relocs = resolve_far_branches(got, got_relocs, sites, text_base(func, start, syms), start, syms)
    got_rel = identities(got_relocs, own, own)
    if got_rel != want_rel:
        diffs = sorted(set(got_rel) ^ set(want_rel), key=repr)
        raise PermuteError(f"target.o disagrees with the expected object: {func}'s relocations differ (offset, type, "
                           f"target and addend): {diffs[:4]}")
    keep = {}
    for off, kind, _ in want_rel:
        keep[off - off % 4] = RELOC_KEEP[kind]
    for off in range(0, len(want), 4):
        mask = keep.get(off, 0xFFFFFFFF)
        if word_at(got, off) & mask != word_at(want, off) & mask:
            raise PermuteError(f"target.o disagrees with the expected object: {func} differs at +0x{off:x}")


# --- building the directory --------------------------------------------------------------------------

def permute_root(root, func, version="us"):
    return Path(root) / "build" / version / "permute" / func


def build_jobs():
    """`-j` of the builds below: the MJS job's cpus (`MJS_CPUS`, set by MJS in a job) when given, else the cap
    (tools/pc/jobs.py); never above the cap."""
    value = os.environ.get("MJS_CPUS", "")
    n = int(value) if value.isdigit() and int(value) >= 1 else DEFAULT_JOBS
    return min(n, DEFAULT_JOBS)


def build_missing(root, func, unit_name=None, version="us", run=None):
    """Build the linked comparison when it is missing, as in a fresh checkout (an MJS job's clone has run only
    `make extract`): configure.py when build.ninja or objdiff.json is missing, `ninja expected` when there is no
    expected object at all and no `--unit` says which one is needed, then the unit's expected object and its linked
    ELF (build/us/main.elf, logo.elf, ovl/<id>.elf; linking builds the unit's own object too). Each build says so on
    a `permute: building ...` line and runs under this process's nice, `-j` from build_jobs(). When everything is
    there nothing runs (the local path); a file that is there but stale stays the error it was."""
    root = Path(root)
    run = run or subprocess.run

    def step(cmd, why):
        print(f"permute: building ({why}): {shlex.join(cmd)}", flush=True)
        if run(cmd, cwd=root).returncode:
            raise PermuteError(f"`{shlex.join(cmd)}` failed; the linked comparison needs it ({why})")

    ninja = ["ninja", f"-j{build_jobs()}"]
    if not (root / "build.ninja").is_file() or not (root / "objdiff.json").is_file():
        step([sys.executable, str(root / "configure.py"), "--version", version], "build.ninja or objdiff.json missing")
    units = diff.load_units(root)
    if unit_name is not None:
        # by name, not diff.resolve: that one refuses a unit whose expected object is not built yet
        chosen = [u for u in units if u["name"] == unit_name]
        if not chosen:
            return                                  # prepare()'s diff.resolve names the unknown unit
        unit = chosen[0]
    else:
        if not any((root / u["target"]).is_file() for u in units):
            step([*ninja, "expected"], "no expected object yet; pass --unit to build only one unit's")
        unit = diff.resolve(root, func)
    elf = diff.linked_elf_path(root, unit)
    wanted = [unit["target"]] + ([Path(elf).relative_to(root).as_posix()] if elf is not None else [])
    missing = [t for t in wanted if not (root / t).is_file()]
    if missing:
        step([*ninja, *missing], "linked comparison missing: " + ", ".join(missing))


def run_import(root, workdir, settings, c_file, target_src):
    """import.py on the C file and the target `.s`; returns the directory it made (absolute)."""
    cmd = [sys.executable, str(Path(root) / PERMUTER_DIR / "import.py"), "--settings", str(settings),
           str(c_file), str(target_src)]
    r = subprocess.run(cmd, cwd=workdir, capture_output=True, text=True)
    m = re.search(r"^Done\. Imported into (\S+)$", r.stdout, re.M)
    if r.returncode or not m:
        raise PermuteError("import.py failed:\n" + (r.stdout + r.stderr).strip())
    d = Path(workdir) / m.group(1)
    if not (d / "base.o").is_file():
        raise PermuteError("base.c does not compile with the unit's pipeline (import.py's message):\n"
                           + (r.stdout + r.stderr).strip())
    return d


def prepare(root, func, unit_name=None, version="us", workdir=None, type_passes=False):
    """Set up the permuter directory for `func` (under `workdir`, default build/us/permute/<func>); returns
    (unit, directory). The type-rewriting passes are off unless `type_passes` (weight_overrides)."""
    root = Path(root)
    unit = diff.resolve(root, func, unit_name)
    c_file = root / unit["source"]
    if not c_file.is_file():
        raise PermuteError(f"{unit['source']} not found")
    refuse_if_asm(c_file.read_text(), func, unit["source"])
    _, stages = unit_stages(unit["name"], unit["source"], version)
    asm = expected_asm(root, unit["name"], version)
    # absolute: import.py runs with this folder as its cwd, and the settings and target paths below are built from it (a relative folder
    # would resolve twice)
    workdir = Path(os.path.abspath(workdir if workdir else permute_root(root, func, version)))
    workdir.mkdir(parents=True, exist_ok=True)
    (workdir / "prelude.inc").write_text(PRELUDE)
    (workdir / "target-src.s").write_text(target_source(asm, expected_paths(root, unit["name"])[2], func))
    settings = workdir / "permuter_settings.toml"
    settings.write_text(settings_toml(workdir / "prelude.inc", stages))
    d = run_import(root, workdir, settings, c_file, workdir / "target-src.s")
    write_weight_overrides(d / "settings.toml", type_passes)
    syms = symfile.functions(symfile.for_unit(unit["name"].partition("/")[0], version))
    check_target(d / "target.o", root / unit["target"], func, syms)
    return unit, d


def single_function_source(source, func, asm_line):
    """Enable the target's own FUNCTIONAL block, leaving NON_MATCHING unset elsewhere."""
    code = decompile.scan_source(source)[1]
    lines = code.split("\n")
    stack = []
    opener = None
    for index, line in enumerate(lines):
        directive = decompile.DIRECTIVE.match(line)
        if directive:
            kind = directive[1]
            if kind in ("if", "ifdef", "ifndef"):
                stack.append(index)
            elif kind == "endif" and stack:
                if stack.pop() == opener:
                    if len(re.findall(r"\bINCLUDE_ASM\s*\(", "\n".join(lines[opener:index]))) == 1:
                        original = source.split("\n")
                        start, end = guard.span(1)
                        original[opener] = original[opener][:start] + "if 1" + original[opener][end:]
                        return "\n".join(original)
                    break
        if index == asm_line:
            guard = re.fullmatch(r"\s*#\s*(ifdef\s+NON_MATCHING)\s*", lines[stack[-1]]) if stack else None
            if not guard:
                break
            opener = stack[-1]
    raise PermuteError(f"{func}: cannot isolate its NON_MATCHING block for the normal-unit comparison")


def check_start(root, unit, func, directory, options=SCORE_OPTIONS):
    """Score the imported start and compare both unit builds using the current linked symbols."""
    root = Path(root)
    with tempfile.TemporaryDirectory(prefix="permute-start-") as tmp:
        command = [sys.executable, str(root / PERMUTER_DIR / "permuter.py"), str(directory), *options, "--debug"]
        result = subprocess.run(command, cwd=tmp, capture_output=True, text=True)
        scores = re.findall(r"^\[" + re.escape(func) + r"\] base score = (\d+)$", result.stdout, re.M)
        if result.returncode or len(scores) != 1:
            detail = result.stderr.strip() or "missing or ambiguous base score"
            raise PermuteError(f"{func}: could not score imported start: {detail}")
        imported_score = int(scores[0])

        source_path = root / unit["source"]
        encoding, errors = decompile.ENCODING
        source = source_path.read_text(encoding=encoding, errors=errors)
        asm_sites = decompile.find_include_asm(source, func)
        nonmatching = bool(asm_sites)
        base, target = diff.check_objects(root, unit, make=False, built=not nonmatching)
        elf, original, by_name = diff.diff_elf(root, unit, refuse_stale=True)
        if by_name:
            raise PermuteError(f"{func}: linked comparison unavailable: run `make` and `make expected`")
        if nonmatching:
            base = Path(tmp) / "full-unit.o"
            diff.compile_at_g(root, unit, None, base, nonmatching=True)
        def linked(obj):
            score, lines, _, size = diff.diff_function(root, func, obj, target, context=0, elf=elf, original=original)
            status, verdict = diff.verdict(func, unit, score, lines, size)
            return status, verdict.rsplit(": ", 1)[-1]

        single_status, full_verdict = linked(base)
        single_verdict = full_verdict
        if nonmatching:
            if len(asm_sites) != 1 or not asm_sites[0][2]:
                raise PermuteError(f"{func}: expected one guarded INCLUDE_ASM for the normal-unit comparison")
            scratch = Path(tmp) / source_path.name
            scratch.write_text(single_function_source(source, func, asm_sites[0][0]), encoding=encoding, errors=errors)
            single = Path(tmp) / "single-function.o"
            comp = m2ctx.unit_compiler(unit["name"], source=unit["source"])
            try:
                gprobe.compile_c(root, scratch, comp, comp["g"], single, ("-iquote", str(source_path.parent.resolve())))
            except gprobe.ProbeError as e:
                raise PermuteError(str(e)) from e
            single_status, single_verdict = linked(single)
    message = (f"{func}: imported start score {imported_score}; full-unit linked {full_verdict}; "
               f"single-function linked {single_verdict}")
    if imported_score == 0:
        if single_status == diff.MATCH:
            reason = "start already matches linked in the normal unit; search is pointless"
            if nonmatching:
                reason += ", the form is the problem"
            raise PermuteError(f"{message}; {reason}")
        raise PermuteError(message + "; refusing to search")
    return message


# --- running -----------------------------------------------------------------------------------------

TIME_DIGITS = 9                  # at most 9 digits (~31 years in seconds): the bound runs before int() (Python's 4300-digit limit)


def parse_time(text):
    """`--time` as seconds. Accepted (m7-parsercorpus1; corpus tests/data/foreign_syntax.yaml): 1 to TIME_DIGITS ASCII digits with
    an optional `s`, `m` or `h` (lower case), surrounding white space stripped. Every other form (a fraction, an exponent, a sign,
    `_`, non-ASCII digits, nan/inf, another unit, an over-long number) is a PermuteError naming `--time`, never an exception of
    another kind: `\\d` and int() took other scripts' digits, and a 5000-digit number raised ValueError."""
    m = re.fullmatch(r"([0-9]{1,%d})([smh]?)" % TIME_DIGITS, text.strip())
    if not m:
        raise PermuteError(f"--time {text!r}: expected a number of seconds, or 90s, 30m, 2h")
    return int(m.group(1)) * {"": 1, "s": 1, "m": 60, "h": 3600}[m.group(2)]


# run in a subprocess: the pinned permuter's own argparse parser (built by its main(), which we stop at parse_args)
# reading the user's options, so clusters (`-Jj3`), abbreviations (`--pah`) and every other rule are the permuter's
# own. `threads` and `network_priority` default to None here to tell "given" from "default".
PARSE_SNIPPET = """
import argparse, json, sys
sys.path.insert(0, sys.argv[1])
orig = argparse.ArgumentParser.parse_args
def capture(self, args=None, namespace=None):
    self.set_defaults(threads=None, network_priority=None)
    ns = orig(self, ["directory"] + json.loads(sys.argv[2]))
    print("PERMUTE_OPTIONS " + json.dumps({"network": ns.use_network or ns.network_debug
                                            or ns.network_priority is not None,
                                           "jobs": ns.threads is not None}))
    sys.exit(0)
argparse.ArgumentParser.parse_args = capture
from src.main import main
main()
"""


def parse_permuter_options(extra, root=ROOT):
    """{network: asked for, jobs: -j given} as the pinned permuter's parser reads `extra` (once per distinct call)."""
    return _parse_permuter_options(tuple(extra), str(root))


@functools.lru_cache(maxsize=None)
def _parse_permuter_options(extra, root):
    permuter = Path(root) / PERMUTER_DIR
    if not (permuter / "src" / "main.py").is_file():
        raise PermuteError(f"{PERMUTER_DIR} is missing: run `make setup` (git submodules)")
    r = subprocess.run([sys.executable, "-c", PARSE_SNIPPET, str(permuter), json.dumps(list(extra))], cwd=permuter,
                       capture_output=True, text=True)
    m = re.search(r"^PERMUTE_OPTIONS (\{.*\})$", r.stdout, re.M)
    if not m:
        raise PermuteError("the permuter does not accept these options:\n" + (r.stderr + r.stdout).strip())
    return json.loads(m.group(1))


def permuter_args(extra, root=ROOT):
    """The options handed to permuter.py: the user's, with `-j16` when none says how many. Network mode (-J,
    --pah-debug, --priority, however written) is refused."""
    opts = parse_permuter_options(extra, root)
    if opts["network"]:
        raise PermuteError(f"{shlex.join(extra)}: refused. -J, --pah-debug and --priority are permuter@home, which "
                           "would send the function's source (game code) to a third party (docs/legal.md)")
    jobs = [] if opts["jobs"] else ["-j", str(DEFAULT_JOBS)]
    return [*jobs, *extra, *SCORE_OPTIONS]


def best_output(directory):
    """(score, path) of the lowest-scoring `output-<score>-<n>` directory the permuter wrote, or None."""
    best = None
    for p in Path(directory).glob("output-*-*"):
        m = re.fullmatch(r"output-(\d+)-\d+", p.name)
        if m and (best is None or int(m.group(1)) < best[0]):
            best = (int(m.group(1)), p)
    return best


def _group_alive(pgid):
    try:
        os.killpg(pgid, 0)
    except ProcessLookupError:
        return False
    except PermissionError:
        return True
    return True


def _group_gone(pgid, timeout):
    end = time.monotonic() + timeout
    while _group_alive(pgid):
        if time.monotonic() >= end:
            return False
        time.sleep(0.05)
    return True


def _interrupt(signum, frame):
    raise KeyboardInterrupt


def run_permuter(root, directory, extra, seconds=None, grace=15):
    """Run permuter.py in its own process group and return 0, or 2 if the group had to be force-killed.

    permute_guard.py leads the group and runs the permuter in it. It is the one that SIGINTs the whole group (the
    permuter's workers expect the SIGINT to reach each of them) and, after `grace` seconds, SIGKILLs what is left;
    it does so on --time, on Ctrl-C / SIGTERM / SIGHUP to this wrapper, and, being a separate process, also when this
    wrapper is gone. Workers left over after the parent exited count as force-killed."""
    cmd = [sys.executable, str(Path(root) / PERMUTER_DIR / "permuter.py"), str(directory), *permuter_args(extra)]
    # backstop deadline a few seconds after our own --time (ours fires first); cwd is the function's build
    # directory: --debug drops debug_source.c and debug_compiled_object.o in the cwd
    guard = [sys.executable, str(Path(__file__).with_name("permute_guard.py")), str(os.getpid()),
             str(int(seconds) + 5 if seconds else 0), str(grace), "--", *cmd]
    # own session: the terminal's Ctrl-C then reaches only this wrapper, which stops the group through the guard
    proc = subprocess.Popen(guard, cwd=Path(directory).parent.parent, start_new_session=True)
    pgid = proc.pid
    old = {s: signal.signal(s, _interrupt) for s in (signal.SIGTERM, signal.SIGHUP)}
    try:
        try:
            proc.wait(timeout=seconds)
        except subprocess.TimeoutExpired:
            print("\npermute: --time reached, stopping the permuter", flush=True)
        except KeyboardInterrupt:
            pass
        if proc.poll() is None:
            try:
                proc.send_signal(signal.SIGINT)                     # the guard only: it sends the group's one SIGINT
            except ProcessLookupError:
                pass
            try:
                proc.wait(timeout=grace + 5)                        # the guard's own grace comes first
            except subprocess.TimeoutExpired:
                pass
    except KeyboardInterrupt:
        pass                                                        # a second Ctrl-C: stop waiting, kill the group
    finally:
        for s, h in old.items():
            signal.signal(s, h)
    rc = proc.poll()
    if rc is not None and rc != -signal.SIGKILL and _group_gone(pgid, 5):
        return rc
    # the group did not shut down by itself (or the guard had to SIGKILL it)
    try:
        os.killpg(pgid, signal.SIGKILL)
    except ProcessLookupError:
        pass
    proc.wait()
    _group_gone(pgid, 5)
    print("permute: error: the permuter (or a worker) did not stop on SIGINT and was killed; "
          "its own shutdown did not finish", file=sys.stderr)
    return 2


def main(argv=None, root=ROOT):
    argv = list(sys.argv[1:] if argv is None else argv)
    if not argv or argv[0] in ("-h", "--help"):
        print(__doc__)
        return 0 if argv else 2
    func, rest = argv[0], argv[1:]
    if func.startswith("-"):
        print("permute: error: the function name comes first: permute.sh func_X [options]", file=sys.stderr)
        return 2
    ap = argparse.ArgumentParser(add_help=False, allow_abbrev=False)
    ap.add_argument("--unit")
    ap.add_argument("--time")
    ap.add_argument("--prepare", action="store_true")
    ap.add_argument("--version", default="us")
    ap.add_argument("--type-passes", action="store_true")
    args, extra = ap.parse_known_args(rest)
    try:
        seconds = parse_time(args.time) if args.time else None
        options = permuter_args(extra)                              # refuse before doing any work
        os.nice(NICE)
        build_missing(root, func, args.unit, args.version)
        unit, d = prepare(root, func, args.unit, args.version, type_passes=args.type_passes)
        print(f"permute: {check_start(root, unit, func, d, options)}", flush=True)
        print(f"permute: {func} ({unit['name']}): permuter directory {d.relative_to(root)}", flush=True)
        if args.prepare:
            print(f"permute: run: {shlex.join(['nice', '-n', str(NICE), '.venv/bin/python', str(PERMUTER_DIR / 'permuter.py'), str(d.relative_to(root)), *permuter_args(extra)])}")
            return 0
        rc = run_permuter(root, d, extra, seconds)
    except (PermuteError, diff.DiffError, decompile.DecompError, m2ctx.CtxError) as e:
        print(f"permute: error: {e}", file=sys.stderr)
        return 2
    best = best_output(d)
    if best:
        print(f"permute: best result: {best[1].relative_to(root)}/source.c (permuter score {best[0]}); "
              f"then `ninja && tools/diff.py {func}`")
    else:
        print(f"permute: no output written: nothing scored better than the start. Results go to "
              f"{d.relative_to(root)}/output-<score>-<n>/")
    return 0 if rc in (0, -signal.SIGINT) else 2


if __name__ == "__main__":
    sys.exit(main())
