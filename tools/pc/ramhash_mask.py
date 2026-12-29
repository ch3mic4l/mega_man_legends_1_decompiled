#!/usr/bin/env python3
"""The word masks of the boot-rung RAM comparison (docs/pc-port/boot-rung-ram-comparison.md, "Boot-rung RAM comparison", "Word masks"; ramexcl r1, r2).

    .venv/bin/python tools/pc/ramhash_mask.py [--excluded config/pc_ram_excluded.yaml] [--elf build/us/main.elf]
                                              [--objects build/us/main] [--out FILE] [--list] [--psyq-only]

The page exclusions of `config/pc_ram_excluded.yaml` (`ranges:`) hide whole 4 KiB pages. Most of the differences between the PC's RAM
and Redux's are single words (a library variable the PC never runs, a saved BIOS return address, a loop-pass counter), so the same file
has a second section, `words:`, applied **when hashing, on both sides**: before the page and line hashes of a checkpoint are made,
the listed words of a copy of the RAM are zeroed (a `keep` mask keeps some bits), on the PC (`pc_game --rammask FILE`,
src/pc/runtime/ramhash.c) and in the Redux probe (redux/ramhash_probe.lua, `MML_RAMHASH_MASK`). Redux's RAM is never written (the
probe masks a scratch copy). The list is one: this module resolves it to **runs**, writes them as the mask file both sides read, and
gives the comparer the same resolution to report it and to check that both result files were hashed with it (the SHA-1 of the runs is
recorded in every result file; a mismatch is a setup error: hashes made with different masks are not comparable).

Entries of `words:` (anything else, or a malformed entry, is a MaskError; exit 2 in the tools):
  class        one of CLASSES below (each has its one-line definition there and in docs/pc-port.md)
  reason       one line: what the words are and the evidence for masking them
  where        exactly one of
                 lo, hi    first byte and last byte of a range, word-aligned (lo a multiple of 4, hi + 1 a multiple of 4)
                 symbol    a symbol of the ELF (main.elf); `words: N` words from its address (default: its size in words, rounded up;
                           an unsized symbol needs `words`)
                 generate  `psyq-only`: the symbols the rule below finds in the build
  stride, offsets   with lo/hi: only the words at these byte offsets (multiples of 4, below `stride`) of every `stride`-byte record
                 from `lo` are masked (the range is a whole number of records)
  keep         bits of the word that are kept (default 0: the whole word is masked; 0x0000FFFF masks the upper half)
  when_window  only while the word at 0x80100000 (the stage window) is this loaded chunk id (0x14 the title, 0x13 the first stage),
               each side judging by its own RAM; a checkpoint at which the two sides' window words differ with either loaded is
               not compared at all
Words may not be listed twice (two entries naming the same word are a MaskError); `generate` is the one entry that gives way: it
never takes a word an explicit entry lists.

The `psyq-only` rule (`select_psyq_only`), by address and span (ramexcl r2), from `--objects` (build/us/main; the library objects are
`psyq_text.s.o` and `psyq_crt0.s.o`, the data objects `data/*.o` are not a game's reference, every other object is a game object: the C
units, which also hold the still-INCLUDE_ASM functions' code). The game's roots are the targets (symbol + effective addend, ramexcl r3:
the implicit MIPS REL addend read from the object's section contents, `rel_addends`; a LO16 reused after its `lui` (no HI16 pending) takes
every distinct high half of its symbol's HI16 relocations in the same section, one target per high half (a single distinct high half
gives one exact addend; ramexcl r5: no register or dataflow analysis)) of the game objects' relocations; a reference reaches the symbol's own span and the one byte
each addend computes; an addend that cannot be determined reaches the whole candidate data interval (every address of main_DATA_START
..main_BSS_END, below the symbol too: no candidate is masked), as does a reference through a data section symbol that the link map does not place (`<objects>.map`: a placed one reaches
that object's own section span and the byte its addend computes; the fallback warns on stderr, since it empties the mask);
the storage they reach is every definition of every reached name, by address span (an unsized symbol is one byte, so an alias
or an interior address reaches the object it sits in), followed through the data objects' relocations (a game-referenced table that holds
the address of a library variable reaches it) to a fixpoint; a site that cannot be resolved exactly is followed conservatively (kept
compared). Candidates are the sized, single-address, non-function, library-named, non-heap data symbols (main_DATA_START..main_BSS_END;
the symbol that runs to the end of bss, the heap crt0 hands to InitHeap, is out) whose span overlaps no reached storage; a word is
masked only if every other symbol touching its bytes lies wholly inside the merged candidate spans, so a word that rounds into game storage
stays compared. `--psyq-only` prints the symbols and the word count. Regenerated each time the list is used; nothing is stored.

The loader-leftover class is guarded, by ownership and not by value (r2): the entry hides only residue nobody wrote. Redux's probe puts
Write breakpoints over the guarded ranges from checkpoint 0 and records per checkpoint the guarded words a load has written since (a byte
written that overlaps the bits the run masks counts; a load that writes only the kept half leaves the masked half residue). Such a word is
no longer leftover: neither side masks it (`owned_text`: the `ramowned 1` file the PC reads with `--ramowned`; `Resolved.apply(owned=)`).
The PC also checks that the masked bits of every word still masked are zero (it never ran LOGO), Redux that they equal checkpoint 0's;
a violation is counted per checkpoint, written into the result file, and is a difference in the comparer. A mask with a guarded run needs
the ownership record on both sides (the comparer: exit 2 without it).

The mask file (`write` / `Resolved.mask_text`):
    rammask 1
    sha1 <40 hex: SHA-1 of the run lines below, each followed by a newline>
    runs <N> words <W>
    run 0x<addr> <nwords> 0x<keep> <*|0x<window word>> <0|1 guard>      (sorted by address, adjacent equal runs joined)
    end
Only addresses, counts and bit masks: no game bytes.
"""
import argparse
import hashlib
import re
import sys
from pathlib import Path

import yaml

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

RAM_BASE, RAM_SIZE = 0x80000000, 0x200000
WINDOW_ADDR = 0x80100000
# The chunk ids at the stage window's first word that the comparison knows (redux/boot_smoke.lua TITLE_WORD, STAGE_WORD).
LOADED_WINDOW_WORDS = frozenset({0x14, 0x13})

