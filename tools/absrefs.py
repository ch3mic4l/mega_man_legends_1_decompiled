#!/usr/bin/env python3
"""The shift census and tripwire (docs/shift.md): every reference in the built objects that would NOT follow a move of main.

A shifted build links main (and the overlays) at other addresses. A reference follows when the object carries a
relocation against a symbol the linker places. These do not follow, and a fixup has to patch or rebase them:

  abs-sym     a relocation against a symbol with a fixed address: the names splat could not label
              (`D_8007C190 = 0x8007C190;` in `build/<version>/main.undefined_*_auto.txt`, and in each overlay's
              `<id>.undefined.ld`). Looks symbolic, pins the address. Fixed by rebasing the symbol lists, not by
              patching the site; the census counts the relocation sites (hi16 / lo16 / gprel16 / word32 ...)
  abs-sym-cross  an abs-sym relocation whose effective target (the symbol plus the implicit REL addend, pair-aware for
              hi16/lo16) falls in another class or main section than the symbol: rebasing the list cannot repair it.
              Classified by the effective target (`main` when either end is main); an addend that cannot be
              determined counts as crossing (class `unresolved`, main, no target)
  word        a 4-byte word in a data section whose value is an address and which carries no relocation
  lui         `lui` + partners (`addiu` / `ori` / load / store using the register as base) forming addresses. A partner
              may sit in a branch delay slot; found at any distance while the register is live (no cutoff; a section
              ending with it live counts as `unresolved`). `partners` lists every partner found, each with its own target, class and
              main flag; the group counts one reference per partner
  lui-only    an unrelocated `lui` of an address page with no partner found: the page alone is classified (inherently:
              there is nothing else to read; the one classification by page that is left)
  lui-mixed   unrelocated `lui` where some partner IS relocated (a half-symbolic group; broken by any shift): a
              relocated partner forms the `lui`'s literal high half plus the low half it has in the LINK (so its
              symbol, addend and sign extension count), `unresolved` (counted as main) when the link does not say
  lui-conflict  an unrelocated `lui` whose partners fall in DIFFERENT classes (main bss and a window, or two main
              sections): one patch of the `lui` cannot repair them all; class = the classes joined with `+`
  lo-literal  a RELOCATED `lui` (hi16) with an unrelocated low-half partner: the high half follows the symbol, the
              literal low half never does. One site per such partner (at the partner, `hi_offset` the `lui`); the
              target is the linked `lui`'s high half (main.elf / <id>.elf, through the link map) plus the literal low
              half, `unresolved` (counted as main) when the link is not available
  jump        an unrelocated `j` / `jal` into an address of interest (the one in `psyq_crt0`)
  gp-literal  a load/store off `$gp` with no relocation (a number where a %gp_rel belongs)

Each site is classified by its target: main (`rodata`, `text`, `data`, `sdata`, `bss`: the ranges are main.elf's own
`main_*_START/END` symbols, so `bss` runs to `main_BSS_END`, the padded end of the image), or, NOT a fixup site for a
shift of main and kept out of the main totals, the window of an overlay kind (`own-window` = the same kind as the
unit being scanned, else `stage-window`, `shl-window`, `support-window`; windows come from `config/overlays.<v>.yaml`),
`hardware` (scratchpad / I/O, KSEG0 and KSEG1 aliases) and `ram-other`. A word or pair is an address of interest
when it lies in [main start, 0x80200000) or is hardware. NOT covered: a pointer stored unaligned or split across
fields, a pointer inside a `.byte`/`.short`-typed blob, an address built by arithmetic. LOGO (its own EXE) is
not scanned.

The committed list `config/shift_acknowledged.<version>.yaml` holds, per unit and object, the COUNT of sites per
category (`<kind>.<main section>`) that target main: addresses and counts only, never the values stored (those are
game data). `--check` is the tripwire: it fails when a count is higher than listed or an unlisted object/category
appears (a new `*(int *)0x800B51B0` or `.word 0x80...` in an object), and notes a count that went down so the list
can ratchet. A lui group counts ONE per partner reference that needs repair (`refs`; the `lui` is patched once). A
`lui-conflict` is not special to the check: it is a category like any other, so an unlisted one fails. Non-main
targets are reported and in `--json` but are not part of the list. Why no symbol names in
the list: they live in the generated `*.undefined*` files, where a rename (`[sym]` commit) moves them, so listing
them would put every rename into this file.

A `not_address` entry in the list (a number that merely looks like an address) excludes a site only while the
entry's kind, instruction names, partner offsets and every partner's target all match the site at its coordinate; a different site
there is counted normally and fails the check ("no longer matches"). Only a site whose partners are all literal
numbers can be listed: a relocated or unresolved partner is never excluded. The list is validated whole before use.
The linked ELFs must be ELF32 little-endian MIPS executables; anything else resolves nothing (one stderr warning).

A second tree (`--build-dir DIR`, e.g. a shifted one built by `configure.py --build-dir DIR --shift-pads ...`; M5) is scanned
the same way: its objects (`DIR/main`, `DIR/ovl/<id>`), its maps (the `vaddr` of a site is its address in THAT link) and,
for the overlays, `DIR/ovl/<id>.undefined.ld`; main's lists are splat's own (`build/<version>/main.undefined_*`). What
the addresses in the objects mean is the ORIGINAL layout, so a tree that shifts main (`--shift-manifest DIR/main.shift.json`)
takes its ranges from the splat yaml and the manifest (`tools/shift.py`: no ELF, no default build; `--splat`), never from its
own link, and `gp` is the original `.sdata` start; the linked words that `lo-literal` and `lui-mixed` read are the shifted
link's, not the original's, so there such a relocated partner is `unresolved` (counted as main, and refused by the fixup).
`--unit ID` (repeatable) scans only those units. The default tree is exactly what it was.

Usage: absrefs.py [--version us]               table: counts per category and segment
       absrefs.py --json [-o FILE]             every site (stdout, or FILE; never written into build/ unasked)
       absrefs.py --check [--summary]          the tripwire; --summary adds one line when it passes
       absrefs.py --update                     rewrite the list from the current build
       --extra-object FILE ...                 also scan FILE as unit `extra` (ad hoc, e.g. a scratch object)
       --build-dir DIR [--shift-manifest FILE [--splat YAML]] [--unit ID ...]   another tree (above; table, --json and --check)
Exit status: 0 ok, 1 tripwire failure, 2 error (no build, missing or malformed list).
"""
import argparse
import collections
import json
import os
import re
import struct
import sys
from pathlib import Path

import yaml
from elftools.common.exceptions import ELFError
from elftools.elf.elffile import ELFFile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
import ovl_symbols  # noqa: E402

DOC = "docs/shift.md"
OK, FAILED, ERROR = 0, 1, 2
RAM_END = 0x80200000          # KSEG0 view of the PS1's 2 MiB
HW_LO, HW_HI = 0x1F800000, 0x1F810000   # scratchpad + I/O ports (physical)
OP_J, OP_JAL, OP_ADDIU, OP_ORI, OP_LUI = 2, 3, 0x09, 0x0D, 0x0F
R_32, R_26, R_HI16, R_LO16, R_GPREL16 = 2, 4, 5, 6, 7
MAIN_SECTIONS = ("rodata", "text", "data", "sdata", "bss")
KINDS = ("abs-sym", "abs-sym-cross", "word", "lui", "lui-only", "lui-mixed", "lui-conflict", "lo-literal", "jump", "gp-literal")
SEGMENTS = ("main", "stage", "shl", "support")
RELOC_NAMES = {0: "R_MIPS_NONE", 2: "R_MIPS_32", 4: "R_MIPS_26", 5: "R_MIPS_HI16", 6: "R_MIPS_LO16",
               7: "R_MIPS_GPREL16"}

