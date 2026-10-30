#!/usr/bin/env python3
"""Relocation targets resolved to what they point at, for tools/diff.py (docs/commands.md, `tools/diff.py`).

asm-differ compares the relocations of two objects by symbol name and addend. That is right for a call to a named
function, and wrong where the same place has two spellings:
  - an array and its elements: our C says `D_8011CA70[1]` (`%lo(D_8011CA70+0x4)`), the original's object says the
    separate symbol `D_8011CA74`;
  - a jump table: the original's object points `%hi/%lo` at `jtbl_80100034` and each branch to a case at a global
    `.L<addr>` label (a PC16 relocation); ours points at `.rodata` and the assembler has already resolved the branch;
  - the table's own words: relocated against `.L<addr>` labels on one side, against `.text` plus an addend on the other.

This module reads the ELF objects' relocations itself, computes each target's place, and rewrites asm-differ's
objdump text (and nothing else) so that equal places read alike:
  - a target in the object (a defined symbol, or a section symbol) is a `('sec', section, offset)`;
  - an undefined symbol is an `('abs', address)` when the linked ELF of the unit (build/<ver>/ovl/<id>.elf, main.elf,
    logo.elf) gives its address, else `('und', name, addend)`, compared by name as before.
Places print as the best name for that place (the exact symbol, else `symbol+0xN` inside a sized one, else
`section+0xN` or a bare address), the same on both sides. A branch that carries a relocation to a label in `.text`
(the original's) becomes the plain resolved branch our assembler emits.

`jump_table_diffs` compares the `.rodata` jump tables a function uses, entry by entry, resolved the same way.
"""
import re
import struct
from pathlib import Path

from elftools.elf.elffile import ELFFile

MARKER = ".NON_MATCHING"
R_MIPS_32, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16, R_MIPS_PC16 = 2, 4, 5, 6, 7, 10
NAMES = {R_MIPS_32: "R_MIPS_32", R_MIPS_26: "R_MIPS_26", R_MIPS_HI16: "R_MIPS_HI16", R_MIPS_LO16: "R_MIPS_LO16",
         R_MIPS_GPREL16: "R_MIPS_GPREL16", R_MIPS_PC16: "R_MIPS_PC16"}
TYPES = {v: k for k, v in NAMES.items()}
MIN_ADDR = 0x80000000  # linked symbols below this (main_ROM_START and friends) are not places in RAM


def _sext32(v):
    v &= 0xFFFFFFFF
    return v - 0x100000000 if v & 0x80000000 else v


def _sext16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


