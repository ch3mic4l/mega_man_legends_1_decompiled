"""cc1 identity of the portable forms (docs/PLAN.md section 2.7, conventions C1 and C6; docs/pc-port.md, "Matching
safety"): on the PS1 build, `PS1_P`/`PS1_A` and the libgpu link macros must compile, through the project's real PS1
pipeline (`configure.cc_stages`: cpp, cc1, maspsx, as), to the same `.text` and relocations as the forms m2c writes
(a pointer-typed field, a plain cast, `& 0xFFFFFF` / `& 0xFF000000` link math). A later edit of include/ps1ptr.h or
include/psyq/libgpu.h that changes PS1 codegen fails here, in seconds, before `make check`.

Each pair is two spellings of one function (the same name and signature, `A` through the header macros, `B` as
written without them). All the A spellings go into one C file and all the B spellings into another, which are
compiled once per compiler setting (main -G32, overlays and LOGO -G0, and the loader file's own -G0 when it is not
the same settings): a handful of compiles in all. The two objects are compared per function, byte for byte, read from
the ELF files directly (`Elf`, `functions`): the bytes the symbol covers, the symbol size, the relocations in it
(offset in the function, type, symbol), the bytes no function covers, and every allocated data section (bytes or size,
relocations). Nothing is normalised and no disassembler text is compared (it is only shown in a failure message).
Controls: `CONTROL` is deliberately different and must be reported; the `test_the_comparator_*` tests assemble
small objects to prove zero padding moved between functions, a size change alone and a changed relocation symbol are
each reported.

The snippets are synthetic C written for this test; no game code, assembly or bytes. They live under tests/, outside
the scope of `make pc-check`'s literal lint (it reads `src/**/*.c` and `include/**/*.h`), which is why the open-coded
masks may appear here.

To cover a new macro: add a `Pair` to PAIRS, with the function named `f_<name>`, the same prototype on both sides and
the pre-header form as B, and every type or extern it needs inside both texts (a name used by two pairs would clash:
suffix it with the pair's name)."""
import re
import shutil
import struct
import subprocess
import sys
from collections import namedtuple
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))
sys.path.insert(0, str(ROOT))
import configure  # noqa: E402
import gprobe  # noqa: E402

OBJDUMP = "mipsel-linux-gnu-objdump"
pytestmark = pytest.mark.skipif(
    not all((ROOT / p).exists() for p in ("bin/gcc-2.7.2-psx/cc1", "tools/maspsx/maspsx.py", ".venv/bin/python"))
    or any(shutil.which(f"mipsel-linux-gnu-{t}") is None for t in ("cpp", "as", "objdump")),
    reason="needs cc1 (make tools), the maspsx submodule, the venv and the mipsel binutils")

Pair = namedtuple("Pair", "name a b")

PRELUDE = '#include "common.h"\n#include "ps1ptr.h"\n#include "psyq/libgpu.h"\n'

# --- C1: a stored address as u32 followed with PS1_P / turned back with PS1_A -------------------------------------