# The classes of exclusions (H.2 of the M7 study, extended by the user's decisions of 2026-10-05); the one-line definitions are the
# file header's and docs/pc-port.md's. `ranges:` (pages) and `words:` use the same set.
CLASSES = {
    "kernel": "the BIOS/kernel area, or a word the BIOS/crt0 start-up or the kernel's event table fills (the HLE keeps its own kernel block)",
    "stack": "stack pages: native stacks (pc_coro) differ from the PS1's, and the PS1's hold return addresses",
    "pointer-extern": "a page or word holding a pointer-bearing extern or a kernel TCB record (host-sized slots)",
    "sound-staging": "SPU/VAB staging the PC's sound stubs do not fill (the in-place rewrite of a VAB head by SsVabOpenHeadSticky)",
    "host-value": "a word where the game stores a host-specific value (VSync(1)'s scanline counter)",
    "loader-leftover": "LOGO.EXE's residue in Redux's RAM (its CD sector buffer, its STR buffers) that the PC never had; guarded",
    "hle-state": "the Psy-Q library's own variables, which the PC never writes (no library code runs) or the HLE keeps differently",
    "documented-deviation": "a difference of an HLE that docs/pc-port.md documents (the ClearOTag(R) end-of-table link)",
    "timing": "a loop-pass word that hides a real, known one-pass difference of the PC's CD timing (docs/pc-port.md, Timing)",
}
GUARDED = frozenset({"loader-leftover"})

LIBRARY_OBJECTS = ("psyq_text.s.o", "psyq_crt0.s.o")
GENERATORS = ("psyq-only",)
ENTRY_KEYS = {"class", "reason", "lo", "hi", "symbol", "generate", "words", "stride", "offsets", "keep", "when_window"}


class MaskError(Exception):
    pass


def _is_int(v):
    return isinstance(v, int) and not isinstance(v, bool)


class Entry:
    """One validated entry of `words:` (not yet resolved against an ELF)."""

    def __init__(self, index, d):
        self.index = index
        where = f"words[{index}]"
        if not isinstance(d, dict):
            raise MaskError(f"{where}: not a mapping")
        unknown = set(d) - ENTRY_KEYS
        if unknown:
            raise MaskError(f"{where}: unknown key(s) {', '.join(sorted(map(str, unknown)))}")
        for key in ("class", "reason"):
            if key not in d:
                raise MaskError(f"{where}: missing `{key}`")
        self.cls = d["class"]
        if not isinstance(self.cls, str) or self.cls not in CLASSES:
            raise MaskError(f"{where}: class {self.cls!r} is not one of {', '.join(CLASSES)}")
        reason = d["reason"]
        if not isinstance(reason, str) or not reason.strip() or "\n" in reason.strip():
            raise MaskError(f"{where}: `reason` must be a non-empty one-line string")
        self.reason = reason.strip()
        locs = [k for k in ("lo", "symbol", "generate") if k in d]
        if len(locs) != 1 or ("hi" in d) != ("lo" in d):
            raise MaskError(f"{where}: exactly one of lo+hi, symbol, generate is required")
        self.lo = self.hi = self.symbol = self.generate = self.count = None
        if "lo" in d:
            lo, hi = d["lo"], d["hi"]
            if not (_is_int(lo) and _is_int(hi)):
                raise MaskError(f"{where}: lo and hi must be integers")
            if not RAM_BASE <= lo <= hi < RAM_BASE + RAM_SIZE:
                raise MaskError(f"{where}: 0x{lo:08X}-0x{hi:08X} is not inside the 2 MiB of RAM, lo <= hi")
            if lo % 4 or (hi + 1) % 4:
                raise MaskError(f"{where}: 0x{lo:08X}-0x{hi:08X} is not word-aligned (lo a multiple of 4, hi the last byte of a word)")
            self.lo, self.hi = lo, hi
        elif "symbol" in d:
            if not isinstance(d["symbol"], str) or not d["symbol"]:
                raise MaskError(f"{where}: `symbol` must be a name")
            self.symbol = d["symbol"]
        else:
            if not isinstance(d["generate"], str) or d["generate"] not in GENERATORS:
                raise MaskError(f"{where}: generate {d['generate']!r} is not one of {', '.join(GENERATORS)}")
            self.generate = d["generate"]
        if "words" in d:
            if self.symbol is None:
                raise MaskError(f"{where}: `words` goes with `symbol`")
            if not _is_int(d["words"]) or d["words"] < 1:
                raise MaskError(f"{where}: `words` must be a positive integer")
            self.count = d["words"]
        self.stride, self.offsets = d.get("stride"), d.get("offsets")
        if (self.stride is None) != (self.offsets is None):
            raise MaskError(f"{where}: `stride` and `offsets` go together")
        if self.stride is not None:
            if self.lo is None:
                raise MaskError(f"{where}: `stride`/`offsets` go with lo+hi")
            if not _is_int(self.stride) or self.stride < 4 or self.stride % 4:
                raise MaskError(f"{where}: `stride` must be a multiple of 4, at least 4")
            offs = self.offsets
            if (not isinstance(offs, list) or not offs or not all(_is_int(o) and 0 <= o < self.stride and o % 4 == 0 for o in offs)
                    or len(set(offs)) != len(offs)):
                raise MaskError(f"{where}: `offsets` must be a list of distinct multiples of 4 below the stride")
            if (self.hi - self.lo + 1) % self.stride:
                raise MaskError(f"{where}: 0x{self.lo:08X}-0x{self.hi:08X} is not a whole number of {self.stride}-byte records")
        self.keep = d.get("keep", 0)
        if not _is_int(self.keep) or not 0 <= self.keep <= 0xFFFFFFFF:
            raise MaskError(f"{where}: `keep` must be a 32-bit integer")
        if self.generate is not None and self.keep:
            raise MaskError(f"{where}: `keep` does not go with `generate`")
        self.when = d.get("when_window")
        if self.when is not None and (not _is_int(self.when) or self.when not in LOADED_WINDOW_WORDS):
            raise MaskError(f"{where}: when_window {self.when!r} is not a loaded chunk id "
                            f"({', '.join(hex(w) for w in sorted(LOADED_WINDOW_WORDS))})")

    @property
    def guard(self):
        return self.cls in GUARDED

    def label(self):
        if self.symbol:
            return f"{self.symbol}"
        if self.generate:
            return f"generate {self.generate}"
        return f"0x{self.lo:08X}-0x{self.hi:08X}"


def parse_words(doc, path="(list)"):
    """[Entry] from the `words` value of a parsed list (None/absent = no entries)."""
    if doc is None:
        return []
    if not isinstance(doc, list):
        raise MaskError(f"{path}: `words` is not a list")
    return [Entry(i, e) for i, e in enumerate(doc, 1)]