class Obj:
    """The parts of an ELF object the resolution needs: sections, symbols, relocations (in table order)."""

    def __init__(self, path):
        self.path = Path(path)
        with open(path, "rb") as f:
            elf = ELFFile(f)
            self.data = {}
            self.names = {}
            for i, sec in enumerate(elf.iter_sections()):
                self.names[i] = sec.name
                if sec["sh_type"] not in ("SHT_NOBITS", "SHT_REL", "SHT_RELA", "SHT_SYMTAB", "SHT_STRTAB"):
                    self.data[sec.name] = sec.data()
            symtab = elf.get_section_by_name(".symtab")
            self.symbols = []
            for s in (symtab.iter_symbols() if symtab is not None else []):
                shndx = s["st_shndx"]
                self.symbols.append({
                    "name": s.name, "value": s["st_value"], "size": s["st_size"], "type": s["st_info"]["type"],
                    "bind": s["st_info"]["bind"], "shndx": shndx,
                    "section": self.names.get(shndx) if isinstance(shndx, int) else None,
                })
            self.relocs = {}  # section name -> [(offset, type, symbol index)]
            for sec in elf.iter_sections():
                if sec["sh_type"] != "SHT_REL":
                    continue
                target = self.names.get(sec["sh_info"])
                self.relocs[target] = [(r["r_offset"], r["r_info_type"], r["r_info_sym"])
                                       for r in sec.iter_relocations()]
        self.by_offset = {sec: {off: (t, s) for off, t, s in rels} for sec, rels in self.relocs.items()}
        self.index_at = {sec: {off: i for i, (off, _, _) in enumerate(rels)} for sec, rels in self.relocs.items()}

    def word(self, section, off):
        return struct.unpack_from("<I", self.data[section], off)[0]

    def addend(self, section, index):
        """The implicit (REL) addend of relocation `index` of `section`. A HI16 pairs with the next LO16 against the
        same symbol, as the MIPS ABI says, and a LO16 takes the high half of the nearest HI16 before it (several
        LO16 may share one HI16)."""
        off, typ, sym = self.relocs[section][index]
        w = self.word(section, off)
        if typ == R_MIPS_32:
            return _sext32(w)
        if typ == R_MIPS_26:
            # The 26-bit field is the addend A = field << 2 over 28 bits. Against a local symbol (STB_LOCAL, a section
            # symbol: a place inside the object) the linker takes it unsigned and ORs in the PC region, which the
            # symbol's own address already carries; against a global or undefined symbol it is a signed 28-bit
            # addend (`jal target-4`), GNU ld's R_MIPS_26 rule.
            a = (w & 0x3FFFFFF) << 2
            if self.symbols[sym]["bind"] != "STB_LOCAL" and a & 0x8000000:
                a -= 0x10000000
            return a
        if typ == R_MIPS_PC16:
            return (_sext16(w) << 2) + 4  # the branch target is S + (field << 2) + 4
        if typ == R_MIPS_HI16:
            lo = 0
            for o2, t2, s2 in self.relocs[section][index + 1:]:
                if t2 == R_MIPS_LO16 and s2 == sym:
                    lo = _sext16(self.word(section, o2))
                    break
            return _sext32(((w & 0xFFFF) << 16) + lo)
        if typ == R_MIPS_LO16:  # the high half is that of the nearest HI16 before it against the same symbol
            for o2, t2, s2 in reversed(self.relocs[section][:index]):
                if t2 == R_MIPS_HI16 and s2 == sym:
                    return _sext32(((self.word(section, o2) & 0xFFFF) << 16) + _sext16(w))
        return _sext16(w)  # GPREL16, an unpaired LO16

    def target(self, section, index):
        """('sec', section, offset) | ('und', name, addend) | ('abs', value) for relocation `index` of `section`."""
        _, typ, symi = self.relocs[section][index]
        s = self.symbols[symi]
        a = self.addend(section, index)
        if s["shndx"] == "SHN_UNDEF":
            return ("und", s["name"], a)
        if s["shndx"] == "SHN_ABS":
            return ("abs", (s["value"] + a) & 0xFFFFFFFF)
        if s["type"] == "STT_SECTION":
            return ("sec", s["section"], a)
        return ("sec", s["section"], s["value"] + a)

    def defined(self):
        """(section, value, size, name, kind) of the named places: functions, objects and labels."""
        out = []
        for s in self.symbols:
            if (not s["name"] or s["name"].endswith(MARKER) or s["type"] == "STT_SECTION"
                    or not isinstance(s["shndx"], int)):
                continue
            out.append((s["section"], s["value"], s["size"], s["name"], s["type"]))
        return out


def _label(name):
    """A local-looking label (`.L...`, `LM12`, `$L3`): the least wanted name for a place."""
    return name.startswith((".L", "LM", "$", "L_")) or name[:1] == "L" and name[1:].isdigit()


class Names:
    """Best name for a place: {(section or None, value): (size, name)} plus the sorted starts for `inside`."""

    def __init__(self, places):
        best = {}
        for section, value, size, name, kind in places:
            key = (section, value)
            rank = (_label(name), kind not in ("STT_FUNC", "STT_OBJECT"), name.startswith("D_"), len(name), name)
            if key not in best or rank < best[key][0]:
                best[key] = (rank, size, name)
        self.exact = {k: (v[1], v[2]) for k, v in best.items()}
        self.starts = {}
        for (section, value), (size, name) in self.exact.items():
            if size:
                self.starts.setdefault(section, []).append(value)
        for v in self.starts.values():
            v.sort()

    def at(self, section, value):
        hit = self.exact.get((section, value))
        if hit:
            return hit[1]
        import bisect
        starts = self.starts.get(section, [])
        i = bisect.bisect_right(starts, value) - 1
        if i >= 0:
            size, name = self.exact[(section, starts[i])]
            if value < starts[i] + size:
                return f"{name}+{hex(value - starts[i])}"
        if section is None:
            return f"0x{value:08x}"
        return section if not value else f"{section}+{hex(value)}"