P_PAIRS = [
    Pair("p_field",  # a chain link stored as a u32 field
         "typedef struct { u32 next; s32 v; } NodeA;\n"
         "s32 f_p_field(NodeA *n) { return PS1_P(NodeA, n->next)->v; }\n",
         "typedef struct NodeB { struct NodeB *next; s32 v; } NodeB;\n"
         "s32 f_p_field(NodeB *n) { return n->next->v; }\n"),
    Pair("p_cast",  # an address table in data, one hop
         "extern u32 tbl_p_cast[];\n"
         "s32 f_p_cast(s32 i) { return *PS1_P(s32, tbl_p_cast[i]); }\n",
         "extern s32 *tbl_p_cast[];\n"
         "s32 f_p_cast(s32 i) { return *tbl_p_cast[i]; }\n"),
    Pair("p_walk",  # a loop that follows a chain
         "typedef struct { u32 next; s32 v; } WalkA;\n"
         "s32 f_p_walk(u32 head) {\n"
         "    s32 sum = 0;\n"
         "    while (head != 0) {\n"
         "        WalkA *n = PS1_P(WalkA, head);\n"
         "        sum += n->v;\n"
         "        head = n->next;\n"
         "    }\n"
         "    return sum;\n"
         "}\n",
         "typedef struct WalkB { struct WalkB *next; s32 v; } WalkB;\n"
         "s32 f_p_walk(u32 head) {\n"
         "    s32 sum = 0;\n"
         "    WalkB *n = (WalkB *)head;\n"
         "    while (n != 0) {\n"
         "        sum += n->v;\n"
         "        n = n->next;\n"
         "    }\n"
         "    return sum;\n"
         "}\n"),
    Pair("p_two_level",  # the loader's shape: a table of addresses of tables of addresses of records
         "extern u32 sel_p_two_level[];\n"
         "extern u32 recs_p_two_level[];\n"
         "u32 f_p_two_level(u32 id) {\n"
         "    u32 *p = PS1_P(u32, sel_p_two_level[id >> 28]);\n"
         "    u32 *r = PS1_P(u32, PS1_P(u32, recs_p_two_level[id >> 28])[(id << 4) >> 20]);\n"
         "    return p[(id << 4) >> 20] + r[(id & 0xFFFF) * 2];\n"
         "}\n",
         "extern u32 *sel_p_two_level[];\n"
         "extern u32 **recs_p_two_level[];\n"
         "u32 f_p_two_level(u32 id) {\n"
         "    u32 *p = sel_p_two_level[id >> 28];\n"
         "    u32 *r = recs_p_two_level[id >> 28][(id << 4) >> 20];\n"
         "    return p[(id << 4) >> 20] + r[(id & 0xFFFF) * 2];\n"
         "}\n"),
    Pair("p_cursor",  # a read cursor advanced in a loop, kept as an address
         "extern u32 cur_p_cursor;\n"
         "extern u8 src_p_cursor[];\n"
         "void f_p_cursor(s32 n) {\n"
         "    u8 *s = src_p_cursor;\n"
         "    for (; n != 0; n--) {\n"
         "        *PS1_P(u8, cur_p_cursor) = *s++;\n"
         "        cur_p_cursor += 1;\n"
         "    }\n"
         "}\n",
         "extern u8 *cur_p_cursor;\n"
         "extern u8 src_p_cursor[];\n"
         "void f_p_cursor(s32 n) {\n"
         "    u8 *s = src_p_cursor;\n"
         "    for (; n != 0; n--) {\n"
         "        *cur_p_cursor = *s++;\n"
         "        cur_p_cursor += 1;\n"
         "    }\n"
         "}\n"),
    Pair("a_store",  # PS1_A: the address of a table element stored into a slot
         "extern u32 slot_a_store[];\n"
         "extern s32 tab_a_store[];\n"
         "void f_a_store(s32 i) { slot_a_store[0] = PS1_A(&tab_a_store[i]); }\n",
         "extern s32 *slot_a_store[];\n"
         "extern s32 tab_a_store[];\n"
         "void f_a_store(s32 i) { slot_a_store[0] = &tab_a_store[i]; }\n"),
    Pair("a_ptr_to_u32",  # PS1_A against the plain (u32) cast
         "u32 f_a_ptr_to_u32(void *p) { return PS1_A(p); }\n",
         "u32 f_a_ptr_to_u32(void *p) { return (u32)p; }\n"),
]