def load_words(path):
    """[Entry] of the `words:` section of the exclusion file (an absent section is an empty list)."""
    try:
        doc = yaml.safe_load(Path(path).read_text())
    except (OSError, yaml.YAMLError) as e:
        raise MaskError(f"{path}: {e}") from e
    if not isinstance(doc, dict):
        raise MaskError(f"{path}: not a mapping")
    try:
        return parse_words(doc.get("words"), str(path))
    except MaskError as e:
        raise MaskError(f"{path}: {e}") from e


# --- the ELF and the objects ---------------------------------------------------------------------------------------------

def elf_symbol_table(elf):
    """({name: {(address, size)}}, {names that are functions}); a name defined at two addresses is an error when an entry uses it
    (`resolve`)."""
    import smoke
    try:
        syms = smoke.elf_symbols(elf)
    except (OSError, smoke.SetupError) as e:
        raise MaskError(f"{elf}: {e}") from e
    table, funcs = {}, set()
    for name, addr, size, kind in syms:
        table.setdefault(name, set()).add((addr, size))
        if kind == "func":
            funcs.add(name)
    return table, funcs


DATA_RANGE_SYMBOLS = ("main_DATA_START", "main_BSS_END")


def data_range(table, elf):
    """(first, end) of main's data: main_DATA_START up to main_BSS_END (the .data, .sdata and .bss of the link; splat's own symbols)."""
    def one(name):
        found = table.get(name)
        if not found or len(found) != 1:
            raise MaskError(f"{elf}: symbol {name} is missing (it bounds main's data)")
        return next(iter(found))[0]
    return one(DATA_RANGE_SYMBOLS[0]), one(DATA_RANGE_SYMBOLS[1])


SECTION_REF = "<own data section>"   # `Ref.target` of a reference through a data section symbol (never a symbol of the ELF); `Ref.span` is its place


class Ref:
    """One relocation of the build's objects, reduced to what the psyq-only rule needs: `kind` 'lib' | 'game' | 'data' (the object that
    holds it), `target` the symbol name it names and, for 'data' only, `src` / `delta` / `exact`: the symbol of the data object that holds
    the relocation's site, the site's byte offset in it, and whether that symbol's size covers the site (False = the nearest symbol
    before it, whose extent is unknown; `src` None = no symbol before the site at all). `addend` is the relocation's effective addend
    (signed): the implicit one of the MIPS REL entry read from the site (the word of an R_MIPS_32, the low 16 bits of an R_MIPS_GPREL16,
    the combined HI16 + sign-extended LO16 of a `lui`/`addiu` or load pair); the address the reference reaches is the symbol's plus it.
    A tuple = several possible addends (a reused LO16 whose high half is ambiguous): the reference reaches each. None = it could not
    be determined (an unpaired HI16, a relocation type not decoded, a site outside the section's contents): the reference then
    reaches the whole candidate data interval, below the symbol too (`_reach_spans`). A branch or `jal` target (types 26 and PC16) is code: its
    addend is 0 here, the reference protects the symbol's own span. `span`, for a `SECTION_REF` only: (address, size) of the object's own
    section as the link map places it; None = not placed, the reference reaches everything."""

    __slots__ = ("kind", "target", "src", "delta", "exact", "addend", "span")

    def __init__(self, kind, target, src=None, delta=0, exact=True, addend=0, span=None):
        self.kind, self.target, self.src, self.delta, self.exact, self.addend, self.span = kind, target, src, delta, exact, addend, span

    def __repr__(self):
        return f"Ref({self.kind}, {self.target!r}, {self.src!r}, {self.delta}, {self.exact}, {self.addend}, {self.span})"


R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16, R_MIPS_PC16 = 2, 4, 5, 6, 7, 10
# sections whose symbols are the object's own storage at an address the objects do not give: the link places them, so a reference through
# one of these is resolved through the link map (`read_map_placements`) or not at all
DATA_SECTIONS = (".data", ".sdata", ".bss", ".sbss", ".scommon", "COMMON")


def _s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def _s32(v):
    v &= 0xFFFFFFFF
    return v - 0x100000000 if v & 0x80000000 else v


def rel_addends(relocs, content, stats=None):
    """[addend] for `relocs` (a REL section's [(type, symbol index, site offset)] in table order), the implicit MIPS addends read from
    `content` (bytes of the section they relocate, None when it has none); each is an int, a tuple of ints (several possible
    addends: the reference reaches each) or None (undetermined). R_MIPS_32: the word at the site; GPREL16: its low 16 bits
    sign-extended; 26 and PC16 (code targets): 0; HI16 / LO16, (high half << 16) + sign-extended low half, paired as follows:
      paired     a HI16 pairs with the next LO16 of the same symbol in the table (the ABI's rule); every HI16 of that symbol still
                 pending pairs with it. That pair's addend is exact.
      reused     a LO16 with no HI16 pending (several loads after one `lui`, or a base kept in a register for a later load) takes
                 its high half from some `lui` the table does not name: the HI16 relocations of the same symbol in this section are
                 the candidates (a section holds every function of the object, so a pairing that crosses a function boundary is
                 covered too, and so is a loop's back edge, where the `lui` comes later in the code). One distinct high half among
                 them: it is the one (exact). Several: **every** one of them, so the reference reaches `symbol + (hi_k << 16) + lo`
                 for each `hi_k`. No register is matched: the base register of the load does not say which `lui` supplied it (a
                 copy or an `addu` can put another base there), and the dataflow is not analysed.
      none       no HI16 of the symbol in the section, an unpaired HI16, an undecoded type, a site outside `content`: None.
    `stats`, a dict, gets the counts: paired, reused-single, reused-all, undetermined."""
    out = [None] * len(relocs)
    pending, his, reused = {}, {}, []

    def word(off):
        if content is None or off < 0 or off + 4 > len(content):
            return None
        return int.from_bytes(content[off:off + 4], "little")

    def count(key):
        if stats is not None:
            stats[key] = stats.get(key, 0) + 1

    for i, (typ, sym, off) in enumerate(relocs):
        w = word(off)
        if w is None:
            continue
        if typ == R_MIPS_32:
            out[i] = _s32(w)
        elif typ == R_MIPS_GPREL16:
            out[i] = _s16(w)
        elif typ in (R_MIPS_26, R_MIPS_PC16):
            out[i] = 0
        elif typ == R_MIPS_HI16:
            his.setdefault(sym, set()).add(w & 0xFFFF)
            pending.setdefault(sym, []).append((i, w & 0xFFFF))
        elif typ == R_MIPS_LO16:
            lo = _s16(w)
            if sym in pending:
                value = None
                for j, hi in pending.pop(sym):
                    value = out[j] = _s32((hi << 16) + lo)
                out[i] = value
                count("paired")
            else:
                reused.append((i, sym, lo))
    for i, sym, lo in reused:
        cands = his.get(sym)
        if not cands:
            continue
        count("reused-single" if len(cands) == 1 else "reused-all")
        addends = sorted({_s32((h << 16) + lo) for h in cands})
        out[i] = addends[0] if len(addends) == 1 else tuple(addends)
    if stats is not None:
        stats["undetermined"] = stats.get("undetermined", 0) + sum(1 for v in out if v is None)
    return out