LOADS = {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26}          # lb lh lwl lw lbu lhu lwr
STORES = {0x28, 0x29, 0x2A, 0x2B, 0x2E}                     # sb sh swl sw swr
COP2_MEM = {0x32, 0x3A}                                     # lwc2 swc2: base is a GPR, the data register is not
MEM_OPS = LOADS | STORES | COP2_MEM
IMM_WRITERS = {0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F}   # addi addiu slti sltiu andi ori xori lui
BRANCH_OPS = {1, 2, 3, 4, 5, 6, 7}
MNEMONICS = {OP_ORI: "ori", OP_ADDIU: "addiu", 0x20: "lb", 0x21: "lh", 0x22: "lwl", 0x23: "lw", 0x24: "lbu",
             0x25: "lhu", 0x26: "lwr", 0x28: "sb", 0x29: "sh", 0x2A: "swl", 0x2B: "sw", 0x2E: "swr", 0x32: "lwc2",
             0x3A: "swc2"}
NO_RD_FUNCTS = {0x08, 0x0C, 0x0D, 0x11, 0x13, 0x18, 0x19, 0x1A, 0x1B}   # jr syscall break mthi mtlo mult/div


class AbsrefsError(Exception):
    pass


# --- address classification ----------------------------------------------------------------------

def is_hardware(v):
    return (v >> 29) in (0, 4, 5) and HW_LO <= (v & 0x1FFFFFFF) < HW_HI


class Layout:
    """Where addresses fall. `main_ranges`: [(section, lo, hi)] of the resident image; `windows`: [(kind, lo, hi)]
    of the overlay kinds; `gp` the small-data base (None: gp-literal sites are classified by offset alone)."""

    def __init__(self, main_ranges, windows, gp=None, ram_end=RAM_END):
        self.main_ranges = sorted(main_ranges, key=lambda r: r[1])
        self.windows = sorted(windows, key=lambda w: w[1])
        self.main_lo = self.main_ranges[0][1]
        self.main_hi = max(r[2] for r in self.main_ranges)
        self.ram_end = ram_end
        self.gp = gp
        self.pages = {hi for hi in range(self.main_lo >> 16, (ram_end - 1 >> 16) + 1)}
        self.pages |= {p for p in (0x1F80, 0x9F80, 0xBF80)}

    def classify(self, addr, segment):
        """(is_main, class) of an address of interest, None otherwise. `segment` is the kind of the unit the
        reference comes from (main, stage, shl, support)."""
        if self.main_lo <= addr < self.ram_end:
            for sec, lo, hi in self.main_ranges:
                if lo <= addr < hi:
                    return True, sec
            for kind, lo, hi in self.windows:
                if lo <= addr < hi:
                    return False, "own-window" if kind == segment else f"{kind}-window"
            return False, "ram-other"
        if is_hardware(addr):
            return False, "hardware"
        return None


def read_symbols(elf_path):
    """{name: value} of the symbol table of the linked image `elf_path`."""
    try:
        with open(elf_path, "rb") as f:
            elf = ELFFile(f)
            symtab = elf.get_section_by_name(".symtab")
            return {s.name: s["st_value"] for s in symtab.iter_symbols()} if symtab else {}
    except ELFError as e:
        raise AbsrefsError(f"{Path(elf_path).name}: not a usable ELF ({e})") from None


def overlay_windows(cfg):
    """({kind: lowest vram}-ordered windows [(kind, lo, hi)], units) of the overlay inventory `cfg`."""
    units = cfg["units"]
    firsts = {}
    for u in units:
        v = int(u["vram"], 16)
        firsts[u["kind"]] = min(firsts.get(u["kind"], v), v)
    order = sorted(firsts.items(), key=lambda kv: kv[1])
    return [(kind, lo, order[i + 1][1] if i + 1 < len(order) else RAM_END) for i, (kind, lo) in enumerate(order)], units


def load_layout(root, version, build_dir=None, shift=None):
    """Layout of the build in `build_dir` (default `build/<version>`): main's ranges from its main.elf's own `main_*`
    symbols, the overlay windows from config/overlays.<version>.yaml. Also returns the overlay units [{id, kind, ...}].
    `shift` (a tree that shifts main: (manifest path, splat yaml path)) takes the ranges and `gp` from the ORIGINAL layout
    instead (tools/shift.py `original_layout`: the yaml and the manifest, no ELF), because the addresses in the objects are
    the original's, not those of the shifted link."""
    cfg = yaml.safe_load((Path(root) / f"config/overlays.{version}.yaml").read_text())
    windows, units = overlay_windows(cfg)
    if shift:
        import shift as shift_tool
        try:
            original, _ = shift_tool.original_layout(*shift)
        except (shift_tool.ShiftError, OSError) as e:
            raise AbsrefsError(f"--shift-manifest {shift[0]}: {e}") from None
        ranges = list(original.sections)
        return Layout(ranges, windows, ranges[3][1]), units    # gp is the start of `.sdata`
    elf_path = Path(root) / (build_dir or f"build/{version}") / "main.elf"
    if not elf_path.is_file():
        raise AbsrefsError(f"{elf_path.relative_to(root)} is missing: run `make`")
    syms = read_symbols(elf_path)
    need = ("RODATA_START", "TEXT_START", "DATA_START", "SDATA_START", "BSS_START", "BSS_END")
    missing = [f"main_{n}" for n in need if f"main_{n}" not in syms]
    if missing:
        raise AbsrefsError(f"{elf_path.name} has no symbol {', '.join(missing)}")
    rodata, text, data, sdata, bss, end = (syms[f"main_{n}"] for n in need)
    ranges = [("rodata", rodata, text), ("text", text, data), ("data", data, sdata), ("sdata", sdata, bss),
              ("bss", bss, end)]
    return Layout(ranges, windows, syms.get("_gp")), units


# --- instruction helpers -------------------------------------------------------------------------

def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def writes_gpr(w, reg):
    """Does instruction word `w` write general register `reg`?"""
    op = w >> 26
    if op == 0:
        funct = w & 0x3F
        if funct in NO_RD_FUNCTS:
            return False
        return ((w >> 11) & 31) == reg
    if op in IMM_WRITERS or op in LOADS:
        return ((w >> 16) & 31) == reg
    if op in (0x10, 0x12):                       # mfc0 / mfc2 / cfc2 write rt
        return ((w >> 21) & 31) in (0, 2) and ((w >> 16) & 31) == reg
    if op == OP_JAL:
        return reg == 31
    return False


def is_control(w):
    op = w >> 26
    return op in BRANCH_OPS or (op == 0 and (w & 0x3F) in (8, 9))