# --- C6: the libgpu link macros ----------------------------------------------------------------------------------
# Each macro is compared with two hand-written spellings (neither uses the header):
#   classic  the Psy-Q expansion, a P_TAG bitfield access: this is what the macros are, so it must always be identical
#            (it catches a cast, a parenthesis or an operand order that a macro edit changes);
#   mask     the form m2c writes for a tag word: `(w & 0xFF000000) | (v & 0xFFFFFF)`. cc1 compiles some of these to the
#            same code and others not (a byte store against a read-modify-write, the order two constants are loaded
#            in): MASK_SAME are identical and asserted so, MASK_DIFFERS are known to differ and asserted so, which
#            pins the finding in docs/pc-port.md: a decompiled function written with masks is converted to the macro
#            only when `tools/diff.py` says MATCH, never by search and replace.

def fn(ret, name, params, body):
    return f"{ret} f_{name}({params}) {{ {body} }}\n"


# (name, return type, parameters, macro body, classic body, mask body)
LINK = [
    ("getaddr", "u32", "void *p", "return getaddr(p);",
     "return (u32)(((P_TAG *)(p))->addr);",
     "return *(u32 *)p & 0xFFFFFF;"),
    ("setaddr", "void", "void *p, u32 a", "setaddr(p, a);",
     "((P_TAG *)(p))->addr = (u32)(a);",
     "*(u32 *)p = (*(u32 *)p & 0xFF000000) | (a & 0xFFFFFF);"),
    ("getlen", "u32", "void *p", "return getlen(p);",
     "return (u8)(((P_TAG *)(p))->len);",
     "return (u8)(*(u32 *)p >> 24);"),
    ("setlen", "void", "void *p, u32 n", "setlen(p, n);",
     "((P_TAG *)(p))->len = (u32)(n);",
     "*(u32 *)p = (*(u32 *)p & 0xFFFFFF) | (n << 24);"),
    ("getcode", "u32", "void *p", "return getcode(p);",
     "return ((u8 *)(p))[7];",
     "return *((u8 *)p + 7);"),
    ("setcode", "void", "void *p, u32 c", "setcode(p, c);",
     "((u8 *)(p))[7] = (u8)(c);",
     "*((u8 *)p + 7) = (u8)c;"),
    ("isendprim", "s32", "void *p", "return isendprim(p);",
     "return (u32)(((P_TAG *)(p))->addr) == 0xFFFFFF;",
     "return (*(u32 *)p & 0xFFFFFF) == 0xFFFFFF;"),
    ("termPrim", "void", "void *p", "termPrim(p);",
     "((P_TAG *)(p))->addr = (u32)(0xFFFFFF);",
     "*(u32 *)p = (*(u32 *)p & 0xFF000000) | 0xFFFFFF;"),
    ("nextPrim", "void *", "void *p", "return nextPrim(p);",
     "return (void *)((u32)(((P_TAG *)(p))->addr) | 0x80000000);",
     "return (void *)((*(u32 *)p & 0xFFFFFF) | 0x80000000);"),
    ("addPrim", "void", "void *ot, void *p", "addPrim(ot, p);",
     "((P_TAG *)(p))->addr = (u32)(((P_TAG *)(ot))->addr), ((P_TAG *)(ot))->addr = (u32)(p);",
     "*(u32 *)p = (*(u32 *)p & 0xFF000000) | (*(u32 *)ot & 0xFFFFFF);"
     " *(u32 *)ot = (*(u32 *)ot & 0xFF000000) | ((u32)p & 0xFFFFFF);"),
    ("addPrims", "void", "void *ot, void *p0, void *p1", "addPrims(ot, p0, p1);",
     "((P_TAG *)(p1))->addr = (u32)(((P_TAG *)(ot))->addr), ((P_TAG *)(ot))->addr = (u32)(p0);",
     "*(u32 *)p1 = (*(u32 *)p1 & 0xFF000000) | (*(u32 *)ot & 0xFFFFFF);"
     " *(u32 *)ot = (*(u32 *)ot & 0xFF000000) | ((u32)p0 & 0xFFFFFF);"),
    ("catPrim", "void", "void *p0, void *p1", "catPrim(p0, p1);",
     "((P_TAG *)(p0))->addr = (u32)(p1);",
     "*(u32 *)p0 = (*(u32 *)p0 & 0xFF000000) | ((u32)p1 & 0xFFFFFF);"),
    # a link into an ordering table that is a member of a struct reached through an address (the shape of real code)
    ("addPrim_into_member", "void", "void *p",
     "EnvA *e = PS1_P(EnvA, env_addPrim_into_member[0]); addPrim(&e->ot, p);",
     "EnvA *e = PS1_P(EnvA, env_addPrim_into_member[0]);"
     " ((P_TAG *)(p))->addr = (u32)(((P_TAG *)(&e->ot))->addr), ((P_TAG *)(&e->ot))->addr = (u32)(p);",
     "u8 *e = (u8 *)env_addPrim_into_member[0];"
     " *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*(u32 *)(e + 0x78) & 0xFFFFFF);"
     " *(u32 *)(e + 0x78) = (*(u32 *)(e + 0x78) & 0xFF000000) | ((u32)p & 0xFFFFFF);"),
    # the walker's loop: follow the links to the end marker
    ("walk_ot", "s32", "void *p",
     "s32 n = 0; while (!isendprim(p)) { p = nextPrim(p); n++; } return n;",
     "s32 n = 0; while ((u32)(((P_TAG *)(p))->addr) != 0xFFFFFF)"
     " { p = (void *)((u32)(((P_TAG *)(p))->addr) | 0x80000000); n++; } return n;",
     "s32 n = 0; while ((*(u32 *)p & 0xFFFFFF) != 0xFFFFFF)"
     " { p = (void *)((*(u32 *)p & 0xFFFFFF) | 0x80000000); n++; } return n;"),
]