def _data_site_symbol(defined, off):
    """(name, offset of the site in it, exact) of the symbol of a data object's section that holds the byte `off`; `defined` is that
    section's [(value, size, name)]. The innermost sized symbol that covers the site is exact; otherwise the nearest one before it
    (not exact: its extent is unknown); (None, 0, False) when nothing starts at or before the site."""
    covering = [d for d in defined if d[0] <= off < d[0] + d[1]]
    if covering:
        value, _, name = max(covering, key=lambda d: (d[0], -d[1]))
        return name, off - value, True
    before = [d for d in defined if d[0] <= off]
    if not before:
        return None, 0, False
    value, _, name = max(before, key=lambda d: (d[0], d[1]))
    return name, off - value, False


_MAP_INPUT_SECTION = re.compile(r"^ (\.[A-Za-z_.]+|COMMON)\s+0x([0-9a-fA-F]+)\s+0x([0-9a-fA-F]+)\s+(\S.*?)\s*$")


def read_map_placements(map_path):
    """{(object file name, section): [(object path as the map spells it, address, size)]}: where a GNU ld map places the input sections of
    `DATA_SECTIONS` (only below "Linker script and memory map": the block above it lists discarded sections at address 0). An unreadable
    or absent map is {} and places nothing."""
    try:
        with open(map_path, encoding="utf-8", errors="replace") as f:
            lines = f.read().splitlines()
    except OSError:
        return {}
    out = {}
    linked = False
    for line in lines:
        if line.startswith("Linker script and memory map"):
            linked = True
        m = _MAP_INPUT_SECTION.match(line) if linked else None
        if m and m[1] in DATA_SECTIONS:
            out.setdefault((m[4].rsplit("/", 1)[-1], m[1]), []).append((m[4], int(m[2], 16), int(m[3], 16)))
    return out


def map_placement(placements, rel, section, size):
    """(address, size) of section `section` of the object `rel` (its path under the objects directory; the map's path ends with it), or
    None: not in the map, placed at two different places, matching two objects, or a size other than the object's `size` (a map older
    than the object: its addresses say nothing about this build)."""
    found = {(a, z) for p, a, z in placements.get((rel.rsplit("/", 1)[-1], section), ()) if p == rel or p.endswith("/" + rel)}
    if len(found) != 1:
        return None
    place = next(iter(found))
    return place if place[1] == size else None


def reference_edges(objects_dir, stats=None, map_path=None):
    """[Ref] over the relocations of every object under `objects_dir` (section symbols, whose names start with '.', are not names).
    The library objects (`LIBRARY_OBJECTS`) give 'lib' references and every other object outside `data/` gives 'game' ones (the C units,
    which also hold the still-INCLUDE_ASM functions' code). The data objects (`data/*.o`: the link's .data, .sdata, .bss and rodata
    definitions) give 'data' references, each with the data symbol that holds it (`Ref.src`): a pointer table's entries are reached
    through the table, so what the game reaches is decided by following them (`select_psyq_only`). A reference through an object's own data
    section symbol is placed through the link map, `map_path` (default: `<objects_dir>.map`, where the link writes it); one the map does not
    place is a `Ref` with no span, and one warning line on stderr says so, because it empties the psyq-only mask. `stats`, a dict, also gets
    the counts section-placed and section-unplaced."""
    from elftools.elf.elffile import ELFFile
    root = Path(objects_dir)
    map_path = Path(map_path) if map_path is not None else Path(str(objects_dir).rstrip("/") + ".map")
    placements = read_map_placements(map_path)
    unplaced = {}
    placed = 0
    objs = sorted(root.rglob("*.o"))
    if not objs:
        raise MaskError(f"{objects_dir}: no object files (make first)")
    out = []
    for o in objs:
        rel = o.relative_to(root).as_posix()
        if o.name in LIBRARY_OBJECTS:
            kind = "lib"
        elif "/data/" in f"/{rel}":
            kind = "data"
        else:
            kind = "game"
        try:
            with open(o, "rb") as f:
                elf = ELFFile(f)
                symtab = elf.get_section_by_name(".symtab")
                if symtab is None:
                    continue
                defined = {}
                if kind == "data":
                    for sym in symtab.iter_symbols():
                        name, shndx = sym.name, sym["st_shndx"]
                        if (not name or name.startswith(".") or name.endswith(".NON_MATCHING") or not isinstance(shndx, int)
                                or sym["st_info"]["type"] == "STT_SECTION"):
                            continue
                        defined.setdefault(shndx, []).append((sym["st_value"], sym["st_size"], name))
                for sec in elf.iter_sections():
                    if sec["sh_type"] != "SHT_REL":
                        continue
                    target = elf.get_section(sec["sh_info"])
                    content = target.data() if target["sh_type"] != "SHT_NOBITS" else None
                    relocs = list(sec.iter_relocations())
                    addends = rel_addends([(r["r_info_type"], r["r_info_sym"], r["r_offset"]) for r in relocs], content, stats)
                    for r, addend in zip(relocs, addends):
                        sym = symtab.get_symbol(r["r_info_sym"])
                        name = sym.name
                        if not name or name.startswith("."):
                            own = elf.get_section(sym["st_shndx"]) if sym["st_info"]["type"] == "STT_SECTION" else None
                            if own is not None and kind != "lib" and own.name in DATA_SECTIONS:
                                span = map_placement(placements, rel, own.name, own["sh_size"])
                                if span is None:
                                    # the object's own data through its section symbol, and the link map does not say where it went
                                    unplaced[f"{rel}({own.name})"] = True
                                    out.append(Ref(kind, SECTION_REF, addend=None))
                                else:
                                    placed += 1
                                    out.append(Ref(kind, SECTION_REF, addend=addend, span=span))
                            continue
                        if kind == "data":
                            src, delta, exact = _data_site_symbol(defined.get(sec["sh_info"], []), r["r_offset"])
                            out.append(Ref("data", name, src, delta, exact, addend))
                        else:
                            out.append(Ref(kind, name, addend=addend))
        except OSError as e:
            raise MaskError(f"{o}: {e}") from e
    if stats is not None:
        stats["section-placed"], stats["section-unplaced"] = placed, sum(1 for r in out if r.target == SECTION_REF and r.span is None)
    if unplaced:
        first = ", ".join(sorted(unplaced)[:3])
        print(f"ramhash_mask: warning: {map_path} does not place {len(unplaced)} data section(s) referenced through a section symbol ({first}"
              f"{', ...' if len(unplaced) > 3 else ''}): the psyq-only mask stays empty, every candidate is compared", file=sys.stderr)
    return out