ENCODED_RE = re.compile(r"^[A-Za-z]+_([0-9A-F]{8})$")  # splat's default names carry the original address


def linked_names(elf_path, original=None):
    """The places of a linked ELF (the unit's overlay, main or logo) whose address is the ORIGINAL layout's, not merely
    where this build happened to put them. A function of an unfinished (differently sized) object moves everything linked
    after it, and an overlay links main's symbols at main's *current* addresses (build/<ver>/main.symbols.ld), so an
    address read from the build is the original's only when something else says so:
      - a symbol named for its address (`func_80101918`, `D_8011CA74`) must sit at that address, whatever kind of
        symbol the ELF makes it (a computed absolute alias of a moved symbol is not at its name's address);
      - any other symbol is trusted only if it is absolute (or a data object: a renamed global whose interior
        references the target spells with the encoded names of its parts) and `original` (the project's own symbol definitions: the
        splat symbol files and the undefined-symbol scripts splat wrote from the original, as {name: address}) gives
        the very address the ELF has.
    The rest stay unresolved and are compared by name. Returns the list of (None, address, size, name, type)."""
    original = original or {}
    places = []
    with open(elf_path, "rb") as f:
        symtab = ELFFile(f).get_section_by_name(".symtab")
        for s in (symtab.iter_symbols() if symtab is not None else []):
            if (not s.name or s.name.endswith(MARKER) or s["st_shndx"] == "SHN_UNDEF"
                    or s["st_info"]["type"] == "STT_SECTION" or s["st_value"] < MIN_ADDR):
                continue
            enc = ENCODED_RE.match(s.name)
            if enc:
                ok = int(enc.group(1), 16) == s["st_value"]
            else:
                ok = ((s["st_shndx"] == "SHN_ABS" or s["st_info"]["type"] == "STT_OBJECT")
                      and original.get(s.name) == s["st_value"])
            if ok:
                places.append((None, s["st_value"], s["st_size"], s.name, s["st_info"]["type"]))
    return places


class Resolver:
    """Places for the relocations of the two objects of one comparison. `linked` is the `linked_names` list or
    None (undefined symbols then stay `('und', name, addend)`, compared by name).

    `text(place)` is the token asm-differ compares. It is an injective encoding of the whole typed place (see `token`), in
    a format asm-differ has no forgiveness for: no ".", no "@", no "%", nothing but [A-Za-z0-9_]. (asm-differ treats a
    mismatching field as the same symbol when it contains a "." or is an MWCC `@<number>[+0xN]`, as long as the
    renaming is consistent; either would excuse exactly the differences this module exists to find.)"""

    def __init__(self, built, expected, linked=None):
        self.objs = {"built": built, "expected": expected}
        self.addr_by_name = {}
        self.abs_names = Names(linked or [])
        for section, value, size, name, kind in linked or []:
            self.addr_by_name.setdefault(name, value)
        self.sec_names = Names(built.defined() + expected.defined())

    def place(self, side, section, index):
        t = self.objs[side].target(section, index)
        if t[0] == "und" and t[1] in self.addr_by_name:
            return ("abs", (self.addr_by_name[t[1]] + t[2]) & 0xFFFFFFFF)
        return t

    def display(self, place):
        """The place's best name, for people (not unique)."""
        if place[0] == "sec":
            return self.sec_names.at(place[1], place[2])
        if place[0] == "abs":
            return self.abs_names.at(None, place[1])
        _, name, a = place
        return name + (f"+{hex(a)}" if a > 0 else hex(a) if a < 0 else "")

    def text(self, place):
        """The place as one word (no spaces): what asm-differ shows in place of the symbol. The best name leads, for
        reading, then the place's `token` follows; the name is a function of the place, so two places share a word only
        if they share the token."""
        return friendly(self.display(place)) + SEP + token(place)


SEP = "QQ"  # never inside an escaped string (see `escape`), so the first one in a word ends the friendly name