MEMBER_TYPES = "typedef struct { u8 pad[0x78]; P_TAG ot; } EnvA;\nextern u32 env_addPrim_into_member[];\n"


def link_pairs(which, names=None):
    col = {"classic": 4, "mask": 5}[which]
    out = []
    for row in LINK:
        if names is not None and row[0] not in names:
            continue
        pre = MEMBER_TYPES if row[0] == "addPrim_into_member" else ""
        name = f"{which}_{row[0]}"
        out.append(Pair(name, pre + fn(row[1], name, row[2], row[3]), pre + fn(row[1], name, row[2], row[col])))
    return out


# the masks that cc1 compiles to the same code as the macro, and those it does not (measured; see the header comment)
MASK_DIFFERS = {"setlen", "termPrim", "addPrim", "addPrims", "addPrim_into_member"}
CLASSIC = link_pairs("classic")
MASK_SAME = link_pairs("mask", {r[0] for r in LINK} - MASK_DIFFERS)
MASK_DIFFERENT = link_pairs("mask", MASK_DIFFERS)

# the control: addPrim against the same two steps in the other order. It must NOT compile the same.
CONTROL = Pair("control",
               "void f_control(void *ot, void *p) { addPrim(ot, p); }\n",
               "void f_control(void *ot, void *p) {\n"
               "    *(u32 *)ot = (*(u32 *)ot & 0xFF000000) | ((u32)p & 0xFFFFFF);\n"
               "    *(u32 *)p = (*(u32 *)p & 0xFF000000) | (*(u32 *)ot & 0xFFFFFF);\n"
               "}\n")

PAIRS = P_PAIRS + CLASSIC + MASK_SAME
LOADER = "src/main/game_80017618.c"


def settings():
    """[(label, comp, g)] of the distinct compiler settings the main game, the overlays, LOGO and the loader file build
    with (`configure.unit_compiler`: a file's own -G is resolved there, never read off the unit). Settings whose
    pipeline is the same are one entry with the labels joined: compiling them twice would prove nothing."""
    compilers = configure.load_yaml("config/compilers.yaml")
    found = [("main -G32", configure.unit_compiler(compilers, "main")),
             ("overlays -G0", configure.unit_compiler(compilers, "overlays")),
             ("LOGO -G0", configure.unit_compiler(compilers, "logo")),
             ("loader file -G0", configure.unit_compiler(compilers, "main", LOADER))]
    out = {}
    for label, comp in found:
        g = comp["g"]
        key = repr(configure.cc_stages(comp, g))
        out.setdefault(key, ([], comp, g))[0].append(label)
    return [(" = ".join(labels), comp, g) for labels, comp, g in out.values()]