def _spans_of(table, name):
    """[(first, end)] of every definition of `name` (a symbol without a size covers its one byte): the storage a reference to it may
    touch. An unknown name has none."""
    return [(a, a + max(s, 1)) for a, s in table.get(name, ())]


def _reach_spans(table, name, addend, lo, end):
    """[(first, end)] the storage a reference to `name` + `addend` may touch: the symbol's own span (the whole object is reachable from
    its base) and the one byte at each address the reference computes, every definition of the name alike (the address of a nonzero
    addend can lie past the symbol's size, below it, or inside an unsized symbol's neighbour). `addend` is an int, a tuple of ints
    (each possible: a reused LO16 whose high half is ambiguous) or None, undetermined: then any target is possible, below the symbol
    too, and the whole candidate data interval [`lo`, `end`) is reached."""
    out = []
    for a, s in table.get(name, ()):
        out.append((a, a + max(s, 1)))
        if addend is None:
            out.append((min(lo, a), max(end, a + 1)))
            continue
        for ad in (addend if isinstance(addend, tuple) else (addend,)):
            if ad:
                t = (a + ad) & 0xFFFFFFFF
                out.append((t, t + 1))
    return out


def _overlaps(sorted_ranges, first, end):
    """True when [first, end) overlaps a range of `sorted_ranges` (a sorted [(first, end)] list, possibly overlapping each other)."""
    import bisect
    i = bisect.bisect_left(sorted_ranges, (end,))
    # ranges are sorted by start; every one starting before `end` may reach into [first, end): the longest-reaching decides, so keep the
    # prefix maxima (built by the caller as the third element)
    return i > 0 and sorted_ranges[i - 1][2] > first


def _range_index(ranges):
    """Sorted [(first, end, running max end)] of `ranges`: with it `_overlaps` is one bisection."""
    out, top = [], 0
    for first, end in sorted(ranges):
        top = max(top, end)
        out.append((first, end, top))
    return out


def select_psyq_only(table, funcs, lo, end, refs):
    """([(name, address, size)] sorted by address, [word address, ...] sorted): the library's own variables of the data between `lo` and
    `end`, from the ELF's symbols `table` ({name: {(address, size)}}), its function names, and the build's references `refs` ([Ref]).

    A candidate is a sized, non-function data symbol with one address, named by a library object and not the heap (the symbol that runs
    to `end`). Storage the game can reach is taken **by address, never by name**: the game's roots are the targets (symbol + addend,
    `_reach_spans`: the symbol's span and the one byte its addend computes, also past the symbol's size or inside the neighbour of an
    unsized symbol; an undetermined addend reaches the whole interval `lo`..`end`, below the symbol too; a tuple of addends reaches each; a reference through a data section symbol
    reaches that section's span from the link map like a symbol's own span, and when the map does not place it, everything: no candidate) of the game objects' references; a data symbol the game reaches (its name is a root or its span overlaps a reached span) reaches the targets of the
    relocations it holds (the data objects' pointer tables, followed until nothing new is reached; a table symbol whose extent is
    unknown, or a relocation with no symbol before it, counts as reached); every definition of every reached name covers its span (a
    symbol without a size covers its first byte), so an alias, also an unsized one in the middle of a variable, protects the variable
    around it. A candidate whose span overlaps reached storage is dropped. A word is masked only when every other symbol touching its
    bytes lies wholly inside the candidates' spans (a variable that starts mid-word or ends mid-word next to game storage leaves that
    word compared). Nothing is stored: the rule runs on the build each time."""
    import bisect
    names, spans, state = set(), [], {"everything": False}

    def reach(r):
        if r.target == SECTION_REF:
            if r.span is None:
                state["everything"] = True
            else:
                spans.extend(_reach_spans({SECTION_REF: (r.span,)}, SECTION_REF, r.addend, lo, end))
            return
        names.add(r.target)
        spans.extend(_reach_spans(table, r.target, r.addend, lo, end))

    for r in refs:
        if r.kind == "game":
            reach(r)
    data_refs = [r for r in refs if r.kind == "data"]
    done = [False] * len(data_refs)
    while not state["everything"]:
        index = _range_index(spans)
        grew = False
        for k, r in enumerate(data_refs):
            if done[k]:
                continue
            if r.src is None or not r.exact or r.src in names or r.src not in table:
                hit = True
            else:
                hit = any(_overlaps(index, a, b) for a, b in _spans_of(table, r.src))
            if hit:
                done[k] = True
                reach(r)
                grew = True
        if not grew:
            break
    if state["everything"]:
        return [], []
    index = _range_index(spans)
    cands = []
    for name in sorted({r.target for r in refs if r.kind == "lib"}):
        found = table.get(name)
        if not found or len(found) != 1 or name in funcs or name in names:
            continue
        addr, size = next(iter(found))
        if size > 0 and lo <= addr and addr + size < end and not _overlaps(index, addr, addr + size):
            cands.append((name, addr, size))
    cands.sort(key=lambda t: (t[1], t[0]))
    # the candidates' spans, merged: what "wholly inside" means for the neighbours of a word
    merged = []
    for _, a, z in cands:
        if merged and a <= merged[-1][1]:
            merged[-1][1] = max(merged[-1][1], a + z)
        else:
            merged.append([a, a + z])
    starts = [m[0] for m in merged]

    def inside(first, last):
        i = bisect.bisect_right(starts, first) - 1
        return i >= 0 and merged[i][1] >= last

    words = sorted({w for _, a, z in cands for w in range(a & ~3, (a + z + 3) & ~3, 4)})
    cand_names = {n for n, _, _ in cands}
    blocked = set()
    for name, defs in table.items():
        if name in cand_names or name.endswith(".NON_MATCHING"):
            continue
        for a, z in defs:
            first, last = a, a + max(z, 1)
            if not (lo <= a < end) or inside(first, last):
                continue
            i, j = bisect.bisect_left(words, first & ~3), bisect.bisect_left(words, last)
            blocked.update(words[i:j])
    return cands, [w for w in words if w not in blocked]


