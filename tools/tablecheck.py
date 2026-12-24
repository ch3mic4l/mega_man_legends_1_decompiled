#!/usr/bin/env python3
"""tablecheck: does every C function that a dispatch table reaches have the function type the table is called through?

    .venv/bin/python tools/tablecheck.py [--unit ID ...] [--funcs F ...] [--json] [--verbose] [--consensus] [--root DIR] [--elf PATH] [--main-elf PATH] [--no-main-targets]

A function stored in a table (or in a record's handler word) and called through `PS1_FN(T, ...)` is, on the PS1, just an
address: a handler that takes other arguments, returns another type or takes none still works there, because the
MIPS registers keep whatever the caller left. On the 64-bit host a call through an incompatible function type is
undefined, so the C definition of such a handler must have exactly the type the table is called as (conventions C1-C8,
`.team/matching-lane.md` rule 5: "a C handler stored in a dispatch table must have exactly the function type the table
is called through").

For one overlay unit (`src/ovl/<ID>/*.c`, `build/us/ovl/<ID>.elf`) the tool

1. reads the ELF: the unit's function symbols, every aligned data word that is the address of one of them (a table
   entry, a record's handler word), the symbol that holds the word (the table), and, by a linear scan of the code
   (`lui`/`ori`/`addiu`/`addu` constants, `sw` stores; asm and compiled C alike), every store of a function or data
   address to a record field (`sw rt, OFF(reg)`, base unknown) or to an absolute address (the scratchpad slots);
2. parses the unit's preprocessed C (m2c's pycparser, the unit's own cpp flags, `-DM2CTX -DNON_MATCHING`) and finds
   every call through a function pointer: `PS1_FN(T, e)(...)`, a cast to `T *`, a table of declared function-pointer
   type, resolving typedefs; the call's address expression is followed through `D_x[i]`, `PS1_P(u32, rec->fA4)[k]`
   (the field's offset from the record type's PS1 layout, matched to the stores of step 1), the scratchpad slots
   (`*(u32 *)SCRATCHPAD(N)`, called from main's C: the calls of `src/main/*.c` that read a slot are followed into
   the unit's tables), locals assigned from such expressions, and tables of tables;
3. compares, for every function that is **C** in the source (not `INCLUDE_ASM`), its definition's type with the call
   type and prints one line per mismatch:

       file:line: FUNC (definition TYPE) is called through TABLE as CALLTYPE

A table entry (or a record's handler word) may also be a function of main's executable (`build/us/main.elf`, found in the
unit's ELF as an absolute symbol): its definition is looked up in `src/main/*.c` and compared like an overlay's
(`--main-elf` names main's ELF, `--no-main-targets` leaves these out). A main function that dispatchers call through several types has
a typed twin per other type on the PC (`PS1_FN_TWIN(fn, twin)` in the `pc_fn_twins` initializer of `src/pc/runtime/fntwins.c`, chosen by `PS1_FN`
from the call type): a `PS1_FN` call of that type is not a finding. Only an entry that the PC preprocessor leaves in the initializer counts (a
comment or a disabled branch registers nothing; an overlay function is registered by its `<id>__` symbol, the name ovl_link gives it), only a twin type that `PS1_FN_KIND_LIST` (include/ps1ptr.h) gives a kind (else `PS1_FN` never
selects it), and only a `PS1_FN` call (the parse sees it as `ps1_fn_mark`, `-DTABLECHECK`; the mark travels with the address through a local's initializer or assignment, each word keeps the type of the PS1_FN that produced it, which must be the call type): a plain cast or a declared pointer element stays a finding.

A table whose dispatch is still asm, or is reached only from asm and scene scripts, is *unresolved* (`--verbose`
lists it; not a failure). Only the unit's own C and main's slot calls are call sites: a table called from another
overlay's C is not seen.

Options: `--unit ID` (repeatable; default every unit that has a built ELF), `--funcs F ...` (report the findings whose
handler is one of these functions, or whose call site is inside one of them: the swarm gate's mode), `--range BASE [HEAD]` (the
same check over every function the range defines or changes in the C files of `src/`: as a handler and as a caller, a dispatcher
and its inner dispatches; the units are the changed overlay units, or every unit when a `src/main` function changed; a unit is
checked whole, every handler and caller, when the text outside its functions changed (a table entry, a typedef, a prototype, an
extern; comments, blank lines and `INCLUDE_ASM` lines do not count) or when a header it includes changed (`include/*.h`,
`src/**/*.h`, again without comments: the include graph is read from the `#include` lines), and every unit is checked whole when
the text outside main's functions, `src/pc/runtime/fntwins.c` or a header it includes (`fntwins.h`, ...) changed; HEAD omitted: the working tree; the ELFs are the
built ones, so build HEAD first), `--json`, `--verbose` (also the unresolved tables and the counts), `--root DIR`
(another tree: its `src/ovl/<ID>/`, `include/`; the cpp flags are then the bare `-Iinclude` set), `--elf PATH` (the ELF
of the single `--unit`; default `build/us/ovl/<ID>.elf` under the root, or under the repo for a foreign root).
`--consensus` adds a second check for the tables that stay unresolved (the call is in asm, in a script interpreter, in
another overlay): the C handlers of one table must agree in type with each other, whatever the call is. The handlers of
a table are grouped by definition type; the group with most handlers is the majority and every handler of another group
is a finding naming it (`... [consensus]`; `[tie]` when the largest groups are equal in size, the first in table order
stands as the majority). A table whose handlers read different records on purpose, or whose symbol spans the handler words
of several records, is mixed by design: the finding stays and is listed in its doc, not forced. A handler that the call
check already reports is not repeated. Exit 1 also for consensus findings; `--json` has a `consensus` list.
Exit 0 clean, 1 mismatches, 2 setup error (missing ELF, cpp or parse failure).
"""
import argparse
import bisect
import copy
import json
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))            # configure.py
sys.path.insert(0, str(ROOT / "tools"))  # m2ctx.py
import symfile  # noqa: E402

CPP_EXTRA = ["-DM2CTX", "-DNON_MATCHING", "-DTABLECHECK"]
SLOT_ADDR = re.compile(r"0[xX]1[fF]80[0-9a-fA-F]{4}")


class SetupError(Exception):
    """Environment or usage error (exit status 2)."""


class Unsupported(Exception):
    """An expression or type this tool does not model: the site stays unresolved."""


# --- the ELF -----------------------------------------------------------------------------------------------

class Elf:
    """The parts of a little-endian ELF32 that the check needs: sections with their bytes, the symbol table."""

    def __init__(self, path):
        self.path = Path(path)
        try:
            data = self.path.read_bytes()
        except OSError as e:
            raise SetupError(f"{path}: {e.strerror or e}") from None
        if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 1:
            raise SetupError(f"{path}: not a little-endian ELF32 file")
        (_, _, _, _, _, shoff, _, _, _, _, shentsize, shnum, shstrndx) = struct.unpack_from("<HHIIIIIHHHHHH", data, 16)
        raw = []
        for i in range(shnum):
            name, typ, flags, addr, off, size, link, info, align, entsize = struct.unpack_from(
                "<IIIIIIIIII", data, shoff + i * shentsize)
            raw.append((name, typ, flags, addr, off, size, link, entsize))
        strtab = data[raw[shstrndx][4]: raw[shstrndx][4] + raw[shstrndx][5]]
        self.sections = []                       # (name, addr, size, flags, bytes or None)
        symtab = None
        for i, (name, typ, flags, addr, off, size, link, entsize) in enumerate(raw):
            nm = strtab[name: strtab.index(b"\0", name)].decode()
            body = data[off: off + size] if typ != 8 else None     # SHT_NOBITS
            self.sections.append((nm, addr, size, flags, body))
            if typ == 2:
                symtab = (off, size, link, entsize)
        self.symbols = []                        # (name, value, size, type, bind, shndx)
        if symtab:
            off, size, link, sym_entsize = symtab
            if sym_entsize != 16:
                raise SetupError(f"{path}: invalid .symtab entsize {sym_entsize} (expected 16)")
            if off + size > len(data):
                raise SetupError(f"{path}: truncated .symtab")
            if size % 16 != 0:
                raise SetupError(f"{path}: partial .symtab record (size {size} is not a multiple of 16)")
            sstr = data[raw[link][4]: raw[link][4] + raw[link][5]]
            for o in range(off + 16, off + size, 16):
                n, value, sz, info, _, shndx = struct.unpack_from("<IIIBBH", data, o)
                self.symbols.append((sstr[n: sstr.index(b"\0", n)].decode(), value, sz, info & 15, info >> 4, shndx))


STT_OBJECT, STT_FUNC = 1, 2
SHN_ABS = 0xFFF1