SETTINGS = settings()


def side(pairs, which):
    return PRELUDE + "".join(getattr(p, which) for p in pairs)


def compile_side(tmp_path, label, comp, g, pairs, which):
    src = tmp_path / f"{which}.c"
    src.write_text(side(pairs, which))
    obj = tmp_path / f"{which}.o"
    gprobe.compile_c(ROOT, src, comp, g, obj)
    return obj


class Elf:
    """The little the comparison needs of a MIPS ELF32 relocatable object (little endian, REL relocations), read directly
    from the file: section bytes, the symbol table (name, value, size, section) and the relocations per section. No
    disassembler is in the way: `objdump -d` hides zero runs as `...` and has no symbol sizes, so the identity check is
    made on the bytes, the sizes and the relocation records themselves."""

    def __init__(self, path):
        d = Path(path).read_bytes()
        assert d[:4] == b"\x7fELF" and d[4] == 1 and d[5] == 1, "not a little-endian ELF32 object"
        shoff, shentsize, shnum, shstrndx = struct.unpack_from("<I", d, 0x20)[0], *struct.unpack_from("<HHH", d, 0x2E)
        raw = [struct.unpack_from("<IIIIIIIIII", d, shoff + i * shentsize) for i in range(shnum)]

        def cstr(off):
            return d[off:d.index(b"\0", off)].decode()

        stroff = raw[shstrndx][4]
        self.sections = []  # (name, type, flags, bytes or None for NOBITS, size, link, info)
        for name, typ, flags, _addr, off, size, link, info, _align, _entsize in raw:
            body = None if typ == 8 else d[off:off + size]
            self.sections.append((cstr(stroff + name), typ, flags, body, size, link, info))
        self.symbols = []  # (name, value, size, type, section index)
        for _name, typ, _f, body, _size, link, _info in self.sections:
            if typ != 2:
                continue
            strtab = self.sections[link][3]
            for i in range(0, len(body), 16):
                n, value, size, info, _other, shndx = struct.unpack_from("<IIIBBH", body, i)
                nm = strtab[n:strtab.index(b"\0", n)].decode()
                self.symbols.append((nm, value, size, info & 0xF, shndx))
        self.relocs = {}  # target section name -> [(offset, type, symbol name)] in file order
        for name, typ, _f, body, _size, link, info in self.sections:
            assert typ != 4, "RELA relocations: the comparison reads REL only"
            if typ != 9:
                continue
            out = []
            for i in range(0, len(body), 8):
                off, rinfo = struct.unpack_from("<II", body, i)
                sym = self.symbols[rinfo >> 8]
                out.append((off, rinfo & 0xFF, self.sections[sym[4]][0] if sym[3] == 3 else sym[0]))
            self.relocs[self.sections[info][0]] = out

    def section(self, name):
        for i, sec in enumerate(self.sections):
            if sec[0] == name:
                return i, sec
        return None, None