def escape(s):
    """`s` over [A-Za-z0-9_] only, reversibly: every other byte, and "Q" itself, is Q + two upper-case hex digits. No
    escaped string contains "QQ" (a Q is always followed by a hex digit), and no two strings escape alike."""
    return "".join(chr(b) if b < 0x80 and (chr(b).isalnum() or b == 0x5F) and b != 0x51 else f"Q{b:02X}"
                   for b in s.encode("utf-8", "surrogateescape"))


def number(v):
    """An integer as hex over [0-9a-fn]: negative values lead with n."""
    return f"{v:x}" if v >= 0 else f"n{-v:x}"


def token(place):
    """An injective word for a typed place: ('sec', section, offset), ('abs', address) or ('und', name, addend). The kind
    letter, then the parts separated by SEP, strings escaped, numbers in hex: no two places have the same token, and the
    token has only [A-Za-z0-9_]."""
    kind = place[0]
    if kind == "sec":
        return SEP.join(("s", escape(place[1]), number(place[2])))
    if kind == "abs":
        return SEP.join(("a", number(place[1])))
    return SEP.join(("u", escape(place[1]), number(place[2])))


def friendly(display):
    """The display name over [A-Za-z0-9_] (anything else, and Q, read as _): a prefix for people, not part of the key."""
    return re.sub(r"[^A-PR-Za-z0-9_]", "_", display)


# --- rewriting asm-differ's objdump text ------------------------------------------------------------------

INSN_RE = re.compile(r"^(\s*)([0-9a-f]+):(\t[0-9a-f]+ ?\t)([^\t]+)(?:\t(.*))?$")
RELOC_RE = re.compile(r"^\s+([0-9a-f]+):\s+(R_MIPS_\w+)\s+(\S+)\s*$")
LAST_IMM_RE = re.compile(r"(-?(?:0x[0-9a-f]+|\d+))(\([^)]*\))?$")
BRANCH_RE = re.compile(r"[0-9a-f]+ <[^>]*>$")


def rewrite_dump(dump, side, resolver, section=".text"):
    """`dump` (objdump -drz of one function of the `side` object) with each relocation the module resolves rewritten:
    HI16/LO16/GPREL16/26 name the place's best name and carry no immediate (so asm-differ adds no addend); a PC16
    relocation, or a `j` (R_MIPS_26), to a place in this section becomes the plain branch to the offset."""
    obj = resolver.objs[side]
    index = {off: i for i, (off, _, _) in enumerate(obj.relocs.get(section, []))}
    lines = dump.split("\n")
    out = []
    i = 0
    while i < len(lines):
        m = INSN_RE.match(lines[i])
        if not m:
            out.append(lines[i])
            i += 1
            continue
        off = int(m.group(2), 16)
        j = i + 1
        rows = []
        while j < len(lines) and RELOC_RE.match(lines[j]):
            rows.append(lines[j])
            j += 1
        mnem, args = m.group(4), m.group(5) or ""
        kept = []
        for row in rows:
            rm = RELOC_RE.match(row)
            typ = TYPES.get(rm.group(2))
            k = index.get(int(rm.group(1), 16))
            if k is None or typ is None or obj.relocs[section][k][1] != typ or int(rm.group(1), 16) != off:
                kept.append(row)
                continue
            place = resolver.place(side, section, k)
            if typ == R_MIPS_PC16:
                if place[0] == "sec" and place[1] == section and BRANCH_RE.search(args):
                    args = BRANCH_RE.sub(f"{place[2]:x} <{resolver.text(place)}>", args)
                    continue  # the relocation is gone
                kept.append(row)
            elif (typ in (R_MIPS_HI16, R_MIPS_LO16) and side == "expected" and place[0] == "abs"
                  and off not in resolver.objs["built"].by_offset.get(section, {}) and LAST_IMM_RE.search(args)):
                # our code holds the address as a literal (a memmap.h constant), the original's object names it:
                # the same address, shown as the literal ours is
                t = place[1] & 0xFFFFFFFF
                imm = hex(((t + 0x8000) >> 16) & 0xFFFF) if typ == R_MIPS_HI16 else str(_sext16(t))
                am = LAST_IMM_RE.search(args)
                args = args[:am.start(1)] + imm + args[am.end(1):]
            elif typ in (R_MIPS_HI16, R_MIPS_LO16, R_MIPS_GPREL16):
                am = LAST_IMM_RE.search(args)
                if am:
                    args = args[:am.start(1)] + "0" + args[am.end(1):]
                kept.append(row[:rm.start(3)] + resolver.text(place))
            elif typ == R_MIPS_26 and mnem == "j" and place[0] == "sec" and place[1] == section and BRANCH_RE.search(args):
                args = BRANCH_RE.sub(f"{place[2]:x} <{resolver.text(place)}>", args)  # a jump inside the section
            elif typ == R_MIPS_26 and place[0] in ("abs", "sec"):
                args = BRANCH_RE.sub("0", args)  # the place is in the symbol: no address in the instruction
                kept.append(row[:rm.start(3)] + resolver.text(place))
            else:
                kept.append(row)
        out.append(f"{m.group(1)}{m.group(2)}:{m.group(3)}{mnem}" + (f"\t{args}" if m.group(5) is not None else ""))
        out.extend(kept)
        i = j
    return "\n".join(out)