def find_partners(words, i):
    """(partners, open_end) for the `lui` at word `i`: the indexes of the instructions after it that use its register as an
    immediate/base partner, followed through the register's whole straight-line lifetime (no distance cutoff): until the
    register is overwritten or control leaves (the delay slot of a branch/jump is still examined). `open_end` is True
    when the section ends with the register still live and no control transfer seen: a partner could be beyond what is
    visible here, so callers count the group as `unresolved` (strict, never silent)."""
    rt = (words[i] >> 16) & 31
    out = []
    after_branch = False
    for j in range(i + 1, len(words)):
        w = words[j]
        op = w >> 26
        if (op in (OP_ADDIU, OP_ORI) or op in MEM_OPS) and ((w >> 21) & 31) == rt:
            out.append(j)
        if writes_gpr(w, rt) or after_branch:
            return out, False
        if is_control(w):
            after_branch = True
    return out, not after_branch


def partner_target(imm, w):
    """The address a `lui` of `imm` forms with the partner instruction word `w` (ori: or, else sign-extended add)."""
    lo = w & 0xFFFF
    return ((imm << 16) | lo if w >> 26 == OP_ORI else (imm << 16) + s16(lo)) & 0xFFFFFFFF


# --- scanning an object --------------------------------------------------------------------------