def functions(obj):
    """{unit: (bytes, size, relocations)} for each function of the object's .text (an `f_*` symbol, or any symbol of type
    FUNC with a size), compared whole: the bytes the symbol covers (value + size within the section), the size the symbol
    states, and the relocations that fall in it (offset relative to the unit, type, symbol). Bytes of .text that no
    function symbol covers are a unit of their own ("<gap after f>") and keep their relocations the same way (offset
    relative to the gap), so a helper under another name is still compared; overlapping symbols are an error. Each
    allocated data section follows as ("<section> ...": bytes or size if NOBITS, relocations). Every relocation of
    .text and of the allocated sections lands in exactly one unit, asserted; the relocations of a non-allocated section
    (.pdr and the like: debug and procedure tables the PS1 link scripts discard) are not part of the code or data
    and are the only ones left out. Nothing is normalised: the assembler resolves branches inside a section, so no label
    name reaches the bytes, and a relocation's symbol is compared by name."""
    elf = Elf(obj)
    ti, text = elf.section(".text")
    out = {}
    if text is not None:
        body, relocs = text[3], elf.relocs.get(".text", [])
        funcs = sorted((v, sz, n) for n, v, sz, t, sh in elf.symbols if sh == ti and (n.startswith("f_") or (t == 2 and sz)))
        spans, pos, prev = [], 0, "<start>"  # (name, start, end): contiguous, covering the whole section
        for value, size, name in funcs:
            assert value >= pos, f"{name} overlaps the function before it"
            if value > pos:
                spans.append((f"<gap after {prev}>", pos, value))
            spans.append((name, value, value + size))
            pos, prev = value + size, name
        if pos < len(body):
            spans.append((f"<gap after {prev}>", pos, len(body)))
        assert len({n for n, _, _ in spans}) == len(spans), "two units with one name"
        assigned = 0
        for name, start, end in spans:
            rel = tuple((o - start, t, s) for o, t, s in relocs if start <= o < end)
            assert all(o - start + 4 <= end - start for o, _t, _s in relocs if start <= o < end), f"{name}: a relocation crosses its end"
            assigned += len(rel)
            out[name] = (body[start:end], end - start, rel)
        assert assigned == len(relocs), f"{len(relocs) - assigned} .text relocations in no unit"
        assert sum(len(v[0]) for v in out.values()) == len(body)
    for name, typ, flags, body, size, _link, _info in elf.sections:
        if name != ".text" and flags & 2:  # SHF_ALLOC: the data, pools and bss of the snippets
            rel = tuple(elf.relocs.get(name, []))
            assert all(0 <= o and o + 4 <= size for o, _t, _s in rel), f"{name}: a relocation outside the section"
            out[f"<section {name}>"] = (body if body is not None else b"", size, rel)
    allocated = {sec[0] for sec in elf.sections if sec[2] & 2}
    assert ".text" in allocated or text is None
    for target, rel in elf.relocs.items():
        assert target in allocated or not (elf.section(target)[1][2] & 2), f"{target}: relocations of an allocated section left out"
    return out


def listing(obj, name):
    """The readable form for a failure message only (never compared): `objdump -d -r -z` of one function, or of the whole
    object for a section or gap unit."""
    if name.startswith("<"):
        return f"({name}: see the bytes)"
    r = subprocess.run([OBJDUMP, "-d", "-r", "-z", f"--disassemble={name}", "-j", ".text", str(obj)],
                       capture_output=True, text=True, check=True)
    return "\n".join(l for l in r.stdout.splitlines() if l.strip())[:3000]


def describe(unit):
    code, size, relocs = unit
    return f"size {size}, bytes {code.hex(' ', 4)}, relocations {list(relocs)}"


def diff_objects(a, b):
    """[(unit, a, b)] of the units (functions, gaps, data sections) whose bytes, size or relocations differ, or that
    only one object has."""
    fa, fb = functions(a), functions(b)
    bad = []
    for n in sorted(set(fa) | set(fb)):
        if fa.get(n) != fb.get(n):
            bad.append((n, listing(a, n) + "\n  " + (describe(fa[n]) if n in fa else "missing"),
                        listing(b, n) + "\n  " + (describe(fb[n]) if n in fb else "missing")))
    return bad