# --- jump tables -------------------------------------------------------------------------------------------

def _tables(obj, section=".rodata"):
    """{start: (name, size)} of the jump tables (`jtbl_*` objects with a size) an object defines."""
    return {value: (name, size) for sec, value, size, name, _ in obj.defined()
            if sec == section and name.startswith("jtbl_") and size}


def _entry(resolver, side, section, off):
    """('lit', word) for a plain word, else the resolved place of the relocation on it; ('missing',) if the object has no
    such section or it ends before the word."""
    obj = resolver.objs[side]
    data = obj.data.get(section)
    if data is None or off + 4 > len(data):
        return ("missing",)
    k = obj.index_at.get(section, {}).get(off)
    if k is None:
        return ("lit", obj.word(section, off))
    return resolver.place(side, section, k)


def _entry_text(resolver, e):
    if e[0] == "missing":
        return "missing (the table ends before this entry)"
    if e[0] == "lit":
        return f"0x{e[1]:08x}"
    return resolver.display(e) + (f" ({e[1]}+{hex(e[2])})" if e[0] == "sec" else "")


def jump_table_diffs(resolver, func_range, text=".text", section=".rodata"):
    """Lines (one per differing fact) for the `.rodata` jump tables the function at `func_range` = {side: (start, size)}
    uses: tables are those the function's HI16/LO16 relocations point into (in either object). Compared entry by entry
    by resolved place; a table of a different size, or one side's table missing, is a difference."""
    refs = set()
    for side, (start, size) in func_range.items():
        obj = resolver.objs[side]
        for k, (off, typ, _) in enumerate(obj.relocs.get(text, [])):
            if start <= off < start + size and typ in (R_MIPS_HI16, R_MIPS_LO16):
                place = resolver.place(side, text, k)
                if place[0] == "sec" and place[1] == section:
                    refs.add(place[2])
    tables = {side: _tables(resolver.objs[side], section) for side in resolver.objs}
    starts = sorted({s for t in tables.values() for s in t})
    lines = []
    done = set()
    for ref in sorted(refs):
        # the table the reference falls into (a reference past the start is an element: also this table)
        hit = [s for s in starts if any(s <= ref < s + t[s][1] for t in tables.values() if s in t)]
        if not hit or hit[0] in done:
            continue
        start = hit[0]
        done.add(start)
        have = {side: t.get(start) for side, t in tables.items()}
        name = (have["expected"] or have["built"])[0]
        if have["built"] and have["expected"] and have["built"][1] != have["expected"][1]:
            lines.append(f"jump table {name}: size built {have['built'][1]} bytes, expected {have['expected'][1]} bytes")
            continue
        # a side without the table's symbol (our C names only some tables) is compared over the other's extent
        size = (have["expected"] or have["built"])[1]
        for i in range(size // 4):
            b = _entry(resolver, "built", section, start + 4 * i)
            e = _entry(resolver, "expected", section, start + 4 * i)
            if b != e:
                lines.append(f"jump table {name}[{i}]: built {_entry_text(resolver, b)}, "
                             f"expected {_entry_text(resolver, e)}")
    return lines