def read_object(path):
    """(sections, relocs, symbols): allocated PROGBITS sections [(idx, name, executable, data)]; relocations
    {section idx: {offset: (type, symbol idx)}}; `symbols(idx)` -> (name, undefined?, value, section index). The ELF32 little-endian
    REL/symbol records are unpacked directly: pyelftools' per-record parsing is ~10x slower on the big symbol tables."""
    with open(path, "rb") as f:
        try:
            elf = ELFFile(f)
            if elf.elfclass != 32 or not elf.little_endian:
                raise AbsrefsError(f"{path}: not an ELF32 little-endian object")
            secs = list(elf.iter_sections())
        except ELFError as e:
            raise AbsrefsError(f"{path}: not a usable ELF object ({e})") from None
        symtab = elf.get_section_by_name(".symtab")
        if symtab:
            if symtab["sh_entsize"] != 16:
                raise AbsrefsError(f"{path}: invalid .symtab entsize {symtab['sh_entsize']} (expected 16)")
            sym_data = symtab.data()
            if len(sym_data) != symtab["sh_size"]:
                raise AbsrefsError(f"{path}: truncated .symtab")
            if len(sym_data) % 16 != 0:
                raise AbsrefsError(f"{path}: partial .symtab record (size {len(sym_data)} is not a multiple of 16)")
            str_data = secs[symtab["sh_link"]].data()
        else:
            sym_data = b""
            str_data = b""
        relocs = collections.defaultdict(dict)
        for s in secs:
            if s["sh_type"] == "SHT_REL":
                data = s.data()
                for off, info in struct.iter_unpack("<II", data[:len(data) // 8 * 8]):
                    relocs[s["sh_info"]][off] = (info & 0xFF, info >> 8)
            elif s["sh_type"] == "SHT_RELA":
                raise AbsrefsError(f"{path}: RELA relocations are not expected for MIPS objects here")
        sections = [(idx, s.name, bool(s["sh_flags"] & 4), s.data()) for idx, s in enumerate(secs)
                    if s["sh_type"] == "SHT_PROGBITS" and s["sh_flags"] & 2 and s["sh_size"]]

    def symbols(idx):
        name_off, value, _size, _info, _other, shndx = struct.unpack_from("<IIIBBH", sym_data, idx * 16)
        end = str_data.index(b"\0", name_off)
        return str_data[name_off:end].decode("ascii", "replace"), shndx == 0, value, shndx
    return sections, relocs, symbols


def linked_lui_hi(word_at, section, offset):
    """The high half of the linked `lui` at (section, offset), or None when the link does not say (no resolver, no
    entry, not a `lui` there)."""
    w = word_at(section, offset) if word_at else None
    return w & 0xFFFF if w is not None and w >> 26 == OP_LUI else None


def literal_hi(add, section, off, imm, words, rel, partners, layout, segment, word_at=None, open_end=False):
    """The group of an UNRELOCATED `lui` (high half `imm`) and its partner instructions. Every partner gets its own
    target, class and main flag. An unrelocated partner forms `imm`:lo from its literal low half. A RELOCATED partner
    forms `imm` plus the low half it has IN THE LINK (`word_at(section, offset)`: the linked instruction at the
    partner's address; symbol, addend and the carry that comes with them included), under the partner's own semantics
    (`partner_target`: sign-extended for `addiu` and loads/stores, zero-extended for `ori`): that low half can move the
    formed address across a main/window boundary, so the page alone says nothing. When the link does not say (no
    resolver, the object or section not in the map, a different instruction there) the partner is `unresolved`: no
    target, class `unresolved`, `main` set (counted, as for `lo-literal`). One site per group, at the `lui`, whose
    `refs` is the number of partner references (a `lui` shared by three loads is three references, patched together
    with the one `lui`). `open_end`: the section ended with the register still live (`find_partners`): one more partner
    is added at the section end (op `end`, no target, class `unresolved`, `main`), so the group can only over-count.
      lui           all partners form targets of one class
      lui-mixed     same, and some partner IS relocated
      lui-conflict  the partners' targets fall in different classes (e.g. main bss and the shl window, two main
                    sections, a main section and `unresolved`): ONE patch of the `lui` cannot repair every partner,
                    `main` is set when any partner targets main, `class` is the classes joined with `+`"""
    infos = []
    for j in partners:
        w = words[j]
        p = {"offset": j * 4, "op": MNEMONICS[w >> 26], "reloc": j * 4 in rel, "target": None, "class": None,
             "main": None}
        if p["reloc"]:
            lw = word_at(section, j * 4) if word_at else None
            if lw is not None and lw >> 16 == w >> 16:       # the same instruction, linked: its low half is final
                p["target"] = partner_target(imm, lw)
        else:
            p["target"] = partner_target(imm, w)
        if p["target"] is None:
            p["main"], p["class"] = True, "unresolved"
        else:
            cls = layout.classify(p["target"], segment)
            p["main"], p["class"] = cls if cls else (False, "other")
        infos.append(p)
    if open_end:
        infos.append({"offset": len(words) * 4, "op": "end", "reloc": False, "target": None, "class": "unresolved",
                      "main": True})
    mixed = any(p["reloc"] for p in infos)
    classes = sorted({p["class"] for p in infos})
    target = next((p["target"] for p in infos if p["target"] is not None), None)
    if len(classes) > 1:
        main = [p for p in infos if p["main"]]
        add(section, off, "lui-conflict", target, cls=(bool(main), "+".join(classes)), partners=infos,
            refs=len(main) if main else len(infos))
    elif classes[0] != "other":                      # a formed value outside main/windows/hardware is not of interest
        add(section, off, "lui-mixed" if mixed else "lui", target, cls=(infos[0]["main"], classes[0]), partners=infos,
            refs=len(infos))


def relocated_hi(add, section, words, rel, i, symbol, word_at):
    """A `lui` WITH a hi16 relocation whose partners include an UNRELOCATED low half (`lo-literal`: the symbolic high
    half moves with the symbol, the literal low half never does). One site per such partner, at the partner, `hi_offset`
    the `lui`. Fully relocated pairs are not sites. The formed address is taken from the LINK, never rebuilt from the
    symbol: `word_at(section, offset)` gives the instruction the `lui` is in the linked image (symbol, addend and carry
    all included, whatever kind of symbol: absolute, defined here, placed by the link), and the partner's literal low
    half is combined with it under its real semantics (`partner_target`: sign-extended for `addiu` and loads/stores,
    zero-extended for `ori`). The target is classified like any address. When the link is not available for the site
    (`word_at` gives None: no linked image, no map entry, not a `lui` there) nothing is asserted: the site counts as main
    with class `unresolved` and no target, so the tripwire sees it."""
    found, open_end = find_partners(words, i)
    if open_end:        # the register is still live at the section end: a literal partner may follow, count it (strict)
        add(section, i * 4, "lo-literal", None, cls=(True, "unresolved"), hi_offset=i * 4, symbol=symbol, op="end",
            refs=1)
    for j in found:
        if j * 4 in rel:
            continue
        w = words[j]
        extra = dict(hi_offset=i * 4, symbol=symbol, op=MNEMONICS[w >> 26], refs=1)
        hi = linked_lui_hi(word_at, section, i * 4)
        if hi is None:
            add(section, j * 4, "lo-literal", None, cls=(True, "unresolved"), **extra)
        else:
            add(section, j * 4, "lo-literal", partner_target(hi, w), **extra)


def effective_addends(sections, relocs):
    """{(section idx, offset): addend or None} of every relocation, the implicit REL addend as the linker uses it:
    word32 the word; `j`/`jal` its target field (<< 2); gprel16 the sign-extended immediate; hi16 the high half
    of the pair (its own immediate << 16 plus the immediate of the LO16 that follows it against the same symbol); lo16
    the sign-extended immediate plus the high half of the HI16 that precedes it against the same symbol. None when it
    cannot be determined (no partner of the pair, a relocation type not known here, the place outside the section)."""
    data = {idx: d for idx, _, _, d in sections}
    out = {}
    for idx, secrels in relocs.items():
        d = data.get(idx)
        by_sym = collections.defaultdict(lambda: ([], []))        # symbol -> (hi offsets, lo offsets), both sorted
        for off, (rtype, symidx) in sorted(secrels.items()):
            if rtype in (R_HI16, R_LO16):
                by_sym[symidx][rtype == R_LO16].append(off)
        for off, (rtype, symidx) in secrels.items():
            if d is None or off + 4 > len(d):
                out[idx, off] = None
                continue
            imm = struct.unpack_from("<I", d, off)[0]
            addend = None
            if rtype == R_32:
                addend = imm
            elif rtype == R_26:
                addend = (imm & 0x3FFFFFF) << 2
            elif rtype == R_GPREL16:
                addend = s16(imm & 0xFFFF)
            elif rtype == R_HI16:
                lo = next((o for o in by_sym[symidx][1] if o > off), None)
                if lo is not None and lo + 4 <= len(d):
                    addend = ((imm & 0xFFFF) << 16) + s16(struct.unpack_from("<I", d, lo)[0] & 0xFFFF)
            elif rtype == R_LO16:
                hi = next((o for o in reversed(by_sym[symidx][0]) if o < off), None)
                if hi is not None and hi + 4 <= len(d):
                    addend = ((struct.unpack_from("<I", d, hi)[0] & 0xFFFF) << 16) + s16(imm & 0xFFFF)
            out[idx, off] = addend
    return out


def scan_object(path, layout, segment, abs_syms=None, word_at=None):
    """Sites in one object. Each: {section, offset, kind, target, main, class, + kind details}.
    `abs_syms` is {name: address} of the unit's absolute symbols (the splat `undefined` lists); `word_at(section, offset)`
    the linked instruction word at that place of this object, or None (see `Linked`, `relocated_hi`, `literal_hi`)."""
    abs_syms = abs_syms or {}
    sections, relocs, symbols = read_object(path)
    sites = []

    def add(section, offset, kind, target, cls=False, **extra):
        cls = layout.classify(target, segment) if cls is False else cls
        if cls is None:
            return None
        site = {"section": section, "offset": offset, "kind": kind, "target": target,
                "main": cls[0], "class": cls[1]}
        site.update(extra)
        sites.append(site)
        return site

    # relocations against absolute symbols. The site is classified by the SYMBOL (rebasing the symbol lists is what
    # moves it); when the effective target (symbol + the implicit addend) is in another class or main section, the
    # symbol list cannot repair it: `abs-sym-cross`, classified by the effective target (`main` when either end is main),
    # and an addend that cannot be determined counts as crossing
    addends = None
    for idx, secrels in relocs.items():
        name_of = next((n for i, n, _, _ in sections if i == idx), None)
        if name_of is None:
            continue
        for off, (rtype, symidx) in sorted(secrels.items()):
            sym, undefined, _value, _shndx = symbols(symidx)
            if not (undefined and sym in abs_syms):
                continue
            reloc = RELOC_NAMES.get(rtype, f"R_MIPS_{rtype}")
            if addends is None:
                addends = effective_addends(sections, relocs)
            addend = addends[idx, off]
            at_sym = layout.classify(abs_syms[sym], segment)
            if addend is None:
                add(name_of, off, "abs-sym-cross", None, cls=(True, "unresolved"), symbol=sym, reloc=reloc,
                    symbol_target=abs_syms[sym])
                continue
            eff = (abs_syms[sym] + addend) & 0xFFFFFFFF
            at_eff = layout.classify(eff, segment)
            if at_eff == at_sym:
                add(name_of, off, "abs-sym", abs_syms[sym], symbol=sym, reloc=reloc, addend=addend)
            else:
                add(name_of, off, "abs-sym-cross", eff,
                    cls=(bool(at_sym and at_sym[0] or at_eff and at_eff[0]), at_eff[1] if at_eff else "other"),
                    symbol=sym, reloc=reloc, symbol_target=abs_syms[sym], addend=addend)

    for idx, name, executable, data in sections:
        rel = relocs.get(idx, {})
        n = len(data) // 4
        words = struct.unpack(f"<{n}I", data[:n * 4])
        if not executable:
            for i, v in enumerate(words):
                if v >= 0x1F800000 and i * 4 not in rel:
                    add(name, i * 4, "word", v)
            continue
        for i, w in enumerate(words):
            op = w >> 26
            off = i * 4
            if op == OP_LUI and off in rel:
                if rel[off][0] == R_HI16:
                    relocated_hi(add, name, words, rel, i, symbols(rel[off][1])[0], word_at)
            elif op == OP_LUI:
                imm = w & 0xFFFF
                if imm not in layout.pages:
                    continue
                partners, open_end = find_partners(words, i)
                if not partners:
                    if open_end:        # register live at the section end: strict, counted as main, `unresolved`
                        add(name, off, "lui-only", None, cls=(True, "unresolved"))
                    else:
                        add(name, off, "lui-only", imm << 16)
                    continue
                literal_hi(add, name, off, imm, words, rel, partners, layout, segment, word_at, open_end)
            elif op in (OP_J, OP_JAL):
                if off not in rel:
                    add(name, off, "jump", 0x80000000 | ((w & 0x3FFFFFF) << 2))   # KSEG0 assumed
            elif op in MEM_OPS and ((w >> 21) & 31) == 28 and layout.gp is not None and off not in rel:
                add(name, off, "gp-literal", (layout.gp + s16(w & 0xFFFF)) & 0xFFFFFFFF)
    return sites


# --- the build ---------------------------------------------------------------------------------

def parse_map(path):
    """{(object path, input section): address} of the allocated input sections in a GNU ld map."""
    return {key: addr for key, (addr, size) in parse_map_entries(path).items() if size}


def parse_map_entries(path):
    """{(object path, input section): (address, size)} of the input sections a GNU ld map places at a RAM address
    (0x80000000 and up), the empty ones too (`parse_map` keeps only the non-empty)."""
    placed = {}
    pending = None
    one = re.compile(r"^ (\S+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (\S.*)$")
    wrapped = re.compile(r"^ (\S+)$")
    cont = re.compile(r"^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+) (\S.*)$")
    for line in Path(path).read_text(errors="replace").splitlines():
        m = one.match(line)
        if m:
            sec, addr, size, obj = m.groups()
        else:
            m = cont.match(line) if pending else None
            if m:
                addr, size, obj = m.groups()
                sec = pending
            else:
                w = wrapped.match(line)
                pending = w.group(1) if w and w.group(1).startswith(".") else None
                continue
        pending = None
        addr = int(addr, 16)
        key, size = (obj.strip(), sec), int(size, 16)
        if addr >= 0x80000000 and (size or not placed.get(key, (0, 0))[1]):   # an empty one never hides a non-empty
            placed[key] = (addr, size)
    return placed


class Linked:
    """The linked image of a unit (main.elf, an overlay's <id>.elf) with its map: what an instruction of an object ended
    up as. The ELF is read on first use and must be an ELF32 little-endian MIPS executable (the words are decoded as
    such); a missing one, a section the map does not place, or one that is malformed or of another format (one stderr
    warning naming the file) simply resolves nothing: callers then classify conservatively (`unresolved`, counted)."""

    def __init__(self, elf_path, placed):
        self.elf_path, self.placed, self._secs = Path(elf_path), placed, None

    def _sections(self):
        if self._secs is None:
            self._secs = []
            try:
                with open(self.elf_path, "rb") as f:
                    elf = ELFFile(f)
                    if elf.elfclass != 32 or not elf.little_endian or elf["e_machine"] != "EM_MIPS" \
                            or elf["e_type"] != "ET_EXEC":
                        raise AbsrefsError("not an ELF32 little-endian MIPS executable")
                    self._secs = [(s["sh_addr"], s.data()) for s in elf.iter_sections()
                                  if s["sh_type"] == "SHT_PROGBITS" and s["sh_flags"] & 2 and s["sh_size"]]
            except FileNotFoundError:
                pass
            except Exception as e:      # pyelftools raises ELFError, construct errors, struct.error, ... on bad input
                print(f"absrefs: warning: {self.elf_path}: unusable linked image ({' '.join(str(e).split()) or type(e).__name__}): "
                      f"its references count as unresolved", file=sys.stderr)
                self._secs = []
        return self._secs

    def word(self, vaddr):
        for addr, data in self._sections():
            if addr <= vaddr and vaddr + 4 <= addr + len(data):
                return struct.unpack_from("<I", data, vaddr - addr)[0]
        return None

    def word_resolver(self, obj_key):
        """`word_at(section, offset)` for the object whose map name is `obj_key`: the linked word at that place."""
        def word_at(section, offset):
            base = self.placed.get((obj_key, section))
            return None if base is None else self.word(base + offset)
        return word_at


def read_abs_syms(paths):
    out = {}
    for p in paths:
        if Path(p).is_file():
            out.update(ovl_symbols.parse_assignments(Path(p).read_text().splitlines()))
        else:
            raise AbsrefsError(f"{p} is missing: run `make`")
    return out


def objects_of(root, directory):
    return sorted(p for p in (Path(root) / directory).rglob("*.o") if p.is_file())


def literal_value(p):
    """One partner's formed value for an entry, or None when it is not a literal number: a relocated partner (its low
    half is the link's, it moves with the symbol) or one the link could not resolve."""
    if p.get("reloc") is True or p["target"] is None:      # an abs-sym site's `reloc` is the relocation's name, not True
        return None
    return p["target"]


def identity(site):
    """What a `not_address` entry binds to, besides the coordinate: (kind, instruction names, partner offsets,
    targets), `targets` ordered, one per partner for a `lui` group, else the one formed value. The reviewed content
    stated in the open, never the bytes: a constant of this kind is no more than C would hold. None when ANY partner
    is not a literal number (relocated or unresolved): such a site cannot be reviewed as a number, no entry ever
    matches it."""
    parts = site.get("partners") or [site]
    targets = [literal_value(p) for p in parts]
    if None in targets:
        return None
    if "partners" in site:
        return (site["kind"], ["lui"] + [p["op"] for p in parts], [p["offset"] for p in parts], targets)
    return (site["kind"], [site["op"]] if "op" in site else [], [], targets)


def entry_identity(entry):
    return entry["kind"], entry["insns"], entry["partner_offsets"], entry["targets"]


def scan_build(root, version, extra=(), not_address=None, build_dir=None, shift=None, only=None):
    """The census of the build: {"layout", "sites", "abs": {unit: (defined, referenced)}}. A site also carries
    unit, segment, object (relative to the unit's build directory), path, vaddr (None without the link map; a `lo-literal`
    is then `unresolved`, see `relocated_hi`), and
    `excluded` (the note) on a site that a `not_address` entry marks as a number that merely looks like an address:
    only when the site at the entry's coordinate still has the reviewed content (`identity`). A site at the
    coordinate that does not is NOT excluded (it counts normally) and its entry is in `mismatched_not_address`
    ({coordinate: [kind, ...]}); an entry with no site at its coordinate is in `stale_not_address`.

    `build_dir` (repo-relative; default `build/<version>`) is the tree to scan; `vaddr` is the address in that tree's link.
    `shift` = (manifest, splat yaml) marks a tree that shifts main: the layout is the ORIGINAL one (`load_layout`), the
    abs-sym lists are the unrebased ones (main's are splat's own in `build/<version>`, an overlay's `<id>.undefined.ld`
    is the filtered list before its rebase) and the linked words are not read (they are the shifted link's: a relocated
    partner is `unresolved`). `only` is a collection of unit ids to scan (default all)."""
    not_address = not_address or {}
    root = Path(root)
    layout, ovl_units = load_layout(root, version, build_dir, shift)
    splat_out = root / "build" / version                 # where splat writes the main lists, whatever the tree
    build = root / (build_dir or f"build/{version}")
    jobs = [("main", "main", build / "main",
             [splat_out / "main.undefined_syms_auto.txt", splat_out / "main.undefined_funcs_auto.txt"], build / "main.map",
             build / "main.elf")]
    for u in ovl_units:
        jobs.append((u["id"], u["kind"], build / "ovl" / u["id"], [build / "ovl" / f"{u['id']}.undefined.ld"],
                     build / "ovl" / f"{u['id']}.map", build / "ovl" / f"{u['id']}.elf"))
    if only is not None:
        known = {j[0] for j in jobs}
        unknown = sorted(set(only) - known)
        if unknown:
            raise AbsrefsError(f"no such unit: {', '.join(unknown)}")
        jobs = [j for j in jobs if j[0] in only]
    sites, abs_counts, matched, seen = [], {}, set(), collections.defaultdict(list)
    for unit, segment, directory, abs_files, map_path, elf_path in jobs:
        objs = objects_of(root, directory)
        if not objs:
            raise AbsrefsError(f"no objects under {directory.relative_to(root)}: run `make`")
        abs_syms = read_abs_syms(abs_files)
        placed = parse_map(map_path) if map_path.is_file() else {}
        linked = None if shift else Linked(elf_path, placed)
        used = set()
        for obj in objs:
            rel = str(obj.relative_to(root))
            for s in scan_object(obj, layout, segment, abs_syms, linked.word_resolver(rel) if linked else None):
                base = placed.get((rel, s["section"]))
                s.update(unit=unit, segment=segment, object=str(obj.relative_to(directory)), path=rel,
                         vaddr=None if base is None else base + s["offset"])
                if s["kind"] in ("abs-sym", "abs-sym-cross"):
                    used.add(s["symbol"])
                coord = (unit, s["object"], s["section"], s["offset"])
                entry = not_address.get(coord)
                if entry is not None:
                    seen[coord].append(s["kind"])
                    if entry_identity(entry) == identity(s):
                        s["excluded"] = entry["note"]
                        matched.add(coord)
                sites.append(s)
        in_main = {n for n, a in abs_syms.items() if layout.classify(a, segment) and layout.classify(a, segment)[0]}
        abs_counts[unit] = (len(in_main), len(in_main & used))
    for p in extra:
        p = Path(p)
        for s in scan_object(p, layout, "main"):
            s.update(unit="extra", segment="main", object=p.name, path=str(p), vaddr=None)
            sites.append(s)
    return {"layout": layout, "sites": sites, "abs": abs_counts,
            "matched_not_address": sorted(matched),
            "mismatched_not_address": {c: k for c, k in sorted(seen.items()) if c not in matched},
            "stale_not_address": sorted(set(not_address) - set(seen))}


def refs(site):
    """The references a site stands for: 1, or a group's number of partner references that need repair."""
    return site.get("refs", 1)


def category(site):
    return f"{site['kind']}.{site['class']}"


def tally(sites):
    """{(unit, object, category): count} of the sites that target main and are addresses: what the list holds."""
    counts = collections.Counter()
    for s in sites:
        if s["main"] and "excluded" not in s:
            counts[(s["unit"], s["object"], category(s))] += refs(s)
    return counts


# --- the committed list --------------------------------------------------------------------------

def ack_path(root, version):
    return Path(root) / f"config/shift_acknowledged.{version}.yaml"


HEADER = """\
# Shift census acknowledgement list (tools/absrefs.py --check, part of `make check`; docs/shift.md).
#
# Every reference in the built objects that targets main's address range and would NOT follow a shifted link, as a
# count per unit, object and category. Categories are `<kind>.<class>`: kind is abs-sym (a relocation against a
# symbol with a fixed address), abs-sym-cross (one whose addend takes it to another class), word (an unrelocated address-valued word in data), lui / lui-only / lui-mixed (an
# unrelocated lui+partner group, a lui alone, a group with a relocated partner), lui-conflict (a lui shared by
# partners that need different repairs), lo-literal (a literal low half under a relocated high half), jump (an
# unrelocated j/jal) or gp-literal (a number as a $gp offset); the class is the main section (rodata, text, data,
# sdata, bss; a lui-conflict joins its classes with `+`; a lo-literal or a relocated lui partner the link could not
# resolve is `unresolved`). A lui group counts ONE per partner reference that needs repair (a lui shared by three
# loads is 3, patched together with its lui). An object is named relative to the unit's build directory (`build/{version}/main/`,
# `build/{version}/ovl/<id>/`).
#
# Counts only: the values stored at the sites are game data and are not committed (docs/legal.md). References into
# overlay windows or hardware are reported by the tool but are not part of this list.
#
# The tripwire fails when a count is HIGHER than listed here or an object/category not listed appears, i.e. a new
# fixed address entered the code (a `*(int *)0x800B51B0`, a `.word 0x80...`). Fix it by naming the target and
# referencing the label (a relocation then follows a shift), or, when it is real and settled, acknowledge it by
# running `tools/absrefs.py --update` and reviewing the diff of this file like any other change. A count that went
# DOWN is only a note: lower the list with --update so the number can only fall. A `lui-conflict` is always a
# failure until acknowledged: no single `lui` patch repairs it, so look at it by hand first.
#
# The `units:` part is generated by tools/absrefs.py --update -- do not hand-edit it; rerun the tool.
"""

NOT_ADDRESS_HEADER = """\
# Hand-maintained: sites that look like an address but are a plain number (a multiplier, a mask). A listed site stays in
# `--json` (with an `excluded` note) so a fixup knows to leave it alone, and is not counted above. An entry is bound to
# what the review established, stated in the open and never as bytes: the coordinate (unit, object, section, offset),
# the site's `kind`, the instruction names (`insns`: the `lui` and each partner, or the one instruction), the
# `partner_offsets` and `targets`, the formed value of EVERY partner in partner order (one value for a site without
# partners). Only a site whose partners are ALL literal numbers can be listed: a relocated partner or one the link
# could not resolve is never excluded (a relocated low half belongs to the link and moves with the symbol). It excludes a
# site only while ALL of these still match. A different site at the coordinate (code moved, a constant replaced by a
# real pointer) is NOT excluded: it counts normally and `--check` fails with "no longer matches": review it again and
# edit the entry to the new site, or delete the entry. --update keeps the entries that still match, drops one whose
# site is gone, and leaves a mismatched one exactly as it is (still failing).
"""


def hexlist(values):
    return "[" + ", ".join(f"0x{v:x}" for v in values) + "]"


def render_ack(counts, version, not_address=None):
    not_address = not_address or {}
    units = collections.defaultdict(lambda: collections.defaultdict(dict))
    for (unit, obj, cat), n in counts.items():
        units[unit][obj][cat] = n
    lines = [HEADER.format(version=version).rstrip("\n"), "units:"]
    for unit in sorted(units, key=lambda u: (u != "main", u)):
        lines.append(f"  {unit}:")
        for obj in sorted(units[unit]):
            cats = ", ".join(f"{c}: {units[unit][obj][c]}" for c in sorted(units[unit][obj]))
            lines.append(f"    {obj}: {{{cats}}}")
    lines += ["", NOT_ADDRESS_HEADER.rstrip("\n"), "not_address:" if not_address else "not_address: []"]
    for (unit, obj, section, offset), e in sorted(not_address.items()):
        lines.append(f"  - {{unit: {unit}, object: {obj}, section: {section}, offset: 0x{offset:x}, kind: {e['kind']}, "
                     f"insns: [{', '.join(e['insns'])}], partner_offsets: {hexlist(e['partner_offsets'])}, "
                     f"targets: {hexlist(e['targets'])}, note: {json.dumps(e['note'])}}}")
    return "\n".join(lines) + "\n"


def is_int(v):
    return isinstance(v, int) and not isinstance(v, bool)


def parse_ack(data, name):
    """Validate the whole list and return (counts, not_address); AbsrefsError (one line) on any violation."""
    def bad(what):
        raise AbsrefsError(f"{name}: {what}")

    if not isinstance(data, dict):
        bad("the top level must be a mapping with `units` and `not_address`")
    unknown = sorted(str(k) for k in data if k not in ("units", "not_address"))
    if unknown:
        bad(f"unknown top-level key(s): {', '.join(unknown)}")
    if "units" not in data:
        bad("no `units` mapping")
    if not isinstance(data["units"], dict):
        bad(f"`units` must be a mapping of unit to object to category counts, got {type(data['units']).__name__}")
    counts = {}
    for unit, objs in data["units"].items():
        if not isinstance(unit, str) or not isinstance(objs, dict):
            bad(f"unit {unit!r} must be a mapping of objects")
        for obj, cats in objs.items():
            if not isinstance(obj, str) or not isinstance(cats, dict):
                bad(f"{unit}: object {obj!r} must be a mapping of categories to counts")
            for cat, n in cats.items():
                if not isinstance(cat, str) or cat.split(".", 1)[0] not in KINDS or "." not in cat:
                    bad(f"{unit} {obj}: {cat!r} is not a category (`<kind>.<class>`, kind one of {', '.join(KINDS)})")
                if not is_int(n) or n < 0:
                    bad(f"{unit} {obj} {cat}: not a count ({n!r})")
                counts[(unit, obj, cat)] = n
    entries = data.get("not_address", [])
    if not isinstance(entries, list):
        bad(f"`not_address` must be a list, got {type(entries).__name__}")
    not_address = {}
    fields = {"unit": str, "object": str, "section": str, "kind": str, "note": str, "offset": int, "targets": list,
              "insns": list, "partner_offsets": list}
    for e in entries:
        if not isinstance(e, dict):
            bad(f"a not_address entry must be a mapping, got {e!r}")
        if set(e) != set(fields):
            bad(f"a not_address entry needs exactly {', '.join(fields)}; got {', '.join(sorted(map(str, e)))}")
        for key, typ in fields.items():
            v = e[key]
            if typ is int and (not is_int(v) or v < 0) or typ is not int and not isinstance(v, typ):
                bad(f"not_address {key} must be a {'non-negative integer' if typ is int else typ.__name__}, got {v!r}")
        if not all(e[k].strip() for k in ("unit", "object", "section", "note")):
            bad("a not_address entry has an empty unit, object, section or note")
        if e["kind"] not in KINDS:
            bad(f"not_address kind {e['kind']!r} is not one of {', '.join(KINDS)}")
        if not all(isinstance(i, str) and i for i in e["insns"]):
            bad(f"not_address insns must be a list of instruction names, got {e['insns']!r}")
        if not all(is_int(o) and o >= 0 for o in e["partner_offsets"]):
            bad(f"not_address partner_offsets must be a list of non-negative integers, got {e['partner_offsets']!r}")
        if not e["targets"] or not all(is_int(t) and t >= 0 for t in e["targets"]):
            bad(f"not_address targets must be a non-empty list of literal formed values (non-negative integers), one "
                f"per partner in order; a relocated or unresolved partner cannot be listed, got {e['targets']!r}")
        key = (e["unit"], e["object"], e["section"], e["offset"])
        if key in not_address:
            bad(f"not_address {key[0]} {key[1]} {key[2]} +0x{key[3]:x} is listed twice")
        not_address[key] = {"kind": e["kind"], "insns": list(e["insns"]),
                            "partner_offsets": list(e["partner_offsets"]), "targets": list(e["targets"]),
                            "note": e["note"].strip()}
    return counts, not_address


def load_ack(root, version):
    """(counts, not_address): {(unit, object, category): count} and {(unit, object, section, offset): entry}, the
    entry {kind, insns, partner_offsets, targets, note}. The whole file is validated first (`parse_ack`)."""
    path = ack_path(root, version)
    if not path.is_file():
        raise AbsrefsError(f"{path.relative_to(root)} is missing: create it with `tools/absrefs.py --update`")
    try:
        data = yaml.safe_load(path.read_text())
    except (yaml.YAMLError, UnicodeDecodeError) as e:
        raise AbsrefsError(f"{path.name}: not valid YAML: {' '.join(str(e).split())}") from None
    return parse_ack(data, path.name)


def compare(counts, acked):
    """(failures, notes): a (unit, object, category) above its acknowledged count (0 if unlisted) fails, below notes."""
    failures, notes = [], []
    for key in sorted(set(counts) | set(acked)):
        have, listed = counts.get(key, 0), acked.get(key, 0)
        unit, obj, cat = key
        if have > listed:
            what = "not listed" if key not in acked else f"acknowledged {listed}"
            more = " (a lui shared by partners that need different repairs)" if cat.startswith("lui-conflict") else ""
            failures.append(f"absrefs: {unit} {obj}: {cat} has {have} site(s), {what} (+{have - listed}){more}")
        elif have < listed:
            notes.append(f"absrefs: note: {unit} {obj}: {cat} has {have} site(s), acknowledged {listed}: "
                         f"lower the list (tools/absrefs.py --update)")
    return failures, notes


# --- reports ---------------------------------------------------------------------------------------

def table(census):
    sites = census["sites"]
    lay = census["layout"]
    out = [f"main range 0x{lay.main_lo:08X}-0x{lay.main_hi:08X}: "
           + ", ".join(f"{n} 0x{lo:08X}" for n, lo, _ in lay.main_ranges)]
    excluded = [s for s in sites if "excluded" in s]
    sites = [s for s in sites if "excluded" not in s]
    seg_sites = collections.defaultdict(collections.Counter)
    for s in sites:
        if s["main"]:
            seg_sites[s["kind"]][s["segment"]] += refs(s)
    out += ["", "references into main that do not follow a shift (sites)",
            f"  {'kind':<12}" + "".join(f"{seg:>9}" for seg in SEGMENTS) + f"{'total':>9}"]
    totals = collections.Counter()
    for kind in KINDS:
        row = seg_sites[kind]
        totals.update(row)
        out.append(f"  {kind:<12}" + "".join(f"{row[seg]:>9,}" for seg in SEGMENTS) + f"{sum(row.values()):>9,}")
    out.append(f"  {'total':<12}" + "".join(f"{totals[seg]:>9,}" for seg in SEGMENTS) + f"{sum(totals.values()):>9,}")
    if excluded:
        out.append(f"  (+{sum(refs(s) for s in excluded)} excluded as not an address: not_address in the list)")

    by_sec = collections.defaultdict(collections.Counter)
    for s in sites:
        if s["main"] and s["kind"] != "abs-sym":
            by_sec[s["kind"]][s["class"] if s["class"] in MAIN_SECTIONS else "other"] += refs(s)
    out += ["", "  data-and-code sites (not abs-sym) by target section (other: unresolved, or a lui-conflict's mixed classes)"]
    out.append(f"  {'kind':<12}" + "".join(f"{sec:>9}" for sec in MAIN_SECTIONS + ("other",)))
    for kind in KINDS[1:]:
        if by_sec[kind]:
            out.append(f"  {kind:<12}" + "".join(f"{by_sec[kind][sec]:>9,}" for sec in MAIN_SECTIONS + ("other",)))

    relocs = collections.defaultdict(collections.Counter)
    for s in sites:
        if s["main"] and s["kind"] == "abs-sym":
            relocs[s["reloc"]][s["segment"]] += 1
    out += ["", "  abs-sym sites by relocation type"]
    out.append(f"  {'reloc':<16}" + "".join(f"{seg:>9}" for seg in SEGMENTS))
    for r in sorted(relocs):
        out.append(f"  {r:<16}" + "".join(f"{relocs[r][seg]:>9,}" for seg in SEGMENTS))
    d_main, r_main = census["abs"].get("main", (0, 0))
    others = [(d, r) for u, (d, r) in census["abs"].items() if u != "main"]
    out.append(f"  main-range absolute symbols: main {d_main} defined, {r_main} referenced; "
               f"overlays {sum(d for d, _ in others)} (unit, symbol) defined, {sum(r for _, r in others)} referenced")

    other = collections.defaultdict(collections.Counter)
    for s in sites:
        if not s["main"]:
            other[s["class"]][s["segment"]] += refs(s)
    out += ["", "references NOT into main (not fixup sites for a shift of main; all kinds)",
            f"  {'target':<14}" + "".join(f"{seg:>9}" for seg in SEGMENTS)]
    for cls in sorted(other):
        out.append(f"  {cls:<14}" + "".join(f"{other[cls][seg]:>9,}" for seg in SEGMENTS))
    return "\n".join(out)


def summary_line(census, counts):
    sites = [s for s in census["sites"] if s["main"] and "excluded" not in s]
    per = collections.Counter()
    for s in sites:
        per[s["kind"]] += refs(s)
    parts = ", ".join(f"{k} {per[k]:,}" for k in KINDS if per[k])
    return (f"make check: shift census: {sum(per.values()):,} main-range reference site(s) in "
            f"{len({(u, o) for u, o, _ in counts})} object(s) all acknowledged ({parts})")


def coord_text(c):
    return f"{c[0]} {c[1]} {c[2]} +0x{c[3]:x}"


def mismatch_text(coord, kinds):
    return (f"not_address {coord_text(coord)}: the site there ({', '.join(kinds)}) no longer matches the reviewed "
            f"entry (kind, instructions, partner offsets, every partner's target) and is counted normally: re-review it and edit "
            f"or drop the entry")


def to_json(census, version):
    lay = census["layout"]
    return json.dumps({
        "version": version,
        "main": {"ranges": [{"section": n, "lo": lo, "hi": hi} for n, lo, hi in lay.main_ranges]},
        "windows": [{"kind": k, "lo": lo, "hi": hi} for k, lo, hi in lay.windows],
        "abs_symbols": {u: {"defined_in_main_range": d, "referenced": r} for u, (d, r) in census["abs"].items()},
        "sites": [dict(s, category=category(s), refs=refs(s)) for s in census["sites"]],
    }, indent=1)


# --- main ------------------------------------------------------------------------------------------

def main(argv=None, root=ROOT, out=sys.stdout):
    ap = argparse.ArgumentParser(description="Census of the references that do not follow a shift (docs/shift.md).")
    ap.add_argument("--version", default="us")
    mode = ap.add_mutually_exclusive_group()
    mode.add_argument("--json", action="store_true", help="print every site as JSON")
    mode.add_argument("--check", action="store_true", help="the tripwire against the acknowledged list")
    mode.add_argument("--update", action="store_true", help="rewrite the acknowledged list from the current build")
    ap.add_argument("-o", "--output", help="with --json: write to this file instead of stdout")
    ap.add_argument("--summary", action="store_true", help="with --check: one line when it passes")
    ap.add_argument("--extra-object", action="append", default=[], metavar="FILE",
                    help="also scan this object as unit `extra` (ad hoc)")
    ap.add_argument("--build-dir", metavar="DIR",
                    help="scan this tree (a repo-relative directory made by `configure.py --build-dir DIR`) instead of "
                         "build/<version>; `vaddr` is the address in its link")
    ap.add_argument("--shift-manifest", metavar="FILE",
                    help="the tree shifts main (DIR/main.shift.json, `shift.py ld`): classify the targets on the ORIGINAL "
                         "layout, derived from --splat and the manifest, not from the tree's own link")
    ap.add_argument("--splat", metavar="YAML",
                    help="with --shift-manifest: the splat yaml that links main (default: the `main` unit's in "
                         "config/units.<version>.yaml)")
    ap.add_argument("--unit", action="append", default=None, metavar="ID",
                    help="scan only this unit (main or an overlay id); repeatable. Not with --check or --update")
    args = ap.parse_args(argv)
    try:
        default_dir = f"build/{args.version}"
        build_dir = None if args.build_dir is None else Path(os.path.normpath(args.build_dir)).as_posix()
        if build_dir is not None and (os.path.isabs(build_dir) or build_dir.startswith("..") or build_dir == "."):
            raise AbsrefsError(f"--build-dir {args.build_dir}: must be a directory inside the repository")
        if build_dir == default_dir:
            build_dir = None
        if args.splat and not args.shift_manifest:
            raise AbsrefsError("--splat is only for --shift-manifest")
        if args.update and (build_dir or args.unit or args.shift_manifest):
            raise AbsrefsError("--update rewrites the committed list: run it on the default tree, without --build-dir, "
                               "--shift-manifest or --unit")
        shift = None
        if args.shift_manifest:
            splat = args.splat or yaml.safe_load((Path(root) / f"config/units.{args.version}.yaml").read_text())["units"]["main"]["splat"]
            shift = (Path(root) / args.shift_manifest, Path(root) / splat)
        if args.check and args.unit:
            raise AbsrefsError("--unit with --check would report every other unit as fallen: scan the whole tree")
        path = ack_path(root, args.version)
        not_address = load_ack(root, args.version)[1] if path.is_file() else {}
        census = scan_build(root, args.version, args.extra_object, not_address, build_dir, shift, args.unit)
        counts = tally(census["sites"])
        mismatched = census["mismatched_not_address"]
        if args.json:
            text = to_json(census, args.version)
            if args.output:
                Path(args.output).write_text(text + "\n")
            else:
                print(text, file=out)
            return OK
        if args.update:
            keep = {c: e for c, e in not_address.items() if c in census["matched_not_address"] or c in mismatched}
            for c in census["stale_not_address"]:
                print(f"absrefs: note: dropped not_address {coord_text(c)}: no site there any more", file=out)
            for c in mismatched:
                print(f"absrefs: {mismatch_text(c, mismatched[c])}: kept as it is", file=out)
            for key, n in sorted(counts.items()):
                if key[2].startswith("lui-conflict"):
                    print(f"absrefs: note: acknowledging {n} lui-conflict site(s) in {key[0]} {key[1]}: no single "
                          f"lui patch repairs them", file=out)
            path.write_text(render_ack(counts, args.version, keep))
            print(f"absrefs: wrote {path.relative_to(root)}: {sum(counts.values()):,} site(s) in "
                  f"{len({(u, o) for u, o, _ in counts})} object(s)", file=out)
            return FAILED if mismatched else OK
        if args.check:
            failures, notes = compare(counts, load_ack(root, args.version)[0])
            failures += [f"absrefs: {mismatch_text(c, k)}" for c, k in mismatched.items()]
            notes += [f"absrefs: note: not_address {coord_text(c)} matches no site: drop the entry"
                      for c in census["stale_not_address"]]
            for line in failures + notes:
                print(line, file=out)
            if failures:
                print(f"absrefs: {len(failures)} difference(s) from {ack_path(root, args.version).relative_to(root)}: "
                      f"a fixed address entered the code, or a reviewed not_address entry changed. Name the target "
                      f"and reference the label, or acknowledge it (tools/absrefs.py --update); see {DOC}", file=out)
                return FAILED
            if args.summary:
                print(summary_line(census, counts), file=out)
            return OK
        print(table(census), file=out)
        return OK
    except (AbsrefsError, OSError, yaml.YAMLError) as e:
        print(f"absrefs: error: {e}", file=sys.stderr)
        return ERROR


if __name__ == "__main__":
    sys.exit(main())