def compare(tmp_path, label, comp, g, pairs):
    """[(unit, a, b)] of the pairs whose A and B objects differ in the bytes, size or relocations of a function (or in
    a data section)."""
    a = compile_side(tmp_path, label, comp, g, pairs, "a")
    b = compile_side(tmp_path, label, comp, g, pairs, "b")
    fa, fb = functions(a), functions(b)
    wanted = {f"f_{p.name}" for p in pairs}
    assert {n for n in fa if n.startswith("f_")} == {n for n in fb if n.startswith("f_")} == wanted, \
        "a pair lost or renamed its function"
    return diff_objects(a, b)


@pytest.mark.parametrize("label,comp,g", SETTINGS, ids=[s[0] for s in SETTINGS])
def test_the_portable_forms_compile_like_the_hand_written_ones(tmp_path, label, comp, g):
    """PS1_P/PS1_A against the cast and pointer-field forms, the libgpu macros against the classic expansions and (the
    ones cc1 compiles alike) the m2c mask forms: byte-identical code and relocations, per function."""
    bad = compare(tmp_path, label, comp, g, PAIRS)
    assert not bad, f"at {label}, these compile differently with the header macros:\n" + "\n".join(
        f"--- {n}\n[A, with the macros]\n{a}\n[B, hand-written]\n{b}" for n, a, b in bad)


@pytest.mark.parametrize("label,comp,g", SETTINGS, ids=[s[0] for s in SETTINGS])
def test_the_mask_forms_that_differ_still_differ(tmp_path, label, comp, g):
    """The finding the docs state (docs/pc-port.md, "Matching safety"): these m2c-shaped mask forms are not what cc1
    makes of the macro. If one becomes identical (a header or a compiler change), this fails: update the docs and move
    the pair to MASK_SAME."""
    bad = compare(tmp_path, label, comp, g, MASK_DIFFERENT)
    assert sorted(n for n, _, _ in bad if n.startswith("f_")) == sorted(f"f_mask_{n}" for n in MASK_DIFFERS)


@pytest.mark.parametrize("label,comp,g", SETTINGS, ids=[s[0] for s in SETTINGS])
def test_the_control_pair_is_reported_different(tmp_path, label, comp, g):
    """A comparator that says "same" for everything would pass the first test: this pair differs on purpose (the two
    steps of addPrim in the other order), so it must be the one and only difference found."""
    bad = compare(tmp_path, label, comp, g, [next(p for p in CLASSIC if p.name == "classic_getaddr"), CONTROL])
    assert [n for n, _, _ in bad if n.startswith("f_")] == ["f_control"], bad


# The comparator's own controls, on small hand-assembled objects (no cc1): each pair differs in exactly one way that the
# old `objdump -d` text comparison could not see or normalised away, and must be reported.

ASM_HEAD = "\t.set noreorder\n\t.text\n"


def asm_func(name, body, size=None):
    n = len([l for l in body.splitlines() if l.strip()]) * 4 if size is None else size
    return f"\t.globl {name}\n\t.type {name},@function\n{name}:\n{body}\t.size {name}, {n}\n"


def assemble(tmp_path, tag, text):
    src, obj = tmp_path / f"{tag}.s", tmp_path / f"{tag}.o"
    src.write_text(ASM_HEAD + text)
    subprocess.run(["mipsel-linux-gnu-as", "-march=r3000", "-mtune=r3000", "-no-pad-sections", "-G0", "-o", str(obj),
                    str(src)], check=True, capture_output=True)
    return obj


RET = "\tjr $ra\n\tnop\n"
ZERO = "\t.word 0\n"


def test_the_comparator_reports_zero_padding_moved_between_functions(tmp_path):
    """The case that `objdump -d` text hid: trailing zero words move from one function to the next, so the total size and
    both instruction listings (zero runs shown as `...`, offsets made relative) look alike. Per function bytes and sizes
    differ, and both functions are reported."""
    a = assemble(tmp_path, "pad_a", asm_func("f_one", RET + ZERO + ZERO) + asm_func("f_two", RET))
    b = assemble(tmp_path, "pad_b", asm_func("f_one", RET) + asm_func("f_two", ZERO + ZERO + RET))
    assert [n for n, _, _ in diff_objects(a, b)] == ["f_one", "f_two"]
    assert diff_objects(a, a) == []