def psyq_only_symbols(elf, objects_dir):
    """[(name, address, size)] of the symbols the rule of `select_psyq_only` finds in the build (`elf`, the objects under
    `objects_dir`); the words they cover are `psyq_only_words`."""
    table, funcs = elf_symbol_table(elf)
    lo, end = data_range(table, elf)
    return select_psyq_only(table, funcs, lo, end, reference_edges(objects_dir))[0]


def psyq_only_words(elf, objects_dir):
    """[word address, ...] sorted: the words `resolve` takes for `generate: psyq-only` (before an explicit entry takes its own)."""
    table, funcs = elf_symbol_table(elf)
    lo, end = data_range(table, elf)
    return select_psyq_only(table, funcs, lo, end, reference_edges(objects_dir))[1]


# --- the resolution ------------------------------------------------------------------------------------------------------

class Resolved:
    """The list resolved to words: `entries` (Entry, [word address, ...] per entry, generated entries last), `runs` (sorted by
    address), the mask text and its SHA-1."""

    def __init__(self, entries):
        self.entries = entries          # [(Entry, [addresses])]
        self.runs = self._runs()
        self.run_lines = [self._line(r) for r in self.runs]
        body = "".join(line + "\n" for line in self.run_lines)
        self.sha1 = hashlib.sha1(body.encode("ascii")).hexdigest()
        self.words = sum(r[1] for r in self.runs)

    def _runs(self):
        """[(addr, nwords, keep, when|None, guard)]: one per word, then adjacent equal ones joined."""
        per_word = []
        for e, addrs in self.entries:
            for a in addrs:
                per_word.append((a, e.keep, e.when, 1 if e.guard else 0))
        per_word.sort()
        runs = []
        for a, keep, when, guard in per_word:
            if runs:
                r = runs[-1]
                if r[0] + 4 * r[1] == a and r[2:] == (keep, when, guard):
                    runs[-1] = (r[0], r[1] + 1, keep, when, guard)
                    continue
            runs.append((a, 1, keep, when, guard))
        return runs

    @staticmethod
    def _line(r):
        addr, n, keep, when, guard = r
        return f"run 0x{addr:08x} {n} 0x{keep:08x} {'*' if when is None else f'0x{when:x}'} {guard}"

    def mask_text(self):
        return (f"rammask 1\nsha1 {self.sha1}\nruns {len(self.runs)} words {self.words}\n"
                + "".join(line + "\n" for line in self.run_lines) + "end\n")

    def applicable_words(self, window):
        """How many words the mask masks at a checkpoint whose stage window word is `window` (the count a side records)."""
        return sum(r[1] for r in self.runs if r[3] is None or r[3] == window)

    def class_counts(self, window, skip_pages=(), owned=()):
        """{class: words} of the words masked at a checkpoint whose stage window word is `window`, outside the pages in `skip_pages`;
        `owned` (sorted merged [(address, nwords)]) are the words of guarded entries a load has written since checkpoint 0: not masked."""
        out = {}
        skip = set(skip_pages)
        own = set()
        for a, n in owned:
            own.update(a + 4 * k for k in range(n))
        for e, addrs in self.entries:
            if e.when is not None and e.when != window:
                continue
            n = sum(1 for a in addrs if (a - RAM_BASE) // 4096 not in skip and not (e.guard and a in own))
            if n:
                out[e.cls] = out.get(e.cls, 0) + n
        return out

    @property
    def has_guard(self):
        """True when some run is guarded (loader-leftover): such a mask needs the ownership record (`owned_text`)."""
        return runs_have_guard(self.runs)

    def owned_applicable(self, window, owned):
        """How many words of `owned` (sorted merged [(address, nwords)]) lie in a guarded run that applies at a checkpoint whose stage
        window word is `window`: the words a side leaves unmasked because a load owns them (the `owned_words` it records)."""
        return owned_applicable(self.runs, window, owned)

    def apply(self, ram, window, base=None, owned=None):
        """The reference application of the mask to `ram` (a bytes-like of the 2 MiB), for tests and offline checks: returns
        (masked copy as a bytearray, masked words, guard violations). `base`, given, is the checkpoint-0 RAM (Redux's guard: the
        masked bits equal what they were there); without it the guard is the PC's (the masked bits are zero). `owned` is the
        ownership record of this checkpoint (sorted merged [(address, nwords)], `owned_text`): a word of a guarded run that a load
        has written since checkpoint 0 is no longer leftover, so it is neither masked, nor counted, nor guarded: it is compared."""
        out = bytearray(ram)
        masked = violations = 0
        own = set()
        for a, n in owned or ():
            own.update(a + 4 * k for k in range(n))
        for addr, n, keep, when, guard in self.runs:
            if when is not None and when != window:
                continue
            for k in range(n):
                if guard and addr + 4 * k in own:
                    continue
                off = addr - RAM_BASE + 4 * k
                w = int.from_bytes(out[off:off + 4], "little")
                drop = ~keep & 0xFFFFFFFF
                if guard:
                    ref = 0 if base is None else int.from_bytes(base[off:off + 4], "little") & drop
                    if w & drop != ref:
                        violations += 1
                out[off:off + 4] = (w & keep).to_bytes(4, "little")
                masked += 1
        return out, masked, violations


def runs_have_guard(runs):
    return any(r[4] for r in runs)


def owned_applicable(runs, window, owned):
    """Words of `owned` that lie in a guarded run of `runs` ((addr, nwords, keep, when|None, guard) tuples) applying at `window`."""
    n = 0
    for addr, count, keep, when, guard in runs:
        if guard and (when is None or when == window):
            n += run_overlap(addr, count, owned)
    return n


def read_mask_runs(text):
    """(sha1, runs) of a mask file's text: `runs` as the tuples a Resolved has, after read_mask_text's checks."""
    sha1 = read_mask_text(text)[0]
    runs = []
    for ln in text.split("\n")[3:-2]:
        f = ln.split()
        runs.append((int(f[1], 16), int(f[2]), int(f[3], 16), None if f[4] == "*" else int(f[4], 16), int(f[5])))
    return sha1, runs


def run_overlap(addr, count, runs):
    """Words of the word run (addr, count) that lie in `runs` (sorted, merged [(address, nwords)])."""
    end, n = addr + 4 * count, 0
    for a, c in runs:
        lo, hi = max(a, addr), min(a + 4 * c, end)
        if hi > lo:
            n += (hi - lo) // 4
    return n


# --- the ownership record ------------------------------------------------------------------------------------------------------
# A guarded (loader-leftover) word is masked only while it still holds LOGO.EXE's residue. The Redux probe watches the guarded ranges
# with Write breakpoints from checkpoint 0 on (CPU stores and DMA both reach them) and records, per checkpoint, the words written since
# checkpoint 0: those words are owned by a load and are compared, not masked, on both sides. The PC reads the record Redux made:
#     ramowned 1
#     mask <40 hex: the mask it belongs to>
#     sha1 <40 hex: SHA-1 of the cp lines below, each followed by a newline>
#     checkpoints <N>
#     cp <n> -                                            (nothing owned at checkpoint n)
#     cp <n> 0x<addr>:<nwords>,0x<addr>:<nwords>,...      (sorted, merged, cumulative since checkpoint 0)
#     end
# Only addresses and counts.

def run_overlap_all(inner, outer):
    """Words of the runs `inner` that lie in the runs `outer` (both sorted merged [(address, nwords)])."""
    return sum(run_overlap(a, n, outer) for a, n in inner)


def merge_runs(runs):
    """Sorted, merged [(address, nwords)] of any iterable of word runs (adjacent and overlapping runs joined)."""
    out = []
    for a, n in sorted(runs):
        if n < 1:
            continue
        if out and a <= out[-1][0] + 4 * out[-1][1]:
            end = max(out[-1][0] + 4 * out[-1][1], a + 4 * n)
            out[-1] = (out[-1][0], (end - out[-1][0]) // 4)
        else:
            out.append((a, n))
    return out


def owned_token(runs):
    """The run list of a `cp` line: `-` or `0x<addr>:<nwords>,...`."""
    return ",".join(f"0x{a:08x}:{n}" for a, n in runs) or "-"


def parse_owned_token(tok, where="the ownership record"):
    """[(address, nwords)] of a `cp` line's run list; a MaskError unless it is `-` or sorted, merged, in-RAM, word-aligned runs."""
    if tok == "-":
        return []
    out, prev_end = [], RAM_BASE
    for part in tok.split(","):
        try:
            a, n = part.split(":")
            addr, count = int(a, 16), int(n)
            if not (a.startswith("0x") and len(a) == 10 and n.isdigit()):
                raise ValueError
        except ValueError:
            raise MaskError(f"{where}: malformed run {part[:40]!r}") from None
        if (addr % 4 or count < 1 or addr < prev_end or addr + 4 * count > RAM_BASE + RAM_SIZE
                or (out and addr == prev_end)):
            raise MaskError(f"{where}: run {part[:40]!r} is out of order, adjacent to the one before, misaligned or outside the RAM")
        out.append((addr, count))
        prev_end = addr + 4 * count
    return out


def owned_lines(per_cp):
    """The `cp` lines of an ownership record for `per_cp` ([runs] indexed by checkpoint number)."""
    return [f"cp {n} {owned_token(merge_runs(runs))}" for n, runs in enumerate(per_cp)]


def owned_sha1(per_cp):
    """The SHA-1 of the cp lines: the identity of an ownership record (two files agree when their runs do)."""
    return hashlib.sha1("".join(ln + "\n" for ln in owned_lines(per_cp)).encode("ascii")).hexdigest()


def owned_text(mask_sha1, per_cp):
    """The ownership file for the mask `mask_sha1` and `per_cp` (the words owned at checkpoints 0, 1, ...)."""
    lines = owned_lines(per_cp)
    return (f"ramowned 1\nmask {mask_sha1}\nsha1 {owned_sha1(per_cp)}\ncheckpoints {len(lines)}\n"
            + "".join(ln + "\n" for ln in lines) + "end\n")


def read_owned_text(text):
    """(sha1, mask sha1, per_cp) of an ownership file, after checking it as the C side does: header, a cp line per checkpoint in order,
    well-formed runs, the count and the SHA-1. A MaskError otherwise."""
    lines = text.split("\n")
    if len(lines) < 6 or lines[-1] != "" or lines[0] != "ramowned 1" or lines[-2] != "end":
        raise MaskError("not a ramowned 1 file (header or `end` line)")
    mask = lines[1][5:] if lines[1].startswith("mask ") else ""
    sha1 = lines[2][5:] if lines[2].startswith("sha1 ") else ""
    parts = lines[3].split()
    hexd = set("0123456789abcdef")
    if (len(mask) != 40 or len(sha1) != 40 or not set(mask + sha1) <= hexd or len(parts) != 2 or parts[0] != "checkpoints"
            or not parts[1].isdigit()):
        raise MaskError("malformed mask, sha1 or checkpoints line")
    cps = lines[4:-2]
    if len(cps) != int(parts[1]) or not cps:
        raise MaskError(f"the header says {parts[1]} checkpoints, the file has {len(cps)}")
    per_cp = []
    for n, ln in enumerate(cps):
        f = ln.split(" ")
        if len(f) != 3 or f[0] != "cp" or f[1] != str(n):
            raise MaskError(f"checkpoint line {n} is not `cp {n} <runs>`: {ln[:60]!r}")
        per_cp.append(parse_owned_token(f[2], f"cp {n}"))
    got = hashlib.sha1("".join(ln + "\n" for ln in cps).encode("ascii")).hexdigest()
    if got != sha1:
        raise MaskError(f"the SHA-1 of the cp lines is {got}, the header says {sha1}")
    return sha1, mask, per_cp


def read_mask_text(text):
    """(sha1, runs, words) of a mask file's text, after checking it: the header, every run line, the counts and the SHA-1 of the run
    lines (the same checks pc_ramhash_set_mask and ramhash_fnv.lua's parse_mask make). A MaskError otherwise."""
    lines = text.split("\n")
    if len(lines) < 5 or lines[-1] != "" or lines[0] != "rammask 1" or lines[-2] != "end":
        raise MaskError("not a rammask 1 file (header or `end` line)")
    sha1 = lines[1][5:] if lines[1].startswith("sha1 ") else ""
    parts = lines[2].split()
    if len(sha1) != 40 or len(parts) != 4 or parts[0] != "runs" or parts[2] != "words" or not parts[1].isdigit() or not parts[3].isdigit():
        raise MaskError("malformed sha1 or runs line")
    nruns, words = int(parts[1]), int(parts[3])
    runs = lines[3:-2]
    if len(runs) != nruns:
        raise MaskError(f"the header says {nruns} runs, the file has {len(runs)}")
    total, prev_end = 0, RAM_BASE
    for ln in runs:
        f = ln.split()
        try:
            if len(f) != 6 or f[0] != "run" or f[5] not in ("0", "1"):
                raise ValueError
            addr, n, keep = int(f[1], 16), int(f[2]), int(f[3], 16)
            if f[4] != "*":
                int(f[4], 16)
        except ValueError:
            raise MaskError(f"malformed run line: {ln[:60]!r}") from None
        if addr % 4 or n < 1 or addr < prev_end or addr + 4 * n > RAM_BASE + RAM_SIZE or not 0 <= keep <= 0xFFFFFFFF:
            raise MaskError(f"run line out of order, misaligned or outside the RAM: {ln[:60]!r}")
        prev_end = addr + 4 * n
        total += n
    if total != words:
        raise MaskError(f"the header says {words} words, the runs hold {total}")
    got = hashlib.sha1("".join(ln + "\n" for ln in runs).encode("ascii")).hexdigest()
    if got != sha1:
        raise MaskError(f"the SHA-1 of the runs is {got}, the header says {sha1}")
    return sha1, nruns, words


def prepare(out_dir, excluded, elf, objects_dir):
    """The mask both sides of a run use: the `words:` list of `excluded` resolved against `elf` / `objects_dir`, written to
    <out_dir>/rammask.txt (published atomically, under build/). Returns (path, Resolved), or (None, None) when the list is empty."""
    entries = load_words(excluded)
    if not entries:
        return None, None
    res = resolve(entries, elf, objects_dir)
    import redux_ramhash as rr
    try:
        dest = rr.checked_destination(Path(out_dir) / "rammask.txt", "the mask file")
        dest.parent.mkdir(parents=True, exist_ok=True)
        rr.publish(dest, res.mask_text(), "the mask file")
    except rr.SetupError as e:
        raise MaskError(str(e)) from e
    except OSError as e:
        raise MaskError(f"{e.filename or out_dir}: {e.strerror or e}") from e
    return dest, res


EMPTY_SHA1 = hashlib.sha1(b"").hexdigest()


def _entry_words(e, symbols):
    """The word addresses of one non-generated entry; `symbols` is the ELF's {name: {(addr, size)}} (or None)."""
    if e.lo is not None:
        if e.stride is None:
            return list(range(e.lo, e.hi + 1, 4))
        return [a + o for a in range(e.lo, e.hi + 1, e.stride) for o in e.offsets]
    if symbols is None:
        raise MaskError(f"words[{e.index}]: symbol {e.symbol} needs the ELF (--elf)")
    found = symbols.get(e.symbol)
    if not found:
        raise MaskError(f"words[{e.index}]: symbol {e.symbol} is not in the ELF")
    if len(found) != 1:
        raise MaskError(f"words[{e.index}]: symbol {e.symbol} is defined at {len(found)} addresses")
    addr, size = next(iter(found))
    if addr % 4:
        raise MaskError(f"words[{e.index}]: symbol {e.symbol} (0x{addr:08X}) is not word-aligned")
    n = e.count if e.count is not None else (size + 3) // 4
    if n < 1:
        raise MaskError(f"words[{e.index}]: symbol {e.symbol} has no size: give `words`")
    if not (RAM_BASE <= addr and addr + 4 * n <= RAM_BASE + RAM_SIZE):
        raise MaskError(f"words[{e.index}]: symbol {e.symbol} is outside the 2 MiB of RAM")
    return [addr + 4 * k for k in range(n)]


def resolve(entries, elf=None, objects_dir=None):
    """Resolved for `entries` (from `load_words`). The ELF is read only when an entry needs it (a symbol, `generate`); an unneeded
    one is not looked at (the synthetic lists of the tests). Overlapping explicit entries are a MaskError."""
    needs_elf = any(e.symbol or e.generate for e in entries)
    symbols = elf_symbol_table(elf)[0] if needs_elf and elf else None
    if needs_elf and symbols is None:
        raise MaskError("the list names symbols or a generated set: the ELF is needed (--elf)")
    taken = {}
    resolved = []
    for e in entries:
        if e.generate:
            continue
        addrs = _entry_words(e, symbols)
        for a in addrs:
            if a in taken:
                raise MaskError(f"words[{e.index}] ({e.label()}) and words[{taken[a].index}] ({taken[a].label()}) both list the word at "
                                f"0x{a:08X}")
            taken[a] = e
        resolved.append((e, addrs))
    for e in entries:
        if not e.generate:
            continue
        if objects_dir is None:
            raise MaskError(f"words[{e.index}]: generate {e.generate} needs the build's objects (--objects)")
        words = []
        for a in psyq_only_words(elf, objects_dir):
            if a not in taken and RAM_BASE <= a < RAM_BASE + RAM_SIZE:
                taken[a] = e
                words.append(a)
        resolved.append((e, sorted(set(words))))
    resolved.sort(key=lambda t: t[0].index)
    return Resolved(resolved)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--excluded", default=str(ROOT / "config" / "pc_ram_excluded.yaml"))
    ap.add_argument("--elf", default=str(ROOT / "build/us/main.elf"))
    ap.add_argument("--objects", default=str(ROOT / "build/us/main"))
    ap.add_argument("--out", metavar="FILE", help="write the mask file to this file (under build/; prepare() writes <dir>/rammask.txt)")
    ap.add_argument("--list", action="store_true", help="print the entries with their word counts")
    ap.add_argument("--psyq-only", action="store_true", help="print the symbols the psyq-only rule finds")
    args = ap.parse_args(argv)
    import redux_ramhash as rr
    try:
        if args.psyq_only:
            table, funcs = elf_symbol_table(args.elf)
            lo, end = data_range(table, args.elf)
            stats = {}
            syms, words = select_psyq_only(table, funcs, lo, end, reference_edges(args.objects, stats))
            for name, addr, size in syms:
                print(f"0x{addr:08X} {size:6d} {name}")
            print(f"psyq-only: {stats['section-placed']} section-symbol reference(s) placed through the link map, {stats['section-unplaced']} not placed")
            print(f"psyq-only: {len(syms)} symbols, {len(words)} words")
            return 0
        entries = load_words(args.excluded)
        res = resolve(entries, args.elf if Path(args.elf).is_file() else None,
                      args.objects if Path(args.objects).is_dir() else None)
        if args.list:
            for e, addrs in res.entries:
                print(f"words[{e.index}] {e.cls:20s} {len(addrs):6d} words  {e.label()}")
        if args.out:
            rr.publish(rr.checked_destination(args.out, "--out"), res.mask_text(), "the mask file")
        print(f"ramhash_mask: {len(res.entries)} entries, {len(res.runs)} runs, {res.words} words, sha1 {res.sha1}")
        return 0
    except (MaskError, rr.SetupError) as e:
        print(f"ramhash_mask: setup error: {e}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    sys.path.insert(0, str(ROOT / "tools" / "pc"))
    sys.exit(main())