class Facts:
    """What the ELF says about one unit: functions, data containers, data words, and stores of addresses."""

    def __init__(self, elf, named=(), main_funcs=None):
        """`named`: the data names of the symbol files (`symfile.data_names`): a global that was named is no longer `D_<ADDR>`.
        `main_funcs`: {address: name} of the functions of main's executable, which an overlay's tables and records may hold too."""
        self.funcs = {}                          # name -> (addr, size)
        self.func_at = {}                        # addr -> name
        self.main_at = dict(main_funcs or {})    # addr -> name, main's functions (the overlay calls them by absolute address)
        self.sym_value = {name: value for name, value, _, _, _, _ in elf.symbols if "." not in name}
        for name, value, size, typ, _, shndx in elf.symbols:
            if typ == STT_FUNC and "." not in name and shndx:
                self.funcs[name] = (value, size)
                self.func_at[value] = name
        alloc = [(n, a, s, f, b) for n, a, s, f, b in elf.sections if (f & 2) and b is not None and a]
        self.alloc = alloc
        self.lo = min((a for _, a, _, _, _ in alloc), default=0)
        self.hi = max((a + s for _, a, s, _, _ in alloc), default=0)
        self.main_at = {a: n for a, n in self.main_at.items() if not self.lo <= a < self.hi and a not in self.func_at}
        code = sorted((v, v + max(sz, 4)) for v, sz in self.funcs.values())
        self._code_starts = [c[0] for c in code]
        self._code = code
        # data containers: object symbols and the D_ names, sorted by address
        cont = {}
        for name, value, size, typ, bind, shndx in elf.symbols:
            if "." in name or not shndx or not (self.lo <= value < self.hi):
                continue
            if typ == STT_FUNC or self.in_code(value):
                continue
            if typ == STT_OBJECT or name.startswith(("D_", "jtbl_")) or (shndx == SHN_ABS and name in named):
                if value not in cont or (typ == STT_OBJECT and cont[value][2] == 0):
                    cont[value] = (name, value, size if typ == STT_OBJECT else 0)
        self.containers = sorted(cont.values(), key=lambda c: c[1])
        self._cont_addrs = [c[1] for c in self.containers]
        self.name_addr = {c[0]: c[1] for c in self.containers}
        # words in data (not in a function body)
        self.words = {}
        for _, addr, size, _, body in alloc:
            for o in range(0, len(body) - 3, 4):
                a = addr + o
                if self.in_code(a):
                    continue
                self.words[a] = struct.unpack_from("<I", body, o)[0]
        self.labels = {v for v in self.words.values() if self.in_code(v) and v not in self.func_at}
        self.field_stores = {}                   # signed offset -> [(value, function name)]
        self.abs_stores = {}                     # absolute address -> [(value, function name)]
        self._scan_code(elf)

    def func_name(self, addr):
        """The function (of the unit, else of main) that starts at `addr`, or None."""
        return self.func_at.get(addr) or self.main_at.get(addr)

    def in_code(self, addr):
        i = bisect.bisect_right(self._code_starts, addr) - 1
        return i >= 0 and self._code[i][0] <= addr < self._code[i][1]

    def container_of(self, addr):
        """(name, byte offset in it, end address) of the container holding `addr`, or None."""
        i = bisect.bisect_right(self._cont_addrs, addr) - 1
        if i < 0:
            return None
        name, base, size = self.containers[i]
        end = base + size if size else (self._cont_addrs[i + 1] if i + 1 < len(self._cont_addrs) else self.hi)
        if size and addr >= end:
            # between two sized objects: not in a container
            return None
        return name, addr - base, end

    def is_ours(self, value):
        return self.lo <= value < self.hi

    def words_from(self, name, off=0):
        """[(address, value)] of the container `name` from byte offset `off` to its end."""
        base = self.name_addr[name]
        c = self.container_of(base)
        end = c[2]
        return [(a, self.words[a]) for a in range(base + off, end, 4) if a in self.words]

    # -- the code scan ----------------------------------------------------------------------------------

    def _scan_code(self, elf):
        text = {}
        for _, addr, size, _, body in self.alloc:
            text[addr] = body
        starts = sorted(text)
        def word_at(a):
            i = bisect.bisect_right(starts, a) - 1
            if i < 0:
                return None
            base = starts[i]
            o = a - base
            if o < 0 or o + 4 > len(text[base]):
                return None
            return struct.unpack_from("<I", text[base], o)[0]
        for fname, (faddr, fsize) in self.funcs.items():
            if fsize < 4:
                continue
            ws = [word_at(faddr + o) for o in range(0, fsize & ~3, 4)]
            if None in ws:
                continue
            targets = set(self.labels)
            for i, w in enumerate(ws):
                op = w >> 26
                if op in (4, 5, 6, 7) or (op == 1):
                    simm = w & 0xFFFF
                    simm -= 0x10000 if simm & 0x8000 else 0
                    targets.add(faddr + i * 4 + 4 + simm * 4)
                elif op in (2, 3):
                    targets.add((w & 0x03FFFFFF) << 2 | 0x80000000)
            self._scan_function(fname, faddr, ws, targets)

    def _scan_function(self, fname, faddr, ws, targets):
        regs = {0: 0}
        clear_after = False
        for i, w in enumerate(ws):
            a = faddr + i * 4
            if a in targets:
                regs = {0: 0}
            op, rs, rt, rd = w >> 26, (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
            imm = w & 0xFFFF
            simm = imm - 0x10000 if imm & 0x8000 else imm
            M = 0xFFFFFFFF

            def kill(r):
                if r:
                    regs.pop(r, None)
            if op == 0x0F:
                regs[rt] = (imm << 16) & M if rt else 0
            elif op in (0x09, 0x08):
                if rs in regs:
                    regs[rt] = (regs[rs] + simm) & M
                else:
                    kill(rt)
            elif op == 0x0D:
                if rs in regs:
                    regs[rt] = regs[rs] | imm
                else:
                    kill(rt)
            elif op == 0x00:
                funct = w & 63
                if funct in (0x21, 0x20, 0x25) and rs in regs and rt in regs:      # addu / add / or
                    regs[rd] = ((regs[rs] + regs[rt]) if funct != 0x25 else (regs[rs] | regs[rt])) & M
                elif funct in (0x08, 0x0C, 0x0D, 0x18, 0x19, 0x1A, 0x1B, 0x11, 0x13):
                    pass
                elif funct == 0x09:
                    kill(rd)
                    clear_after = True
                else:
                    kill(rd)
            elif op == 0x2B:
                if rt in regs and rt != 0 and (regs[rt] in self.func_at or regs[rt] in self.main_at or (self.is_ours(regs[rt]) and self.container_of(regs[rt]))):
                    val = regs[rt]
                    if rs in regs:
                        self.abs_stores.setdefault((regs[rs] + simm) & M, []).append((val, fname))
                    elif rs not in (29, 28):
                        self.field_stores.setdefault(simm, []).append((val, fname))
            elif op == 0x03:
                clear_after = True
            elif op in (0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x0A, 0x0B, 0x0C, 0x0E):
                kill(rt)
            elif op == 0x12 and (w >> 21) & 31 in (0, 2):            # mfc2 / cfc2
                kill(rt)
            if clear_after and op not in (0x03,) and not (op == 0 and (w & 63) == 0x09):
                regs = {0: 0}
                clear_after = False


# --- the C source ------------------------------------------------------------------------------------------

def preprocess(root, rel, flags):
    """cpp output of `rel` (linemarkers kept, so every node has its file and line), with the unit's flags."""
    import configure
    cmd = [configure.CPP, *flags, *CPP_EXTRA, str(rel)]
    try:
        r = subprocess.run(cmd, cwd=root, capture_output=True, text=True)
    except FileNotFoundError:
        raise SetupError(f"{cmd[0]} not found (apt: cpp-mipsel-linux-gnu, or cpp-12 on Ubuntu 26.04; MML_CPP overrides)") from None
    if r.returncode:
        raise SetupError(f"{rel}: the preprocessor failed:\n{r.stderr.strip()}")
    return r.stdout


_CFG = {}


def cpp_flags(root, rel):
    if Path(root).resolve() == ROOT:
        import configure
        import m2ctx
        if not _CFG:                                   # the yaml files are slow to load: once
            _CFG["compilers"] = configure.load_yaml("config/compilers.yaml")
            _CFG["units"] = configure.load_units("us")
        name = m2ctx.unit_name_for(root, Path(root) / rel)
        link = name.split("/")[0]
        comp = configure.unit_compiler(_CFG["compilers"], _CFG["units"][link]["compiler"], rel, "us")
        return configure.cpp_flags(comp, comp["g"])
    return ["-undef", "-nostdinc", "-Iinclude", "-DVERSION_US"]


def strip_bodies(text, keep, empty=False):
    """`text` (cpp output without linemarkers needed) with every top-level function body replaced by `;` (by `{}` when
    `empty`: the definition stays, with its declarator), except those for which `keep(body_text)` is true (the structure
    walk of tools/m2ctx.py's strip_function_bodies)."""
    import m2ctx
    out, copied, i, n = [], 0, 0, len(text)
    stmt_start, depth = 0, 0
    while i < n:
        ch = text[i]
        if ch in "\"'":
            i = m2ctx._skip_literal(text, i)
            continue
        if ch == "{":
            if depth == 0 and m2ctx._is_function_header(text[stmt_start:i]):
                j, d = i + 1, 1
                while j < n and d:
                    if text[j] in "\"'":
                        j = m2ctx._skip_literal(text, j)
                        continue
                    d += (text[j] == "{") - (text[j] == "}")
                    j += 1
                if keep(text[i:j]):
                    copied_to = j
                    out.append(text[copied:copied_to])
                else:
                    out.append(text[copied:i].rstrip() + ("{}" if empty else ";") + "\n" * text.count("\n", i, j))
                copied = stmt_start = i = j
                continue
            depth += 1
        elif ch == "}":
            depth -= 1
        elif ch == ";" and depth == 0:
            stmt_start = i + 1
        i += 1
    out.append(text[copied:])
    return "".join(out)


def parse(text, name):
    from m2c_pycparser.c_parser import CParser
    from m2c_pycparser.plyparser import ParseError
    try:
        return CParser().parse(text, filename=name)
    except ParseError as e:
        raise SetupError(f"{name}: the C parser rejected the preprocessed unit: {e}") from None


def same_type(a, b):
    """Are two canonical types the same? An untagged record ("S*"/"U*": unit key, ordinal, members) is one declaration
    within its translation unit, so two of them from the same unit are the same type only when they are the same
    declaration; from two units (main's header copy against the overlay's) they are the same when their members are."""
    if a == b:
        return True
    if isinstance(a, tuple) and isinstance(b, tuple) and len(a) == len(b):
        if a and a[0] in ("S*", "U*"):
            if b[0] != a[0]:
                return False
            return a[2] == b[2] if a[1] == b[1] else same_type(a[3], b[3])
        return all(same_type(x, y) for x, y in zip(a, b))
    return False


BUILTIN_SIZES = {"char": 1, "short": 2, "int": 4, "long": 4, "float": 4, "double": 8}


class Env:
    """One translation unit: its typedefs, tags, global declarations and function definitions."""

    def __init__(self, ast, key=""):
        from m2c_pycparser import c_ast
        self.ca = ca = c_ast
        self.key = key                  # names the translation unit: an untagged record is one declaration within it
        self._anon = {}                 # id(untagged record node) -> ordinal of its declaration in this unit
        self.typedefs = {}
        self.tags = {}
        self.globals = {}               # name -> declared type node
        self.funcdefs = {}              # name -> FuncDef
        self.ast = ast
        for node in ast.ext:
            if isinstance(node, ca.Typedef):
                self.typedefs[node.name] = node.type
                self._tags(node.type)
            elif isinstance(node, ca.Decl):
                self._tags(node.type)
                if node.name:
                    self.globals.setdefault(node.name, node.type)
                    if isinstance(node.type, ca.ArrayDecl) or node.name not in self.globals:
                        self.globals[node.name] = node.type
            elif isinstance(node, ca.FuncDef):
                self.funcdefs[node.decl.name] = node
                self.globals[node.decl.name] = node.decl.type
        self._layouts = {}

    def _tags(self, t):
        ca = self.ca
        while t is not None:
            if isinstance(t, (ca.Struct, ca.Union)):
                if t.name and t.decls is not None:
                    self.tags[(type(t).__name__, t.name)] = t
                for d in t.decls or []:
                    self._tags(d.type)
                return
            t = getattr(t, "type", None) if isinstance(t, (ca.TypeDecl, ca.PtrDecl, ca.ArrayDecl, ca.FuncDecl, ca.Decl, ca.Typename)) else None

    # -- types ------------------------------------------------------------------------------------------

    def resolve(self, t, quals=None):
        """The structural node of type node `t`: typedefs and declarator wrappers peeled. When `quals` is a list, the
        qualifiers of every TypeDecl peeled on the way (the base type's own, through typedefs too) are appended to it."""
        ca = self.ca
        seen = 0
        while True:
            seen += 1
            if seen > 64:
                raise Unsupported("type loop")
            if isinstance(t, (ca.TypeDecl, ca.Typename, ca.Decl)):
                if quals is not None and isinstance(t, ca.TypeDecl):
                    quals.extend(t.quals or [])
                t = t.type
            elif isinstance(t, ca.IdentifierType):
                if len(t.names) == 1 and t.names[0] in self.typedefs:
                    t = self.typedefs[t.names[0]]
                else:
                    return t
            elif isinstance(t, (ca.Struct, ca.Union)):
                if t.decls is None and t.name:
                    full = self.tags.get((type(t).__name__, t.name))
                    if full is not None:
                        return full
                return t
            else:
                return t

    def canon(self, t, param=False, top=False):
        """The canonical form of type `t`. `top` marks a function's return type or a parameter's own type, whose outermost
        qualifier C ignores in a function type's compatibility (`int f(const int)` is `int f(int)`); every other
        qualifier (the pointee of a pointer, a pointer to a qualified pointer, a member) is kept."""
        ca = self.ca
        quals = []
        n = self.resolve(t, quals)
        cv = {"const", "volatile"}
        if isinstance(n, ca.PtrDecl):
            quals.extend(n.quals or [])
        q = () if top else tuple(sorted(set(quals) & cv))
        core = self._canon_core(n, param)
        return ("q", q, core) if q else core

    def _canon_core(self, n, param):
        ca = self.ca
        if isinstance(n, ca.PtrDecl):
            return ("p", self.canon(n.type))
        if isinstance(n, ca.ArrayDecl):
            if param:
                return ("p", self.canon(n.type))
            try:
                dim = self.const(n.dim) if n.dim is not None else None
            except Unsupported:
                dim = "?"
            return ("a", self.canon(n.type), dim)
        if isinstance(n, ca.FuncDecl):
            ret = self.canon(n.type, top=True)
            params, var = self.func_params(n)
            if param:
                return ("p", ("f", ret, params, var))
            return ("f", ret, params, var)
        if isinstance(n, (ca.Struct, ca.Union)):
            kind = "S" if isinstance(n, ca.Struct) else "U"
            if n.name:
                return (kind, n.name)
            # an untagged (typedef'd) record: one declaration within its translation unit (the ordinal), and compared
            # member by member (names, types, array bounds) with the record another translation unit declares
            ordinal = self._anon.setdefault(id(n), len(self._anon))
            return (kind + "*", self.key, ordinal, tuple((d.name, self.canon(d.type)) for d in (n.decls or ())))
        if isinstance(n, ca.Enum):
            return ("i", 4, True)
        if isinstance(n, ca.IdentifierType):
            names = set(n.names)
            if "void" in names:
                return ("v",)
            if "float" in names:
                return ("fl", 4)
            if "double" in names:
                return ("fl", 8)
            signed = "unsigned" not in names
            if "char" in names:
                return ("i", 1, "signed" in names)         # plain char is unsigned (-funsigned-char)
            if "short" in names:
                return ("i", 2, signed)
            return ("i", 4, signed)
        raise Unsupported(f"type {type(n).__name__}")

    def func_params(self, fd):
        """(tuple of canonical parameter types or None when unprototyped, variadic)."""
        ca = self.ca
        if fd.args is None:
            return None, False
        if any(isinstance(p, ca.ID) for p in fd.args.params):
            return None, False
        out, var = [], False
        for p in fd.args.params:
            if isinstance(p, ca.EllipsisParam):
                var = True
                continue
            ty = p.type
            r = self.resolve(ty)
            if isinstance(r, ca.IdentifierType) and r.names == ["void"] and not isinstance(ty, ca.PtrDecl) \
                    and len(fd.args.params) == 1:
                return (), False
            out.append(self.canon(ty, param=True, top=True))
        return tuple(out), var

    def canon_funcdef(self, fdef):
        """Canonical function definition, including old-style parameter promotions."""
        fd = fdef.decl.type
        args = fd.args.params if fd.args else []
        if not args or not all(isinstance(p, self.ca.ID) for p in args):
            return self.canon(fd)
        decls = {p.name: p.type for p in (fdef.param_decls or [])}
        params = []
        for arg in args:
            t = self.canon(decls[arg.name], param=True, top=True) if arg.name in decls else ("i", 4, True)
            if t[0] == "i" and t[1] < 4:
                t = ("i", 4, True)
            elif t == ("fl", 4):
                t = ("fl", 8)
            params.append(t)
        return ("f", self.canon(fd.type, top=True), tuple(params), False)

    def render(self, t):
        """Source-like text of type node `t` (typedef names as written, parameter names dropped)."""
        from m2c_pycparser import c_generator
        t = copy.deepcopy(t)
        stack = [t]
        while stack:
            x = stack.pop()
            if isinstance(x, self.ca.TypeDecl):
                x.declname = None
            stack.extend(c for _, c in x.children())
        return c_generator.CGenerator().visit(self.ca.Typename(None, [], None, None, t))

    def funcptr_type(self, t):
        """The FuncDecl node if type node `t` is a pointer to function (through typedefs), else None."""
        ca = self.ca
        try:
            n = self.resolve(t)
            if isinstance(n, ca.PtrDecl):
                m = self.resolve(n.type)
                return m if isinstance(m, ca.FuncDecl) else None
        except Unsupported:
            pass
        return None

    def pointee(self, t):
        ca = self.ca
        n = self.resolve(t)
        if isinstance(n, (ca.PtrDecl, ca.ArrayDecl)):
            return n.type
        raise Unsupported("not a pointer")

    # -- layout (PS1: pointers are 4 bytes) -----------------------------------------------------------------

    def size_align(self, t):
        ca = self.ca
        n = self.resolve(t)
        if isinstance(n, ca.PtrDecl):
            return 4, 4
        if isinstance(n, ca.ArrayDecl):
            es, ea = self.size_align(n.type)
            return es * self.const(n.dim), ea
        if isinstance(n, (ca.Struct, ca.Union)):
            lay = self.layout(n)
            return lay["size"], lay["align"]
        if isinstance(n, ca.Enum):
            return 4, 4
        if isinstance(n, ca.IdentifierType):
            names = n.names
            for k in ("char", "short", "double", "float"):
                if k in names:
                    return BUILTIN_SIZES[k], min(BUILTIN_SIZES[k], 4)
            if names.count("long") == 2:
                return 8, 4
            return 4, 4
        raise Unsupported("size")

    def layout(self, n):
        key = id(n)
        if key in self._layouts:
            return self._layouts[key]
        ca = self.ca
        if n.decls is None:
            raise Unsupported("incomplete struct")
        fields, off, align = {}, 0, 1
        is_union = isinstance(n, ca.Union)
        size = 0
        for d in n.decls:
            if getattr(d, "bitsize", None) is not None:
                raise Unsupported("bit field")
            sz, al = self.size_align(d.type)
            align = max(align, al)
            if is_union:
                o = 0
                size = max(size, sz)
            else:
                off = (off + al - 1) // al * al
                o = off
                off += sz
                size = off
            if d.name:
                fields[d.name] = (o, d.type)
            else:                                    # an anonymous struct/union member: its fields join this one
                inner = self.layout(self.resolve(d.type))
                for k, (io, it) in inner["fields"].items():
                    fields[k] = (o + io, it)
        size = (size + align - 1) // align * align
        lay = {"fields": fields, "size": size, "align": align}
        self._layouts[key] = lay
        return lay

    def const(self, e):
        ca = self.ca
        if isinstance(e, ca.Constant):
            return int(e.value.rstrip("uUlL"), 0)
        if isinstance(e, ca.UnaryOp) and e.op == "-":
            return -self.const(e.expr)
        if isinstance(e, ca.UnaryOp) and e.op == "sizeof":
            return self.size_align(e.expr.type if isinstance(e.expr, ca.Typename) else e.expr)[0]
        if isinstance(e, ca.Cast):
            return self.const(e.expr)
        if isinstance(e, ca.BinaryOp):
            a, b = self.const(e.left), self.const(e.right)
            ops = {"+": a + b if e.op == "+" else 0, "-": a - b, "*": a * b, "<<": a << b if 0 <= b < 64 else 0,
                   ">>": a >> b if 0 <= b < 64 else 0, "|": a | b, "&": a & b}
            if e.op in ops:
                return ops[e.op]
        raise Unsupported("not a constant")


# --- dispatch call sites ---------------------------------------------------------------------------------

class Site:
    """A call through a function pointer: its call type, the address expression, the function it is in."""
    __slots__ = ("env", "fdef", "call", "ctype", "expr", "coord", "scope", "assigns", "label", "caller")

    def __init__(self, env, fdef, call, ctype, expr, scope, assigns):
        self.env, self.fdef, self.call, self.ctype, self.expr = env, fdef, call, ctype, expr
        self.coord = call.coord
        self.scope, self.assigns = scope, assigns
        self.caller = fdef.decl.name if fdef is not None else None


class Walker:
    def __init__(self, env):
        self.env = env
        self.ca = env.ca

    def sites(self):
        ca, env = self.ca, self.env
        out = []
        for name, fdef in env.funcdefs.items():
            scope, assigns = {}, {}
            args = fdef.decl.type.args
            params = fdef.param_decls if fdef.param_decls is not None else (args.params if args else [])
            for p in params:
                if getattr(p, "name", None):
                    scope[p.name] = p.type
            calls = []
            self._collect(fdef.body, scope, assigns, calls)
            for fc in calls:
                s = self._site(fdef, fc, scope, assigns)
                if s:
                    out.append(s)
        return out

    def _collect(self, node, scope, assigns, calls):
        ca = self.ca
        stack = [node]
        while stack:
            n = stack.pop()
            if n is None:
                continue
            if isinstance(n, ca.Decl):
                if n.name:
                    scope[n.name] = n.type
                    if n.init is not None:
                        assigns.setdefault(n.name, []).append(n.init)
            elif isinstance(n, ca.Assignment) and n.op == "=" and isinstance(n.lvalue, ca.ID):
                assigns.setdefault(n.lvalue.name, []).append(n.rvalue)
            elif isinstance(n, ca.FuncCall):
                calls.append(n)
            elif isinstance(n, ca.Cast) and self._is_mark(n.expr):
                self._tag_mark(n)
            stack.extend(c for _, c in n.children())

    def _site(self, fdef, fc, scope, assigns):
        ca, env = self.ca, self.env
        fn = fc.name
        while isinstance(fn, ca.Cast) and not env.funcptr_type(fn.to_type):
            fn = fn.expr
        if isinstance(fn, ca.ID) and fn.name in env.funcdefs:
            return None
        if isinstance(fn, ca.ID) and isinstance(env.globals.get(fn.name), ca.FuncDecl):
            return None                                        # a direct call
        try:
            t = self.static_type(fn, scope)
        except Unsupported:
            return None
        if t is None:
            return None
        ft = env.funcptr_type(t)
        if ft is None:
            return None
        return Site(env, fdef, fc, ft, fn, scope, assigns)

    def _is_mark(self, e):
        ca = self.ca
        return (isinstance(e, ca.FuncCall) and isinstance(e.name, ca.ID) and e.name.name.split(" ", 1)[0] == "ps1_fn_mark"
                and e.args is not None and len(e.args.exprs) == 1)

    def _tag_mark(self, cast):
        """`(T *)ps1_fn_mark(v)` is a PS1_FN(T, v) (include/ps1ptr.h under -DTABLECHECK): write the function type T selects into the
        mark's name ("ps1_fn_mark void (StgRec *)"), so the type travels with the expression through a local's initializer or an
        assignment (the resolver reads it off the mark); no type, no tag, and nothing is then excused."""
        ft = self.env.funcptr_type(cast.to_type)
        try:
            cast.expr.name.name = "ps1_fn_mark " + self.env.render(ft) if ft is not None else "ps1_fn_mark"
        except Unsupported:
            cast.expr.name.name = "ps1_fn_mark"

    def static_type(self, e, scope):
        ca, env = self.ca, self.env
        if isinstance(e, ca.Cast):
            return e.to_type
        if isinstance(e, ca.ID):
            return scope.get(e.name) or env.globals.get(e.name)
        if isinstance(e, ca.ArrayRef):
            b = self.static_type(e.name, scope)
            return env.pointee(b) if b is not None else None
        if isinstance(e, ca.StructRef):
            b = self.static_type(e.name, scope)
            if b is None:
                return None
            n = env.resolve(env.pointee(b) if e.type == "->" else b)
            lay = env.layout(n)
            return lay["fields"][e.field.name][1] if e.field.name in lay["fields"] else None
        if isinstance(e, ca.UnaryOp) and e.op == "*":
            b = self.static_type(e.expr, scope)
            return env.pointee(b) if b is not None else None
        return None


# --- resolving an address expression to the words it reads --------------------------------------------------

class Ref:
    """One word the expression may read: the function it holds, where (container name, word address)."""
    __slots__ = ("func", "table", "word", "fn_text")

    def __init__(self, func, table, word):
        self.func, self.table, self.word = func, table, word
        self.fn_text = None                       # the function type of the PS1_FN that selected this word ("void (StgRec *)"), if one did


class Resolver:
    def __init__(self, facts, walker):
        self.f, self.w, self.env, self.ca = facts, walker, walker.env, walker.ca

    # the table (container, byte offset) a pointer expression may point to
    def tables(self, e, site, depth=0, seen=None):
        ca, f, env = self.ca, self.f, self.env
        seen = seen if seen is not None else set()
        if depth > 12:
            raise Unsupported("deep")
        if isinstance(e, ca.Cast):
            return self.tables(e.expr, site, depth + 1, seen)
        if isinstance(e, ca.UnaryOp) and e.op == "&" and isinstance(e.expr, ca.ID):
            return self._global_tables(e.expr.name, site)
        if isinstance(e, ca.ID):
            if e.name in site.scope:
                return self._local(e.name, site, depth, seen, self.tables)
            g = env.globals.get(e.name)
            if g is None:
                raise Unsupported(f"unknown {e.name}")
            if isinstance(env.resolve(g), ca.ArrayDecl):
                return self._global_tables(e.name, site)
            return [(c, o) for c, o in self._content_tables_of_global(e.name)]
        if isinstance(e, ca.ArrayRef):
            out = []
            for name, off in self.tables(e.name, site, depth + 1, seen):
                for a, v in self._pick(name, off, e.subscript):
                    c = f.container_of(v) if f.is_ours(v) and not f.in_code(v) else None
                    if c:
                        out.append((c[0], c[1]))
            return out
        if isinstance(e, ca.StructRef):
            off = self.field_off(e, site)
            return [(c[0], c[1]) for v, _, _ in self.stores_for(e, site, off) if not f.in_code(v) and (c := f.container_of(v))]
        if isinstance(e, ca.UnaryOp) and e.op == "*":
            return self._deref_tables(e.expr, site, depth, seen)
        raise Unsupported(f"pointer expression {type(e).__name__}")

    def _deref_tables(self, p, site, depth, seen):
        ca, f = self.ca, self.f
        try:
            a = self.env.const(p)
        except Unsupported:
            raise
        out = [(c[0], c[1]) for v, _ in f.abs_stores.get(a, []) if not f.in_code(v) and (c := f.container_of(v))]
        if a in f.words:
            c = f.container_of(f.words[a])
            if c and not f.in_code(f.words[a]):
                out.append((c[0], c[1]))
        return out

    def _global_tables(self, name, site):
        f = self.f
        if name not in f.name_addr:
            return []
        return [(name, 0)]

    def _content_tables_of_global(self, name):
        f = self.f
        if name not in f.name_addr:
            return []
        a = f.name_addr[name]
        out = [(c[0], c[1]) for v, _ in f.abs_stores.get(a, []) if not f.in_code(v) and (c := f.container_of(v))]
        v = f.words.get(a)
        if v is not None and f.is_ours(v) and not f.in_code(v) and (c := f.container_of(v)):
            out.append((c[0], c[1]))
        return out

    def _local(self, name, site, depth, seen, fn):
        key = (id(site.fdef), name)
        if key in seen:                           # `seen` is the recursion path: a local met again on its own path is a cycle
            return []
        exprs = site.assigns.get(name)
        if not exprs:
            raise Unsupported(f"unassigned {name}")
        seen.add(key)
        try:
            out, failed = [], None
            for x in exprs:
                try:
                    out += fn(x, site, depth + 1, seen)
                except Unsupported as e:          # one unsupported alternative leaves the others' refs; it only stays unresolved
                    failed = failed or e
            if failed and not out:
                raise failed                      # nothing resolved: the whole local is unsupported, as before
            return out
        finally:
            seen.discard(key)                     # another path to the same local resolves it again, with its own refs and stamp

    def _pick(self, name, off, subscript):
        """The (address, value) words of table `name` at byte `off`: the one at a constant index, else all."""
        words = self.f.words_from(name, off)
        try:
            k = self.env.const(subscript)
        except Unsupported:
            return words
        base = self.f.name_addr[name] + off
        return [(a, v) for a, v in words if a == base + 4 * k]

    def stores_for(self, e, site, off):
        """[(value, function, word)] the record field `e` (a StructRef) at byte `off` may hold: `function` is the one that
        stores it by code (word None), or `word` is (container, address) of an initial word of the ELF's data. A field
        of a global record (`D_x.cb`, or a pointer to a record type that has a global instance declared in the unit,
        `extern TitleCtl D_800989F8;`) is read at that object's address (its initialised word and the stores to it); any
        other record type at that offset of an unknown base gets the stores of every record at that offset (so two
        record types that share an offset share the stores: the best the symbols allow)."""
        ca, env, w, f = self.ca, self.env, self.w, self.f
        addrs = []
        base = self._global_base(e, site)
        if base is not None and base in f.sym_value:
            addrs = [f.sym_value[base]]
        else:
            try:
                bt = w.static_type(e.name, site.scope)
                rec = env.canon(env.pointee(bt) if e.type == "->" else bt, top=True) if bt is not None else None
            except Unsupported:
                rec = None
            if rec and rec[0] in ("S", "U", "S*", "U*"):
                for g, gt in env.globals.items():
                    try:
                        if g in f.sym_value and same_type(env.canon(gt, top=True), rec):
                            addrs.append(f.sym_value[g])
                    except Unsupported:
                        pass
        if not addrs:
            return [(v, fn, None) for v, fn in f.field_stores.get(off, [])]
        out = []
        for a in addrs:
            out += [(v, fn, None) for v, fn in f.abs_stores.get(a + off, [])]
            word = f.words.get(a + off)
            if word is not None:
                c = f.container_of(a + off)
                out.append((word, None, (c[0] if c else f"0x{a + off:08X}", a + off)))
        return out

    def _global_base(self, e, site):
        """The global record `e` (a StructRef chain of `.`) starts at, if it does; else None."""
        ca, env = self.ca, self.env
        x = e
        while isinstance(x, ca.StructRef) and x.type == ".":
            x = x.name
        if isinstance(x, ca.ID) and x.name not in site.scope and x.name in env.globals:
            t = env.resolve(env.globals[x.name])
            if isinstance(t, (ca.Struct, ca.Union)):
                return x.name
        return None

    def field_off(self, e, site):
        """Offset of the field of `e` (a StructRef) from the last pointer dereference."""
        ca, env, w = self.ca, self.env, self.w
        chain = []
        x = e
        while isinstance(x, ca.StructRef):
            chain.append(x)
            if x.type == "->":
                break
            x = x.name
        total = 0
        for node in reversed(chain):
            base = node.name
            bt = w.static_type(base, site.scope)
            if bt is None:
                raise Unsupported("unknown record type")
            n = env.resolve(env.pointee(bt) if node.type == "->" else bt)
            lay = env.layout(n)
            if node.field.name not in lay["fields"]:
                raise Unsupported("unknown field")
            total += lay["fields"][node.field.name][0]
        return total

    # the functions an expression holding a function address may name, and where they are stored
    def handlers(self, e, site, depth=0, seen=None):
        ca, f, env = self.ca, self.f, self.env
        seen = seen if seen is not None else set()
        if depth > 12:
            raise Unsupported("deep")
        if isinstance(e, ca.Cast):
            out = self.handlers(e.expr, site, depth + 1, seen)
            if self.w._is_mark(e.expr):           # the PS1_FN(T, v) that selected these words: the type travels with each of them
                text = e.expr.name.name.partition(" ")[2]
                for r in out:
                    if r.fn_text is None and text:
                        r.fn_text = text
            return out
        if self.w._is_mark(e):                    # a mark without its cast: the address inside, nothing selected
            return self.handlers(e.args.exprs[0], site, depth + 1, seen)
        if isinstance(e, ca.ArrayRef):
            out = []
            for name, off in self.tables(e.name, site, depth + 1, seen):
                # a table is one dispatch domain: a call at one index types every handler word in it
                for a, v in f.words_from(name, off):
                    if f.func_name(v):
                        out.append(Ref(f.func_name(v), name, a))
            return out
        if isinstance(e, ca.ID):
            if e.name in site.scope:
                return self._local(e.name, site, depth, seen, self.handlers)
            if e.name in f.name_addr:
                a = f.name_addr[e.name]
                out = [Ref(f.func_name(v), e.name, a) for v in [f.words.get(a)] if f.func_name(v)]
                out += [Ref(f.func_name(v), e.name, a) for v, _ in f.abs_stores.get(a, []) if f.func_name(v)]
                return out
            raise Unsupported(f"unknown {e.name}")
        if isinstance(e, ca.StructRef):
            off = self.field_off(e, site)
            return [Ref(f.func_name(v), word[0] if word else f"field +0x{off & 0xFFFF:X}", word[1] if word else 0)
                    for v, _, word in self.stores_for(e, site, off) if f.func_name(v)]
        if isinstance(e, ca.UnaryOp) and e.op == "*":
            a = env.const(e.expr)
            return [Ref(f.func_name(v), f"0x{a:08X}", a) for v, _ in f.abs_stores.get(a, []) if f.func_name(v)]
        raise Unsupported(f"function expression {type(e).__name__}")


# --- the check ---------------------------------------------------------------------------------------------

def norm_type(x):
    """A parameter type as rendered in a finding ("StgRec *"): no parameter name, no `struct`, one space before the stars."""
    x = re.sub(r"\bstruct\s+", "", x.strip())
    x = re.sub(r"(\*)\s*\w+$", r"\1", x) if "*" in x else re.sub(r"\s+\w+$", "", x)
    return re.sub(r"\s*\*\s*", " *", x).strip() if "*" in x else x


def twin_entries(pre):
    """(function, twin) per entry of the `pc_fn_twins` initializer in preprocessed fntwins.c text:
    `{(void (*)(void))(FN), KIND, (void (*)(void))(TWIN)}`."""
    m = re.search(r"\bpc_fn_twins\s*\[\s*\]\s*=\s*\{", pre)
    if m is None:
        return []
    depth, i = 1, m.end()
    while i < len(pre) and depth:
        depth += {"{": 1, "}": -1}.get(pre[i], 0)
        i += 1
    body = pre[m.end():i - 1]
    cast = r"\(\s*void\s*\(\s*\*\s*\)\s*\(\s*void\s*\)\s*\)\s*\(\s*(\w+)\s*\)"
    return re.findall(r"\{\s*" + cast + r"\s*,[^{}]*,\s*" + cast + r"\s*\}", body)


class MainDefs:
    """The C definitions of main's functions that an overlay's tables reach, found on demand: a function is looked up by the
    line that starts its definition in `src/main/*.c`, and only the files that define a wanted function are parsed (each
    once per run, every other body emptied: the declarator is all the check reads). An `INCLUDE_ASM` function has no
    definition and is skipped."""

    def __init__(self, root):
        self.root = Path(root)
        self.text = None                          # {file: source text}
        self.envs = {}                            # file -> Env
        self.found = {}                           # function name -> (Env, FuncDef) or None
        self._twins = None                        # function name -> {call type text} of its typed twins

    def twin_types(self, name):
        """The call types (as rendered, "void (StgRec *)") that the PC build serves with a typed twin of main's function `name`.
        The twins are the entries of the `pc_fn_twins` initializer of src/pc/runtime/fntwins.c as the PC preprocessor leaves
        them (a comment, a disabled `#if` branch or a call elsewhere registers nothing), each twin's parameter type read from its
        definition there, and a type counts only if PS1_FN_KIND_LIST (include/ps1ptr.h) gives it a kind: no kind, no selection."""
        if self._twins is None:
            self._twins = {}
            pre = self._pc_cpp(self.root / "src" / "pc" / "runtime" / "fntwins.c")
            kinds = self._kind_types()
            for fn, twin in twin_entries(pre):
                m = re.search(r"\bvoid\s+" + re.escape(twin) + r"\s*\(([^()]*)\)\s*\{", pre)
                if m is None:
                    continue
                params = [norm_type(x) for x in m.group(1).split(",")]
                text = f"void ({', '.join(params)})"
                if text in kinds:
                    self._twins.setdefault(fn, set()).add(text)
        return self._twins.get(name, set())

    def _pc_cpp(self, path, text=None):
        """The text `path` (or `text`, named as `path`) preprocesses to for the PC build, no linemarkers; "" without a gcc or a file."""
        if text is None and not path.is_file():
            return ""
        cmd = ["gcc", "-E", "-P", "-x", "c", "-DVERSION_PC", "-DNON_MATCHING", "-Iinclude", "-Isrc/pc/runtime",
               *(["-"] if text is not None else [str(path)])]
        try:
            r = subprocess.run(cmd, cwd=self.root, capture_output=True, text=True, input=text)
        except FileNotFoundError:
            return ""
        return r.stdout if r.returncode == 0 else ""

    def _kind_types(self):
        """The call types ("void (StgRec *)") with a nonzero kind in include/ps1ptr.h's PS1_FN_KIND_LIST, from its preprocessing."""
        if not (self.root / "include" / "ps1ptr.h").is_file():
            return set()
        out = self._pc_cpp(Path("<kinds>"), '#include "ps1ptr.h"\n#define E(k, P) K k : P ;\nPS1_FN_KIND_LIST(E)\n')
        return {f"void ({norm_type(p)})" for k, p in re.findall(r"\bK\s+(\w+)\s*:\s*([^;]*);", out) if k not in ("0", "0u")}

    def _files(self):
        if self.text is None:
            main = self.root / "src" / "main"
            # Keep string and character literals intact while replacing comments with whitespace.
            tokens = re.compile(r"\"(?:\\.|[^\"\\])*\"|'(?:\\.|[^'\\])*'|/\*.*?\*/|//[^\n]*", re.S)
            def uncomment(text):
                return tokens.sub(lambda m: " " if m.group().startswith("/") else m.group(), text)
            self.text = {p: uncomment(p.read_text(errors="replace")) for p in sorted(main.glob("*.c"))} if main.is_dir() else {}
        return self.text

    def get(self, name):
        if name in self.found:
            return self.found[name]
        define = re.compile(r"^[A-Za-z_][^;()=\n]*\b" + re.escape(name) +
                            r"\s*\([^;{}]*\)(?:\s*[^\s;{}()][^;{}()]*;)*\s*\{", re.M)
        out = None
        for p, txt in self._files().items():
            if not define.search(txt):
                continue
            if p not in self.envs:
                rel = p.relative_to(self.root)
                text = strip_bodies(preprocess(self.root, rel, cpp_flags(self.root, rel)), lambda body: False, empty=True)
                self.envs[p] = Env(parse(text, str(rel)), str(rel))
            env = self.envs[p]
            if name in env.funcdefs:
                out = (env, env.funcdefs[name])
                break
        self.found[name] = out
        return out


_MAIN_DEFS = {}


def main_functions(path):
    """{address: name} of main's functions (the symbols of build/us/main.elf), {} when main has not been built."""
    if not Path(path).is_file():
        return {}
    elf = Elf(path)
    return {value: name for name, value, _, typ, _, shndx in elf.symbols if typ == STT_FUNC and "." not in name and shndx}


class UnitCheck:
    def __init__(self, root, unit, elf_path, main_sites, main_funcs=None, main_defs=None):
        self.root, self.unit = Path(root), unit
        self.elf = Elf(elf_path)
        self.facts = Facts(self.elf, symfile.data_names(self.root), main_funcs)
        self.main_defs = main_defs
        self.envs = []
        srcdir = self.root / "src" / "ovl" / unit
        files = sorted(srcdir.glob("*.c"))
        if not files:
            raise SetupError(f"{unit}: no C files in {srcdir}")
        for p in files:
            rel = p.relative_to(self.root)
            text = preprocess(self.root, rel, cpp_flags(self.root, rel))
            self.envs.append(Env(parse(text, str(rel)), str(rel)))
        self.main_sites = main_sites

    def run(self, only_funcs=None, consensus=False):
        f = self.facts
        self.consensus = []
        findings, seen_find, reached = [], set(), set()
        c_funcs, main_c = {}, {}
        for env in self.envs:
            for name, fd in env.funcdefs.items():
                if name in f.funcs:
                    c_funcs[name] = (env, fd)
        sites = []
        for env in self.envs:
            sites += Walker(env).sites()
        for ms in self.main_sites():
            sites.append(ms)
        resolver_of = {}
        for site in sites:
            key = id(site.env)
            if key not in resolver_of:
                resolver_of[key] = Resolver(f, Walker(site.env))
            rs = resolver_of[key]
            try:
                refs = rs.handlers(site.expr, site)
            except Unsupported:
                continue
            try:
                if isinstance(site, MainSite):
                    ctype, ctext = site.ctype, site.ctext
                else:
                    ctype, ctext = site.env.canon(site.ctype), site.env.render(site.ctype)
            except Unsupported:
                continue
            for r in refs:
                reached.add((r.func, r.table, r.word))
                if r.func not in c_funcs:
                    if r.func in f.funcs or self.main_defs is None:
                        continue
                    got = self.main_defs.get(r.func)
                    if got is None:
                        continue
                    c_funcs[r.func] = main_c[r.func] = got
                env, fd = c_funcs[r.func]
                try:
                    dtype = env.canon_funcdef(fd)
                except Unsupported:
                    continue
                if same_type(dtype, ctype):
                    continue
                if r.fn_text == ctext and self.main_defs is not None and ctext in self.main_defs.twin_types(
                        r.func if r.func in main_c else f"{self.unit}__{r.func}"):
                    continue                  # the PC build calls the twin of this type (src/pc/runtime/fntwins.c; an overlay function by its `<id>__` name)
                # --funcs selects a finding by its handler or by the function holding the call (a converted dispatcher
                # that calls existing handlers). An unselected site is dropped before the dedup, so it cannot hide a selected one.
                by_handler = only_funcs is None or r.func in only_funcs
                if not by_handler and site.caller not in only_funcs:
                    continue
                k = (r.func, r.table, ctext) if by_handler else (r.func, r.table, ctext, site.caller)
                if k in seen_find:
                    continue
                seen_find.add(k)
                findings.append({
                    "file": fd.decl.coord.file, "line": fd.decl.coord.line, "func": r.func,
                    "definition": env.render(fd.decl.type), "table": r.table, "calltype": ctext,
                    "site": f"{site.coord.file}:{site.coord.line}", "caller": site.caller, "by_handler": by_handler,
                })
        unresolved = {}
        for a, v in f.words.items():
            if v in f.func_at and f.func_at[v] in c_funcs:
                c = f.container_of(a)
                if c is None:
                    continue
                if (f.func_at[v], c[0], a) not in reached:
                    if only_funcs is not None and f.func_at[v] not in only_funcs:
                        continue
                    unresolved.setdefault(c[0], set()).add(f.func_at[v])
        findings.sort(key=lambda d: (d["file"], d["line"], d["table"]))
        if consensus:
            self.consensus = self.consensus_findings(c_funcs, unresolved, findings, only_funcs)
        return findings, {k: sorted(v) for k, v in sorted(unresolved.items())}, len(c_funcs) - len(main_c)

    def consensus_findings(self, c_funcs, unresolved, findings, only_funcs):
        """The C handlers of every table that has an unresolved word, grouped by definition type: a table whose handlers
        disagree names the minority group (the smaller one; a tie names the later groups, the first word's type being
        the table's). A handler that the call check already reports for the table (its call type is known) is the
        call check's finding, not this one's."""
        f = self.facts
        out = []
        reported = {(x["func"], x["table"]) for x in findings}
        for table in sorted(unresolved):
            groups = []                                        # [(canonical type, rendered, [(word address, function)])]
            for a in sorted(f.words):
                c = f.container_of(a)
                if c is None or c[0] != table or f.words[a] not in f.func_at or f.func_at[f.words[a]] not in c_funcs:
                    continue
                fn = f.func_at[f.words[a]]
                env, fd = c_funcs[fn]
                try:
                    t = env.canon_funcdef(fd)
                except Unsupported:
                    continue
                for g in groups:
                    if same_type(g[0], t):
                        g[2].append((a, fn))
                        break
                else:
                    groups.append((t, env.render(fd.decl.type), [(a, fn)]))
            if len(groups) < 2:
                continue
            major = max(groups, key=lambda g: (len(g[2]), -groups.index(g)))
            tie = sum(len(g[2]) == len(major[2]) for g in groups) > 1
            for g in groups:
                if g is major:
                    continue
                for a, fn in g[2]:
                    if (fn, table) in reported:
                        continue
                    if only_funcs is not None and fn not in only_funcs:
                        continue
                    env, fd = c_funcs[fn]
                    out.append({
                        "file": fd.decl.coord.file, "line": fd.decl.coord.line, "func": fn, "definition": g[1], "table": table,
                        "majority": major[1], "tie": tie, "word": f"{table}+0x{a - f.name_addr[table]:X}",
                        "agree": [x[1] for x in major[2]],
                    })
        out.sort(key=lambda d: (d["file"], d["line"], d["table"]))
        return out


class MainSite:
    """A slot call site of main's C, reduced to what a resolution needs (so it pickles small): the call type (canonical
    form and text), the address expression, the place. Its `env` is an empty environment: a slot expression is a
    constant address dereferenced and indexed, nothing that needs main's declarations."""

    def __init__(self, env, site):
        self.ctype, self.ctext = env.canon(site.ctype), env.render(site.ctype)
        self.expr, self.coord, self.scope, self.assigns, self.fdef = site.expr, site.coord, {}, {}, None
        self.caller = site.caller
        self.env = StubEnv(env.ca)


class StubEnv(Env):
    def __init__(self, ca):
        self.ca = ca
        self.globals, self.funcdefs, self.typedefs, self.tags, self._layouts = {}, {}, {}, {}, {}
        self.key, self._anon = "", {}

    def __reduce__(self):
        return (_stub_env, ())


def _stub_env():
    from m2c_pycparser import c_ast
    return StubEnv(c_ast)


def _main_cache_key(root):
    root = Path(root)
    parts = [str(Path(__file__).stat().st_mtime_ns)]
    for pat in ("src/main/*.c", "include/**/*.h", "config/*.yaml"):
        for p in sorted(root.glob(pat)):
            st = p.stat()
            parts.append(f"{p}:{st.st_mtime_ns}:{st.st_size}")
    return "\n".join(parts)


def main_slot_sites(root):
    """The dispatch call sites of main's C whose address expression reads a scratchpad slot (the object tables), as a
    lazily built list (parsed once per run; cached in build/us/tablecheck-main.pickle while main's sources, the headers
    and the config are unchanged)."""
    import hashlib
    import pickle
    cache = []
    root = Path(root)

    def get():
        if cache:
            return cache[0]
        key = hashlib.sha1(_main_cache_key(root).encode()).hexdigest()
        path = ROOT / "build" / "us" / "tablecheck-main.pickle"
        use_cache = root.resolve() == ROOT
        try:
            if not use_cache:
                raise OSError
            with open(path, "rb") as fh:
                k, sites = pickle.load(fh)
            if k == key:
                cache.append(sites)
                return sites
        except Exception:                     # no cache, an old one, a pickle error: rebuild
            pass
        sites = []
        main = root / "src" / "main"
        if main.is_dir():
            for p in sorted(main.glob("*.c")):
                txt = p.read_text(errors="replace")
                if "PS1_FN(" not in txt or "SCRATCHPAD(" not in txt:
                    continue
                rel = p.relative_to(root)
                text = strip_bodies(preprocess(root, rel, cpp_flags(root, rel)),
                                    lambda body: SLOT_ADDR.search(body) is not None)
                env = Env(parse(text, str(rel)), str(rel))
                for s in Walker(env).sites():
                    if SLOT_ADDR.search(_expr_text(env, s.expr)):
                        try:
                            sites.append(MainSite(env, s))
                        except Unsupported:   # a call type the canon form cannot express: that site only (run() skips such a site too)
                            pass
        cache.append(sites)
        try:
            if not use_cache:
                return sites
            path.parent.mkdir(parents=True, exist_ok=True)
            old = sys.getrecursionlimit()
            sys.setrecursionlimit(20000)
            with open(path, "wb") as fh:
                pickle.dump((key, sites), fh)
            sys.setrecursionlimit(old)
        except Exception:
            pass
        return sites
    return get


def _expr_text(env, e):
    from m2c_pycparser import c_generator
    return c_generator.CGenerator().visit(e)


def units_with_elf(root, elf_root):
    return sorted(p.stem for p in Path(elf_root).glob("*.elf") if (Path(root) / "src" / "ovl" / p.stem).is_dir())


# --- --range -----------------------------------------------------------------------------------------

def _function_spans(lines):
    """[(name, first line, last line)] of the C functions defined at column 0 of `lines` (see function_blocks)."""
    out = []
    i = 0
    while i < len(lines):
        ln = lines[i]
        if not (ln[:1].isalpha() or ln[:1] == "_"):
            i += 1
            continue
        j, hdr = i, ln
        while ";" not in hdr and "{" not in hdr and j + 1 < len(lines) and j - i < 8:
            j += 1
            hdr += "\n" + lines[j]
        m = re.match(r"[^(;={]*?(\w+)\s*\(", hdr)
        if m is None or ";" in hdr.split("{")[0] or "{" not in hdr:
            i = j + 1 if j > i else i + 1
            continue
        if re.search(r"\{[^{]*\}\s*$", hdr.split("\n")[-1]):
            k = j
        else:
            k = j + 1
            while k < len(lines) and lines[k] != "}":
                k += 1
        out.append((m.group(1), i, k))
        i = k + 1
    return out


def function_blocks(text):
    """{name: source text} of the C functions defined at column 0 of `text` (header up to `{`, body up to a `}` at column 0;
    a name defined twice, as under #ifdef, keeps both). INCLUDE_ASM lines, prototypes, tables and typedefs are no blocks."""
    lines = text.split("\n")
    out = {}
    for name, i, k in _function_spans(lines):
        out[name] = out.get(name, "") + "\n".join(lines[i:k + 1]) + "\n"
    return out


_COMMENT = re.compile(r"/\*.*?\*/|//[^\n]*", re.S)


def _meaning(text):
    """`text` without comments, blank lines, trailing blanks and INCLUDE_ASM lines: what a change must alter to count."""
    text = _COMMENT.sub(lambda m: "\n" * m.group(0).count("\n"), text)
    return [ln.rstrip() for ln in text.split("\n") if ln.strip() and not ln.lstrip().startswith("INCLUDE_ASM")]


def residue(text):
    """The meaningful lines of `text` outside its function definitions: tables, typedefs, prototypes, externs, directives."""
    text = _COMMENT.sub(lambda m: "\n" * m.group(0).count("\n"), text)
    lines = text.split("\n")
    drop = set()
    for _, i, k in _function_spans(lines):
        drop.update(range(i, k + 1))
    return _meaning("\n".join(ln for n, ln in enumerate(lines) if n not in drop))


def _git(root, *args):
    r = subprocess.run(["git", *args], cwd=root, capture_output=True, text=True)
    if r.returncode:
        raise SetupError(f"git {' '.join(args)}: {r.stderr.strip()}")
    return r.stdout


_INCLUDE_RE = re.compile(r'^\s*#\s*include\s*[<"]([^>"]+)[>"]')
_TWINS_FILE = "src/pc/runtime/fntwins.c"


def _unit_of(path):
    """"main" or the overlay unit of a C source path, None for any other file."""
    parts = path.split("/")
    if parts[:2] == ["src", "main"]:
        return "main"
    if parts[:2] == ["src", "ovl"] and len(parts) > 3:
        return parts[2]
    return None


def units_including(root, head, headers):
    """The units (src/ovl/<unit>/, or "main") whose C files include one of `headers` (repo paths), directly or through another
    header; "main" also when that reaches the typed-twin registry `_TWINS_FILE`, which every unit's check reads. Read from the `#include` lines at `head` (None: the working tree), each resolved against the includer's directory,
    include/ and src/; an include that resolves to no file matches every header of that name (conservative)."""
    pat = r"^[[:space:]]*#[[:space:]]*include"
    try:
        out = _git(root, "grep", "-I", "-n", "-E", pat, *([head] if head else ["--untracked"]), "--", "include", "src")
    except SetupError:
        out = ""                               # git grep exits 1 when nothing matches
    files = set((_git(root, "ls-tree", "-r", "--name-only", head, "--", "include", "src") if head
                 else _git(root, "ls-files", "--cached", "--others", "--exclude-standard", "--", "include", "src")).split())
    edges = {}                                 # includer path -> {included header path}
    for ln in out.splitlines():
        if head and ln.startswith(head + ":"):
            ln = ln[len(head) + 1:]
        path, _, rest = ln.partition(":")
        m = _INCLUDE_RE.match(rest.partition(":")[2])
        if not m:
            continue
        name = m.group(1)
        target = next((c for c in (str(Path(path).parent / name), f"include/{name}", f"src/{name}") if c in files), None)
        found = {target} if target else {h for h in headers if h.endswith("/" + name) or h == name}
        edges.setdefault(path, set()).update(found)
    hits, units, grew = set(headers), set(), True
    while grew:
        grew = False
        for path, targets in edges.items():
            if not targets & hits:
                continue
            if path == _TWINS_FILE:
                units.add("main")              # the typed-twin registry is read for every unit, as a change to the file itself
            elif path.endswith(".c"):
                units.add(_unit_of(path))
            elif path not in hits:
                hits.add(path)
                grew = True
    units.discard(None)
    return units


def changed_functions(root, base, head=None):
    """(functions, whole): `functions` is {unit or "main": {function}} of the functions that `base`..`head` (None: the working tree)
    defines or changes in the C files of src/ovl/<unit>/ and src/main/ (other directories hold no handlers or dispatchers of the
    game); `whole` is the set of units to check whole, because something else a table check reads changed there: the text outside
    the function definitions of one of the unit's C files (tables, typedefs, prototypes, externs; comments, blank lines and
    INCLUDE_ASM lines do not count), or a header it includes (any unit then; comments do not count). "main" in `whole` stands for
    every unit: a change to the text outside main's functions, or to the PC twin table src/pc/runtime/fntwins.c or a header it includes."""
    names = _git(root, "diff", "--name-only", base, *([head] if head else []), "--", "src", "include").split()
    if not head:
        names += _git(root, "ls-files", "--others", "--exclude-standard", "--", "src", "include").split()
    found, whole, headers = {}, set(), set()
    for path in sorted(set(names)):
        is_c, is_h = path.endswith(".c"), path.endswith(".h")
        unit = _unit_of(path) if is_c else None
        if not (unit or is_h or path == _TWINS_FILE):
            continue
        try:
            now = _git(root, "show", f"{head}:{path}") if head else (Path(root) / path).read_text(errors="replace")
        except (SetupError, OSError):
            continue                           # deleted in the range
        try:
            before = _git(root, "show", f"{base}:{path}")
        except SetupError:
            before = ""
        if is_h:
            if _meaning(before) != _meaning(now):
                headers.add(path)
            continue
        if path == _TWINS_FILE:
            if _meaning(before) != _meaning(now):
                whole.add("main")
            continue
        if residue(before) != residue(now):
            whole.add(unit)
        old_blocks = function_blocks(before)
        for name, block in function_blocks(now).items():
            if old_blocks.get(name) != block:
                found.setdefault(unit, set()).add(name)
    if headers:
        whole |= units_including(root, head, headers)
    return found, whole


def main(argv=None):
    ap = argparse.ArgumentParser(description="Check that C dispatch-table handlers have the type the table is called through.")
    ap.add_argument("--unit", action="append", default=[])
    ap.add_argument("--funcs", nargs="+")
    ap.add_argument("--range", nargs="+", metavar=("BASE", "HEAD"),
                    help="every function BASE..HEAD (HEAD: the working tree) defines or changes, checked as handler and as caller; the whole unit "
                         "when the text outside its functions (tables, typedefs, prototypes, externs) or a header it includes changed")
    ap.add_argument("--json", action="store_true")
    ap.add_argument("--verbose", action="store_true")
    ap.add_argument("--consensus", action="store_true",
                    help="also check that the C handlers of one table agree in type, whatever the call (a table with an unresolved caller)")
    ap.add_argument("--root", default=str(ROOT))
    ap.add_argument("--elf")
    ap.add_argument("--main-elf", help="main's ELF (default build/us/main.elf under the root, or under the repo for a foreign root)")
    ap.add_argument("--no-main-targets", action="store_true",
                    help="leave out the handlers that are functions of main's executable (the pre-2026-10-14 behaviour)")
    args = ap.parse_args(argv)
    root = Path(args.root).resolve()
    elf_root = (root if (root / "build").is_dir() else ROOT) / "build" / "us" / "ovl"
    try:
        only_of = None
        if args.range:
            if args.funcs or not 1 <= len(args.range) <= 2:
                raise SetupError("--range takes BASE and an optional HEAD, and not --funcs")
            changed, whole = changed_functions(root, args.range[0], args.range[1] if len(args.range) > 1 else None)
            in_main = changed.get("main", set())
            every = units_with_elf(root, elf_root) if in_main or "main" in whole else sorted(
                u for u in set(changed) | whole if u != "main" and (root / "src" / "ovl" / u).is_dir())
            units = args.unit or every
            # None: the whole unit (its tables, typedefs or a header it includes changed, or main's text outside functions)
            only_of = {u: None if "main" in whole or u in whole else changed.get(u, set()) | in_main for u in units}
            units = [u for u in units if only_of[u] is None or only_of[u]]
            if not units:
                print("tablecheck: no handler, dispatcher, table or declaration changed in the range: clean")
                return 0
        else:
            units = args.unit or units_with_elf(root, elf_root)
        if args.elf and len(units) != 1:
            raise SetupError("--elf needs exactly one --unit" if not args.range else "--elf needs the range to touch exactly one unit")
        slot = main_slot_sites(root)
        main_funcs, main_defs = ({}, None) if args.no_main_targets else (main_functions(args.main_elf or elf_root.parent / "main.elf"), MainDefs(root))
        allf, allu, allc, total = [], {}, [], 0
        only = set(args.funcs) if args.funcs else None
        for u in units:
            elf = args.elf or elf_root / f"{u}.elf"
            uc = UnitCheck(root, u, elf, slot, main_funcs, main_defs)
            fs, un, n = uc.run(only_of[u] if only_of is not None else only, args.consensus)
            for x in fs + uc.consensus:
                x["unit"] = u
            allf += fs
            allc += uc.consensus
            allu[u] = un
            total += n
    except SetupError as e:
        print(f"tablecheck: error: {e}", file=sys.stderr)
        return 2
    if args.json:
        out = {"findings": allf, "unresolved": allu, "c_functions": total}
        if args.consensus:
            out["consensus"] = allc
        print(json.dumps(out, indent=1))
    else:
        for x in allf:
            via = "" if x.get("by_handler", True) else f" [call in {x['caller']} at {x['site']}]"
            print(f"{x['file']}:{x['line']}: {x['func']} (definition {x['definition']}) is called through {x['table']} as {x['calltype']}{via}")
        for x in allc:
            print(f"{x['file']}:{x['line']}: {x['func']} (definition {x['definition']}) is in {x['word']}, whose other handlers have type {x['majority']}"
                  f" ({' '.join(x['agree'])}){' [tie]' if x['tie'] else ''} [consensus]")
        if args.verbose:
            for u, un in allu.items():
                for t, fl in un.items():
                    print(f"unresolved: {u}: {t}: {len(fl)} C function(s): {' '.join(fl)}")
        cons = f", {len(allc)} consensus finding(s)" if args.consensus else ""
        print(f"tablecheck: {len(units)} unit(s), {total} C functions in tables or records, {len(allf)} mismatch(es){cons}"
              if args.verbose or allf or allc else f"tablecheck: {len(units)} unit(s) clean")
    return 1 if allf or allc else 0


if __name__ == "__main__":
    sys.exit(main())