def test_the_comparator_reports_a_size_change_alone(tmp_path):
    """The same bytes with a different symbol size (a `.size` that moved) are a difference."""
    a = assemble(tmp_path, "size_a", asm_func("f_one", RET + ZERO) + asm_func("f_two", RET))
    b = assemble(tmp_path, "size_b", asm_func("f_one", RET + ZERO, size=8) + asm_func("f_two", RET))
    assert [n for n, _, _ in diff_objects(a, b)] != []


def test_the_comparator_reports_a_different_relocation_symbol(tmp_path):
    """Identical code bytes (a `jal` with a zero target field) calling different symbols: only the relocation tells."""
    a = assemble(tmp_path, "rel_a", asm_func("f_one", "\tjal other_a\n\tnop\n"))
    b = assemble(tmp_path, "rel_b", asm_func("f_one", "\tjal other_b\n\tnop\n"))
    fa, fb = functions(a)["f_one"], functions(b)["f_one"]
    assert fa[0] == fb[0] and fa[1] == fb[1], "the control needs identical bytes"
    assert [n for n, _, _ in diff_objects(a, b)] == ["f_one"]


def test_the_comparator_reports_a_relocation_only_difference_in_a_helper_and_a_gap(tmp_path):
    """A relocation inside bytes no `f_*` symbol covers must not be dropped: the same bytes (`jal` with a zero target
    field) calling `other_a` against `other_b`, in a function under another name, in an untyped (gap) stretch, and in a
    trailing gap. Each is reported, and each pair is identical in bytes and sizes."""
    jal = lambda t: f"\tjal {t}\n\tnop\n"
    gap = lambda t: f"\t.globl h_gap\nh_gap:\n{jal(t)}"  # a label with no type and no size: only a gap covers it
    cases = {
        "helper": lambda t: asm_func("f_one", RET) + asm_func("h_one", jal(t)),
        "gap": lambda t: asm_func("f_one", RET) + gap(t) + asm_func("f_two", RET),
        "tail": lambda t: asm_func("f_one", RET) + gap(t),
    }
    for tag, make in cases.items():
        a, b = assemble(tmp_path, f"{tag}_a", make("other_a")), assemble(tmp_path, f"{tag}_b", make("other_b"))
        ua, ub = functions(a), functions(b)
        assert {n: u[:2] for n, u in ua.items()} == {n: u[:2] for n, u in ub.items()}, f"{tag}: the control needs identical bytes"
        bad = [n for n, _, _ in diff_objects(a, b)]
        assert len(bad) == 1, f"{tag}: {bad}"
        assert diff_objects(a, a) == []
    assert "h_one" in functions(assemble(tmp_path, "unit", cases["helper"]("other_a"))), "a named helper is a unit of its own"


def test_the_pairs_are_unique_and_cover_every_link_macro():
    for group in (P_PAIRS, CLASSIC, MASK_SAME + MASK_DIFFERENT):
        names = [p.name for p in group]
        assert len(names) == len(set(names))
    assert sorted(p.name.split("_", 1)[1] for p in MASK_SAME + MASK_DIFFERENT) == sorted(
        p.name.split("_", 1)[1] for p in CLASSIC)
    header = (ROOT / "include" / "psyq" / "libgpu.h").read_text()
    macros = set(re.findall(r"^#define (\w+)\(", header, re.M))
    covered = {m for m in macros if any(re.search(rf"\b{m}\(", p.a) for p in CLASSIC)}
    assert macros - covered == set(), f"libgpu.h macros without a pair: {sorted(macros - covered)}"
    p_text = " ".join(p.a for p in P_PAIRS)
    assert re.search(r"\bPS1_P\(", p_text) and re.search(r"\bPS1_A\(", p_text)
